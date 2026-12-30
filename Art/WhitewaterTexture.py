"""Two-scale swell and refractive filaments, rendered into a seamless linear field."""
from pathlib import Path
import sys, struct, hashlib
import numpy as np
from scipy.ndimage import gaussian_filter
def bake(n=4096):
    raw=np.random.default_rng(0x541D17)
    def layer(sigma):
        a=gaussian_filter(raw.standard_normal((n,n),np.float32),sigma,mode="wrap")
        return np.clip(a/max(float(a.std()),1.e-6),-3,3)
    # Integer spatial frequencies match along both edges. Caustic highlights
    # follow the compression of the surface field instead of uniform glitter.
    tau=np.float32(2*np.pi)
    grid=(np.arange(n,dtype=np.float32)+.5)/n
    x,y=grid[None,:],grid[:,None]
    swell=layer(11.6)
    z=np.zeros_like(swell)
    for dx,dy,a in ((6,2,.64),(2,4,.39),(-7,4,.21),(16,1,.16),(-21,3,.154),(1,12,.19),(5,-26,.117),(3,39,.066),(91,31,.014),(26,136,.011)):
        phase=a*.237*swell
        z+=a*np.sin(tau*(dx*x+dy*y)+phase)
    z+=layer(3.8)*.021+layer(1.3)*.004
    def slope(a,j):
        return np.roll(a,1,j)-np.roll(a,-1,j)
    sx=slope(z,1);sy=slope(z,0)
    # Approximate focus of refracted sunlight through the local Hessian.
    k=81.
    jac=(1.+k*slope(sx,1))*(1.+k*slope(sy,0))-(k*slope(sx,0))**2
    bright=np.exp(-1.3*np.abs(jac))*.92
    bright=gaussian_filter(bright,1.68,mode="wrap")
    lace=swell+.52*np.sin(tau*(28*x-17*y+z*.15))
    bones=np.exp(-np.abs(lace)*6.6)
    caustic=np.clip(.13+bright*.64+.66*bones+.12*z,.01,.99)
    foam=np.clip((np.hypot(sx,sy)-.004)*4.95+.035*swell+.43*bright,.006,.996)
    data=np.empty((n,n,4),np.uint8)
    for j,p in enumerate((caustic,.5+5.86*sy,.5+5.86*sx,foam)):
        data[:,:,j]=np.rint(np.clip(p,.002,.998)*255)
    assert np.all(data.std(axis=(0,1))>12)
    for d in (0,1):
        seam=np.abs(np.take(data,0,d).astype(float)-np.take(data,n-1,d)).mean()
        avg=np.abs(np.take(data,127,d).astype(float)-np.take(data,128,d)).mean()
        assert seam<avg*2.15
    blob=struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,n,n,32,40)+data.tobytes()
    path=Path(__file__).with_name("T_Whitewater.tga")
    if '--verify' in sys.argv:assert path.read_bytes()==blob
    else:path.write_bytes(blob)
    print("WHITEWATER",n,len(blob),data.std(axis=(0,1)).round(2),hashlib.sha256(blob).hexdigest()[:12])
if __name__=='__main__':bake()
