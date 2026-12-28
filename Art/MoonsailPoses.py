"""Read the shared native animation study. X faces the player, Y right, Z up."""
from pathlib import Path
import sys,os,zlib
sys.dont_write_bytecode=True
for env in ('OMP_NUM_THREADS','OPENBLAS_NUM_THREADS','MKL_NUM_THREADS'):os.environ[env]='1'
sys.path.insert(0,str(Path(__file__).resolve().parent))
import numpy as np
from functools import lru_cache
from Moonsail import *
@lru_cache(None)
def poses():
    result={}
    for line in zlib.decompress((ART/'MoonsailSamples.z').read_bytes()).splitlines():
        a=np.fromstring(line.decode('ascii'),sep=' ')
        result[int(a[0])]=a[1:9],a[9:15],a[15:-24].reshape(len(joints),7),a[-24:].reshape(8,3)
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

def fig(t,low=False):
    meta,lamp,pose,ports=poses()[t]
    for j,k in enumerate(pose):
        q,c=mesh(tag(j,low))
        yield j,deform(matrix(k),q),c
def marks():return [18,96,201,216,390,403,569,582,662,717,836]
