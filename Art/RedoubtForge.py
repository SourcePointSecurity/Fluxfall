"""Authored hard surface models for Redoubt. Centimetres, +X forward, +Z up."""
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians
import sys
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content/Models'
CAST=('Beacon','Turret','Arc snare','Decoy','Console','Cache')
LAYOUT=["plant rotor governor seed leaf leaf leaf dial","pad pintle mount carriage bore drum drum rail rail finder","pad tower flux prism fork fork cage horn horn horn","pad spool ruff mask fan fan halo vane vane","station compass guide switch switch","case hood catch catch tray prize"]
KEYS=[['watchrig_'+n for n in row.split()]for row in LAYOUT]
# Shared hard-surface palette. First eight samples are physical swatches.
PALETTE=dict(zip(
    'ink dark main edge silk gold metal light lamp pulse'.split(),
    '071421 123049 26716f 79bebe b24832 fac064 b46a3c e9efde fff0ff ff355c'.split()))
TRIM=[(.09,.95,.68),(1,.59,.10),(.05,.64,.99),(.65,.30,1),(.17,.96,.76),(1,.61,.18)]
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
def leaf(m,start,end,bow,w,d,ax=Y,vein='gold',mark=None,turn=0,title='Foil'):
    # A double skin meeting at a pointed spine. The curled asymmetric tip,
    # hollow of the leaf and metal vein all use one quadratic centreline.
    path=[];veins=[];rings=[]
    along=unit(sub(end,start))
    h=unit(cross(along,ax))
    wide=unit(cross(h,along))
    for t,s in zip((0,.24,.53,.78,1),(.21,.86,1,.64,.044)):
        center=add(add(mul(start,1-t),mul(end,t)),mul(bow,t*(1-t)*4))
        a=t*turn
        z=add(mul(h,cos(a)),mul(wide,sin(a)))
        y=add(mul(wide,cos(a)),mul(h,-sin(a)))
        def at(u,v):return add(center,add(mul(z,d*v*(.12+.88*s)),mul(y,w*s*u)))
        rings.append([at(u,v)for u,v in ((-1,.16),(-.68,.52),(0,1),(.78,.38),(1,.03),(.25,-.48),(-.4,-.39))])
        path.append(center);veins.append(at(0,.91))
    loft(title,m,rings)
    if vein:pipe(vein,veins,[.8*d,.48*d,.35*d,.21*d,.09*d],5,'Midrib')
    if mark:
        orb(mark,veins[2],(d*.68,d*.75,d*.73),7,4,'Freckle')
def ribbed(m,a,b,r,n=3):
    for j in range(n):
        t=.23+.54*(j/max(n-1,1))
        p=add(a,mul(sub(b,a),t))
        hub(m,p,r,.36*r,8,unit(sub(b,a)),'Spline')


def bolts(x,r,n,s,phase=0,z=0):
    for j in range(n):
        a=tau*j/n+phase
        gland(x,r*cos(a),z+r*sin(a),s,'gold')
def pads(x,y,z,s):
    for d in sides:
        beam('metal',(x,y+d*s*.56,z-s*.74),(x,y+d*s*.56,z+s*.74),.113*s,n=7)

def piece(base):
    part('watchrig_'+base)
def rail(material,r,z,w,h,n=24,a=0,b=tau,label='Trim'):
    rim(material,(0,0,z),r,w,h,n,2,(a,b),label)
def bolt(m,x,y,z,r,n=7):
    hub(m,(x,y,z),r,r*.7,n,Z)
    hub('ink',(x,y,z+.37*r),r*.55,r*.26,6,Z)
def arcwire(m,r,z,a,b,d,n=10,label='Copper run'):
    pipe(m,[polar(r,a+(b-a)*j/n,z)for j in range(n+1)],d,6,label)
def shield(m,x,w,z,t,h,l,label='Armor'):
    plate(m,x,t,[(-w*.5,z+h*.25),(-w*.37,z+h*.5),(w*.37,z+h*.5),(w*.5,z+h*.25),(w*.46,z-h*.22),(0,z-h*.5),(-w*.46,z-h*.22)],label,l)
def dotbar(x,y,z,w,m='pulse',n=3):
    face('ink',x,y,z,2.1,w,6,1.3,'Recess')
    for i in range(n):
        face(m,x+1.03,y+w*.8*((i+.5)/n-.5),z,1.37,.62*w/n,3.6,.65,'Witness')
def strut(a,b,r=4.2,m='metal',p='gold'):
    beam('ink',a,b,r*1.14,n=9,label='Shaft')
    d=sub(b,a);axis=unit(d)
    b0=add(a,mul(d,.36));b1=add(a,mul(d,.92))
    beam(m,b0,b1,1.36*r,n=10,label='Sleeve')
    for t in (.12,.35,.79,.90):
        hub(p,add(a,mul(d,t)),r*1.5,r*.52,9,axis,'Ferrule')
def belt(m,n,r,z,span,ht,width,phase=0):
    for j in range(n):
        sector(tau*j/n+phase)
        crown(m,r,0,z,width,span,ht,min(width,span)*.24,'Tile')
    sector()
def arrow(m,x,y,z,w,h,d):
    for s in sides:
        plate(m,x,d,[(y,z+h*.3),(y+s*w*.49,z-h*.21),(y+s*w*.49,z-h*.52),(y,z-h*.04)],'Chevron')
def dial(m,x,y,z,r,minor='gold'):
    oculus('ink',(x,y,z),[(-r*.42,r*.86),(0,r),(r*.18,r*.91)],14)
    rim(minor,(x+r*.19,y,z),.92*r,.19*r,.20*r,16)
    lens(m,(x+.28*r,y,z),.68*r,.45*r,10)
def engine():
    piece('plant')
    # Basalt foundation with separate electrical trenches and low service bays.
    column('ink',[(0,136),(3,149),(14,147),(23,126),(26,98)],28)
    rail('metal',147,10,11,7,32)
    rail('main',143,17,22,9,24)
    rail('edge',144,21,17,2.6,24)
    column('dark',[(18,118),(29,111),(37,76)],28)
    rail('gold',121,26,6,5.8,28)
    rail('ink',98,32,14,9,24)
    rail('metal',92,35,8,4,28)
    rail('pulse',109,30,6,3,28)
    column('ink',[(28,75),(44,65),(50,37)],20)
    rail('light',66,45,9,9,24)
    rail('gold',67,51,8,4,24)
    hub('dark',(0,0,48),42,19,16,Z)
    rail('pulse',39,57,5,6,20)
    hub('main',(0,0,55),28,11,12,Z)
    hub('pulse',(0,0,62),17,5,12,Z,'Field plate')
    for j in range(6):
        a=tau*j/6+pi/6
        sector(a)
        side('ink',120,0,22,58,60,42,11,'Dock shoe')
        spine('light',[(93,22,22,41,4,5),(119,29,22,58,6,7),(146,22,12,34,4,5)],'Ceramic prow')
        face('metal',147,0,21,8,43,23,6)
        dotbar(151,0,23,32)
        for s in sides:
            beam('gold',(95,16*s,41),(120,17*s,58),2.1,n=6)
            beam('metal',(120,17*s,58),(145,17*s,35),2.5,n=7)
            bolt('dark',118,18*s,58,4.6)
        for t in range(3):
            side('dark',132+t*4,0,46-t*3.5,4,19,6,1.8,'Heat slots')
        if j%2==0:
            # Narrow magnetic paths. Mid-height is deliberately open for targets.
            pipe('pulse',[(89,0,29),(87,0,72),(91,0,201),(108,0,227)],2.15,6,'Arc leader')
            for s in sides:
                pipe('lamp',[(90,5*s,29),(88,6*s,72),(94,s*6,197),(108,s*4,226)],.88,5,'Tracer')
    sector()
    belt('gold',24,128,22,4,4,10)
    # Deep outer collar, underside slips over three thin light filaments.
    piece('rotor')
    rail('dark',118,-1,26,27,36)
    rail('ink',125,-4,10,9,36)
    rail('gold',123,9,12,6,36)
    rail('metal',122,-12,12,7,36)
    rail('pulse',102,-13,8,6,28)
    rail('light',98,7,7,15,32)
    for j in range(9):
        a=tau*(j+.5)/9
        sector(a)
        crown('main',116,0,5,20,54,23,6)
        face('gold',126,0,7,6,39,8,3)
        dotbar(129,0,5,28,'lamp',2)
        if j%3==0:
            side('metal',104,0,4,28,31,36,5)
            hub('ink',(104,0,17),14,37,12,Y)
        sector()
        arcwire('lamp',87,3,a-.19,a+.19,2.2,6)
        arcwire('metal',100,-18,a-.20,a+.20,4,6)
    # Loop trims have deep connecting bosses straddling their ends.
    for j in range(9):
        a=tau*(j+.5)/9
        sector(a)
        for s in sides:
            beam('metal',(85,17*s,3),(103,20*s,3),4,n=7)
    sector()
    piece('governor')
    rail('dark',68,0,11,12,24)
    rail('gold',69,4,7,6)
    rail('gold',69,-4,7,6)
    rail('lamp',70,0,4,4)
    for j in range(6):
        sector(tau*j/6)
        face('dark',62,0,0,15,28,27,5)
        shield('light',70,23,2,7,26,.85)
        arrow('main',74,0,1,16,14,3)
        beam('metal',(62,0,9),(46,0,58),3,n=8)
        beam('gold',(62,0,15),(53,0,44),4,n=7)
        side('metal',46,0,58,11,14,13,4)
    sector()
    rail('gold',51,59,10,6)
    rail('dark',45,63,11,8)
    rail('lamp',39,68,4,4)
    piece('seed')
    column('pulse',[(-73,3),(-34,35),(-14,43),(29,45),(61,21),(78,4)],8,pi/8,'Generator plasma')
    for j in range(8):
        a=(j+.5)*tau/8;sector(a)
        pipe('gold',[(2,0,-72),(35,0,-34),(43,0,-14),(45,0,29),(21,0,61),(4,0,77)],2.6,6,'Cage')
        if j%2==0:
            shield('ink',44,14,6,6,46,.71)
            shield('light',48,10,6,4,32,.69)
    sector()
    hub('dark',(0,0,-52),22,8,12,Z)
    hub('gold',(0,0,-49),25,5,12,Z)
    hub('dark',(0,0,54),28,8,12,Z)
    hub('gold',(0,0,60),26,6,12,Z)
    piece('leaf')
    # A split tuning fork curls over each hinged support.
    hub('metal',O,15,48,12,Y)
    for s in sides:
        hub('ink',(0,s*24,0),13,7,12,Y)
        hub('gold',(0,s*28,0),8,5,8,Y)
        leaf('main',(0,s*11,6),(-6,s*16,137),(27,14*s,8),15.5,12,Y,'gold',title='Petal')
        leaf('light',(8,s*14,4),(12,s*24,117),(22,10*s,9),14,8,Y,'metal',title='Veneer')
        pipe('lamp',[(12,14*s,9),(31,25*s,37),(34,29*s,68),(28,30*s,96),(15,24*s,111)],[3,4,4,3,2],6,'Beacon')
    pipe('gold',[(3,0,0),(16,0,22),(25,0,53),(8,0,108),(0,0,123)],[7,7,5,5,4],7)
    bolt('dark',-2,0,123,8)
    hub('lamp',(-2,0,128),6,7,10,Z)
    piece('dial')
    rail('ink',84,0,11,9,36)
    rail('gold',82,5,7,5,36)
    for t in range(12):
        sector(tau*t/12)
        crown('pulse' if t in (0,1,11)else 'main',78,0,9,14,9,5,3)
    sector()
    crown('metal',78,0,12,34,18,7,6)
    crown('pulse',86,0,15,14,12,4,4)

def pad():
    piece('pad')
    # The unoccupied shell remains short enough to read as a purchase site.
    column('ink',[(0,65),(3,71),(11,71),(17,61)],16,pi/16,'Foot')
    rail('metal',71,6,8,5,24)
    rail('edge',69,11,7,3,24)
    column('dark',[(13,59),(19,53),(20,39)],16)
    hub('gold',(0,0,20),28,4,14,Z)
    hub('ink',(0,0,22),24,4,14,Z)
    rail('pulse',49,19.7,6,5,24)
    rail('pulse',20,24,4,3,16)
    for j in range(3):
        sector(j*tau/3)
        crown('light',56,0,15,22,33,13,6)
        crown('metal',56,0,21,17,24,6,4)
        crown('pulse',56,0,24,9,17,3,3)
        face('gold',68,0,13,8,21,14,3)
        for s in sides:bolt('ink',48,s*13,21,3)
        beam('gold',(6,0,26),(16,0,25),2,n=6)
    sector()
    hub('pulse',(0,0,25),8,3,8,Z)
def cannon():
    piece('pintle')
    column('dark',[(15,48),(24,48),(32,37),(60,29),(71,31)],12,pi/12,'Plinth')
    rail('gold',48,24,12,4,16)
    rail('metal',37,54,14,7,18)
    rail('ink',37,64,14,11,18)
    rail('pulse',38,63,4,4,18)
    for j in range(3):
        sector(tau*(j+.5)/3)
        side('metal',38,0,37,26,28,36,8,'Stanchion')
        side('light',45,0,38,18,32,28,7,'Ceramic')
        face('dark',54,0,38,4,22,17,4)
        dotbar(56,0,39,16)
        for s in sides:
            strut((54,19*s,14),(25,19*s,58),2.9)
    sector()
    piece('mount')
    column('ink',[(-7,32),(-1,41),(6,40),(9,30)],18)
    rail('main',41,5,10,5,20)
    rail('gold',42,2,6,2.4,20)
    for s in sides:
        side('dark',-13,14.7*s,30,33,7.8,62,8,'Trunnion')
        side('metal',-10,15*s,33,32,5.6,58,7,'Backing')
        hub('gold',(0,s*15,63),15,6,14,Y)
        side('ink',2,9*s,15,17,12,25,4)
        pipe('metal',[(-24,s*13,8),(-34,s*13,16),(-31,s*13,30),(-13,s*13,39)],3.7,6)
    for j in range(4):
        sector(tau*j/4)
        crown('light',34,0,4,13,18,9,3)
    sector()
    piece('carriage')
    spine('dark',[(-43,10,-10,9,3,3),(-30,18,-16,17,5,5),(13,18,-14,17,6,6),(26,11,-8,10,2,3)],'Breech')
    hub('ink',O,14,47,14,Y)
    for s in sides:
        hub('gold',(0,23*s,0),12,4,14,Y)
        hub('main',(0,25*s,0),9,2,12,Y)
        side('light',-21,15*s,3,26,9,25,5)
        for j in range(3):
            side('ink',-29+6*j,20*s,2,4,4,14,1.4,'Cooling')
        side('metal',8,s*14,9,22,9.8,9,3)
        pipe('metal',[(-39,s*8,3),(-35,s*13,14),(-24,s*14,17),(-13,s*9,16)],2,n=6)
    crown('gold',-7,0,17,47,22,4,4)
    crown('ink',-13,0,20,28,17,4,3)
    crown('pulse',-9,0,22,14,7,3,3)
    for s in sides:
        # Double pistons connect the outward-sliding rank-three induction rails.
        hub('gold',(21,15.5*s,2),5.5,12,10,Y,'Side anchor')
        hub('dark',(21,18.5*s,2),4.6,7,10,Y,'Collar')
        for n in range(4):
            hub('gold',(-30+n*8,s*20.2,11),1.8,3.4,6,Y,'Hex')
        face('light',16,13*s,7,7,11,9,2,'Cheek')
    hub('metal',(19,0,1),16,12,12)
    rim('gold',(24,0,1),16,3,6,16)
    rim('pulse',(26,0,1),13,3,4,12)
    hub('metal',(-42,0,0),10,8,12)
    hub('pulse',(-46,0,0),6,2,10)
    piece('bore')
    oculus('ink',O,[(9,10),(26,10),(33,8),(51,7),(55,10)],12,'Sleeve')
    for q in range(4):hub('metal' if q%2 else 'gold',(28+5*q,0,0),11-.42*q,3,12)
    rim('gold',(53,0,0),14,7,7,14)
    rim('dark',(60,0,0),13,7,13,14)
    rim('light',(64.55,0,0),13.5,5,6,14)
    rim('lamp',(67.4,0,0),9,2,1.2,14)
    hub('pulse',(60,0,0),6.5,3,14)
    for q in range(6):
        a=q*tau/6
        radial('metal',55,13,a,0,15,4,5,'Brake')
        radial('ink',61,14.5,a,0,6,3,4,'Gas port')
    piece('drum')
    hub('dark',O,17,19,16,Y,'Feed')
    for s in sides:
        hub('metal',(0,9*s,0),18,3,16,Y)
        hub('light',(0,12*s,0),15,5,12,Y)
        hub('ink',(0,15*s,0),11,2,12,Y)
        hub('lamp',(0,16*s,0),6,1.5,10,Y)
    for q in range(10):
        t=tau*q/10
        hub('gold',(17*cos(t),0,17*sin(t)),3.7,15,7,Y)
        for s in sides:
            hub('dark',(12*cos(t),s*14,12*sin(t)),1.5,3,5,Y)
    piece('rail')
    spine('metal',[(-5,4,-6,6,2,2),(16,7,-10,7,3,4),(37,4,-8,6,2,2),(48,3,-3,5,1,1)],'Rail')
    crown('light',20,0,5,33,12,6,3)
    for s in sides:
        side('ink',21,s*6,0,29,3,10,3)
        side('pulse',21,s*7,0,20,2,4,1.5)
    hub('gold',(43,0,0),7,5,10)
    hub('ink',(47,0,0),6,6,10)
    lens('pulse',(51,0,0),4,3,8)
    for s in sides:
        hub('gold',(0,2*s,0),4.9,9,8,Y)
        hub('metal',(0,6*s,0),3.1,5.9,8,Y)
    for _,_,verts,_ in models['watchrig_rail']:
        verts[:]=[(x*.81,y,z) for x,y,z in verts]
    piece('finder')
    crown('dark',0,0,-3,13,12,15,3)
    face('light',0,0,5,23,18,13,3)
    dial('lamp',12,0,6,6)
    for s in sides:
        side('metal',-7,s*6.2,7,16,4.5,15,3)
        side('ink',-7,s*8.1,7,8,1.6,7,3)
def coil():
    piece('tower')
    column('dark',[(15,37),(20,43),(29,37),(53,23),(68,23)],14)
    for z,r in ((21,45),(30,39),(61,27)):rail('gold',r,z,9,5,16)
    rail('pulse',36,36,7,4,18)
    for q in range(3):
        sector(tau*q/3)
        pipe('metal',[(21,0,58),(35,0,49),(40,0,37),(51,0,26)],6.3,7,'Coil feed')
        side('main',39,0,34,22,22,23,7)
        dial('pulse',50,0,35,7)
    sector()
    hub('gold',O[:2]+(66,),17,21,12,Z)
    piece('flux')
    column('ink',[(-4,28),(3,32),(12,19)],12)
    rail('lamp',31,4,7,5)
    rail('gold',33,1,8,3)
    side('dark',0,0,4,23,89,18,5,'Horseshoe')
    for s in sides:
        hub('metal',(0,39*s,0),15,29,14)
        hub('light',(13,39*s,0),12,6,12)
        dial('lamp',16,39*s,0,8)
    for j in range(3):rail('edge',19-2*j,12+5*j,5,3,16)
    beam('metal',(0,0,2),(0,0,26),16,13,12)
    piece('prism')
    column('dark',[(-21,5),(-3,20),(8,17),(20,4)],8)
    column('pulse',[(-17,10),(0,22),(14,11),(29,2)],8,pi/8,'Arc emitter')
    for j in range(4):
        sector(tau*j/4)
        pipe('gold',[(4,0,-20),(22,0,0),(12,0,15),(4,0,27)],2.6,6)
    sector()
    rail('metal',23,-1,5,5,16)
    piece('fork')
    hub('dark',O,12,23,10,Y)
    spine('light',[(-16,6,12,68,2,3),(1,9,0,82,4,6),(12,10,9,70,4,5)],'Field tine')
    pipe('metal',[(4,0,0),(20,0,21),(20,0,41),(6,0,62)],5,7)
    for j in range(4):
        z=19+10*j
        column('main' if j%2 else 'gold',[(z-3,16),(z+1,19),(z+5,16)],10)
    column('ink',[(55,12),(61,14),(72,9)],10)
    rail('pulse',15,61,4,4,12)
    column('gold',[(69,9),(78,12),(86,8)],10)
    orb('pulse',(0,0,84),(9,9,9),10,6)
    piece('cage')
    rail('dark',65,0,8,9,24)
    rail('gold',66,4,6,3)
    rail('pulse',66,-2,6,4)
    for j in range(6):
        sector(tau*j/6)
        shield('light',64,24,0,9,23,.76)
        shield('main',69,15,0,3,15,.75)
        bolt('gold',63,0,10,4)
    sector()
    piece('horn')
    leaf('main',(-4,0,0),(-4,0,43),(17,0,4),14,9,Y,'gold',title='Floating pole')
    orb('lamp',(0,0,7),(8,10,10),9,4)
    pipe('lamp',[(-6,0,5),(1,0,16),(2,0,29),(-6,0,41)],2.6,6)
    for s in sides:
        leaf('light',(0,4*s,8),(-5,15*s,38),(12,2*s,5),5,4,Y,None)

def decoy():
    piece('spool')
    column('dark',[(14,37),(28,43),(46,22),(50,22)],14)
    rail('gold',43,26,8,6,16)
    rail('light',37,36,10,6,16)
    rail('pulse',43,30,9,5,18)
    for j in range(4):
        sector(j*tau/4)
        face('metal',38,0,32,12,26,24,6)
        shield('ink',44,24,32,4,22,.85)
        arrow('pulse',47,0,32,19,17,2)
        pipe('lamp',[(19,0,42),(12,0,62),(17,0,91)],1.1,5)
    sector()
    column('metal',[(42,15),(51,21),(57,16)],14)
    rail('main',23,50,8,6)
    rail('lamp',21,56,8,4)
    piece('ruff')
    column('ink',[(-39,8),(-29,21),(-21,23),(10,25),(22,17)],16)
    rail('gold',23,-26,7,5,16)
    rail('pulse',24,-22,7,5,16)
    rail('metal',27,10,9,7,16)
    for j in range(6):
        sector(tau*j/6)
        shield('light',21,24,-3,10,39,.85)
        shield('main',26,14,-3,4,26,.88)
        hub('ink',(17,0,14),11,19,10)
    sector()
    hub('gold',(0,0,18),20,13,12,Z)
    dial('pulse',28,0,1,9)
    piece('mask')
    # An owlish player's lure, with porcelain eyelids and a split beak.
    spine('dark',[(-19,10,-11,7,3,3),(-7,25,-14,16,6,6),(10,26,-18,14,6,6),(19,11,-12,9,3,3)],'Mask')
    shield('light',12,17,0,7,22,.88)
    for s in sides:
        hub('metal',(1,24*s,1),11,8,10,Y)
        hub('gold',(1,28*s,1),8,5,10,Y)
        leaf('light',(-3,s*12,-6),(9,s*29,21),(-2,4*s,1),11,8,X,'gold',title='Ear')
        orb('light',(9,s*15,-.8),(12,15,14),10,6)
        hub('gold',(18,13*s,2),12,8,12)
        lens('ink',(21,13*s,2),11,7,14)
        lens('pulse',(24,13*s,2),8,7,12)
        hub('ink',(28,12*s,2),4.7,3,12)
        hub('lamp',(30,13*s,4),2,2,8)
        pipe('metal',[(18,2*s,6),(21,s*10,11),(18,s*24,15),(12,s*30,13)],2.6,7)
    spine('gold',[(11,6,-7,5,2,2),(23,7,-10,5,2,2),(32,3,-9,-1,1,1),(32.7,1.7,-12,-8,1,1)],'Beak')
    shield('main',16,11,11,7,12,.73)
    piece('fan')
    hub('metal',O,9,22,10,Y)
    for s in sides:
        hub('gold',(0,10*s,0),6.5,5,10,Y)
    side('main',11,0,1,27,19,16,5)
    for j in range(3):
        end=(41-j*5,0,11-j*13)
        leaf(('light','metal','main')[j],(7,0,2-j*3),end,(0,0,4-j),8,6,Y,'gold',title='Flight feather')
    pipe('pulse',[(5,0,5),(18,0,11),(34,0,13)],2.4,6)
    piece('halo')
    rim('gold',O,46,5,8,24)
    rim('dark',O,42,5,9,24)
    for j in range(8):
        a=j*tau/8
        rim('pulse',(4,0,0),45,6,4,3,0,(a,a+.52))
        radial('metal',0,46,a,0,11,10,8)
        radial('light',5,47.7,a,0,7,12,6)
    hub('metal',O,14,28,12)
    hub('gold',(10,0,0),7,10,10)
    for j in range(4):
        radial('main',0,22,j*tau/4,0,7,41,5.35)
    piece('vane')
    leaf('metal',O,(34,0,1),(3,0,7),10,7,Y,'gold',title='Plume')
    leaf('light',(4,0,3),(30,0,10),(1,0,10),8,6,Y,'main',title='Down')
    pipe('lamp',[(1,0,-1),(19,0,1),(34,0,1)],2,6)
def station():
    piece('station')
    column('ink',[(0,43),(4,52),(11,51),(18,37),(24,30)],12,pi/12)
    rail('gold',52,7,9,5,14)
    rail('pulse',48,13,5,4,14)
    side('dark',-8,0,52,48,50,76,11,'Terminal')
    face('metal',16,0,50,11,41,61,9)
    face('ink',21,0,49,6,32,47,8)
    shield('edge',25,23,50,6,29,.84)
    for j in range(2):arrow('ink',29,0,46+j*7,16,11,2)
    for s in sides:
        strut((-21,s*36,12),(-21,s*31,88),5,'metal')
        side('light',-6,24*s,52,37,9,66,8)
        for j in range(4):
            side('dark',-6,s*29,33+6*j,26,4,4,1)
        side('main',-12,27*s,66,23,12,23,5)
    crown('main',0,0,82,76,91,19,15,'Service desk')
    crown('gold',0,0,90,77,92,4,14)
    crown('ink',0,0,93,71,88,6,15)
    face('metal',38,0,86,5,59,16,4)
    dotbar(41,0,86,43,'pulse',5)
    for s in sides:
        crown('metal',0,36*s,96,36,13,6,3)
        for j in range(3):
            crown('lamp' if j==0 else 'ink',j*9-9,s*36,99,6,7,3,1.4,'Button')
        bolt('gold',-21,s*26,96,3.5)
    # Physical goods symbols embossed on the back of the desk.
    face('ink',-28,0,111,18,65,44,6)
    face('metal',-18,0,111,5,57,35,6)
    face('dark',-15,0,111,3,53,29,5)
    for s in sides:
        dotbar(-13,s*16,121,16,'lamp',2)
        face('gold',-12,s*24,110,4,2,21)
    for i in range(-2,3):
        face('main',-12,i*6,111,5,4,13+8*(i%2),1.6)
    piece('compass')
    rail('ink',25,-3,8,8,24)
    rail('metal',24,0,6,6,24)
    rail('pulse',19,1.4,4,4,24)
    for j in range(12):
        sector(j*tau/12)
        crown('light',21,0,4,7,3.5,4,1.2)
    sector()
    piece('guide')
    column('pulse',[(-10,2),(0,10),(12,2)],6)
    for j in range(3):
        sector(j*tau/3)
        pipe('gold',[(0,0,-13),(13,0,0),(0,0,15)],1.8,6)
    sector()
    piece('switch')
    crown('metal',0,0,-5,9,14,16,3)
    crown('gold',0,0,2,13,20,9,3)
    crown('ink',0,0,6,11,17,6,3)
    crown('lamp',0,0,9,6,14,3,1.4)
def chest():
    piece('case')
    def frame(m,z,w,d,h,r,iw=52,id=77):
        outside,inside=octo(0,0,w,d,r),octo(0,0,iw,id,5)
        loft('Rim',m,[[(x,y,z0)for (x,y),z0 in ((a,z-h/2),(a,z+h/2),(b,z+h/2),(b,z-h/2))]for a,b in zip(outside,inside)],True)
    crown('ink',0,0,4,64,104,8,9)
    frame('ink',10,64,104,9,9,54,78)
    frame('main',28,66,101,36,11)
    frame('gold',13,69,105,7,13,55,80)
    frame('dark',30,65,103,22,10,56,83)
    frame('metal',44,67,102,10,9,53,80)
    frame('gold',48,69,105,5,10.5,51,76)
    for s in sides:
        side('ink',1,s*52,30,47,8,33,7)
        side('light',-2,s*56,28,33,6,23,5)
        for j in range(3):
            side('main',-11+9*j,s*59,29,5,4,17,2)
        for z in (15,42):
            pipe('metal',[(16,42*s,z),(35,38*s,z),(35,20*s,z),(25,13*s,z)],3,7)
        hub('dark',(-30,28*s,49),7,24,12,Y)
        hub('gold',(-30,40*s,49),5,4,12,Y)
    shield('light',35,33,31,7,34,.83)
    shield('ink',39,23,31,4,27,.83)
    dial('pulse',42,0,31,8)
    for s in sides: hub('ink',(1.8,29*s,22),6,33,10,Z,'Post')
    piece('hood')
    crown('dark',29,0,8,65,101,15,12)
    crown('metal',29,0,13,61,96,13,13)
    crown('light',29,0,18,58,88,13,11)
    crown('main',29,0,24,51,77,5,10)
    hub('metal',O,6,77,12,Y)
    for s in sides:
        crown('gold',29,s*26,24,54,11,8,4)
        crown('ink',29,s*26,27,45,7,4,3)
        crown('lamp',29,s*26,29,36,3.5,3,1)
        face('metal',59,25*s,12,7,25,24,4)
    hub('gold',(29,0,28),16,7,10,Z)
    hub('ink',(29,0,32),13,5,8,Z)
    hub('pulse',(29,0,34),9,3.2,8,Z)
    # The underside of the hinged lid carries a slotted lock dial.
    crown('metal',31,0,.42,48,83,1.15,6,'Panel')
    crown('dark',31,0,-.12,43,77,1.15,6)
    for s in sides:
        for k in range(4):
            crown('gold' if k in (0,3) else 'main',21+k*7,28*s,-.66,4,15,1.2,1)
        for z in [13,47]:bolt('light',z,32*s,-.75,1.85)
    for m,r in (('gold',17),('ink',14),('lamp',9),('dark',7),('pulse',4)):
        hub(m,(31,0,-2.1+.10*r),r,1.25,10,Z)
    piece('catch')
    hub('ink',O,5.5,18,10,Y)
    hub('gold',O,4.4,22,10,Y)
    side('metal',5,0,9,14,17,26,4)
    side('dark',9,0,11,9,13,21,3)
    face('gold',14,0,9,5,10,13,3)
    dotbar(17,0,11,8,'lamp',1)
    piece('tray')
    for s in sides: hub('metal',(0,29*s,-8),5,16,8,Z,'Jack')
    frame('ink',0,45,72,7,9,36,37)
    frame('gold',3,44,71,5,7,37,39)
    frame('dark',6,43,69,4,6,35,35)
    rail('pulse',20,8,2.55,5,16)
    piece('prize')
    column('main',[(-16,1),(1,14),(9,13),(18,2)],8,pi/8)
    for j in range(4):
        sector(j*tau/4)
        pipe('gold',[(0,0,-16),(15,0,-2),(15,0,8),(0,0,19)],2.3,6)
        shield('pulse',14,10,3,4,14,.83)
    sector()
    hub('lamp',(0,0,17),5,5,10,Z)
def build():
    models.clear()
    engine();pad();cannon();coil();decoy();station();chest()
    assert set(models)==set(k for row in KEYS for k in row)
    return models
def files():
    OUT.mkdir(exist_ok=True,parents=True)
    def val(v):return format(v,'.3f').rstrip('0').rstrip('.') if abs(v)>=.0005 else '0'
    costs={}
    for key,prims in models.items():
        lines=[]
        for mat,a,b,c in tris(prims):
            color=' '.join(str(v) for v in bytes.fromhex(PALETTE[mat]))
            coords=' '.join(val(v) for v in a+b+c)
            lines.append(f'{color} {coords}\n')
        data=''.join(lines).encode('ascii')
        assert 0<len(lines)<=9300 and len(data)<=1024*1024,(key,len(lines))
        (OUT/(key+'.tri')).write_bytes(data)
        costs[key]=len(lines)
    for i,row in enumerate(KEYS):
        print(CAST[i],len(row),'parts',sum(costs[k]for k in row),'triangles')
    print(len(costs),'unique models')
if __name__=='__main__':
    build();files()
