"""Read exported pieces back in Blender and intersect them with cast equipment."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from SpellhandPose import *
from mathutils.bvhtree import BVHTree
from collections import Counter
def tree(q):return BVHTree.FromPolygons(q.reshape(-1,3).tolist(),np.arange(q.size//3).reshape(-1,3).tolist(),all_triangles=True)
def geometry():
    build()
    for name,parts in shapes.items():
        tri,rgb=mesh(name)
        s=next(i for i in range(3)if name in {key(i,j)for j in range(4)})
        checks=list(tris(parts))
        assert len(tri)==len(checks)
        assert np.max(np.abs(tri-np.array([(a,c,b)for _,a,b,c in checks])))<.000051
        assert np.array_equal(rgb,np.array([color(s,k) for k,*_ in checks]))
        assert len(set(map(tuple,rgb)))==(1 if name.endswith('_line') else 3)
        assert np.isfinite(tri).all()
        assert min(np.linalg.norm(np.cross(tri[:,1]-tri[:,0],tri[:,2]-tri[:,0]),axis=1))>.00001
        for label,k,v,fs in parts:
            E=Counter((i,j)for f in fs for i,j in zip(f,f[1:]+f[:1]))
            assert all(E[j,i]==E[i,j]==1 for i,j in E)
            signed=sum(dot(v[f[0]],cross(v[f[j]],v[f[j+1]])) for f in fs for j in range(1,len(f)-1))
            assert signed>0
            for f in fs:
                if len(f)<=4:continue
                a=np.array(v)[list(f)]
                n=np.cross(a[1:-1]-a[0],a[2:]-a[0])
                assert min(n@n.sum(0))>0,(name,label)
        print(name,len(tri),len(parts),'closed solids',flush=True)
def bounds(q):
    q=q.reshape(-1,3)
    return q.min(0),q.max(0)
def separated(a,b):return np.any(a[0]>b[1])or np.any(a[1]<b[0])
def blockers(v):
    w,index,flex,sleeve=hand(v)
    yield from list(figures(v))[:4]
    for n in range(1,9):yield 'focus%d'%n,sleeve
    unit=sleeve[1]/np.linalg.norm(sleeve[1],axis=1)[:,None]
    pin=apply(sleeve,np.array([-3.6,-1.76,7.95])),axes(18,0,24)@unit
    for id in ['nacre','anvil','weaver']:
        for extra in ('','_aureate'):
            stem='raidmark_'+id+'_'
            yield stem+'base'+extra,pin
            yield stem+'dial'+extra,compose(pin,TR((0,0,.5),(0,137,0)))
def mounted(v):
    return [apply(t,mesh(key(int(v[0]),i))[0])for i,t in enumerate(cast(v))]
def check(quick):
    geometry()
    bad=Counter()
    num=0
    @lru_cache(maxsize=48)
    def cache(n):
        q,_=mesh(n)
        return bounds(q),tree(q)
    for s in range(3):
        for h in range(3):
            for t in ([24,35,46] if quick else list(range(20,48,2))):
                for still in [0,1]:
                    for fov in ([94]if quick else [47,63,94]):
                        v=native()[s,h+10,0,still,fov,t]
                        parts=mounted(v)
                        assert not tree(parts[1]).overlap(tree(parts[2]))
                        p=np.vstack(parts[:3])
                        for n,(a,r)in blockers(v):
                            num+=1
                            b,tr=cache(n)
                            q=(p-a)@np.linalg.inv(r)
                            if separated(b,bounds(q)):continue
                            if tree(q).overlap(tr):bad[s,n]+=1
    for s in range(3):
        for t in (24,31,37,42,46):
            for k in range(8):
                for still in [0,1]:
                    for fov in [47,63,94]:
                        v=native()[s,k,0,still,fov,t]
                        p=np.vstack(mounted(v)[:3])
                        for n,(a,r) in list(figures(v))[:6]:
                            num+=1
                            b,tr=cache(n)
                            q=(p-a)@np.linalg.inv(r)
                            if separated(b,bounds(q)):continue
                            if tree(q).overlap(tr):bad[s,n]+=1
    print('glove/focus/wrist',num,'overlaps',bad,flush=True)
    num=0
    for i,base in enumerate(loadout()):
        for n in arsenal(i,base):
            b,tr=cache(n)
            for s in range(3):
                for t in ([36] if quick else [24,32,40,46]):
                    for ads in [0,1]:
                        a,r=weapon(i,t/80,ads)
                        for k in ([1]if quick else [0,1,3,8,9,12]):
                            v=native()[s,k,int(i==35),0,68 if ads else 94,t]
                            q=(np.vstack(mounted(v))-a)@r.T
                            num+=1
                            if separated(b,bounds(q)):continue
                            if tree(q).overlap(tr):bad[s,n]+=1
    print('57 weapon families, tests',num,'overlaps',bad,flush=True)
    assert not bad
if __name__=='__main__':check('--quick' in sys.argv)
