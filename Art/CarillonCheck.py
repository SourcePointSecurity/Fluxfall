"""Run through Blender 5.3. Check authored islands for actual intersections."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from collections import Counter
from mathutils.bvhtree import BVHTree
from Carillon import *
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

if __name__=="__main__":build();inspect(True)

def tree(n,p,t):
    verts=[];faces=[];lab=[]
    for l,m,v,f in models['carillon_'+n]:
        off=len(verts)
        verts.extend(add(p,rot(rot(rot(x,0,t[0]),1,t[1]),2,t[2])) for x in v)
        for z in f:
            for j in range(1,len(z)-1):
                faces.append((off+z[0],off+z[j],off+z[j+1]));lab.append((l,m))
    return BVHTree.FromPolygons(verts,faces,all_triangles=True),lab
def sweep():
    import itertools
    from math import asin,atan2
    hits=Counter()
    def band(a,b):
        for i,j in a[0].overlap(b[0]):hits[a[1][i],b[1][j]]+=1
    static=[tree(n,P[n],(0,0,0)) for n in ('plate','hull','spire')]
    near=[]
    for deg,height in [(45,-44), (45,-37),(45,-34)]+list(itertools.product((41,43,45,47,49),range(-30,10,3))):
        angle=-atan2(58,94)+asin((58+height)/(94**2+58**2)**.5)
        h=radians(deg)
        pos=P['leg']
        near.append(tree('leg',pos,(0,angle,h)))
        near.append(tree('foot',add(pos,rot(rot(P['foot'],1,angle),2,h)),(0,0,h)))
    for i in range(-23,24):
        b=tree('pendulum',P['pendulum'],(radians(i),0,0))
        for t in near:band(b,t)
    assert not hits,hits.most_common(4);print("Pendulum clear")
    crown=[]
    for i in range(0,360,5):
        a=radians(i)
        b=tree('bell',polar(123,a,385),(0,0,a))
        crown.append(b)
        for t in static:band(b,t)
        band(tree('crown',P['crown'],(0,0,a)),static[-1])
    assert not hits,hits.most_common(4);print("Rotor clear")
    for i in range(-20,15):
        yaw=44-(20+i)*10/34
        b=tree('arm_r',P['arm_r'],(0,radians(-i),radians(yaw)))
        for t in [static[0],*near,*crown]:band(b,t)
        if hits:
            raise AssertionError((i,hits.most_common(3)))
    print("Batons clear")
if __name__=='__main__':sweep()







