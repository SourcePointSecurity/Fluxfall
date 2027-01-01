"""Cross-check serialized display assemblies, grip clearance and inventory poses.

The 241 samples include all joints and a separate heavy branch gesture.
A held tool's fastener may enter the bore but cannot enter the glove.
"""
from ArmatureForge import *
import os
from collections import Counter
from math import ceil

def rotation(a):
    pitch,yaw,roll=np.moveaxis(np.radians(a[...,3:6]),-1,0)
    cy,sy=np.cos(yaw),np.sin(yaw)
    cp,sp=np.cos(-pitch),np.sin(-pitch)
    cr,sr=np.cos(-roll),np.sin(-roll)
    col=lambda x,y,z:np.stack((x,y,z),axis=-1)
    return np.stack((col(cy*cp,sy*cp,-sp),col(cy*sp*sr-sy*cr,sy*sp*sr+cy*cr,cp*sr),
                     col(cy*sp*cr+sy*sr,sy*sp*cr-cy*sr,cp*cr)),axis=-1)
def serialized_data(key):
    path=MODELS/(key+'.tri')
    return np.fromstring(path.read_text('ascii'),sep=' ').reshape(-1,12)
def apply(r,p,xyz):
    return np.einsum('fij,pj->fpi',r,p,optimize=False)+xyz[:,None,:]
def footprint(v):
    lo,hi=v.min(0),v.max(0)
    return np.array([[hi[j] if k&(1<<j) else lo[j] for j in range(3)] for k in range(8)])
def check(d):
    stream=motion()[d.ID].astype(float)
    grip=stream[:,0]
    swing=rotation(stream[:,10])@rotation(grip)
    offset=grip[:,:3]+stream[:,10,:3]
    target=serialized_data(finished(d.ID))
    total=0;error=0.;minimum=100.;clearance=100.;keys=parts(d)
    for j,key in enumerate(keys):
        data=serialized_data(key)
        section=target[total:total+len(data)]
        assert np.array_equal(data[:,:3],section[:,:3]),key
        p=data[:,3:].reshape(-1,3)
        guides=section[:,3:].reshape(-1,3)
        row=stream[:,j]
        if not j:
            row=np.zeros_like(row)
        r=rotation(row);a=row[:,:3]
        displayed=p@r[0].T+a[0]
        drift=float(np.abs(displayed-guides).max())
        assert drift<.00019,(key,drift)
        error=max(error,drift)
        total+=len(data)
        unique=np.unique(p,axis=0)
        bounds=apply(r,footprint(unique),a)
        local=bounds[:,:,0].min(1)
        threshold=6.6
        near=np.flatnonzero(local<threshold)
        if len(near) and j:
            for indices in np.array_split(near,ceil(len(near)/48.)):
                v=apply(r[indices],unique,a[indices])
                xyz=v[v[...,0]<threshold]
                # A retracting foil can travel inside its hollow spindle.
                glove=xyz[np.linalg.norm(xyz[:,1:],axis=1)>1.66]
                assert not len(glove),(key,'intrusion',glove[0])
            clearance=min(clearance,float(local.min()))
        fullrot=swing@r*d.Scale
        at=np.einsum('fij,fj->fi',swing,a)*d.Scale+offset
        close=apply(fullrot,footprint(unique),at)[:,:,0].min(1)
        # Skip frame zero, a separate workshop profile.
        for k in np.flatnonzero(close[1:]<13.)+1:
            front=(unique@fullrot[k,0]+at[k,0]).min()
            assert front>6.,(key,'camera',k,front)
            minimum=min(minimum,front)
    assert total==len(target)
    return d.Links*(len(grip)-1),error,minimum,clearance

def portraits():
    from PIL import Image
    hashes=set();pixels=0
    for i in range(COUNT):
        image=Image.open(CARDS/card(i))
        assert image.mode=='RGBA' and image.size==(720,360),i
        raw=np.asarray(image)
        mask=raw[:,:,3]
        v,u=np.nonzero(mask>160)
        assert v.min()>=8 and v.max()<=352 and u.min()>=8 and u.max()<=712,(i,'clipped')
        assert len(v)>=5200 and (u.max()-u.min()>=421 or v.max()-v.min()>=280),(i,len(v))
        assert raw[mask>160,:3].std()>24,(i,'flat')
        key=hashlib.sha256(image.tobytes()).hexdigest()
        assert key not in hashes,(i,'duplicated')
        hashes.add(key);pixels+=len(v)
    print('PASS',len(hashes),'RGBA portraits,',pixels,'visible pixels.')
def main():
    if '--portraits' in sys.argv:portraits();return
    indices=[int(a)-FIRST for a in sys.argv[1:] if a.isdigit()] or list(range(144 if '--tide' in sys.argv else 0,COUNT))
    stats=[]
    for i in indices:
        row=check(SPECS[i])
        stats.append(row)
        if i%12==11:print('Fitted',owner(i),flush=True)
    print('PASS',len(stats),'assemblies,',sum(r[0] for r in stats),'moving link samples, maximum display drift',
          max(r[1] for r in stats),'cm, forward clearance at least',min(13.,min(r[2] for r in stats)),'cm.')
if __name__=='__main__':main()
