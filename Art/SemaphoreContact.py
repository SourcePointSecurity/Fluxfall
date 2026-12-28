"""Blender BVH tests for solid joins and moving part clearance."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from SemaphoreCheck import *
from mathutils.bvhtree import BVHTree
def tree(t):
    return BVHTree.FromPolygons(t.reshape((-1,3)).tolist(),np.arange(t.size//3).reshape((-1,3)).tolist(),all_triangles=True)
def inspect():
    build()
    for name,items in models.items():
        pieces=[];offset=0
        for part in items:
            label,mat,verts,faces=part
            count=sum(len(face)-2 for face in faces)
            pieces.append(tree(soup(name)[1][offset:offset+count]))
            offset+=count
        reached={0};todo=[0]
        for k in todo:
            for j,q in enumerate(pieces):
                if j not in reached and q.overlap(pieces[k]):
                    reached.add(j);todo.append(j)
        missing=[(j,p[:2])for j,p in enumerate(items)if j not in reached]
        print(name,'islands',missing)
        if '--strict'in sys.argv:assert not missing
    for i in range(3):
        hits={}
        for f in sorted(set(range(0,360,6))|set(range(300,336))):
            parts=[]
            for j,(key,q)in enumerate(zip(keys(i),frames(i,f))):
                if not q[0]:continue
                t=tree(pose(soup(key)[1],q))
                for n,other in parts:
                    if other.overlap(t):hits.setdefault((n,j),[]).append(f)
                parts.append((j,t))
        print(i,'collisions',[(k,len(v),min(v),max(v))for k,v in hits.items()])
        if '--strict'in sys.argv:assert not hits
if __name__=='__main__':inspect()
