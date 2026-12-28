from Fathom import *
import math,zlib
from functools import lru_cache
@lru_cache(None)
def samples():
    text=HERE/'FathomSamples.txt'
    raw=text.read_bytes() if text.exists() else zlib.decompress((HERE/'FathomSamples.z').read_bytes())
    result={}
    for row in raw.splitlines():
        f=row.split()
        s,k,focus,n,fov=map(int,f[:5])
        x,y,z,pitch,yaw,roll,w,h,light=map(float,f[5:])
        result[s,k,focus,n,fov]=(w>0,(x,y,z),(pitch,yaw,roll),(w,w,h),light)
    return result
def gesture(s):
    if s==0:return 'hand_cup',(34,-14,-13),(23,7,-63)
    if s==3:return 'hand_cast',(38,-12,-11),(49,-31,39)
    return 'hand_point',(39,-13,-11),(23,8,29)
def move(v,state):
    _,p,r,h,_=state
    return add(p,spin_euler(tuple(a*b for a,b in zip(v,h)),r))
def assemble(s,f=18,focus=0,fov=94,world=False,snare=False):
    combined=[]
    for k in ((4,) if snare else (2,3) if world else (0,1)):
        state=samples()[s,k,focus,f,0 if world else fov]
        if not state[0]:continue
        name=key(s,3 if k==4 else k)
        combined+=posed(models[name],*state[1:4])
    return combined
@lru_cache(None)
def glove(s):
    name,p,r=gesture(s)
    return handmesh(name,p,r)+arm(p)
def arm(p):
    x,y,z=sub(p,(6,-25,-42))
    d=math.hypot(x,y,z)
    return handmesh('sleeve_left',p,(math.degrees(math.atan2(z,math.hypot(x,y))),math.degrees(math.atan2(y,x)),0),max(.91,min(1.55,d/32)))
def handmesh(name,p,r,stretch=1):
    stash=[]
    for line in (LEGACY/(name+'.tri')).read_bytes().splitlines():
        row=line.split()
        c=bytes(map(int,row[:3])).hex()
        palette[c]=c
        v=[add(p,spin_euler((float(row[k])*stretch,float(row[k+1]),float(row[k+2])),r)) for k in (3,9,6)]
        stash.append(('Glove',c,v,[(0,1,2)]))
    return stash
if __name__=='__main__':
    raw=(HERE/'FathomSamples.txt').read_bytes()
    assert len(samples())==5965,len(samples())
    (HERE/'FathomSamples.z').write_bytes(zlib.compress(raw,9))
