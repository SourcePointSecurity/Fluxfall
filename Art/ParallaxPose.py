"""Read quantized sky meshes and the exact native animation matrices."""
import sys,zlib,os
sys.dont_write_bytecode=True
for var in ('OMP_NUM_THREADS','OPENBLAS_NUM_THREADS','MKL_NUM_THREADS'):os.environ[var]='1'
from ParallaxFleet import *
from functools import lru_cache
import numpy as np
@lru_cache(None)
def data():
    S={}
    for row in zlib.decompress((HERE/'ParallaxSamples.z').read_bytes()).splitlines():
        r=row.split()
        S[tuple(map(int,r[:3]))+(float(r[3]),)]=np.asarray(r[4:],float).reshape((5,6))
    return S
@lru_cache(None)
def read(c,i):
    src=OUT/(key(c,i)+'.tri')
    p=np.loadtxt(src)
    assert p.shape[1]==12 and np.isfinite(p).all() and 0<len(p)<=9300
    assert abs(p[:,3:]).max()<1024 and p[:,:3].min()>=0 and p[:,:3].max()<=255
    assert np.all(p[p[:,0]==255,:3]==[255,240,255])
    q=p[:,3:].reshape(-1,3,3)[:,[0,2,1]]
    a,b,d=q.transpose(1,0,2)
    assert np.min(np.linalg.norm(np.cross(b-a,d-a),axis=1))>.001,(c,i)
    return q,p[:,:3]
def matrix(j):
    x,y,z,yaw,roll,pitch=j
    return np.array([x,y,z]),np.array([spin_euler(axis,(pitch,yaw,roll))for axis in (X,Y,Z)])
def pose(c,i,joints):
    p,col=read(c,i)
    center,r=matrix(joints[i])
    return (p@r+center)/10,col
def studio(c,s=0):
    j=data()[c,0,0,s]
    axis=j[0,3]
    for i in range(4):
        p,col=pose(c,i,j)
        r=np.array([rot(v,2,-radians(axis))for v in (X,Y,Z)])
        q=(p*10-j[0,:3])@r
        hue=col.copy();hue[hue[:,0]==255]=np.sqrt(LAMP[c])*255
        for fill,nodes in zip(hue.tolist(),q.tolist()):yield fill,*nodes
