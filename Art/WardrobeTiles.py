"""Original tileable normal, pigment and foil maps for the operator wardrobe.

Run python Art/WardrobeTiles.py, then import using Art/WardrobeMaterial.py.
Use --check to compare the independently regenerated channels against disk.
Add --proof to generate a swatch sheet under Saved/Release13/Insignia.
"""
import argparse, hashlib, math, re, struct
from pathlib import Path
import numpy as np
import cv2
from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parent
# Permit a bake in a release staging directory while reading the live swatches.
ROOT = next(p for p in HERE.parents if (p/'Source/Flux/WardrobeRules.h').is_file())
SAVED = ROOT / 'Saved/Release13/Insignia'
SOURCE = ROOT / 'Source/Flux/WardrobeRules.h'
S = 2048
PITCH = S/1024   # retain the physical emboss depth across resolutions
TAU = 2*math.pi
Y, X = (np.mgrid[:S,:S].astype('float32')+.5)/S
TILE = ('Cerulean','Gilt','Mangrove','Arcadia','Kintsugi','Ember')

def swatches():
    header = SOURCE.read_text(encoding='utf-8')
    rows = re.findall(r'\{"([^"]+)","([^"]+)",(0x[\da-f]+),(0x[\da-f]+),(0x[\da-f]+),(0x[\da-f]+),',header)
    assert len(rows)==7 and rows[0][0]=='Original'
    return rows[1:]

def smooth(a,b,v):
    t=np.clip((v-a)/(b-a),0,1)
    return t*t*(3-2*t)

def band(v,r,blur=.0015):
    return 1-smooth(r-blur,r+blur,np.abs(v))

def dist(v):
    return (v+.5)%1-.5

def noise(seed,count):
    # Keep this shared sampler for OperatorWeave.py. Its 2K active loadout
    # materials were authored against OpenCV's quantized remap coordinates.
    sample=np.random.default_rng(seed).normal(0,1,(count,count)).astype('float32')
    return cv2.remap(sample,X*count,Y*count,cv2.INTER_CUBIC,borderMode=cv2.BORDER_WRAP)

def lattice(seed,count):
    # Exact pixel-centred separable cubic taps. Quantized remap coordinates
    # would introduce 16-pixel plateaus on the broadest contour fields at 2K.
    sample=np.random.default_rng(seed).normal(0,1,(count,count)).astype('float32')
    t=(np.arange(S,dtype='float32')+.5)*(count/S)
    i=np.floor(t).astype(np.int32)
    t-=i
    weights=(-.75*t*(1-t)**2,1-2.25*t*t+1.25*t**3,
             1-2.25*(1-t)**2+1.25*(1-t)**3,-.75*(1-t)*t**2)
    for axis in (1,0):
        out=np.zeros((sample.shape[0],S) if axis else (S,S),dtype='float32')
        for k,weight in enumerate(weights):
            tap=sample.take((i+k-1)%count,axis=axis)
            tap*=weight if axis else weight[:,None]
            out+=tap
        sample=out
    return sample

def blur(v,sigma):
    pad=math.ceil(sigma*4)
    return cv2.GaussianBlur(np.pad(v.astype('float32'),pad,mode='wrap'),(0,0),sigma)[pad:-pad,pad:-pad]

def scales():
    # Overlapping shell courses with one engraved groove and a silver lip.
    u,v=X*4,Y*6
    pigment=0
    foil=0
    relief=0
    row=np.floor(v)
    for n in (-1,0,1,2):
        x=dist(u+(n+row)*.5)
        y=(v-row-n)*.48
        z=np.sqrt(x*x+y*y)
        inside=smooth(.579,.57,z)
        rib=band(z-.462,.013,.007)+.7*band(z-.403,.009,.006)
        lip=band(z-.55,.018,.009)
        dye=np.clip(.78+.15*np.cos(x*8)-z*1.41-.25*rib,.04,.98)
        pigment=pigment*(1-inside)+dye*inside
        foil=foil*(1-inside)+(lip+.48*rib)*inside
        relief=relief*(1-inside)+(1-z-.16*rib+.24*lip)*inside
    return pigment,foil,relief

def meridian():
    u,v=dist(X*2+.5),dist(Y*2+.5)
    r=np.sqrt(u*u+v*v)
    a=np.arctan2(v,u)/TAU
    spokes=band(dist(a*8),.014,.005)*band(r-.35,.046,.005)
    tick=band(dist(a*48),.09,.02)*band(r-.391,.014,.004)
    rings=band(r-.42,.008,.003)+band(r-.345,.006,.003)+band(r-.13,.012,.004)
    field=band(r-.205,.19,.012)*(.33+.15*np.sin(a*TAU*8))+.1
    # Compass rose, with separately cut and polished alternating facets.
    side=dist(a*8)
    spoke=.103+.228*(1-2*np.abs(side))**3
    star=smooth(.006,-.006,r-spoke)
    shine=.48+.42*np.sign(side)
    core=band(r,.06,.003)
    field=field*(1-star)+shine*star
    x,y=dist(X*2),dist(Y*2)
    flare=np.abs(x*y)*12+np.maximum(abs(x),abs(y))*.21
    spark=band(flare,.028,.005)
    foil=np.maximum.reduce([tick,rings,star*.74+star*shine*.22,spokes,spark,core])
    foil*=1-.86*band(r-.075,.008,.003)
    relief=foil*.46+star*(.65-r)+field*.12
    return field,foil,relief

def topography(sample=noise):
    hill=.54*sample(131,4)+.27*sample(132,7)+.106*sample(133,14)+.036*sample(134,24)
    altitude=1.93*hill
    terrain=(np.floor(altitude+2.5)/4).clip(.04,.96)
    # Terraces and an engraved survey trace following every fourth contour.
    curve=dist(altitude)
    trace=band(curve,.038,.024)
    minor=band(dist(altitude*4),.049,.037)
    h=terrain*.52-.12*minor+.13*trace+sample(135,44)*.029
    return terrain+.095*minor,.44*trace+.108*minor,h

def brocade():
    p,q=dist(3*(X+Y)),dist(3*(X-Y))
    major=np.maximum(abs(p),abs(q))
    stitch=band(major-.444,.017,.007)
    seam=band(major-.394,.013,.006)
    thread=band(dist(24*X+24*Y),.29,.044)*band(dist(24*Y-24*X),.29,.044)
    shine=.51+.35*thread
    x,y=abs(dist(3*X)),abs(dist(3*Y))
    d=.38*np.maximum(x,y)+3.31*x*y
    star=band(d,.096,.004)
    frame=band(d-.097,.009,.003)
    also=band((.5-x)*(.5-y)*7+np.maximum(.5-x,.5-y)*.26,.032,.005)
    core=band(x+y,.054,.004)
    foil=np.maximum.reduce([frame,also,core,stitch*shine,.22*seam])
    field=(.39-.22*np.cos(6.283*p)*np.cos(6.283*q))*(1-star)+star*(.72+.19*np.sign(p*q))
    return field,foil,foil*.61+star*.34+.051*thread

def porcelain(sample=noise):
    # Fractures follow a periodically jittered Voronoi tessellation, with
    # chamfered edges, raised solder and dark glazing on selected fragments.
    n=5
    u=X*n+.057*sample(123,8)+.016*sample(124,29)+.005*sample(125,85)
    v=Y*n+.057*sample(126,8)+.016*sample(127,29)+.005*sample(128,85)
    shifts=np.random.default_rng(1238).uniform(.06,.94,(n,n,3)).astype('float32')
    near=np.full_like(X,10)
    second=near.copy()
    shade=near.copy()
    a=np.floor(u).astype(int)
    b=np.floor(v).astype(int)
    for dx in range(-2,3):
        for dy in range(-2,3):
            cx,cy=a+dx,b+dy
            seed=shifts[cx%n,cy%n]
            d=(u-cx-seed[:,:,0])**2+(v-cy-seed[:,:,1])**2
            shade=np.where(d<near,seed[:,:,2],shade)
            second=np.where(d<near,near,np.minimum(second,d))
            near=np.minimum(near,d)
    edge=np.sqrt(second)-np.sqrt(near)
    solder=smooth(.041,.013,edge)
    split=smooth(.078,.041,edge)
    field=(shade>.726)*.77+shade*.14+split*.64
    return field,solder,.18*field+1.18*solder-.67*split

def speed():
    t=dist(2*X+Y)
    band0=band(t,.164,.005)
    accent=band(t+.209,.013,.004)
    accent2=band(t-.267,.042,.004)
    track=band(dist(24*Y),.31,.067)
    direction=dist(Y*8+abs(t)*1.7)
    chevron=band(direction,.128,.04)*band(t,.128,.004)
    grid=dist(56*X+28*Y)*dist(56*Y-28*X)
    pigment=.06+.25*grid+accent2*.7+band0*(.91-.5*chevron)
    foil=chevron*.94+accent*.92+track*accent2*.59
    return pigment,foil,.38*pigment+.55*foil+.22*grid

def weave(x,y,drift,diagonal=False):
    # A pair of interlaced bundles, each with three filaments. The half
    # phases alternate which bundle rides over the other at each crossing.
    # Even, whole-number cycles keep both the weave and its twist periodic.
    u=TAU*(x*X+y*Y)+drift
    v=TAU*(x*Y-y*X)-.63*drift
    over=.5+.5*(np.cos((u-v)*.5) if diagonal else np.cos(.5*u)*np.cos(.5*v))
    warp=.82*np.cos(u)+.18*np.cos(3*u+.42*np.sin(v))
    weft=.82*np.cos(v)+.18*np.cos(3*v-.42*np.sin(u))
    return over*warp+(1-over)*weft

def finish(style,p,f,h):
    # These tool marks are generated directly at the final texel centres.
    # Relief and pigment share a registration, while leaf has a separate
    # brushed response. Keep dark recesses, bright enamel and bare foil.
    if style is scales:
        # Fitted sailcloth. Narrow shell striations follow the height bands.
        grain=weave(194,54,1.9*h+.46*lattice(151,21),True)
        tool=np.cos(TAU*(202*Y+6*h+14*X))
        grain=.73*grain+.27*tool
    elif style is meridian:
        # Turned brass with a sixteen-lobed engine-turned rose. Fade the
        # circular cuts at the centre bore and outer disc edge.
        u,v=dist(2*X+.5),dist(2*Y+.5)
        r=np.sqrt(u*u+v*v)
        theta=np.arctan2(v,u)
        disc=smooth(.035,.115,r)*smooth(.49,.421,r)
        rose=np.cos(TAU*123*r+.85*np.sin(16*theta))
        tool=rose*disc+(1-disc)*np.cos(TAU*(210*X-90*Y))
        grain=.59*tool+.41*weave(162,-54,.29*lattice(153,16))
    elif style is topography:
        # A heathered, two-tone canvas with raised survey lines.
        drift=lattice(154,29)
        tool=np.cos(TAU*(186*X+102*Y)+5.1*h+.52*drift)
        grain=.84*weave(198,-22,.61*drift)+.24*tool+.12*lattice(155,370)
    elif style is brocade:
        # Bright diagonal silk crosses an upright ground at the inlaid stars.
        drift=.35*lattice(156,31)
        tool=np.cos(TAU*174*(X-Y)+drift)
        grain=weave(204,0,drift)
        border=smooth(.48,.76,p)
        grain=grain*(1-border)+weave(150,150,drift,True)*border
    elif style is porcelain:
        # Small pits in the glaze. Shallow chased cuts interrupt the gold
        # only where raised solder joins the porcelain fragments.
        glaze=lattice(157,438)
        grain=.42*glaze-.31*smooth(.61,1.32,glaze)
        tool=np.cos(TAU*(206*X+46*Y)+.62*lattice(158,47)+4.2*h)
    else:
        # Carbon tow follows the track's two-to-one bias.
        assert style is speed
        drift=.27*lattice(159,25)
        grain=weave(180,90,drift,True)
        tool=np.cos(TAU*(288*X+144*Y)+drift)
    body=1-f
    p+=.036*grain*body
    h+=.037*grain*body+.009*tool*f
    f*=.966+.034*tool

def encode(style):
    p,f,h=style(lattice) if style in (topography,porcelain) else style()
    p=np.clip(p,0,1)
    f=np.clip(f,0,1)
    # Retain broad shot-peened enamel beneath the much finer woven layer.
    # Scale the central difference by texel density for consistent slopes.
    h=blur(h,1.55*PITCH)+.023*lattice(170,195)*(1-f)
    finish(style,p,f,h)
    rgba=np.empty((S,S,4),dtype='uint8')
    for c,axis in enumerate((1,0)):
        slope=(np.roll(h,1,axis=axis)-np.roll(h,-1,axis=axis))*(.93*PITCH)
        rgba[:,:,c]=np.rint((np.clip(slope,-.72,.72)+1)*127.5)
    rgba[:,:,2]=np.rint(np.clip(p,0,1)*255)
    rgba[:,:,3]=np.rint(np.clip(f,0,1)*255)
    return rgba

def preview(tex,palette):
    x,y,p,f=np.moveaxis(tex.astype('float32')/255,-1,0)
    base,dye,foil=[(np.frombuffer(bytes.fromhex(v[2:]),dtype=np.uint8).astype('float32')/255.)**2.2
                   for v in palette[2:5]]
    body=base+(dye-base)*p[:,:,None]
    body=body+(foil-body)*f[:,:,None]
    light=.93+.42*(.9-X-.65*Y)+(x-.5)*1.3+(y-.5)*1.7
    shine=np.exp(-((X+.57*Y-.89+ x-.5+y-.5)**2)*32)*(.069+.44*f)
    frame=body*light[:,:,None]+shine[:,:,None]
    return Image.fromarray(np.rint(255*np.clip(frame,0,1)**(1/2.2)).astype('uint8'))

def audit(tile):
    assert tile.shape==(2048,2048,4) and tile.dtype==np.uint8
    # Mirror simple-average linear data mips, before BC7 compression. A
    # single sample carries signed relief XY, pigment and leaf coverage.
    level=tile.astype('float32')
    mean,std=cv2.meanStdDev(level)
    mean,std=mean.ravel(),std.ravel()
    assert min(std[:2])>3 and min(std[2:])>8,std
    assert max(abs(mean[:2]-127.5))<1.5,mean
    seam=[]
    for axis in (0,1):
        v=np.moveaxis(level,axis,0)
        quality=np.mean(abs(v[0]-v[-1]))/(np.mean(abs(v[1:]-v[:-1]))+.01)
        assert quality<4.5,quality
        seam.append(quality)
    for n in range(1,S.bit_length()):
        side=S>>n
        mip=cv2.resize(level,(side,side),interpolation=cv2.INTER_AREA)
        if n==1:
            # Check for actual fine relief in the highest-resolution band.
            diff=level[:,:,:2]-cv2.resize(mip[:,:,:2],(S,S),interpolation=cv2.INTER_NEAREST)
            fine=cv2.meanStdDev(diff)[1].ravel()
            assert min(fine)>1.,fine
        if side==64:
            # Midrange views still have clearly separated pigment and foil.
            assert min(cv2.meanStdDev(mip)[1].ravel()[2:])>3.,'Washed-out midrange'
        level=mip
    assert level.shape==(1,1,4) and np.max(abs(level[0,0]-mean))<.01
    return ('spread '+' '.join(f'{v:.1f}' for v in std)+
            ' | native detail '+' '.join(f'{v:.1f}' for v in fine)+
            f' | seam {max(seam):.2f} | {n+1} levels')

def check_source(path,tile):
    assert path.stat().st_size-S*S*4 in (18,44),path
    with path.open('rb') as infile:
        header=infile.read(18)
    assert header[:3]==b'\x00\x00\x02' and header[17]&15==8,path
    assert struct.unpack_from('<HHB',header,12)==(S,S,32),path
    with Image.open(path) as current:
        assert current.mode=='RGBA' and current.size==(S,S),path
        assert current.tobytes()==tile.tobytes(),path

def bake(check=False,proof=False):
    cv2.setNumThreads(1)
    cv2.ocl.setUseOpenCL(False)
    rows=swatches()
    if proof:
        board=Image.new('RGB',(3*406,2*464),(9,18,30))
        brush=ImageDraw.Draw(board)
        font=ImageFont.truetype('arialbd.ttf',18) if Path('C:/Windows/Fonts/arialbd.ttf').is_file() else ImageFont.load_default()
    for i,(name,func) in enumerate(zip(TILE,(scales,meridian,topography,brocade,porcelain,speed))):
        tile=encode(func)
        report=audit(tile)
        target=HERE/('T_Outfit'+name+'.tga')
        if not check:
            Image.fromarray(tile).save(target)
        check_source(target,tile)
        if proof:
            swatch=preview(tile,rows[i])
            x,y=(i%3)*406+11,(i//3)*464+11
            board.paste(swatch.resize((384,384),Image.Resampling.LANCZOS),(x,y))
            brush.text((x,y+397),rows[i][0],font=font,fill='#'+rows[i][4][2:])
            brush.text((x,y+422),rows[i][1],font=font,fill='#aacadc')
        print(name,report,'| RGBA',hashlib.sha256(tile).hexdigest()[:16],flush=True)
    if proof:
        SAVED.mkdir(parents=True,exist_ok=True)
        board.save(SAVED/'WardrobeTiles.png')
    print('Operator livery OK | 6 seamless 2048x2048 BC7 sources | tangent XY, enamel, foil')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check',action='store_true',help='verify source bytes without replacing maps')
    parser.add_argument('--proof',action='store_true',help='render the palette sheet after the bake')
    bake(**vars(parser.parse_args()))

