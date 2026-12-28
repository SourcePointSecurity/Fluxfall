
"""Check connected sockets, eye line, optional cuirass and device clearance."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from SunprintMotion import *
from mathutils import Matrix,Vector,Quaternion
from mathutils.bvhtree import BVHTree
from collections import Counter
ROOT=next(p for p in HERE.parents if (p/'Content/Models/hand_trigger.tri').exists())
PLATES=10
print('Checking', PLATES, 'armor silhouettes')
def bvh(triples):
    v=[];ix=[]
    for t in triples:
        a=len(v);v.extend(t);ix.append((a,a+1,a+2))
    return BVHTree.FromPolygons(v,ix,all_triangles=True)
@lru_cache(None)
def plate_geo(k):
    def tri():
        for row in (ROOT/'Content/Models'/('plate%d.tri'%k)).read_text().splitlines():
            f=list(map(float,row.split()));yield [add((5.5,0,-26),f[j:j+3]) for j in (3,9,6)]
    return bvh(tri())
@lru_cache(None)
def data(k):
    v=[];f=[]
    for tag,mat,pts,faces in models[k]:
        b=len(v);v.extend(Vector(p)for p in pts)
        for face in faces:f.extend((b+face[0],b+face[i],b+face[i+1])for i in range(1,len(face)-1))
    return v,f
def tree(k,t):
    v,f=data(k);p,q=t
    m=Matrix.Translation(Vector(p))@Quaternion((q[3],*q[:3])).to_matrix().to_4x4()
    return BVHTree.FromPolygons([m@a for a in v],f,all_triangles=True)
def check(i,m,N):
    bad=Counter();flags=Counter()
    for h in range(N):
        transforms=world(sample(i,m,h/N))
        a=[tree(key(i,j),tr) for j,tr in enumerate(transforms)if m or j<11]
        for j in range(1,len(a)):
            if j==10:continue
            if not a[j].overlap(a[parents[j]]):bad['gap',j]+=1
        for j in range(len(a)):
            if j!=10 and a[10].overlap(a[j]):bad['device',j]+=1
            if j<=7 and not m and j in (1,3,4,6,7) and any(a[j].overlap(plate_geo(k))for k in range(1,PLATES+1)):
                bad['plate',j]+=1
        for j in (1,2,3,4,5,6,7,8,9):
            for k in range(j):
                if (k<=1 and j in (3,4,6,7)) or (j in (8,9) and 1<=k<=7):
                    if a[j].overlap(a[k]):flags[k,j]+=1
    print(roster[i],m,'hard',bad,'soft',flags,flush=True)
    return not bad and not flags
if __name__=='__main__':
    build()
    passed=all([check(i,j,[240,84,132][j] if '--full' in sys.argv else 12)for i in range(2)for j in range(3)])
    if '--strict' in sys.argv:assert passed
