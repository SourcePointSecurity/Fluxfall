"""Offline verification of both tier manifests, geometry and motion cache."""
from KilnPoses import *
from collections import Counter
import re

def validate(n,primitives,actor):
    path=OUT/(n+'.tri')
    body=path.read_bytes()
    assert 0<len(body)<1024*1024 and body.endswith(b'\n')
    tokens=body.split()
    assert all(re.fullmatch(rb'-?\d+(?:\.\d{1,3})?',t) for t in tokens)
    q,c=mesh(n)
    assert 0<len(q)<=9300 and len(tokens)==len(q)*12
    assert np.max(np.abs(q))<=340,n
    expected=np.array([list(bytes.fromhex(colors(actor)[k]))+list(a+d+b)for k,a,b,d in tris(primitives)])
    assert np.array_equal(c,expected[:,:3])
    assert np.max(np.abs(q.reshape(-1,9)-expected[:,3:]))<=.0005001
    m=q.astype(np.float32)
    areas=np.cross(m[:,1]-m[:,0],m[:,2]-m[:,0])
    minimum=np.linalg.norm(areas,axis=1).min()
    assert minimum**2>=1e-9,n
    assert all(i[0]<255 or list(i)in([255,240,255],[255,53,92])for i in c)
    offset=0
    for name,k,vs,faces in primitives:
        edges=Counter((f[j-1],f[j])for f in faces for j in range(len(f)))
        assert all(c0==1 and edges[b,a]==1 for (a,b),c0 in edges.items()),(n,name)
        size=sum(len(f)-2 for f in faces)
        a,b,d=q[offset:offset+size].transpose((1,0,2))
        assert np.sum(a*np.cross(b,d))>0,(n,name,'orientation')
        offset+=size
    assert offset==len(q)
    return minimum



def check():
    build()
    manifest=re.findall(r'TEXT\("(\w+)"\),(-?\d+),(-?\d+)',(SRC/'FurnacebackParts.inl').read_text())
    assert [n for n,x,y in manifest]==[tag(1,j)for j in range(len(joints()))]
    keys={x.stem for x in OUT.glob('furnaceback_*.tri')}
    assert set(models)==keys
    assert all(len(n)<=56 and re.fullmatch(r'[a-z0-9_]+',n) for n in keys)
    assert len(cache())==601
    mins=[];raw=0
    for n,prims in models.items():
        mins.append(validate(n,prims,1));raw+=len(mesh(n)[0])*40
    for far in (False,True):
        active=0;lit=Counter();trim=0
        for j,(n,x,y) in enumerate(manifest):
            q,c=mesh(tag(1,j,far))
            active+=len(q)
            trim+=np.count_nonzero(np.all(c==[255,240,255],axis=1))
            for k,mask in enumerate(([255,53,92],[254,53,92])):
                slot=int((x,y)[k]);v=np.all(c==mask,axis=1)
                assert v.any()==(slot>=0) and not v.all()
                if v.any():
                    assert slot==channel(1,j,k==1)
                    lit[slot]+=1
        assert lit=={0:4,1:1,2:1,3:1,4:1,5:2} and trim and active<=(8100 if far else 41000)
        print('far' if far else 'hero',active,'triangles',len(joints())+sum(lit.values()),'sections',trim,'fixed ember faces')
    pins=[]
    for t in range(601):
        p,l,u,s=pose(1,t)
        assert np.isfinite(np.concatenate((p,l,u.flatten(),s.flatten()))).all()
        assert np.all(s[:,6:]>0) and np.all(l>0)
        for i,(j,local) in enumerate([(3,(8,0,0)),(10,(15,0,0)),(11,(15,0,0)),
            (0,(62,0,-20)),(0,(-41,0,-17)),(0,(8,0,-61)),(16,(18,0,0)),
            (18,(6,0,24)),(21,(6,0,24)),(29,(0,0,29)),(30,(0,0,29))]):
            center=deform(matrix(s[j]),np.asarray(local))
            assert np.linalg.norm(center-u[i])<.002,(t,i,u[i],center)
        pins.append(u)
    delta=np.linalg.norm(np.diff(pins,axis=0),axis=-1)
    print('50 Hz maximum displacement per frame in cm',np.round(delta.max(axis=0),2))
    assert np.max(delta[:,:9])<11
    print('discharge',pins[185][7:9],pins[300][6])
    assert np.min(np.asarray(pins)[180:186,7:9,2])>40
    assert np.min(np.asarray(pins)[290:305,6,2])>80
    if '--portraits' in sys.argv:
        from PIL import Image
        path=OUT.parent/'Portraits'/'Furnaceback.png'
        im=Image.open(path)
        assert im.mode=='RGBA' and im.size==(768,768)
        x,y,u,v=im.getchannel('A').getbbox()
        assert min(x,y,768-u,768-v)>=62 and max(u-x,v-y)>=600
        print('portrait ink',x,y,u,v)
    print('PASS',len(keys),'meshes',sum(map(len,models.values())),'closed pieces',raw,'estimated raw face bytes','min double area',float(min(mins)))
if __name__=='__main__':check()
