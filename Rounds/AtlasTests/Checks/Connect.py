"""Check mechanical contact in the exported local mesh sets, at their native pose samples."""
from pathlib import Path
from mathutils.bvhtree import BVHTree
from mathutils import Matrix
from math import radians
import csv,numpy as np,sys
here=Path(__file__).resolve().parent
models=here.parent/'Runtime/Content/Models' if '--' not in sys.argv else Path(sys.argv[sys.argv.index('--')+1])
def load(p):
    return np.loadtxt(p)[:,3:].reshape(-1,3,3)[:,[0,2,1]]
def tree(q):
    return BVHTree.FromPolygons(q.reshape(-1,3).tolist(),np.arange(q.shape[0]*3).reshape(-1,3).tolist(),all_triangles=True,epsilon=.003)
def components(q):
    # Split the triangle soup into connected surface regions by shared position.
    seen={};parent=list(range(len(q)))
    def find(i):
        while parent[i]!=i:
            parent[i]=parent[parent[i]];i=parent[i]
        return i
    for i,f in enumerate(q):
        for v in f:
            key=tuple(v)
            if key in seen:parent[find(i)]=find(seen[key])
            else:seen[key]=i
    clusters={}
    for i in range(len(q)):clusters.setdefault(find(i),[]).append(i)
    return [q[p] for p in clusters.values()]
def seams(file):
    cells=components(load(file))
    meshes=[tree(q) for q in cells]
    lo=np.array([q.min(axis=(0,1)) for q in cells])
    hi=np.array([q.max(axis=(0,1)) for q in cells])
    adjacency=[set() for q in cells]
    for i,m in enumerate(meshes):
        hit=np.all((lo[i]-hi<.035)&(lo-hi[i]<.035),axis=1)
        for j in np.flatnonzero(hit[:i]):
            if m.overlap(meshes[j]):adjacency[i].add(j);adjacency[j].add(i)
    top=np.argmax(np.prod(hi-lo,axis=1))
    visited=set()
    def assemble(start):
        stack=[start];indices=[]
        while stack:
            j=stack.pop()
            if j not in visited:
                visited.add(j);indices.append(j);stack+=list(adjacency[j])
        return np.concatenate([cells[i] for i in indices])
    links=[]
    primary=assemble(top)
    outer=tree(primary)
    for j in range(len(cells)):
        if j in visited:continue
        region=assemble(j)
        points=np.unique(region.reshape(-1,3),axis=0)
        gap=1.e6
        for v in points:
            q,n,idx,d=outer.find_nearest(v)
            if np.dot(n,v-q)<-.05:gap=0.;break
            gap=min(gap,d)
        if gap>.12:
            center=(points.max(0)+points.min(0))*.5
            links.append(f'{len(region)}t @ {np.round(center,1).tolist()} gap={gap:.2f}')
    return links
count=0
for p in sorted(models.glob('atlas_*.tri')):
    groups=seams(p)
    print(p.stem,len(groups),*groups[:32],sep=' | ',flush=True)
    assert not groups,p
    count+=1
assert count==9
print('PASS contact topology on all nine exported bodies')
