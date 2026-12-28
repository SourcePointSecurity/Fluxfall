from Battalion import *
from functools import lru_cache
from collections import defaultdict
import zlib
LEGACY=next(d/'Content'/'Models' for d in HERE.parents if (d/'Content/Models/charger_body.tri').exists())
mapping=('thigh','thigh','upper','upper','torso','head','shin','shin','foot','foot','hand','hand')
@lru_cache(None)
def poses():
    data=defaultdict(list)
    full=HERE/'BattalionSamples.txt'
    raw=full.read_bytes() if full.exists() else zlib.decompress((HERE/'BattalionSamples.z').read_bytes())
    for row in raw.splitlines():
        vals=row.split()
        t,n,f,k=map(int,vals[:4])
        x,y,z,p,a,r,h,light=map(float,vals[4:])
        entries=data[(t,n,f)]
        assert len(entries)==k
        entries.append(((x,y,z),(p,a,r),(1,1,h),light))
    return data
def assembled(t,n,f):
    tint(t)
    items=[]
    for k,(loc,ang,sz,light) in enumerate(poses()[t,n,f]):
        items+=posed(models[asset(t,n,mapping[k])],loc,ang,sz)
    assert items
    return items
@lru_cache(None)
def original(key):
    result=[]
    for row in (LEGACY/(key+'.tri')).read_bytes().splitlines():
        arr=row.split()
        c=bytes(map(int,arr[:3])).hex()
        loc=[tuple(map(float,arr[i:i+3])) for i in (3,9,6)]
        if c in ('ff252e','37faff'):m='eye'
        else:
            m='original'+c
            palette[m]=c
        result.append((key,m,loc,[(0,1,2)]))
    return result
def legacy(t):
    base=BASE[t]
    items=list(original(base+'_body'))+posed(original(base+'_core'),(30,0,45))
    for s in sides:
        items.extend(posed(original(base+'_leg'),(0,s*17,0)))
        items.extend(posed(original(base+'_arm'),(0,s*36,53),(32,0,-s*6)))
    return items
if __name__=='__main__':
    data=(HERE/'BattalionSamples.txt').read_bytes()
    (HERE/'BattalionSamples.z').write_bytes(zlib.compress(data,9))

