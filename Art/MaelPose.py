"""Read exact motion transforms sampled by MaelProbe.cpp."""
from Maelstrom import *
import zlib,os
from functools import lru_cache
from collections import defaultdict
for k in ['OMP_NUM_THREADS','OPENBLAS_NUM_THREADS','MKL_NUM_THREADS']:os.environ[k]='1'
import numpy as np
root=next(d for d in HERE.parents if (d/'Content/Models/kraken_body.tri').exists())
layout=[
    ['hull','pilot','turbine','mantle']+['leg','shin','foot']*4+(['hose']*5+['siphon'])*2+['streamer']*8+['fang']*2+['fin']*2,
    ['hull','heart']+['leg','shin','foot']*2+(['neck']*4+['skull','jaw'])*3+['tail']*4+['arm','talon']*2]
scales=(1.7,1.86)
ages=(1,25,47,76,82,86,131,151,159,180,206,212,223)
@lru_cache(None)
def frames():
    p=defaultdict(list)
    for row in zlib.decompress((HERE/'MaelSamples.z').read_bytes()).splitlines():
        t,f,k,*d=map(float,row.split())
        entries=p[(int(t==21),int(f))]
        assert len(entries)==int(k)
        entries.append((tuple(d[:3]),tuple(d[3:6]),(d[6],d[7],d[7])))
    return p
@lru_cache(None)
def source(name,new=True):
    p=(OUT if new else root/'Content/Models')/(name+'.tri')
    raw=np.loadtxt(p)
    return raw[:,:3].astype('uint8'),raw[:,3:].reshape((-1,3,3))[:,[0,2,1]]
def matrix(r,size):
    p,a,b=r
    return np.array([rot(rot(rot(mul(k,c),0,-radians(b)),1,-radians(p)),2,radians(a))for k,c in zip((X,Y,Z),size)])
def parts(i,f):
    if f==0:
        base=('kraken','hydra')[i]+'_'
        yield 0,*source(base+'body',False),(0,0,85),np.eye(3)
        yield 1,*source(base+'core',False),(30,0,130),np.eye(3)
        for j,s in enumerate(sides):
            yield j+2,*source(base+'leg',False),(0,s*17,85),np.eye(3)
            yield j+4,*source(base+'arm',False),(0,36*s,138),matrix((36,s*15,-s*6),(1,1,1))
    else:
        for k,(p,r,size)in enumerate(frames()[i,f]):
            yield k,*source(filename(i,layout[i][k])),p,matrix(r,size)
def posed(i,f):
    for k,c,q,p,m in parts(i,f):
        yield k,c,q@m+p
def project(i,f):
    colors0=colors(i,True)
    for k,c,q in posed(i,f):
        for col,(a,b,d)in zip(c,q):
            if col[0]==255 and col[1]==53:col=bytes.fromhex(colors0['key'])
            elif col[0]==255 and col[1]==240:col=bytes.fromhex(colors0['lit'])
            yield col,a,b,d
if __name__=='__main__':
    for i in (0,1):
        bounds=[];hi=0
        for f in range(1,241):
            allpoints=[v.reshape((-1,3))for _,_,v in posed(i,f)]
            v=np.concatenate(allpoints);bounds.extend((v.min(axis=0),v.max(axis=0)))
        print(names[i],np.min(bounds,axis=0),np.max(bounds,axis=0),len(v)//3)

