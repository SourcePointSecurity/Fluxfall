"""Seamless 2048-square die impressions for M_Workshop and the blade alloy.

Each brush is drawn in local millimetres then impressed into a fine,
directional grain. R and G encode tangent slopes. B carries burnish and A
controls wear on exposed ridges. No photographs or borrowed texture inputs.
Use --write to regenerate all eight linear BGRA TGA masters.
"""
from pathlib import Path
import sys,math,struct,hashlib
import numpy as np
from scipy.ndimage import gaussian_filter
from PIL import Image
HERE=Path(__file__).resolve().parent
DIES=('Bell','Ivy','Coal','Nacre','Astral','Knot','Flint','Wing')
N=2048
HEADER=struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,N,N,32,40)
TAU=2*math.pi
def smooth(z):
    t=np.clip(z,0.,1.)
    return t*t*(3.-2.*t)
def repeat(a):return (a+.5)%1.-.5
def stripe(f,w):return smooth(1.-np.abs(f)/w)
def die(x,y,index):
    # UV period is 125 mm. Keep each motif legible at two mip levels.
    u=x*(7,6,8,6,5,6,8,7)[index]
    v=y*(7,6,8,8,5,6,8,7)[index]
    a,b=repeat(u),repeat(v)
    r=np.hypot(a,b)
    if index==0: # radiating ribs at the waist of a turned bell
        theta=np.arctan2(b,a)/TAU
        ring=stripe(r-.375,.037)+stripe(r-.335,.018)*.64
        mark=stripe(repeat(theta*12),.075)*stripe(r-.259,.087)
        line=stripe(np.minimum(np.abs(a),np.abs(b)),.018)*smooth((r-.36)*28.)
        band=ring+mark+.85*line+.75*stripe(r-.121,.028)
        return band, stripe(r,.061)+.87*stripe(r-.293,.014)
    if index==1: # alternating leaf flank and secondary veins
        t=repeat(u+v)
        z=repeat(u-v)
        width=.218*(1.-(t/.46)**2)
        stem=stripe(z,.021)
        silhouette=stripe(np.abs(z)-width,.025)*smooth(width*19.)
        veins=stripe(repeat(5.*(t-1.14*np.abs(z))),.091)*smooth((width-np.abs(z))*65.)
        return .82*stem+.93*silhouette+.73*veins,stripe(repeat(z-.5),.017)+.83*stripe(np.hypot(t+.06,z),.052)
    if index==2: # linked chevrons and pressure plugs
        t=repeat(v-1.4*np.abs(a))
        cut=stripe(np.abs(t)-.12,.029)*smooth((.32-np.abs(a))*36.)
        bars=stripe(t,.054)*smooth((.32-np.abs(a))*35.)
        button=np.hypot(repeat(u-.5),b)
        return cut+.53*bars+.84*stripe(button-.092,.026),.74*stripe(button,.06)+stripe(np.abs(a)-.349,.014)
    if index==3: # offset scallops beneath a shell lip
        p=repeat(v-.26*np.cos(TAU*u))
        q=repeat(v-.5+.26*np.cos(TAU*u))
        wave=np.minimum(np.abs(p),np.abs(q))
        bead=np.hypot(repeat(u*2),repeat(v*2-.5))
        return stripe(wave,.033)+.6*stripe(wave-.061,.021),stripe(bead-.138,.048)
    if index==4: # eight-point lodestar and a small orbital companion
        arc=np.arctan2(a,b)
        spike=.17+.19*np.abs(np.cos(4.*arc))**6
        orbit=stripe(r-.402,.014)
        flare=stripe(r-spike,.023)+.63*stripe(r-.105,.023)
        bead=np.hypot(repeat(u-.5),repeat(v-.5))
        return flare+.67*orbit+.79*stripe(bead-.093,.019),stripe(r,.054)+.64*stripe(bead,.068)
    if index==5: # over and under strands, changing order at each crossing
        h=repeat(v+.235*np.cos(TAU*u));k=repeat(v-.235*np.cos(TAU*u))
        s=smooth((np.sin(TAU*u)+.08)*6.25)
        t0=stripe(np.abs(h)-.079,.026)
        t1=stripe(np.abs(k)-.079,.026)
        return t0*(1.-s*smooth((.12-np.abs(k))*34.))+t1*(1.-(1.-s)*smooth((.12-np.abs(h))*34.)),.77*stripe(h,.014)+.61*stripe(k,.014)
    if index==6: # chip-carved diamond facets
        da,db=np.abs(repeat(u+v)),np.abs(repeat(u-v))
        bevel=np.maximum(da,db)
        return stripe(bevel-.399,.043)+.63*stripe(bevel-.284,.017),.61*stripe(da-db,.019)*smooth((.27-bevel)*21.)
    # folded vanes and the central quill
    pin=repeat(v+1.12*np.abs(a)+.23*a*a)
    feather=stripe(repeat(3*pin),.064)
    return .91*stripe(a,.041)+.67*feather*smooth((.487-np.abs(a))*26.),stripe(np.abs(a)-.056,.018)+.66*stripe(pin,.022)
def tile(index):
    rng=np.random.default_rng(381641+index*23)
    axis=np.arange(N,dtype=np.float32)/N
    band=np.empty((N,N),'f')
    pin=np.empty_like(band)
    for y in range(0,N,128):band[y:y+128],pin[y:y+128]=die(axis[None,:],axis[y:y+128,None],index)
    noise=rng.standard_normal((N,N),dtype=np.float32)
    def grain(height,width):
        blur=gaussian_filter(noise,(height,width),mode='wrap')
        return blur/blur.std()
    brushes=grain(.61,7.+.5*index)
    pebble=grain(1.07,1.23)
    patch=grain(16.,22.)
    fleck=smooth((.73*pebble+.35*patch+.21*noise-1.76)*1.88)
    nick=np.zeros_like(fleck)
    for i in range(430):
        angle=rng.choice((.05,.13,-.32,.59,1.22))+rng.uniform(-.1,.09)
        size=rng.integers(15,81);xx,yy=rng.integers(0,N,2)
        t=np.arange(-size,size+1)
        ix=(xx+np.rint(t*math.cos(angle))).astype(int)%N
        iy=(yy+np.rint(t*math.sin(angle))).astype(int)%N
        nick[iy,ix]=rng.uniform(.3,1.)*(1.-(t/size)**2.)
    nick=gaussian_filter(nick,.93,mode='wrap')*2.33
    carve=gaussian_filter(.91*band-.58*pin,1.85,mode='wrap')
    relief=.089*brushes+.051*pebble-.55*nick-.27*fleck-.86*carve
    data=np.empty((N,N,4),'u1')
    def encode(a):return np.clip(np.rint(a),0.,255.).astype('u1')
    for k in (0,1):
        delta=.5*(np.roll(relief,1,k)-np.roll(relief,-1,k))
        bevel=.5*(np.roll(carve,4,k)-np.roll(carve,-4,k))
        data[:,:,1+k]=encode(127.5+295.*delta-198.*bevel)
    data[:,:,0]=encode(139.+17.*brushes+13.*pebble+18.*patch-56.*carve-71.*nick)
    data[:,:,3]=encode(226.*np.maximum(nick,1.05*fleck)+157.*pin+67.*band*smooth(.45+patch))
    return data
def validate(path):
    raw=path.read_bytes()
    assert raw[:18]==HEADER and len(raw)==18+N*N*4
    a=np.frombuffer(raw,offset=18,dtype='u1').reshape(N,N,4).astype('f')
    assert all(a[:,:,k].std()>11. for k in range(4))
    for k in (0,1):
        outer=np.mean(np.abs(np.take(a,0,k)-np.take(a,-1,k)))
        inner=np.mean(np.abs(a-np.roll(a,1,k)))
        assert .42*inner<outer<1.87*inner,(path,inner,outer)
    # Oblique light study using the exported tangent gradients and roughness.
    d=(a[:,:,2]-127.5)*.89+(a[:,:,1]-127.5)*.64
    light=np.clip(.685-.0038*d-.0015*(a[:,:,0]-128),.11,1.)[:,:,None]
    base=np.array([204.,163.,105.],dtype='f')*(1.+.0014*a[:,:,3:4])
    img=Image.fromarray(np.clip(base*light,0,255).astype('u1'))
    print(path.name,'slope σ',*[round(float(a[:,:,k].std()),2) for k in (1,2)],'wear',round(float(a[:,:,3].mean()),2),flush=True)
    return hashlib.sha256(raw).digest(),img.crop((242,242,1266,1266)).resize((400,400),Image.Resampling.LANCZOS)
if __name__=='__main__':
    seen=set();proof=Image.new('RGB',(1600,800))
    for i,die_name in enumerate(DIES):
        path=HERE/f'T_Atelier_{die_name}.tga'
        if '--write' in sys.argv:path.write_bytes(HEADER+tile(i).tobytes())
        digest,img=validate(path)
        assert digest not in seen
        seen.add(digest);proof.paste(img,(400*(i%4),400*(i//4)))
    if '--write' in sys.argv:proof.save(HERE/'ArsenalMetal.png')
    print('PASS 8 native linear 2048 BGRA dies with seamless wrapped derivatives')
