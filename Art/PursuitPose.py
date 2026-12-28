from pathlib import Path
import sys,zlib,os
sys.dont_write_bytecode=True
for name in ('OPENBLAS_NUM_THREADS','MKL_NUM_THREADS','OMP_NUM_THREADS'):os.environ[name]='1'
from PursuitForge import *
from functools import lru_cache
from collections import defaultdict
import numpy as np
@lru_cache(None)
def frames():
    d=defaultdict(list)
    for row in zlib.decompress((HERE/'PursuitSamples.z').read_bytes()).splitlines():
        col=row.split()
        t,n,f,classic,k=map(int,col[:5])
        q=d[t,n,f,classic];assert len(q)==k
        q.append(tuple(map(float,col[5:])))
    return d
def matrix(q):
    x,y,z,p,a,r,s,_=q
    return np.array([x,y,z]),np.array([spin_euler(axis,(p,a,r)) for axis in (X,Y,(0,0,s))])
@lru_cache(None)
def load(t,n,j,old):
    p=OUT/(asset(t,n,j)+'.tri')
    if old:
        k=('thigh','upper','torso','head','shin','foot','hand')[j]
        label=('sight_vanguard','slip_reaper')[t]+'_'+TIER[n]+'_'+k+'.tri'
        stock=('Sightline/Hostiles','Slipstream/Fliers')[t]
        p=next(x/label for x in (OUT,HERE.parents[2]/stock/'Content/Models') if (x/label).is_file())
    raw=np.loadtxt(p)
    return raw[:,:3].astype('uint8'),raw[:,3:].reshape((-1,3,3))[:,[0,2,1]]
def pose(t,n,f,old=False):
    for k,q in enumerate(frames()[t,n,f,int(old)]):
        p,r=matrix(q)
        c,v=load(t,n,PART[k],old)
        yield k,c,v@r+p
def view(t,n,f,old=False):
    drive=frames()[t,n,f,int(old)][0][-1]
    for k,c,v in pose(t,n,f,old):
        colors=c.copy()
        colors[c[:,0]==255]=[255,round(min(155,40+drive*13)),(92,185)[t]]
        for col,face in zip(colors.tolist(),v.tolist()):yield col,*face
