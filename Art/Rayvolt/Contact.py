"""Check mechanical contact in the exported local mesh sets, at their native pose samples."""
from pathlib import Path
from mathutils.bvhtree import BVHTree
from mathutils import Matrix
from math import radians
import io,zlib,csv,numpy as np,sys
here=Path(__file__).resolve().parent
models=here.parents[1]/'Content/Models'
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
        if gap>.11:
            center=(points.max(0)+points.min(0))*.5
            links.append(f'{len(region)}t @ {np.round(center,1).tolist()} gap={gap:.2f}')
    return links
def contacts(low):
    flat=list(csv.DictReader(io.StringIO(zlib.decompress((here/'Rig.z').read_bytes()).decode('utf8'))))
    geo=[load(models/('rayvolt_'+r['key']+('_lo' if low else '')+'.tri')) for r in flat[:31]]
    missing={};maxgap={}
    frames=[1,7,18,39,54,55,61,68,74,86,95,97,100,109,158,183,189,196,
            200,206,213,235,249,268,281,286,299,327,350,357,358,366,381,404,462,488,505,548]
    if '--full' in sys.argv:frames=range(1,572)
    for t in frames:
        maps=[];meshes=[];coords=[]
        for j,row in enumerate(flat[(t-1)*31:t*31]):
            k=int(row['parent'])
            rot=lambda key,axis,sign:Matrix.Rotation(sign*radians(float(row[key])),4,axis)
            local=Matrix.Translation([float(row[x]) for x in 'xyz'])@rot('yaw','Z',1)@rot('pitch','Y',-1)@rot('roll','X',-1)
            pose=maps[k]@local if k>=0 else local;maps.append(pose)
            q=geo[j]@np.array(pose)[:3,:3].T+np.array(pose)[:3,3]
            coords.append(q)
            m=tree(q);meshes.append(m)
            if k>=0 and not m.overlap(meshes[k]):
                gap=min(meshes[k].find_nearest(v)[3] for v in np.unique(q.reshape(-1,3),axis=0))
                name=f"{j} {row['key']}"
                missing.setdefault(name,[]).append(t)
                maxgap[name]=max(maxgap.get(name,0.),gap)
    for key,r in missing.items():print('low' if low else 'near',key,'missing',len(r),'gap',round(maxgap[key],2),'frames',r[:7])
    assert not missing,missing
    print('contacts',len(frames)*30,'missing',sum(map(len,missing.values())),'low',low)
if '--seams' in sys.argv:
    count=0
    for file in sorted(models.glob('rayvolt_*.tri')):
        groups=seams(file)
        if groups:print(file.stem,*groups,sep=' | ',flush=True)
        count+=len(groups)
    print('seam candidates',count,flush=True)
    assert count==0,count
if '--contacts' in sys.argv:
    for i in [False,True]:contacts(i)
