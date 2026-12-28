"""Motion study shared by Blender and the offline geometry checks."""
import sys,os,zlib
sys.dont_write_bytecode=True
for key in ('OMP_NUM_THREADS','OPENBLAS_NUM_THREADS','MKL_NUM_THREADS'):os.environ[key]='1'
from functools import lru_cache
from KilnFigures import *
import numpy as np

@lru_cache(None)
def cache():
    records={}
    for line in zlib.decompress((ART/'KilnSamples.z').read_bytes()).splitlines():
        a=np.fromstring(line.decode('ascii'),sep=' ')
        actor,t=map(int,a[:2])
        records[actor,t]=a[2:12],a[12:18],a[18:51].reshape(11,3),a[51:].reshape(len(joints(actor)),9)
    return records
def pose(actor,t):return cache()[actor,t]
def emitter(actor,j,params,mask=False):
    k=channel(actor,j,mask)
    pattern,side,rage,tell,release,broken,hit,arrival,rush,pace=params
    if k==0:return 'ff7425' if not rage else 'ff4b29'
    if k==1:return 'd1faff' if broken else 'ffc04c'
    if k in (2,3):
        if tell>0 and side==k-1:return 'ffe083'
        if release and side==k-1:return 'ff471c'
        if broken:return '922634'
        return 'ef512d'
    if k==4:return 'ff9547'
    return 'ff9a32'
def matrix(v):
    p,y,r=np.radians(v[3:6]);c=np.cos;s=np.sin
    return v[:3],np.diag(v[6:9])@np.array([[1,0,0],[0,c(r),-s(r)],[0,s(r),c(r)]])@np.array([[c(p),0,s(p)],[0,1,0],[-s(p),0,c(p)]])@np.array([[c(y),s(y),0],[-s(y),c(y),0],[0,0,1]])
def deform(m,p):return p@m[1]+m[0]
@lru_cache(None)
def mesh(n):
    a=np.loadtxt(OUT/(n+'.tri'))
    return a[:,3:].reshape(-1,3,3)[:,[0,2,1]],a[:,:3].astype(np.uint8)
@lru_cache(None)
def vertices(n):
    q,c=mesh(n)
    return np.unique(q.reshape(-1,3),axis=0)
def fig(actor,t,far=False):
    params,lamps,tip,rows=pose(actor,t)
    for j,r in enumerate(rows):
        q,c=mesh(tag(actor,j,far))
        yield j,deform(matrix(r),q),c
if __name__=='__main__':
    from scipy.spatial import ConvexHull
    with (ART.parent/'QA'/'KilnHull.txt').open('w',encoding='ascii',newline='\n')as out:
        for actor in labels:
            for j in range(len(joints(actor))):
                pts=np.concatenate([vertices(tag(actor,j,far))for far in (False,True)])
                v=pts[ConvexHull(pts).vertices];print(len(v),file=out)
                np.savetxt(out,v,fmt='%.3f')
