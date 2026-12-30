"""Build the Nightglass sky texture from periodic scalar fields. Python, NumPy and SciPy."""
from pathlib import Path
import struct, hashlib, os, sys
import numpy as np
from scipy.ndimage import map_coordinates
from scipy.spatial import cKDTree
here=Path(__file__).resolve().parent
N=2048
# Normalize via the tails so a handful of high peaks do not flatten the cloud profile.
def norm(q,tail=.015):
    a,b=np.quantile(q,[tail,1.-tail])
    return np.clip((q-a)/(b-a),0.,1.)
def work():
    rng=np.random.default_rng(531974)
    y,x=np.mgrid[0:N,0:N].astype(np.float32)/N
    def field(n,xx=x,yy=y,sy=1):
        a=rng.uniform(-1,1,(n*sy,n)).astype(np.float32)
        return map_coordinates(a,[yy*(n*sy),xx*n],order=3 if n<=42 else 1,mode='grid-wrap')
    def cells(n):
        # Use a jittered grid to avoid vacuum regions at low frequencies.
        yy,xx=np.mgrid[0:n,0:n]
        p=(np.stack([xx,yy],axis=-1)+rng.uniform(.02,.98,(n,n,2)))/n
        d,_=cKDTree(p.reshape(-1,2),boxsize=1).query(np.column_stack((u.ravel()%1,v.ravel()%1)),k=1,workers=1)
        return np.clip(1-d.reshape((N,N))*n,0.,1.)
    u=x+.025*field(9)+.005*field(29)
    v=y+.027*field(9)+.006*field(24)
    octaves=[field(4*2**k,u,v) for k in range(7)]
    density=norm(sum(a*.59**k for k,a in enumerate(octaves)),.002)
    ridge=norm(cells(12)*.48+cells(29)*.27+cells(67)*.16+cells(131)*.09,.001)
    cloud=norm(.78*density+.22*ridge+.014*field(425,u,v)+.008*field(777,u,v),.004)
    feather=norm(sum(field(11*2**i,u,v,3)*.65**i for i in range(6)),.001)
    filament=norm(sum(field(9*2**i,u,v,1)*.72**i for i in range(7)),.002)
    # R broad billow, G erosion pockets, B wind streaks, A a second independent stratum.
    a=np.around(np.stack((cloud,ridge,feather,filament),axis=-1)*255.).astype('uint8')
    for k in range(4):
        z=a[:,:,k].astype(float)
        assert 84<z.mean()<170 and 30<z.std()<78
        for axis in [0,1]:
            g=np.abs(z-np.roll(z,1,axis=axis))
            boundary=np.take(g,0,axis=axis).mean()
            assert boundary<g.mean()*1.85,(k,axis,boundary,g.mean())
        print('RGBA'[k],round(z.mean(),1),round(z.std(),1),np.percentile(z,[10,90]))
    header=struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,N,N,32,0x28)
    b=header+a[:,:,[2,1,0,3]].tobytes()
    assert len(b)==18+4*N*N
    print('Sky tile',hashlib.sha256(b).hexdigest())
    if '--verify' in sys.argv:
        assert (here/'T_Nightglass.tga').read_bytes()==b
    else:
        (here/'T_Nightglass.tga').write_bytes(b)
if __name__=='__main__':work()

