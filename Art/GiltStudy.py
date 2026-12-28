"""Read runtime rows, native pose traces and measure the working envelopes."""
import sys,os,zlib
for key in ('MKL_NUM_THREADS','OMP_NUM_THREADS','OPENBLAS_NUM_THREADS'):os.environ[key]='1'
sys.dont_write_bytecode=True
from GiltGuard import *
import numpy as np
from functools import lru_cache
root=next(d for d in HERE.parents if (d/'Art/HighlineReview.py').exists())
@lru_cache(None)
def samples():
    clip={}
    path=HERE/'GiltTrace.txt'
    raw=path.read_bytes()if path.exists()else zlib.decompress((HERE/'GiltTrace.z').read_bytes())
    for row in raw.splitlines():
        t,f,k,*d=map(float,row.split())
        pose=clip.setdefault(([1,2,4].index(int(t)),int(f)),[])
        assert len(pose)==int(k)
        pose.append((tuple(d[:3]),tuple(d[3:6]),d[6],d[7],tuple(d[8:11]),tuple(d[11:])))
    return clip
def mat(j):
    p,r,sz,w,_,_=j
    return np.array([spin(spin(mul(k,m),(0,w,0)),r) for k,m in [(X,1),(Y,1),(Z,sz)]])
@lru_cache(None)
def read(n):
    d=np.loadtxt(OUT/(n+'.tri'))
    return d[:,:3].astype('uint8'),d[:,3:].reshape((-1,3,3))[:,[0,2,1]]
def pose(i,f,l=False):
    for k in LOW if l else range(21):
        j=samples()[i,f][k]
        c,v=read(asset(i,k,l))
        yield k,c,v@mat(j)+j[0]
def view(i,f,l=False):
    light=bytes.fromhex(COLOR[i])
    for k,c,q in pose(i,f,l):
        for rgb,(a,b,d) in zip(c,q):
            if rgb[0]==255:
                rgb=light if rgb[1]==240 or f<63 else (255,245,173)if f<174 else (45,68,86)
            yield rgb,a,b,d
def board():
    sys.path.insert(0,str(root/'Art'))
    import HighlineReview as hr
    hr.HERE=HERE
    s=hr.Sheet(5,3,244,306)
    for i in range(3):
        for j,(f,v) in enumerate([(29,(-.82,.57,-.095)),(106,(-1,0,0)),(115,(-.69,-.71,-.14)),(184,(-1,0,0)),(106,(-1,0,0))]):
            s.view(5*i+j,view(i,f,j==4),look=v,origin=(12,0,99),scale=1.37)
    s.save('GiltStudy')
def bounds():
    for i in range(3):
        for l in (False,True):
            ext=[]
            for f in range(1,211):
                posed=list(pose(i,f,l))
                allpts=np.vstack([q.reshape(-1,3)for k,c,q in posed])
                ext.append([*allpts.min(0),*allpts.max(0)])
            a=np.array(ext)
            print(i,l,'envelope',a.min(0)[:3].round(1),a.max(0)[3:].round(1),'witness',a.argmin(0)[:3]+1,a.argmax(0)[3:]+1)
if __name__=='__main__':bounds();board()
