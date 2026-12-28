"""Occlusion and assembly inspection from the actual exported game triangles."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
from KilnPoses import *
from mathutils.bvhtree import BVHTree
from mathutils import Vector
from itertools import combinations
from collections import defaultdict,Counter
def tree(q):
    return BVHTree.FromPolygons(q.reshape(-1,3).tolist(),range3(len(q)),all_triangles=True)
@lru_cache(None)
def range3(n):return np.arange(3*n).reshape(-1,3).tolist()

def study(far,steps):
    seen=Counter();bad=Counter();edge=Counter();exposed=Counter();indirect=Counter()
    loose=Counter();other=Counter()
    rays=probes=0
    links=[(0,1),(0,2),(0,7),(2,3),(2,4),(2,12),(1,29),(1,30)]
    for i in (0,1):
        links.extend([(2,5+i),(0,8+i),(8+i,10+i),(8+i,31+i)])
    for j in range(4):
        a=17+3*j
        links.extend([(0,a),(a,a+1),(a+1,a+2)])
    links.extend((j,j+1)for j in range(12,16))
    for t in steps:
        meta,lights,socks,rows=pose(1,t)
        parts=list(fig(1,t,far))
        owners=np.cumsum([len(q)for j,q,c in parts])
        q=np.concatenate([q for j,q,c in parts])
        c=np.concatenate([c for j,q,c in parts])
        body=tree(q)
        limb={j:tree(v)for j,v,_ in parts}
        ends=np.array([[v.min(axis=(0,1)),v.max(axis=(0,1))]for j,v,_ in parts])
        for i,j in links:
            if not limb[i].overlap(limb[j]):
                p=rows[j,:3]
                near,no,idx,d=limb[i].find_nearest(p)
                if np.dot(p-near,no)>.03 and d>1:loose[i,j]+=1
        for i,j in combinations(range(len(parts)),2):
            if (i,j) in links or not np.all((ends[i,0]<=ends[j,1])&(ends[i,1]>=ends[j,0])):continue
            if limb[i].overlap(limb[j]):seen[i,j]+=1
        for j,idx in enumerate((3,10,11)):
            chosen=j and meta[3]>0 and int(meta[1])==j
            target=socks[j]
            for a in (-55,-35,-27,-20,0,20,27,35,55):
                for dist,level in [(460,116),(530,168),(900,168),(1800,168),(3200,168),(630,278)]:
                    p=np.array([dist*cos(radians(a)),dist*sin(radians(a)),level])
                    direct=abs(a)<=35
                    ray=Vector(target-p).normalized()
                    point,normal,index,depth=body.ray_cast(Vector(p),ray)
                    owner=-1 if index is None else int(np.searchsorted(owners,index,side='right'))
                    rays+=1
                    if chosen:probes+=int(direct)
                    if owner!=idx:
                        (bad if direct else edge)[j,owner,a,chosen]+=1
                    elif direct and np.all(c[index]==[255,53,92]):exposed[j]+=1
                    # The beam toward that center must also select the intended sphere.
                    v=np.asarray(ray);w=socks[:6]-p
                    mid=w@v
                    root=np.asarray([25,31,31,71,74,53])**2-np.sum(w*w,axis=1)+mid**2
                    hits=mid-np.sqrt(np.maximum(root,0))
                    hits[root<0]=np.inf
                    first=int(np.argmin(hits))
                    if first!=j and direct:indirect[j,first,a,chosen]+=1
        if meta[3]>.963 and meta[0] in (1,2) or meta[4]>.94 and meta[0] in (1,2):
            for j in ((1,2) if meta[0]==1 else (0,)):
                start=socks[6+j]
                for dist in (520,960,1470):
                    goal=np.array([dist,0,62])
                    forward=Vector(goal-start).normalized()
                    pt,no,index,d=body.ray_cast(Vector(start)+forward*4,forward)
                    if index is not None:other[j,int(np.searchsorted(owners,index,side='right')),t]+=1
    print('LOD',int(far),'poses',len(steps),'rays',rays,'active',probes,flush=True)
    print('Detached',loose,'forward beam',other)
    print('Front blocked',sum(bad.values()),bad.most_common(15),'direct lamp centers',exposed)
    print('Sphere conflict',sum(indirect.values()),indirect.most_common(10))
    print('Wide angle blocks',sum(edge.values()),edge.most_common(10))
    print('Overlap',dict(seen))
    if '--strict' in sys.argv:
        assert not loose and not bad and not indirect
        assert not other

if __name__=='__main__':
    step=1 if '--all' in sys.argv else 5 if '--strict' in sys.argv else 24
    times=sorted(set(range(0,601,step))|{0,60,90,145,172,177,181,185,241,295,299,301,408,430,444,510,518,550,590,600})
    for low in (True,False):study(low,times)
