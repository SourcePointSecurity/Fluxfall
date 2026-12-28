"""Run through Blender 5.3. Check authored islands for actual intersections."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from collections import Counter
from mathutils.bvhtree import BVHTree
from SlipstreamPose import *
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

def scan():
    for name,parts in models.items():
        islands=sorted(groups(parts,.012),key=len,reverse=True)
        flags=planes(parts)
        forms=set()
        for tag,m,vs,fs in parts:
            for f in fs:
                ns=[unit(cross(sub(vs[a],vs[f[j-1]]),sub(vs[f[j-2]],vs[f[j-1]]))) for j,a in enumerate(f)]
                if any(dot(z,ns[0])<0 for z in ns):forms.add((tag,m))
        if flags or len(islands)>1 or forms:
            print(name, 'loose',len(islands)-1,'planes',len(flags),'concave',forms)
            for g in islands[1:4]:
                tag,m,vs,_=g[0];print(' ',tag,m,tuple(round(sum(q)/len(q),1) for q in zip(*vs)),len(g))
            for k,f in flags.most_common(2):print('  overlap',k,int(f))
if __name__=='__main__':build();scan()

def rotor_test():
    from mathutils import Matrix,Vector
    for t in [3,8,20]:
        for n in range(3):
            def cloud(k):
                pts=[];tri=[];label=[]
                for l,m,v,f in models[asset(t,n,mapping[k])]:
                    off=len(pts);pts+=v
                    for q in f:
                        for j in range(1,len(q)-1):
                            tri.append((off+q[0],off+q[j],off+q[j+1]))
                            label.append((l,m))
                return [Vector(p) for p in pts],tri,label
            def xf(p):
                (x,y,z),(a,b,c),scale,_=p
                return Matrix.Translation((x,y,z))@Matrix.Rotation(radians(b),4,'Z')@Matrix.Rotation(-radians(a),4,'Y')@Matrix.Rotation(-radians(c),4,'X')
            def tree(k):
                pts,fs,lab=cloud(k)
                return BVHTree.FromPolygons(pts,fs,all_triangles=True),lab
            housing,name=tree(4)
            if not n:duct,lab=tree(8)
            vs,faces,tags=cloud(2)
            issue=Counter()
            for f in range(1,151,2):
                P=poses()[t,n,f]
                for j in range(2):
                    for k in ([4,8+j] if n==0 else [4]):
                        other,ln=(housing,name) if k==4 else (duct,lab)
                        m=xf(P[k]).inverted()@xf(P[j+2])
                        blades=BVHTree.FromPolygons([m@p for p in vs],faces,all_triangles=True)
                        for i,b in blades.overlap(other):
                            if tags[i][0]=='Impeller':issue[(k,ln[b])]+=1
            assert not issue,(t,n,issue.most_common(5))
            print('fan',t,n,'clear')
if __name__=='__main__':rotor_test()
