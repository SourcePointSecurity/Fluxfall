"""Create a periodic, linear, single-fetch material tile for 150 cm of ceramic or painted steel.
R, G hold signed tangent slopes with neutral 128. B holds microsurface roughness.
A holds a restrained abrasion/oxidation mask. No incoming images or external data.
Run python -B Art/GalleriaTile.py (NumPy) or add --verify to measure an existing tile.
"""
from pathlib import Path
import sys,struct
import numpy as np

N=2048
target=Path(__file__).with_name('T_Galleria.tga')
def header():
    return struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,N,N,32,40)
def noise(rng,segments,width=None):
    # Smooth periodic cell noise. Even the sub-centimetre octaves have a wrapped neighbour.
    w=width or segments
    tex=rng.standard_normal((segments,w),dtype=np.float32)
    def grid(n):
        i=np.arange(N,dtype=np.float32)*(n/N)
        j=i.astype(np.int32)
        e=i-j.astype(np.float32)
        return j,(j+1)%n,e*e*(3.-2.*e)
    l,r,h=grid(w)
    t,b,v=grid(segments)
    a=tex[:,l]*(1-h)+tex[:,r]*h
    return a[t,:]*(1-v[:,None])+a[b,:]*v[:,None]

def score(rng,f):
    # Staggered groups of short shallow scores. Each stroke wraps independently.
    for group in range(381):
        x,y=rng.integers(N,size=2)
        tilt=rng.choice((.0,.0,.56,-.82,1.57))+.19*rng.normal()
        for i in range(rng.integers(1,5)):
            radius=1.0+1.9*rng.random()
            length=int(4+rng.exponential(16))
            angle=tilt+.063*rng.normal()
            c,s=np.cos(angle),np.sin(angle)
            a=int(abs(c)*length+radius*2+1)
            b=int(abs(s)*length+radius*2+1)
            dx=np.arange(-a,a+1)
            dy=np.arange(-b,b+1)
            along=(dx[None,:]*c+dy[:,None]*s)/length
            wide=(-dx[None,:]*s+dy[:,None]*c)/radius
            shape=np.clip(1-along**2-wide**2,0,1)**1.18
            f[np.ix_((dy+y+int(c*i*4))%N,(dx+x-int(s*i*4))%N)]+=shape*rng.uniform(.32,1.)
    np.clip(f,0,1,out=f)
def create():
    rng=np.random.default_rng(52164578)
    tide=noise(rng,6)*.58+noise(rng,16)*.42
    stain=noise(rng,32)*.44+noise(rng,86)*.34+noise(rng,190)*.22
    tool=noise(rng,762,37)
    grit=noise(rng,540)*.38+noise(rng,927)*.34+rng.normal(size=(N,N)).astype('f')*.21
    dents=np.zeros((N,N),np.float32)
    score(rng,dents)
    pits=np.clip(grit*1.34+.17*stain-.86,0,1)**1.3
    height=.083*grit+.05*tool+.14*stain+.1*tide-pits*.7-dents*.42
    packed=np.empty((N,N,4),dtype=np.uint8)
    # Subtle slopes. Decode sampled XY as (RG*2-1)*.26 and normalize with Z=1.
    for ch,axis in enumerate((1,0)):
        gradient=np.roll(height,1,axis)-np.roll(height,-1,axis)
        packed[:,:,2-ch]=np.clip(np.rint(128+116*gradient),4,251).astype('u1')
    rough=.475+.048*tide+.067*stain+.037*tool+.044*grit+.172*pits-.125*dents
    wear=.544+.034*tide+.058*stain+.041*grit-.073*pits+.28*dents
    packed[:,:,0]=np.clip(np.rint(255*rough),62,222).astype('u1')
    packed[:,:,3]=np.clip(np.rint(255*wear),28,248).astype('u1')
    target.write_bytes(header()+packed.tobytes())
def verify():
    data=target.read_bytes()
    assert data[:18]==header() and len(data)==N*N*4+18
    x=np.frombuffer(data,dtype='u1',offset=18).reshape((N,N,4))[:,:,[2,1,0,3]].astype('f')
    for i,label in enumerate(('slope X','slope Y','roughness','wear')):
        a=x[:,:,i]
        seam=[np.mean(abs(a[0]-a[-1]))/np.mean(abs(a[1:]-a[:-1])),np.mean(abs(a[:,0]-a[:,-1]))/np.mean(abs(a[:,1:]-a[:,:-1]))]
        print(label,'range',round(a.min()),round(a.max()),'mean',round(a.mean(),2),'sigma',round(a.std(),2),'relative seam',round(seam[0],3),round(seam[1],3))
        assert all(.58<k<1.43 for k in seam) and 5<a.std()<43,label
    assert np.max(abs(x[:,:,:2].mean(axis=(0,1),dtype='f8')-128))<1
    steep=(np.square((x[:,:,:2]-(127.5))*.26/127.5).sum(axis=2))**.5
    print('mean tilt',np.degrees(np.arctan(steep)).mean(),'degrees')
    assert np.quantile(steep,.99)<.19 and steep.max()<.37
    print('Galleria tile passed',N)
if __name__=='__main__':
    if '--verify' not in sys.argv:create()
    verify()

