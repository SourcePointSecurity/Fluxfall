"""Consume the exact runtime triangles, C++ transforms, and material assignments."""
from pathlib import Path
import os,sys,zlib,re
sys.dont_write_bytecode=True
for k in ('MKL_NUM_THREADS','OMP_NUM_THREADS','OPENBLAS_NUM_THREADS'):os.environ[k]='1'
sys.path.insert(0,str(Path(__file__).resolve().parent))
from functools import lru_cache
from WitnessForge import *
import numpy as np
HERE=ART
@lru_cache(None)
def samples():
    clip=np.fromstring(zlib.decompress((ART/'WitnessSamples.z').read_bytes()),dtype=float,sep=' ').reshape((7,210,10+28*8))
    return clip
def channels(i,f):return samples()[i,f,:10]
def axes(rotations,sz=1,w=0):
    p,a,b=rotations
    return np.array([rot(rot(rot(rot(mul(v,k),2,radians(w)),0,-radians(b)),1,-radians(p)),2,radians(a))for v,k in zip((X,Y,Z),(1,1,sz))])
def matrices(i,f,classic=False):
    frame=samples()[i,f,10:].reshape((28,8))
    row=frame[:21 if classic else 23].copy()
    if classic:row[[1,2,3,17,18]]=frame[23:]
    out=[]
    for j,(x,y,z,p,a,b,sz,w)in enumerate(row):
        pos=np.array([x,y,z])
        m=axes((p,a,b),sz,w)
        if j>=21:
            origin,axis=out[3]
            pos=pos@axis+origin
            m=m@axis
        out.append((pos,m))
    return out
@lru_cache(None)
def stock(i,lo):
    doc=index(('Vanguard'if i<4 else'Aether')+'Parts.inl')
    keys=re.findall(r'TEXT\("(.+?)"\),(\d+)',doc)
    sets=re.findall(r'\{([0-9,\-]+)\}',doc[doc.index('static constexpr int32'):])
    ids=list(map(int,sets[(i%4)*2+int(lo)].split(',')))
    return {j:keys[k][0] for j,k in enumerate(ids) if k>=0}
def rig(i,lo=False,classic=False):
    parts=stock(i,lo).copy()
    if not classic:
        if lo:parts[2]=name(i,'hood')
        else:
            parts[3]=name(i,'iris')
            parts[21]=parts[22]=name(i,'lid')
    return parts
@lru_cache(None)
def read(key):
    raw=np.loadtxt(resolve(key+'.tri'))
    return raw[:,:3].astype('uint8'),raw[:,3:].reshape((-1,3,3))[:,[0,2,1]]
def pose(i,f,lo=False,classic=False):
    chain=matrices(i,f,classic)
    for j,n in rig(i,lo,classic).items():
        pos,r=chain[j]
        c,q=read(n)
        yield j,c,q@r+pos
BASE=np.array([(.63,.31,1),(1,.416,.066),(.082,.913,.445),(1,.162,.107),(.052,.905,.73),(1,.43,.034),(.62,.26,1)])
def lights(i,f,classic=False):
    _,_,_,lift,broken,opened,hurt,telling,blink,strike=channels(i,f)
    pulse=telling*.08*sin(f/3)**2
    u=round(min(1.,opened+pulse)*12)/12 if not broken else 0
    base=BASE[i]
    def white(t):return (1-t)*base+t*np.array([1,.95,.72])
    drive=base*(.08 if broken else .41+2.9*u)
    if classic:
        iris=np.array([.038,.084,.1])if broken else white(.95 if hurt>.07 else .52+.42*u if telling else .22)*(1.95+2.3*u)
    else:
        iris=base*.38+np.array([.09,.11,.16])*.62 if broken else white(.49+.33*u if telling else .41 if hurt>.07 else .22)*(1.95+1.14*u)
    return iris,drive
def view(i,f,lo=False,classic=False,crop=False):
    def gamma(x):return (np.clip(x,0.,1.)**(1/2.2)*255).astype('uint8')
    iris,drive=lights(i,f,classic)
    for j,c,q in pose(i,f,lo,classic):
        if crop and j not in (1,2,3,4,15,16,17,18,19,20,21,22):continue
        if crop:
            ind=((q[:,:,2]>115)&(abs(q[:,:,1])<63)).any(axis=1)
            q,c=q[ind],c[ind]
        c=c.copy()
        c[(c==[255,53,92]).all(axis=1)]=gamma(iris if j in (2,3)else drive)
        c[(c==[255,240,255]).all(axis=1)]=gamma(BASE[i])
        for color,(a,b,d)in zip(c,q):
            yield tuple(map(int,color)),tuple(a),tuple(b),tuple(d)
