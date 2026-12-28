"""Run through Blender 5.3. Check authored islands for actual intersections."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from collections import Counter
from mathutils.bvhtree import BVHTree
from Rootwake import *
def groups(prims,tolerance=.035):
    bvh=[];bounds=[]
    root=list(range(len(prims)))
    def find(i):
        while i!=root[i]:
            root[i]=root[root[i]];i=root[i]
        return i
    for j,(tag,m,vs,fs) in enumerate(prims):
        tris=[(a[0],a[k],a[k+1]) for a in fs for k in range(1,len(a)-1)]
        tree=BVHTree.FromPolygons(vs,tris,all_triangles=True,epsilon=tolerance)
        bound=[(min(a)-tolerance,max(a)+tolerance) for a in zip(*vs)]
        for i in range(j):
            if find(i)==find(j):continue
            if any(a>d or b<c for (a,b),(c,d) in zip(bound,bounds[i])):continue
            if tree.overlap(bvh[i]):root[find(j)]=find(i)
        bvh.append(tree);bounds.append(bound)
    return [[v for i,v in enumerate(prims) if find(i)==k] for k in sorted(set(map(find,range(len(prims)))))]
from collections import defaultdict
def polyclip(p,a,b):
    def side(v):return (b[0]-a[0])*(v[1]-a[1])-(b[1]-a[1])*(v[0]-a[0])
    q=[]
    for k,u in enumerate(p):
        v=p[k-1];s,t=side(v),side(u)
        if s*t<0:
            q.append(add(v,mul(sub(u,v),s/(s-t))))
        if t>=0:q.append(u)
    return q
def planes(parts):
    groups=defaultdict(list)
    for prim in parts:
        for m,a,c,b in tris([prim]):
            n=unit(cross(sub(b,a),sub(c,a)))
            plane=tuple(round(v,6) for v in n)+(round(dot(n,a),3),)
            groups[plane].append((m,prim[0],a,b,c))
    flags=Counter()
    for plane,items in groups.items():
        if len(set(m for m,*_ in items))<2:continue
        j=max(range(3),key=lambda i:abs(plane[i]))
        swap=(j%2==1) != (plane[j]<0)
        pool=[]
        for m,label,*triangle in items:
            t=[v[:j]+v[j+1:] for v in triangle]
            if swap:t.reverse()
            bounds=[(min(s),max(s)) for s in zip(*t)]
            for old,k,r,rect in pool:
                if old==m or any(a>=d or b<=c for (a,b),(c,d) in zip(bounds,rect)):continue
                q=t
                for h,v in enumerate(r):
                    q=polyclip(q,r[h-1],v)
                    if not q:break
                area=sum(v[1]*q[h-1][0]-v[0]*q[h-1][1] for h,v in enumerate(q))*.5
                if area>.03:flags[(str(plane),label,m,k,old)]+=area
            pool.append((m,label,t,bounds))
    return flags
def inspect(strict=False):
    for name,parts in models.items():
        islands=sorted(groups(parts,.012),key=len,reverse=True)
        flags=planes(parts)
        print(name,'islands',len(islands),'coplanar',len(flags))
        for g in islands[1:24]:
            tag,m,vs,_=g[0]
            print(tag,m,tuple(round(sum(q)/len(q),1) for q in zip(*vs)),len(g))
        for f,x in flags.most_common(6):print('Overlaps',f,round(x,2))
        vs=[v for _,m,vs,fs in parts for v in vs]
        print('Bounds',[(round(min(q),2),round(max(q),2)) for q in zip(*vs)])
        if strict:assert len(islands)==1 and not flags



from mathutils import Matrix,Vector
from functools import lru_cache
@lru_cache(None)
def data(n):
    verts=[];faces=[];lab=[]
    for l,m,v,f in models['rootwake_'+n]:
        off=len(verts)
        verts.extend(Vector(p) for p in v)
        for z in f:
            for j in range(1,len(z)-1):
                faces.append((off+z[0],off+z[j],off+z[j+1]));lab.append(l)
    return verts,faces,lab
@lru_cache(72)
def tree(n,p,t):
    v,f,lab=data(n)
    m=Matrix.Identity(3)
    for i,a in t:m=Matrix.Rotation(a,3,'XYZ'[i]) @ m
    pos=Vector(p)
    return BVHTree.FromPolygons([m@x+pos for x in v],f,all_triangles=True),lab
def sweep(animated=False):
    from random import Random
    rnd=Random(140)
    hits=Counter();trial={}
    cases=[dict(pitch=p,arm=w,roll=r,bob=b,stride=s,lift=l,aim=r*2,tilt=14) for p in (0,30,62) for w in (0,-1,1) for r in (-7,7) for b,s,l in [(-8,-6,15),(8,6,-15)]]
    cases.extend(dict(pitch=rnd.uniform(0,62),arm=rnd.uniform(-1,1),roll=rnd.uniform(-7,7),bob=rnd.uniform(-8,8),stride=rnd.uniform(-6,6),lift=rnd.uniform(-15,15),aim=rnd.uniform(-14,14),tilt=rnd.uniform(-14,14)) for _ in range(34))
    for i in range(24):
        cases.append(dict(pitch=[62*((i+j)%2) for j in range(6)] if i<8 else [rnd.uniform(0,62) for _ in range(6)],
            roll=7*(-1)**(i//2),eye_roll=7*(-1)**(i//2),aim=12*(-1)**i,tilt=12*(-1)**(i//4),arm=(-1,1),lift=15,stride=6))
    if animated:
        from RootStudio import act
        cases.extend(act(f) for f in range(1,241))
    gaps=Counter()
    for index,params in enumerate(cases):
        rig=pose(**params)
        geo=[tree(n,p,t) for n,p,t,_ in rig]
        for i,j in enumerate([None,0,0]+[1]*6+[0,9,0,11]+[v for k in range(4) for v in (0,13+k*2)]):
            if j is not None and not geo[i][0].overlap(geo[j][0]):gaps[(i,j)]+=1
        for i,(n,p,t,_) in enumerate(rig):
            if n=='foot':assert abs(p[2]-85-params.get('sink',0)-max(0,params['lift']*((-1)**((i-14)//2))))<1e-5
            for j in range(i):
                m=rig[j][0]
                if (m,n) in [('hull','ring'),('hull','eye'),('hull','arm'),('hull','leg'),('ring','petal'),('leg','foot'),('arm','whip')]:continue
                a,b=geo[i],geo[j]
                for q,v in a[0].overlap(b[0]):
                    key=(n,a[1][q],m,b[1][v])
                    hits[key]+=1
                    trial.setdefault(key,index)
    print('sweep',len(cases),'frames',len(hits),'pairs')
    for k,v in sorted(hits.items()):print(k,v,'at',trial[k])
    print('joint gaps',gaps)
    return not hits and not gaps




def sight():
    # Project the actual lamp faces through the complete assembly from ground-height cameras.
    # Test the center of each closed pod and the visible annulus either side of the pupil.
    count=total=0
    for pitch in (0,62):
        for r in (-7,0,7):
            R=pose(pitch=pitch,roll=r,arm=1)
            geo=[tree(n,p,t) for n,p,t,_ in R]
            for radius in (750,1400,2300):
                for heading in (-20,0,20):
                    origin=Vector(polar(radius,radians(heading),162))
                    ids=[2] if pitch else range(3,9)
                    for j in ids:
                        n,p,t,f=R[j]
                        for dy in (-9,0,9):
                            goal=Vector(add(p,f((36,dy*2,0) if pitch else (88,dy,-26))))
                            ray=(goal-origin).normalized()
                            flag=False
                            nearest=1e10
                            for i,(b,labs) in enumerate(geo):
                                loc,norm,idx,d=b.ray_cast(origin,ray)
                                if loc is None or d>=nearest:continue
                                nearest=d
                                flag=i==j and labs[idx] in ('Nectar','Iris','Pupil','Slit','Reflection')
                            count+=int(flag);total+=1
                            assert flag or dy!=0,(pitch,r,radius,heading,j)
    print('Visibility',count,'/',total)
    assert count>.96*total

if __name__=='__main__':
    build();inspect(True)
    assert sweep('--motion' in sys.argv)
    sight()
