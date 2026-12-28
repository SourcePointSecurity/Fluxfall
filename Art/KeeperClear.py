"""Read the actual exported triangles using Blender's BVH, one CPU worker."""
from pathlib import Path
import os,sys
os.environ['OPENBLAS_NUM_THREADS']='1'
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import KeeperInstruments as k
import AuroraClear as c
from collections import Counter
import numpy as np
from functools import lru_cache
@lru_cache(None)
def read(n):
    models=k.OUT if n in k.PARTS else k.SRC.parent/'Content/Models'
    raw=k.g.data(n,models)
    assert raw
    rows=list(k.g.deserialize(raw))
    out=np.array([q[1:]for q in rows])
    assert np.isfinite(out).all() and abs(out).max()<100
    areas=np.linalg.norm(np.cross(out[:,1]-out[:,0],out[:,2]-out[:,0]),axis=1)
    assert areas.min()>1e-8,n
    return out
def solid(n,p,r):
    a=read(n)
    if n in k.PARTS and k.PARTS[n]:
        cut=sum(len(f)-2 for _,_,_,fs in k.g.library[n][:k.PARTS[n]] for f in fs)
        a=a[cut:]
    if r!=k.A:a=a@np.array([k.spin(t,r)for t in (k.X,k.Y,k.Z)])
    return a+np.array(p)
def check(i,frames):
    n,h,id,lamp=k.FAMILIES[i]
    for name,_,_ in k.assembly(i):
        if name in k.PARTS:assert read(name).shape[0]>0
    # No part may move an opaque edge into any active optical window.
    x,z,top,w,g,fits=c.SEAT[i]
    minimum=max(f[2]/(38+x)for f in fits)
    P=k.g.PIN[i]
    fixed={
        'trigger':c.bvh(c.solid('hand_trigger',k.add(k.g.RIGHT,k.g.TRIGGER))),
        'palm':c.bvh(c.solid('hand_right',k.g.RIGHT)),
        'iron':c.bvh(read(n+'_iron')),
        'sights':c.bvh(np.concatenate([c.solid(*q)for v in range(5)for q in c.fixtures(i,v)])),
        'side':c.bvh(np.concatenate([c.solid('prism'+str(v),(5,-4.7,2.55)) for v in range(5,9)])),
        'pin':c.bvh(np.concatenate([c.solid(j,P)for j in c.PINS])),
        'classic':c.bvh(np.concatenate([c.solid('prism'+str(j),(11,0,11))for j in range(1,5)]))
    }
    errors=Counter()
    cones=[99,99]
    for f,(t,pose) in enumerate(frames):
        if f%3 and f not in (10,16,34,37,100):continue
        stock=list(k.assembly(i,True))
        motion=[]
        probes={}
        pump=0 if i!=1 else -pose['tapper_pump'][0][0]/6.4
        support,p,r=c.grip(i,t,pump=pump)
        hands=c.bvh(c.solid('hand_'+support,p,r))
        for name,(p,r,show) in pose.items():
            if not show:continue
            if name not in k.PARTS:
                if not name.endswith(('_iron','_trigger')):
                    probes[name]=c.bvh(solid(name,p,r))
                continue
            new=solid(name,p,r)
            bv=c.bvh(new)
            if name.endswith('_frame'):
                for j,other in fixed.items():
                    if len(bv.overlap(other)):errors['fixed',j]+=1
            else:
                for j,other in fixed.items():
                    if len(bv.overlap(other)):errors[name,j]+=1
            if bv.overlap(hands):errors[name,support]+=1
            motion.append((name,bv))
            cones[0]=min(cones[0],c.diameter(new,11))
            cones[1]=min(cones[1],c.diameter(new,z))
        for j,(name,bv)in enumerate(motion):
            for q,other in probes.items():
                if bv.overlap(other):errors[name,q]+=1
            for q,other in motion[:j]:
                if q.endswith('_frame'):continue
                if bv.overlap(other):errors[name,q]+=1
    print('Keeper',h,'iron and modern cones',cones,'required',minimum,'contacts',dict(errors),flush=True)
    return not errors and cones[0]>.006 and cones[1]>=minimum
k.build()
passes=[check(i,v)for i,v in k.movie().items()]
assert all(passes)
