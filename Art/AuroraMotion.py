"""Run through Blender 5.3. Check authored islands for actual intersections."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from collections import Counter
from mathutils.bvhtree import BVHTree
from AuroraForge import *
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
        print(name,'islands',len(islands),'coplanar',len(flags))
        for g in islands[1:24]:
            tag,m,vs,_=g[0]
            print(tag,m,tuple(round(sum(q)/len(q),1) for q in zip(*vs)),len(g))
        for f,x in flags.most_common(6):print('Overlaps',f,round(x,2))
        vs=[v for _,m,vs,fs in parts for v in vs]
        print('Bounds',[(round(min(q),2),round(max(q),2)) for q in zip(*vs)])
        if strict:assert len(islands)==(2 if name.endswith('_iron') else 1) and not flags





from AuroraFit import *
def fromtri(rows):
    vs=[];fs=[]
    for c,a,b,d in rows:
        j=len(vs);vs.extend((a,b,d));fs.append((j,j+1,j+2))
    return BVHTree.FromPolygons(vs,fs,all_triangles=True)
@lru_cache(None)
def tree(name,p=A,r=A):
    return fromtri(world(read(name) if name in library else props(name),p,r))
def study(i):
    n=RIGS[i]
    frame=tree(n+'_frame')
    mods=[tree('prism'+str(j),(11,0,11) if j<5 else (5,-4.7,2.55)) for j in range(1,9)]
    pins=[tree(k,PIN[i]) for k in PINS]
    bad=Counter()
    for index,g in enumerate(groups(library[n+'_iron'],.005)):
        if not fromtri(tris(g)).overlap(frame):bad['iron support',index]+=1
    for k,g in enumerate(pins):
        if not g.overlap(frame):bad['pin contact',k]+=1
        if any(g.overlap(u) for u in mods):bad['pin module',k]+=1
    for j,u in enumerate(mods):
        if u.overlap(frame):bad['frame module',j]+=1
    for a in [0,4,10,16,26,30]:
        v=a/30
        for k,p,r,s in locations(i,v,v,pump=v,turn=v,charge=v,heat=v,signal=v,rare=i in RARE):
            if k.endswith('_frame') or k.endswith('_mag'):continue
            g=tree(k,p,r)
            if any(g.overlap(u) for u in mods):bad['mover module',k]+=1
            if any(g.overlap(u) for u in pins):bad['mover pin',k]+=1
            if not g.overlap(frame) and not k.endswith('_rocket'):bad['missing hinge',k]+=1
        hand=tree('hand_right',RIGHT)
        if any(hand.overlap(u) for u in pins):bad['right pin']+=1
        gun=receiver(i,t=v)
        w=add(gun[0],spin(RIGHT,gun[1]))
        def local(q):
            from mathutils import Vector,Euler
            p,r=gun
            M=Euler(tuple(-radians(t) for t in [r[2],r[0],-r[1]])).to_matrix().transposed()
            return tuple(M@Vector(sub(q,p)))
        u=fromtri((c,local(x),local(y),local(z)) for c,x,y,z in world(props('sleeve_right'),w,*sleeve(w,(6,28,-42))))
        if any(g.overlap(u) for g in pins):bad['right sleeve pin']+=1
        k,p,r=grip(i,v)
        hand=tree('hand_'+k,p,r)
        if any(hand.overlap(u) for u in pins):bad['left pin']+=1
        if any(hand.overlap(u) for u in mods):bad['left module']+=1
        w=add(gun[0],spin(p,gun[1]))
        u=fromtri((c,local(x),local(y),local(z)) for c,x,y,z in world(props('sleeve_left'),w,*sleeve(w,(6,-25,-42))))
        if any(g.overlap(u) for g in pins):bad['left sleeve pin']+=1
        if any(g.overlap(u) for g in mods):bad['left sleeve module']+=1
        q,b,show=magazine(v,i)
        if show:
            mag=tree(n+'_mag',q,b)
            if any(mag.overlap(u) for u in pins):bad['mag pin']+=1
            if any(mag.overlap(u) for u in mods):bad['mag module']+=1
    print(n,bad,flush=True)
    return not bad
if __name__=='__main__':
    build();inspect(True)
    if '--inspect' in sys.argv:sys.exit(0)
    assert all([study(i) for i in range(6)])

