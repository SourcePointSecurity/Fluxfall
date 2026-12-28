"""Generate original periodic 8 m district relief from measured planar profiles.

No source imagery or external assets are read. The four physical maps share
an RGBA contract. XY slope, roughness, lightness. Use python -B Art/Strato.py
to rebuild beside this file, or --verify to read back the authored masters.
"""
from pathlib import Path
import sys,struct,hashlib,os
os.environ['OPENBLAS_NUM_THREADS']='1'
import numpy as np

HERE=Path(__file__).resolve().parent
N=2048
SPAN=800.
Step=SPAN/N
HEAD=struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,N,N,32,40)
names=['T_Str_Celeste','T_Str_Ember','T_Str_Rime','T_Str_Lichen']
B=float(np.pi/400)

def clamp(v):return np.clip(v,0,1)
def fade(t):return t*t*(3-2*t)
def scurve(t):return fade(clamp(t))
def mix(a,b,t):return a+(b-a)*t
def cwrap(a,size):return (a+size*.5)%size-size*.5
def line(d,w,f=.62):return scurve((w+.5*f-abs(d))/f)
def face(d,soft=.65):return clamp(.5-d/soft)
def band(q,step,width):return line(cwrap(q,step),width)
def box(x,y,a,b,rounding=0):
    u=abs(x)-a+rounding
    v=abs(y)-b+rounding
    return np.minimum(np.maximum(u,v),0)+np.sqrt(np.maximum(u,0)**2+np.maximum(v,0)**2)-rounding
def rim(d):return line(d,1.25)*.56+line(d,.53)*.44
def noise(rng,x,y,res,dy=None):
    # Wrapped cubic lattice. Shift the lattice independently on each octave.
    dy=dy or res
    X=x*float(res/SPAN)+rng.random()*res
    Y=y*float(dy/SPAN)+rng.random()*dy
    i=np.floor(X).astype('i4')
    j=np.floor(Y).astype('i4')
    xw=fade(X-i.astype('f4'))
    yw=fade(Y-j.astype('f4'))
    i%=res
    j%=dy
    row=rng.standard_normal((dy,res),dtype=np.float32)
    def tap(r):return mix(row[r,i],row[r,(i+1)%res],xw)
    return mix(tap(j),tap((j+1)%dy),yw)
def dimple(dx,dy):
    return face(dx*dx+dy*dy-2.65*2.65,3.2)
def screw(dx,dy):
    dist=np.sqrt(dx*dx+dy*dy)
    return line(dist-3.2,.61)+.5*face(dist-2.44)*line(.788*dx+.615*dy,.52)

# Surface work is done in centimetres. Each style returns a height profile,
# the local painted value, gloss break, and structural wear mask.
def celeste(x,y,a,b,c):
    u=cwrap(x-65.,400.)
    v=cwrap(y+53.,400.)
    h=cwrap(u,200.)
    k=cwrap(v,200.)
    X=abs(h)
    Y=abs(k)
    key=np.maximum(box(h,k,94.,93.,1.),X+Y-167.)
    hard=face(key,1.)
    linework=rim(key)
    bevel=face(key,3.8)
    # Recessed hatches sit between plates instead of the regular socket.
    off=np.sqrt(u*u+v*v)
    hatch=face(off-53.,1.6)
    disc=face(off-45.,1.4)
    ring=line(off-50.,2.1)+.67*line(off-41.,.87)
    hub=face(off-28.)*(.38+line(off-25.,1.7))
    slots=face(abs(off-35.)-4.3,1.4)*scurve((np.cos(16.*np.arctan2(v,u))-.4)*2.6)
    latch=face(box(u,v,16.,3.6,2.4))+face(box(u,v,4.7,10.,1.2))
    rivets=screw(X-77.,Y-73.)
    fins=face(box(h,k+72.,30.,10.,3.5))
    grate=fins*line(cwrap(h-1.2*k,6.4),1.15,.7)
    wire=face(abs(Y-84.)-1.2)*face(X-66.)
    plate=face(X-71.)*face(abs(k-12.)-40.)*band(h+2.*k,10.,.65)
    gouge=(rivets+.72*grate+.13*plate+.33*wire)*hard
    field=face(key+7.,1.2)-face(key+10.,1.2)
    value=(.49+.058*hard+.04*field-.23*linework-.25*gouge+.014*plate)
    height=.57*bevel-.44*linework-.38*gouge+.09*field
    rough=.64-.06*hard-.12*field+.16*linework+.09*grate
    value=mix(value,.47+.13*disc-.27*ring-.1*hub-.26*slots-.33*latch,hatch)
    height=mix(height,.29+.44*disc-.41*ring-.14*hub-.44*slots-.53*latch,hatch)
    rough=mix(rough,.4+.24*ring+.13*slots,hatch)
    return height,value,rough,np.maximum(linework,hatch*ring)

def forge(x,y,a,b,c):
    u=cwrap(x-73.,400.)
    v=cwrap(y+42.,400.)
    h=cwrap(x-73.,200.)
    k=cwrap(y+42.,200.)
    X=abs(h)
    Y=abs(k)
    plate=box(h,k,96.,96.,9.)
    edge=rim(plate)
    # Raised lozenges on half the tiles. Alternating diagonal offset.
    on=np.sign(u*v)>0
    val=cwrap(k,25.)
    flag=cwrap(h+12.5*(val<0),25.)
    tread=face(abs(flag)*.96+abs(val)*.41-1.75,.93)
    field=face(plate+12.,2.)
    tread*=field*on
    corner=screw(X-86.,Y-86.)
    # Drainage slats in the transfer strip with a staggered twin lip.
    belt=face(abs(v)-24.)
    channel=face(box(cwrap(u,50.),v,20.8,15.,3.7))
    bars=face(box(cwrap(u,50.),v,17.6,12.7,4.7))*band(u+.22*v,6.25,1.84)
    lip=line(abs(v)-19.2,1.03)+line(abs(v)-22.,.65)
    bolts=screw(cwrap(u+25.,50.),abs(v)-3.6)
    rust=scurve((a+.37*b+c*.18-.32)*1.9)
    chipped=rust*.54*(.8+.35*b)
    wear=.53*tread-.38*edge-.46*corner
    value=.55+.19*wear-.14*rust-.08*edge+.03*field
    rough=.55+.28*rust+.14*edge-.11*tread
    height=-.72*edge-.5*corner+.32*tread+.25*field-.12*chipped
    height=mix(height,.37+.25*lip-.36*channel-.64*bars-.32*bolts,belt)
    value=mix(value,.5+.19*lip-.15*channel-.26*bars-.28*bolts,belt)
    rough=mix(rough,.47+.41*bars+.18*bolts,belt)
    return height,value,rough,np.maximum(edge,channel)

def frost(x,y,a,b,c):
    u=cwrap(x+43.,400.)
    v=cwrap(y+152.,200.)
    p=abs(u)
    q=abs(v)
    cut=box(u,v,196.,96.,8.)
    linework=rim(cut)
    jacket=line(cut+9.,1.5)
    bolts=screw(p-179.,q-79.)
    # Snow settles in one diagonal wind direction. Cut short sastrugi in
    # the same coordinate field so the shadows agree with the powder.
    snow=scurve(.46+.38*a+.18*b+.11*c+.15*linework)
    drift=np.cos((x*13.-y*21.)*B+1.05*a+.73*b+.27*c)
    ripple=drift*drift*scurve((drift-.23)*1.4)
    r=abs(cwrap(x-89.,400.))
    stamp=face(abs(r-63.)-16.,2.)*line(cwrap(y+.58*abs(r-63.),16.),3.25,1.3)
    stamp*=scurve(.8-.38*a-.17*b)
    flake=line(np.sin(B*(6*x-5*y)+.8*a+.54*b+.15*c),.027,.05)*scurve(a+.4)
    panel=(.57+.04*jacket-.28*linework-.17*bolts)
    height=(.32*face(cut,4.4)-.38*bolts-.42*linework+.085*jacket)*(1.-snow)
    height+=snow*(1.46+.39*a+.31*ripple)-.43*stamp-.33*flake
    rough=mix(.48+.13*linework,.82+.06*c,snow)-.21*stamp-.15*flake
    return height,mix(panel,.71+.049*drift+.02*c,snow)-.135*stamp-.14*flake,rough,np.maximum(flake,linework)

def garden(x,y,a,b,c):
    # Interlocking slate keys with brass bezels. The mineral veins are
    # warped with the same lattice at the periodic boundary.
    u=cwrap(x+y+39.,200.)*.7071068
    v=cwrap(x-y-83.,200.)*.7071068
    x1=abs(u);y1=abs(v)
    stone=np.maximum(box(u,v,68.9,68.9,2.),x1+y1-119.)
    grout=rim(stone)
    slab=face(stone,3.)
    copper=line(stone+5.,.95)
    gain=face(stone+10.)
    fine=abs(np.sin((3.*x+5.*y)*B+1.45*a+.45*b+.14*c))
    veins=(.66*line(fine,.042,.075)+.31*line(fine,.1,.16))*gain
    leaf=scurve((b+a*.36+c*.3-.3)*1.6)
    drain=np.maximum(1.-slab,grout)
    moss=clamp((.87*drain+.41*leaf)*scurve(.52+a+.6*b+.26*c))
    X=cwrap(x+y+39.,400.)*.7071068
    Y=cwrap(x-y-83.,400.)*.7071068
    radius=np.sqrt(X*X+Y*Y)
    cap=face(radius-26.,1.8)
    petal=line(radius-(13.+5.*np.cos(6*np.arctan2(X,Y))),1.56,1.1)
    rimcap=line(radius-23.,1.56)
    shell=face(radius-5.,1.6)
    value=.46+.1*slab-.23*grout+.16*copper+.103*veins-.148*moss
    rough=.54+.28*moss+.12*drain-.2*copper-.12*veins
    height=slab*.53-.36*grout+.19*copper-.08*veins+.27*moss
    value=mix(value,.38+.27*petal+.29*shell+.22*rimcap,cap)
    rough=mix(rough,.62-.25*petal-.26*shell-.16*rimcap,cap)
    height=mix(height,.39+.26*petal+.30*shell+.23*rimcap,cap)
    return height,value,rough,np.maximum(grout,moss)
def weather(style):
    rng=np.random.default_rng(7163+1235*style)
    q=np.arange(N,dtype='f4')*np.float32(Step)+np.float32(Step*.5)
    x=q[None,:];y=q[:,None]
    # Every variation is periodic horizontally and vertically. Encoded tilts
    # include a broad rolling variation plus the machined high frequency.
    a=noise(rng,x,y,5,4)*.83+noise(rng,x,y,11,9)*.38
    b=noise(rng,x,y,27,21)*.83+noise(rng,x,y,48,75)*.4
    c=noise(rng,x,y,131,130)*.74+noise(rng,x,y,288,296)*.47
    h,base,rough,mask=(celeste,forge,frost,garden)[style](x,y,a,b,c)
    h+=.071*c+.113*b+.23*a
    brush=noise(rng,x,y,56,1461)
    small=rng.standard_normal((N,N),dtype=np.float32)
    pin=face(c+.41*small+1.85,.43)
    scar=face(brush+.26*b+.27*c+2.04,.32)
    h+=.018*small-.086*scar-.095*pin
    base+=.035*a+.026*b+.034*c+.026*small-.13*pin+.105*scar
    rough+=.078*b+.051*c+.052*brush+.02*small+.083*pin-.092*scar
    packed=np.zeros((N,N,4),dtype=np.uint8)
    for ch in range(2):
        diff=(np.roll(h,1,axis=1-ch)-np.roll(h,-1,axis=1-ch))*(.5/Step)
        slope=np.tanh(diff*1.43)
        packed[:,:,2-ch]=np.rint(127.5+124.*slope).astype('u1')
    packed[:,:,3]=np.clip(np.rint(255.*base),19,246).astype('u1')
    packed[:,:,0]=np.clip(np.rint(255.*rough),31,246).astype('u1')
    return HEAD+packed.tobytes()

def verify(data):
    assert len(data)==N*N*4+18 and data[:18]==HEAD
    value=np.frombuffer(data,dtype=np.uint8,offset=18).reshape(N,N,4)
    v=value[:,:,[2,1,0,3]].astype('f4')
    means=v.mean(axis=(0,1),dtype=np.float64)
    stdev=v.std(axis=(0,1),dtype=np.float64)
    seam=[np.mean(abs(v[0]-v[-1]),axis=0)/np.mean(abs(v[1:]-v[:-1]),axis=(0,1)),
          np.mean(abs(v[:,0]-v[:,-1]),axis=0)/np.mean(abs(v[:,1:]-v[:,:-1]),axis=(0,1))]
    print('centres',means.round(2),'deviations',stdev.round(2),'seam',np.round(seam,2).tolist(),flush=True)
    assert max(abs(means[:2]-127.5))<3
    assert np.all(stdev>5.) and np.all(stdev<56.)
    # The wrap may have less variation than the tile, but cannot have
    # a stronger step than the relief in typical raster rows or columns.
    assert np.all(np.isfinite(seam)) and np.max(seam)<2.5

if __name__=='__main__':
    total=set()
    for i,name in enumerate(names):
        target=HERE/(name+'.tga')
        if '--verify' not in sys.argv:
            target.write_bytes(weather(i))
        data=target.read_bytes()
        key=hashlib.sha256(data).hexdigest()
        print(name,key,flush=True)
        verify(data)
        total.add(key)
    assert len(total)==4
    print('Strato PASS 4 distinct 2048 x 2048 seamless maps')
