"""Read native pose samples and the exact vertex and signal stream used in game."""
import os,sys,zlib
from functools import lru_cache
from pathlib import Path
sys.dont_write_bytecode=True
for var in ('OMP_NUM_THREADS','OPENBLAS_NUM_THREADS','MKL_NUM_THREADS'):os.environ[var]='1'
sys.path.insert(0,str(Path(__file__).resolve().parent))
import numpy as np
from CustodianForge import *
@lru_cache(None)
def samples():
    p={}
    for line in zlib.decompress((HERE/'CustodianSamples.z').read_bytes()).splitlines():
        row=np.fromstring(line,dtype=float,sep=' ')
        i=int(row[0])
        d=row[9:].reshape((len(KEYS[i]),4,3))
        p[i,int(row[1])]=(row[:9],d)
    assert len(p)==1080
    return p
@lru_cache(None)
def mesh(key):
    p=OUT/(key+'.tri')
    data=np.loadtxt(p)
    return data[:,:3].astype('uint8'),data[:,3:].reshape((-1,3,3))[:,[0,2,1]]
def matrix(r,size):
    p,a,b=r
    return np.array([rot(rot(rot(mul(k,c),0,-radians(b)),1,-radians(p)),2,radians(a))for k,c in zip((X,Y,Z),size)])
def posed(i,f):
    for j,(p,r,size,color) in enumerate(samples()[i,f][1]):
        c,q=mesh(KEYS[i][j])
        yield j,c,q@matrix(r,size)+p
def project(i,f):
    def gamma(v):
        return np.uint8(np.clip(np.array(v)**(1/2.2)*255,0,255))
    for k,c,q in posed(i,f):
        c=c.copy()
        c[(c[:,0]==255)&(c[:,1]==53)]=gamma(samples()[i,f][1][k,3])
        c[(c[:,0]==255)&(c[:,1]==240)]=gamma(TRIM[i])
        for col,(a,b,d)in zip(c,q):
            yield tuple(map(int,col)),tuple(a),tuple(b),tuple(d)
