"""Rebuild collision probes from the emitted game triangles under Blender."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
from CaravanPoses import *
from mathutils.bvhtree import BVHTree
from mathutils import Vector
from itertools import combinations
from collections import defaultdict
def tree(q):
    return BVHTree.FromPolygons(q.reshape(-1,3).tolist(),range3(len(q)),all_triangles=True)
@lru_cache(None)
def range3(n):
    return np.arange(3*n).reshape(-1,3).tolist()
def test(i,low,steps):
    hits=defaultdict(list)
    floating=defaultdict(list)
    hidden=defaultdict(list)
    h=([166/1.1,81,166/.98])[i]
    for t in steps:
        scene=list(fig(i,t,low))
        trees={j:tree(q) for j,q,c in scene}
        count={j:0 for j in trees}
        for a,b in combinations(trees,2):
            v=trees[a].overlap(trees[b])
            if v:
                hits[a,b].append((len(v),t))
                count[a]+=1;count[b]+=1
        for j,n in count.items():
            if not n:floating[j].append(t)
        # Test visibility of actual head seal through posed geometry.
        allpts=tree(np.concatenate([q for j,q,c in scene if j!=2]))
        for dist in (360,1280,2250):
            for yaw in (-30,0,30):
                pos=Vector((dist*cos(radians(yaw)),dist*sin(radians(yaw)),h))
                aim=Vector(poses()[i,t][1][2][:3])-pos
                face=trees[2].ray_cast(pos,aim)
                first=allpts.ray_cast(pos,aim)
                if face[0] is None or (first[0] and first[3]<face[3]-.02):hidden[dist,yaw].append(t)
    print(names[i],low,'hidden',[(k,len(v),v[0])for k,v in hidden.items()])
    print('loose joints',[(k,len(v),v[0]) for k,v in floating.items()])
    print('partial overlaps',[(k,len(v),max(v))for k,v in hits.items() if len(v)<len(steps)])
    print('mated joints',[(k,max(v)[0]) for k,v in hits.items() if len(v)==len(steps)])
    if '--strict' in sys.argv:
        assert not hidden
        assert not floating
        if i==1:assert not hits[5,6]
if __name__=='__main__':
    for i in range(3):
        for detail in [False,True]:
            step=3 if '--strict' in sys.argv else 7
            test(i,detail,sorted(set(list(range(0,384,step))+marks(i)+list(range(153,198,3)))))
