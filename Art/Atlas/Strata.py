"""Build the seamless linear BC7 source for the Atlas skyline finish.

Run with Python and NumPy. The four planes encode stone tone, open faults,
deposition layers and runoff. The fields are periodic in both directions.
"""
import sys,struct,hashlib
from pathlib import Path
import numpy as np
side=2048
def sat(x):return np.clip(x,0.,1.)
def smooth(x):
    x=sat(x)
    return x*x*(3.-2.*x)
def lattice(seed,n,m,x,y):
    r=np.random.default_rng(seed)
    grid=r.uniform(-1.,1.,size=(m,n))
    i=x*n;j=y*m
    l=np.floor(i).astype('i4');b=np.floor(j).astype('i4')
    a=smooth(i-l);h=smooth(j-b)
    left=grid[b%m,l%n]*(1.-h)+grid[(b+1)%m,l%n]*h
    right=grid[b%m,(l+1)%n]*(1.-h)+grid[(b+1)%m,(l+1)%n]*h
    return left*(1.-a)+right*a
def terrain(seed,n,m,x,y):
    return sum(q*lattice(seed+i,n<<i,m<<i,x,y) for i,q in enumerate([.69,.36,.197,.102,.051]))
def facets(seed,n,m,x,y):
    r=np.random.default_rng(seed)
    cells=r.uniform(.1,.9,size=(m,n,2))
    w=r.uniform(-1,1,size=(m,n))
    i=x*n;j=y*m
    l=np.floor(i).astype('i4');b=np.floor(j).astype('i4')
    best=1.e5+0.*i;second=best.copy()
    value=0.*i
    for a in range(-2,3):
        for h in range(-2,3):
            u=l+a;v=b+h
            p=cells[v%m,u%n]
            distance=(u+p[:,:,0]-i)**2+(v+p[:,:,1]-j)**2
            value=np.where(distance<best,w[v%m,u%n],value)
            second=np.minimum(second,np.maximum(best,distance))
            best=np.minimum(best,distance)
    return value,np.sqrt(second)-np.sqrt(best)
def channels(x,y):
    # A rolling grain with two scales of jointing in warped bedding planes.
    broad=terrain(5831,4,5,x,y)
    medium=terrain(8921,9,12,x,y)
    drift=terrain(1896,5,7,x,y)
    fine=lattice(733,127,157,x,y)
    # Fine aggregate and a second chipped edge within every major fault.
    grit=lattice(761,641,785,x,y)
    fine+=.31*lattice(749,337,499,x,y)+.23*grit
    p=x+.039*broad+.012*medium
    q=y+.026*drift+.009*medium
    block,cut=facets(627,9,6,p,q)
    _,small=facets(258,16,17,x-.013*drift,y-.024*broad)
    crack=(1.-smooth(cut*11.7))*(.54+.61*sat(.49+drift+.21*medium))
    chip=(1.-smooth(small*8.4))*sat(.29+.51*medium-.44*broad)
    chip+=.09*(1.-smooth(cut*28.))*sat(.62+.65*grit)
    sear=.31*block+.63*broad+.42*medium+.1*fine
    # Heavier deposits are interrupted by the local drop and split lines.
    tilt=q+.081*broad+.007*lattice(923,14,23,x,y)
    sediment=terrain(8311,4,15,p,tilt)
    ripple=np.sin(2.*np.pi*(12.*tilt+x+drift*.35))
    salt=terrain(2332,18,4,x+.01*drift+.006*broad,y)
    salt+=.38*terrain(171,26,3,x-.003*medium,q)
    values=(.495+.437*sear-.076*crack,
            .06+.82*crack+.61*chip+.056*medium,
            .475+.37*sediment+.148*ripple+.053*block+.039*fine,
            .475+.386*salt+.12*drift+.038*fine)
    return sat(np.stack(values,axis=2))
def generate():
    v=(np.arange(side,dtype='f8')+.5)/side
    y,x=np.meshgrid(v,v,indexing='ij')
    c=channels(x,y)
    # Validate both seams analytically before quantization.
    pts=np.linspace(0.,1.,91)
    u=np.tile(pts[None,:],(4,1))
    w=np.zeros_like(u);w[1]=1;w[2]=-.025;w[3]=.975
    for z in (channels(w,u),channels(u,w)):
        assert np.max(abs(z[0]-z[1]))<1.e-9
        assert np.max(abs(z[2]-z[3]))<1.e-9
    pixels=np.rint(c*255.).astype('u1')
    # Uncompressed top-left BGRA with 8 alpha bits. UE imports as linear.
    header=struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,side,side,32,40)
    result=header+pixels[:,:,[2,1,0,3]].tobytes()
    assert len(result)==18+side*side*4
    return result
if __name__=='__main__':
    dest=Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).with_name('T_AtlasStrata.tga')
    content=generate()
    if len(sys.argv)>1:dest.write_bytes(content)
    else:assert dest.read_bytes()==content
    assert hashlib.sha256(content).hexdigest()=='e55d08d39340dd486e15e7724fa4b00c05584f38dc12c5724179b00b98ffba9f'
    print('Atlas strata',dest,hashlib.sha256(content).hexdigest())
