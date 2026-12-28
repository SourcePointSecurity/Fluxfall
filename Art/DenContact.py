"""Blender BVH QA against final parsed gameplay geometry."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
from DenPoses import *
from mathutils.bvhtree import BVHTree
from mathutils import Vector
from itertools import combinations
from collections import Counter
@lru_cache(None)
def range3(n):return np.arange(3*n).reshape(-1,3).tolist()
def tree(q):return BVHTree.FromPolygons(q.reshape(-1,3).tolist(),range3(len(q)),all_triangles=True)
def study(actor,far,steps):
    loose=Counter();pierce=Counter();crossed=Counter()
    seen=0;hidden=Counter();off=Counter();muzzle=Counter()
    legs=6 if actor==2 else 4
    for t in steps:
        meta,levels,tip,pose0=pose(actor,t)
        f=list(fig(actor,t,far))
        meshes={j:tree(p)for j,p,c in f}
        mated=set()
        for a,b in combinations(meshes,2):
            ov=meshes[a].overlap(meshes[b])
            if ov:
                mated|={a,b}
                if a>=8 and b<8+legs*3 and (a-8)//3!=(b-8)//3:crossed[a,b,t]+=1
                if a in (1,2,3) and b>3:pierce[a,b]+=1
                if a==0 and b in (2,3):pierce[a,b]+=1
        for j in set(meshes)-mated:loose[j]+=1
        allq=tree(np.concatenate([q for j,q,c in f]))
        which=np.repeat(np.arange(len(joints(actor))),[len(q)for j,q,c in f])
        # From directly in front of its attention, then also slightly high and off-axis.
        eyeBasis=matrix(pose0[1])
        for a,b in ((0,0),(0,22),(-15,23),(15,23)):
            look=deform(eyeBasis,np.array([cos(radians(a))*400,sin(radians(a))*400,400*math.tan(radians(b))]))
            for j in (2,3):
                center=deform(matrix(pose0[j]),np.array([2.45,0,0]))
                _,_,index,_=allq.ray_cast(Vector(look),Vector(center-look))
                owner=which[index] if index is not None else -1
                if owner!=j:
                    dest=hidden if a==0 else off
                    dest[j,int(owner)]+=1
                seen+=1
        if meta[3]>.85 or meta[4]>.75:
            _,_,index,d=allq.ray_cast(Vector(tip)+Vector((100,0,0)),Vector((-1,0,0)))
            if index is not None and d<99:muzzle[int(which[index])]+=1
    print('LOD',actor,int(far),'steps',len(steps),'rays',seen)
    print('Detached',loose,'crossed legs',crossed)
    print('Other facial contacts',pierce)
    print('Hidden front',hidden,'angle',off,'beam starts inside',muzzle)
    if '--strict' in sys.argv:
        assert not loose and not hidden and not muzzle and not crossed
if __name__=='__main__':
    step=1 if '--all' in sys.argv else 5 if '--strict' in sys.argv else 18
    times=sorted(set(range(0,501,step))|{24,31,67,68,70,181,199,250,255,277,351,369,374,375,377,379,388,420,428,452,464,500})
    for actor in labels:
        for far in (False,True):study(actor,far,times)
