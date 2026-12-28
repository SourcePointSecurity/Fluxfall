"""Use the 240 campaign snapshots exported by NightglassSurvey and main gate silhouettes."""
from pathlib import Path
from math import *
import zlib,os,sys
sys.dont_write_bytecode=True
os.environ['OPENBLAS_NUM_THREADS']='1'
import numpy as np
HERE=Path(__file__).resolve().parent
DATA={}
def views():
    if DATA:return DATA
    source=HERE/'NightglassMaps.z'
    if not source.exists():source=HERE.parents[3]/'Art'/'NightglassMaps.z'
    for b in zlib.decompress(source.read_bytes()).decode().split('W ')[1:]:
        items=b.strip().splitlines()
        w,s,c,d,m=map(int,items[0].split())
        DATA[w]=(s,c,d,m,np.asarray([list(map(int,row[2:].split())) for row in items[1:]],dtype=float))
    return DATA
def focus(c,d,m):
    s=1 if (d+c+m)%2==0 else -1
    return s*(25+2*(d%4))
def extras(c):
    # Approximate upper envelopes of the existing +X gate towers (mask 7).
    # Deliberately over-estimate their height to avoid centering over a stack.
    if c==0:
        for s in (-1,1):
            for j,h in enumerate([3100,5200,6820,4510]):yield (15786,s*(2450+j*1550),h/2,450,360,h/2)
        for a in np.arange(0,tau,tau/32):yield (12840,1020*cos(a),2430+1020*sin(a),200,100,100)
    if c==1:
        for s in (-1,1):
            for j in range(5):
                h=4850 if j%3==1 else 2190+j*120
                yield (13000,s*(1340+j*662),h/2,245,245,h/2)
        yield 11466,0,1300,600,600,1300
    if c==2:
        yield 12686,-1050,1300,100,100,1300
        for a in np.arange(-.98,1,.012):
            h=(3260+1820*(.5*cos(9*a)+.27*sin(17*a)+.23*sin(31*a)))*(1.07-.55*max(0,min(1,(cos(a)-.89)/.11)))+150
            yield (17800*cos(a),17800*sin(a),h/2,175,175,h/2)
    if c==3:
        for j in range(-7,8):
            h=2450+3610*max(0,1-abs(abs(j)-5)*.33)
            yield (14200,j*1050,h/2,400,440,h/2)
    for s in (-1,1):
        for j in range(8):yield (10450,s*(600+j*1350),425,110,660,425)
def skyline(w,eye=(0,0,166),steps=401):
    seed,c,d,m,v=views()[w]
    v=np.concatenate((v,np.array(list(extras(c)))))
    x,y,z,h,k,l=v.T
    x=x-eye[0];y=y-eye[1];z=z-eye[2]
    xx=np.maximum(1,x-h)
    keep=(x+h>0)&(z+l>0)&(abs(y)-k<x+h)
    left=np.minimum((y-k)/xx,(y-k)/np.maximum(1,x+h))
    right=np.maximum((y+k)/xx,(y+k)/np.maximum(1,x+h))
    slope=(z+l)/xx
    u=np.linspace(-1,1,steps)
    out=np.zeros_like(u)
    for i in np.nonzero(keep)[0]:
        lo=max(0,ceil((left[i]+1)*(steps-1)/2));hi=min(steps,floor((right[i]+1)*(steps-1)/2)+1)
        if hi>lo:out[lo:hi]=np.maximum(out[lo:hi],slope[i])
    return np.degrees(np.arctan(u)),np.degrees(np.arctan(out/np.sqrt(1+u*u)))
if __name__=='__main__':
    groups=[[] for _ in range(4)]
    for w,(seed,c,d,m,v) in views().items():
        a,z=skyline(w)
        sign=copysign(1,focus(c,d,m))
        groups[c].append([np.median(z[abs(a-sign*d)<3]) for d in [15,18,21,24,27,30,33,36,39]])
    for j,g in enumerate(groups):
        print(j,np.round(np.percentile(g,[25,50,75,95],axis=0),1))
