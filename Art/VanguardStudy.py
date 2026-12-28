from Vanguard import *
import zlib,os
for key in ('MKL_NUM_THREADS','OMP_NUM_THREADS','OPENBLAS_NUM_THREADS'):os.environ[key]='1'
import numpy as np
from functools import lru_cache
root=next(d for d in HERE.parents if (d/'Art/HighlineReview.py').exists())
@lru_cache(None)
def samples():
    clip={}
    for row in zlib.decompress((HERE/'VanguardSamples.z').read_bytes()).splitlines():
        t,f,k,*d=map(float,row.split())
        pose=clip.setdefault((int(t),int(f)),[])
        assert len(pose)==int(k)
        pose.append((tuple(d[:3]),tuple(d[3:6]),d[6],d[7],tuple(d[8:11]),tuple(d[11:])))
    return clip
def mat(j):
    p,(a,b,c),sz,spin,w,state=j
    return np.array([rot(rot(rot(rot(mul(k,m),2,radians(spin)),0,-radians(c)),1,-radians(a)),2,radians(b)) for k,m in [(X,1),(Y,1),(Z,sz)]])
@lru_cache(None)
def read(n):
    a=np.loadtxt(OUT/(n+'.tri'))
    return a[:,:3].astype('uint8'),a[:,3:].reshape((-1,3,3))[:,[0,2,1]]
def pose(i,f,l=False):
    for k in folded if l else range(21):
        j=samples()[i,f][k]
        c,v=read(asset(i,k,l))
        yield k,c,v@mat(j)+j[0]
def view(i,f,l=False):
    for k,c,q in pose(i,f,l):
        light=bytes.fromhex(signal[i-1])
        for rgb,(a,b,d) in zip(c,q):
            if rgb[0]==255:
                rgb=light if rgb[1]==240 else (255,252,205) if f<170 else (55,82,98)
            yield rgb,a,b,d
def board():
    sys.path.insert(0,str(root/'Art'))
    import HighlineReview as hr
    hr.HERE=HERE
    s=hr.Sheet(4,4,275,302)
    for i in range(1,5):
        for j,(f,v) in enumerate([(31,(-.8,.55,-.1)),(107,(-1,0,.0)),(114,(-.6,-.72,-.08)),(188,(-1,.12,0))]):
            s.view(4*(i-1)+j,view(i,f),look=v,origin=(12,0,99),scale=1.37)
    s.save('VanguardStudy')
def bounds():
    for i in range(1,5):
        for l in (False,True):
            ext=[]
            for f in range(1,211):
                allpts=np.vstack([q.reshape(-1,3)for k,c,q in pose(i,f,l)])
                ext.append([*allpts.min(0),*allpts.max(0)])
            a=np.array(ext)
            print(i,l,'bounds',a.min(0)[:3].round(2),a.max(0)[3:].round(2),'frames',a.argmin(0)[:3]+1,a.argmax(0)[3:]+1)
if __name__=='__main__':bounds();board()
