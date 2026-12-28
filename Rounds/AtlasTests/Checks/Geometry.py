"""Independent decoder and hull preparation for the native placement checks."""
from pathlib import Path
import sys,os,re,json,hashlib,struct
os.environ['OPENBLAS_NUM_THREADS']='1'
import numpy as np
from scipy.spatial import ConvexHull
here=Path(__file__).resolve().parent
root=here.parent
runtime=root/'Runtime'
stock=root.parents[2]/'Content/Models'
models=runtime/'Content/Models'
def readmodel(p):
    data=p.read_bytes()
    assert b'\r' not in data and 0<len(data)<=1048576 and len(data.splitlines())<=9300
    assert re.fullmatch(rb'[0-9\-. \n]+',data)
    assert not re.search(rb'\.\d{4}',data)
    q=np.loadtxt(p,dtype='f4')
    rgb=q[:,:3];t=q[:,3:].reshape(-1,3,3)[:,[0,2,1]]
    assert len(t[0])==3 and np.max(abs(t))<1024
    assert np.min(rgb)>=0 and np.max(rgb)<=255 and np.all(rgb.astype('u1')==rgb)
    assert all(tuple(row) in [(255,53,92),(255,240,255)] for row in rgb[rgb[:,0]==255])
    normal=np.cross(t[:,1]-t[:,0],t[:,2]-t[:,0])
    assert np.min(np.sum(normal**2,axis=1))>1.e-9
    return t.astype('f8')*.25,rgb.astype('u1')
def controls():
    text=(runtime/'Source/Flux/AtlasCatalog.h').read_text('utf8')
    section=lambda tag:text.split(tag+'[]={\n')[1].split('\n};')[0]
    sets={}
    rows=np.array(json.loads('['+section('Edges').replace('{','[').replace('}',']').rstrip(',')+']')).reshape(-1,3,3)
    for c,key in enumerate(('Hearthrift','Frostharp','Rainwright'),1):
        parts=re.findall(r'TEXT\("([^"]+)"\),(\d+),([a-z]+)',section(key))
        surface=json.loads('['+section(key+'Air').replace('{','[').replace('}',']').rstrip(',')+']')
        points=[];faces=[];keys=[];slots=0
        for i,n,w,kind,seed,r,g,b,opacity,turn in surface:
            for t,(mid,span,bow) in enumerate(rows[i:i+n]):
                for j in range(w+1):
                    d=j*2./w-1.
                    index=len(points)
                    points.append(mid+d*span+(1.-d*d)*bow);keys.append(kind)
                    if t and j:
                        a=index-2-w
                        faces.extend(((a,index,a+1),(a,index-1,index)))
            assert 0<=kind<=4 and abs(seed)<110. and 0<opacity<=255
        vertices=np.array(points)
        assert len(vertices)<=1200 and len(faces)<=1500
        q=vertices[np.array(faces)]
        n=np.cross(q[:,1]-q[:,0],q[:,2]-q[:,0])
        assert np.min(np.linalg.norm(n,axis=1))>.0001,key
        meshes=[]
        for id,count,dynamic in parts:
            t,rgb=readmodel(models/(id+'.tri'))
            pin=np.all(rgb==[255,53,92],axis=1)
            assert bool(pin.any())==(dynamic=='true') and len(t)==int(count),id
            assert not pin.all()
            slots+=1+int(pin.any())
            meshes.append((t,rgb))
        sets[c]=dict(parts=meshes,air=q,kind=np.array(keys)[np.array(faces)[:,0]],name=key,entries=parts)
        total=sum(len(t[0]) for t in meshes)
        assert total<9600 and slots<=6
        print(key,'assembly',total,'air',len(q),'vertices',len(vertices),'sections',slots+1)
    return sets
def publish():
    groups=controls()
    with (here/'Hulls.bin').open('wb') as fp:
        names=['','bellows','cirrus','garland']
        for c,group in groups.items():
            terrain=np.loadtxt(stock/f'night_{names[c]}_range.tri')[:,3:].reshape(-1,3,3)*.01
            fp.write(struct.pack('<i',len(terrain)))
            fp.write(terrain.astype('<f8').tobytes())
            for q in [t[0] for t in group['parts']]+[group['air']]:
                points=np.unique(q.reshape(-1,3),axis=0)
                hull=points[ConvexHull(points).vertices]
                fp.write(struct.pack('<i',len(hull)))
                fp.write(hull.astype('<f8').tobytes())
            if c==3:
                # Preserve all vertices for the carrier's flight over the
                # skyline. The envelope test also samples face interiors.
                for q,rgb in group['parts']:
                    points=np.unique(q.reshape(-1,3),axis=0)
                    large=q[np.max(np.linalg.norm(np.diff(q,axis=1),axis=2),axis=1)>2.]
                    cloud=[points]
                    for i in range(6):
                        for j in range(6-i):
                            if (i,j) in ((0,0),(5,0),(0,5)):continue
                            cloud.append((large[:,0]*i+large[:,1]*j+large[:,2]*(5-i-j))*.2)
                    p=np.concatenate(cloud)
                    fp.write(struct.pack('<i',len(p)))
                    fp.write(p.astype('<f8').tobytes())
if __name__=='__main__':publish()
