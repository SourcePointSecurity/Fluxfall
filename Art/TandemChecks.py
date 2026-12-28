"""Numerical reconstruction of TandemMotion, real triangle contacts and tool clearance."""
from pathlib import Path
import os,sys,zlib,itertools
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
os.environ['OPENBLAS_NUM_THREADS']='1'
from TandemWorks import *
from functools import lru_cache
from collections import Counter,defaultdict
import numpy as np
from mathutils import Vector,Matrix
from mathutils.bvhtree import BVHTree
def load():
    for row in zlib.decompress((HERE/'TandemTrace.z').read_bytes()).splitlines():
        q=list(map(float,row.split()))
        k,f=map(int,q[:2]);sig,energy=map(int,q[2:4])
        assert len(q)==10+7*len(NAMES[k])
        yield (k,f),((sig,energy),q[4:10],[q[j:j+7]for j in range(10,len(q),7)])
TRACE=dict(load())
@lru_cache(None)
def read(n):
    a=np.loadtxt(OUT/(n+'.tri'))
    assert a.shape[1]==12 and np.isfinite(a).all()
    return a[:,:3].astype(np.uint8),a[:,3:].reshape(-1,3,3)[:,[0,2,1]]
def motion(p):
    owner,x,y,z,pitch,yaw,roll=p
    return Matrix.Translation((x,y,z)) @ Matrix.Rotation(radians(yaw),4,'Z') @ Matrix.Rotation(-radians(pitch),4,'Y') @ Matrix.Rotation(-radians(roll),4,'X')
def matrices(k,f,tilt=True):
    items=TRACE[k,f][2]
    result=[]
    for j,t in enumerate(items):
        if j==0:
            result.append(motion(t)if tilt else Matrix.Identity(4));continue
        result.append(result[int(t[0])]@motion(t))
    return result
def moved(q,r):
    m=np.array(r)
    return q@m[:3,:3].T+m[:3,3]
@lru_cache(None)
def faces(n):return np.arange(n*3).reshape(-1,3).tolist()
def tree(arr,epsilon=0):
    return BVHTree.FromPolygons(arr.reshape(-1,3).tolist(),faces(len(arr)),all_triangles=True,epsilon=epsilon)
def islands(n):
    parts=library[n]
    graphs=list(range(len(parts)))
    def root(j):
        while graphs[j]!=j:j=graphs[j]
        return j
    trees=[]
    disconnected=0
    for j,part in enumerate(parts):
        q=np.array([v for _,*v in triangles([part])])
        t=tree(q,.014)
        lo=q.min((0,1))-.016;hi=q.max((0,1))+.016
        for i,(other,a,b)in enumerate(trees):
            if root(i)==root(j)or np.any(lo>b) or np.any(hi<a):continue
            if t.overlap(other):graphs[root(i)]=root(j)
        trees.append((t,lo,hi))
    clusters=defaultdict(list)
    for j in range(len(parts)):clusters[root(j)].append(j)
    for g in sorted(clusters.values(),key=len,reverse=True)[1:]:
        i=g[0];p=parts[i];loc=np.mean(p[2],axis=0)
        print(n,'loose',len(g),i,p[:2],loc.round(1))
        disconnected+=len(g)
    return disconnected
def polyclip(p,a,b):
    def side(v):return (b[0]-a[0])*(v[1]-a[1])-(b[1]-a[1])*(v[0]-a[0])
    q=[]
    for k,u in enumerate(p):
        v=p[k-1];s,t=side(v),side(u)
        if s*t<0:
            q.append(add(v,mul(sub(u,v),s/(s-t))))
        if t>=0:q.append(u)
    return q
def planes(parts):
    groups=defaultdict(list)
    for prim in parts:
        for m,a,c,b in triangles([prim]):
            n=unit(cross(sub(b,a),sub(c,a)))
            plane=tuple(round(v,6) for v in n)+(round(dot(n,a),3),)
            groups[plane].append((m,prim[0],a,b,c))
    flags=Counter()
    for plane,items in groups.items():
        if len(set(m for m,*_ in items))<2:continue
        j=max(range(3),key=lambda i:abs(plane[i]))
        swap=(j%2==1) != (plane[j]<0)
        pool=[]
        for m,label,*triangle in items:
            t=[v[:j]+v[j+1:] for v in triangle]
            if swap:t.reverse()
            bounds=[(min(s),max(s)) for s in zip(*t)]
            for old,k,r,rect in pool:
                if old==m or any(a>=d or b<=c for (a,b),(c,d) in zip(bounds,rect)):continue
                q=t
                for h,v in enumerate(r):
                    q=polyclip(q,r[h-1],v)
                    if not q:break
                area=sum(v[1]*q[h-1][0]-v[0]*q[h-1][1] for h,v in enumerate(q))*.5
                if area>.0005:flags[(str(plane),label,m,k,old)]+=area
            pool.append((m,label,t,bounds))
    return flags
def check(k):
    parts=[]
    detached=0
    for j in range(len(NAMES[k])):
        n=name(k,j)
        ink,a=read(n)
        src=list(triangles(library[n]))
        assert len(src)==len(a) and len(set(map(tuple,ink)))<=10
        assert np.array_equal(ink,[list(bytes.fromhex(PAINT[k][c]))for c,*_ in src])
        assert np.max(abs(a-np.array([v for _,*v in src])))<.000501
        assert np.any(ink[:,0]==255)
        assert np.all(ink[ink[:,0]==255]==(255,53,92))
        parts.append(a)
        detached+=islands(n)
        flags=planes(library[n])
        assert not flags,(n,flags.most_common(6))
        if j>=3 and (j%2) and (j!=7 or k==1):
            assert set(map(tuple,parts[j-1].reshape(-1,3)*[1,-1,1]))==set(map(tuple,a.reshape(-1,3)))
    widest=[];height=[];blocked=Counter();touch=Counter();separate=Counter();extents=[]
    centers=[]
    for f in range(1,437):
        rig=matrices(k,f,False)
        q=[moved(arr,r) for arr,r in zip(parts,rig)]
        v=np.vstack(q)
        extents.append([v.min((0,1)),v.max((0,1))])
        widest.append(np.ptp(v[:,:,1]));height.append(np.ptp(v[:,:,2]))
        lens,_,__,w,___,____=TRACE[k,f][1]
        tip=rig[1]@Vector((lens,0,0))
        centers.append(tip)
        if abs(w-1)<1e-5:assert abs(tip.x-lens-39)<1e-4
        # Inspect every frame and all stress samples.
        bb=[tree(a) for a in q]
        for j,b in enumerate(bb):
            if j>0:
                parent=int(TRACE[k,f][2][j][0])
                if not b.overlap(bb[parent]):separate[parent,j]+=1
                if k==1 and j in (6,7):
                    # Rotor sweep clears the stationary ring. Only the central stub can touch.
                    contact=b.overlap(bb[0])
                    for ob,_ in contact:
                        if np.max(np.linalg.norm(parts[j][ob,:,:2],axis=1))>5:
                            touch['rotor interference']+=1
            if j==1:
                assert abs(q[j][:,:,0].max()-tip.x)<.002
                back=b.ray_cast(tip+Vector((1,0,0)),Vector((-1,0,0)),3)
                assert back[0] is not None and abs(back[3]-1)<.002
            for yy,zz in [(0,0),(1,0),(-1,0),(0,1),(0,-1)]:
                if b.ray_cast(tip+Vector((.04,yy,zz)),Vector((1,0,0)),180)[0]is not None:blocked[j]+=1
            for i in range(j+1,len(bb)):
                if int(TRACE[k,f][2][i][0])==j:continue
                if b.overlap(bb[i]):touch[j,i]+=1
        if k==0:
            for j in (6,7):
                if bb[j].overlap(bb[1]):touch[1,j]+=1
    lo,hi=np.array(extents)[:,0].min(0),np.array(extents)[:,1].max(0)
    print(k,'min/max spans',min(widest),max(widest),max(height),'range',lo,hi)
    print('blocked',dict(blocked),'secondary contacts',dict(touch),'loose pivots',dict(separate),'loose detail',detached,flush=True)
    assert min(widest)>=100 and max(widest)<=145
    assert not (blocked or touch or separate or detached)
if __name__=='__main__':
    generate()
    for k in (0,1):check(k)
