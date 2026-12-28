"""Make the Cistern 150 cm tile. RG encode tangent slope, B roughness and A mineral coverage.
Repeatable at 2048 square. Uses NumPy and SciPy. --verify measures the existing packed file.
"""
from pathlib import Path
import sys,struct
import numpy as np
from scipy.spatial import cKDTree
from scipy.ndimage import map_coordinates, gaussian_filter
N=2048
target=Path(__file__).with_name('T_Cistern.tga')
def header():
    return struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,N,N,32,40)
def periodic(rng,n,m=None):
    src=rng.normal(size=(n,m or n)).astype('f')
    y,x=np.mgrid[:N,:N].astype('f')
    return map_coordinates(src,(y*(n/N),x*((m or n)/N)),order=3,mode='grid-wrap')
def crackle(rng):
    # Distances in a periodic point cloud. Distort the boundaries with a
    # soft wave to mimic tension along a fired, cooling glaze.
    wobble=periodic(rng,18)*6+periodic(rng,59)*1.55
    sites=cKDTree(rng.random((166,2))*N,boxsize=N)
    out=np.empty((N,N),np.float32)
    for start in range(0,N,64):
        y,x=np.mgrid[start:start+64,:N]
        x=x+wobble[start:start+64]
        y=y+wobble[:,start:start+64].T
        d=sites.query(np.stack([x,y],-1),k=2,workers=2)[0]
        out[start:start+64]=d[:,:,1]-d[:,:,0]
    return out
def create():
    rng=np.random.default_rng(596413)
    glaze=periodic(rng,11)*.61+periodic(rng,23)*.36
    drip=periodic(rng,8,85)*.65+periodic(rng,23,280)*.27+periodic(rng,77,850)*.11
    smear=gaussian_filter(drip,(8,1.35),mode='wrap')
    polish=periodic(rng,711,41)
    lime=np.clip(.61*glaze+.43*smear+.36*periodic(rng,87)+.2*periodic(rng,212)-.15,0,1)
    fine=periodic(rng,610)*.59+rng.normal(size=(N,N)).astype('f')*.22
    pores=np.clip(fine+.19*glaze-.69,0.,1.)**1.25
    glaze_gap=crackle(rng)
    sliver=np.exp(-glaze_gap*.54)*np.clip(.42-.42*glaze+.24*drip,.02,.96)
    rim=np.exp(-abs(glaze_gap-6.)*.29)*.42
    slope=.21*glaze+.069*drip+.105*lime+.055*polish+.078*fine-.54*pores-.5*sliver+.051*rim
    packed=np.empty((N,N,4),'u1')
    for ch,axis in enumerate((1,0)):
        gradient=np.roll(slope,1,axis)-np.roll(slope,-1,axis)
        packed[:,:,2-ch]=np.clip(np.rint(128+122*gradient),5,250).astype('u1')
    rough=.36+.032*glaze-.078*smear+.046*fine+.091*pores+.25*lime+.15*sliver
    color=.51+.056*glaze+.099*smear+.23*lime+.042*fine-.13*pores-.24*sliver+.089*rim
    packed[:,:,0]=np.clip(np.rint(255*rough),46,221).astype('u1')
    packed[:,:,3]=np.clip(np.rint(255*color),20,246).astype('u1')
    target.write_bytes(header()+packed.tobytes())
def verify():
    data=target.read_bytes()
    assert data[:18]==header() and len(data)==N*N*4+18
    x=np.frombuffer(data,dtype='u1',offset=18).reshape((N,N,4))[:,:,[2,1,0,3]].astype('f')
    for i,label in enumerate(('slope X','slope Y','roughness','mineral')):
        a=x[:,:,i]
        seam=[np.mean(abs(a[0]-a[-1]))/np.mean(abs(a[1:]-a[:-1])),np.mean(abs(a[:,0]-a[:,-1]))/np.mean(abs(a[:,1:]-a[:,:-1]))]
        print(label,'range',round(a.min()),round(a.max()),'mean',round(a.mean(),2),'sigma',round(a.std(),2),'relative seam',round(seam[0],3),round(seam[1],3))
        assert all(.56<k<1.56 for k in seam) and 6<a.std()<46,label
    assert np.max(abs(x[:,:,:2].mean(axis=(0,1),dtype='f8')-128))<1
    steep=(np.square((x[:,:,:2]-(127.5))*.31/127.5).sum(axis=2))**.5
    print('mean tilt',np.degrees(np.arctan(steep)).mean(),'degrees')
    assert np.quantile(steep,.99)<.24 and steep.max()<.45
    assert x[:,:,2].mean()<124 and (x[:,:,2]<72).mean()>.044
    print('Cistern tile passed',N)
if __name__=='__main__':
    if '--verify' not in sys.argv:create()
    verify()
