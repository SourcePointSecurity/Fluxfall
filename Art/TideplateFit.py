"""Find backed, clear left and right receiver panels on authored Fluxfall firearms.

For each X/Z sample, rasterise the receiver, its full static preview, and any
mechanical / instrument variants. A seal's outer face clears the tallest part
at rest. Place its rivets only where the stationary frame supports the plate.
Run with --write to update generated data, or no flags to verify every fit.
"""
from pathlib import Path
from functools import lru_cache
import numpy as np
from scipy.ndimage import maximum_filter,uniform_filter
import sys,re

HOME=Path(__file__).resolve().parents[1]
SRC=HOME/'Source/Flux'
MESH=HOME/'Content/Models'
OUT=SRC/'TideplateFit.inl'
PITCH=8
XLOW,XHIGH=-12,32
ZLOW,ZHIGH=-5,6
W,H=(XHIGH-XLOW)*PITCH+1,(ZHIGH-ZLOW)*PITCH+1
Y,X=np.mgrid[:H,:W].astype(np.float64)/PITCH
X+=XLOW
Y+=ZLOW

def roster():
    table=(SRC/'Finish.h').read_text(encoding='utf-8-sig').split('Models[]={')[1].split('};')[0]
    names=re.findall(r'TEXT\("([^"]+)"\)',table)
    assert len(names)==len(set(names))==134
    return names+['kestrel','courier','reed','ox','kite']

@lru_cache(maxsize=12)
def height(name):
    points=np.loadtxt(MESH/(name+'.tri'),dtype=np.float64,usecols=range(3,12)).reshape(-1,3,3)
    x,z=(points[:,:,0]-XLOW)*PITCH,(points[:,:,2]-ZLOW)*PITCH
    x0,x1=np.maximum(0,np.ceil(x.min(1))).astype(int),np.minimum(W-1,np.floor(x.max(1))).astype(int)
    z0,z1=np.maximum(0,np.ceil(z.min(1))).astype(int),np.minimum(H-1,np.floor(z.max(1))).astype(int)
    ax,az=x[:,1]-x[:,0],z[:,1]-z[:,0]
    bx,bz=x[:,2]-x[:,0],z[:,2]-z[:,0]
    det=ax*bz-bx*az
    width=x1-x0+1
    size=np.where((x1>=x0)&(z1>=z0)&(np.abs(det)>1.e-7),width*(z1-z0+1),0)
    # Work one asset at a time. Expanded triangle boxes are tiny for bolted
    # mechanisms, and no high-resolution framebuffer or driver is required.
    assert size.sum()<4500000,(name,size.sum())
    i=np.repeat(np.arange(len(size)),size)
    offset=np.arange(len(i))-np.repeat(size.cumsum()-size,size)
    u=x0[i]+offset%width[i]
    v=z0[i]+offset//width[i]
    du,dv=u-x[i,0],v-z[i,0]
    a=(du*bz[i]-dv*bx[i])/det[i]
    b=(dv*ax[i]-du*az[i])/det[i]
    valid=(a>=-1.e-7)&(b>=-1.e-7)&(a+b<1.+1.e-7)
    q=points[i[valid],:,1]
    depth=q[:,0]+a[valid]*(q[:,1]-q[:,0])+b[valid]*(q[:,2]-q[:,0])
    index=v[valid]*W+u[valid]
    planes=np.zeros((2,H*W))
    np.maximum.at(planes[0],index,-depth)
    np.maximum.at(planes[1],index,depth)
    return planes.reshape(2,H,W)

def seat(name,face,peak,side):
    best=None
    # Preserve the feed well, trigger and iron-sight line, even when enlarged
    # by a thumb rest or optic. Penalize forward stations near the support hand.
    valid=(X>-9)&(X<24)&(Y<2.55)&(Y>-.88)
    for scale in (2.625,2.375,2.125,1.875,1.625,1.375,1.125,.875,.75):
        size=(int(np.ceil(scale*.90*PITCH))*2+1,int(np.ceil(scale*1.255*PITCH))*2+1)
        top=maximum_filter(peak,size)
        mean=uniform_filter(face,size)
        support=uniform_filter((face>.64).astype(float),size)
        cover=uniform_filter((peak-face>.32).astype(float),size)
        ctr=uniform_filter(face,(5,7))
        offset=top-ctr
        gap=top-mean
        passed=valid&(top<7.65)&(ctr>.79)&(face>.85)&(Y+scale*.90<4.)&(Y-scale*.90>-2.62)
        passed&=(offset<.51)&(offset>-.01)&(gap<.64)&(support>.935)&(cover<.078)
        if not passed.any():continue
        score=scale*1.28-np.abs(X-5.4)*.050-np.abs(Y-1.1)*.185-gap*1.17-cover*.95-offset*.44
        score[~passed]=-1.e9
        pos=np.unravel_index(score.argmax(),score.shape)
        if not best or score[pos]>best[0]:
            best=(score[pos],(X[pos],side*float(top[pos]+.046),Y[pos],scale,float(gap[pos]+.163)),support[pos],cover[pos],gap[pos])
    assert best,(name,side)
    return best

def fits(verbose=False):
    names=roster()
    result={}
    stats=[]
    baseline=names[5:]
    for name in names:
        frames=[name+'_frame']
        if (MESH/('chased_'+name+'_frame.tri')).exists():frames.append('chased_'+name+'_frame')
        variants=[p.stem for p in MESH.glob(name+'_*_frame.tri')]
        frames.extend(variants)
        previews=[p.stem for p in MESH.glob(name+'_*preview.tri')]
        previews.extend(p.stem for p in MESH.glob('chased_'+name+'_*preview.tri'))
        assert previews or name not in baseline,name
        fixed=np.minimum.reduce([height(f) for f in frames])
        live=np.maximum.reduce([height(f) for f in [*frames,*previews]])
        slots=[seat(name,fixed[i],live[i],s) for i,s in enumerate([-1,1])]
        result[name]=[row[1] for row in slots]
        stats.extend(slots)
        if verbose:print(name,' '.join(' '.join('%.2f'%v for v in q) for q in result[name]))
    tiny=[(s,r[3]) for s,pair in result.items() for r in pair if r[3]<1.125]
    print('Receiver plates',len(stats),'small panels',tiny)
    print('Mean radius %.3f cm, min backing %.1f%%, moving cover <= %.1f%%, max gap %.3f cm'%(
        np.mean([s[1][3] for s in stats]),100*min(s[2] for s in stats),100*max(s[3] for s in stats),max(s[4] for s in stats)))
    assert len(result)==139
    return result

def render(data):
    def fmt(row):
        return '{'+','.join('%.4f'%num for num in row)+'}'
    text='// Generated by Art/TideplateFit.py. Receiver X, outward Y, height, radius, inset in centimetres.\n'
    for key,pair in data.items():text+='    {TEXT("'+key+'"),{'+fmt(pair[0])+','+fmt(pair[1])+'}},\n'
    return text.encode('ascii')

if __name__=='__main__':
    result=render(fits('--verbose' in sys.argv))
    if '--write' in sys.argv:OUT.write_bytes(result)
    assert result==OUT.read_bytes(),'Rebuild Tideplate receiver sockets'
    print('Tideplate socket proof PASS 134 receivers, five factory alternatives')
