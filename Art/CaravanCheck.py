"""Portable Python readback, mesh budgets, gameplay centers and pose coverage."""
import sys,re
from collections import Counter
sys.dont_write_bytecode=True
from CaravanPoses import *
def files():
    build()
    assert len(models)==68
    manifest=(SRC/'CaravanParts.inl').read_text()
    rows={n:int(t) for n,t in re.findall(r'TEXT\("([^"]+)"\),([0-9]+)',manifest)}
    assert set(rows)==models.keys()
    count,minarea,storage=0,1e9,0
    for n,parts in models.items():
        i=tags.index(n.split('_')[1]);swatches=colors(i);src=list(tris(parts))
        data=(OUT/(n+'.tri')).read_bytes()
        assert b'\r'not in data and data.endswith(b'\n')
        assert len(src)==rows[n]==len(data.splitlines())
        assert not re.search(rb'[^0-9\-.\n ]|\.\d{4}',data)
        q,c=mesh(n)
        assert np.isfinite(q).all() and np.max(abs(q))<=104
        palettes={k:list(bytes.fromhex(code)) for k,code in swatches.items()}
        target=np.array([(a,d,b) for m,a,b,d in src])
        assert np.max(abs(q-target))<.000501
        assert np.array_equal(c,[palettes[m] for m,a,b,d in src])
        a,b,d=q.transpose(1,0,2);N=np.cross(b-a,d-a)
        area=np.linalg.norm(N,axis=1)
        minarea=min(minarea,np.min(area));assert np.min(area)>.0001,n
        # Logical shells have matching directed edges and outward normals before UE flip.
        for title,k,v,f in parts:
            edges=Counter((a,b)for face in f for a,b in zip(face,face[1:]+face[:1]))
            assert all(value==edges[b,a]==1 for (a,b),value in edges.items()),(n,title)
            volume=sum(dot(v[r[0]],cross(v[r[j]],v[r[j+1]])) for r in f for j in range(1,len(r)-1))
            assert volume>1e-6,(n,title,volume)
        count+=len(q);storage+=len(data)
    print('Streams',len(rows),'unique faces',count,'bytes',storage,'smallest triangle %.6f cm2'%(minarea*.5))
    return rows
def motion(i,rows):
    print(names[i])
    for far in [False,True]:
        ids=[tag(i,j,far) for j in range(len(joints[i]))]
        tri=sum(rows[n] for n in ids)
        lights=[j for j,n in enumerate(ids)if any(x[1]=='cue'for x in models[n])]
        first=[15,5,10][i]
        assert lights==[2,first,first+1] and tri<=[16000,2600][far]
        print('far' if far else 'near',tri,'tris, components',len(ids),'sections',len(ids)+len(lights))
        dims=[];bad=0;deviation=0
        for t in range(385):
            v,q,ports=poses()[i,t]
            bounds=np.empty((len(q),2,3))
            for j,row in enumerate(q):
                pts=deform(matrix(row),vertices(ids[j]))
                bounds[j,0]=pts.min(axis=0);bounds[j,1]=pts.max(axis=0)
            lo=bounds[:,0].min(axis=0);hi=bounds[:,1].max(axis=0)
            dims.append([lo,hi])
            if i!=1:assert -.13<lo[2]<2.35,(t,lo)
            for z,r in ((35,39),(78,39),(121,39),(164,28)):
                p=np.array([0,0,z])
                d=np.linalg.norm(np.clip(p,bounds[:,0],bounds[:,1])-p,axis=1).min()
                assert d<r,(i,t,z,d)
                deviation=max(deviation,d)
            if v[2]>.94:
                assert ports[0,1]<-10 and ports[1,1]>10
                assert min(ports[:,2])>[20,70,100][i]
            if i==2:
                for j in [4,5,6,7]:assert bounds[j,0,2]>-.13 and bounds[j,0,2]<2.35
        limits=np.array(dims)
        print('Bounds cm',limits[:,0].min(axis=0).round(1),limits[:,1].max(axis=0).round(1),
              'max distance of hit samples to part boxes %.2f cm'%deviation)
def portraits():
    from PIL import Image
    for i in range(3):
        im=Image.open(OUT.parent/'Portraits'/('Caravan%d.png'%(i+1)))
        assert im.mode=='RGBA' and im.size==(640,640)
        a=np.array(im.getchannel('A'))
        y,x=np.nonzero(a>32);l,t=x.min(),y.min();r,b=x.max(),y.max()
        assert min(l,t,639-r,639-b)>=34 and max(r-l,b-t)>=518
        print(names[i],'painted bounds px',l,t,r,b)
if __name__=='__main__':
    r=files()
    for i in range(3):motion(i,r)
    if '--portraits' in sys.argv:portraits()
