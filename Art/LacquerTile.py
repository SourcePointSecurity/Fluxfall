"""An original tile of brushed metal under paint. Build with Python, NumPy and SciPy.
The two derivative channels are tangent slopes. Blue holds the burnish. Alpha
isolates grooves and exposed edges. The game and Unreal bake need no SciPy.
"""
from pathlib import Path
import sys,struct,math,hashlib
import numpy as np
from scipy.ndimage import gaussian_filter, map_coordinates
N=4096
TARGET=Path(__file__).with_name("T_Lacquer.tga")
def header():return struct.pack("<BBBHHBHHHHBB",0,0,2,0,0,0,0,0,N,N,32,40)

def grain(rng,rows,columns):
    # Cubic toroidal field. Evaluate in bands to bound temporary storage.
    knots=rng.standard_normal((rows,columns),dtype=np.float32)
    out=np.empty((N,N),dtype=np.float32)
    k=min(3,2 if columns>128 else 3)
    x=np.arange(N,dtype=np.float32)*(columns/N)
    for start in range(0,N,256):
        y=np.arange(start,start+256,dtype=np.float32)*(rows/N)
        coords=np.broadcast_arrays(y[:,None],x[None,:])
        out[start:start+256]=map_coordinates(knots,coords,mode='grid-wrap',order=k)
    return out

def steel(seed=731157):
    rng=np.random.default_rng(seed)
    # Short drags made by grit on a rubbing block. Each drag is a groove
    # with two raised edges. Adjacent fine cuts make the stroke asymmetric.
    groove=np.zeros((N,N),'f')
    nick=groove.copy()
    mask=N-1
    def drag(x,y,a,half,w,amp):
        u,v=math.cos(a),math.sin(a)
        mx=math.ceil(abs(half*u)+2*w)
        my=math.ceil(abs(half*v)+2*w)
        yy,xx=np.mgrid[-my:my+1,-mx:mx+1]
        t=(xx*u+yy*v)/half
        h=(yy*u-xx*v+.28*np.sin(7*t))/w
        q=np.maximum(0,1.-t*t)
        # Smooth elliptical ends. Mild directional raised lip on one side.
        r=np.maximum(0,1.-h*h)
        lip=np.maximum(0,1.-(h-1.13)**2*3)
        iy=(yy+y)&mask
        ix=(xx+x)&mask
        groove[iy,ix]+=amp*q*(lip*.29-r)
        nick[iy,ix]=np.maximum(nick[iy,ix],amp*q*r)
    for i in range(990):
        x,y=rng.integers(0,N,2)
        a=float(rng.choice([.09,-.17,.37,-.66,1.11,1.36]))+rng.uniform(-.12,.12)
        w=rng.uniform(.95,3.7)
        length=rng.uniform(8,64) if i%8 else rng.uniform(54,212)
        for j in range(1+int(i%3==1)*2):
            drag(x,y,a,length,w,rng.uniform(.32,.94))
            x+=rng.integers(-17,23)
            y+=rng.integers(-13,22)
            a+=rng.normal(0,.021)
            length*=rng.uniform(.48,.72)
            w*=.75
    # Orange peel in the clear coat, a directional finish at two line widths
    # and hand polishing in broad arcs. Perturbations are seamless.
    haze=grain(rng,11,13)
    burn=.49*haze+.31*grain(rng,45,6)+.2*grain(rng,255,16)
    source=rng.standard_normal((N,N),dtype=np.float32)
    brush=gaussian_filter(source,(.53,5.1),mode='wrap')*4.65
    brush+=gaussian_filter(source,(1.53,22.6),mode='wrap')*8.
    grains=gaussian_filter(source,.8,mode='wrap')*2.8
    fleck=.65*grain(rng,55,76)+.45*burn+.22*grains
    wear=np.clip((fleck-1.37)*1.85,0,1)
    nick=np.maximum(nick,wear)
    relief=.71*groove+.16*brush+.075*grains-.4*wear
    data=np.empty((N,N,4),dtype='u1')
    for k in (0,1):
        slope=(np.roll(relief,1,k)-np.roll(relief,-1,k))*.5
        broad=(np.roll(groove,4,k)-np.roll(groove,-4,k))*.5
        data[:,:,k+1]=np.clip(np.rint(127.5+309*slope+106*broad),4,251)
    data[:,:,0]=np.clip(np.rint(127.5+39*burn+15*brush+13*grains-72*nick),15,240)
    data[:,:,3]=np.clip(np.rint(nick*246),0,255)
    return header()+data.tobytes()

def verify():
    data=TARGET.read_bytes()
    assert len(data)==18+N*N*4 and data[:18]==header()
    px=np.frombuffer(data,offset=18,dtype='u1').reshape((N,N,4))
    for i,label in enumerate(('Y slope','X slope','burnish','scuffed areas')):
        a=px[:,:,[1,2,0,3][i]].astype('f')
        sigma=a.std()
        mean=a.mean()
        # Boundary in either direction must be comparable to a random row.
        seams=[]
        for x in (a,a.T):
            inner=np.mean(np.abs(x[2::9]-x[1:-1:9][:len(x[2::9])]))
            seams.append(float(np.mean(abs(x[-1]-x[0]))/(inner+.00001)))
        print(label,'mean and spread',round(float(mean),2),round(float(sigma),2),'seams',[round(x,3) for x in seams])
        if i<3:
            assert abs(mean-127.5)<12 and 8<sigma<75 and all(.60<x<1.52 for x in seams)
        else:
            assert 1<mean<35 and .0001<float((a>135).mean())<.15
    print('Lacquer surface validated',N,hashlib.sha256(data).hexdigest())

if __name__=='__main__':
    if '--verify' not in sys.argv:TARGET.write_bytes(steel())
    verify()

