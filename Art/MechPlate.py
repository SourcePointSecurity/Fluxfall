"""Build an original seamless 4K relief map for the five foundry machines.

The packed 32-bit TGA uses R/G for signed tangent gradients, B for polish,
A for bare alloy and scored paint. It repeats every 96 cm in MechBake.py.
Only NumPy and SciPy are used to author it. Unreal reads the baked result.
"""
from pathlib import Path
import argparse,math,hashlib,struct,sys
import numpy as np
from scipy.ndimage import gaussian_filter,map_coordinates
sys.dont_write_bytecode=True
ART=Path(__file__).resolve().parent
ROOT=ART.parent
PROJECT=ROOT if (ROOT/'Rounds/VerifyMotion.py').is_file() else ROOT.parents[2]
TARGET=ART/'T_MechPlate.tga'
PROOF=PROJECT/'Saved/Release13/MechProof'
SIDE=4096
N=SIDE
def header():return struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,N,N,32,40)
def clip(v):return np.clip(v,0.,1.)
def lattice(rng,h,w):
    # Periodic softened value noise. Evaluate in strips to reduce peak RAM.
    src=rng.standard_normal((h,w),dtype=np.float32)
    out=np.empty((N,N),'f')
    x=np.arange(N,dtype='f')*(w/N)
    for i in range(0,N,256):
        y=np.arange(i,i+256,dtype='f')*(h/N)
        out[i:i+256]=map_coordinates(src,np.broadcast_arrays(y[:,None],x[None,:]),
                      order=3,mode='grid-wrap',prefilter=True)
    return out

def relief(seed=2510703):
    rng=np.random.default_rng(seed)
    cuts=np.zeros((N,N),'f')
    alloy=np.zeros_like(cuts)
    lacquer=np.zeros_like(cuts)
    # Staggered strips over bands of forged armor. Angled end caps,
    # knurling, inset hex bolts, angled service marks and recessed seams.
    x=np.arange(N,dtype='f')[None,:]
    for i in range(0,N,128):
        ys=slice(i,i+128)
        y=np.arange(i,i+128,dtype='f')[:,None]
        row=np.floor((y+192)/1024.)
        u=(x+row*512+93)%2048-1024
        v=(y+192)%1024-512
        a,b=np.abs(u),np.abs(v)
        seam=np.minimum(np.minimum(1011-a,501-b),(1324.-a-b)*.707)
        cut=clip((8.-np.abs(seam))/6.)
        rim=clip((16.-np.abs(seam-9.))/7.)*(1.-cut)
        fastener=np.hypot(a-779,b-412)
        hx=np.abs(a-779)
        hy=np.abs(b-412)
        hexagon=np.maximum(.866*hx+.5*hy,hy)
        ring=clip((4.8-np.abs(fastener-21.))*.38)
        recess=clip((11.-hexagon)*.72)
        top=clip((19.-fastener)*.36)
        # Two shallow angled strips by the seam. Wear exposes the steel
        # along one edge and pools in the countersinks.
        strip=clip((425.-a)/5.)*clip((51.-np.abs(b-429))/5.)
        teeth=clip((24.-np.abs((u+v*.51)%118.-59.))/5.)
        stripe=strip*teeth
        arc=clip((3.-np.abs(np.hypot((a-420)*.62,(b-520)) - 117.))*.4)*clip((b-399.)*.17)*clip((a-426.)*.13)
        cuts[ys]+=(-1.77*cut+.51*rim-1.26*recess-1.89*ring+.64*top+.24*stripe-.46*arc)
        alloy[ys]=np.maximum.reduce([.49*rim,.27*cut,.64*top,.24*ring,.42*stripe,.36*arc])
        lacquer[ys]=(-.43*cut+.067*rim-.53*recess-.38*ring+.19*top+.12*stripe-.08*arc)
    # Thousands of individual nicks, gouges, curled tooth arcs and chips.
    # Sample each in its own tight box and wrap it across both boundaries.
    for j in range(1831):
        X,Y=rng.integers(0,N,2)
        theta=rng.uniform(0,math.tau)
        if j%3:theta=rng.normal(.21,.23)
        c,s=math.cos(theta),math.sin(theta)
        w=rng.uniform(1.3,5.9)
        d=rng.uniform(7.,72.) if j%9 else rng.uniform(83.,243.)
        curl=rng.normal(0,w*.97)
        dw=3*w+abs(curl)
        mx,my=math.ceil(d*abs(c)+dw),math.ceil(d*abs(s)+dw)
        y,x=np.ogrid[-my:my+1,-mx:mx+1]
        ix,iy=(x+X)&(N-1),(y+Y)&(N-1)
        t=(x*c+y*s)/d
        h=(y*c-x*s+curl*t*t+.36*np.sin(14.*t))/w
        pressure=clip(1.-t*t)*rng.uniform(.35,1.)
        score=clip(1.-h*h)*pressure
        burr=clip(1.-(h+.97)**2*2.8)*pressure
        cuts[iy,ix]+=.32*burr-.93*score
        lacquer[iy,ix]+=.12*burr-.31*score
        alloy[iy,ix]=np.maximum(alloy[iy,ix],score)
    raw=rng.standard_normal((N,N),dtype=np.float32)
    sand=gaussian_filter(raw,(.81,5.6),mode='wrap')*6.
    sand+=gaussian_filter(raw,(2.4,23.),mode='wrap')*8.1
    grit=gaussian_filter(raw,.57,mode='wrap')*1.94
    del raw
    patina=.57*lattice(rng,12,14)
    patina+=.23*lattice(rng,47,33)+.17*lattice(rng,107,13)
    chips=clip((patina+.46*lattice(rng,92,87)+.38*grit-1.23)*1.62)
    alloy=np.maximum(alloy,chips)
    cuts+=.119*sand+.093*grit-.51*chips+.36*patina
    lacquer+=.29*patina+.064*sand+.073*grit-.17*chips
    del sand,grit,patina,chips
    bgra=np.empty((N,N,4),'u1')
    for axis,index in ((0,1),(1,2)):
        slope=(np.roll(cuts,1,axis)-np.roll(cuts,-1,axis))*.5
        slope+=(np.roll(cuts,4,axis)-np.roll(cuts,-4,axis))*.21
        bgra[:,:,index]=np.clip(np.rint(127.5+238.*slope),3.,252.)
    bgra[:,:,0]=np.clip(np.rint(127.5+207.*lacquer),8.,247.)
    bgra[:,:,3]=np.rint(251.*clip(alloy)).astype('u1')
    # Put the local part origin inside a panel so that the central lens
    # and knuckle surfaces do not repeatedly show the same seam.
    return np.roll(bgra,(-357,-3291),axis=(0,1))

def inspect(proof):
    with TARGET.open('rb') as stream:
        assert stream.read(18)==header()
        img=np.fromfile(stream,'u1').reshape((N,N,4))
    digest=hashlib.sha256(img).hexdigest()
    for idx,name in enumerate(('Polish','Y slope','X slope','Exposed steel')):
        a=img[...,idx].astype('f')
        mean,sigma=float(a.mean()),float(a.std())
        seams=[]
        for v in (a,a.T):
            typical=np.abs(v[2::7]-v[1:-1:7]).mean()
            seams.append(float(np.abs(v[-1]-v[0]).mean())/(typical+.00001))
        print(f'  {name} mean {mean:.2f} spread {sigma:.2f} seam ratios {seams[0]:.3f}, {seams[1]:.3f}')
        if idx<3:
            assert 115<mean<140 and 10<sigma<68
            assert min(seams)>.38 and max(seams)<1.81
        else:
            assert 3<mean<39 and .003<np.mean(a>151)<.15
            assert min(seams)>.46 and max(seams)<1.78
    print('PASS seamless 4096 x 4096 MechPlate',digest)
    if proof:
        from PIL import Image
        PROOF.mkdir(exist_ok=True,parents=True)
        # Approximate grazing light for the material proof. This is generated
        # from the source channels without a second authoring texture.
        block=img[550:1420,580:2260].astype('f')/255.
        polish,sy,sx,nick=np.moveaxis(block,-1,0)
        lit=np.clip(.64+.66*(sx-.5)-.57*(sy-.5)+.34*(polish-.5),.07,1.15)
        dye=np.array([146.,59.,41.])[None,None,:]
        metal=np.array([191.,204.,218.])[None,None,:]
        color=dye+(metal-dye)*nick[...,None]*.79
        rgb=color*lit[...,None]+44*np.power(lit[...,None],7)
        Image.fromarray(np.clip(rgb,0.,255.).astype('u1')).save(PROOF/'Plate.png')

if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--verify',action='store_true')
    cli.add_argument('--proof',action='store_true')
    args=cli.parse_args()
    assert __debug__
    if not args.verify:
        img=relief()
        with TARGET.open('wb') as stream:
            stream.write(header());img.tofile(stream)
    inspect(args.proof)
