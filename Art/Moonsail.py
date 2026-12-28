"""Moonsail, a lunar survey crane for Fluxfall.
Original meshes in centimeters. Generic fabrication tools from CaravanGuard.
"""
from math import pi,tau,sin,cos,sqrt,radians
import sys,math
from pathlib import Path
sys.dont_write_bytecode=True
ART=Path(__file__).resolve().parent
OUT=ART.parent/'Content'/'Models'
SRC=ART.parent/'Source'/'Flux'
names=('Moonsail',)
joints=('keel iris hour lower upper head bill sextant rudder foil_l foil_r sail_l sail_r '
        'boom boom spyglass sextuple objective lantern thigh thigh calf calf heel heel claw claw flag flag').split()
assert len(joints)==29
def tag(j,low=False):return 'moonsail_'+joints[j]+('_lo' if low else '')
def light(j):return 0 if j==1 else 1 if j==17 else 2 if j==18 else 3+(j-9)%2 if j in (9,10,11,12) else 5 if j==7 else -1
def colors(preview=False):
    palettes='0d0f1c 191d35 292e56 424679 737fbc 8f604a c38c55 f4c876 a8a5ad d8c4ad f3e4c6 f8f4e7 a63936 e8653d fda169'
    return dict(zip('ink dark silk main denim shell metal gold steel linen ivory light claret red coral'.split(),palettes.split()),
                lamp='ff934d' if preview else 'fff0ff',cue='ffda99' if preview else 'ff355c')
low=False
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
    # Pick a consistent fan for cast outlines including shallow notches.
    def fan(f):
        if len(f)<=4:return f
        for a in range(len(f)):
            g=f[a:]+f[:a]
            n=[cross(sub(pts[g[k]],pts[g[0]]),sub(pts[g[k+1]],pts[g[0]]))for k in range(1,len(g)-1)]
            if min(dot(b,n[0])for b in n)>0:return g
        raise ValueError((label,f))
    current.append((label,mat,pts,[fan(f if vol>0 else f[::-1])for f in faces]))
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
def nutwheel(x,y,z,r,count,size=6,outer='metal'):
    for j in range(count):
        a=(j+.5)*tau/count
        gland(x,y+r*cos(a),z+r*sin(a),size,outer)
def fit_after(index,mapper):
    for i in range(index,len(current)):
        title,m,vs,fs=current[i]
        current[i]=title,m,[mapper(*v) for v in vs],fs
def sculpt(mat,rows,n=24,label='Contour'):
    # Superellipse loft. Rows are height, depth center, width center, radii and curvature.
    rings=[]
    for z,x,y,a,b,g in rows:
        def curve(q):return abs(q)**g*(-1 if q<0 else 1)
        rings.append([(x+a*curve(cos(j*tau/n)),y+b*curve(sin(j*tau/n)),z) for j in range(n)])
    loft(label,mat,rings)
def wrap(m,x,d,s,points,label='Panel',taper=.91,slant=.21):
    def apply(a,b,c):return (a-abs(b)*slant,b,c)
    k=len(current)
    plate(m,x,d,[(s*y,z) for y,z in points],label,taper)
    fit_after(k,apply)
def fitting(m,x,y,z,w,h,depth,s=1,label='Facing',r=1):
    face(m,x,s*y,z,depth,w,h,r,label)
def cable(m,s,path,r=1,n=7,label='Cord'):
    pipe(m,[(x,s*y,z) for x,y,z in path],r,n,label)
def fastener(p,s=1,r=.95,metal='steel',axis=0):
    x,y,z=p
    v=X if axis==0 else mul(Y,s) if axis==1 else Z
    q=(x,s*y,z)
    hub('ink',q,r,.62,8,v,'Seat')
    hub(metal,add(q,mul(v,.31)),.61*r,.48,6,v,'Hex')
def jewel(m,p,w,h,d,n=4,label='Gem'):
    x,y,z=p
    loft(label,m,[[(x+t,y+r*w*cos(j*tau/n),z+r*h*sin(j*tau/n)) for j in range(n)] for t,r in ((-d*.5,.79),(.08*d,1),(.5*d,.34))])
def shine(m,x,y,z,r,points=4,phase=0,d=.6):
    # Individual rays of a convex-faceted compass rose.
    for j in range(points):
        a=tau*j/points+phase
        def v(b,u):return y+cos(b+a)*r*u,z+sin(b+a)*r*u
        plate(m,x,d,[v(0,.1),v(-pi/points,.38),v(0,1),v(pi/points,.38)],'Compass',.78)
def arc(m,p,r,w,d,n=24,a=0,b=360,axis=0,label='Ring'):
    rim(m,p,r,w,d,n,axis,(radians(a),radians(b)),label)

def ribs(p,axis,r,colors,n=12):
    for j,m in enumerate(colors):
        hub(m,add(p,mul(axis,j*1.47)),r-(j%2)*.61,1.69,n,axis,'Ribbed connector')


def bead(m,p,r,n=8):
    x,y,z=p
    rings=[[(x+t*r,y+sin(a*tau/n)*r*s,z+cos(a*tau/n)*r*s) for a in range(n)] for t,s in [(-1,.35),(-.48,.86),(.2,1),(.83,.56)]]
    loft('Forged stud',m,rings)
def trim(x,r,n=8,axis=X):
    for j in range(n):
        a=tau*j/n
        hub('gold' if j%2 else 'light',(x,r*cos(a),r*sin(a)),.77,1.07,6,axis,'Gauge stud')

def bolt(x,y,z,r=2.7,outer='metal',n=8):
    hub(outer,(x,y,z),r,r*1.23,n)
    hub('ink',(x+r*.61,y,z),r*.51,r*.39,6)
def points(p,n,t=0):
    for k in range(n):
        a=tau*k/n+t
        yield (0,p*cos(a),p*sin(a))
def circle(m,x,r,w,d,n=32,label='Turned brass'):
    rim(m,(x,0,0),r,w,d,lod(n,max(8,n//3)),label=label)
def horizon(p,a,b,d=8):
    x,y,z=p
    return [(x,y+cos(radians(h))*a,z+sin(radians(h))*b)for h in range(-d,181+d,18)]
def mail(m,s,pts,x,d,tag='Escutcheon',sweep=.13):
    wrap(m,x,d,s,pts,tag,.95,sweep)
def fin(m,s,shape,x,d,title='Vanework',sweep=.018,rake=.12):
    k=len(current)
    plate(m,x,d,[(s*y,z) for y,z in shape],title,.975)
    fit_after(k,lambda a,b,c:(a-sweep*abs(b)+c*rake,b,c))
def frame(s,seq,x,r,mat='metal',label='Stay',sweep=.018,rake=.12,n=6):
    pipe(mat,[(x-sweep*y+z*rake,s*y,z) for y,z in seq],r,n,label)
def delta(m,p,span,thick=1.2):
    x,y,z=p
    plate(m,x,thick,[(y,z+span),(y-span*.77,z),(y,z-span),(y+span*.77,z)],'Compass point',.94)
def maker(x,y,z,r):
    hub('dark',(x,y,z),r,r*.42,10)
    hub('gold',(x+.22*r,y,z),r*.85,r*.31,10)
    hub('silk',(x+.37*r,y,z),r*.72,r*.19,10)
    shine('light',x+.51*r,y,z,r*.64,4,0,.92)
def disc(m,p,r,d,n=16,label='Lathed dish'):
    hub(m,p,r,d,lod(n,6),X,label)
def trunnion(x,y,z,r,axis=0):
    pole=(X,Y,Z)[axis]
    v=(x,y,z)
    hub('dark',v,r,r*1.22,lod(14,6),pole)
    for s in sides:
        hub('metal',add(v,mul(pole,s*r*.6)),r*.81,r*.29,lod(12,6),pole)
        if low:continue
        hub('shell',add(v,mul(pole,s*r*.7)),r*.64,r*.31,12,pole)
        hub('gold',add(v,mul(pole,s*r*.81)),r*.43,r*.27,10,pole)
        hub('ink',add(v,mul(pole,s*r*.95)),r*.32,r*.17,8,pole)
        hub('lamp',add(v,mul(pole,s*r*1.05)),r*.15,r*.12,6,pole)
def keel():
    # Naval breastplate. Two swept cheeks frame the always-visible target.
    spine('silk',[(-103,12,-28,12,6,8),(-81,39,-63,41,14,14),(-32,68,-83,63,22,20),
                  (19,69,-74,57,19,21),(48,48,-45,49,18,16)],'Keel')
    hub('dark',(25,0,0),51,55,lod(20,10))
    for s in sides:
        q=[(4,-66),(35,-31),(59,2),(82,11),(76,-33),(49,-67),(21,-94)]
        mail('ivory',s,q,49,23,'Skirting',.29)
        mail('metal',s,[(5,-68),(23,-93),(51,-65),(26,-112)],47,21,'Spur',.23)
        mail('ivory',s,[(12,52),(33,41),(62,7),(87,21),(73,51),(46,74)],48,24,'Albion',.23)
        hub('dark',(-35,s*57,27),31,38,lod(16,6),X)
        if low:
            mail('main',s,[(41,43),(65,20),(80,24),(71,42),(51,56)],58,12,'Lapel')
            continue
        mail('linen',s,[(22,-75),(45,-53),(63,-22),(72,-17),(65,-44),(42,-74),(27,-87)],58,9,'Fold',.24)
        mail('main',s,[(18,-61),(27,-52),(38,-50),(65,-18),(47,-54),(28,-76)],62,7,'Velvet',.21)
        mail('gold',s,[(28,-76),(49,-55),(62,-30),(66,-28),(54,-58),(34,-80)],65,6,'Fret',.21)
        mail('claret',s,[(43,43),(59,24),(75,24),(68,46),(47,62)],59,8,'Stele',.18)
        mail('red',s,[(40,42),(61,25),(73,22),(65,31),(45,48)],63,5,'Gloss',.16)
        mail('light',s,[(22,51),(44,69),(67,53),(72,56),(47,78),(20,60)],55,6,'Collar',.21)
        for j in range(3):
            mail('lamp' if j==1 else 'gold',s,[(44+j*5,44-j*4),(48+j*5,41-j*4),
                (55+j*5,49-j*5),(51+j*5,54-j*5)],66,.96,'Stitch',.17)
            bolt(56.1,s*(41-j*4),-59-j*5,1.81)
        for k,m in enumerate(('metal','dark','steel')):
            cable(m,s,[(-39,57,14),(-53,68,-12-k*4),(-11,74,-29-k*5),(9,65,-44),(27,47,-57)],5-k,n=8)
        band('main',s*59,23,[(-78,8),(-42,48),(-5,44),(-13,-9),(-43,-16)],'Shoulder plate')
        for j in range(4):
            side('gold' if j==3 else 'dark',-56+10*j,71*s,9+j*3,4.1,7.2,22,1.91)
        hub('shell',(-36,s*56,33),23,43,10,X)
        arc('gold',(-58,s*56,33),20.5,4.8,8,14)
        disc('ink',(-62,s*56,33),14,8)
        disc('lamp',(-65,s*56,33),6,9)
    if not low:
        maker(48,0,-67,12.41)
        for s in sides:
            cable('metal',s,[(-20,7,51),(-58,9,57),(-83,13,28),(-94,7,23)],3.72)
        # Ties to the overhead sight hoop.
    hub('metal',(-12,0,53),31,21,lod(18,7),Z)
    for s in sides:
        beam('metal',(-63,19*s,13),(-140,28*s,98),10.3,6.4,lod(8,4),'Suspension cradle')
    beam('silk',(-56,0,23),(-164,0,127),15,25,lod(10,6),'Observatory pedestal')
def iris():
    # Wide luminous recess and scintillating octant; trim leaves center clear.
    oculus('dark',(0,0,0),[(-39,31),(-12,45),(3,43),(12,38)],lod(32,12),'Central lamp')
    circle('metal',10,41,8.5,11)
    lens('cue',(15,0,0),34,21,lod(30,12),'Sunwell')
    if low:
        circle('light',17,37,4,5)
        hub('light',(25,0,0),7,5,6)
        return
    circle('gold',16,39,4.73,5.12)
    circle('ink',17,34.4,2.77,5.41)
    circle('light',20,31.42,2.3,3.71)
    for j in range(6):
        arc('shell',(20.4,0,0),39,2.34,3,5,60*j+5,60*j+51)
        radial('light',21.3,36.44,tau*j/6,0,5.61,9.22,2.33)
        radial('dark',24.3,27.21,tau*j/6,0,2.51,6.72,2.12)
    # The ivory star remains readable at low flash.
    shine('gold',25.26,0,0,22.72,4,pi/4,2.46)
    shine('light',26.64,0,0,21.13,4,pi/4,1.46)
    hub('ink',(27.6,0,0),9.21,3.61,12)
    lens('cue',(29.61,0,0),6.72,4.51,12)
def hour():
    circle('dark',0,61,18,14)
    circle('gold',7,58,6,9)
    if low:return
    circle('steel',10,53,8,6)
    for j in range(12):
        a=30*j
        arc('ivory' if j%3==0 else 'metal',(14,0,0),60 if j%3==0 else 55,7.33,7.18,4,a+1,a+24)
        radial('dark',17,53,radians(a+25),0,6,10,3.1)
        radial('lamp' if j%3==0 else 'gold',18,53,radians(a+24),0,6,5,1.9)

def neck(upper):
    L=72 if upper else 86
    p=10 if upper else 13
    trunnion(0,0,0,18 if upper else 24,1)
    beam('dark',(0,0,0),(L,0,0),p+3,p,lod(14,6))
    for s in sides:
        beam('gold',(0,s*p*.71,-p*.85),(L,s*(p-2),-p*.81),2.78,2.11,lod(7,4))
    if low:return
    for j in range(4):
        t=11+j*L*.19
        r=p+5-j*1.06
        beam('ivory' if j!=0 else 'metal',(t,0,0),(t+L*.16,0,0),r,r+1.46,12,'Vertebra')
        hub('shell',(t+1,0,0),r+.48,2.64,12)
    for s in sides:
        pipe('metal',[(7,s*14,-2),(17,s*19,1),(L-9,s*17,-1),(L,s*8,0)],2.43,6)
        beam('lamp',(31,s*p,-11),(46,s*p,-11),1.41,1.63,5)
    if not upper:band('main',0,8,[(7,4),(57,10),(77,22),(63,28),(16,27)],'Nape')
def head():
    # A long unmistakable bill, outrider eyes and swept ear coverts.
    spine('ivory',[(-56,9,-1,18,5,6),(-28,32,-26,33,12,10),(17,31,-19,28,7,11),
        (41,17,-13,11,8,5),(48,9,-9,3,2,3)],'Crown')
    spine('metal',[(14,22,-11,13,4,7),(48,15,-12,6,2,5),(94,5,-19,-11,1,3),(110,2,-23,-20,1,1)],'Bills')
    spine('gold',[(33,15,2,13,3,5),(54,10,1,7,1,2),(94,3,-15,-11,1,2)],'Gilt edge')
    for s in sides:
        band('main',s*23,23,[(-82,34),(-36,3),(3,-21),(33,-6),(37,4),(1,14)],'Hood')
        band('claret',s*15,12,[(-88,44),(-28,37),(21,21),(-9,5),(-45,12)],'Crest')
        hub('ink',(15,s*28,4),11,18,lod(14,6),Y)
        hub('lamp',(15,s*36.5,4),7,9,lod(12,5),Y)
        if low:continue
        hub('metal',(15,s*36.7,4),9.8,2.3,15,Y)
        hub('dark',(15,s*41.1,4),3,1.7,9,Y)
        hub('light',(16,s*41.9,5),1.35,1.8,8,Y)
        band('light',s*33,5,[(-68,33),(-21,21),(14,18),(32,11),(6,10),(-23,13)],'High brow',.86)
        band('denim',s*34,4,[(-67,26),(-14,6),(-4,-9),(-29,-1)],'Ear covert',.92)
        band('red',s*19,8,[(-83,41),(-27,36),(16,21),(-33,26)],'Antenna')
        band('ivory',s*27,6,[(-75,42),(-24,36),(-21,34),(-47,34)],'Quill')
        for j in range(3):
            x=-34-j*7
            side('gold',x,s*35,8+j*3,2.94,4.63,7.26,1.32)
        beam('shell',(30,13*s,-4),(95,3*s,-17.65),2.13,.81,6)
        rim('gold',(15,s*37,4),10.12,2.4,3.5,14,1)
        beam('metal',(-54,18*s,40),(-94,30*s,56),2.76,1.31,7,'Bearing needle')
        bead('lamp',(-94,s*30,56),2.73,6)
        hub('ink',(-21,s*30,-13),8.3,8,8,Y)
        hub('gold',(-21,s*33,-13),6.4,6,8,Y)
    if not low:
        jewel('red',(20,0,19),13,11,18,6)
        jewel('lamp',(28,0,20),6,8,8,4)
        for j in range(3):
            crown('metal',-15-j*9,0,30+j*1.2,6.5,16,5.3,2,'Crown stop')
def bill():
    spine('dark',[(-13,17,-13,2,3,5),(17,19,-14,2,6,6),(62,8,-13,0,4,2),(91,2,-14,-10,1,1)],'Lower bill')
    if low:return
    for s in sides:
        beam('lamp',(9,s*17,0),(75,s*4,-8),2.28,1.07,6,'Trouble light')
        beam('metal',(14,s*16,-8),(71,s*5,-12),1.96,1.34,6)
        hub('metal',(0,s*16,-2),7.4,10,8,Y)
        hub('ink',(0,s*21,-2),4.21,3,8,Y)
    band('red',0,15,[(-7,-11),(16,-32),(34,-13),(9,-6)],'Gorget')
def sextant():
    # Crown has actual negative space behind the curving neck and a brass radial rule.
    trunnion(0,0,0,24)
    disc('main',(19,0,0),27,45,14)
    circle('metal',0,118,7.3,8.1,54)
    circle('metal',37,30,6,8,16)
    if not low:
        circle('gold',18,28.3,3,4,16)
        circle('silk',29,30,7,7.5,20)
        circle('gold',41,32,3.7,3.5,24)
        disc('dark',(41.6,0,0),27.9,3.7,22)
        disc('metal',(43.1,0,0),18.3,5.4)
        circle('linen',44.5,22.8,2.8,3.1,16)
        for j in range(14):
            radial('metal',27,30.5,tau*j/14,0,12,4.6,3.7,'Index tooth')
    for i in range(3):
        a=math.radians(30+i*120)
        radial('shell',-.4,64,a,0,7.8,112,7.1)
        radial('gold',1,113,a,0,10.1,13.1,22.2)
        radial('cue',5,125,a,0,9.4,26,8.41)
        if low:continue
        radial('main',5,111,a,0,7.3,11.3,19.7)
        radial('ivory',9,113,a,0,5.8,7.87,11.6)
        for j in range(2):
            radial('gold',-6,55,a+j*.07-.035,0,5.17,77,2.23)
    for j in range(6):
        arc('cue',(4,0,0),117.2,3.1,5.33,lod(7,4),60*j+9,60*j+39)
        if low:continue
        arc('steel',(0,0,0),103.1,2.43,5,8,60*j+1,60*j+58)
        arc('gold',(2,0,0),120.91,4.17,5.63,8,60*j+11,60*j+49)
        for k in range(5):
            a=radians(j*60+6*k)
            radial('gold',5,109,a,0,5.23,21 if k==0 else 11.11,2.6 if k==0 else 1.6)
    if not low:
        circle('ink',-14,43,10,19)
        circle('ivory',-24,41,6,6)
    # Elevated outer quadrant and two calculating jewels.
    for s in sides:
        a=49 if s==1 else 131
        radial('gold',1,125,radians(a),0,8,29,5)
        c=cos(radians(a));d=sin(radians(a))
        p=(0,135*c,135*d)
        disc('metal',p,12.51,13,10)
        disc('cue',add((6,0,0),p),8.71,13,10)
        if low:continue
        rim('ivory',(9,p[1],p[2]),12.63,3.48,7.31,10)
        arc('linen',(1,0,0),136,4,5.6,10,a-20,a+20)
        arc('gold',(4,0,0),130,2.1,6,9,a-20,a+20)
        for j in range(-3,4):
            radial('metal',1,134,radians(a+j*5),0,3.41,24 if not j else 7,1.93)
    fit_after(0,lambda x,y,z:(x,1.11*y,1.11*z))
def rudder():
    # Long pleated rudder sweeps aft, trimmed to clear the floor when grounded.
    hub('dark',(0,0,-5),27,54,lod(10,6),Y)
    for j in (-1,0,1):
        k=len(current)
        w=25 if j else 28
        L=129 if j else 161
        crown('main',-47,0,0,91,w,9,4,'Hinge')
        loft('Tail','ivory' if not j else 'silk',[[(x,a*wid,z+b*d)for a,b in [(-1,-1),(1,-1),(1,1),(-1,1)]]
            for x,z,wid,d in [(-3,0,13,8),(-66,-11,w,5),(-L+21,-23,17,4),(-L,-33,3,2)]])
        if not low:
            for s in sides:
                beam('gold',(-32,0,0),(-L+13,s*12,-25),3.1,1.53,6)
                pipe('metal',[(-43,s*17,-3),(-L+21,s*16,-22),(-L+8,s*7,-28)],2)
            band('red' if j else 'metal',0,22,[(-L+57,-9),(-L+21,-26),(-L+17,-20),(-L+49,-10)],'Echo stripe')
            bead('lamp',(-L+6,0,-30),4,6)
        fit_after(k,lambda x,y,z:rot((x,y,z-j*j*7),2,.48*j))

def foil(s):
    # Chord of the inboard sail with an articulated shaft at the wrist.
    trunnion(0,0,0,28)
    beam('shell',(0,0,0),(-8,s*116,0),17,11,lod(10,6))
    fin('main',s,[(0,-14),(10,16),(67,40),(104,28),(123,6),(116,-18),(63,-27)],-6,26,'Batten')
    fin('ivory',s,[(4,8),(17,26),(70,46),(103,33),(122,13),(89,17),(62,24)],8,14,'Leading edge')
    fin('gold',s,[(6,8),(66,26),(109,12),(79,9),(63,15)],17,6,'Outer brace')
    # Graduated pairs of short secondary feathers.
    for j in range(4):
        a=12+j*23;b=-(96-j*13)
        fin('linen' if j%2 else 'ivory',s,[(a,-6),(a+21,-4),(a+35,b+21),(a+29,b),(a+15,b+15)],-15+j*3,9,'Secondary')
        if low:continue
        fin('denim' if j%2 else 'silk',s,[(a+12,-20),(a+19,-13),(a+31,b+23),(a+27,b+14)],-9+j*3,4,'Eye stripe')
        frame(s,[(a+13,-14),(a+23,b+24),(a+28,b+9)],-6+j*3,1.81,'metal')
        fin('lamp' if not j else 'red',s,[(a+28,b+7),(a+33,b+18),(a+31,b+24),(a+26,b+11)],-9+j*3,5,'Signature')
    hub('shell',(-26,s*67,-19),15,42,lod(10,6))
    frame(s,[(6,-10),(64,-14),(91,-5),(111,-7)],8,4.8,'cue','Windline',n=lod(7,4))
    if low:return
    frame(s,[(3,-13),(31,-20),(74,-21),(103,-8),(113,-6)],8,4.1,'shell','Guide')
    frame(s,[(13,26),(58,44),(69,43),(101,31),(121,10)],3,4.3,'light','Gunwale')
    frame(s,[(4,9),(44,17),(66,18),(89,12),(102,12)],22,2.11,'light','Rule')
    fin('claret',s,[(18,23),(49,39),(75,41),(65,36),(32,23)],14,4,'Relay flamme')
    fin('steel',s,[(17,2),(43,12),(72,3),(48,5)],13,5,'Wind scale')
    for y in [27,48,69,90]:
        bolt(14,s*y,-2,3.81,'gold')
        band('gold',s*y,4,[(-13,-16),(2,-19),(9,4),(2,12),(-12,6)],'Runner')
    disc('ink',(12,s*98,4),10,14)
    maker(19,s*98,4,8.73)
    disc('metal',(-18,s*73,10),21,8)
    disc('dark',(-23,s*73,10),16,8)
    disc('lamp',(-28,s*73,10),7,5)
    for j in range(5):
        y=48+j*6
        frame(s,[(y,31),(y+4,37)],15.86,1.66,'gold' if j==2 else 'linen',n=5)
def sail(s):
    # Hinged primaries. Slits through the rear sail form a constellation fan.
    trunnion(0,0,0,19)
    fin('silk',s,[(-5,-3),(7,18),(63,36),(106,35),(159,18),(125,10),(83,-6),(21,-23)],-2,21,'Spar')
    fin('ivory',s,[(2,8),(13,26),(75,43),(122,32),(167,16),(106,21),(64,21)],8,12,'Ivory blade')
    frame(s,[(4,8),(72,25),(124,23),(156,15)],14,3.31,'metal',n=lod(7,4))
    fin('cue',s,[(7,-10),(60,10),(111,16),(77,8),(21,-12)],9,5,'Signal slash')
    for j in range(5):
        a=4+22*j;b=-(75-j*8);h=-4+j*4
        # Ink gaps between the long primaries leave the feathers readable at range.
        y=a+44+4*j
        depth=-14+j*3.6
        profile=[(a,h),(a+20,h+5),(y,b+21),(y+4,b),(y-14,b+9),(a+8,h-23)]
        fin('light' if j%2==0 else 'linen',s,profile,depth,8,'Primary')
        fin('metal' if j in (0,4) else 'main',s,[(y,b+21),(y+5,b),(y-10,b+6),(y-19,b+25)],depth+3,6,'Anchor')
        if low:continue
        fin('dark',s,[(a+4,h),(a+9,h+1),(y-6,b+17),(y-18,b+25)],depth+4,3,'Slit')
        frame(s,[(a+12,h-8),(y-3,b+17),(y+1,b+4)],depth+7,1.91,'gold')
        fin('cue' if j in (1,4) else 'claret',s,[(y-1,b+14),(y+3,b+5),(y-7,b+6),(y-12,b+15)],depth+7,2.36,'Tip')
        frame(s,[(a+4,h),(a+10,h-16),(y,b+7)],depth-4,2.24,'metal')
    if low:return
    fin('light',s,[(13,23),(59,39),(91,39),(75,34),(26,22)],15,4,'Leading sheet')
    fin('claret',s,[(81,41),(112,36),(160,17),(133,25),(101,32)],14,4,'Fiducial')
    frame(s,[(7,-12),(42,1),(78,10),(119,16)],6,4.26,'ink')
    frame(s,[(15,28),(73,42),(94,39),(127,30)],5,3.51,'gold')
    for j in range(6):
        y=28+j*11.54
        z=13.22+j*1.08
        x=11.38-0.018*y+.12*z
        disc('gold',(x,s*y,z),3.21,4.08,7)
        disc('lamp' if j==0 else 'light',(x+2.2,s*y,z),1.87,2.28,6)
    for j in range(3):
        frame(s,[(90+j*10,24),(96+j*10,33)],16.44,1.44,'red',n=5)
    fin('shell',s,[(10,-11),(44,3),(86,6),(58,-11),(17,-21)],-13,13,'Rear bracket')
def boom():
    beam('metal',(0,0,0),(75,0,0),16,17,lod(12,5))
    hub('main',(37,0,0),19,45,lod(10,5))
    if low:return
    for x in (11,18,51,61):disc('gold',(x,0,0),21,4,12)
    for s in sides:
        side('shell',42,s*17,0,28,7,21,3)
        for j in range(3):
            side('lamp' if j==0 else 'ink',33+j*8,s*21,0,4.1,2.5,11,1)
    for a in (0.,pi*.5,pi*1.5):
        pipe('steel',[(j,r*cos(a),r*sin(a)) for j,r in [(9,11),(20,22),(48,22),(64,11)]],2.87,6)
def telescope(long):
    # Port is a reflector, starboard a three-lens navigation scope.
    disc('shell',(0,0,0),31 if long else 37,51)
    if long:
        oculus('main',(0,0,0),[(-61,9),(-55,21),(-31,24),(-14,29),(23,26),(44,22)],lod(18,7),'Tower')
        disc('gold',(35,0,0),26,10)
        disc('ivory',(-29,0,0),27,12)
    else:
        oculus('silk',(0,0,0),[(-34,24),(-23,37),(8,40),(19,36),(36,28)],lod(12,6),'Crown wheel')
        for j in range(3):
            a=tau*j/3
            hub('ivory',(-2,31*cos(a),31*sin(a)),11,49,lod(9,5))
    if low:return
    for j in range(3):
        a=tau*j/3
        y,z=cos(a)*26,sin(a)*26
        if long:
            beam('shell',(-25,y,z),(29,y,z),5.36,4.21,8)
            beam('steel',(4,y,z),(28,y,z),4.63,4.87,8)
            box('silk',-13,y,z,11,14,14)
        else:
            disc('metal',(-3,31*cos(a),31*sin(a)),12,11)
            disc('dark',(23,31*cos(a),31*sin(a)),8.71,6.2)
            disc('lamp',(26,31*cos(a),31*sin(a)),4.72,4.88)
    for j in range(4):
        r=(28 if long else 39)
        disc('gold' if j in (1,3) else 'metal',(-14+j*8,0,0),r+j*.41,3.3,18)
    if long:
        hub('ink',(-56,0,0),17,11,14)
        hub('lamp',(-62,0,0),9,5,10)
        beam('steel',(-44,0,20),(-21,0,46),6,3.8,8)
        beam('red',(-21,0,46),(12,0,39),5,2.6,7)
        bead('lamp',(13,0,39),4.7,8)
        for s in sides:
            side('dark',-7,27*s,2,33,11,24,5)
            for j in range(3):
                side('ivory',-14+j*7.4,s*33,2,4,3.74,14,1.64)
    else:
        for a in (pi/3,pi,5*pi/3):
            y,z=cos(a)*33,sin(a)*33
            wheel=add((6,y,z),(0,0,0))
            hub('metal',wheel,9,41,6)
            for k in range(3):
                hub('gold',(-9+k*9,y,z),11,6,6)
            hub('red',(26,y,z),6.1,4.63,6)
def objective(long):
    h=31 if long else 35
    disc('dark',(-19,0,0),23,30)
    disc('metal',(0,0,0),h,17)
    disc('ink',(5,0,0),h-4,11)
    n=lod(20,8) if long else lod(12,6)
    lens('cue',(11,0,0),h-9,12,n,'Objective')
    if low:return
    circle('ivory' if long else 'gold',8,h,4.3,8.8,n)
    circle('metal',10,h-5,2.21,7.26,n)
    for j in range(3):
        deg=j*120
        arc('red' if long else 'ivory',(13,0,0),h,4,4.2,6,deg+5,deg+69)
        radial('cue',14,h-1,radians(deg+83),0,4.31,6.31,6.44)
        if long:radial('main',16.5,h-11,radians(deg+85),0,2,11,3)
        else:radial('silk',17.43,h*.37,radians(deg+80),0,3.17,17,2.6)
    if long:
        circle('light',16,15,2.91,3.81,18)
    else:
        disc('light',(16,0,0),7.84,5,6)
    disc('ink',(18,0,0),6,4,8)
    disc('cue',(20,0,0),3.7,3,6)

def shin(upper):
    L=76 if upper else 82
    r=16 if upper else 11
    trunnion(0,0,0,19 if upper else 14,1)
    beam('dark',(0,0,0),(L,0,0),r,r-5,lod(10,6))
    hub('main' if upper else 'metal',(L*.44,0,0),r+2,43,lod(10,5))
    if upper:
        band('ivory',0,32,[(-9,-14),(27,-21),(57,-4),(43,9),(-8,17)],'Greave')
    if low:return
    for x in (17,54,61):
        hub('gold' if x!=17 else 'steel',(x,0,0),r+3.8,4.71,10)
    for s in sides:
        beam('steel',(8,s*r,2),(L-1,s*(r*.62),1),2.9,2.12,n=6)
        if upper:
            side('gold',28,s*17,0,11,5.71,16,3)
            side('ink',28,s*20,0,5,3,8,1.21)
    beam('metal',(14,0,r),(L,0,r*.56),3.1,2.18,n=7)
def heel():
    trunnion(0,0,0,13,1)
    band('main',0,18,[(-28,-9),(-12,3),(11,11),(19,4),(14,-9),(-9,-16)],'Hind toe')
    band('gold',0,10,[(-27,-8),(-18,-7),(-18,-14),(-28,-21)],'Heel')
    if not low:
        band('ivory',0,25,[(-18,7),(0,11),(16,7),(21,-1),(16,-6),(1,4)],'Tarsus')
def claw():
    for j in range(-1,2):
        k=len(current)
        L=46-abs(j)*9
        band('metal' if j else 'gold',0,9,[(-3,-7),(-5,3),(12,6),(L,0),(L-10,-6)],'Digit')
        band('ivory',0,6,[(L-19,-2),(L-5,2),(L+1,1),(L+6,-18),(L-9,-6)],'Hook')
        if not low:
            hub('shell',(L-10,0,-1),6.2,12,8,Y)
            hub('light',(L-10,0,-1),3.81,15,6,Y)
        fit_after(k,lambda x,y,z:rot((x,y+5*j,z),2,j*.44))

def pennant():
    # Z measures broadside. A rolled strip falls from each wing spool.
    band('claret',0,7,[(-3,-8),(-4,9),(37,15),(87,24),(119,13),(159,26),(116,0),(72,-14),(40,-15)],'Staysail')
    band('red',0,6,[(11,-11),(53,-9),(96,-14),(138,-18),(122,-25),(84,-31),(43,-25)],'Split tail')
    for s in sides:
        band('coral',s*3,4,[(5,-5),(29,7),(81,16),(118,10),(80,7),(37,-1)],'Silk')
        band('gold',s*3,4,[(81,-24),(135,-18),(121,-24),(96,-30)],'Weighted tail')
        if low:continue
        band('red',s*3.4,2.7,[(23,-8),(44,-8),(85,5),(53,0)],'Fold')
        band('gold',s*4.1,2,[(6,3),(24,10),(44,11),(28,7)],'Stitch')
        band('ivory',s*4.32,2,[(77,4),(84,19),(98,11),(88,-1)],'Compass')
        band('claret',s*5.1,1.91,[(81,5),(86,14),(93,10),(87,3)],'Compass')
        for j in range(3):
            x=28+8*j
            band('linen',s*3.22,2.21,[(x,-22),(x+1,-13),(x+5,-15),(x+4,-23)],'Bar')
    beam('shell',(0,0,0),(28,0,0),10,8,lod(10,5))
    if low:return
    for j in range(3):hub('gold',(7+j*8,0,0),11-j,4.5,8)
    bead('lamp',(115,0,-24),5.66,8)
def build():
    global low
    models.clear()
    for low in [False,True]:
        for j,k in enumerate(joints):
            base=tag(j,low)
            if base in models:continue
            part(base)
            if j<9:
                (keel,iris,hour,lambda:neck(False),lambda:neck(True),head,bill,sextant,rudder)[j]()
            elif j<=12:
                (foil if j<11 else sail)(-1 if k.endswith('_l') else 1)
                if j>=11:fit_after(0,lambda x,y,z:(x,y*.92,z))
            elif j<15:boom()
            elif j<17:telescope(j==15)
            elif j<19:objective(j==17)
            elif j<23:shin(j<=20)
            elif j<25:heel()
            elif j<27:claw()
            else:pennant()
    low=False

def emit():
    OUT.mkdir(parents=True,exist_ok=True)
    items=[];indices=[];ntri=[]
    for far in (False,True):
        row=[];total=0
        for j in range(len(joints)):
            n=tag(j,far)
            if n not in items:
                items.append(n)
                def fixed(x):return f'{x:.3f}'.rstrip('0').rstrip('.') if abs(x)>=.0005 else '0'
                def rgb(m):return ' '.join(str(v) for v in bytes.fromhex(colors()[m]))
                text=''.join(rgb(m)+' '+' '.join(map(fixed,a+b+c))+'\n'for m,a,b,c in tris(models[n]))
                (OUT/(n+'.tri')).write_bytes(text.encode('ascii'))
                ntri.append(text.count('\n'))
            idx=items.index(n)
            row.append(idx);total+=ntri[idx]
            assert ('cue' in {v[1] for v in models[n]})==(light(j)>=0),n
        indices.append(row)
        print('far' if far else 'near',total,'triangles',len(row)+sum(light(j)>=0 for j in range(len(row))),'sections')
    lines=['// Generated by Moonsail.py','static constexpr FEntry Manifest[] = {']
    for k,f in zip(items,ntri):lines.append('    {TEXT("'+k+'"),'+str(f)+'},')
    lines.extend(['};','static constexpr int32 Rows[2][Count] = {'])
    for row in indices:lines+=['    {'+','.join(map(str,row))+'},']
    lines+=['};']
    (SRC/'MoonsailParts.inl').write_bytes(('\n'.join(lines)+'\n').encode())
    print(len(items),'meshes written')
if __name__=='__main__':build();emit()
