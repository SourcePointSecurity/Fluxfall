"""Caravan district sentries. Original editable centimeter geometry, +X forward.
The primitive library follows the existing Fluxfall Galleria and Furnace tools.
Run with ordinary Python before the Blender motion builder.
"""
import sys,math
from pathlib import Path
from math import pi,tau,sin,cos,radians,sqrt
sys.dont_write_bytecode=True
ART=Path(__file__).resolve().parent
OUT=ART.parent/'Content'/'Models'
SRC=ART.parent/'Source'/'Flux'
names=['Tollhorn','Waxwing','Caskguard']
tags=['ram','kite','cask']
signal=['ffbf44','ae94ff','ff562c']
def colors(i,preview=False):
    palettes=[
     '0d1422 1a2b34 285556 418774 94d2b0 674221 956134 ebab42 f1e2bb',
     '100e24 1e203d 3b4083 6166c9 87b5f2 603d53 a25a49 d69b55 fef1d5',
     '160e19 2b2b37 633039 c73528 fc7535 493f42 776551 dca458 f3e3be']
    return dict(zip('ink dark silk main edge shell metal gold light'.split(),palettes[i].split()),
        lamp=signal[i] if preview else 'fff0ff',cue='fffcad' if preview else 'ff355c')
# Physical side meshes use distinct winding whenever they have handed parts.
joints=[
 'body head lens arm leg hoof arm leg hoof hip hock step hip hock step horn_l horn_r'.split(),
 'body head lens shoulder_l shoulder_r wing_l wing_r flap_l flap_r skirt_l skirt_r vane_l vane_r reel'.split(),
 'body head lens sled wheel wheel wheel wheel turret turret muzzle muzzle vault vent'.split()]
def asset(i,name,l):return 'caravan_'+tags[i]+'_'+name+('_lo' if l else '')
def tag(i,n,l):return asset(i,joints[i][n],l)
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
def fastener(p,s=1,r=.95,metal='silver',axis=0):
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
def herald(i):
    if i==0:
        hub('ink',(-2.9,0,0),16.7,6,lod(20,8))
        hub('cue',(1.21,0,0),11.68,3.7,lod(16,8))
        if low:return
        rim('gold',(.95,0,0),14.82,1.61,2.74,20)
        lens('cue',(2.45,0,0),11.64,5.52,20)
        jewel('ink',(5,0,0),2.33,5.56,1.82)
        face('lamp',5.9,0,0,1.1,1.22,4.1)
        for a in range(3):arc('dark',(4.37,0,0),12.33,3,1.21,6,120*a,120*a+61,label='Split optical brake')
    if i==1:
        plate('ink',-2.41,6.53,[(0,-20),(18,0),(0,20),(-18,0)],'Lozenge')
        jewel('cue',(1,0,0),13.35,15.78,6.58,4,'Wax seal')
        if low:return
        plate('gold',.57,2.61,[(0,-17.64),(16,0),(0,17.64),(-16,0)],'Bezel')
        jewel('cue',(2.32,0,0),13.03,14.66,5.88,4,'Wax seal')
        jewel('silk',(5.14,0,0),4.01,6.68,1.62)
        jewel('lamp',(6.01,0,0),1.69,3.33,.95)
    if i==2:
        hub('ink',(-2.66,0,0),17.44,6.5,6)
        hub('cue',(1.02,0,0),12.39,3.22,6)
        if low:return
        rim('gold',(1.01,0,0),16.37,2.2,2.8,6)
        lens('cue',(2.47,0,0),12.4,4.61,6)
        for a in range(3):radial('dark',4.13,7.19,tau*a/3,0,1.48,6.77,1.87)
        hub('light',(5,0,0),2.42,1.74,6)
def head(i):
    n=lod(16,6)
    if i==0:
        spine('silk',[(-46,12,-16,11,4,5),(-29,27,-22,20,5,6),(-4,22,-19,18,6,5)],'Horn seat')
        for s in sides:
            wrap('gold',1.6,12,s,[(6,19),(27,21),(25,12),(15,10)],'Brow',.87,.39)
            if low:continue
            wrap('light',8,3.62,s,[(6.4,19.1),(24.87,21),(19.3,17.12),(7.2,15.33)],'Eyebrow',.91,.39)
            wrap('metal',.43,7.41,s,[(8,-18),(17,-5),(22,-3),(21,-16),(14,-25)],'Cheek',.96,.26)
            for j in range(3):
                face('ink',-1.32,s*16,-9.7-j*3.67,2.3,5.6-j*.63,1.72)
            hub('dark',(-21,s*22,1),14,12,12,Y)
            hub('metal',(-21,s*29,1),10,6,12,Y)
            hub('gold',(-21,s*32,1),6.5,3.42,8,Y)
            cable('shell',s,[(-39,9,0),(-35,22,-5),(-23,27,-13),(-10,24,-14)],2.27)
        # Broad pneumatic muzzle extending past the eye carriage.
        spine('metal',[(-7,13,-32,-16,3,4),(11,13,-33,-15,4,5),(23,10,-30,-21,2,3)],'Snout')
        face('ink',23.7,0,-24.62,4.33,19.11,8.1,2.31,'Nose')
        if low:return
        for s in sides:
            face('gold',25.71,s*5.2,-24.32,2.81,5.32,4.5,1.2)
            face('ink',27.1,s*5.2,-24.32,1.33,3.77,2.61,.9)
            wrap('gold',9,4,s,[(10,-9),(18,-2),(23,-19),(11,-23)],'Horn root',.91,.41)
        arc('gold',(23.44,0,-29.5),8.96,2.21,3.41,18,154,386,label='Tribute ring')
        spine('dark',[(-15,15,-24,-14,3,3),(1,12,-28,-14,2,2),(10,8,-23,-16,1,1)],'Lower jaw')
        for j in range(5):face('light',9,(j-2)*3.49,-20.44,4,2.31,6.4-.72*abs(j-2),.65,'Reed grille')
        face('metal',-2,0,17,10,11,11,2)
        jewel('lamp',(3,0,18),2.19,3.74,3)
    if i==1:
        hub('dark',(-19,0,0),21.5,31,n)
        for s in sides:
            wrap('light',-2,8,s,[(0,9),(11,25),(26,15),(29,4),(7,-17)],'Petal crest',.91,.19)
            if low:continue
            wrap('main',2.57,5.3,s,[(10,10),(16,18),(29,7),(20,-8)],'Quartz panel',.92,.19)
            wrap('gold',4.42,3,s,[(6,-17),(16,-4),(22,-4),(9,-20)],'Gilt fan',.93,.24)
            jewel('lamp',(3.61,s*20,6),1.88,4,1.72)
            for j in range(3):
                hub('gold',(-17,s*(19+j*2.7),2),11.-2.5*j,3.41,12,Y)
            beam('metal',(-22,s*18,11),(-27,s*37,28),2.15,.74,n=7,label='Feeler')
            bead('lamp',(-27,s*37,28),1.86,6)
        if low:return
        jewel('gold',(-4,0,-18),8.11,12,13.1)
        jewel('lamp',(2.13,0,-22),2.33,4.5,3.11)
        rim('shell',(-29,0,0),23.53,6,6,16)
    if i==2:
        hub('silk',(-22,0,0),26,35,6)
        hub('dark',(-7,0,0),22,9,6)
        face('gold',-11,0,20.44,26,37,6,1.5)
        if low:return
        rim('metal',(-1.78,0,0),20.77,2.13,5.16,6)
        for s in sides:
            side('main',-19,s*20,0,34,12,34,5)
            for j in range(3):
                hub('dark',(-15,s*25.2,(j-1)*8),3.7,4.73,8,Y)
                hub('lamp' if j==1 else 'gold',(-15,s*27.8,(j-1)*8),2.11,1.81,6,Y)
                face('ink',-1,s*21.16,10-7*j,5,4.4,4.13)
            cable('metal',s,[(-5,14,-12),(-9,14,-25),(-19,18,-27),(-26,21,-20)],2.89)
        face('main',-17,0,23.3,18,29,6.45,1.94)
        for j in range(5):box('shell',-13,6*j-12,26.59,9,2.37,1.93)
def body(i):
    # Suspended chest carries the eye gimbal even in deep braking poses.
    if i==0:
        spine('silk',[(-51,17,-23,11,4,4),(-30,28,-32,22,5,6),(11,35,-31,35,8,9),(30,23,-23,21,6,4)],'Bull hull')
        face('dark',-1,0,-29,40,37,57,8)
        face('main',18,0,-36,17,29,39,4)
        for s in sides:
            wrap('gold',31,11,s,[(1,-14),(22,13),(33,16),(26,-4),(6,-24)],'Fender',.84,.18)
            if low:continue
            wrap('light',36.91,2.03,s,[(7,-12),(27,11),(30,11),(14,-12)],'Tusk stripe',.96,.18)
            cable('metal',s,[(-43,16,-17),(-35,25,-20),(-9,31,-20),(6,31,-9)],3.1)
            side('dark',-6,29*s,0,57,8,27,6)
            for j in range(5):side('gold' if j==1 else 'shell',-25+j*9.14,33*s,1,3.6,5.73,19,1)
            band('main',s*11,17,[(-64,14),(-36,-12),(-12,10),(-24,30),(-52,26)],'Cargo hump')
            hub('dark',(-39,s*21,10),12,5,12,Y)
            hub('gold',(-39,s*23,10),8,3,12,Y)
            hub('lamp',(-39,s*25,10),3.44,1.76,8,Y)
        if not low:
            face('shell',26,0,-36,5.21,20,30,3.5)
            for j in range(4):
                face('lamp' if j==2 else 'metal',29.87,0,-27-j*5.8,3.31,15.77-j*1.18,2.79,.6,'Fare grille')
            crown('gold',-34,0,27,23,31,6,2)
            for j in range(3):crown('ink',-38+j*5,0,30,2,22,2,.52)
    if i==1:
        sculpt('silk',[(-77,-8,0,5,4,.81),(-51,-7,0,14,12,.74),(-12,-1,0,21,22,.71),(12,-4,0,24,28,.71),(28,-7,0,17,14,.7)],lod(18,6),'Kite body')
        for s in sides:
            wrap('light',17,10,s,[(2,-53),(21,-22),(22,19),(1,28)],'Satchel',.94,.33)
            if low:continue
            wrap('main',23,5,s,[(1,-52),(11,-33),(5.82,-16),(1,-18)],'Envelope',.87,.23)
            cable('gold',s,[(22,17,-4),(21,12,-21),(19,7,-37),(13,5,-54)],1.28)
            for j in range(4):jewel('lamp' if not j else 'gold',(20,s*(7+j*2.74),-30+j*5.2),1.64,3.51,2.72)
            hub('metal',(-3,s*21,11),9.41,10,12,Y)
            hub('ink',(-22,s*11,0),9.36,17,10)
            arc('gold',(-30,s*11,0),9.08,2.15,5.6,12)
        if low:hub('metal',(18,0,2),16,22,8)
        if not low:
            hub('metal',(18,0,2),19.02,8,16)
            hub('dark',(22,0,2),16.09,6.31,16)
            jewel('lamp',(9,0,-55),5,9,5.1)
    if i==2:
        face('dark',-4,0,-2,68,76,77,13)
        face('main',-3,0,7,76,70,48,8)
        face('shell',-3,0,-25,57,84,18,4)
        for s in sides:
            hub('metal',(-6,s*37,13),14.4,18,8,Y)
            if low:continue
            wrap('gold',34,10,s,[(2,-21),(36,-2),(36,10),(1,-12)],'Service stripe',.88,.15)
            face('ink',34,s*27,10,9,12,15,2)
            for j in range(3):
                face('light',39,s*27,14-j*4,2,7,1.93)
            cable('shell',s,[(-9,32,-28),(14,40,-22),(26,38,-16),(28,26,-11)],3.47)
            for j in range(2):
                hub('ink',(-8-j*19,s*38,-13),8.47,7,10,Y)
                hub('edge',(-8-j*19,s*42,-13),5.2,5,8,Y)
        if not low:
            hub('ink',(33,0,3),24.61,8,6)
            hub('gold',(36.1,0,3),21.21,4,6)
            box('metal',-3,0,-38,48,48,11)
            for j in range(3):face('shell',28,0,-34+j*4.71,4.26,31,2.18)
    if i==2:
        hub('shell',(0,0,36),25.6,18,lod(14,6),Z)
        rim('gold',(0,0,44),26,5.66,3,lod(16,6),2)
    hub('dark',(-7,0,40),13.2,48,lod(12,6),Z,'Neck piston')
    if not low:
        for j,m in enumerate(('metal','ink','gold','dark')):
            hub(m,(-1,0,24+j*5.31),19+j%2*1.31,3.62,16,Z)
        for s in sides:
            cable('metal',s,[(9,11,38),(17,11,32),(21,13,26),(13,19,21)],1.89,n=7)

def ram(name):
    if name.startswith('horn'):
        s=-1 if name.endswith('_l') else 1
        # Spiral casting has a hollow firing aperture where the cable hook sits.
        hub('dark',(0,0,0),15,20,8,Y)
        if low:
            hub('gold',(0,s*12,0),14,9,8,Y)
            pipe('gold',[(0,s*11,0),(-5,s*20,25),(0,s*18,48),(12,s*10,61)],7.11,5,'Crimp')
            pipe('metal',[(-3,s*12,40),(-7,s*25,32),(3,s*30,15),(24,s*19,10),(32,s*18,21)],5.56,5,'Hook')
            beam('gold',(9,s*12,58),(17,s*8,67),7.41,5.51,n=6)
            beam('cue',(16,s*9,64),(27,s*3,74),5.82,1.41,n=6)
            return
        cable('shell',s,[(1,7,-6),(-9,15,13),(-7,20,27),(3,19,46),(13,11,61)],8.81,10,'Hollow yoke')
        cable('metal',s,[(-3,16,41),(-6,25,39),(-6,32,27),(3,31,15),(17,27,10),(30,21,15),(33,18,29)],6.51,9,'Curled horn')
        beam('light',(33,s*18,26),(32,s*17,41),6.31,.91,n=9,label='Ivory tip')
        beam('gold',(0,s*31.7,20),(5,s*31,13),7.44,n=8)
        beam('gold',(26,s*23,13),(30,s*21,19),7.1,n=8)
        for j in range(5):
            a=j*.2
            y=14+6*sin(pi*a);x=-7+21*a*a;z=13+47*a
            beam('gold' if j%2!=1 else 'metal',(x,s*y,z),(x+1.71+s*.6,s*(y+.9-j*.51),z+7.92),10-j*.38,9.69-j*.62,n=10,label='Swaged knuckle')
            beam('light',(x+9-j*.47,s*y,z+.88),(x+10.47-j*.21,s*y,z+3.41),1.2,n=5,label='Calibration scar')
        beam('gold',(12,s*12,56),(17,s*8,67),7.41,5.21,n=10)
        beam('cue',(16,s*9,64),(27,s*3,74),5.77,.83,n=9,label='Charged horn')
        for m,y,r,d in [('metal',8,19,12),('gold',17,17,8),('ink',22,13,4),('cue',24,8,2.12)]:
            hub(m,(0,s*y,0),r,d,16,Y)
        arc('edge',(0,s*24,0),13.2,3.11,3.84,18,42,261,1)
        cable('dark',s,[(-12,8,3),(-26,14,11),(-28,16,22),(-19,17,32),(-3,20,35)],2.89)
        cable('cue',s,[(13,7,1),(10,16,14),(7,16,21),(7,17,31),(15,13,42),(20,8,60)],1.52,7,'Live cable')
        return
    if name in ('arm','leg','hip','hock'):
        upper=name in ('hip','arm');fore=name in ('arm','leg')
        radius=(12 if fore else 10)+(2 if upper else 0)
        m='main' if upper else 'metal'
        beam('shell',(0,0,0),(49,0,0),radius-.5,radius-3.6,lod(10,5),'Hydraulic rod')
        hub(m,(17,0,0),radius+2,31,lod(10,5))
        if low:return
        for x,r,v in [(4,3,'dark'),(7,2,'gold'),(27,3,'gold'),(31,2,'ink'),(36,3,'light'),(45,1,'gold')]:
            hub(v,(x,0,0),radius+r,2.62,10,X)
        for s in sides:
            beam('ink',(3,s*5,radius),(41,s*4,radius-1),2.85,1.91,n=6,label='Return feed')
            beam('light',(4,s*(radius+1),2),(24,s*(radius+1),1),1.41,n=6)
        hub('dark',(48,0,0),radius-1,radius*1.94,10,Y)
        for s in sides:
            hub('main',(48,s*radius,0),radius*.73,3,10,Y)
            hub('gold',(48,s*(radius+2),0),radius*.43,2.41,8,Y)
        return
    fore=name=='hoof'
    scale=1 if fore else .79
    spine('dark',[(-14,10,-14,3,1,2),(-3,16,-14,11,1,4),(21,16,-14,3,2,2),(28,12,-12,-2,1,2)],'Heel')
    face('main',10,0,-1,26,30,15,4)
    if not low:
        hub('shell',(0,0,5),14,14,12,Z)
        rim('metal',(0,0,10),16.71,4,6,14,2)
        for s in sides:
            side('gold',22,s*8,-3,14,13.81,15.2,3,'Split toe')
            face('ink',29,s*8,-4,2.41,11,6,1.41)
            face('lamp',30,s*8,-4,1.61,7,3,.67)
            for j in range(4):
                side('metal',-5+j*5,s*15,-6,3.6,5,8.13,1.5,'Traction cleat')
        side('light',20,0,2,6.63,4.31,7,2.1)
    fit_after(0,lambda x,y,z:(x*scale,y*scale,z))
def kite(name):
    s=-1 if name.endswith('_l')else 1
    if name=='reel':
        hub('dark',(0,0,0),14,6,lod(16,6))
        hub('lamp',(4,0,0),7,4,lod(10,6))
        if low:return
        rim('metal',(2,0,0),14,3,5)
        for a in range(3):
            arc('light',(6,0,0),14.21,6,5.43,6,a*120,a*120+88)
            arc('edge',(9,0,0),12.71,2,1.33,6,a*120+6,a*120+63)
        jewel('gold',(8,0,0),6,6,4)
        return
    if name.startswith('shoulder'):
        beam('metal',(0,0,0),(41,0,0),9,6,lod(10,5))
        band('main',0,10,[(-4,-8),(3,16),(19,20),(43,8),(37,-7),(14,-18)],'Folding sleeve')
        if low:return
        hub('dark',(0,0,0),12,19,14,Y)
        hub('gold',(0,s*9,0),10,4,12,Y)
        band('silk',-s*5,4,[(1,-3),(9,15),(18,20),(36,9),(13,-14)],'Lap')
        band('light',-s*7,3,[(3,1),(8,13),(34,10),(9,5)],'Envelope fold')
        for a in range(3):
            x=14+a*6
            beam('edge',(x,-s*7,-10+2*a),(x+10,-s*7,4+1*a),.84,n=5,label='Charged rib')
        hub('metal',(40,0,0),10,13,12,Y)
        for p in sides:
            hub('silk',(40,p*7,0),7.73,3,10,Y)
            hub('lamp',(40,p*8.74,0),3.63,2,8,Y)
        pipe('metal',[(0,0,-8),(13,0,-21),(25,0,-18),(41,0,-4)],2.27,7,'Tendon')
        return
    if name.startswith('wing'):
        # A sharply forked pennant and a narrow slot enclosing the emitter.
        band('silk',0,8,[(-4,-4),(6,15),(24,17),(51,1),(13,-22)],'Spar')
        band('light',0,10,[(0,3),(8,19),(23,23),(52,3),(15,8)],'Vane',.88)
        beam('cue',(17,-s*4,2),(46,-s*4,1),2.47,2.78,n=lod(8,5))
        if low:return
        for p in sides:
            band('gold',p*5,2,[(1,4),(25,17),(51,3),(28,5)],'Leading edge')
            band('main',p*5,3,[(1,-3),(22,-3),(44,1),(13,-20)],'Cloisonne')
            band('cue',p*6,2,[(2,-2),(10,-1),(39,1),(18,-7)],'Power channel')
            for j in range(3):
                x=9+5*j
                band('edge',p*6.42,1.15,[(x,-7),(x+3,-8),(x+8,-15+j*1.61),(x+6,-16+j*1.5)],'Stitch')
            band('metal',p*3.85,4.66,[(23,1),(46,.6),(53,-13),(25,-6)],'Split vane')
            hub('shell',(12,7*p,11),4.48,3,10,Y)
            hub('light',(12,9*p,11),3.12,2.27,6,Y)
            hub('lamp',(12,10*p,11),1.5,1,6,Y)
        hub('gold',(44,0,0),5.91,11,10)
        hub('cue',(50,0,0),4,3,10)
        return
    flap=name.startswith('flap')
    crown=name.startswith('vane')
    L=47 if crown else (65 if flap else 67)
    w=8.91 if crown else (14.1 if flap else 10.34)
    m='light' if crown else ('edge'if flap else 'main')
    band(m,0,5,[(-4,0),(7,w),(L*.51,w*.93),(L,0),(L*.43,-w),(17,-w*.8)],'Pennant',.87)
    if low:return
    beam('metal',(0,0,0),(L,0,0),3.8,1.22,n=7,label='Gold spar')
    for side1 in sides:
        band('silk',3*side1,1.51,[(6,0),(20,w*.62),(L-3,0),(18,-w*.57)],'Slit')
        band('lamp',4*side1,1.43,[(12,0),(20,w*.42),(L*.86,0),(19,-w*.19)],'Color')
        if not crown:
            beam('gold',(5,side1*2,6),(L-7,side1*2,1.51),1.09,.56,n=6)
    hub('gold',(3,0,0),6.41,9,10,Y)
    if name.startswith('skirt'):
        pipe('metal',[(26,0,-4),(39,0,-11),(54,0,-7),(63,0,0)],1.08)
        bead('light',(62,0,-6),3.4)

def cask(name):
    if name=='wheel':
        # Y is an actual rolling axle. Tread radius is tangent to local Z=0.
        hub('dark',(0,0,0),22.9,25,lod(18,8),Y)
        hub('main',(0,0,0),15.6,28,lod(12,6),Y)
        if low:return
        for side1 in sides:
            rim('metal',(0,side1*12,0),19.8,3.27,5.2,16,1)
            hub('shell',(0,15*side1,0),9.8,4,8,Y)
            hub('lamp',(0,17*side1,0),4.31,1.81,8,Y)
            for j in range(4):
                a=tau*j/4
                hub('gold',(12*cos(a),15*side1,12*sin(a)),1.57,2.8,6,Y)
        for j in range(12):
            a=j*tau/12
            b=len(current)
            box('shell',22.1,0,0,1.43,24.16,5.63)
            fit_after(b,lambda x,y,z:rot((x,y,z),1,a))
        return
    if name=='sled':
        side('ink',0,0,0,75,55,24,6)
        side('main',0,0,10,96,88,16,5)
        face('shell',37,0,-11,15,58,29,5)
        face('gold',45,0,-14,8,47,15,3)
        hub('metal',(-2,0,20),22,24,lod(12,6),Z,'Sleeve')
        if low:return
        face('ink',49,0,-14,4,43,11,2)
        for j in range(7):face('metal' if j!=3 else 'lamp',51,j*5.39-16.17,-14,3,2.91,8)
        for s in sides:
            band('metal',s*42,4.72,[(-46,2),(-28,13),(40,12),(46,6),(33,1)],'Rub rail')
            for j in range(6):
                side('dark',-33+j*12,s*44.46,8,7.22,2.91,5.63,1)
            face('gold',46,s*29,9,7,21.19,10.14,1.6)
            face('ink',50,s*29,9,2,15.43,7.21,1.4)
            face('lamp',51,s*29,9,2,10.62,3.61,.92)
            beam('shell',(16,23*s,10),(16,22*s,33),3.44,n=7)
        hub('shell',(0,0,19),29,14,14,Z)
        rim('metal',(0,0,23),32,6,8,14,2)
        return
    if name=='turret':
        hub('dark',(0,0,0),20.41,25,lod(12,6),Y)
        hub('main',(6,0,0),18.1,54,lod(12,6))
        hub('metal',(27,0,0),21.2,9,lod(12,6))
        if low:return
        for j in range(3):
            hub('shell' if j==0 else 'gold',(-13+j*8,0,0),19,3,12)
        for s in sides:
            hub('metal',(0,s*12.23,0),19,8,12,Y)
            hub('silk',(0,s*17,0),14,6,12,Y)
            hub('light',(0,s*20,0),10,2,6,Y)
            hub('lamp',(0,s*21,0),4.26,2,6,Y)
            beam('shell',(-17,11*s,15),(26,11*s,16),3.38,n=8)
            beam('gold',(-4,11*s,15),(19,11*s,16),3.71,n=8)
        box('silk',0,0,17,33,13,10)
        for j in range(6):box('edge',-13+j*5,0,21.4,2.81,17,4.4,'Fins')
        return
    if name=='muzzle':
        hub('dark',(10.51,0,0),12.5,48.02,lod(12,6))
        hub('gold',(27,0,0),15,10,lod(12,6))
        hub('cue',(34,0,0),8.32,5,lod(10,6))
        if low:return
        for j in range(6):
            a=tau*j/6
            radial('cue',15,12.62,a,0,14,1.86,3.22,'Primer')
            radial('main',27,15,a,0,7,2.27,7.8,'Tab')
        rim('metal',(33,0,0),15,3.1,6.51,12)
        rim('dark',(32.91,0,0),11.96,3.68,5.72,12)
        rim('light',(36,0,0),15.06,2.72,1.14,12)
        lens('cue',(36.1,0,0),8,3.04,12)
        return
    if name=='vault':
        hub('dark',(6,0,0),20.41,12,6)
        hub('gold',(11,0,0),16.61,5,6)
        if low:return
        for j in range(7):
            a=tau*j/6
            r=9.73 if j<6 else 0
            for m,x,r1 in [('ink',13.1,5.2),('shell',14.31,4.41),('lamp',15.62,2.83)]:
                hub(m,(x,r*cos(a),r*sin(a)),r1,2.67,6)
            if j<6:radial('edge',12,17.17,a,0,2.31,2.03,9.01)
        return
    face('dark',-8,0,-6,21.67,53,44,8)
    if low:return
    for s in sides:
        side('silk',-10,s*15,6,18,19,40,3.45)
        hub('metal',(-10,s*15,26),9,5.34,10,Z)
        hub('ink',(-10,s*15,29),6.81,4.31,10,Z)
        hub('lamp',(-10,s*15,31),4.21,2.41,10,Z)
        for j in range(6):face('gold' if j==4 else 'metal',-18,s*15,j*5.13-7,6,17,2.68,1.12)
def livery(i,name):
    """Trading company brass and near-field service trim. Keep the enamel
    outlines and lamp positions even when small fasteners are omitted."""
    if i==0:
        if name in ('arm','leg','hock','hip'):
            if low:
                hub('light' if name in ('arm','hip') else 'gold',(32,0,0),17 if name in ('arm','leg') else 15,5,5)
                hub('gold',(47,0,0),11,26,5,Y)
            return
        if name=='hoof':
            # Functional purge jet flush with the forefoot; it stays clear of
            # ground cover while the shock line previews. Mirrors Socket.
            face('shell',17,0,7,10.8,11,12,2.1,'Pneumatic shroud')
            hub('metal',(19.36,0,10),5.11,6.11,lod(8,5))
            hub('lamp',(22.41,0,10),2.4,1.03,lod(8,5))
            if not low:
                rim('gold',(22.11,0,10),4.93,1.6,2.08,10)
                face('ink',23,0,10,.89,1.23,4.47,.23,'Splitter')
        if name in ('hoof','step') and low:
            for s in sides:
                face('gold',23 if name=='hoof' else 18,s*7,-3,13,12,14)
                face('lamp',29.72 if name=='hoof' else 24.61,s*7,-3,2,8,4)
        elif name=='body':
            if low:
                face('metal',27,0,-35,5,19,25)
                face('lamp',30,0,-39,2,12,3)
                box('silk',-40,0,16,35,30,23)
            else:
                for s in sides:
                    # Three chevron stamps follow each fender.
                    for d in [0.,4.,8.]:
                        wrap('edge',37.89,1.54,s,[(9+d,-11+d),(12+d,-8+d),(16+d,-9+d),(12+d,-12+d)],'Turnpike inlay',.98,.18)
                    fastener((32.01,25.22,6.37),s,1.92,'gold')
                    cable('lamp',s,[(7,33,13),(-8,30,18),(-19,28,14)],1.1,n=5)
                    for x in (-52,-44,-36):
                        side('shell',x,s*19.6,17,4.1,4,13.7,1,'Pannier buckle')
                        side('gold',x,s*21.87,18,4.3,1.5,4.32,.61,'Clasp')
                # Brass route seal on the luggage spindle.
                hub('shell',(-49,0,24),7,8,12,Z,'Lock')
                hub('gold',(-49,0,28),5.8,3,12,Z,'Pass')
                box('ink',-49,0,30,2.1,7,.9)
        elif name=='head':
            if low:
                for s in sides:hub('gold',(-20,s*26,0),9,9,5,Y)
            else:
                for s in sides:
                    strapline=[(-36,8,16),(-32,15,21),(-13,13,21),(-9,12,16)]
                    cable('metal',s,strapline,1.56,n=6)
                    for a in [3.,9.]:
                        wrap('silk',10.13,1.21,s,[(6+a,18.1),(9+a,18.7),(10+a,16.52),(8+a,15.97)],'Hatch',.97,.39)
        elif name.startswith('horn') and low:
            s=-1 if name.endswith('_l') else 1
            beam('light',(32,s*18,20),(32,s*18,39),5,1,5)
    elif i==1:
        if name=='head':
            if low:
                for s in sides:
                    wrap('main',2.57,5.3,s,[(10,10),(16,18),(29,7),(20,-8)],'Quartz',.92,.19)
                    beam('metal',(-22,s*18,11),(-27,s*37,28),2.12,.7,n=4)
            else:
                for s in sides:
                    # Deep violet sockets at the root of the two aerials.
                    hub('gold',(-22,s*19,11),3.55,8.2,8,Y,'Feeler mount')
                    hub('ink',(-22,s*22,11),2.57,7.1,8,Y,'Gasket')
                    for t in (.4,.78):
                        beam('gold',(-22-5*t,s*(18+19*t),11+17*t),(-22.5-5*t,s*(20+19*t),13+17*t),2.19,1.82,6)
                    wrap('edge',6,2.31,s,[(15,11),(18,15),(25,8),(18,9)],'Reflection',.87,.19)
                    wrap('dark',5.51,1.33,s,[(22,1),(28,6),(27,1),(21,-4)],'Intake',.9,.19)
                    hub('shell',(-30,s*12,0),11,9,7)
                    hub('edge',(-34,s*12,0),7.6,4,7)
                    hub('ink',(-36.2,s*12,0),5,2.8,7)
        if name=='body':
            for s in sides:
                if low:wrap('main',23,5,s,[(1,-52),(11,-33),(5.82,-16),(1,-18)],'Envelope',.87,.23)
                else:
                    wrap('metal',22.6,3.11,s,[(3,-42),(17,-17),(18,-20),(8,-37)],'Carry strap',.92,.29)
                    for k in range(4):hub('edge',(-22,s*10,6-k*8),3.4,4,5)
                    cable('metal',s,[(-7,17,-4),(-12,16,-26),(-18,12,-48),(-14,6,-62)],2.22)
                    beam('light',(-14,s*6,-62),(-8,s*3,-74),3.17,.88,6)
        if name.startswith('wing'):
            for s in sides:
                if low:
                    band('metal',s*4,4.66,[(23,1),(46,.6),(53,-13),(25,-6)],'Split vane')
                    band('cue',s*6,2,[(2,-2),(10,-1),(39,1),(18,-7)],'Channel')
                    band('gold',s*5,3,[(1,4),(25,17),(51,3),(28,5)],'Edge')
                else:
                    # Playable stamps from earlier route stops along the fold.
                    for k in range(3):
                        side('shell',27+k*7,s*6.05,9-k*1.98,2.31,1.11,2.76,.4,'Nicks')
                    for k in range(3):
                        side('gold',33+k*6,s*6.21,-4.11,2.81,1.1,4.21,.54,'Gilded tabs')
                    fastener((11.4,10,11),s,1.35,'light',1)
            if low:hub('cue',(48,0,0),4,5,6)
        if low and name.startswith(('flap','vane','skirt')):
            L=47 if name.startswith('vane') else 65
            for s in sides:band('silk',s*2.7,1.56,[(4,0),(22,6),(L-3,0),(16,-6)],'Rachis')
        if name.startswith('shoulder'):
            for s in sides:
                if low:
                    band('light',s*5,4,[(3,1),(8,13),(34,10),(9,5)],'Fold')
                else:
                    band('gold',s*5.1,1.7,[(5,12),(12,19),(18,19),(14,12)],'Collar')
                    for k in range(4):side('metal',9+k*5,s*5.13,-8+.92*k,2.32,2,6,.74,'Comb')
            if low:
                hub('dark',(40,0,0),9,15,6,Y)
                hub('lamp',(40,0,0),4,17,6,Y)
        if name=='reel':
            if low:hub('light',(4,0,0),12.4,2.18,7)
            if low:hub('gold',(6.21,0,0),5.1,2.1,5)
            else:
                for k in range(3):
                    a=tau*(k/3+.134)
                    hub('dark',(9.4,10*cos(a),10*sin(a)),1.57,2.13,6)
                    hub('lamp',(10.42,10*cos(a),10*sin(a)),1.07,1.13,6)
    if i==2:
        if name=='head' and low:
            for s in sides:box('main',-19,s*20,0,34,12,34)
        elif name=='body':
            for s in sides:
                if low:
                    face('ink',34,s*27,10,9,12,15)
                    face('light',39,s*27,10,2.56,8,6)
                    wrap('gold',34,10,s,[(2,-21),(36,-2),(36,10),(1,-12)],'Stripe',.88,.15)
                else:
                    # Riveted bolsters and removable bolt-on filter grilles.
                    face('metal',31,s*24,27,11,17,6.2,1.4)
                    for j in range(4):
                        face('ink',37,s*(18+j*4.1),27,2.32,1.76,3.9,.53)
                    cable('metal',s,[(-23,28,-25),(-18,42,-22),(4,41,-20),(14,37,-16)],2.82,7)
                    fastener((40.12,27,21),s,1.91,'gold')
                    wrap('edge',34,4.27,s,[(10,-20),(23,-12),(26,-14),(17,-20)],'Bead',.86,.12)
        elif name=='vault' and low:
            hub('ink',(12,0,0),16.4,3.15,6)
            for j in range(7):
                a=tau*j/6;r=9.73 if j<6 else 0
                hub('lamp',(15,r*cos(a),r*sin(a)),3.1,3.4,6)
        elif name=='muzzle' and low:
            hub('ink',(32,0,0),13.7,3.19,6)
            rim('light',(34,0,0),14,2.43,1,6)
        elif name=='turret':
            if low:
                for s in sides:hub('light',(0,s*18,0),11,6,6,Y)
            else:
                for s in sides:
                    # Barrel lock. High contrast diamonds on the outboard endplates.
                    hub('shell',(0,s*20.92,0),8,2.3,6,Y)
                    band('gold',s*22,1.21,[(0,-7),(6.1,0),(0,7),(-6.1,0)],'Transit lock')
                    band('silk',s*22.66,1.02,[(0,-4),(3.4,0),(0,4),(-3.4,0)],'Latch')
                    for j in range(4):fastener((14*cos(tau*j/4),19.23,14*sin(tau*j/4)),s,1.51,'gold',1)
                    cable('metal',s,[(-15,6,11),(-8,11,22),(14,11,22),(25,10,14)],1.76,n=6)
        elif name=='sled':
            if low:
                face('dark',48,0,-14,5,38,11)
                for s in sides:
                    face('lamp',49,s*31,9,5,14,6)
            else:
                for s in sides:
                    for j in range(3):
                        side('edge',11-j*13,s*45,8,8.43,4.2,6.27,1.13,'Cargo stamp')
                        side('ink',11-j*13,s*47.14,8,4.71,2.31,4.77,.84,'Fitting')

def build():
    global low
    models.clear()
    for i,row in enumerate(joints):
        for low in [False,True]:
            for j,name in enumerate(row):
                n=asset(i,name,low)
                if n in models:continue
                part(n)
                if j==0:body(i)
                elif j==1:head(i)
                elif j==2:herald(i)
                else:(ram,kite,cask)[i](name)
                livery(i,name)
    low=False
def emit():
    OUT.mkdir(parents=True,exist_ok=True)
    items=[];indices=[];ntri=[]
    for i,row in enumerate(joints):
        lods=[]
        for far in [False,True]:
            ids=[];total=0
            for j,name in enumerate(row):
                n=asset(i,name,far)
                if n not in items:
                    items.append(n)
                    def fixed(x):
                        return f'{x:.3f}'.rstrip('0').rstrip('.') if abs(x)>=.0005 else '0'
                    def rgb(m):return ' '.join(str(v) for v in bytes.fromhex(colors(i)[m]))
                    text=''.join(rgb(m)+' '+' '.join(map(fixed,a+b+c))+'\n'for m,a,b,c in tris(models[n]))
                    (OUT/(n+'.tri')).write_bytes(text.encode('ascii'))
                    ntri.append(text.count('\n'))
                idx=items.index(n)
                ids.append(idx);total+=ntri[idx]
                assert ('cue' in {v[1] for v in models[n]})==(name=='lens' or name.startswith(('horn_','wing_','muzzle'))),n
            print(names[i],'far' if far else 'near',total,'triangles',len(row)+3,'sections')
            lods.append(ids)
        indices.append(lods)
    lines=['// Generated by CaravanGuard.py','static constexpr FEntry Manifest[] = {']
    for k,f in zip(items,ntri):lines.append('    {TEXT("'+k+'"),'+str(f)+'},')
    lines.extend(['};','static constexpr int32 Rows[3][2][Capacity] = {'])
    for row in indices:
        lines+=['    {'+','.join('{'+','.join(map(str,k))+'}'for k in row)+'},']
    lines+=['};']
    (SRC/'CaravanParts.inl').write_bytes(('\n'.join(lines)+'\n').encode())
    print(len(items),'meshes written')
if __name__=='__main__':build();emit()
