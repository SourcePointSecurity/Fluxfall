"""Nightglass. Author in metres, X forward, Z up, right handed. +X faces the listener."""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
POR=OUT.parent/'Portraits'


NAMES=('Halcyon','Bellows','Cirrus','Garland')
ROLES=('hull','drive','tender','range')
# Basic metal, window rail, ceramic, painted mass, seam and two lamp tags.
FINISHES=[
 ('101932','293f5b','728797','e6e4cc','20618b','e49839','69eafb','f33f1c'),
 ('190e1f','43323c','87533f','dba868','9e3c20','eca22b','61d6ef','fa300b'),
 ('102440','3f5d84','92baca','e4eee9','2a889a','dc5930','47ccff','fd3b2e'),
 ('14142e','2e3359','795581','f0d4ab','22817b','cc6686','50f7e9','f53264')]
SWATCH=('ink','iron','steel','white','paint','gold','arc','flame')
def colors(i):
    a=dict(zip(SWATCH,FINISHES[i]))
    a.update(haze=('435c78','784435','5487ab','4a4465')[i],far=('6c85a1','98664d','86b3c6','755776')[i])
    return a
def asset(i,k):return 'night_'+NAMES[i].lower()+'_'+ROLES[k]
def themeof(name):return next(i for i,n in enumerate(NAMES) if n.lower() in name)
def begin(i,k):part(asset(i,k))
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
def write():
    OUT.mkdir(exist_ok=True,parents=True)
    for key,prims in models.items():
        palette=colors(themeof(key))
        lines=[]
        for mat,a,b,c in tris(prims):
            color=' '.join(str(v) for v in bytes.fromhex(palette[mat]))
            coords=' '.join(f'{100*v:.3f}'.rstrip('0').rstrip('.') if abs(v)>=.00005 else '0' for v in a+b+c)
            lines.append(f'{color} {coords}\n')
        (OUT/(key+'.tri')).write_bytes(''.join(lines).encode('ascii'))
        print(key,len(lines),len(set(m for _,m,*_ in prims)))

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


def hull(m,rows,x=0,label='Girders'):
    # Sections (lateral station, half depth, floor, top, lower & upper bevel).
    rings=[]
    for y,w,lo,hi,a,b in rows:
        assert a+b<hi-lo and max(a,b)<w
        rings.append([(x+t,y,z) for t,z in
          [(-w+a,lo),(w-a,lo),(w,lo+a),(w,hi-b),(w-b,hi),(-w+b,hi),(-w,hi-b),(-w,lo+a)]])
    loft(label,m,rings)
def line(m,x,y,z,n,d,w,h,key='Panes'):
    for j in range(n):box(m,x,y+(j-(n-1)*.5)*d,z,.42,w,h,key)
def point(x,r,a,z=0):
    return x,r*cos(a),z+r*sin(a)
def shard(m,x,y,z,r,h,n=6):
    column(m,[(z-h*.51,r*.22,x-.1*r,y,.8),(z-h*.15,r,x,y,.86),
              (z+h*.15,r*.76,x+.27*r,y,.88),(z+h*.49,.18*r,x+.51*r,y,.82)],n,.3)
def lamp(m,x,y,z,dx,dy,dz):
    box(m,x,y,z,dx,dy,dz,'Beacons')
def ribs(x,y,z,n,d,h,w,key='steel'):
    for j in range(n):
        yy=y+d*(j-(n-1)*.5)
        beam(key,(x,yy-.53*d,z-h*.52),(x,yy+.53*d,z+h*.52),w,n=4,label='Truss')
        beam(key,(x,yy+.53*d,z-h*.52),(x,yy+.53*d,z+h*.52),w,n=4,label='Truss')
def mast(x,y,z,h,m='iron',tip='flame'):
    beam(m,(x,y,z),(x,y,z+h),.5,.15,5,'Gnomon')
    beam(tip,(x,y,z+.92*h),(x,y,z+h+.38),.33,.26,5,'Locator')
def capsule(m,x,y,z,l,w,h,n=12):
    rows=[(-.5,.15),(-.45,.55),(-.31,.89),(-.12,1),(.22,.93),(.4,.73),(.48,.43),(.5,.14)]
    loft('Envelope',m,[[(x+w*s*cos(tau*i/n),y+l*t,z+h*s*sin(tau*i/n)) for i in range(n)] for t,s in rows])

def orbital():
    # Split prow to starboard, with the drive halo riding ahead of the aft hull.
    begin(0,0)
    hull('iron',[(-44,3,-2,4,1,1),(-34,6,-6,6,2,2),(-12,8,-7,7,2,2),
        (16,8,-5,6,2,1),(31,6,-2,6,1,1),(44,2,3,5,.4,.5)],label='Spine')
    hull('white',[(-42,3,2,5,1,1),(-25,7,3,9,2,1),(-1,9,2,7,2,1),
        (25,9,1,5,1,1),(41,5,3,6,.7,.8),(46,2,5,6,.2,.2)],label='Crest')
    hull('paint',[(-19,4,-8,1,1,1),(-5,9,-7,3,2,1),(29,7,-4,2,1,1),(42,3,2,4,.5,.4)],label='Hull panels')
    plate('ink',8.2,2,[(5,4),(34,4),(42,5.5),(7,6.4)],'Glass')
    line('arc',9.27,21,5.1,10,2.87,2.16,.54)
    for j in range(4):
        y=-10+j*8
        plate('steel',8.62,2,[(y,-6),(y+4,-5.6),(y+8,.6),(y+1,1.4)],'Vents',.94)
        beam('gold',(9.53,y+4.4,-4.75),(9.53,y+7.2,.2),.35,n=4)
    face('white',0,3,9.1,13,22,5.5,1.5,'Hangar')
    face('ink',6,3,9.7,3,19,2.52,1)
    line('arc',7.6,3,9.62,7,2.44,1.82,.76)
    for j in range(3):
        y=j*4-2
        face('paint',0,y,12,9,3.6,3,.65,'Aerial base')
        mast(0,y,12,12-j*3)
    beam('steel',(0,-3,17),(0,6,17),.33,n=5)
    box('gold',0,-3,16,2,5,1)
    hub('iron',(6,-18,0),7.3,20,16,X,'Spindle')
    hub('gold',(11,-18,0),8.4,2.4,16)
    hub('ink',(14.46,-18,0),5.96,3.8,12)
    # Sun kites on a swept open truss. Each is a bevelled solar laminate.
    for j in range(3):
        y=9+j*7.7;h=21-j*2.31
        beam('iron',(-3,y,3),(-3,y+3,h+1),.82,.41,5)
        plate('paint',-1.85,1.96,[(y,7),(y+6,8),(y+8,h),(y+2,h+2)],'Sail',.94)
        beam('gold',(-1.06,y+2,h+2),(-1.06,y+8,h),.41,n=4)
        beam('white',(-1,y,7),(-1,y+2,h+2),.34,n=4)
        for q in range(3):
            t=(q+1)/4
            beam('steel',(-1,y+2*t,7+(h-5)*t),(-1,y+6+2*t,8+(h-8)*t),.19,n=4)
    # Ventral radiation fins leave gaps between the engines.
    for j in range(3):
        y=5+j*9
        plate('iron',0,9,[(y-4,-2),(y+8,-1),(y+1,-16+j*2),(y-6,-17+j*2)],'Radiator')
        plate('white',4.34,2,[(y-4,-4),(y+4,-3),(y,-14+j*2),(y-5,-15+j*2)],'Ceramic')
        for q in range(2):beam('paint',(5.6,y+q*2,-6),(5.6,y-3+q*2,-13+j*2),.53,n=4)
    for j in range(3):
        z=-3+j*4
        hub('steel',(0,-39,z),3.5,13,10,Y)
        hub('ink',(0,-46,z),3,3,10,Y)
        hub('arc',(0,-48,z),2.5,2,10,Y)
    # Ribbed afterdeck, insulated service ducts and radial antenna guard.
    for j in range(5):
        y=-37.+3.2*j
        face('paint',5.82,y,1.8,1.47,2.97,7.14,.68,'Service doors')
        line('white',6.53,y,4.1,1,1,2,.67)
    for s in sides:
        beam('steel',(5,s*1,2),(8,s*8,-3),.7,n=6)
        mast(-1,-27+4*s,5,7+s*2)
        hub('iron',(s*4,-26,-3),3.61,25,8,Y)
        hub('steel',(s*4,-38,-3),3.07,3.71,8,Y)
        plate('gold',s*6.6,1.22,[(-38,2),(-32,5),(-21,5),(-21,3)],'Rear hull')
        # Petal thrusters with ceramic shutters.
        for j in range(3):
            y=2+j*9
            beam('iron',(s*3.21,y,-6),(s*4,y-1,-12),.91,n=6)
            box('ink',s*4,y-1,-13,3.54,4,2.6)
    hub('steel',(0,33,2),3.46,21,8,Y)
    hub('gold',(0,43,2),2.38,4,8,Y)
    beam('iron',(0,42,3),(0,52,4),.88,.38,6)
    hub('arc',(0,52,4),.64,1.61,7,Y)
    for i in range(3):
        y=7+5*i
        beam('iron',(9,y,2),(10,y+2,0),.84,n=5)
        beam('white',(9,y,2.7),(10,y+1,1.71),.55,n=5)
    # Counterweight hub with long open spokes and 4 marked cargo bays.
    begin(0,1)
    hub('steel',(0,0,0),6,6,16)
    rim('white',(2,0,0),6.18,1.6,3.5,16)
    hub('ink',(3,0,0),4.41,2,12)
    hub('arc',(4.1,0,0),2.41,.78,12)
    rim('iron',(0,0,0),18.2,2.28,4.9,36)
    rim('white',(2.6,0,0),18.5,1.7,1.1,36)
    for j in range(6):
        a=tau*j/6
        beam('white',point(0,5,a-.31),point(0,17,a+.13),.88,1.23,6)
        beam('steel',point(0,5,a-.48),point(0,17,a-.3),.45,.7,5)
        radial('iron',0,17,a,0,7,6,7)
        radial('gold',3.62,17,a,0,2,5,5)
        radial('ink',4.35,17,a,0,1.1,3.8,2.41)
        radial('arc',5.11,17,a,0,1,1.8,1.92)
        rim('arc',(2.7,0,0),16.23,.7,1.34,4,0,(a+.21,a+.81))
        for k in range(2):
            u=a+.34+.33*k
            radial('steel',0,17.31,u,0,6.1,3.76,2.2)
            radial('white',0,19.2,u,0,4.1,1.55,1.4)
        radial('ink',1.86,8.65,a,0,3.7,2.71,3.15)
        radial('gold',3.53,8.65,a,0,.91,1.53,2.11)
    # Packet service at lower altitude.
    begin(0,2)
    hull('white',[(-12,1.4,-1,1,.3,.4),(-5,3.2,-2,2,.7,.8),(6,2,-1,2,.5,.3),(12,1,.8,1.8,.2,.2)])
    box('paint',2.3,-2,0,2,10,2.4)
    line('arc',3.44,-2,.25,4,2.14,1.8,.56)
    for s in sides:
        plate('gold',s*2,.8,[(-13,4),(-9,-1),(-3,0)],'Tail')
        hub('iron',(s*3.1,-7,0),1.33,8,7,Y)
        hub('arc',(s*3.1,-11,0),1.21,1.2,7,Y)


def foundry():
    # Two refractory towers cradle an open load bay. The weight moves with
    # the trolley along a rack. Engine outriggers remain fixed on the rails.
    begin(1,0)
    face('iron',0,0,5,10,85,6,1.21,'Box girder')
    face('paint',0,0,9,9,89,3.5,.91,'Overhang')
    beam('steel',(5,-43,2),(5,43,2),.64,n=6)
    beam('gold',(5.21,-44,10),(5.21,44,10),.51,n=6)
    ribs(5.41,0,5,15,5.46,5,.4)
    lamp('flame',5.77,0,7.61,.53,83,.49)
    for s in sides:
        y=30*s
        hull('iron',[(y-10,3,-9,9,1,1),(y-6,9,-12,13,2,2),(y+5,9,-12,13,2,2),(y+11,5,-5,7,1,1)],label='Counterweight')
        face('paint',8,y,1,5,16,21,3,'Shield')
        face('ink',10.1,y,3,3,12,12,2,'Mouth')
        for j in range(5):
            lamp('flame',11.75,y+j*2.11-4.22,3,.54,1.19,9.4)
        for z in [10,-4]:box('gold',10.61,y,z,1.3,16.5,1.35)
        for q in sides:
            beam('steel',(11,y+7*q,-9),(11,y+7*q,10),.76,n=5)
            hub('iron',(2*q,y,-8),4.4,9,10,Z)
            hub('steel',(2*q,y,-13),4.9,3,10,Z)
            hub('flame',(2*q,y,-14.8),4.16,1,10,Z)
        for j in range(3):
            x=-3+3*j
            u=y+s*(-6+5.7*j);h=26-j*4+(s+1)*.7
            beam('iron',(x,u,10),(x,u,h),2.76,1.7,10)
            hub('steel',(x,u,h-1.81),2.54,2.7,10,Z)
            hub('gold',(x,u,h-.15),2.91,.91,10,Z)
            hub('ink',(x,u,h+.36),1.76,.4,10,Z)
            hub('flame',(x,u,h-3.61),2.36,1.16,10,Z)
        # Hanger brackets, catwalk and long tension members.
        plate('paint',-.5,4,[(s*28,9),(s*17,9),(s*23,22),(s*25,20)],'Anchor')
        for i in range(2):
            beam('iron',(2,s*22,21-i*2),(2,s*(i*7+1),10),.37,n=5)
        beam('gold',(7,s*26,10),(7,s*40,-7),.79,n=6)
        mast(-1,s*41,10,7)
        hull('paint',[(y-14,3,-5,-2,.5,.5),(y-7,6,-8,-2,1,1),(y+6,6,-8,-3,2,2),(y+12,3,-6,-2,.5,.5)],-3.43)
        for q in sides:
            beam('ink',(-2,y+q*7,-4),(-2,y+q*7,-18),.45,n=4)
            beam('gold',(-2,y+q*7,-15),(-2,y+q*7,-18.2),.65,n=5)
    for i in range(3):
        face('steel',0,i*7-6,11,7,6.5,3,.7)
        line('arc',3.61,i*7-6,11,3,1.68,1.29,.79)
    # Balance pods on exposed hinges with insulated vertical pipe loops.
    for s in sides:
        y=30*s
        for k in sides:
            u=y+8.41*k
            pipe('steel',[(5,u,9),(9.1,u,13),(12,u,10),(12,u,-6),(8,u,-8)],.81,6,'Cooling pipes')
            hub('gold',(12,u,5),1.11,1.42,6,Z)
            hub('iron',(12,u,-1),1.24,1.26,6,Z)
        face('iron',10,y,-7,4,13,4,.82,'Keel')
        line('gold',12,y,-7,6,2.06,1.41,1.31)
        # Hood plates make stacks readable in silhouette.
        for j in range(3):
            x=-3+3*j
            u=y+s*(-6+5.7*j)
            hub('steel',(x,u,13.33),3.21,1.24,10,Z)
            hub('paint',(x,u,15.32),2.82,2.76,10,Z)
        hull('iron',[(y-7,3,11,14,1,.6),(y+7,3,11,14,1,.6)],5,'Coffer')
        line('gold',8.07,y,12.4,6,2.05,1.21,.65)
    box('iron',5.2,0,4,2.54,37,1.61,'Track')
    # Travelling fly-crane. Rig origin rides at z=4 on upper rail.
    begin(1,1)
    face('paint',6,0,0,5,13,7,1.47,'Trolley')
    for s in sides:
        hub('ink',(8.7,4*s,0),2.3,2,10)
        hub('iron',(3.81,3.56*s,0),1.64,2.25,10)
        hub('gold',(10,4*s,0),1.4,1.44,8)
        beam('steel',(6,s*5,-2),(3,s*7,-16),.53,n=5)
        beam('iron',(6,s*4,-2),(2,s*3,-16),.42,n=5)
        beam('gold',(5,s*5,-9),(4,s*6,-13),.47,n=5)
    column('iron',[(-25,4,2,0,1),(-23,6,2,0,1),(-15,8,2,0,1),(-13,6,2,0,1)],12)
    for z,r,m in [(-15,8.9,'paint'),(-18,8.2,'flame'),(-20,7.75,'paint'),(-24,6.11,'gold')]:
        hub(m,(2,0,z),r,1.4,12,Z)
    for j in range(8):
        a=tau*j/8
        beam('steel',(2+8*cos(a),8*sin(a),-15),(2+6*cos(a),6*sin(a),-24),.45,n=4)
    hub('ink',(2,0,-25),4.7,3,10,Z)
    hub('flame',(2,0,-27),3.5,1.8,10,Z)
    begin(1,2)
    face('iron',0,0,0,6,20,4,1)
    face('paint',0,6,2,6.8,9,4.6,1)
    line('arc',3.42,7,3,3,2,1.5,.67)
    for s in sides:
        hub('steel',(0,s*8,-1),3.57,5,9,Z)
        hub('flame',(0,s*8,-4),2.8,1.5,9,Z)
        beam('iron',(0,s*5,0),(0,s*4,-7),.5,n=4)
    face('gold',0,0,-7,6,10,4.81,.66)
    for j in range(4):box('iron',3,j*2.4-3.6,-7,1,1,5)

def glacier():
    # A hanging radio observatory under two airship flotation cells.
    begin(2,0)
    for s in sides:
        y=s*23
        capsule('white',0,y,0,43,10.71,9.61)
        capsule('paint',-6,y,-4,37,7.64,7)
        for j in range(4):
            k=y-10+j*6
            h=9.4 if j in (1,2) else 8.76
            hub('steel',(0,k,0),h+1.25,1.48,14,Y)
            hub('paint',(0,k,0),h+1.38,.85,14,Y)
        plate('paint',9.4,3,[(y-13,-2),(y+12,-2),(y+9,3),(y-11,4)],'Ridge')
        line('arc',11,y,0,7,2.7,1.75,.66)
        box('iron',-1,y,-8,8,21,5)
        for j in sides:
            y2=y+j*9
            beam('iron',(1,y2,-7),(1,s*14+j*3,-15),.48,n=5)
            beam('paint',(7,y2,-6),(4,s*14+j*2,-15),.42,n=5)
            beam('gold',(6.4,y2,-7),(4.9,s*14+j*2,-14),.37,n=5)
            hub('iron',(j*4,y,-10),3,6,8,Z)
            hub('arc',(j*4,y,-13),2,.95,8,Z)
        mast(0,s*25,8,5 if s<0 else 8)
        beam('paint',(0,s*33,3),(0,s*40,10),3,.6,5)
        hub('steel',(0,s*42,0),3,5.46,8,Y)
        hub('arc',(0,s*44.72,0),2,1,8,Y)
    hull('iron',[(-23,2,-17,-14,.4,.4),(-12,5,-21,-12,2,2),(13,5,-21,-12,2,2),(24,3,-16,-13,1,.5)],label='Cabin')
    face('paint',4,0,-16,4,34,7,2)
    face('ink',6,0,-15,2,31,3,1)
    line('arc',7.2,0,-15,10,3,2.1,.83)
    hull('paint',[(-12,3,-5,3,1,1),(0,6,-7,4,2,2),(12,3,-5,3,1,1)])
    hub('iron',(0,0,0),4,31,12,Z)
    hub('gold',(0,0,1),5,3,12,Z)
    for s in sides:
        beam('steel',(0,0,-12),(0,s*12,-5),.77,n=5)
        beam('white',(0,s*6,-2),(0,s*12,-13),.84,n=5)
        beam('steel',(0,0,-16),(0,s*18,-13),.83,n=5)
        mast(1,s*11,-18,-6,'white','arc')
    hub('gold',(0,0,-22),5,4,8,Z)
    beam('steel',(0,0,-23),(0,0,-31),1.4,.44,7)
    # Intake grille bands and aft radiator fins.
    for s in sides:
        y=23*s
        for i in range(4):
            face('iron',9.41,y-6+i*4.22,-4,1.81,3.18,2.7,.51,'Shutter')
        plate('gold',8.78,1.88,[(y-11,4),(y-4,7),(y+9,5),(y+9,3)],'Stripe')
        beam('white',(4,s*36,3),(4,s*40,13),1.6,.29,6)
        band('paint',s*39,3.2,[(-5,3),(1,5),(6,14),(5,17),(-6,10)],'Steering fin')
        beam('gold',(6,s*39,11),(6,s*39,16),1.11,n=5)
        # Sleeping cabins below the gas cells.
        hull('paint',[(y-5,2.8,-11,-7.19,.9,.8),(y+5,2.8,-11,-7.19,.9,.8)],5.34,'Blister')
        line('arc',8.07,y,-9,4,2.09,1.54,.77)
        ribs(5,9*s,-8,3,3.6,6,.36)
    for j in range(6):
        box('steel',4,-9+j*3.6,-20,2.4,2.51,2.5)
    box('ink',4,0,-18,3.19,27,1.51)
    # Open paraboloid with azimuth scan. Axis points above the horizon.
    begin(2,1)
    hub('steel',(0,0,1),5,4,12,Z)
    hub('arc',(0,0,2.7),5.19,.93,12,Z)
    for s in sides:
        beam('iron',(0,3*s,2),(1,5*s,8),1.17,n=5)
        beam('gold',(0,4*s,4),(3,11*s,9),.63,n=5)
    def dish(r,t,h):
        return add((0,0,7),rot((h,r*cos(t),r*sin(t)),1,-.77))
    loft('Paraboloid','white',[[dish(r,tau*j/24,h) for j in range(24)] for r,h in [(2,-2),(8,-.5),(14,4),(14,5),(8,1.11),(2,-.4)]],True)
    loft('Collar','gold',[[dish(r,tau*j/24,h) for r,h in [(13.2,3),(14.51,3.42),(14.51,5.29),(13.2,5.12)]] for j in range(24)],True)
    for i in range(8):
        a=tau*i/8
        beam('paint',dish(1,a,-2),dish(14,a,3.86),.59,n=5)
        if i%2==0:beam('steel',dish(13.64,a,4),dish(.8,a,13),.32,n=5)
    beam('iron',dish(0,0,-3),dish(0,0,14),1,.64,7)
    beam('arc',dish(0,0,12),dish(0,0,15),1.64,n=7)
    begin(2,2)
    capsule('white',0,0,0,20,4.2,3.5,9)
    hub('paint',(0,-5,0),4.31,2,8,Y)
    for s in sides:
        beam('ink',(0,s*5,-1),(0,s*3,-5),.49,n=5)
    face('iron',0,0,-5,3.73,9,3.83,1)
    line('arc',2,0,-5,3,2.14,1.58,.92)


def ward():
    # Suspended city garden. Canopy lanterns float above a tapering inverted
    # drum anchored by twin counterbalances. The upper arcade rotates.
    begin(3,0)
    column('iron',[(-27,2),(-18,6),(-14,14),(-4,26),(0,27),(5,19)],20)
    for z,r,d,m in [(-23,5,2,'arc'),(-16,11,3,'steel'),(-13,17,2,'gold'),(-9,22,2,'paint'),
                    (-4,27,2,'arc'),(-1,30,3,'iron'),(2,29,3,'paint'),(5,22,4,'steel'),(8,18,3,'ink')]:
        hub(m,(0,0,z),r,d,20,Z)
    for j in range(16):
        sector(tau*j/16)
        beam('steel',(29,0,0),(10,0,-18),1.24,.58,6)
        beam('paint',(19,0,-8),(5,0,-22),.67,.42,6)
        if j%2==0:
            beam('arc',(30,0,2),(34,0,8),.45,n=5)
            beam('iron',(28,0,0),(35,0,7),1.53,.55,5)
            hub('gold',(35,0,8),1.41,3,6,Z)
            shard('flame',35,0,9,1.61,5)
        else:
            box('gold',28,0,.4,4,6,4,'Coping')
            box('ink',29.89,0,.4,1.78,4.81,3.23,'Glass')
    sector()
    # Bifurcated garden wings droop below the wheel's swept volume.
    for s in sides:
        hull('paint',[(29*s,4,-4,0,1,1),(34*s,7,-9,-2,2,2),(45*s,2,-5,2,.7,.7)])
        beam('gold',(3,21*s,-7),(3,45*s,0),1.23,.66,6)
        beam('steel',(0,29*s,-3),(1,37*s,-12),1.5,1,6)
        for i in range(3):
            y=s*(32+i*4)
            x=2-2*i
            depth=12+i*4
            beam('iron',(x,y,-4),(x,y,-depth),.36,n=4)
            shard('flame' if i!=1 else 'arc',x,y,-depth,1.4,5)
        for i in range(3):
            y=s*(35+i*3);x=1.5*i
            stem=5+i*4
            beam('iron',(x,y,-4),(x,y,stem),.86,.37,5)
            crown('paint',x,y,stem,7,5,3,1)
            crown('gold',x,y,stem+1.46,5,3.8,1,.8)
    # Ochre papered galleries staggered around the lower observatory.
    for k in range(12):
        sector(tau*(k+.5)/12)
        face('iron',21,0,-6,5,9,3.31,.8,'Courtyard')
        line('gold',23.39,0,-6,3,2.57,1.58,1.81)
        # Shrine pendants under the cantilever.
        if k%2==0:
            beam('gold',(17,0,-10),(17,0,-16),.51,n=4)
            shard('flame',17,0,-16,1,3.2)
    sector()
    # Temple brush and ribbon-lit crown.
    column('iron',[(8,10),(12,11),(21,6),(29,4),(35,1.5)],10)
    for i in range(3):
        z=19+i*5
        r=10-i*2
        hub('ink',(0,0,z),r,2.84,12,Z)
        hub('arc',(0,0,z+1),r+.24,.75,12,Z)
        hub('paint',(0,0,z+2.31),r-.61,1.73,12,Z)
    mast(0,0,34,5,'gold','arc')
    hub('ink',(0,0,9.52),15,2.4,20,Z,'Saddle')
    begin(3,1)
    rim('ink',(0,0,0),25,12,4,24,2)
    rim('gold',(0,0,-1.31),26,3.4,2,24,2)
    rim('arc',(0,0,1),25.52,2,1,24,2)
    for j in range(8):
        sector(tau*j/8)
        # Folding lotus balustrade and overhanging eaves.
        band('paint',0,11,[(14,0),(21,0),(31,11),(23,9)],'Petal',.91)
        band('gold',0,9,[(22,6),(33,12),(32,14),(25,11)],'Eaves')
        beam('iron',(18,0,2),(18,0,10),2.37,1.56,6)
        crown('steel',18,0,10,7,9,3,1.26)
        crown('gold',18,0,12,9,10,1.45,1.3)
        box('arc',21.6,0,10,1,5,.92)
        for t in sides:
            beam('steel',(20,4*t,4),(31,4*t,12),.49,.34,5)
            beam('paint',(17,4*t,12),(23,3*t,16),.72,.41,6)
            shard('gold',23,3*t,16,.91,3.52)
        if j%2==0:
            mast(18,0,12,5,'iron','flame')
            beam('arc',(30,0,10),(33,0,15),.64,n=5)
    begin(3,2)
    hull('paint',[(-13,1.36,2,3,.2,.2),(-7,3,-2,2,1,1),(7,3,-2,2,1,1),(13,1.36,2,3,.2,.2)])
    for j in range(3):
        y=j*5-5
        box('gold',0,y,2,3.71,4.62,3.6)
        line('flame',2.01,y,2.6,2,2,1.6,1.62)
        beam('iron',(0,y,-1),(0,y,-6),.47,n=4)
        shard('arc',0,y,-6,1.45,4)
    crown('iron',0,0,4,6.61,17,1.34,1.1)

def skyline(c):
    # Static outer terraces wrap the flanks. Leave the eclipse and central
    # gates clear. No camera tracking, so translation creates true parallax.
    begin(c,3)
    for j,angle in enumerate([48,69,94,116,143,171,199,222,248,276,297,317]):
        sector(radians(angle))
        x=335+17*(j%4)
        top=65+8*((j*7+2*c)%5)
        for k in (-1,0,1):
            y=34*k
            z=top*(1-.26*abs(k)+.13*sin(j+k*3))
            # Local negative X faces the arena.
            if c==0:
                face('haze',x,y,z/2,21,23,z,5)
                face('far',x-10,y,z*.76,5,13,z*.34,2)
                box('haze',x-13,y,z*.79,4,3,z*.36)
                box('far',x,y,z*.54,24,25,4)
                if not k:
                    beam('haze',(x,0,z-2),(x,0,z+18),2.4,.51,5)
                    hub('far',(x,0,z+7),7,2,8,Z)
                    box('haze',x,0,z*.47,10,106,5)
            if c==1:
                beam('haze',(x,y,0),(x,y,z),16,9,8)
                hub('far',(x,y,z-6),11,7,8,Z)
                hub('haze',(x,y,z),12,5,8,Z)
                if not k:
                    box('haze',x,0,z*.36,14,120,7)
                    for s in sides:
                        beam('far',(x-4,s*43,z*.34),(x-4,s*22,z*.58),2,n=4)
                        beam('haze',(x+3,s*22,0),(x+3,s*22,z*.64),4,n=5)
            if c==2:
                column('far',[(0,39,x,y,1.3),(z*.61,23,x-8,y+2,1.21),(z,4,x-2,y+7,1)],7)
                beam('haze',(x-18,y,1),(x-11,y+8,z*.9),12,2,6)
                if not k:
                    hub('haze',(x-6,0,z*.93),12,8,8,Z)
                    beam('haze',(x-6,0,z*.93),(x-6,0,z+14),3,1,5)
            if c==3:
                crown('haze',x,y,z*.5,24,25,z,6)
                for v in range(3):
                    box('far' if v%2==0 else 'haze',x,y,z-v*8,29+v*2,29+v*2,5)
                box('far',x-12,y,z*.51,3,9,z*.72)
                if not k:
                    beam('haze',(x,0,z),(x,0,z+17),6,1,6)
                    box('haze',x,0,z*.52,18,112,6)
def build():
    models.clear()
    for i,g in enumerate([orbital,foundry,glacier,ward]):
        g();skyline(i)
if __name__=='__main__':build();write()
