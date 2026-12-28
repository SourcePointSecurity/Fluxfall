"""Independent Blender collision & adjacency probes for the assembled Glassworks kit."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from GlassFit import *
from mathutils.bvhtree import BVHTree
from mathutils import Vector
from itertools import combinations
def bvh(tris,cutoff=1e9):
    points=[];polys=[]
    for _,*tri in tris:
        if min(p[0] for p in tri)>cutoff:continue
        j=len(points);points.extend(tri);polys.append((j,j+1,j+2))
    return BVHTree.FromPolygons(points,polys,all_triangles=True,epsilon=0)
def names(k):
    return [(label,m,j) for j,(label,m,pts,polys) in enumerate(library[k]) for poly in polys for _ in range(len(poly)-2)]
def collision(i,steps=18):
    # Recreate each moving assembly from disk before applying the isolated pose.
    summary=defaultdict(Counter)
    frozen=bvh(read(RIGS[i]+'_frame'))
    labels={k:names(k) for k,*_ in locations(i)}
    for j in range(steps+1):
        f=j/steps;nodes={}
        for k,p,r,s in locations(i,f):
            if not s or k.endswith('_mag'):continue
            nodes[k]=frozen if k.endswith('_frame') else bvh(world(read(k),p,r,(s,)*3))
        for a,b in combinations(nodes,2):
            hits=nodes[a].overlap(nodes[b])
            for h,t in hits:
                summary[a,b][labels[a][h][:2],labels[b][t][:2]]+=1
    approved={
        ('Guide','Upper shuttle'),
        ('Water jacket','Dashpot'),('Water jacket','Sleeve'),
        ('Sleeve','Sleeve'),('Block','Sleeve')}
    for (a,b),count in summary.items():
        print(a,b,count.most_common(12))
        assert not a.endswith('_round') and not b.endswith('_round')
        assert all((u[0],v[0]) in approved for u,v in count),(a,b,count)
    return summary
def loose(i):
    # Interior decals can be below the surface. Test largest disconnected solids separately.
    shape=list(assembled(i))
    facekeys=[]
    for k,*_ in locations(i):facekeys.extend((k,*p[:2],p[2] if not k.endswith('_round') else 0) for p in names(k))
    tree=bvh(shape)
    graph=defaultdict(set)
    for a,b in tree.overlap(tree):
        x,y=facekeys[a],facekeys[b]
        if x!=y:
            graph[x].add(y);graph[y].add(x)
    seen=set();islands=[]
    for key,index in zip(facekeys,range(len(facekeys))):
        if key in seen:continue
        left=[key];island=set()
        while left:
            x=left.pop()
            if x in seen:continue
            island.add(x);seen.add(x);left.extend(graph[x])
        islands.append((len(island),index,key))
    print('Islands',len(islands),'largest',sorted(islands,reverse=True)[:6])
    assert len(islands)==1+i,islands[:10]
    if i:assert min(islands)[2][0]=='hailstone_round'
if __name__=='__main__':
    build()
    for i in range(2):
        collision(i,3 if '--quick' in sys.argv else 24)
        if '--islands' in sys.argv:loose(i)

