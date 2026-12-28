"""Regenerate, compare and budget all 21 add-on assets and each base actor."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
from WitnessPose import *

if __name__=='__main__':
    expected=files()
    assert (SRC/'WitnessParts.inl').read_text()==metadata(expected)
    assert {x.stem for x in OUT.glob('witness_*.tri')}==set(expected)
    n=0
    for key,raw in expected.items():
        assert (OUT/(key+'.tri')).read_bytes()==raw
        assert re.fullmatch(rb'[0-9. \n-]+',raw)
        assert not re.search(rb'\.\d{4}',raw)
        colors,t=read(key)
        assert 0<len(t)<=9300 and len(raw)<1024*1024
        distinct=set(map(tuple,colors))
        assert len(distinct)<=10
        assert {c for c in distinct if c[0]==255}<={(255,53,92),(255,240,255)}
        assert ((255,53,92)in distinct)==(not key.endswith('lid'))
        assert np.isfinite(t).all()and abs(t).max()<=100
        cross0=np.cross(t[:,2]-t[:,0],t[:,1]-t[:,0])
        assert (cross0*cross0).sum(axis=1).min()>1e-9
        for tag,m,v,polys in models[key]:
            # Closed oriented primitives before the triangle winding conversion.
            a=np.array([[v[p[0]],v[p[j]],v[p[j+1]]] for p in polys for j in range(1,len(p)-1)])
            assert np.sum(np.cross(a[:,0],a[:,1])*a[:,2])>0
        n+=len(raw)
    print(len(expected),'files',n,'bytes')
    for i in range(7):
        for lo in [False,True]:
            before=sum(len(read(k)[0])for k in rig(i,lo,True).values())
            tri=draw=0
            for j,k in rig(i,lo).items():
                c,q=read(k)
                tri+=len(c)
                draw+=1+int((c==[255,53,92]).all(axis=1).any())
            assert tri<=((2400 if lo else 19000)if i>=4 else(1600 if lo else 12000)),(i,lo,tri)
            assert draw==(27 if not lo else(16 if i<4 else 20)),(i,lo,draw)
            print(FORMS[i],'far' if lo else'near',before,'to',tri,'draw',draw)
        limits=np.array([0.,0.])
        points=[np.unique(read(rig(i)[k])[1].reshape((-1,3)),axis=0) for k in (3,21,22)]
        for f in range(210):
            base=matrices(i,f,True)
            tuned=matrices(i,f)
            for k in (0,*range(4,17),19,20):
                for a,b in zip(base[k],tuned[k]):assert np.array_equal(a,b)
            for n0,k in enumerate((3,21,22)):
                p,r=tuned[k]
                v=points[n0]@r+p-(20,0,164)
                limits=np.maximum(limits,[np.linalg.norm(v,axis=1).max(),np.linalg.norm(v[:,1:],axis=1).max()])
        print('peak 3D / transverse extents',*limits.round(3))
        assert limits[0]<28 and limits[1]<25
