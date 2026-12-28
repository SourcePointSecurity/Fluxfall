"""Occlusion and assembly inspection from the actual exported game triangles."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
from MoonsailPoses import *
from mathutils.bvhtree import BVHTree
from mathutils import Vector
from itertools import combinations
from collections import defaultdict,Counter
def tree(q):
    return BVHTree.FromPolygons(q.reshape(-1,3).tolist(),range3(len(q)),all_triangles=True)
@lru_cache(None)
def range3(n):return np.arange(3*n).reshape(-1,3).tolist()
def study(far,steps):
    seen=Counter();bad=Counter();loose=Counter()
    exposed=Counter();hidden=Counter();geometry=Counter()
    rows=0;rays=0;probes=0;extra=0;oblique=Counter();cloth=Counter();blind=Counter()
    for t in steps:
        meta,levels,pose,ports=poses()[t]
        if meta[0]<0 or meta[0]>2:
            combat=False
        else:combat=True
        rows+=1
        f=list(fig(t,far))
        meshes={j:tree(p)for j,p,c in f}
        mated=set()
        for a,b in combinations(meshes,2):
            ov=meshes[a].overlap(meshes[b])
            if ov:
                seen[a,b]+=1;mated|={a,b}
                if (a in (9,10,11,12) and b in (15,16,17,18)) or (a in (5,6) and b in (17,18)):bad[a,b]+=1
        for j in set(meshes)-mated:loose[j]+=1
        if not combat:continue
        allq=tree(np.concatenate([q for j,q,c in f]))
        which=np.repeat(np.arange(len(joints)),[len(q)for j,q,c in f])
        rgb=np.concatenate([c for j,q,c in f])
        for dist in (320,420,900,2100):
            for angle in (-55,-35,-20,0,20,35,55):
                a=radians(angle)
                eye=Vector((cos(a)*dist,sin(a)*dist,166))
                for j in (0,1,2):
                    lens=(1,17,18)[j]
                    key=(j,dist,angle)
                    aim=Vector(ports[j])-eye
                    pt,_,index,dep=allq.ray_cast(eye,aim)
                    owner=which[index] if index is not None else -1
                    if owner in (27,28):cloth[j,owner]+=1
                    if abs(angle)>35 or dist<420:
                        extra+=1
                        if owner!=lens:
                            oblique[j,int(owner),dist,angle]+=1
                            if meta[2]==j and meta[3]>0:blind[t,j,int(owner),dist,angle]+=1
                        continue
                    rays+=1
                    if owner!=lens:
                        hidden[j,int(owner),dist,angle]+=1
                        if meta[2]==j and meta[3]>0:geometry[j,int(owner),dist,angle]+=1
                    elif list(rgb[index])==[255,53,92]:exposed[j]+=1
                    if meta[2]==j and meta[3]>0:probes+=1
    print('LOD',int(far),'frames',rows,'rays',rays,'active rays',probes)
    print('Extra off-axis test',extra,'pennant blocks',sum(cloth.values()),'indirect lens sightlines',sum(oblique.values()),oblique.most_common(6))
    print('Extra off-axis active misses',sum(blind.values()),blind.most_common(6))
    print('Detached',loose,'collision checks',bad)
    print('Active ray failures',sum(geometry.values()),geometry.most_common(10))
    print('All ray failures',sum(hidden.values()),hidden.most_common(13),'direct lamp pixels',exposed)
    print('Partial contact',dict((k,v)for k,v in seen.items() if v<rows))
    print('Permanent contact',[k for k in seen if seen[k]==rows])
    if '--strict' in sys.argv:
        assert not loose and not geometry
        assert not hidden and not cloth and not blind
        assert not bad
if __name__=='__main__':
    step=6 if '--strict' in sys.argv else 26
    times=sorted(set(range(0,865,step))|set(marks())|{0,864})
    for low in (False,True):study(low,times)
