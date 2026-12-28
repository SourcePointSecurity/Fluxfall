"""Run through Blender 5.3. Check authored islands for actual intersections."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from collections import Counter
from mathutils.bvhtree import BVHTree
from Maelstrom import *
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
from MaelstromPlanes import check as planes
def inspect(strict=False):
    for name,parts in models.items():
        islands=sorted(groups(parts,.012),key=len,reverse=True)
        flags=planes(parts)
        if flags or len(islands)>1:print(name,'islands',len(islands),'coplanar',len(flags))
        for g in islands[1:24]:
            tag,m,vs,_=g[0]
            print(tag,m,tuple(round(sum(q)/len(q),1) for q in zip(*vs)),len(g))
        for f,x in flags.most_common(6):print('Overlaps',f,round(x,2))
        vs=[v for _,m,vs,fs in parts for v in vs]
        pass
        if strict:assert len(islands)==1 and not flags
if __name__=='__main__':
    build()
    inspect('--strict' in sys.argv)
