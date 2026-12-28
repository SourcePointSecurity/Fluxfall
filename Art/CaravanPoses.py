"""Read the shared native animation study. X faces the player, Y right, Z up."""
from pathlib import Path
import sys,os,zlib
sys.dont_write_bytecode=True
for env in ('OMP_NUM_THREADS','OPENBLAS_NUM_THREADS','MKL_NUM_THREADS'):os.environ[env]='1'
sys.path.insert(0,str(Path(__file__).resolve().parent))
import numpy as np
from functools import lru_cache
from CaravanGuard import *
@lru_cache(None)
def poses():
    result={}
    for line in zlib.decompress((ART/'CaravanSamples.z').read_bytes()).splitlines():
        a=np.fromstring(line.decode('ascii'),sep=' ')
        i,t=int(a[0])-1,int(a[1])
        result[i,t]=a[2:7],a[7:-6].reshape(len(joints[i]),7),a[-6:].reshape(2,3)
    return result
def matrix(row):
    P,Y,R=np.radians(row[3:6])
    C=np.cos;S=np.sin
    return row[:3],np.array([[row[6],0,0],[0,C(R),-S(R)],[0,S(R),C(R)]])@np.array([[C(P),0,S(P)],[0,1,0],[-S(P),0,C(P)]])@np.array([[C(Y),S(Y),0],[-S(Y),C(Y),0],[0,0,1]])
def deform(t,x):return x@t[1]+t[0]
@lru_cache(None)
def mesh(n):
    a=np.loadtxt(OUT/(n+'.tri'))
    return a[:,3:].reshape(-1,3,3)[:,[0,2,1]],a[:,:3].astype(np.uint8)
@lru_cache(None)
def vertices(n):
    q,c=mesh(n)
    return np.unique(q.reshape(-1,3),axis=0)
def fig(i,t,low=False):
    keys,pose,ports=poses()[i,t]
    for j,k in enumerate(pose):
        name=tag(i,j,low)
        q,c=mesh(name)
        yield j,deform(matrix(k),q),c
def marks(i):return [16,53,116+[58,53,68][i],116+[69,63,81][i]+5,314]
def tint(i,j,values,c):
    cue=np.all(c==[255,53,92],axis=1)
    lamp=np.all(c==[255,240,255],axis=1)
    primary=np.array(list(bytes.fromhex(signal[i])))
    v=c.astype(float)
    v[lamp]=primary
    amp=values[int(j!=2)]
    v[cue]=np.clip(amp**.45*primary+(amp-1)*49,0,255)
    return v,cue|lamp
