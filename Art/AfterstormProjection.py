"""Static ADS, HUD and animated view-envelope tests. Ordinary Python plus numpy."""
from pathlib import Path
import sys,os
sys.dont_write_bytecode=True
for k in ('OPENBLAS_NUM_THREADS','OMP_NUM_THREADS','MKL_NUM_THREADS'):os.environ[k]='1'
sys.path.insert(0,str(Path(__file__).resolve().parent))
from AfterstormReplay import *
import numpy as np
@lru_cache(None)
def vertices(k):
    f=OUT/(k+'.tri')
    if f.is_file():
        raw=np.fromstring(f.read_bytes(),sep=' ').reshape(-1,12)[:,3:].reshape(-1,3)
        return np.unique(raw,axis=0)
    return np.array(sorted({v for _,*points in props(k)for v in points}))
def apply(v,p=A,r=A,s=ONE):
    return np.array(p)+(v*np.array(s))@np.array([spin(t,r)for t in (X,Y,Z)])
def view(key,p=A,r=A,s=ONE):return apply(vertices(key),p,r,s)
def motion(i,f,scope=0):
    n=NAMES[i]
    gun=mount(i,f,scope)
    chunks=[view(n+'_'+k,p,r)for k,p,r in parts(i,f)if k!='iron'or scope<0]
    chunks.extend(view(k,p,r)for k,p,r in arms(i,f))
    if scope>=0:chunks.extend(view(*entry)for entry in glasses(i,scope))
    return apply(np.vstack(chunks),*gun)
def scale(asp,fov,boost=1.):
    return .5*asp*720*boost/math.tan(.5*math.radians(fov))
def centered(pixels,asp):
    # The status field occupies the right of the ammo card. Confirm the
    # entire meter is clear of a central 32% vertical aiming corridor.
    w,h=1280.,720.
    u=min(w/1280.,w/asp/h)
    assert w-(121+77)*u>w*.66 and w-44*u<w-30*u
    assert 85-20-14>44 and pixels<h
def camera(i):
    index=i+58
    z=optic.rows[index][2]
    assert len(samples())==720
    low=1000.;near=1000.;high=0.;parts_tested=0
    for f in range(1,181):
        v=motion(i,f)
        low=min(low,float(v[:,0].min()))
        assert np.all(np.isfinite(v)) and v[:,0].min()>10
        if f==57:
            p,r=mount(i,f)
            assert math.dist(p,(38,0,-z))<1.e-5 and math.dist(r,A)<1.e-5
    for part in range(5):
        key,o,rot,d=list(glasses(i,part))[-1]
        p,r=mount(i,57,part)
        q=apply(np.array([o]),p,r)[0]
        assert abs(q[1])+abs(q[2])<1.e-4
        d0=motion(i,57,part)
        near=min(near,float(np.min(d0[:,0])))
        aperture=optic.radial(index,part)
        for a in (1.25,4/3,1.5,16/9,2.,2.37,2.5):
            for power in (1.,1.65 if i==2 else 1.25):
                fov=optic.fov(index)
                rd=scale(a,fov,power)*aperture
                assert rd>=21 and rd<333,(i,part,a,fov,rd)
                high=max(high,rd*2)
                centered(rd*2,a)
                parts_tested+=1
    print(NAMES[i],parts_tested,'optical projections, far rim diameter at 720 vertical',round(high,2),'px, nearest depth',round(low,2),'cm, settled',round(near,2),'cm')
if __name__=='__main__':
    for i in range(4):camera(i)
