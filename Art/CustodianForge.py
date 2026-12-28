"""Three Passage guardians. Shared cm authoring primitives from our Summit and Opaline modelling tools."""
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians
import sys
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content/Models'
CAST=('Ridgehook','The Gnomon','Raincut')
PREFIX=('wardenride_rook_','wardenride_sun_','wardenride_veil_')
CORE='hull heart eye eye lid_l lid_r rim rim phase head '
ARMS=[
    'jaw tail '+'arm tether outer inner quill wire cord thigh shin talon '*2,
    'sand frame '+'arm fore hand needle haunch lower mantlet thigh shin foot '*2,
    'hat silk '+'arm fore hand blade trail mantlet cloth thigh shin foot '*2]
LAYOUT=[CORE+arms for arms in ARMS]
KEYS=[[PREFIX[k]+a for a in (CORE+arms).split()]for k,arms in enumerate(ARMS)]
assert all(len(keys)==32 for keys in KEYS)
swatches='ink dark main edge silk gold metal light lamp pulse'.split()
pigments=[
    '080f1b 152840 205578 638693 ec511c f0b655 995334 e8e4cd',
    '171034 2d2354 443389 a550aa d62066 f4b245 aa5a48 f0d2a5',
    '0b1121 1c2c3d 9e2140 d25132 115b72 f19d31 737a96 e3e9e0']
TRIM=[(.29,1,.77),(1,.19,.64),(1,.36,.16)]
PALETTE=[dict(zip(swatches,(p+' fff0ff ff355c').split()))for p in pigments]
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
def ports(k):
    prefix=PREFIX[k]
    part(prefix+'heart')
    r=(40,46,37)[k]
    oculus('ink',O,[(-28,r*.68),(-12,r*1.12),(4,r*1.12),(13,r)],16)
    rim('gold',(12,0,0),r,r*.11,8,24)
    rim('metal',(1,0,0),r*1.18,r*.16,9,16)
    lens('pulse',(18,0,0),r*.85,21,16,'Exposed heart')
    if k==0:
        hub('dark',(30,0,0),r*.32,8,10)
        for j in range(6):
            radial('gold',29,r*.67,j*tau/6,0,4,22,4)
        lens('pulse',(36,0,0),10,5,9)
    if k==1:
        plate('gold',31,5,[(-14,0),(0,-25),(14,0),(0,25)],'Aperture')
        lens('ink',(35,0,0),13,8,12)
        plate('pulse',40,4,[(-9,0),(0,-17),(9,0),(0,17)],'Pupil')
    if k==2:
        rim('ink',(26,0,0),23,4,10,8)
        for s in sides:beam('ink',(33,17*s,12),(33,0,-14),2.4,2.4,5)
    for suffix,s in zip(('lid_l','lid_r'),sides):
        part(prefix+suffix)
        # Pivot along the vertical seam. Wedges retract to either side.
        plate('dark',2+s*.42,15,[(s*-19,-r*.73),(s*13,-r*.98),(s*33,-r*.56),(s*35,r*.46),(s*15,r*.95),(s*-19,r*.72)],'Hatch',.91)
        side('metal',-21,s*19,0,48,17,34,7,'Travelling carrier')
        for z in (-13,13):
            beam('ink',(-6,22*s,z),(-51,22*s,z),5.5,n=7)
            beam('gold',(-22,20*s,z),(-54,s*20,z),3.7,n=8)
        hub('ink',(-44,s*22,0),18,18,10,Y)
        hub('gold',(-44,s*27,0),13,12,10,Y)
        face('metal',11,s*-11,0,4,4,42,1.5,'Seam')
        plate(('silk','main','light')[k],12,9,[(s*-9,-r*.51),(s*15,-r*.79),(s*29,0),(s*8,r*.74),(-7*s,r*.44)],'Facing',.87)
        for j in range(3):
            face('gold' if j==0 else 'ink',17,3*s,9*(j-1),3,17-j*3.5,4.8,1.7)
        gland(17,19*s,0,3.8,'metal')
    part(prefix+'eye')
    r=[35,36,30][k];sidesN=[14,8,10][k]
    oculus('dark',O,[(-25,r*.52),(-17,r),(7,r*1.04),(19,r*.92)],sidesN)
    rim('gold',(19,0,0),r*.91,r*.12,6,sidesN)
    lens('pulse',(19,0,0),r*.78,22,16,'Interrupt window')
    if k==0:
        # Gold trapdoor over a dark three-spoke sheave.
        hub('ink',(31,0,0),12,5,9)
        for j in range(3):radial('ink',31,16,j*tau/3,0,3,15,3)
        lens('pulse',(34,0,0),6.4,3.2,8)
    elif k==1:
        plate('dark',31,5,[(-7,0),(0,-19),(7,0),(0,19)],'Split')
        plate('gold',34,3,[(-4,0),(0,-12),(4,0),(0,12)],'Iris')
    else:
        for s in sides:beam('ink',(32,13*s,9),(32,0,-9),2.3,n=5)
    part(prefix+'rim')
    rim('metal',(-1,0,0),r+6,5.5,16,20)
    teeth=(3,4,5)[k]
    for j in range(teeth):
        a=tau*j/teeth
        radial(('light','gold','light')[k],13,r+4,a,0,15,11,22)
        radial('pulse',21,r+4,a,0,3,8,14)
        radial('ink',-6,r+7,a,0,11,7,16)
    part(prefix+'phase')
    if k==0:
        rim('ink',O,64,13,28,18)
        rim('silk',(15,0,0),66,6,8,24)
        for j in range(9):radial('pulse',14,55,tau*j/9,0,13,17,12)
    elif k==1:
        for d in (-1,1):
            rim('metal',(0,0,0),108,9,13,32,arc=(d*pi*.5-1.37,d*pi*.5+1.37))
        rim('gold',O,92,4,11,36)
        for j in range(12):
            a=tau*j/12
            radial('dark',0,99,a,0,14,19,15)
            radial('pulse',7,99,a,0,6,13 if j%3 else 22,9)
        for j in range(4):
            a=tau*j/4
            radial('metal',0,120,a,0,15,33,6)
            radial('gold',0,136,a,0,19,8,8)
    else:
        rim('gold',O,105,3,9,32)
        rim('ink',O,97,7,11,32)
        for j in range(7):
            a=tau*j/7
            rim('pulse',(5,0,0),100,4,8,4,arc=(a,a+.66))
            radial('main',1,105,a,0,10.4,31,7)
            radial('light',2,116,a,0,14,11,12)

def rod(name,length,r,m,detail=0):
    part(name)
    # Ends remain at the local sockets even when X is stretched by the solver.
    oculus('dark',O,[(0,r*.61),(.09*length,r*.83),(.78*length,r*.64),(length,r*.49)],10)
    for t,rad in ((0,.98),(.97,.77)):
        p=(t*length,0,0)
        hub('ink',p,rad*r,1.67*r,10,Y)
        for s in sides:
            q=(t*length,s*r*.85,0)
            hub('metal',q,rad*r*.83,.19*r,10,Y)
            hub('gold',(t*length,s*r*.96,0),rad*r*.52,.12*r,8,Y)
    oculus(m,O,[(.13*length,.89*r),(.3*length,1.12*r),(.55*length,r*1.02),(.68*length,.76*r)],8)
    for j in range(3):
        hub('gold' if j==1 else 'ink',((.71+j*.052)*length,0,0),r*.87,length*.041,10)
    for s in sides:
        beam('gold',(.12*length,0,s*r*.84),(.77*length,0,s*r*.74),r*.13,n=6)
        if detail:
            beam('metal',(.26*length,s*r*.76,r*.54),(.89*length,s*r*.62,r*.55),r*.21,n=7)
            for j in range(3):
                side('light' if detail==2 else 'ink',(.32+j*.073)*length,s*r,0,.048*length,r*.15,.83*r)
def shoe(key,k):
    part(key+'foot')
    m='main' if k==1 else 'light'
    side('ink',10,0,-12,88,53,16,6)
    spine('dark',[(-31,20,-8,19,3,6),(-9,28,-13,28,6,9),(18,27,-13,22,5,9),(50,19,-12,8,4,6)],'Sabatons')
    for j in range(3):
        side(m,13+14*j,0,21-j*6,17,48-j*2,12,4)
        side('gold',18+14*j,0,27-j*6,4,45-j*2,3)
    for s in sides:
        hub('metal',(-9,27*s,5),13,7,12,Y)
        hub('gold',(-9,31*s,5),9,4,6,Y)
    face('ink',51,0,-1,9,29,8,3)
    face('lamp',55,0,-1,4,21,3)
    for s in sides:
        for t in range(4):
            side('metal',-21+t*20,25*s,-12,9,5,9,2,'Sole tread')
def pinion(key,idx):
    part(key+['outer','inner','quill'][idx])
    length=(182,174,163)[idx]
    # The leading feather carries the cable. Offset quills fan below the hinge.
    for j in range(3):
        y=(j-1)*17
        a=(2,y*.42,-2*j)
        b=(length-j*15,y*1.64,-14*j-7*idx)
        leaf(('light','main','silk')[j],a,b,(2,-7,7),17,7,Y,'gold' if j!=1 else 'edge',None,-.24,'Pinion')
        x=linearpoint(a,b,.65)
        beam('ink',(x[0],x[1]-11,x[2]+11),(x[0],x[1]+10,x[2]+11),2.45,n=5)
    hub('metal',O,17,39,12,Z)
    hub('gold',(0,0,21),12,6,10,Z)
    # Layered covering feathers overlap the flight cables and leave deliberately
    # ragged gaps near the tips like a real spread wing.
    for lane in (-1,1):
        leaf('main' if idx==1 else 'edge',(6,0,5),(length*.63,27*lane,2-idx*4),
            (0,2*lane,15),12,6,Y,'light',title='Covert')
    for j in range(3):
        hub('gold' if j%2 else 'metal',(23+j*12,0,1),14-j,6,10)
    if idx==0:
        for j in range(4):
            x=96+j*12
            beam('ink',(x,-10,5),(x,9,-1),4,n=7)
        orb('silk',(167,0,0),(12,12,13))
        rim('gold',(167,0,0),15,5,11,12)
def linearpoint(a,b,t):return add(a,mul(sub(b,a),t))
def condor():
    k=0;key=PREFIX[k];ports(k)
    part(key+'hull')
    spine('dark',[(-111,29,-31,4,8,10),(-42,74,-73,54,17,22),(24,84,-66,63,22,27),(77,55,-45,36,14,16)],'Flying keel')
    for s in sides:
        for j in range(4):
            leaf(('main','light','edge','silk')[j],(56,38*s,38-j*18),(-76,79*s,28-j*26),
                 (17,22*s,7),24,12,Z,'gold' if j==0 else None,title='Breast feathers')
        for z in (-43,-26,19):
            pipe('metal',[(-44,s*44,z),(0,s*86,z+16),(38,s*68,z+8),(61,s*51,z+2)],5,7)
        hub('metal',(9,s*69,14),29,30,12,Y)
        hub('gold',(9,s*85,14),19,7,12,Y)
        hub('ink',(9,s*90,14),11,4,8,Y)
        for j in range(4):
            face('light',64,s*(43+j*5),20-j*7,6,12,4)
    hub('metal',(55,0,-21),52,82,18)
    rim('ink',(85,0,-21),56,8,37,18)
    rim('gold',(91,0,-21),54,4,21,20)
    # Twin suspension yokes lead from the crown to the carabiner sockets.
    for s in sides:
        pipe('gold',[(38,s*16,48),(71,s*47,25),(86,s*54,-13),(80,s*46,-53),(47,s*28,-60)],4.8,7,'Suspension')
        pipe('ink',[(32,s*23,51),(67,s*54,28),(79,s*62,-14),(74,s*52,-55),(39,s*28,-63)],5.5,8)
        for j in range(3):
            # Flush locator chevrons on each side of the sternum.
            plate('gold',82,9,[(s*(53-j),10-13*j),(s*(65-j),15-13*j),
                (s*(65-j),10-13*j),(s*(52-j),5-13*j)],'Bridge')
        leaf('light',(2,s*57,12),(-41,s*130,71),(-13,7*s,18),19,11,Z,'gold',title='Shoulder pennant')
        leaf('silk',(0,s*55,11),(-69,s*118,49),(-7,9*s,10),18,8,Z,'metal',title='Streamer')
    bolts(102,53,16,3.7,.07,-21)
    part(key+'head')
    spine('light',[(-51,25,-31,18,6,7),(-29,49,-28,38,9,18),(21,42,-23,39,10,13),(57,26,-17,27,5,7)],'Ivory crown')
    spine('silk',[(10,24,-4,26,8,7),(57,19,-8,28,6,12),(93,10,-12,9,4,4),(105,4,-30,-18,2,2)],'Hooked beak')
    for s in sides:
        leaf('silk',(-12,22*s,22),(-85,48*s,72),(-2,8*s,19),17,13,Z,'gold',title='Crest')
        face('ink',45,25*s,2,27,27,19,6)
        face('lamp',60,23*s,3,5,17,7,3)
        beam('dark',(63,13*s,7),(41,s*46,23),5,n=7)
        leaf('dark',(7,32*s,3),(-62,64*s,8),(-8,15*s,7),13,9,Z,'gold')
        for j in range(3):
            leaf('main',(-16,44*s,3-j*6),(-58,s*(69-j*4),5-j*13),(-1,s*9,1),11,5,Z,None)
        hub('ink',(62,s*17,9),4,6,8,Y)
        pipe('gold',[(50,31*s,-7),(17,43*s,-11),(-20,41*s,-19),(-44,21*s,-18)],2.8)
        hub('metal',(-11,43*s,10),14,15,14,Y,'Earcup')
        hub('ink',(-11,51*s,10),11,4,12,Y)
        hub('gold',(-11,54*s,10),7,3,8,Y)
    spine('dark',[(-29,9,29,42,4,4),(21,8,34,46,3,3),(58,3,24,30,1,1)],'Crown racing stripe')
    spine('gold',[(-31,4,39,43,1,1),(21,4,41,48,2,1),(59,2,28,31,.5,.5)],'Crown wire')
    part(key+'jaw')
    spine('gold',[(-13,16,-10,6,4,4),(15,24,-9,5,4,4),(60,13,-9,4,3,4),(74,5,-6,0,1,1)],'Mandible')
    part(key+'tail')
    for j in range(-3,4):
        leaf('silk' if abs(j)==3 else 'dark' if j%2 else 'light',(0,7*j,0),(146-abs(j)*15,29*j,-13),
             (2,1.6*j,-11),19,9,Y,'gold' if j%2 else None)
    rod(key+'arm',130,23,'main',1)
    rod(key+'tether',125,15,'silk')
    for j in range(3):pinion(key,j)
    for n,l in [('wire',220),('cord',288)]:
        part(key+n)
        beam('ink',O,(l,0,0),3,n=6)
        beam('gold',(.5,.7,1.2),(l-.5,.7,1.2),2.46,n=5)
        for j in range(5):
            hub('silk' if j%2 else 'metal',((.23+.143*j)*l,0,0),5,9,6)
    rod(key+'thigh',82,19,'dark')
    for s in sides:
        for j in range(3):
            leaf('edge' if j==1 else 'main',(11,s*13,5-j*5),(65-j*6,s*28,16-j*19),
                 (8,s*12,-4),11,5,Z,'gold' if j==1 else None,title='Gaiter')
    rod(key+'shin',58,14,'metal')
    part(key+'talon')
    side('ink',5,0,0,39,46,28,7)
    side('gold',8,0,9.8,34,40,21,7)
    for s in sides:
        hub('ink',(9,22*s,3),10,7,10,Y)
        hub('gold',(9,26*s,3),6,4,10,Y)
    for j in (-1,0,1):
        hub('gold',(23,15*j,3),10,6,8,Y,'Claw bands')
        pipe('metal',[(8,12*j,0),(29,j*16,3),(48-abs(j)*7,19*j,-2),(53-abs(j)*9,18*j,-19)],[8,10,7,5])
        pipe('light',[(50-abs(j)*7,18*j,-14),(51-abs(j)*9,18*j,-21),(38-abs(j)*8,17*j,-34)],[6,5,1.5])

def gnomon():
    k=1;key=PREFIX[k];ports(k)
    part(key+'hull')
    spine('dark',[(-88,43,-74,35,11,14),(-26,104,-78,66,19,29),(44,108,-55,68,21,23),(98,59,-35,57,16,18)],'Solar mantle')
    oculus('ink',(0,0,15),[(30,74),(83,89),(110,66)],14)
    rim('gold',(105,0,15),72,8,24,28)
    rim('silk',(112,0,15),61,5,16,24)
    for j in range(24):
        radial('gold' if j%3==0 else 'metal',119,66,j*tau/24,15,8,19 if j%3==0 else 11,5)
    for s in sides:
        for j in range(4):
            leaf('main' if j%2 else 'edge',(69,s*54,24-j*14),(-61,s*(132-10*j),67-28*j),(0,s*28,7),33,18,Z,'gold',title='Pectoral')
        for z in (-53,48):
            hub('metal',(0,s*101,z),39,51,10,Y)
            hub('gold',(0,s*127,z),31,11,12,Y)
            hub('dark',(0,s*136,z),19,8,6,Y)
        beam('metal',(-47,s*44,-60),(-31,s*54,-182),10,n=9)
        for j in range(3):
            face('metal',67-j*4,s*(88+j*6),13-j*19,17,47,13,5)
    part(key+'head')
    crown('ink',0,0,-8,119,121,107,24)
    oculus('main',O,[(-32,62),(0,78),(45,72),(60,54)],12)
    rim('gold',(59,0,0),58,8,16,24)
    lens('dark',(66,0,0),48,19,18)
    rim('edge',(71,0,0),41,7,14,16)
    rim('ink',(75,0,0),49,19,13,24)
    for j in range(8):
        a=j*tau/8
        b=a+.46
        plate('gold',82,5,[(r*cos(t),r*sin(t))for r,t in ((29,b),(44,a),(51,a+.15),(38,b+.25))])
    lens('silk',(83,0,0),29,17,16)
    lens('lamp',(91,0,0),19,7,12)
    plate('ink',96,5,[(0,-17),(8,0),(0,17),(-8,0)])
    bolts(67,54,12,3.1)
    # Fired ceramic finials and cut markers on the sky chart.
    for j in range(24):
        a=(j+.5)*tau/24
        radial('light' if j%3==0 else 'metal',61,62,a,0,8,11,4,'Minute')
    for s in sides:
        leaf('metal',(0,s*33,39),(4,s*113,126),(3,s*-8,24),17,13,Y,'gold',title='Sundial horns')
        leaf('gold',(8,s*40,42),(11,s*106,122),(5,-16*s,19),10,9,Y,'main',title='Crescent inlay')
    part(key+'sand')
    for s in sides:
        column('metal',[(s*54,37),(s*64,50),(s*73,49)],14)
        column('gold',[(s*59,47),(s*64,54),(s*66,54)],14)
        # Openwork glass. The sand level remains geometric and visible from
        # either side of the phase inversion. Brass uprights form the container.
        column('silk',[(s*38,30),(s*47,39),(s*55,36)],16)
        rim('gold',(0,0,s*42),37,3,6,16,2)
        for j in range(8):
            a=tau*(j+.5)/8
            beam('edge',polar(7,a,0),polar(36,a,s*42),1.7,n=5,label='Crystal meridian')
            beam('gold',polar(39,a,s*46),polar(44,a,s*56),2.5,n=5)
        for j in range(5):
            a=j*tau/5
            pipe('gold',[polar(9,a,0),polar(26,a,s*27),polar(41,a,s*51),polar(49,a,s*59)],2.4,5)
    column('lamp',[(-52,32),(-44,36),(-37,27),(-18,8),(0,5),(24,6),(25,21),(43,36),(48,35),(54,31)],14)
    column('light',[(-38,26),(-31,18),(-18,7),(-7,6),(23,5),(27,15)],12)
    hub('gold',O,16,9,12,Z)
    part(key+'frame')
    for z in (-61,61):
        rim('main',(0,0,z),70,15,20,24,2)
        rim('gold',(0,0,z),75,7,8,24,2)
    for j in range(4):
        a=tau*(j+.5)/4
        pipe('dark',[polar(61,a,-63),polar(77,a,-45),polar(78,a,39),polar(62,a,65)],7.5)
        beam('gold',polar(84,a,-47),polar(84,a,47),3.4,n=6)
        for z in (-40,40):
            hub('gold',polar(78,a,z),10,8,10,Z,'Strut clamp')
    rod(key+'arm',97,34,'main',1)
    rod(key+'fore',100,32,'metal',1)
    part(key+'hand')
    side('main',0,0,0,57,51,66,14)
    side('gold',9,0,29,65,62,11,4)
    for j in range(4):
        side('metal',26,(j-1.5)*14,5,28,12,45,5)
        side('light',28,(j-1.5)*14,20,28,13,17,6)
        side('dark',20,(j-1.5)*14,-18,34,13,14,5)
    for s in sides:
        face('edge',0,25*s,-3,28,12,37,4)
        side('dark',-26,26*s,12,19,16,22,6)
        side('gold',-30,27*s,19,15,20,14,4)
    part(key+'needle')
    beam('metal',(-61,0,0),(35,0,0),7,n=9)
    hub('gold',(29,0,0),24,17,12)
    for s in sides:
        leaf('gold',(34,0,0),(171,0,0),(0,s*22,0),11,8,Y,None)
        beam('silk',(40,s*3,0),(97,0,0),4,n=5)
    oculus('edge',(88,0,0),[(-34,4),(0,16),(37,3)],6)
    hub('lamp',(93,0,0),16,12,8)
    oculus('light',O,[(154,9),(187,1)],6)
    # Register marks along the clock hands, visible when the hand crashes down.
    hub('ink',(-54,0,0),16,16,8)
    hub('gold',(-63,0,0),11,7,12)
    for s in sides:
        beam('light',(32,s*9,0),(82,s*24,0),2,n=6)
        beam('light',(82,s*24,0),(163,0,0),2,n=6)
        for j in range(3):
            beam('main',(j*10+100,s*14,0),(j*10+90,s*23,0),2.4,n=6)
    rod(key+'haunch',110,22,'edge')
    rod(key+'lower',145,26,'main',1)
    part(key+'mantlet')
    rim('gold',O,42,8,18,16)
    rim('dark',O,34,13,22,12)
    for j in range(6):radial('silk',11,36,j*tau/6,0,9,14,12)
    rod(key+'thigh',70,37,'dark')
    # Hammered retaining cuffs. The knee is deliberately open inside the greave.
    hub('gold',(49,0,0),38,7,10)
    rod(key+'shin',75,29,'main',1)
    for j in range(3):
        hub('metal' if j!=1 else 'gold',(13+j*11,0,0),34-j,6,10)
    for s in sides:
        leaf('edge',(15,21*s,1),(53,36*s,5),(2,8*s,-4),13,6,Z,'light',title='Cuisse')
    shoe(key,1)
def raincut():
    k=2;key=PREFIX[k];ports(k)
    part(key+'hull')
    spine('dark',[(-62,26,-53,27,7,6),(-11,59,-76,42,12,15),(28,61,-59,47,16,10),(57,31,-16,26,12,6)],'Breastplate')
    hub('ink',(43,0,14),48,59,12)
    rim('gold',(70,0,14),46,6,16,12)
    for s in sides:
        for j in range(4):
            leaf('light' if j!=2 else 'main',(43,12*s,-56+14*j),(0,s*(49+5*j),-46+22*j),(13,13*s,7),12,8,Z,'gold')
        for j in range(3):
            pipe('metal',[(11,s*22,-31),(-41,s*31,-23-j*9),(-20,s*37,-65-j*4)],5,n=7)
        hub('gold',(0,s*45,-50),15,8,10,Y)
    crown('main',-2,0,-53,94,113,21,14)
    crown('ink',-3,0,-56,100,119,5,17)
    face('gold',49,0,-54,12,35,20.6,5)
    for j in range(3):face('ink',55,9*(j-1),-54,6,4,12)
    part(key+'head')
    spine('ink',[(-35,24,-26,25,7,7),(0,38,-38,31,15,16),(22,32,-31,17,12,5),(44,15,-23,9,4,4)],'Face guard')
    for s in sides:
        plate('light',34,14,[(0,-35),(s*26,-8),(s*21,14),(s*2,23)],'Split mask',.88)
        beam('main',(43,s*2,-3),(37,s*31,11),8,n=7)
        beam('lamp',(50,s*4,-2),(43,s*27,7),3.3,2.1,n=6)
        beam('ink',(41,0,-27),(42,s*12,-10),2.5,n=6)
        leaf('light',(-11,28*s,2),(-42,s*56,58),(2,s*6,14),8,6,Z,'gold')
        hub('metal',(2,s*33,-3),19,15,10,Y)
        hub('gold',(2,s*42,-3),11,9,8,Y)
        # The face mask hangs from brass ear clasps at the jaw hinge.
        pipe('metal',[(0,39*s,-3),(11,37*s,-18),(37,s*16,-27)],3.1,7,'Ear cord')
        hub('ink',(2,s*47,-3),6,5,8,Y)
        pipe('gold',[(47,s*6,-10),(42,17*s,-14),(36,s*20,-18)],2.1)
    part(key+'hat')
    column('ink',[(7,39),(11,88),(14,94),(28,42),(33,27)],20,0,'Rain visor')
    rim('gold',(0,0,14),95,6,6,24,2)
    column('main',[(14,86),(28,47),(37,31)],20)
    column('light',[(36,34),(49,15),(54,10)],12)
    for j in range(12):
        t=j*tau/12
        beam('metal',polar(31,t,36),polar(91,t,16),2,n=6)
        if j%2:beam('light',polar(49,t,29),polar(86,t,17),4,n=6)
    # Wide eaves ward off roof rain, with studded crossed battens.
    for j in range(12):
        t=tau*(j+.5)/12
        a=polar(86,t,17);b=polar(34,t,33)
        beam('ink',a,b,1.7,n=5)
        hub('gold',a,3.8,6.3,8,Z,'Roof stud')
    for s in sides:
        leaf('light',(-25,s*17,27),(-108,s*50,78),(-2,s*9,15),14,11,Y,'metal',title='Plume')
        leaf('main',(-28,s*26,26),(-126,s*73,51),(-4,s*7,19),15,8,Y,'gold',title='Feather')
    rim('main',(0,0,12),93,7,5,32,2)
    for j in range(8):
        a=tau*(j-.45)/8
        rim('lamp',(0,0,12),95.5,2,3,4,2,(a,a+.53),'Eave markers')
    part(key+'silk')
    for s in sides:
        strap('main',[
            ((0,0,14),(0,12*s,-17)),
            ((44,31*s,-8),(44,43*s,-47)),
            ((101,63*s,-44),(93,50*s,-66)),
            ((158,76*s,-21),(161,88*s,-48)),
            ((188,87*s,-55),(212,101*s,-56))],(0,2*s,1),'Ribbon')
        pipe('gold',[(0,0,14),(44,31*s,-8),(101,63*s,-44),(158,76*s,-21),(188,87*s,-55)],1.5)
    rod(key+'arm',74,19,'dark')
    rod(key+'fore',78,21,'light',1)
    part(key+'hand')
    crown('ink',0,0,0,33,45,40,7)
    for j in range(4):
        side('metal',9,12,(j-1.5)*9,30,33,8,3)
        side('gold',14,29,(j-1.5)*9,13,6,7,2)
    for s in sides:
        side('metal',3,s*17,9,22,19,11,4)
        hub('gold',(-7,16*s,2),9,16,9,Y)
    part(key+'blade')
    hub('ink',(-6,0,0),7.4,73,9)
    for j in range(5):hub('main',(-35+j*11,0,0),8,4.5,8)
    hub('metal',(25,0,0),16,9,12)
    rim('gold',(31,0,0),27,6,7,16)
    for j in range(4):radial('light',29,18,j*pi/2,0,10,26,8)
    spine('light',[(28,6,-8,10,2,2),(87,7,-11,8,2,2),(147,4,-7,6,2,2),(187,2,11,17,1,1)],'Blade')
    for s in sides:
        pipe('silk',[(32,s*6,3),(87,s*7,3),(147,s*4,1),(184,s*2,14)],[2.6,3,2,1.4],6)
    pipe('lamp',[(34,0,-6),(87,0,-11),(147,0,-7),(187,0,11)],[5,6,3,1.7],7)
    for j in range(6):
        x=40+j*11
        for s in sides:
            beam('metal',(x,s*6,0),(x+7,s*7,7),1.4,n=5)
    for j in range(4):
        a=j*tau/4
        radial('main',32,27,a,0,10,11,9)
        radial('lamp',37,27,a,0,5,5,4)
    hub('gold',(-43,0,0),12,8,10)
    part(key+'trail')
    for j in range(4):
        path=[(26,0,-j*.46),(92,0,-11-j*4),(147,0,-9-j*11),(180,0,7-j*15)]
        pipe('main' if j%2 else 'silk',path,[1,1.1,1.4,1.7],5)
    part(key+'mantlet')
    for j in range(3):
        spine('light' if j!=1 else 'silk',[(-j,17,5-j*13,25-j*13,6,6),(29,26,13-j*18,29-j*18,6,6),(57-j*7,14,23-j*20,36-j*20,5,5)],'Shell')
        beam('gold',(29,-25,23-j*18),(29,25,23-j*18),3,n=6)
        for s in sides:
            hub('main',(27,s*23,22-j*18),7,8,10,Y)
            hub('gold',(27,s*27,22-j*18),4,5,8,Y)
    part(key+'cloth')
    strap('main',[((0,-18,0),(0,18,0)),((41,-34,-7),(41,34,-7)),((104,-28,-4),(79,32,-4))],(0,0,3))
    for s in sides:beam('gold',(6,19*s,0),(93,28*s,-2),2,n=6)
    for j in range(4):
        x=24+j*16
        side('ink',x,0,0,9,46,3.1)
        for s in sides:
            beam('light',(x,-s*16,.2),(x+9,0,3),2,n=5)
    rod(key+'thigh',70,22,'dark')
    hub('gold',(49,0,0),23,5,12)
    rod(key+'shin',75,21,'light',1)
    for j in range(4):
        hub('metal' if j!=2 else 'light',(15+10*j,0,0),24-j*.5,6,9)
    for s in sides:
        spine('main',[(6,5,-11,11,3,4),(23,8,-16,16,4,6),(52,4,-10,10,2,3)],'Knee cord',s*16)
    shoe(key,2)

def build():
    models.clear()
    condor();gnomon();raincut()
    assert set(models)==set(k for row in KEYS for k in row)
    return models
def files():
    OUT.mkdir(exist_ok=True,parents=True)
    def val(v):return format(v,'.3f').rstrip('0').rstrip('.') if abs(v)>=.0005 else '0'
    for i,keys in enumerate(KEYS):
        costs={}
        for key in sorted(set(keys)):
            palette=PALETTE[i]
            lines=[]
            for mat,a,b,c in tris(models[key]):
                color=' '.join(str(v) for v in bytes.fromhex(palette[mat]))
                coords=' '.join(val(v) for v in a+b+c)
                lines.append(f'{color} {coords}\n')
            data=''.join(lines).encode('ascii')
            assert 0<len(lines)<=9300 and len(data)<=1024*1024
            (OUT/(key+'.tri')).write_bytes(data)
            costs[key]=len(lines)
        for q,key in enumerate(keys):
            assert any(m=='pulse' for _,m,*_ in models[key])==(q in (1,2,3,6,7,8))
        print(CAST[i],len(costs),'files',len(keys),'bodies',sum(costs[n] for n in keys),'triangles')
    # Also legal to rerun from a source-only checkout without rewriting code.
    if '--generate-header' in sys.argv:
        f=HERE.parent/'Source/Flux/CustodianParts.h'
        f.parent.mkdir(parents=True,exist_ok=True)
        names=['        {'+', '.join('TEXT("'+s+'")' for s in keys)+'}' for keys in KEYS]
        t="""#pragma once
#include "CoreMinimal.h"
#include "CustodianMotion.h"

// Generated by Art/CustodianForge.py --generate-header
namespace CustodianParts
{
inline const TCHAR* Key(int Kind,int N)
{
    static const TCHAR* const Table[3][SummitAct::Capacity]={
"""+',\n'.join(names)+"""
    };
    return Table[Kind-33][N];
}
inline bool Has(const FString& Candidate)
{
    for(int K=33;K<=35;++K)
        for(int J=0;J<CustodianRig::Count(K);++J)
            if(Candidate.Equals(Key(K,J),ESearchCase::CaseSensitive))return true;
    return false;
}
}
"""
        f.write_bytes(t.encode())
if __name__=='__main__':
    build();files()
