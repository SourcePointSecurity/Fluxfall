"""Sanctuary, the three little machines of the ground workshop.
Common watertight fabrication primitives from the project's Moonsail tools.
"""
from math import pi,tau,sin,cos,sqrt,radians
import sys,math
from pathlib import Path
sys.dont_write_bytecode=True
ART=Path(__file__).resolve().parent
OUT=ART.parent/'Content'/'Models'
SRC=ART.parent/'Source'/'Flux'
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


labels={1:'Faro',2:'Gasket',5:'Tock'}
# Ink, hinge, dark weave, brass, edge highlight and enamel are separate
# surface slots. Tier alters the inlaid medal only. Preserve face colors.
def colors(actor,proof=False,tier=0):
    finish={1:'702d24 ab3e17 e56b22 fec365 1a7876 67e2d7',
            2:'053942 09634f 45ae51 a6ed53 e98b22 ffd369',
            5:'391f65 6545a8 9c6bef d6acfe 0276a8 83edfa'}
    mains='080d1b 12172b 273343 35445d 576b82 9eb5c5 804125 b47142 f4c66d c2a487 f6e4c7 fbf8eb'
    return dict(zip('pupil ink dark silk denim steel shell metal gold linen ivory light root shade main peak inset reed'.split(),
        (mains+' '+finish[actor]).split()),trim=['c77945','fcca55','c7eaff'][tier] if proof else 'feb668',
        lamp='fff6cb' if proof else 'fff0ff',cue=({1:'ffc365',2:'caff70',5:'a6f4fc'}[actor] if proof else 'ff355c'))
def joints(actor):
    v=['hull','head','eye','eye']
    v+={1:['horn_l','horn_r','tuft','neck'],2:['door_l','door_r','drum','pedestal'],5:['ear_l','ear_r','tail','neck']}[actor]
    for j in range(6 if actor==2 else 4):
        if actor==2:v+=['femur','tibia','toe']
        elif j<2:v+=['arm','wrist','front']
        else:v+=['haunch','hock','rear']
    if actor!=2:
        v+=['ear_l','ear_r'] if actor==1 else ['whisk_l','whisk_r']
    return v
def tag(actor,j,far=False):
    return 'den_'+labels[actor].lower()+'_'+joints(actor)[j]+('_lo' if far else '')
def channel(actor,j):
    return 0 if j in (2,3) else 1 if j in (4,5,6 if actor==2 else 0) else -1

def bead(m,p,r,g=1,n=10,k=5,title='Bead'):
    x,y,z=p;a,b,c=r
    profile=[]
    for i in range(k+1):
        t=(i/k-.5)*2.78
        x0=cos(t)**g
        profile.append((z+c*math.copysign(abs(sin(t))**g,sin(t)),x,y,a*x0,b*x0,g))
    sculpt(m,profile,n,title)
def scallop(m,profile,label,n=10):
    # Spans along the side of the body, smooth chamfered superellipse.
    def loop(x,y,z,w,h,g):
        def coeff(q):return math.copysign(abs(q)**g,q)
        return [(x,y+w*coeff(cos(j*tau/n)),z+h*coeff(sin(j*tau/n)))for j in range(n)]
    loft(label,m,[loop(*row)for row in profile],False)
def turned(m,profile,n=10,y=0,z=0,title='Lathe'):
    oculus(m,(0,y,z),profile,n,title)
def coin(x,y,z,r,s=1,role='trim'):
    hub('ink',(x,s*y,z),r,r*.62,lod(12,6),Y,'Flange')
    hub(role,(x,s*(y+.25*r),z),r*.84,r*.32,lod(12,6),Y,'Rose')
    if low:return
    hub('dark',(x,s*(y+.39*r),z),r*.62,r*.23,10,Y)
    hub('gold',(x,s*(y+.51*r),z),r*.35,r*.15,6,Y,'Pin')
def edge(m,s,x,y,z,r,d,h,w=.1):
    band(m,y*s,d,octo(x,z,r,h,min(r,h)*w))
def shade(m,p,r,g=.9,n=8,title='Guard'):
    bead(m,p,r,g,lod(n,6),lod(4,2),title)
def pendant(x,y,z,r,metal='trim'):
    hub('ink',(x,y,z),r,r*.39,lod(12,6))
    hub(metal,(x+r*.16,y,z),r*.84,r*.24,lod(14,6))
    if not low:
        hub('root',(x+r*.28,y,z),r*.62,r*.16,10)
        shine('lamp',x+r*.36,y,z,r*.55,d=r*.18)
def gaze(actor):
    # Blink, smile and recoil are model transforms around each inset iris.
    a,b={1:(3.79,4.5),2:(3.26,4.34),5:(4.15,5.44)}[actor]
    scallop('pupil',[(-3,0,0,a+.8,b+.9,.88),(.74,0,0,a+.45,b+.55,.88),
        (1.57,0,0,a-.17,b-.17,.98)],'Iris seat',lod(14,7))
    scallop('cue',[(1.37,0,0,a-.28,b-.24,.94),(2,0,0,a-.43,b-.53,.94),
        (2.4,0,0,a*.54,b*.65,1)],'Colored iris',lod(12,6))
    if actor==2:
        face('pupil',2.47,0,0,.8,2.3,5.1,1.1,'Scanning slit')
    elif actor==1:
        face('pupil',2.44,0,.24,.86,5.14,2.79,1.08,'Ram pupil')
    else:
        scallop('pupil',[(2,0,.38,2.79,3.41,1),(2.72,0,.38,2.51,3.16,.91),
            (3,0,.38,1.19,2.42,1)],'Dark center',lod(12,6))
    hub('lamp',(3,-.97,1.43),.86,.79,lod(9,5),X,'Catchlight')
    if not low:
        hub('light',(3.07,.9,-.49),.36,.46,7)
        pipe('metal',[(.5,-a*.72,.74*b),(1.31,-.26*a,.93*b),(1.53,.35*a,.94*b),(.71,.76*a,.71*b)],.42,7,'Lid')
        pipe('light',[(2.05,-1.29,-b+.89),(2.23,.28,-b+.81),(2,.94,-b+.96)],.29,6,'Corner glint')

def ankle(actor,front):
    # The ankle sockets sit at 4 / 5 / 6 cm over a level tread.
    if actor==2:
        band('ink',0,7,[(-4,-4),(7,-4),(5,-.6),(1,2),(-4,1)],'Magnetic shoe')
        band('main',0,6.8,[(-3,-1),(4,-1),(3,2),(-2,4)],'Foot guard',.81)
        if not low:
            for s in sides:
                band('metal',s*2.4,1.75,[(1,-3.85),(7.7,-3.85),(7.5,-2.6),(3,-.59)],'Cleat',.88)
            hub('gold',(0,0,.7),1.91,7.9,8,Y)
            side('inset',-.56,0,2.11,6.1,7,2.42,.56)
            for s in sides:hub('gold',(1,s*3.41,1.61),1.31,1.21,6,Y)
        return
    foot=6 if actor==1 else 5
    length=(8.4 if front else 7.2) if actor==1 else (8.3 if front else 13.4)
    wide=(5.9 if actor==1 else 4.99 if front else 6.32)
    sculpt('ink',[(-foot,length*.28,0,length*.63,wide*.76,.69),
        (-foot+2,length*.28,0,length*.71,wide,.7),(-.31,0,0,wide*.89,wide*.83,.87)],lod(10,6),'Sole')
    if actor==1:
        for s in sides:
            band('metal' if front else 'denim',s*wide*.52,wide*.89,[
                (-1,-5.31),(length+.82,-5.27),(length-.1,-1.13),(3.2,2.52),(-2,.87)],'Cloven caps',.9)
            if not low:
                band('gold',s*wide*.59,wide*.79,[(length-.8,-2.65),(length+.57,-3.12),
                    (length-.63,-.3),(3.62,2.42)],'Toe inlay')
        hub('silk',(0,0,.93),4.1,9,lod(9,6),Y)
        if not low:
            for s in sides:coin(-.4,4.39,1.3,2.46,s)
    else:
        scallop('ivory',[(-3,0,-.62,3.7,2.7,.84),(.4,0,.76,wide*.81,3.85,.87),
            (length*.75,0,-1.35,wide*.99,2.63,.83),(length,0,-2,wide*.67,1.75,.84)],'Porcelain toes',lod(9,5))
        if not low:
            for v in (-1,0,1):
                bead('trim' if not front else 'main',(length-.63,v*wide*.52,-1.94),(1.71,wide*.274,1.65),.82,7,3,'Runner')
            hub('shade',(3.69,0,.31),wide*.81,2.55,9)

def link(actor,front,upper):
    if actor==2:
        # Outrigger tripod. The driver rolls plates to face away from the body.
        if upper:
            turned('silk',[(-2,2.8),(.5,4.7),(6,3.7),(17,3),(21,3.2)],lod(8,5))
            turned('main',[(3.7,3.85),(6,4.7),(12,4.1),(15,3.32)],lod(9,4))
            hub('dark',(20,0,0),3.67,6.9,lod(8,5),Y)
            if not low:
                for s in sides:
                    hub('trim',(20,3.62*s,0),2.6,1.15,8,Y)
                    side('peak',8,s*3.93,0,4.1,1.35,3,.88)
                hub('ink',(6.72,0,0),4.91,1.42,9)
        else:
            beam('dark',(0,0,0),(20,0,0),3.57,2.25,lod(9,5))
            beam('shade',(1,0,.25),(12,0,.72),4.07,2.88,lod(8,4))
            if not low:
                for a in (-1,1):
                    side('trim',5,a*3.48,.12,8.52,1.78,3.77,.72)
                    side('main',5,a*4.16,.12,5.91,1.32,2.31,.79)
                beam('peak',(1,0,4.25),(10,0,3.22),1.66,1.11,8,'Knee enamel')
                for a in (0,1):
                    hub('ivory' if a else 'trim',(14.6+a*3,0,0),3.21,1.13,9)
                hub('metal',(13.5,0,.08),2.99,2.4,9)
                hub('steel',(16.3,0,0),2.81,3.9,8)
                side('trim',4.2,0,3.77,4.53,3.15,1.1,.45)
        return
    ram=actor==1
    L=23 if ram else 16 if front else 20
    if upper:
        # Rounded biceps and the rabbit's conspicuous counterfolding thigh.
        R=(8.5 if front else 9.6) if ram else (5.56 if front else 9.86)
        scallop('dark',[(-3,0,0,R*.84,R*.73,.87),(1,0,0,R*.93,R*.88,.94),
            (L,0,0,R*.5,R*.46,.78)],'Flexor',lod(9,5))
        if not front and not ram:
            scallop('main',[(-5,0,-1,5,7,.95),(4,0,-.79,9,11.7,.86),
                (13,0,0,8.87,11,.94),(20,0,.62,6.48,8.4,.9),(23,0,1.3,3.45,4.13,1)],
                'Spring haunch',lod(13,6))
            if not low:
                for s in sides:
                    band('peak',s*7.26,2.71,[(.6,-4),(12,-8),(19,1),(17,5.47),(8,2)],'Haunch highlight',.87)
                    band('ivory',s*8.29,1.64,[(2,1),(10,-4),(12,-3.49),(9,1.8),(6,3.6)],'Dash',.95)
                    coin(13.2,8.8,2.9,4.58,s,'trim')
                    for a in (2,6,10):
                        hub('metal',(a,s*8.61,1.87),.84,1.92,7,Y)
                    pipe('gold',[(2,s*6,6.68),(8,s*7.49,6.85),(13.84,s*7.57,6.7),(18,s*6.38,4.74)],.81,6,'Tail spring')
                    band('inset',s*7,2.14,[(6,4),(12,6),(12,8.3),(5,6.24)],'Flush')
        else:
            turned('main',[(.26*L,R*.93),(L*.36,R),(L*.64,R*.84),(L*.79,R*.62)],lod(10,5))
            hub('ivory',(L*.44,0,0),R*1.01,L*.18,lod(10,5))
            if not low:
                hub('trim',(L*.58,0,0),R*.97,L*.08,10)
                for s in sides:
                    coin(L*.37,R*.91,0,R*.44,s)
                    box('ivory',.596*L,s*2.08,R*.83,4.32,1.43,R*.36)
        hub('dark',(L,0,0),R*.61,R*1.18,lod(10,6),Y)
        if not low:
            for s in sides:
                hub('metal',(L,R*.61*s,0),R*.42,R*.18,8,Y)
                hub('silk',(L,R*.74*s,0),R*.29,R*.13,6,Y)
        return
    R=(5.4 if ram else 4.35 if front else 5.16)
    turned('steel',[(0,R*.76),(L*.8,R*.61),(L,R*.67)],lod(8,5))
    scallop('silk' if ram else 'ivory',[(1,0,.4,R*.8,R*.81,.82),(6,0,.7,R,R,.79),
        (L*.61,0,1.1,R*.76,R*.81,.73)],'Cannon',lod(10,5))
    hub('shade',(L-2.1,0,0),R*.87,5.14,lod(9,5))
    if low:return
    side('metal' if ram else 'peak',.35*L,0,R*.96,.36*L,R*.89,R*.5,.91)
    hub('trim',(L*.69,0,0),R*.84,L*.07,9)
    for i in range(3):hub('ink',(L*.695-i*1.1,0,0),R*.75,.64,9)
    pipe('root',[(1,0,-.5*R),(3,0,-1.01*R),(L*.35,0,-1.08*R),(L*.86,0,-.5*R)],R*.23,6,'Piston hose')

def collar(actor):
    L=25 if actor==1 else 18
    r=10.96 if actor==1 else 9.22
    turned('ink',[(0,.81*r),(L*.68,.83*r),(L,.7*r)],lod(10,6))
    turned('inset',[(L*.19,r*.97),(L*.43,r*1.1),(L*.69,r)],lod(13,7))
    if not low:
        hub('trim',(L*.55,0,0),r*1.09,L*.08,12)
        for k in (0,1,2):
            hub('dark',(L*.7+k*1.8,0,0),r*.939,1.1,10)
        for s in sides:
            coin(L*.37,r*.98,0,3,s)
        side('ink',L*.43,0,-r*.98,L*.36,5.1,2.26,1)

def tuft(actor):
    if actor==1:
        scallop('root',[(-12,0,0,2,3,.88),(-7,0,0,6.25,5.26,.9),(0,0,0,4.4,3.59,.83)],'Brush',lod(10,6))
        scallop('ivory',[(-15,0,2.92,1,1.34,.6),(-10,0,0,6.4,6.2,.8),(-4,0,0,5.88,5.63,.91)],'Tassel',lod(10,6))
        if not low:
            hub('metal',(-4.2,0,0),6.28,2.3,12)
            for s in sides:
                band('linen',s*4.6,1.95,[(-13,2),(-10,-3.3),(-7,-4.8),(-9,1.3)],'Pinion')
    else:
        shade('ivory',(-4,0,.8),(8.88,8.22,8.75),.91,13,'Bob')
        hub('shade',(-2.38,0,0),8.38,3.86,lod(10,6))
        hub('trim',(-11.9,0,.83),4.86,2.8,lod(12,5))
        if not low:
            hub('inset',(-13.2,0,.83),3.94,1.84,10)
            shine('lamp',-14.3,0,.8,3.62)
            for s in sides:
                band('peak',s*6.22,2.14,[(-11,1),(-8,-2.4),(-6,-3.2),(-5,4.77)],'Stitch')

def faro_hull():
    # A pot-bellied lamb in linked radial scale mail. Amber sail mitts over
    # a woven mantel wrap the shoulder and leave the neck free to lower.
    scallop('shade',[(-35,0,1,9,9,.74),(-26,0,2,19,17,.81),(0,0,-1.6,20,18.5,.79),
        (17,0,-.15,22,20,.82),(29,0,-2,14,13,.77)],'Hull',lod(14,7))
    scallop('ivory',[(-34,0,3,10,10,.94),(-30,0,3.55,17,16.4,.86),(-16,0,5,22,18.35,.74),
        (4,0,6,21,17.4,.87),(22,0,3,22,18,.9)],'Sherpa',lod(14,7))
    scallop('main',[(-21,0,10.6,15,9.74,.86),(-17,0,11,19.4,13.99,.9),
        (-5,0,11,19.1,13,.82),(2,0,11,16,9,.87)],'Cantle',lod(12,6))
    for s in sides:
        shade('main',(15,s*15,5),(14.6,10.8,16.41),.9,12,'Pauldron')
        coin(16,25,4,8.44,s)
        band('inset',s*21.2,3.8,[(-21,-9),(-1,-10),(3,11),(-19,12)],'Panniers',.93)
        band('metal',s*23,2.56,[(-17,-5),(-6,-7),(-2,4),(-8,10),(-18,7)],'Saddle',.88)
        hub('cue',(-11,24.62*s,1),2.95,2.01,lod(10,5),Y)
        if low:continue
        for i in range(3):
            x=-22+8*i
            band('linen',s*16.27,5.54,[(x-6,5),(x-2,13),(x+5,17),(x+6.5,8),(x+1,4)],'Swept scales')
            side('gold',x,s*18.91,11.4,2.7,1.71,6.11,.8)
            pipe('root',[(12+i*3.5,s*14,18),(10+i*3.5,s*20,17),(7+i*3.5,s*23,12)],.79,6,'Strake')
        side('trim',-11,s*24.24,7,10.51,1.66,1.87,.68)
        for y in (-1,1):
            fastener((-10.8+5*y,24.52,-2.3),s,1.23,axis=1)
        rim('light',(-11,s*24.83,1),4.02,1.12,1.28,12,1)
        for j in range(4):
            a=j*pi*.5
            band('shell',s*26.54,1.62,[(16+2.7*cos(a),4+2.7*sin(a)),
                (16+5.86*cos(a-.34),4+5.86*sin(a-.34)),(16+6.1*cos(a+.34),4+6.1*sin(a+.34))],'Quarter')
        for x in (-27,0):
            pipe('gold',[(x,s*8,19.5),(x,s*17,15.16),(x,s*21,7),(x,s*21,-4),(x,s*14,-8)],1.13,6,'Girth')
    # Brass aegis with two enclosing porcelain lobes and a mint core.
    plate('ink',28.6,6,[(-13,-5),(-10,6),(0,9),(10,6),(13,-5),(0,-22)],'Aegis',.83)
    plate('trim',31,4.22,[(-12,-5),(-9,5),(0,7.3),(9,5),(12,-5),(0,-20)],'Gilt',.87)
    plate('inset',32.8,3.11,[(-9,-5),(-7,3),(0,5),(7,3),(9,-5),(0,-17.3)],'Enamel')
    jewel('cue',(35,0,-5.6),4.67,6.73,4.21)
    if low:return
    # The escutcheon is the only glowing crown not mounted on a horn.
    plate('root',36.64,1.44,[(0,-1.12),(-3.21,-3.1),(-3.03,-7.61),(0,-10),(3.03,-7.61),(3.21,-3.1)],'Escutcheon',.95)
    plate('gold',37.56,.67,[(0,-1.71),(-2.42,-3.4),(-2.34,-7.22),(0,-9.02),(2.34,-7.22),(2.42,-3.41)],'Gilding')
    plate('dark',37.96,.56,[(0,-2.32),(-1.69,-3.76),(-1.72,-6.81),(0,-8.05),(1.72,-6.81),(1.69,-3.76)],'Black enamel')
    jewel('lamp',(38.39,0,-4.97),1.1,1.72,.84)
    for s in sides:
        for i in range(3):
            x=21.61-i*.88
            bead('ivory',(x,s*(9.4+3.61*i),-8.88+i*2),(7.46,5,8.62),.79,10,4,'Mantle scale')
            band('linen',s*(10.13+3.61*i),4,[(x,-11+i*2),(x+6,-13+i*2),(x+4,-19.1+i*2)],'Mantle ruff')
        pipe('ivory',[(27,s*10,5),(29,s*12,0),(31,s*8,-10),(31,s*2,-18)],1.21,8,'Gorget')
        fastener((33.4,6.75,-2.75),s,1.14,'gold')
        plate('peak',34.47,1,[(s*2.21,-.41),(s*5,1.42),(s*6,-4.64),(s*5.91,-6.8)],'Gleam')
    rim('metal',(34.5,0,-5.51),6.68,.97,1.96,12)
    for x,z in ((-30,10),(-6,14),(6,12)):
        for s in sides:bead('ivory',(x,s*8,z),(7.2,8.67,9.97),.89,10,4,'Scale')
    crown('inset',-12,0,24,15,21,3,3)
    crown('trim',-12,0,25,11,14,3.24,3.7)
    hub('root',(-12,0,26.8),4.73,.98,10,Z)
    hub('lamp',(-12,0,27.34),2.85,.82,5,Z)
    for y in (-9,9):
        side('metal',-23,y,19.3,4.16,4.83,7.52,1.8)
        hub('ink',(-23,y,23.11),2.4,2.04,8,Z)
    # Rear lantern is shaped for follow-camera recognition.
    for s in sides:
        beam('dark',(-29,0,7),(-33,s*9,11),1.77,n=6)
        hub('lamp',(-33,s*8,11),1.9,3.57,8)

def faro_head():
    # Wool-framed enamel cheeks, horizontal pupils and a broad armored brow.
    scallop('ivory',[(-16,0,0,8,11,.95),(-8,0,1,17.77,16.4,.88),
        (5,0,1,18.41,16.93,.83),(13,0,.38,14.24,11,.88),(16,0,-2.37,9,8.6,.92)],'Skull',lod(16,8))
    scallop('ink',[(9,0,.91,16.73,9.31,.73),(13,0,1,15.2,8.91,.68),(15.42,0,.23,11.47,7.2,.69)],
        'Mask',lod(15,7))
    scallop('main',[(-14,0,8.7,8.1,5,.92),(-5,0,10,14,9.25,.7),
        (10,0,10.1,14.32,7.71,.83),(16,0,9,10,3.95,.85)],'Crown',lod(12,6))
    scallop('linen',[(8,0,-6,8.14,6,.89),(15,0,-7,10.8,7.03,.79),
        (20,0,-7.93,9.14,6.17,.78),(22,0,-8,6.17,4.34,.86)],'Muzzle',lod(12,7))
    bead('dark',(21.81,0,-6),(3.8,6.76,3.21),.67,lod(11,6),lod(4,2),'Leather nose')
    for s in sides:
        scl=[(0,s*13,-4,4,6,.81),(7,s*14,-3,5.6,7.4,.82),(13,s*13,-4,3.45,4.69,.78)]
        scallop('light',scl,'Fleece',lod(9,5))
        band('trim',s*3,3.99,[(-13,13),(2,14),(14,12.3),(15,14),(4,18.66),(-7,19.8)],'Brow',.84)
        if low:continue
        bead('pupil',(24.87,s*2.82,-5.88),(.9,1.51,.94),.85,9,3,'Nostril')
        pipe('root',[(21.63,s*5.68,-10),(22.23,s*2.83,-10.5),(22.3,0,-9.4)],.49,6,'Smile')
        for i in range(2):
            beam('gold',(11,16*s,-5-i*2.1),(15,s*12,-4.6-i*2.1),.47,n=6)
            side('shade',-3-i*5.22,s*11,15,2.88,2.07,4.27,.8)
        fastener((11,12.42,12.2),s,1.94,'metal',1)
        beam('trim',(7,s*10.31,14.46),(12,s*9.17,13.44),1.04,n=8)
        for k in range(2):
            beam('shell',(19.41,s*(6.32-k),-6.54-k*2),(22.54,s*(7.27-k),-6.49-k*2),.46,n=6,label='Freckles')
        pipe('ivory',[(14,s*2,6.7),(16,s*6.43,8.1),(14.84,s*13,6.81)],1.55,7,'Brow trim')
    plate('trim',15.1,4.45,[(0,.55),(-5,10),(0,15.45),(5,10)],'Brow guard',.96)
    pendant(17.5,0,9.63,4.15)

def faro_horn(s):
    # A logarithmic curl in brass and bone. Nested guide rings catch the light.
    hub('ink',(0,0,0),8.44,9.71,lod(12,6),Y)
    def at(t):
        a=radians(10+364*t)
        r=13.51-7.94*t
        return (-9.34+cos(a)*r,s*(1+t*19),sin(a)*r+3)
    def radius(t):return 7.32-5.42*t
    n=lod(28,12);p=[at(i/n)for i in range(n+1)]
    pipe('metal',p,[radius(i/n) for i in range(n+1)],lod(9,5),'Spiral')
    if not low:
        for j in range(11):
            t=j/11;u=at(t);v=at(t+.069);w=at(t+.083)
            a=radius(t)
            beam('ivory' if j%3 else 'peak',u,v,a+.63,radius(t+.07)+.29,10,'Scale')
            beam('trim',v,w,radius(t+.069)+.55,radius(t+.065)+.59,10,'Ferrule')
        pipe('gold',[(x,y+s*radius(i/n)*.904,z) for i,(x,y,z) in enumerate(p)],.87,6,'Length rail')
    hub('trim',(-7,10*s,3),6.33,9.67,lod(14,7),Y)
    hub('root',(-7,15*s,3),5.32,2.43,lod(12,6),Y)
    hub('cue',(-7,16.43*s,3),3.81,2.28,lod(10,5),Y)
    if not low:
        hub('peak',(-7,17.6*s,3),2.18,1.1,7,Y)
        beam('lamp',at(.96),at(1.03),1.87,1.17,8,'Charge cusp')
        for i in (1,4,7):
            point=at((i+.35)/11);x,y,z=point;a=radius((i+.35)/11)
            hub('root',(x,y+s*a,z),1.47,1.8,9,Y)
            hub('peak',(x,y+s*(a+.9),z),.91,1.25,8,Y)
def faro_ear(s):
    # Folded fabric tag under the curl.
    shape=[(1,1),(-4,3),(-15,-.35),(-22,-8),(-9,-7),(-2,-5)]
    band('ivory',s*1.5,5.94,shape,'Leaf')
    if low:return
    band('shade',s*4.38,1.13,[(-2,1),(-13,-1),(-19,-6),(-7,-5)],'Ear inset')
    coin(-7,4.37,-2.53,2.3,s)

def gasket_hull():
    scallop('ink',[(-34,0,.91,11.78,7.8,.84),(-25,0,.8,19.68,11.8,.74),
        (-5,0,.63,21.47,12.9,.78),(14,0,.81,19.82,10,.81),(26,0,1.4,11.7,8,.91)],'Chassis',lod(14,7))
    scallop('main',[(-31,0,-1.9,13,8.71,.7),(-23,0,-1.9,18,11.14,.77),
        (7,0,-2,18.7,10.44,.77),(20,0,-3,12.5,7.49,.85)],'Apron',lod(11,6))
    crown('dark',-6,0,8,39,28,7.94,6.94,'Bay')
    crown('steel',-5,0,10.1,32,21,3,4,'Cradle')
    hub('inset',(-7,0,10.8),9,2.19,lod(13,7),Z)
    hub('trim',(-7,0,11.45),7.43,1.42,lod(11,5),Z)
    for s in sides:
        beam('metal',(-31,s*10.91,6),(17,s*10.91,6),3.9,n=lod(10,5),label='Door hinge')
        for i in range(3):
            x=-19.7+18.9*i
            hub('shade',(x,s*17.3,-.6),6.68,7.67,lod(10,5),Y)
            if not low:
                hub('gold',(x,s*20.2,-.6),5.3,3.75,9,Y)
                hub('ink',(x,s*21.82,-.6),3.91,2.4,9,Y)
                for a in (-1,1):
                    band('steel',s*17.04,4.96,[(x-5,-8),(x,-5),(x+5,-8),(x,-10)],'Runner')
                beam('dark',(x-3,s*10.91,6),(x+2,s*10.91,6),4.51,n=9)
        if not low:
            hub('ink',(-28,s*11,4),4.7,6.51,11)
            hub('gold',(-32,s*11,4),3.2,4.64,10)
            hub('lamp',(-34.14,s*11,4),2.21,2.84,9)
            pipe('peak',[(-26,s*14.5,9),(-18,s*16,8),(-6,s*19,6),(7,s*17,6),(15,s*13,8)],1.27,6,'Hydraulic line')
            fastener((-22,6,11.7),s,1.42,'ink',2)
            fastener((7,7,11.7),s,1.42,'ink',2)
    if low:return
    for s in sides:
        hub('shell',(-30,s*9.32,-3.16),4.7,5.92,10)
        hub('trim',(-32.16,s*9.32,-3.16),3.35,3.02,10)
        hub('inset',(-33.6,s*9.32,-3.16),2.41,2.41,9)
        hub('lamp',(-34.41,s*9.32,-3.16),1.7,1.76,8)
    for y in (-4,0,4):
        face('ink',-34.5,y,.54,1.62,3.29,9.28,1.21)
        face('denim',-35.3,y,2.54,1.33,2.2,6.38,.8)
        face('gold',-35.81,y,3.94,.78,1.93,1.42,.61)
    hub('trim',(-34,0,-5),2.95,3.38,12)

def gasket_head():
    # Facial shield in smoked navy. Yellow cargo handles and spring antennae.
    scallop('shade',[(-12,0,.83,11,7,.86),(-5,0,1.3,15.38,11.68,.7),
        (5,0,.14,15.74,11.6,.78),(11,0,-.47,12.45,7.75,.74)],'Gorget',lod(12,7))
    scallop('ink',[(5,0,0,15,9.9,.74),(10,0,-.15,14.4,8.41,.65),(12,0,-.42,11.28,6.4,.69)],
        'Faceplate',lod(15,7))
    scallop('peak',[(-11,0,7,6,2.17,.8),(-6,0,7,12.73,5.93,.77),
        (6,0,7.37,14.21,4.79,.68),(12,0,7.4,11.44,2.46,.66)],'Cap',lod(12,6))
    face('main',10,0,-7.32,7.23,16.41,5.21,2.03,'Jaw')
    for s in sides:
        coin(0,14.69,1.6,5.76,s)
        pipe('gold',[(2,s*7,7),(4,s*9,15),(4,s*13,19),(8,s*17,21.41)],[2.73,1.54,1.12,.89],lod(8,4),'Antenna')
        shade('inset',(8,s*17,21.41),(2.87,2.37,2.85),.88,8,'Rangefinder')
        # Twin fork jaws.
        shape=[(5,-3),(11,-5),(18,-5),(21,-3),(19,-8.66),(12,-11.39),(5,-10)]
        # Shape each ledge separately to leave the fork open.
        band('metal',s*10.94,5.23,[shape[i]for i in (0,2,4,5,6)],'Jaw heel')
        band('trim',s*10.94,4.8,[shape[i]for i in (2,3,4,5)],'Grapple')
        if low:continue
        side('ivory',13,s*10.47,-6.1,4.33,5.76,2.31,.61)
        side('ink',14.72,s*11.23,-6.19,1.28,5.62,2.32,.54)
        hub('gold',(16,s*13.27,-6.73),1.47,1.94,8,Y,'Retainer')
        beam('lamp',(8,s*17,21.4),(9.71,s*19.44,22.21),1.69,n=8,label='Bulb')
        pipe('dark',[(12,s*7,7.41),(12.71,s*4.5,8.84),(11.33,s*3,10.41)],.66,7,'Cap seam')
        plate('ivory',12.38,1.42,[(s*11.3,7.21),(s*9,8.91),(s*5.42,8.31),(s*8.21,6.47)],'Jig')
        hub('metal',(3,s*8,11.93),2.64,3.8,10,Z)
        hub('shell',(5,s*14.6,-6.74),2.51,3.23,9,Y)
        fastener((5.3,15.97,-6.74),s,1.33,'gold',1)
        beam('trim',(1,s*12,9),(9,s*10,9.2),1.22,n=7)
        side('peak',4,s*13.7,-4.82,6,2,1.51,.45)
    if low:return
    for y in (-3.1,0,3.1):
        face('root',13.51,y,-6.33,1.4,2.25,2.71,.81,'Grille')
    pipe('gold',[(12.1,-3.1,-2.73),(12.45,0,-3.71),(12.1,3.1,-2.73)],.58,7,'Smile')
    pendant(11,0,7.53,3.52)
    face('trim',14.42,0,-7.91,1.88,5.31,4.76,1.5,'Service tag')
    hub('root',(15.54,0,-7.91),2.36,.74,6,X)
    hub('lamp',(15.93,0,-7.91),1.34,.66,6,X)
    crown('main',3,0,12,9,7,2,2)
    crown('trim',3,0,13.14,6,3,1.5,1)

def gasket_door(s):
    # Half of a segmented elytron. Its ridge does not cross the tool slot.
    def ring(x,r,h):
        return [(x,s*(y*r),z*h)for y,z in [(-3,-1),(11,0),(15,4),(14,12),(9,19),(2.5,23),(-2,22),(-3,16)]]
    loft('Shell','main',[ring(-27,.42,.41),ring(-22,.82,.82),ring(-10,1,1),ring(6,.98,.99),ring(17,.75,.74),ring(21,.48,.54)])
    band('peak',s*3.8,9.15,[(-26,8),(-22,17),(-9,23.27),(6,23),(16.9,17.71),(20,11.64),
        (9,16.1),(-16,12.2)],'Elytron ridge')
    beam('shade',(-25,s*10,6),(16,s*11,6),4.41,n=lod(11,5),label='Fender')
    for x,z in ((-10,9.2),(4.5,9.2)):
        hub('root',(x,s*14.13,z),5.74,2.4,lod(12,6),Y,'Spiracle')
        hub('cue',(x,s*15.23,z),3.8,1.96,lod(10,5),Y,'Spiracle')
        if not low:
            hub('inset',(x,s*16.1,z),2.83,1.14,7,Y)
            hub('ink',(x,s*16.81,z),1.89,.92,6,Y)
            rim('trim',(x,s*15.56,z),5.2,1,1.3,14,1)
    beam('trim',(-17,s*5,21.6),(8,s*5,22.8),1.41,n=lod(9,4))
    if low:return
    # Three brass cartridges at the outer rail. Black primer caps visibly
    # distinguish field servicing from the insect's green signal lanterns.
    for i in range(3):
        x=-15+6.91*i
        z=19.23+(1 if i==1 else 0)
        y=s*(9.6 if i else 8.7)
        beam('metal',(x,y,z-6),(x,y,z+2),2.72,n=10,label='Spare magazine')
        hub('gold',(x,y,z+2.18),2.92,1.51,10,Z,'Feeder collar')
        hub('shell',(x,y,z+3.08),1.98,1.31,10,Z,'Primer seat')
        hub('ivory',(x,y,z+3.73),.86,.68,8,Z,'Primer')
    pipe('dark',[(-19,s*9.8,17.81),(-13,s*11.52,19.32),(-7,s*12.17,19.91),
        (-.43,s*12.52,19.12),(2,s*9.8,17.84)],1.38,7,'Magazine clip')
    pipe('ivory',[(-22,s*6,17),(-18,s*5.8,21.31),(-3,s*5.8,24.13),(10,s*6,22.21)],1.73,7,'Holdfast')
    for x,r in ((-18,.92),(-3,1),(11,.92)):
        pipe('shade',[(x,s*4,22*r),(x,s*9.9,19*r),(x,s*14,12.9*r),(x,s*15,4.9*r)],1.04,7,'Panel seam')
        beam('trim',(x,s*7.6,20*r),(x,s*10.72,18.9*r),1.54,n=6)
    for x in (-20,-17,-14):
        side('ivory',x,s*8,17.62,1.54,4.12,3.93,.63)
    pipe('ink',[(-23,s*8.9,13),(-8,s*5,23.4),(4,s*5,23.4),(15,s*6,17.84)],1.62,7,'Rack')
    pipe('gold',[(-23,s*8.9,13),(-8,s*5,24.33),(4,s*5,24.33),(15,s*6,18.64)],.94,7,'Handrail')
    for x in (-22,-18,-3,12,15):fastener((x,14.64 if x==-3 else 12.82,6),s,1.21,'steel',1)

def gasket_drum():
    # Plate-fed auto-loader, opposed magazines and a central pressure rod.
    turned('ink',[(-17,4.16),(-11,7),(13,7),(24,3.45)],lod(13,6))
    turned('trim',[(8,7.14),(12,8.37),(16,7.91),(18,6.71)],lod(12,6))
    hub('shade',(5,0,0),7.46,8.32,lod(13,6))
    hub('metal',(22,0,0),4.97,13.18,lod(11,6))
    hub('peak',(29,0,0),5.66,5.85,lod(9,5))
    hub('ink',(31,0,0),4.39,3.83,lod(12,6))
    hub('cue',(32.69,0,0),3.11,1.71,lod(11,5))
    hub('root',(-4,0,0),9,21,lod(14,7),Y)
    for s in sides:
        hub('trim',(-4,s*8.9,0),9.47,3,lod(14,6),Y)
        hub('shade',(-4,s*10.1,0),6.6,2.22,lod(12,5),Y)
        if low:continue
        hub('steel',(-4,s*11,0),3.8,1.96,10,Y)
        for i in range(7):
            a=tau*i/7
            hub('inset',(-4+6.7*cos(a),s*10.48,6.7*sin(a)),1.39,2.63,8,Y)
        pipe('gold',[(8,s*6,0),(4,s*6,4),(-7,s*6,8.2),(-12,s*6,3)],1.36,7,'Ejector')
        side('ink',23,s*4.74,0,7.56,1.31,2.85,.54)
        side('cue',23,s*5.17,0,5.86,1.18,1.31,.47)
    if low:return
    rim('gold',(32,0,0),5.71,1.4,1.31,16)
    rim('dark',(33.14,0,0),3.95,1.1,1.43,13)
    hub('inset',(33.48,0,0),1.97,1.36,12)
    hub('lamp',(34.11,0,0),1.21,.69,12)
    for i in range(6):
        a=tau*i/6
        hub('shell',(32.61,4.92*cos(a),4.92*sin(a)),.63,.88,6)
    for x in (18,20.5,23):hub('ink',(x,0,0),5.45,.86,10)
    crown('shade',4,0,6.3,12,6,4.76,1.51)
    crown('peak',3,0,8.4,8,5,2.63,1)
    crown('trim',5,0,9.63,2.2,3,1.2,.98)
def pedestal():
    turned('steel',[(0,5.7),(20,5.7)],lod(10,6))
    hub('shade',(5,0,0),7.8,9,lod(11,6))
    hub('inset',(11,0,0),6.79,4,lod(11,6))
    if not low:
        for x in (1,4,7,15,17):hub('trim',(x,0,0),8.4 if x<11 else 6.48,1.51,11)

def tock_hull():
    scallop('ivory',[(-24,0,1,5.7,8,.89),(-16,0,.62,15,15.1,.9),(-2,0,-2,14,14,.81),
        (9,0,1,14.7,15.7,.92),(16,0,2,10,11,.87)],'Vest',lod(16,7))
    scallop('main',[(-22,0,2,9,9.71,.84),(-11,0,6,15.7,12.4,.92),
        (5,0,5,15.2,11.7,.94),(12,0,6,10,7,.84)],'Cowl',lod(13,6))
    scallop('shade',[(-16,0,9,7.91,8,.7),(-6,0,10.62,10.77,9.71,.76),
        (5,0,10,9.4,6.51,.66)],'Reactor',lod(12,6))
    for s in sides:
        band('ink',s*13.7,3.21,[(-12,-5),(9,-4),(13,5),(7,13),(-11,12)],'Harness bib')
        band('peak',s*15.47,2.41,[(-7,-5),(5,-4),(11,5),(4,12),(-7,11)],'Runner',.86)
        coin(4,16,4.3,5.81,s)
        hub('cue',(4,19.12*s,4.3),2.08,2.44,lod(10,5),Y)
        if low:continue
        rim('gold',(4,s*18.23,4.3),4.57,.73,1.12,14,1)
        pipe('inset',[(-6,s*8.32,15.4),(-4,s*13,11.56),(-3,s*15,5),(-5,s*14,-5)],1.61,8,'Wire')
        pipe('reed',[(-6,s*8.6,15.6),(-4,s*13.91,11.56),(-3,s*16.4,5),(-5,s*15,-5)],.73,6,'Wire')
        for x in (-8,-3,2):side('metal',x,s*7,16,1.69,5.91,4.29,.8)
    # Current limiter on the chest, two porcelain cheek flashes.
    plate('ink',16.45,4.3,[(0,-12.3),(-7.81,-1.51),(-4.55,6.19),(4.55,6.19),(7.8,-1.51)],'Chest')
    jewel('trim',(18.74,0,-3),6,8.33,5.73)
    jewel('cue',(21,0,-3),3.51,5.64,3.51)
    if low:return
    jewel('shade',(21.94,0,-3),3.14,5.11,2.46)
    plate('lamp',23.25,.66,[(.97,.97),(-2.07,-3.75),(.69,-2.86)],'Spark')
    plate('lamp',23.28,.68,[(-.74,-3.04),(2.07,-2.12),(-1.26,-7.12)],'Afterimage')
    for s in sides:
        pipe('peak',[(12,s*11,9.82),(15,s*9,5),(17.6,s*5,-5),(17.5,s*2,-9.2)],1.59,8,'Scarf')
        fastener((18,5,.83),s,1.1,'metal')
        side('inset',-17,s*12.91,5.49,8.89,3.32,7.64,2.15)
        hub('metal',(-17,s*14.67,5.49),3.85,1.68,12,Y)
        hub('ink',(-17,s*15.42,5.49),2.87,1.59,11,Y)
        hub('cue',(-17,s*15.89,5.49),1.65,1.91,9,Y)
    crown('dark',-7,0,18,14.29,10,5,2.7)
    crown('trim',-7,0,20,10.44,8,2.73,2.2)
    hub('shade',(-7,0,21.4),3.74,1.2,12,Z)
    hub('cue',(-7,0,22.12),2.4,1.05,6,Z)
    for s in sides:
        bead('light',(13,s*5,-6.71),(6.78,6,6.03),.94,10,4,'Bib')
        band('linen',s*4,6,[(7,-7.5),(18,-6.5),(10,-16.35)],'Tassel')

def tock_head():
    scallop('main',[(-15,0,0,8.6,9,.83),(-9,0,1,16,15.3,.88),
        (4,0,2,17.55,15.4,.85),(11,0,.85,15.63,12.82,.86),(15,0,-1,9.2,7.31,.94)],
        'Hood',lod(16,7))
    scallop('pupil',[(8,0,.27,16.62,9.86,.81),(12,.0,1.6,15.11,10.1,.76),
        (14.72,0,.93,11.72,7.28,.77)],'Visor',lod(14,7))
    scallop('ivory',[(7,0,-7.49,10,6.11,.9),(12,0,-7,13.22,7.11,.76),
        (16,0,-6.72,9.92,6.4,.78),(19,0,-6,4.49,3.71,.82)],'Muzzle',lod(12,6))
    for s in sides:
        bead('light',(14.6,s*4.48,-6.26),(4.69,5.36,4.88),.9,lod(10,6),lod(4,2),'Cheeks')
        coin(-2,16.4,.11,6.28,s,'gold')
        if low:continue
        beam('peak',(3,s*11.72,11.41),(9,s*9.48,11.54),2.88,n=9,label='Brow')
        pipe('peak',[(8,s*14,7.36),(14,s*11,9.31),(15,s*5,8.86),(12,s*2,10)],1.51,7,'Brow trim')
        pipe('root',[(19.11,s*3,-7.38),(18.9,s*1.72,-8.22),(19.61,0,-7.55)],.39,6,'Mouth')
        for z in (0,1):
            beam('shade',(2,s*14,9-z*3),(6,s*16,1-z*2),1.12,n=6)
        for j in range(3):
            a=tau*j/3
            fastener((-2+4*cos(a),18.21,.11+4*sin(a)),s,.68,'shell',1)
        for i in (-1,1):bead('linen',(18,s*5.91,-6+i*.93),(.61,.55,.46),1,6,3,'Whisker pit')
    plate('ivory',14.57,3.64,[(0,-6.4),(-3.24,5.5),(0,11.61),(3.24,5.5)],'Blaze')
    plate('inset',19.56,2.53,[(-2.51,-3.71),(0,-6.93),(2.51,-3.71),(0,-3.27)],'Nose',.78)
    jewel('trim',(14.14,0,10.62),3.57,5.21,4.8)
    if low:return
    jewel('lamp',(16.47,0,10.62),1.31,2.82,1.42)
    for s in sides:
        hub('light',(20.47,s*1.23,-4.13),.54,.92,7)
        side('ivory',-10,s*6,14.74,7.3,4.82,5,1.55)
    for s in sides:
        # Tiny refractory bolts around the communications pickup.
        for i in range(5):
            a=pi*(i-2)*.27
            hub('gold',(-2+4.5*cos(a),s*18.73,4.5*sin(a)),.69,1.95,7,Y)
        pipe('ivory',[(-10,s*11,-3.3),(-4,s*13.81,-6.66),(3,s*14.73,-7.73),(8,s*14.47,-5.23)],1.11,7,'Bone edging')
        pipe('metal',[(-9,s*11,8.6),(-4,s*13.8,8.6),(1,s*13,11.65)],1,7,'Temple')
        beam('inset',(7,s*13,9.24),(12,s*12.7,7.51),1.27,n=7)
        band('peak',s*14.97,3.21,[(-11,2),(-7,11),(-.87,9.75),(-5,3)],'Crescent')
        hub('trim',(-7.51,s*16.1,6.83),1.61,2,8,Y)
    scalp=[(-9,0,14),(-4,0,16),(5,0,16.5),(10,0,12)]
    pipe('peak',scalp,[2.53,2.42,1.93,1.43],7,'Blaze')

def tock_ear(s):
    def blade(m,x,d,p,name):
        plate(m,x,d,[(s*y,z)for y,z in p],name,.91)
    k=len(current)
    blade('shade',0,6.44,[(0,-3.67),(-5,8.8),(-6,25),(-4,34),(2,41),(6,35),(7,21),(4,6)],'Long antenna')
    blade('peak',2.35,3.58,[(-4,7),(-5,24),(-3.8,34.23),(1.83,39.41),(5,33.32),(5.31,20),
        (2.61,6),(0,0)],'Violet crystal')
    blade('ink',4,1.44,[(-2.33,7.11),(-3.73,25),(-2.12,33),(1.7,37),(4,33),(4,20),
        (1.18,8),(0,4.51)],'Waveguide')
    blade('cue',4.71,1.01,[(2.41,34),(-2.51,19),(1.61,21.42)],'Flash')
    blade('cue',4.87,1.01,[(-1.4,21.3),(2.59,23.11),(-1.21,10)],'Bolt')
    hub('dark',(0,0,2.11),5.63,6,lod(12,6),Z,'Tilt bearing')
    if not low:
        for z in (1,4):
            hub('trim',(0,0,z),5.91,1.74,12,Z)
        blade('ivory',-2.65,2.41,[(-4,16),(-4,24),(0,36),(4,32),(5,23),(1,12)],'Identification')
        blade('trim',-3.98,1.14,[(-4,22),(4,25),(4,28),(-3,25)],'Inlay')
        for a,b in (((-4,8),(-5,25)),((3,7),(6,23))):
            beam('metal',(3,s*a[0],a[1]),(3,s*b[0],b[1]),.63,n=6)
        for i in range(3):hub('light',(4.68,2.8*s,27+i*2.21),.69,1.1,7)
        pipe('metal',[(0,s*4.2,4.12),(.5,s*6.82,18),(.48,s*6.35,31),(.7,s*2.13,40.65)],1.11,7,'Conductor')
        pipe('reed',[(1,s*4.52,5),(.8,s*7.77,19.2),(.71,s*7.42,30),(.92,s*2.13,40.33)],.54,6,'Conductor')
        blade('silk',-3.56,.87,[(-2,7),(-2,14),(2,18),(3,8)],'Sleeve')
        for j in range(4):
            z=8+2.1*j
            blade('peak',-4.21,.74,[(-1.94,z),(-1.87,z+1.3),(2.5,z+.5),(2.5,z-.72)],'Gills')
        hub('gold',(0,0,6.8),5.55,2.66,12,Z)
        hub('ink',(0,0,8.2),5.44,.74,12,Z)
        hub('shade',(0,0,9.44),5.66,1.64,12,Z)
        hub('light',(0,s*4.41,36.2),1.43,3.32,9,Y)
        for a in (18,23,27):
            hub('linen',(1,s*6.52,a),1.33,2.31,6,Y)
    fit_after(k,lambda x,y,z:(x+max(0,z-25)**2*.016,y,z*(1.01 if s<0 else .93)))

def whisker(s):
    for j in range(lod(3,2)):
        y=s*(14-1.82*j)
        z=(j-1)*4.43
        beam('gold' if j==1 else 'ivory',(0,0,0),(5,y,z),1.03,.37,lod(6,4),'Filament')
        if not low:bead('reed',(5,y,z),(.93,1,1),.9,6,3,'Proximity tip')
    hub('trim',(0,0,0),2.13,3.7,lod(8,5),Y)

def build():
    global low
    models.clear()
    for low in (False,True):
        for actor in labels:
            for j,k in enumerate(joints(actor)):
                key=tag(actor,j,low)
                if key in models:continue
                part(key)
                s=-1 if j%2==0 else 1
                if j==0:{1:faro_hull,2:gasket_hull,5:tock_hull}[actor]()
                elif j==1:{1:faro_head,2:gasket_head,5:tock_head}[actor]()
                elif j<4:gaze(actor)
                elif j<6:{1:faro_horn,2:gasket_door,5:tock_ear}[actor](s)
                elif j==6:
                    if actor==2:gasket_drum()
                    else:tuft(actor)
                elif j==7:
                    if actor==2:pedestal()
                    else:collar(actor)
                elif k.startswith('whisk'):whisker(s)
                elif k.startswith('ear'):faro_ear(s)
                elif (j-8)%3==2:ankle(actor,j<14)
                else:link(actor,j<14,(j-8)%3==0)
                assert ('cue' in {v[1] for v in current})==(channel(actor,j)>=0),key
    low=False

def emit():
    OUT.mkdir(parents=True,exist_ok=True)
    for n,prims in models.items():
        actor=next(i for i,name in labels.items() if name.lower() in n)
        def fixed(x):return f'{x:.3f}'.rstrip('0').rstrip('.') if abs(x)>=.0005 else '0'
        def rgb(m):return ' '.join(str(v) for v in bytes.fromhex(colors(actor)[m]))
        text=''.join(rgb(m)+' '+' '.join(map(fixed,a+b+c))+'\n'for m,a,b,c in tris(prims))
        (OUT/(n+'.tri')).write_bytes(text.encode('ascii'))
    lines=['// Generated by DenFigures.py. Positive-scale instances share local meshes.']
    for actor,name in labels.items():
        lines+=['static constexpr const TCHAR* '+name+'Parts[]={']
        for j in range(len(joints(actor))):
            lines+=['    TEXT("'+tag(actor,j)+'"),']
        lines+=['};','static_assert(UE_ARRAY_COUNT('+name+'Parts)==GroundKinetics::Count('+str(actor)+'));']
        for far in (False,True):
            meshes=[models[tag(actor,j,far)]for j in range(len(joints(actor)))]
            counts=[sum(1 for _ in tris(g))for g in meshes]
            print(name,'low' if far else 'hero',sum(counts),'triangles',len(counts)+5,'sections',counts)
    (SRC/'GroundParts.inl').write_bytes(('\n'.join(lines)+'\n').encode())
    print(len(models),'meshes')
if __name__=='__main__':build();emit()
