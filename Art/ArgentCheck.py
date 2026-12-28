"""Run through Blender 5.3. Check authored islands for actual intersections."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from collections import Counter
from mathutils.bvhtree import BVHTree
from Argent import *
models=library
tris=triangles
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
                if area>.0005:flags[(str(plane),label,m,k,old)]+=area
            pool.append((m,label,t,bounds))
    return flags
def inspect(strict=False):
    for name,parts in models.items():
        islands=sorted(groups(parts,.005),key=len,reverse=True)
        flags=planes(parts)
        if flags or len(islands)!=(2 if name.endswith("_flex") else 1):print(name,'islands',len(islands),'coplanar',len(flags))
        for g in islands[2 if name.endswith('_flex') else 1:24]:
            tag,m,vs,_=g[0]
            print(tag,m,tuple(round(sum(q)/len(q),1) for q in zip(*vs)),len(g))
        for f,x in flags.most_common(6):print('Overlaps',f,round(x,2))
        vs=[v for _,m,vs,fs in parts for v in vs]
        
        if strict:assert len(islands)==(2 if name.endswith("_flex") else 1) and not flags






from ArgentFit import *
def tree(rows):
    vs=[];fs=[]
    for c,a,b,d in rows:
        j=len(vs)
        vs.extend([a,b,d]);fs.append((j,j+1,j+2))
    return BVHTree.FromPolygons(vs,fs,all_triangles=True)
def audit():
    pins=[tree(world(props(k),PIN[0])) for k in PINS]
    crown=ROOT/'Saved/Crown/Casting/Content/Models'
    focus=[tree(deserialize(data('focus'+str(j),crown if j>=5 and crown.exists() else SRC))) for j in range(1,7)]
    for i in range(3):
        sleeve=tree(readpart(key(i,'sleeve_left')))
        for item in focus:assert sleeve.overlap(item)
        for k in ('cast','cup','point'):
            palm=tree(readpart(key(i,'hand_'+k)))
            for step in range(11):
                finger=tree(world(readpart(key(i,'hand_'+k+'_index')),INDEX,(step*.2,step*1.2,0)))
                assert palm.overlap(finger)
        for step in range(31):
            meter=tree(world(readpart(key(i,'meter')),METER,(0,step*4-60,0)))
            assert sleeve.overlap(meter)
            assert all(not item.overlap(meter) for item in focus)
        for k,p,r in [('hand_right',RIGHT,A),('hand_trigger',add(RIGHT,TRIGGER),(0,-10,0))]:
            part=tree(world(readpart(key(i,k)),p,r))
            assert all(not pin.overlap(part) for pin in pins)
    print('Focus, dial, finger and badge tests passed')
if __name__=='__main__': build();inspect(True);audit()
