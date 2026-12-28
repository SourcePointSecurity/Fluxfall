"""Blender background CPU. Projection, critical volume and cast QA for the actual runtime .tri."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from PursuitPose import *
from mathutils import Vector
from mathutils.bvhtree import BVHTree

def tree(q):
    return BVHTree.FromPolygons(q.reshape((-1,3)).tolist(),np.arange(q.size//3).reshape((-1,3)).tolist(),all_triangles=True)
def audit():
    build()
    from collections import Counter
    for k,q in models.items():
        sections=np.loadtxt(OUT/(k+'.tri'))
        assert len(sections)<=9300 and sections.shape[1]==12 and np.isfinite(sections).all()
        assert np.max(np.abs(sections[:,3:]))<=100 and (sections[:,0:3].max(axis=1)<=255).all()
        idx=0
        for l,m,v,faces in q:
            c=Counter()
            for f in faces:
                for j,i in enumerate(f):c[(i,f[(j+1)%len(f)])]+=1
                w=[cross(sub(v[f[i]],v[f[0]]),sub(v[f[i+1]],v[f[0]])) for i in range(1,len(f)-1)]
                assert min(dot(w[0],z) for z in w)>1e-7,(k,l,m,f)
            assert all(c[(b,a)]==count==1 for (a,b),count in c.items())
            vol=0
            for m,a,b,d in tris([(l,m,v,faces)]):
                flat=sections[idx];idx+=1
                assert np.max(np.abs(flat[3:]-np.array(a+b+d)))<.000501
                A,B,D=flat[3:].reshape((3,3))
                vol+=dot(A,cross(D,B))
                assert dot(cross(sub(A,B),sub(A,D)),cross(sub(A,B),sub(A,D)))>.00001
            assert vol>0
        assert idx==len(sections)
    print(len(models),'casts pass Blender readback')
def interlocks():
    # A collar may contour around its axle without triangles intersecting.
    for t in range(2):
        for key in KEY:
            data=models[asset(t,0,KEY.index(key))]
            casts=[(np.array(v),BVHTree.FromPolygons(v,faces))for l,m,v,faces in data]
            group=list(range(len(casts)))
            for i,(v,g) in enumerate(casts):
                for j,(vv,h) in enumerate(casts[:i]):
                    if g.overlap(h):
                        u,w=group[i],group[j]
                        group=[u if k==w else k for k in group]
            from collections import Counter
            main=Counter(group).most_common()[0][0]
            for g in sorted(set(group)-{main}):
                members=[data[i]for i,a in enumerate(group)if g==a]
                q=np.concatenate([v for l,m,v,f in members])
                gap=min(h.find_nearest(tuple(x))[3] for i,(_,h) in enumerate(casts)if group[i]==main for x in q)
                assert gap<.045,(t,key,round(gap,2),members[0][:2],len(members),np.round(q.mean(axis=0),1))
def sight(t,n,frameset):
    pts=np.array([[0.,0.,35+43*i-85] for i in range(4)])
    radius=np.array([39.,39.,39.,28.])
    ct=passed=lit=blocked=cases=0
    by={}
    drift=0;worst=999;stats={}
    for f in frameset:
        geometry=list(pose(t,n,f))
        head=4 if n else 5
        labels=[];lamps=[]
        for k,c,q in geometry:
            labels.extend([k]*len(c))
            lamps.extend((c==[255,53,92]).all(axis=1))
            if k==head:light=np.unique(q[c[:,0]==255].reshape((-1,3)),axis=0)
        drift=max(drift,np.linalg.norm(light-pts[3],axis=1).max())
        mesh=tree(np.concatenate([q for k,c,q in geometry]))
        for d in ((150,345,800) if not n else (850,1550,3200)):
            for a in (-32,-16,0,16,32):
                for z in (106,166):
                    eye=np.array([d*cos(radians(a)),d*sin(radians(a)),z-85])
                    ray=light-eye;ray/=np.linalg.norm(ray,axis=1)[:,None]
                    rng=(pts-eye)@ray.T
                    miss=np.linalg.norm((pts-eye)[:,None,:]-rng[:,:,None]*ray[None,:,:],axis=2)
                    win=np.argmin(np.where((miss<radius[:,None])&(rng>0),rng,np.inf),axis=0)
                    ct+=len(win);passed+=np.sum(win==3)
                    by[d,z]=by.get((d,z),np.zeros(2))+np.array([np.sum(win!=3),len(win)])
                    v=Vector(pts[3]-eye)
                    p,_,i,_=mesh.ray_cast(Vector(eye),v.normalized(),v.length+28)
                    if i is None or labels[i]!=head:
                        assert d<=345 and z==106,(t,n,d,z,f)
                        blocked+=1
                        tag='none' if i is None else labels[i]
                        stats.setdefault(tag,(d,a,z,f))
                    hits=0
                    for q in light:
                        v=Vector(q-eye)
                        p,_,i,_=mesh.ray_cast(Vector(eye),v.normalized(),v.length+1)
                        if i is not None and labels[i]==head and lamps[i]:hits+=1
                    lit+=hits>0;cases+=1;worst=min(worst,hits)
    print('Family',t,'Tier',n,'Critical',passed,'/',ct,'Drift',round(drift,2),'Lamp visible',lit,'/',cases,'Axis obscured',blocked,stats)
    assert drift<28 and passed==ct and lit>=cases*.98 and blocked<cases*.019 and all(d<=345 and h==106 for d,a,h,f in stats.values())
def shell():
    for t in range(2):
        for n in range(3):
            gap=1e4;over={}
            for f in range(1,211):
                G=list(pose(t,n,f))
                for k,c,q in G:
                    if k in (0,1,8,9):gap=min(gap,q[:,:,2].min()+85)
                head=None if n else tree(G[5][2])
                chest=tree(G[4][2])
                for k in ((0,1,2,3) if n else (0,1,2,3,5)):
                    if not chest.overlap(head if k==5 else tree(G[k][2])):
                        over.setdefault('loose'+str(k),[]).append((0,f))
                if n: continue
                for k in (10,11):
                    arm=tree(G[k][2])
                    q=arm.overlap(head);b=arm.overlap(chest)
                    if len(q)>0:over.setdefault('helmet',[]).append((len(q),f))
                    if b and f in (1,47,75):
                        def names(j):
                            return [l for v in models[asset(t,n,PART[j])]for l in [v[0]] for p in tris([v])]
                        armNames=names(k);chestNames=names(4)
                        print('Overlap',f,k,{(armNames[u],chestNames[v])for u,v in b})
                    if len(b)>0:over.setdefault('chest',[]).append((len(b),f))
            print('Body',t,n,'min sole',round(gap,4),'crossing',[(kind,len(m),max(m))for kind,m in over.items()])
            assert gap>-.12 and not over
build()
if '--shell' in sys.argv:shell()
audit()
if '--fit' in sys.argv:interlocks()
for t in range(2):
    for n in range(3):
        sight(t,n,[1,14,23,40,49,71,75,77,78,79,80,82,85,87,112,129,133,137,141,143,145,157,185,203])
