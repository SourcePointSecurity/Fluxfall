"""Analytic high dynamic range light fields for the district Sky Lights.
The maps contain no imagery or capture of gameplay. Each projects a continuous
sky lobe, scattered daylight, industrial skyline and reflected ground bounce
onto a lat-long dome. The arena yaws the lighting to follow its generated key.
Run with ordinary Python and NumPy. Use --write before BorealImport.py.
"""
from pathlib import Path
import argparse,math,hashlib
import numpy as np

ROOT=Path(__file__).resolve().parents[1]
HOME=ROOT/'Saved'/'Boreal'/'Radiance'
PROFILES=(
 # asset, solar elevation, zenith, horizon, ground, solar energy, beacon, steel
 ('TC_Meridian',39,(.21,.43,.85),(1.38,1.56,1.91),(.088,.109,.14),(17.8,14.9,11.6),(1.78,2.18,2.72),(.081,.121,.189)),
 ('TC_Smelter',21,(.17,.26,.44),(1.62,.85,.44),(.17,.09,.057),(23.1,9.2,2.6),(2.81,.86,.136),(.13,.102,.097)),
 ('TC_Firn',31,(.28,.47,.82),(1.21,1.37,1.65),(.26,.32,.38),(14.7,14.1,13.8),(1.07,2.44,3.12),(.101,.139,.225)),
 ('TC_Cobalt',23,(.075,.031,.165),(.387,.335,.735),(.082,.074,.129),(6.78,3.76,10.1),(.49,2.27,3.98),(.039,.056,.114))
)
def ease(a,b,x):
    t=((x-a)/(b-a)).clip(0,1)
    return t*t*(3-2*t)
WIDTH=4096
def field(index,w=WIDTH,first=0,last=None):
    name,latitude,*inks=PROFILES[index]
    zenith,horizon,floor,key,signal,steel=map(np.array,inks)
    az=(np.arange(w)[None,:]+.5)*math.tau/w-math.pi
    alt=math.pi*(.5-(np.arange(first,w//2 if last is None else last)[:,None]+.5)/(w//2))
    z=np.sin(alt)
    x,y=np.cos(alt)*np.cos(az),np.cos(alt)*np.sin(az)
    def c(s): return s[:,:,None]
    def blend(a,b,s):return a+c(s)*(b-a)
    view=np.stack((x,y,z+0*x),-1)
    beta=math.radians(latitude)
    fall=(view@[math.cos(beta),0,math.sin(beta)]).clip(0,1)
    bands=np.zeros_like(x)
    # Continuous spherical cloud noise. Neither seam nor poles require padding.
    rng=np.random.default_rng(index+159)
    for scale,amount in ((6,.58),(13,.32),(24,.17),(50,.093),(87,.037),(163,.021),(373,.013),(691,.005)):
        direction=rng.normal(size=(3,3))*np.array([1,1,2])
        bands+=np.sin(view@(direction.T*scale)).sum(-1)*amount
    veil=ease(-.4,1.73,bands)*ease(.05,.37,z)
    daylight=blend(horizon,zenith,ease(.02,1,z)**.39)+c(veil)*horizon*.29
    solar=(fall**280+.084*fall**9+.06*fall**26)*(1-.37*veil)
    daylight+=c(solar)*key
    # The lower dome contributes broad, less saturated reflections. Warm
    # loading strips remain readable through rough steel and clear coat.
    road=(1.-ease(.015,.074,abs(y)))*ease(.14,.65,-z)*ease(.003,.4,abs(x))
    ground=floor*c(.86+.34*ease(-1.,0,z))+.19*signal*c(road)
    env=blend(ground,daylight,ease(-.064,.046,z))
    # The angular silhouettes are scaled by district. Sample in azimuth so
    # the full ring wraps seamlessly across an exact whole number of bays.
    u=(az/math.tau+.5)*(34+index*2)
    m=np.floor(u)%72
    g=np.abs((u%1.)-.5)
    deck=np.sin(m*93.171+8.13*index)*.5+.5
    high=deck**2*.39+.074+.045*np.sin(m*73)
    edge=(1-ease(.33,.41,g))*ease(-.23,-.09,z)*(1-ease(high-.017,high+.008,z))
    line=(1.-ease(.002,.021,np.abs(z-high+.035)))*ease(.11,.23,deck)
    column=(1.-ease(.009,.045,abs(g-.24)))*ease(-.042,.014,z)
    trim=ease(.32,.55,deck)*.27*column+.76*line
    # Fine pilasters and sparse illuminated slit windows on each building.
    # Work in angular coordinates so every bay closes at the panorama seam.
    panes=1.-ease(.078,.137,abs((u*5.)%1.-.5))
    floors=1.-ease(.071,.13,abs(((high-z)*24.)%1.-.5))
    lit=ease(-.09,.05,z)*ease(.05,.46,np.sin(np.floor(u*5.)*5.7+np.floor((high-z)*24.)*3.7))
    trim+=.31*panes*floors*lit
    plane=(.57+.74*deck+.32*ease(-.23,.32,z))
    env=blend(env,c(plane)*steel+c(trim)*signal,edge)
    # Long reflectors along the work floors, with wide gaps at the corners.
    rail=(1.-ease(.004,.021,abs(z+.179)))*ease(-.30,.48,np.sin(5*az+.33))
    env+=c(rail)*(.17*signal+.14*horizon)
    return env
def rgbe(env):
    _,e=np.frexp(env.max(axis=-1))
    scale=np.exp2(8.-e)
    return np.concatenate((env*scale[:,:,None],(e+128)[:,:,None]),axis=-1).clip(0,255).astype(np.uint8)
def encode(scene):
    h,w,_=scene.shape
    buf=bytearray(b'#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n')
    buf+=f'-Y {h} +X {w}\n'.encode()
    for row in scene:
        buf+=bytes((2,2,w>>8,w&255))
        for channel in row.T:
            for i in range(0,len(channel),128):
                run=channel[i:i+128]
                buf.append(len(run))
                buf+=run.tobytes()
    return bytes(buf)
def bake(write):
    digests=set()
    if write:HOME.mkdir(parents=True,exist_ok=True)
    for n,(name,*_) in enumerate(PROFILES):
        # Evaluate in strips so staging four full HDR panoramas does not
        # require a second full sphere worth of temporary FP64 arrays.
        w=WIDTH
        field0=np.empty((w//2,w,3),dtype=np.float32)
        for y in range(0,w//2,64):
            field0[y:y+64]=field(n,w,y,y+64)
        assert np.isfinite(field0).all() and .007<field0.min()<.1
        assert 6<field0.max()<32 and field0.shape==(WIDTH//2,WIDTH,3)
        rgb=rgbe(field0)
        assert (rgb[:,:,3]>0).all()
        recover=rgb[:,:,:3]*np.exp2(rgb[:,:,3:].astype(float)-136.)
        err=abs(field0-recover).max(axis=-1)/field0.max(axis=-1)
        assert err.max()<1/127
        pixels=encode(rgb)
        out=HOME/(name+'.hdr')
        if write:out.write_bytes(pixels)
        digest=hashlib.sha256(pixels).hexdigest()
        if not write and out.is_file():assert out.read_bytes()==pixels
        digests.add(digest)
        print(name,'peak %.3f energy %.4f RGBE err %.5f'%(field0.max(),field0.mean(),err.max()),digest[:18])
    assert len(digests)==4
    print('PASS 4 calibrated radiance cubes,',2*WIDTH*WIDTH,'sky and horizon samples')
if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--write',action='store_true')
    bake(parser.parse_args().write)
