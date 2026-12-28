"""Run through Blender 5.3. Check authored islands for actual intersections."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from collections import Counter
from mathutils.bvhtree import BVHTree
from Prismforge import *
def groups(prims,tolerance=.0001):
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
def check(strict=False):
    build();errors=[]
    for name,parts in library.items():
        islands=sorted(groups(parts),key=len,reverse=True)
        if len(islands)==1:continue
        failed=Counter(g[0][0]+' '+g[0][1]+'('+str(len(g))+')' for g in islands[1:])
        print(name,sum(failed.values()),dict(failed),[(g[0][0],tuple(round(v) for v in g[0][2][0])) for g in islands[1:4]])
        errors.append(name)
    if strict:assert not errors,errors
    print('Disconnected meshes',len(errors))
if __name__=='__main__':check('--strict' in sys.argv)
