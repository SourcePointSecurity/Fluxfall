"""Offline verification of both tier manifests, geometry and motion cache."""
from DenPoses import *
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
    assert np.max(np.abs(q))<=160,n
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
    manifest=re.findall(r'TEXT\("(\w+)"\)',(SRC/'GroundParts.inl').read_text())
    assert manifest==[tag(a,j)for a in labels for j in range(len(joints(a)))]
    keys={x.stem for a in labels for x in OUT.glob('den_'+labels[a].lower()+'_*.tri')}
    assert set(models)==keys
    assert all(len(n)<=48 and re.fullmatch(r'[a-z0-9_]+',n) for n in keys)
    assert len(cache())==3*501
    totals={};mins=[];raw=0
    for n,prims in models.items():
        actor=next(a for a,u in labels.items() if u.lower() in n)
        mins.append(validate(n,prims,actor));raw+=len(mesh(n)[0])*40
    for actor,name in labels.items():
        for far in (False,True):
            active=0;lit=Counter();trim=0
            for j in range(len(joints(actor))):
                q,c=mesh(tag(actor,j,far))
                active+=len(q)
                trim+=np.count_nonzero(np.all(c==[254,182,104],axis=1))
                v=np.all(c==[255,53,92],axis=1)
                assert v.any()==(channel(actor,j)>=0) and not v.all()
                if v.any():lit[channel(actor,j)]+=1
            assert lit=={0:2,1:3} and trim and active<=(3200 if far else 22000)
            print(name,'far' if far else 'near',active,'triangles',len(joints(actor))+5,'sections',trim,'bond trim triangles')
        for t in range(501):
            p,l,m,s=pose(actor,t)
            assert np.isfinite(np.concatenate((p,l,m,s.flatten()))).all()
            assert np.all(s[:,6:]>0) and np.all(l>0)
            local={1:(19,0,9),2:(35,0,0),5:(17,0,10)}[actor]
            muzzle=deform(matrix(s[6 if actor==2 else 1]),np.asarray(local))
            assert np.linalg.norm(muzzle-m)<.002,(t,m,muzzle)
        if '--portraits' in sys.argv:
            from PIL import Image
            path=OUT.parent/'Portraits'/('Pet%d.png'%actor)
            im=Image.open(path)
            assert im.mode=='RGBA' and im.size==(768,768)
            x,y,u,v=im.getchannel('A').getbbox()
            assert min(x,y,768-u,768-v)>=62 and max(u-x,v-y)>=600
            print('portrait',actor,'ink',x,y,u,v)
    print('PASS',len(keys),'meshes',sum(map(len,models.values())),'closed parts',raw,'estimated face bytes','min double area',float(min(mins)))
if __name__=='__main__':check()
