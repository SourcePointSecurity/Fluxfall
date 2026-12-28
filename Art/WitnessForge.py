"""Original two-distance targeting apertures. Values in centimeters, +X forward."""
from math import pi,tau,sin,cos,sqrt,radians
from pathlib import Path
import sys,re,hashlib
sys.dont_write_bytecode=True
ART=Path(__file__).resolve().parent
ROOT=ART.parent
OUT=ROOT/'Content/Models'
SRC=ROOT/'Source/Flux'
FORMS='loom kiln haven zenith vesper piledriver harrier'.split()
TAG='witness_'
SHADE='be81fa f68a30 47e782 ff5655 3df4cc f99118 b281fa'.split()
ACCENT='8251ab b34c24 2a926c b2263e 126a67 75422a 6c3cb5'.split()
METAL='bba589 b4874e c69956 7fa4bf cba45e ca8c52 b69867'.split()
def palette(i):
    return dict(shell='0e1821',black='030917',metal=METAL[i],accent=ACCENT[i],
        lens=SHADE[i],white='e0f2e7',chrome='718388',light='ff355c',tag='fff0ff')
def name(i,p):return TAG+FORMS[i]+'_'+p
O=(0,0,0)
low=False
# Core hard-surface primitive library from SummitForge.
def add(a,b):return tuple(i+j for i,j in zip(a,b))
def sub(a,b):return tuple(i-j for i,j in zip(a,b))
def mul(a,s):return tuple(i*s for i in a)
def dot(a,b):return sum(i*j for i,j in zip(a,b))
def unit(v):return mul(v,1/sqrt(dot(v,v)))
def cross(a,b):
    x,y,z=a;u,v,w=b
    return y*w-z*v,z*u-x*w,x*v-y*u
def rot(v,axis,t):
    a,b,c=v
    if axis==0:return a,b*cos(t)-c*sin(t),b*sin(t)+c*cos(t)
    if axis==1:return a*cos(t)+c*sin(t),b,c*cos(t)-a*sin(t)
    return a*cos(t)-b*sin(t),a*sin(t)+b*cos(t),c
X,Y,Z=(1,0,0),(0,1,0),(0,0,1)
sides=(-1,1)
models={}
def part(name,pivot=(0,0,0)):
    global current,offset,spin,basis
    current=models[name]=[]
    offset=pivot;spin=0;basis=0
def solid(label,mat,verts,faces):
    pts=[sub(rot(rot(p,0,spin),2,basis),offset) for p in verts]
    # Orient each closed primitive by signed volume. Caps and sides use matching edge winding.
    vol=sum(dot(pts[f[0]],cross(pts[f[i]],pts[f[i+1]])) for f in faces for i in range(1,len(f)-1))
    assert abs(vol)>1e-6,(label,mat,vol)
    current.append((label,mat,pts,faces if vol>0 else [f[::-1] for f in faces]))
def loft(label,mat,rings,closed=False):
    n=len(rings[0]);m=len(rings)
    assert all(len(r)==n for r in rings)
    faces=[]
    if not closed:faces=[tuple(reversed(range(n))),tuple(range(n*(m-1),m*n))]
    for k in range(m if closed else m-1):
        a,b=n*k,n*((k+1)%m)
        faces.extend((a+i,a+(i+1)%n,b+(i+1)%n,b+i) for i in range(n))
    solid(label,mat,[v for r in rings for v in r],faces)
def beam(mat,a,b,r,end=None,n=8,label='Strut',twist=0):
    d=unit(sub(b,a));u=unit(cross(d,Z if abs(d[2])<.9 else X));v=cross(d,u)
    def loop(p,r):
        return [add(p,add(mul(u,r*cos(k*tau/n+twist)),mul(v,r*sin(k*tau/n+twist)))) for k in range(n)]
    loft(label,mat,[loop(a,r),loop(b,r if end is None else end)])
def hub(mat,p,r,l,n=12,axis=X,label='Bearing'):
    d=mul(axis,l/2);beam(mat,sub(p,d),add(p,d),r,n=n,label=label)
def rim(mat,p,r,w,depth,n=20,axis=0,arc=(0,tau),label='Race'):
    sealed=arc==(0,tau)
    def v(a,t,rad):
        q=(t,rad*cos(a),rad*sin(a))
        return add(p,q if axis==0 else (q[1],q[0],q[2]) if axis==1 else (q[1],q[2],q[0]))
    loft(label,mat,[[v(arc[0]+(arc[1]-arc[0])*i/n,t,rad) for t,rad in
        [(-depth/2,r-w),(depth/2,r-w),(depth/2,r),(-depth/2,r)]] for i in range(n+int(not sealed))],sealed)
def plate(mat,x,depth,coords,label='Inlay',shrink=1):
    # Convex outlines in the YZ plane, cast with a slight draft towards the front.
    y0,z0=map(lambda a:sum(a)/len(a),zip(*coords))
    loft(label,mat,[[(x+dx,y0+(y-y0)*s,z0+(z-z0)*s) for y,z in coords] for dx,s in [(-depth/2,1),(depth/2,shrink)]])
def tris(prims):
    for label,m,verts,faces in prims:
        for face in faces:
            for j in range(1,len(face)-1):
                yield m,verts[face[0]],verts[face[j+1]],verts[face[j]]
def band(m,y,d,coords,title='Inset',shrink=1):
    x0,z0=map(lambda a:sum(a)/len(a),zip(*coords))
    loft(title,m,[[(x0+(x-x0)*s,k,z0+(z-z0)*s) for x,z in coords] for s,k in [(1,y-d/2),(shrink,y+d/2)]])
def box(m,x,y,z,l,w,h,title='Inset'):
    band(m,y,w,[(x-l/2,z-h/2),(x+l/2,z-h/2),(x+l/2,z+h/2),(x-l/2,z+h/2)],title)

def octo(u,v,w,h,r):
    a=w*.5;b=h*.5
    assert 0<r<min(a,b)
    return [(u+x,v+y) for x,y in [(-a+r,-b),(a-r,-b),(a,-b+r),(a,b-r),(a-r,b),(-a+r,b),(-a,b-r),(-a,-b+r)]]
def side(m,x,y,z,w,d,h,r=0,label='Casting'):
    if not r or low:box(m,x,y,z,w,d,h,label)
    else:band(m,y,d,octo(x,z,w,h,r),label)
def face(m,x,y,z,d,w,h,r=0,label='Cap'):
    if not r or low:box(m,x,y,z,d,w,h,label)
    else:plate(m,x,d,octo(y,z,w,h,r),label)
def crown(m,x,y,z,w,d,h,r,label='Insert'):
    if low:return box(m,x,y,z,w,d,h,label)
    loft(label,m,[[(a,b,z+i*h*.5) for a,b in octo(x,y,w,d,r)] for i in sides])
def spine(m,profile,label,y=0):
    # x, half beam, lower Z, upper Z, bottom bevel and roof bevel
    rings=[]
    for x,w,lo,hi,a,b in profile:
        assert a+b<hi-lo and w>max(a,b),label
        rings.append([(x,y+t,z) for t,z in
          [(-w+a,lo),(w-a,lo),(w,lo+a),(w,hi-b),(w-b,hi),(-w+b,hi),(-w,hi-b),(-w,lo+a)]])
    loft(label,m,rings)

def sector(a=0):
    global basis
    basis=a
def lod(a,b):return b if low else a
def polar(r,a,z):return (r*cos(a),r*sin(a),z)
def column(m,rows,n=16,twist=0,tag='Tower'):
    rings=[]
    for row in rows:
        z,r,*shift=row
        x,y,w=(shift or (0,0,1))
        rings.append([(x+r*cos(tau*k/n+twist),y+w*r*sin(tau*k/n+twist),z) for k in range(n)])
    loft(tag,m,rings)
def oculus(m,p,rows,n,label='Window'):
    loft(label,m,[[(p[0]+dx,p[1]+r*cos(j*tau/n),p[2]+r*sin(j*tau/n)) for j in range(n)] for dx,r in rows])
def lens(m,p,r,depth,n,label='Gem'):
    oculus(m,p,[(-depth*.5,r*.9),(0,r),(.36*depth,r*.77),(.5*depth,r*.4)],n,label)
def radial(m,x,r,a,z,d,w,h,title='Inlay'):
    global spin
    spin=a
    # Work in a rolled plane around the center of a vertical housing.
    box(m,x,r+z*sin(a),z*cos(a),d,w,h,title)
    spin=0
def pipe(m,path,r,n=6,label='Line'):
    # Continuous mitered path using parallel-transport frames. No detached tube ends.
    rings=[];u=None
    for j,p in enumerate(path):
        first=p if j==0 else path[j-1]
        last=p if j==len(path)-1 else path[j+1]
        d=unit(sub(last,first))
        if u is None:u=unit(cross(d,X if abs(d[0])<.8 else Z))
        v=unit(cross(d,u));u=cross(v,d)
        k=r[j] if isinstance(r,(tuple,list)) else r
        rings.append([add(p,add(mul(u,k*cos(i*tau/n)),mul(v,k*sin(i*tau/n)))) for i in range(n)])
    loft(label,m,rings)
def strap(m,crosses,depth,label='Vane'):
    # Paired front and back surfaces of a swept fin, joined by a narrow thickness.
    loft(label,m,[[sub(a,depth),sub(b,depth),add(b,depth),add(a,depth)] for a,b in crosses])
def gland(x,y,z,r=6,outer='metal'):
    hub(outer,(x,y,z),r,4.7,6)
    hub('ink',(x+2.42,y,z),r*.47,1.5,6)

def orb(m,p,r,n=10,k=5,title='Amber'):
    a,b,c=r
    loft(title,m,[[add(p,(a*sin(t)*cos(v*tau/n),b*sin(t)*sin(v*tau/n),c*cos(t)))for v in range(n)] for t in (.18+(pi-.36)*j/(k-1)for j in range(k))])
def coat(m,p,r,a,b,axis=X):
    hub('ink',p,r,a,10,axis)
    hub(m,add(p,mul(axis,a*.48)),r*.88,b,10,axis)
    hub('gold',add(p,mul(axis,a*.48+.42*b)),r*.46,b*.72,8,axis)
def point(r,a,x=0):return x,r*cos(a),r*sin(a)

def original(i):
    return ('guild_' if i<4 else 'aegisguard_')+FORMS[i]+('_face_lo' if i<4 else '_hood_lo')
def resolve(file):
    path=OUT/file
    if path.exists():return path
    if ROOT.name=='Witness' and ROOT.parent.name=='Prism':
        for root in ('Vanguard/Armory','Aether/Guard','Traverse/Runtime'):
            p=ROOT.parent.parent/root/'Content/Models'/file
            if p.is_file():return p
    raise FileNotFoundError(file)
def index(filename):
    direct=SRC/filename
    if direct.exists():return direct.read_text()
    return (ROOT.parent.parent/'Traverse/Runtime/Source/Flux'/filename).read_text()
def arc(m,x,r,w,depth,n,a,b,tag='Bezel'):
    rim(m,(x,0,0),r,w,depth,n,0,(radians(a),radians(b)),tag)
def cap(m,x,r,depth,n=8,phase=0,tag='Aperture'):
    pts=[(r*cos(phase+j*tau/n),r*sin(phase+j*tau/n))for j in range(n)]
    plate(m,x,depth,pts,tag,.975)
def glyph(i,x,far=False):
    # Dark glyphs are relief silhouettes, not markings added by the HUD.
    shape=[
       [(-3.8,7.8),(3.8,7.8),(5.9,1.4),(4.3,-7.8),(-4.3,-7.8),(-5.9,1.4)],
       [(-6.3,5.3),(6.3,5.3),(7,.3),(4.9,-5.8),(-4.9,-5.8),(-7,.3)],
       [(0,8.8),(7.6,.5),(0,-8.8),(-7.6,.5)],
       [(-9.9,5.3),(-1,-6.7),(1,-6.7),(9.9,5.3)],
       [(0,9),(5.9,.8),(1,-9),(-1,-9),(-5.9,.8)],
       [(7.5*cos(j*tau/8+pi/8),7.5*sin(j*tau/8+pi/8)) for j in range(8)],
       [(-9,.9),(0,-6.6),(9,.9),(0,6.6)]][i]
    gain=(1.21,1.08,1.12,1.08,1.07,1.03,1.14)[i]
    plate('black',x,2,[(u*gain,v*gain)for u,v in shape],'Dark register')
    cap('light',x+1.1,2.63 if i not in (3,4) else 2.19,1.2,4 if i in (0,2,3,4) else 6,0,'Pinhole')
    if far:return
    # Short chiseled index strokes nest inside the bright field.
    angles=((0,180),(90,270),(45,135,225,315),(0,180),(0,180),(45,135,225,315),(90,270))[i]
    for a in angles:
        radial('black',7.66,12.67,radians(a),0,2.39,4.25,1.51,'Engraved index')
    for s in sides:
        if i==0:
            face('metal',x+1,0,s*5.5,1.6,4.9,1.6,.5,'Reed')
        elif i==1:
            face('white',x+.66,s*5,0,1.4,1.43,5.1,.42,'Gate')
        elif i==2:
            plate('metal',x+.83,1.2,[(s*3.6,1),(s*5.4,1),(s*3.6,-2.2)],'Leaf')
        elif i==3:
            plate('white',x+.65,1.16,[(s*3,3.75),(s*7.45,3.75),(s*4,1.1)],'Delta')
        elif i==4:
            plate('white',x+.77,1.13,[(-1,s*4.3),(1,s*4.3),(0,s*7.05)],'Chisel')
        elif i==5:
            arc('metal',x+.78,5.92,1.56,1.3,6,(0 if s==1 else 180)+13,(0 if s==1 else 180)+167)
        else:
            plate('metal',x+.75,1.37,[(s*3.9,2.6),(s*7,.9),(s*3.9,.1)],'Swept')
def indexglass(i,lo=False):
    # Separate die for each of the seven jobs. Work in the YZ plane.
    outline=[
        [(-9,14),(-13,8),(-14,4),(-14,-4),(-9,-14),(9,-14),(14,-4),(14,4),(13,8),(9,14)],
        octo(0,0,31,26,5.7),
        [(0,16),(-7,12),(-12,7),(-16,0),(-12,-7),(-7,-12),(0,-16),(7,-12),(12,-7),(16,0),(12,7),(7,12)],
        [(-13,10),(-15,4),(-12,-5),(-6,-12),(0,-16),(6,-12),(12,-5),(15,4),(13,10),(0,15)],
        [(0,16),(-7,12),(-14,1),(-10,-7),(0,-16),(10,-7),(14,1),(7,12)],
        [(14.4*cos(tau*(j+.5)/8),14.4*sin(tau*(j+.5)/8))for j in range(8)],
        [(-15,7),(-15,2),(-12,-7),(0,-14),(12,-7),(15,2),(15,7),(6,12),(0,14),(-6,12)]][i]
    if lo:
        plate('light',26.45,3.2,[(y*1.055,z*1.055)for y,z in outline],'Long read',.985)
    else:
        rings=[[(x,k*y,k*z)for y,z in outline]for x,k in [(3.5,.93),(6,1),(7.4,.91),(8.5,.53)]]
        loft('Field lens','light',rings)
        # A recessed dark ceramic bed closes the corners behind the faceted optic.
        cap('black',4.46,15.8,1.98,19)
def iris(i):
    part(name(i,'iris'))
    oculus('black',O,[(-6,13.8),(-3.6,17.4),(2.7,18.55),(4.5,17.5)],20,'Shock socket')
    rim('chrome',(2.96,0,0),19,2,1.63,20,0,label='Anti-glare satin')
    rim('shell',(4.7,0,0),18.55,3.75,2.52,22,0,label='Ceramic shade')
    # The emitter is intentionally smooth-edged even at quarter turns.
    indexglass(i)
    glyph(i,8.9)
    n=(2,4,3,3,2,6,4)[i]
    phase=(0,45,90,-90,90,30,0)[i]
    width=(109,65,86,67,86,40,60)[i]
    for k in range(n):
        a=phase+360*k/n
        arc('metal',5.86,18.1,1.65,1.3,4 if n>3 else 6,a-width*.5,a+width*.5)
        radial('accent',6.1,16.66,radians(a),0,1.7,3.7,4.8,'Prism seat')
        radial('white',7,16.5,radians(a),0,1.5,2.86,1.75,'Fiducial')
    # Four optical screws catch rim light at long angles.
    if i!=1:
        for k in range(4):
            a=radians(phase+45+90*k)
            hub('black',point(17,a,5.94),1.1,1.26,6)
            hub('metal',point(17,a,6.6),.53,1.04,4)
def far(i):
    part(name(i,'hood'))
    cap('black',23.15,18.85,6.45,11,0,'Outer contrast')
    indexglass(i,True)
    glyph(i,28.5,True)
def blade(i):
    part(name(i,'lid'))
    # Positive local Z = the main leaf. Rotate the second by 180 about X.
    # The bottom edge cups the bright pupil and never crosses its center.
    w=(10,13,10,13,11,13,14)[i]
    corners=[
       [(-10,15),(-4,10),(4,10),(10,15),(6,19),(-6,19)],
       [(-13,14),(-10,10),(10,10),(13,14),(10,18),(-10,18)],
       [(-10,14),(0,9),(10,14),(0,19)],
       [(-13,17),(0,9),(13,17),(0,19)],
       [(-11,15),(0,9),(11,15),(5,19),(-5,19)],
       [(-13,15),(-9,10),(9,10),(13,15),(9,19),(-9,19)],
       [(-14,16),(0,10),(14,16),(5,18),(-5,18)]][i]
    plate('black',9,2.55,corners,'Sliding jaw',.97)
    coords=[(x*.89,14.24+.78*(z-14.24))for x,z in corners]
    plate('accent',10.06,1.78,coords,'Enamel insert',.9)
    motif=[
        [(-3,12.1),(3,12.1),(3,16.8),(-3,16.8)],
        [(-8,15.8),(-7,12.3),(7,12.3),(8,15.8)],
        [(-5,14),(0,11.8),(5,14),(0,16.6)],
        [(-7.5,16),(0,11.6),(7.5,16)],
        [(-4.2,14.5),(0,11.35),(4.2,14.5),(0,17)],
        [(-7,16.4),(-6,12.4),(6,12.4),(7,16.4)],
        [(-7,15.7),(0,12),(7,15.7)]][i]
    plate('white',10.98,1.1,motif,'Porcelain keeper',.94)
    for s in sides:
        y=.60*w*s
        hub('metal',(7.7,y,14.54),1.64,6.6,7,X,'Guide roller')
        hub('black',(11,y,14.54),.77,.8,5,X,'Machine screw')
    if i in (1,5):
        for j in range(-1,2):box('metal',11.58,j*3.4,14.41,1.31,1.3,2.35,'Tines')
def build():
    models.clear()
    for i in range(7):iris(i);blade(i);far(i)
    return models
def files(write=False):
    build()
    data={}
    for i in range(7):
        def val(x):return format(x,'.3f').rstrip('0').rstrip('.') if abs(x)>=.0005 else '0'
        for kind in ('iris','lid','hood'):
            k=name(i,kind)
            fmt=palette(i)
            raw=[]
            if kind=='hood':
                stock=resolve(original(i)+'.tri').read_text().splitlines()
                raw=[line.rstrip() for line in stock if line.strip() and line.split()[:3]!=['255','53','92']]
                assert len(raw)<len(stock)
            for m,a,b,c in tris(models[k]):
                raw.append(' '.join([*map(str,bytes.fromhex(fmt[m])),*[val(v)for v in a+b+c]]))
            b=('\n'.join(raw)+'\n').encode('ascii')
            data[k]=b
            if write:(OUT/(k+'.tri')).write_bytes(b)
    return data
def metadata(data):
    out=['// Generated by Art/WitnessForge.py. One row per guild or lieutenant.','static constexpr FEntry WitnessRows[7][3]={']
    for i in range(7):
        row=['{TEXT("'+name(i,kind)+'"),'+str(data[name(i,kind)].count(b'\n'))+'}'for kind in ('iris','lid','hood')]
        out.append('    {'+', '.join(row)+'},')
    return '\n'.join(out+['};',''])
if __name__=='__main__':
    OUT.mkdir(exist_ok=True,parents=True)
    data=files(True)
    s=metadata(data)
    print(s)
    (SRC/'WitnessParts.inl').write_bytes(s.encode())
