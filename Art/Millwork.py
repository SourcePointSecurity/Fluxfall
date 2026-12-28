"""Synthesize a linear, periodic 2K material data map for the industrial kit.

R and G carry surface slopes. B is broken topcoat. A is the base-metal
response with vertical mineral trails. All channels are linear and unsigned.
The source heights never sample photographs or previously lit color imagery.
"""
import argparse
from pathlib import Path
import cv2
import numpy as np
import struct
cv2.setNumThreads(1)
N=2048
OUT=Path(__file__).with_name('T_Millwork.tga')
def build():
    rng=np.random.default_rng(63077)
    yy,xx=np.mgrid[0:N,0:N].astype(np.float32)
    def sample(sx,sy=0):
        sy=sy or sx
        cells=rng.standard_normal((sy,sx)).astype(np.float32)
        return cv2.remap(cells,xx*(sx/N),yy*(sy/N),cv2.INTER_CUBIC,borderMode=cv2.BORDER_WRAP)
    def blur(a,r):
        pad=int(r*4)+2
        b=np.pad(a,pad,mode='wrap')
        return cv2.GaussianBlur(b,(0,0),r)[pad:-pad,pad:-pad]
    def spread(canvas,ax,az,bx,bz,width,value):
        for x in (-N,0,N):
            for z in (-N,0,N):
                if min(ax,bx)+x>N+width or max(ax,bx)+x < -width:continue
                if min(az,bz)+z>N+width or max(az,bz)+z < -width:continue
                cv2.line(canvas,(ax+x,az+z),(bx+x,bz+z),float(value),width)
    def norm(x):return np.clip(x,0.,1.)
    # Grain rolls across a forged plate. Coarse crystals follow the rollers
    # with isolated deep scoring across their direction of travel.
    large=sample(7)+sample(13)*.57+sample(37)*.30
    grain=sample(19,864)*.83+sample(94,1510)*.38
    fine=sample(162)+.54*sample(484)+.38*sample(1124)
    dust=rng.standard_normal((N,N)).astype(np.float32)
    scar=np.zeros_like(large)
    for i in range(171):
        ax,az=rng.integers(0,N,2)
        heading=rng.uniform(-.12,.12) if i%4 else rng.uniform(-2.,2.)
        for j in range(rng.integers(2,7)):
            length=rng.integers(12,180)
            t=heading+rng.uniform(-.03,.03)
            sx=ax+rng.integers(-32,32);sz=az+rng.integers(-13,13)
            spread(scar,sx,sz,sx+int(np.cos(t)*length),sz+int(np.sin(t)*length),int(rng.choice([1,1,2,3])),rng.uniform(.24,.97))
    scratches=blur(scar,.91)
    drips=np.zeros_like(large)
    for i in range(88):
        x,z=rng.integers(0,N,2)
        for j in range(rng.integers(1,8)):
            sx=x+rng.integers(-35,36)
            spread(drips,sx,z,sx+rng.integers(-2,3),z+rng.integers(67,540),int(rng.integers(1,18)),rng.uniform(.31,.99))
    stains=blur(drips,6.3)*.65+blur(drips,1.5)*.35
    stains*=norm(.71+fine*.18+large*.23)
    pepper=norm(.53*sample(50)+fine*.57+dust*.38+large*.35-1.06)
    chips=norm((large*.53+fine*.36+pepper*.65+dust*.27-1.11)*2.9)
    chips=norm(blur(chips,.78)+.32*pepper+scratches*.87)
    height=.021*large+.038*grain+.094*fine+.032*dust-.67*chips-.108*stains-.53*scratches
    h=blur(height,.58)
    dx=(np.roll(h,1,axis=1)-np.roll(h,-1,axis=1))
    dz=(np.roll(h,1,axis=0)-np.roll(h,-1,axis=0))
    sheen=norm(.57+.079*large+.043*fine+.033*grain-.32*stains-.19*chips+.022*dust)
    # TGA disk order is BGRA. Origin at top left, eight attribute bits.
    packed=np.rint(norm(np.stack((chips,.5+.92*dz,.5+.92*dx,sheen),axis=2))*255.).astype(np.uint8)
    header=struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,N,N,32,40)
    return header+packed.tobytes()
def validate(raw):
    assert len(raw)==18+4*N*N
    tex=np.frombuffer(raw,dtype=np.uint8,offset=18).reshape(N,N,4).astype(np.float32)/255.
    for i,label in enumerate(['exposed','slopeZ','slopeX','deposit']):
        a=tex[:,:,i]
        print(label,'mean %.4f std %.4f'%(a.mean(),a.std()))
        assert a.std()>.035
        for x in (a,a.T):
            border=np.abs(x[0]-x[-1]).mean()
            raw=np.abs(x[1:]-x[:-1]).mean()
            assert border<raw*1.8+.005,(label,border,raw)
    assert max(abs(tex[:,:,i].mean()-.5) for i in (1,2))<.005
    assert .01<(tex[:,:,0]>.54).mean()<.28
    print('PASS packed coating, unbiased slopes and periodic edges')
if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--write',action='store_true')
    a=parser.parse_args()
    src=build()
    validate(src)
    if a.write:OUT.write_bytes(src)
    assert OUT.read_bytes()==src
