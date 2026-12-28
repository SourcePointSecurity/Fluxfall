"""Pack a 25 cm swatch with 2/2 twill in RG, dye in B, and brushed metal in A.
Use python -B Art/ArgentTile.py or --verify to audit the swatch already on disk.
Texture generation requires NumPy and SciPy. Textures ship prebuilt.
"""
from pathlib import Path
import sys,struct
import numpy as np
from scipy.ndimage import map_coordinates,gaussian_filter
N=2048
target=Path(__file__).with_name('T_Argent.tga')
def header():return struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,N,N,32,40)
def create():
    rng=np.random.default_rng(700515)
    y,x=np.mgrid[:N,:N].astype('f')
    def periodic(n,m=None):
        m=m or n
        return map_coordinates(rng.normal(size=(n,m)).astype('f'),(y*(n/N),x*(m/N)),order=3,mode='grid-wrap')
    # A two-up, two-down repeat shifts one yarn at each pass. The warp is
    # subtly bowed and the visible yarn crossing is wide relative to its shadow.
    u=2*np.pi*((x+y*.25)*.09375+.049*periodic(24,6)+.016*periodic(136,46))
    v=2*np.pi*((y-x*.25)*.09375+.043*periodic(6,24)+.019*periodic(51,142))
    w=.5+.5*np.tanh(2.8*np.cos((u-v)*.25-.7854))
    cross=(1+np.cos(u))*.5
    filling=(1+np.cos(v))*.5
    tall=(cross**.56)*w+(filling**.56)*(1-w)
    cabling=np.cos(2*u+.75*v)*w+np.cos(2*v-.75*u)*(1-w)
    dye=periodic(27)+.52*periodic(87)
    scuff=np.clip(.64*periodic(31)+.46*periodic(152)+.37*periodic(61,479)-1.26,0.,1.)
    fiber=rng.normal(size=(N,N)).astype('f')
    height=.91*tall+.10*cabling+.035*fiber+.12*scuff+.11*dye
    brush=.59*periodic(812,34)+.29*periodic(394,22)+.19*fiber
    brush=gaussian_filter(brush,(.48,1.02),mode='wrap')+.5*periodic(166,13)+.31*dye
    packed=np.empty((N,N,4),'u1')
    for ch,axis in enumerate((1,0)):
        gradient=np.roll(height,1,axis)-np.roll(height,-1,axis)
        packed[:,:,2-ch]=np.clip(np.rint(128+114*gradient),3,252).astype('u1')
    packed[:,:,0]=np.clip(np.rint(58+tall*115+11*cabling+10*dye+8*fiber+17*scuff),16,235).astype('u1')
    packed[:,:,3]=np.clip(np.rint(127.5+38*brush+31*scuff),17,238).astype('u1')
    target.write_bytes(header()+packed.tobytes())
def verify():
    data=target.read_bytes()
    assert data[:18]==header() and len(data)==N*N*4+18
    x=np.frombuffer(data,dtype='u1',offset=18).reshape((N,N,4))[:,:,[2,1,0,3]].astype('f')
    for i,label in enumerate(('slope X','slope Y','dye','brush')):
        a=x[:,:,i]
        seam=[np.mean(abs(a[0]-a[-1]))/np.mean(abs(a[1:]-a[:-1])),np.mean(abs(a[:,0]-a[:,-1]))/np.mean(abs(a[:,1:]-a[:,:-1]))]
        print(label,'range',round(a.min()),round(a.max()),'mean',round(a.mean(),2),'sigma',round(a.std(),2),'relative seam',round(seam[0],3),round(seam[1],3))
        assert all(.63<k<1.49 for k in seam) and 14<a.std()<56,label
    assert np.max(abs(x[:,:,:2].mean(axis=(0,1),dtype='f8')-128))<1
    assert np.mean(abs(np.diff(x[:,:,3],axis=0)))>2.65*np.mean(abs(np.diff(x[:,:,3],axis=1)))
    # Integrated slope in tangent space at material defaults.
    slopes=np.linalg.norm((x[:,:,:2]-127.5)*(.42*1.18/127.5),axis=2)
    print('fabric tilt',np.mean(np.degrees(np.arctan(slopes))),'degrees')
    assert .18<np.quantile(slopes,.99)<.54 and slopes.max()<.7
    for dim in [2,4,8,16,32,64]:
        m=x.reshape(N//dim,dim,N//dim,dim,4).mean(axis=(1,3))
        print('mip',N//dim,'dye sigma',round(m[:,:,2].std(),2),'brush sigma',round(m[:,:,3].std(),2))
        assert 2<m[:,:,2].std()<50
    print('Argent swatch passed',N)
if __name__=='__main__':
    if '--verify' not in sys.argv:create()
    verify()
