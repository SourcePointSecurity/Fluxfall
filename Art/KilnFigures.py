"""Furnaceback. Castings and rig-local geometry in centimeters. Shared fabrication primitives from Sanctuary."""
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

# The furnace procession. Smoked indigo and vermilion porcelain separate the
# black flexible laminations from the brass. Three reserved lighting swatches.
labels={1:'Furnaceback'}
paints=dict(ink='13172a',ash='232535',iron='363c54',lapis='465271',alloy='63718a',zinc='9eb2bf',
    coal='34232e',char='531f2b',crust='802c2c',slag='c2432f',red='e45a36',verm='fa8652',
    rubber='100f1d',ox='664036',cu='a5633d',copper='cd753e',bronze='b8894d',gold='e8ab5b',rim='fdd694',
    ivory='f4dcab',bone='cfab77',milk='fef1cf',flint='385263',edge='4b8695',jade='64c2bc',
    lamp='fff0ff',cue='ff355c',aux='fe355c')
def channel(actor,j,aux=False):
    if aux:return {2:1,10:1,11:1,0:5,16:5}.get(j,-1)
    if j==3:return 1
    if j==10 or j==31:return 2
    if j==11 or j==32:return 3
    if j in (15,16):return 4
    if j in (18,21,19,22,25,28):return 5
    return 0
def colors(actor=1,proof=False,tier=0):
    return dict(paints,lamp='ff8c3f',cue='ff7b32',aux='ffd677') if proof else paints
def joints(actor=1):
    return ('mantle','kiln','skull','eye','maw','tusk_l','tusk_r','scour',
         'ear_l','ear_r','vent','vent','root','bellow','bellow','neck','nozzle',
         'arm','fore','pad','arm','fore','pad','ham','heel','pad','ham','heel','pad',
         'flue','flue','hood','hood')
def tag(actor,j,far=False):
    return 'furnaceback_'+joints(actor)[j]+('_lo' if far else '')
def bolt(p,r=2,axis=X,alloy='gold',seat='ink'):
    hub(seat,p,r,.98,9,axis,'Recess')
    hub(alloy,add(p,mul(axis,.58)),r*.63,.87,6,axis,'Bolt')
def inset(p,x,y,mat='gold'):
    side('ink',*p,x,1.8,y,1.1,'Keyway')
    side(mat,p[0],p[1]+(.71 if p[1]>0 else -.71),p[2],x*.85,1.46,y*.69,.71,'Inlay')
def axes2(roll,pitch,yaw,pivot):
    def mapper(x,y,z):
        return add(pivot,rot(rot(rot((x,y,z),0,-radians(roll)),1,-radians(pitch)),2,radians(yaw)))
    return mapper
def etched(s,mat,path,w,y,d,title='Marquetry'):
    band(mat,s*y,d,[(x,z)for x,z in path],title,.93)

def hauberk():
    # Saddler's pattern, broad over the shoulders, tapered at the rump.
    scallop('ash',[(-108,0,0,17,20,.8),(-103,0,-2,37,37,.77),
        (-85,0,-3,53,51,.71),(-56,0,-8,59,60,.78),(-12,0,-11,56,59,.82),
        (22,0,-5,59,57,.82),(54,0,1,66,55,.74),(79,0,9,53,43,.81),(91,0,6,31,29,.97)],'Boiler hide',lod(16,8))
    scallop('iron',[(-111,0,4,21,20,.8),(-103,0,6,41,32,.77),(-89,0,6,54,44,.68),
        (-70,0,12,59,42,.74),(-53,0,11,59,43,.69)],'Crupper',lod(14,7))
    scallop('ink',[(-54,0,4,54,46,.73),(-47,0,-3,61,53,.72),
         (12,0,-4,60,57,.82),(28,0,3,54,48,.75)],'Storm cloth',lod(14,7))
    # Double front yoke and breast drafting plate.
    spine('iron',[(20,41,-41,43,13,11),(43,61,-45,53,15,12),(74,52,-44,42,11,13),(89,27,-31,25,7,6)],'Chest')
    for s in sides:
        def y(k):return s*k
        # Deep red forge blanket and floating side gussets with a shallow
        # relief of three poured streams. Riveted apron folds under the ribs.
        blanket=[(-51,-21),(-53,37),(12,39),(14,-20),(-17,-50)]
        band('cu',y(58),9,blanket,'Burnished selvedge')
        band('crust',y(62),7,[(-48,-19),(-49,34),(9,36),(10,-19),(-17,-45)],'Fire blanket')
        band('slag',y(66),2,[(-44,-16),(-46,31),(6,32),(7,-15),(-17,-40)],'Porcelain')
        # Hip joint. Only the outside rim of the wheel is proud of the plate.
        hub('ink',(-72,y(50),-6),35,19,lod(16,8),Y,'Flywheel')
        hub('iron',(-72,y(58),-6),31,13,lod(16,8),Y,'Gearcase')
        hub('cu',(-72,y(64),-6),22,5,lod(16,8),Y,'Saddle boss')
        hub('ink',(-72,y(67),-6),16,6,lod(14,7),Y,'Washer')
        hub('gold',(-72,y(70),-6),9,5,lod(8,6),Y,'Journal')
        # Scalloped shoulder at the head of each foreleg.
        band('lapis',y(55),16,[(15,-19),(15,21),(40,42),(68,24),(73,-7),(45,-34)],'Trapezius',.89)
        band('iron',y(64),6,[(22,-14),(18,17),(41,37),(65,19),(64,-1),(43,-29)],'Trapezius return')
        cable('cu',s,[(-86,41,28),(-74,51,42),(-54,56,43),(22,56,48),(48,44,43)],4.3,lod(9,5),'Manifold')
        side('ox',-19,y(62),23,60,13,14,2,'Retainer')
        if low:
            band('gold',y(67),3,[(-34,-7),(-17,14),(-2,-6),(-17,-31)],'Insignia')
            band('ink',y(70),4,[(-30,-7),(-17,11),(-6,-6),(-17,-25)],'Insignia')
            band('cue',y(73),4,[(-23,-8),(-17,4),(-10,-9),(-17,-17)],'Brand')
            continue
        # A pair of offset lozenges forms the foundry charter. The badge
        # sits inside the textile edge. Fragments catch the light in profile.
        for m,z,w,h,t,d in [('gold',-5,18,24,67.8,3),('char',-5,15.4,20.6,69,2.7),
                            ('copper',-5,11.2,15.6,70.3,2.4),('ink',-5,8.7,13.7,71.8,2.3),
                            ('cue',-4,6,9.1,73,2)]:
            band(m,y(t),d,[(-18-w,z),(-18,z+h),(-18+w,z),(-18,z-h)],'Forge charter')
        for i in range(3):
            for j in sides:
                q=-18+j*(19+i*2.38)
                band('verm' if i==1 else 'cu',y(67.2),1.4,
                    [(q,-13),(q+1.2,-12),(q+2.3,13),(q+1,13)],'Brocade cord')
        for sx in (-41,-29,-7,3):bolt((sx,y(69),23),2.2,mul(Y,s))
        side('bronze',-19,y(68),29,52,6,3,.64,'Welt')
        for i in range(4):
            cable('ink',s,[(-89+i*10,36,33),(-78+i*10,52,35),(-75+i*10,56,44)],2,6,'Furnace sleeve')
        for dx,r,thick,material in [(62,30,3,'zinc'),(65.5,22.3,2,'bronze'),(70.1,14.4,2.2,'copper'),(73,7.8,1,'ox')]:
            rim(material,(-72,y(dx),-6),r,thick,2.4,16,1,label='Bearing ring')
        for i in range(8):
            a=tau*(i+.5)/8
            hub('lamp' if i%2==0 else 'ink',(-72+26*cos(a),y(64),-6+26*sin(a)),2.4,3,6,Y,'Trenches')
        cable('bronze',s,[(-85,42,30),(-75,45,48),(-53,50,51),(14,50,54),(42,41,49)],2.2,6,'Return')
        for i in range(4):
            band('ink',y(68),3,[(29+6*i,5-5*i),(33+6*i,8-5*i),(48+6*i,25-5*i),(43+6*i,24-5*i)],'Lamella')
        # Mounted pipe brackets backing the twin shoulders.
        for z in (2,24):hub('bronze',(46,y(61),z),7,26,9,Y,'Cylinder mount')
    # Heat shutters and recessed coolant grille toward players circling behind.
    face('ink',-108,0,4,10,44,34,8,'Rear pressure port')
    face('iron',-113,0,4,6,37,28,6,'Pressure plate')
    for j in (-1,0,1):face('cue',-116,0,8-6*j,2,26-4*abs(j),3,.8,'Pressure seam')
    if low:return
    # Scored exhaust eyebrows and a bronze firebreak on the tail yoke.
    for x,y,z in [(-109,-22,10),(-109,22,10)]:
        face('bronze',x,y,z,6,5,25,1.5,'Corner band')
        bolt((x-3,y,z+8),1.9,(-1,0,0))
    for s in sides:
        cable('bronze',s,[(-106,25,17),(-93,31,37),(-77,32,47),(-53,34,49)],4,8,'Heat sink')
        for x,z in [(-116,-4),(-116,10)]:bolt((x,s*16,z),1.8,(-1,0,0))
        for i in range(5):
            q=64+i*4
            cable('cu',s,[(q,16,-45+i*2),(q,34,-35+i*2),(q,39,-18+i*2)],1.8,5,'Chest rib')

def kiln():
    # A brick-lined portable furnace fixed in a steel and copper saddle.
    # Barrel bore faces backwards. Concentric nickel rings frame molten slag.
    spine('ox',[(-60,32,-17,12,6,6),(-49,53,-19,11,5,4),(20,51,-20,11,6,5),(54,36,-18,13,9,5)],'Saddle')
    spine('iron',[(-57,25,-10,28,4,9),(-42,41,-12,44,8,7),(15,40,-11,38,6,9),(42,28,-7,22,7,5)],'Forge')
    side('cu',-5,0,29,65,63,15,4,'Forge mouth')
    turned('ink',[(-65,22),(-59,29),(-46,28)],lod(16,9),0,15,'Cowl')
    hub('cu',(-64,0,15),21,7,lod(16,9),X,'Door ring')
    hub('cue',(-68,0,15),16,4,lod(14,7),X,'Throat')
    for i in (-1,0,1):
        face('ink',-70,i*8,15,5,3,35-4*abs(i),.6,'Grille')
    for s in sides:
        column('ink',[(16,21,-7,s*26,1),(28,21,-7,s*26,1),(34,18,-7,s*26,1)],lod(12,7),tag='Flue well')
        # Flared stone chimney sockets backed by two concentric vents.
        column('crust',[(13,23,-7,s*26,1),(28,22,-7,s*26,1)],lod(12,7),tag='Drum')
        hub('bronze',(-7,s*26,27),22.2,4,lod(14,7),Z,'Brace')
        panel=[(-42,12),(-37,31),(7,32),(27,15),(16,-1),(-28,-3)]
        band('ink',s*41,10,panel,'Brick walls')
        band('crust',s*46,6,[(-40,12),(-34,29),(6,29),(24,14),(14,1),(-28,1)],'Kiln')
        band('cue',s*49,4,[(-35,13),(-31,25),(4,25),(17,13),(11,7),(-25,6)],'Molten')
        for q in range(lod(6,3)):
            x=-29+q*lod(7.8,17)
            band('iron',s*52,6,[(x-5,5),(x-1,4),(x+5,27),(x,28)],'Tuyere')
        if low:continue
        for x in (-42,20):
            side('bronze',x,s*40,14,11,15,24,4,'Kiln cheek')
            for z in (8,21):bolt((x,s*48,z),2.3,mul(Y,s))
        side('alloy',-11,s*48,2,54,9,6,2,'Ash tray')
        side('bronze',-9,s*50,-6,58,8,5,1.1,'Upper tie')
        cable('ink',s,[(-52,33,6),(-55,35,32),(-44,32,45),(-17,30,42)],4.3,8,'Radiator')
        cable('gold',s,[(-46,35,7),(-48,40,28),(-36,42,39),(-21,38,37)],2.2,7,'Radiator')
        cable('bronze',s,[(42,31,12),(32,40,24),(19,41,30),(9,41,31)],3.6,7,'Stirrup')
        for x in (-29,-9,11):bolt((x,s*52,2),1.9,mul(Y,s))
    if low:return
    rim('gold',(-67,0,15),21.6,1.9,3,20,0,label='Throat lip')
    rim('ink',(-70,0,15),17.9,1.6,2,20,0,label='Latch')
    for i in range(9):
        a=tau*i/9
        bolt((-62,24.25*cos(a),15+24.25*sin(a)),2,(-1,0,0))
    # Arch, feed adjuster and heat rails on the black forward wall.
    face('bronze',32,0,20,9,40,21,3.3,'Gable')
    face('ink',36,0,23,7,34,17,2.5,'Gable')
    for q in range(5):
        face('cue',40,(q-2)*6,23,3,3,13-3*abs(q-2),.7,'Heat gauge')
    # Crown visible while player vaults the back.
    for j in range(4):
        x=11+j*5.25
        crown('cu',x,0,38-j*2.2,3,46-j*4,9,.81,'Pressure key')
    for x in (-22,-9,4):
        hub('ink',(x,0,42),6,7,8,Z)
        hub('gold',(x,0,46),4,3,6,Z)
    for s in sides:
        cable('iron',s,[(42,29,-1),(38,32,25),(18,35,36),(1,32,36)],4,6,'Stirrup')
        cable('slag',s,[(37,18,9),(38,23,27),(21,24,37),(7,23,38)],2.3,6,'Valve')

def flue():
    # Telescopes into the drum and exhales through a divided exhaust crown.
    n=lod(12,6)
    column('iron',[(-13,12),(7,13),(15,16),(19,13),(27,14)],n,tag='Flue')
    column('cue',[(4,14),(14,14.4)],n,tag='Band')
    hub('cu',(0,0,16),16,6,n,Z,'Upper binding')
    hub('gold',(0,0,26),17,5,n,Z,'Lip')
    hub('ink',(0,0,22),16.1,3,n,Z,'Soot return')
    hub('ink',(0,0,28),13.5,6,n,Z,'Soot')
    hub('cue',(0,0,31),10.2,3,n,Z,'Heat')
    if low:return
    for j in range(6):
        a=tau*j/6; k=len(current)
        band('ink',0,4.6,[(8,0),(14,-2),(17,15),(11.5,16)],'Splitter')
        band('crust',0,6,[(10,13),(16,12),(18,24),(16,30),(14,31)],'Firescale')
        box('rim',16.3,0,17,1.4,4,2.9,'Dry joint')
        fit_after(k,lambda x,y,z:rot((x,y,z),2,a))
    rim('zinc',(0,0,28),16.5,1.7,3,14,2,label='Lip')
    rim('lamp',(0,0,32),8,2,1.8,14,2,label='Curl')

def switch():
    # Woven steel tail with a little coal shovel on the end.
    path=[(1,0,0),(-14,0,7),(-26,0,1),(-39,0,-14),(-45,0,-39),(-39,0,-56)]
    pipe('ink',path,[9,8,5.6,5,4,3.6],lod(10,5),'Braid')
    band('iron',0,14,[(-47,-39),(-39,-42),(-28,-57),(-27,-66),(-40,-62),(-46,-54)],'Spade')
    band('bronze',0,16,[(-45,-54),(-32,-55),(-26,-66),(-40,-62)],'Spade lip')
    if low:return
    for i in range(1,5):
        v=unit(sub(path[i+1],path[i-1]))
        hub('cu',path[i],8.5-i*.5,6,8,v,'Tail ring')
        hub('gold',path[i],9-i*.5,2,8,v,'Tail ring')
    for s in sides:
        cable('gold',s,[(1,6,3),(-14,6,7),(-26,5,2),(-39,5,-14),(-45,5,-39),(-39,5,-50)],1.62,6,'Harness')
        hub('ink',(-38,s*7,-50),3,3,6,Y)
        hub('lamp',(-38,s*8,-50),2.4,2,6,Y)

def skull():
    # Broad, domed forehead. The two small natural eyes look down the trunk.
    # The much larger center eye is the pressure release in the hammered mask.
    scallop('ink',[(-32,0,-4,32,35,.85),(-17,0,5,47,46,.85),(10,0,9,51,49,.87),
            (29,0,5,42,44,.81),(43,0,-2,21,28,.73)],'Skull block',lod(18,9))
    for s in sides:
        wrap('iron',41,18,s,[(12,-29),(26,-34),(45,-13),(43,22),(27,30),(13,17)],'Cheek',.79,.28)
        wrap('slag',35,18,s,[(8,35),(23,10),(48,11),(54,34),(31,53),(14,56)],'Brow',.8,.39)
        wrap('gold',45,8,s,[(18,6),(46,10),(51,22),(24,20)],'Eyebrow',.96,.23)
        wrap('ink',48,7,s,[(14,5),(25,-8),(44,-3),(47,11),(24,10)],'Eye deep',.72,.26)
        wrap('lamp',51,6,s,[(26,0),(37,2),(41,6),(25,4)],'Look',.8,.24)
        wrap('cu',44,8,s,[(23,-9),(28,-23),(42,-9),(45,-3)],'Gland',.73,.24)
        # Long ridge scales, bronze star points behind the cheeks.
        band('crust',s*43,11,[(-16,3),(-20,20),(-4,42),(27,17),(31,5),(11,-9)],'Temporal field')
        hub('cu',(3,s*49,11),17,6,lod(12,6),Y,'Temple')
        if low:continue
        hub('ink',(3,s*52,11),13,5,12,Y,'Temple')
        hub('rim',(3,s*52,11),8,3,8,Y,'Temple')
        for j in range(3):
            x=30+4*j
            wrap('bronze',36+2*j,6,s,[(x-4,36-j*6),(x,34-j*6),(45,29-j*5),(48,32-j*5)],
                'Bronze crest',.95,.27)
        for j in range(3):
            y=28+5*j
            wrap('zinc',47.3,4,s,[(y,-19+j*4),(y+5,-13+j*4),(y+6,-9+j*3),(y,-15+j*3)],
                'Moustache serration',.95,.24)
        bolt((39,38*s,-8),2.1)
        bolt((39,34*s,12),1.72)
        cable('cu',s,[(20,37,27),(7,44,36),(-10,40,31),(-29,32,24)],3,7,'Auditory lead')
        cable('iron',s,[(16,41,-18),(8,48,-16),(-14,39,-20),(-26,20,-26)],4.1,7,'Cheek lead')
        for j in range(4):
            plate('gold',26-j*4,7,[(s*6,47+j*1.7),(s*26,42+j*.7),(s*24,50+j*.6),(s*6,60+j*.7)],
                'Roman frieze')
    # Hammered crest, projects forward in a long armored teardrop.
    plate('crust',29,26,[(0,-9),(28,9),(29,32),(15,53),(0,68),(-15,53),(-29,32),(-28,9)],'Crown',.83)
    plate('gold',39,9,[(0,30),(17,44),(0,65),(-17,44)],'Head seal')
    plate('ink',43,5,[(0,35),(12,43),(0,61),(-12,43)],'Head seal')
    plate('lamp',46,3,[(0,40),(6,45),(0,58),(-6,45)],'Head seal')
    turned('iron',[(18,30),(33,33),(46,30),(52,25)],lod(24,10),0,22,'Oculus')
    rim('cu',(47,0,22),29,5,10,lod(24,10),label='Socket')
    if low:return
    rim('rim',(51,0,22),27,1.6,4,24,label='Socket return')
    rim('ink',(54,0,22),25,3,4,24,label='Heat brake')
    for j in range(10):
        a=tau*(j+.5)/10
        radial('gold' if j%2 else 'alloy',50,27,a,22,4.8,6,4.4,'Slot')
        bolt((53,27*cos(a),22+27*sin(a)),1.43)
    for i in (-1,0,1):
        crown('iron',-10,11*i,55-3*abs(i),28,9,11,2,'Poll')
        crown('bronze',0,11*i,59-3*abs(i),18,9,5,1.4,'Poll')

def eye():
    # Fixed core plus annular escapement. Unequal spokes make rotation visible.
    n=lod(19,8)
    hub('ink',(0,0,0),22,10,n,X,'Eye ground')
    rim('gold',(5,0,0),22,1.8,3,n,label='Exhaust lip')
    rim('rubber',(6,0,0),20.4,4.6,4.6,n,label='Dark lip')
    lens('cue',(7,0,0),17.9,9,n,'Sun')
    hub('rubber',(11,0,0),11.8,4.8,lod(12,6),X,'Pupil')
    jewel('cue',(14,0,0),4.7,10.1,6,6,'Pupil lamp')
    if low:return
    for i in range(8):
        a=tau*i/8
        radial('bronze',9,17,a,0,4.8,9,2.3,'Key')
        if i%2==0:radial('ink',8,20,a+.24,0,4,3.9,4,'Knurl')
    rim('copper',(13,0,0),11.9,1.55,1.7,18,label='Oculus')
    rim('lamp',(8,0,0),20.3,.94,2.6,20,arc=(-1.49,-.27),label='Reflection')
    jewel('milk',(16.6,0,0),2.3,4.5,1.8,4,'Lens focus')

def jaw():
    scallop('ink', [(-9,0,-6,17,11,.85),(11,0,-8,32,16,.69),(30,0,-11,24,14,.68),
        (42,0,-6,14,7,.77)],'Muzzle',lod(14,7))
    scallop('cu',[(6,0,-15,20,6,.8),(25,0,-18,24,9,.72),(40,0,-12,15,7,.8)],'Chin',lod(12,6))
    for s in sides:
        hub('iron',(0,s*26,-3),12,10,lod(14,7),Y)
        hub('gold',(0,s*31,-3),9,4,lod(12,6),Y)
        cable('ivory',s,[(24,21,-15),(36,18,-9),(42,16,1)],[6,4.9,1],lod(9,5),'Incisor')
        if low:continue
        hub('ink',(0,s*33,-3),6,5,10,Y)
        hub('bronze',(0,s*35,-3),4,5,6,Y)
        for i in range(3):
            x,y=13+5*i,23-2*i
            beam('bone',(x,s*y,-6),(x+2,s*y,5),3.1,2.7,6,'Molar')
        beam('lamp',(4,s*20,-1),(32,s*10,1),4,2,6,'Breath')
        cable('iron',s,[(3,22,-11),(16,27,-16),(29,19,-22),(38,10,-16)],2.1,6,'Brace')

def tusk(s):
    # Forged from one taper, interrupted only by hot ferrules.
    pts=[(-15,0,3),(5,0,0),(18,3,-11),(28,6,-27),(35,12,-42),(40,23,-55),
        (44,37,-59),(47,50,-54),(47,59,-42),(45,64,-30),(42,64,-20),(37,60,-13),(31,54,-7)]
    widths=[13,16,15,15,13,11.2,9,7.9,6.7,5.6,4.1,2.9,.65]
    path=[(x,y*s,z) for x,y,z in pts]
    def wrap0(p,q):
        return [(x+p,y0*s,z+q)for x,y0,z in pts]
    if low:
        pipe('ivory',path[::2],widths[::2],6,'Forge ivory')
        pipe('crust',path[:4:1],[17,18,20,15.1],6,'Socket')
        pipe('cu',path[2:4],[20,17],7,'Heat sink')
        pipe('lamp',path[9:],[6.2,4.6,3.4,.9],5,'Molten tip')
        for i in (4,6,8):hub('ox',path[i],widths[i]+2.9,4.5,6,unit(sub(path[i+1],path[i-1])),'Ring')
        return
    pipe('bone',path,widths,11,'Forge ivory')
    pipe('ivory',wrap0(1.9,-1.1)[2:10],[14,14,12,10.5,8.6,7.4,6.3,5.1],11,'Veneer')
    pipe('iron',path[:4],[15,18.3,17,16.1],11,'Socket')
    pipe('cu',path[1:3],[18.8,17.8],12,'Heat sink')
    for i in (2,4,6,8,10):
        direction=unit(sub(path[i+1],path[i-1]))
        r=widths[i]
        hub('ox',path[i],r*1.13+1.8,4.8 if i<6 else 3.8,12,direction,'Ferrule')
        hub('gold',path[i],r*1.17+1.9,2,13,direction,'Stamp')
    pipe('lamp',path[9:],[6.3,4.6,3.2,.96],9,'Molten tip')
    # Tapered inlaid channels, not freestanding tubes.
    for a in (-.66,.58):
        points=[]
        for i in range(2,11):
            v=unit(sub(path[i+1],path[i-1]))
            d=unit(cross(v,(0,s,0)))
            # The trim follows the viewer-facing half of the outer curve.
            n=unit(sub(X,mul(v,dot(X,v))))
            g=cross(v,n)
            points.append(add(path[i],mul(add(mul(n,cos(a)),mul(g,s*sin(a))),widths[i]*1.05+.74)))
        pipe('copper',points,[2.2,1.8,1.6,1.42,1.24,1,.9,.78,.58],6,'Refilled seam')
    # A hammer-stamped repair saddle appears only on the port shoulder.
    if s<0:
        cable('ox',s,[(17,19,-12),(25,23,-22),(29,21,-29)],2.8,8,'Repair weld')
        for x,y,z in ((17,20,-12),(28,22,-27)):
            hub('gold',(x,s*y,z),2.2,5,7,Y,'Stud')
    bolt((32,4*s,-7),3)

def ear(s):
    # The great radiator ears echo the rays of a rising sun. Slag channels
    # in stepped fins keep the target bezel separate from the dark hull.
    wrap('ink',-4,26,s,[(-40,-23),(-23,-51),(7,-58),(31,-43),
        (54,21),(49,53),(23,68),(-7,59),(-43,30)],'Fan',.87,.39)
    wrap('crust',6,17,s,[(-26,-32),(6,-54),(29,-41),(51,22),(46,52),(21,65),
         (-5,56),(-37,22)],'Firebox',.92,.4)
    if not low:
        wrap('bronze',10,15,s,[(-23,-31),(5,-53),(27,-39),(48,24),(45,51),(19,63),
            (-3,55),(-34,24)],'Enamel piping',.91,.4)
        wrap('slag',14,12,s,[(-23,-29),(5,-50),(25,-38),(46,26),(40,49),
             (18,59),(-4,51),(-32,24)],'Enamel',.9,.4)
        # Cooled segmented fins that appear as a second silhouette on the turn.
        for i in range(6):
            a=(i-2)*.372
            d=61-i*1.2
            def arc(r,t):return r*cos(t+a),r*sin(t+a)
            wrap('iron',7,10,s,[arc(29,-.236),arc(d-8,-.23),arc(d,.13),
                arc(32,.23)],'Feather',.9,.54)
            wrap('bronze',11,6,s,[arc(d-11,-.17),arc(d-6,-.2),
                arc(d+2,.11),arc(d-4,.16)],'Rib',.88,.54)
        for angle in (-.61,-.19,.22,.61,.98,1.37,1.74):
            def pos(r,a):return (18-.4*r*abs(cos(a)),s*r*cos(a),r*sin(a))
            beam('ox',pos(29,angle),pos(50,angle),3.3,1.9,6,'Manifold fin')
        # Readable rear plumbing.
        hub('ink',(-20,0,0),32,21,14,X,'Ballast')
        hub('cu',(-31,0,0),25,8,14,X,'Pressure cup')
        hub('crust',(-37,0,0),20,10,14,X,'Pressure cup')
        for y in (-1,0,1):
            face('lamp',-42,s*11*y,0,2,3,26-6*abs(y),1,'Reverse strobe')
        cable('bronze',s,[(-16,13,-21),(-24,28,-9),(-27,34,22),(-24,23,43),(-18,8,46)],2.7,7,'Compressor')
        # Twist-ribbon and channels guiding the hinged pressure hood.
        cable('cu',s,[(-14,7,38),(-12,17,52),(-7,36,48),(-11,40,37)],2,6,'Counterbrace')
        for sign in sides:
            cable('bronze',sign,[(11,12,22),(14,16,31),(10,16,41),(2,13,51)],2,6,'Slide rail')
            hub('gold',(10,16*sign,41),3,5,6,X,'Slide cap')
        strap('bronze',[((-16,s*52,19),(-19,s*55,23)),((-14,s*44,49),(-17,s*49,50)),
                      ((-3,s*25,60),(-7,s*29,61))],(2,0,0),'Heat bridge')
    # Vent center is local X26. Bearing extends to a weighty socket behind the skull.
    hub('iron',(-5,-s*38,-1),16,40,lod(9,5),Y,'Ear drum')
    # Fixed post and rim fully surround the moving
    # optical disc. Do not cover the middle or cross X37 inside radius 23.
    moved=lod(20,10)
    hub('iron',(10,0,0),36,29,moved,X,'Extrusion')
    rim('cu',(22,0,0),35.3,5.2,10,moved,label='Bell mouth')
    rim('rubber',(24,0,0),31.4,3.2,7,moved,label='Pinch ring')
    if low:return
    rim('gold',(26,0,0),35.4,1.7,4,moved,label='Lip')
    for i in range(10):
        a=tau*i/10
        radial('ink',26,33,a,0,6,5,7,'Key')
        bolt((29,33*cos(a),33*sin(a)),1.9)
    for i in (0,2,3,5,6,7,8):
        a=tau*i/10
        rim('gold',(23,0,0),38,2.3,6,4,0,(a+.05,a+.35),'Casting')

def vent():
    # Broad twelve-toothed vane around a white-hot aperture. Broken heat
    # sectors stay recognizable on a monochrome display.
    n=lod(16,9)
    hub('rubber',(0,0,0),28,10,n,X,'Stator')
    hub('cue',(5,0,0),24.8,5,n,X,'Radiance')
    hub('rubber',(8,0,0),18.2,5,n,X,'Seal')
    lens('cue',(10,0,0),14.1,8,n,'Heat')
    hub('ink',(13,0,0),6.4,4,lod(10,6),X,'Stem')
    hub('cue',(15,0,0),4.2,3,lod(10,6),X,'Stem')
    rim('rubber',(7,0,0),28,4,4,lod(16,8),label='Blackout')
    for i in range(lod(9,5)):
        a=tau*i/lod(9,5)
        radial('iron',8.5,21,a,0,4.6,10,3 if not low else 5,'Harp')
    if low:return
    rim('bronze',(9,0,0),27.6,.86,2.6,24,label='Splash')
    rim('copper',(10,0,0),16.8,1.8,3,20,label='Hearth ring')
    for i in range(3):
        a=tau*i/3
        radial('rim',12,16,a,0,2.2,5.6,3,'Eccentric')
        radial('ox',9,26,a+.21,0,5.5,4,5.6,'Shutter')

def shutter():
    # Sliding arch rises clear and pulls inboard when the throat opens.
    face('ink',2,0,11,25,47,17,6,'Brow')
    plate('iron',14,12,[(-26,9),(-17,-1),(17,-1),(26,9),(23,18),(0,24),(-23,18)],'Auger',.79)
    plate('bronze',20,6,[(-18,5),(18,5),(16,13),(0,19),(-16,13)],'Auger',.88)
    plate('lamp',23,4,[(-11,9),(11,9),(0,15)],'Pointer')
    if low:return
    for s in sides:
        bolt((20,20*s,10),2.3)
        beam('cu',(-14,18*s,4),(-12,15*s,20),3,3,7,'Track')
        hub('bronze',(-6,16*s,12),5,11,8,X,'Idler')

def trunk(j):
    # Short interchangeable rings with ballistic elbows. Cylinders butt into
    # oversized spherical cuffs to keep the flexible hose closed during fire.
    r=[14.4,12,11.6,10.05,10.7][j]
    n=lod(10,5)
    bead('rubber',(0,0,0),(r*.92,r,r),.92,n,lod(5,3),'Flex')
    if j<4:
        turned('ink',[(-2,r*.8),(4,r),(16,r-1.1),(21,r-2)],n,title='Trunk')
        turned('iron',[(2,r*.95),(6,r+1.5),(14,r+.74),(16,r-1)],n,title='Armored bellows')
        hub('copper',(13,0,0),r+1.42,4,n,X,'Cinch')
        if j==3:hub('lamp',(9,0,0),r+1.53,3,n,X,'Impulse')
        if low:return
        for x in (3.7,15):
            hub('gold' if x>10 else 'ox',(x,0,0),r+1.51,1.4,n,X,'Wire')
        if j!=3:
            for i in range(5):
                a=tau*i/5
                radial('lapis',8,r+1.1,a,0,6,2.1,4,'Strip')
        if j==1 or j==2:
            crown('ink',7,0,r+1.32,6,14,2.2,.74,'Relief')
            for i in range(3):
                crown('gold' if j==1 else 'cu',7,(i-1)*4.3,r+2.33,4.1,1.95,1.3,.39,'Cooling groove')
        for s in (() if j==0 else sides):
            hub('ink',(7,s*(r+1.13),0),4,2.5,9,Y,'Axle')
            hub('bronze',(7,s*(r+2.82),0),2.6,2,7,Y,'Pintle')
    else:
        turned('cu',[(-1,8),(1,12),(6,13.7),(15,12.9)],n,title='Bell')
        hub('ink',(13,0,0),13.6,6,n,X,'Bore')
        hub('cue',(16,0,0),11,4,n,X,'Pressure')
        hub('ox',(17,0,0),6.8,3,lod(9,5),X,'Burner')
        hub('cue',(18,0,0),4.4,2,lod(9,5),X,'Flame')
        if low:return
        rim('gold',(16,0,0),13.82,1.6,3,16,label='Mouth')
        for i in range(7):
            radial('char',10,13,tau*i/7,0,10,3,4,'Tooth')
            radial('lamp',10,14.5,tau*i/7,0,4.3,1.4,2.5,'Pipe heat')

def leg(front,upper):
    n=lod(10,5)
    if upper:
        r=24.5 if front else 28
        bead('ash',(7,0,0),(28,r,r),.8,n,lod(5,3),'Hip')
        turned('iron',[(3,r),(15,r+1.3),(31,r-1),(47,17)],n,title='Shoulder')
        hub('cu',(36,0,0),r-2,6,n,X,'Closure')
        if low:return
        hub('crust',(20,0,0),r+1,16,n,X,'Fire coat')
        for x in (12,26):hub('bronze',(x,0,0),r+1.52,2,n,X,'Binding')
        for s in sides:
            hub('ink',(21,s*r,0),13,5,8,Y,'Clearance')
            hub('copper',(21,s*(r+2),0),10,5,8,Y,'Pivot')
            hub('iron',(21,s*(r+4),0),7,4,7,Y,'Pivot')
            hub('rim',(21,s*(r+5),0),4,4,6,Y,'Pin')
        return
    bead('ink',(0,0,0),(20,19,18),.9,n,lod(4,2),'Knee')
    turned('cu',[(0,17),(18,19),(36,15),(48,16)],n,title='Piston')
    turned('iron',[(10,17),(16,21),(35,20),(37,16)],n,title='Stocking')
    hub('bronze',(34,0,0),20.7,4.3,n,X,'Brace')
    hub('crust' if front else 'iron',(19,0,0),21.9,10,n,X,'Tab')
    if front:
        hub('bronze',(6,0,18),9,9,lod(10,6),Z,'Compression ring')
        hub('ink',(6,0,22),7,4,lod(10,6),Z,'Shock port')
        hub('cue',(6,0,24),4.6,2,lod(10,6),Z,'Shock port')
    if low:return
    for s in sides:
        hub('alloy',(0,s*17,0),11,5,10,Y,'Pin')
        hub('ink',(0,s*20,0),9,4,10,Y,'Washer')
        hub('gold',(0,s*22,0),5,4,7,Y,'Cap')
    for i in range(4):
        radial('iron',23,20.9,tau*i/4,0,15,3.6,7,'Stay')
        radial('lamp',26,22.4,tau*i/4,0,5,1.8,3,'Brake')
    hub('gold',(39,0,0),16,2,n,X,'Wrist')

def shoe():
    n=lod(11,6)
    # The underside is a flat contact oval. The inlaid glowing rail around
    # it lights under pressure, turning the shoe into a launch skate.
    sculpt('rubber',[(-19,2,0,23,21,.72),(-17,2,0,26,23,.72),(-9,2,0,26,23,.72),
        (-6,1,0,24,21,.73)],n,'Sole')
    sculpt('iron',[(-12,1,0,25,22,.8),(-5,0,0,25,23,.74),(2,0,0,23,23,.7),
        (14,0,0,17,17,.72)],n,'Foot')
    column('lamp',[(-14,25.3,2,0,.93),(-11,27,2,0,.932)],n,tag='Skate')
    hub('cu',(0,0,6),22,5,n,Z,'Greave')
    for i in (-1,0,1):
        k=len(current)
        band('bone' if i else 'gold',0,12,[(18,-16),(30,-16),(29,-8),(23,-2),(19,-4)],'Nail',.9)
        if not low:
            band('ivory',0,10,[(25,-12),(30.7,-12),(29,-8),(24,-3)],'Enamel',.9)
            bolt((28,0,-6),1.4)
        fit_after(k,lambda x,y,z:rot((x,y,z),2,.58*i))
    if low:return
    for s in sides:
        side('crust',-5,s*21,-3,19,6,14,3,'Telemetry')
        for x in (-11,-5,1):side('bronze',x,s*24,-3,3,2,9,.62,'Telemetry')
    for y in (-11,-4,4,11):
        box('iron',-22,y,-8,5,4,14,'Shoe fin')
    for i in (-1,0,1):box('ink',0,i*11,-18,38,5,1.98,'Tread')

def build():
    global low
    models.clear()
    for low in (False,True):
        for j,q in enumerate(joints()):
            name=tag(1,j,low)
            if name in models:continue
            part(name)
            if j==0:hauberk()
            elif j==1:kiln()
            elif j==2:skull()
            elif j==3:eye()
            elif j==4:jaw()
            elif j<7:tusk(sides[j-5])
            elif j==7:switch()
            elif j<10:ear(sides[j-8])
            elif j<12:vent()
            elif j<17:trunk(j-12)
            elif j<29:
                if (j-17)%3==2:shoe()
                else:leg(j<23,(j-17)%3==0)
            elif j<31:flue()
            else:shutter()
    low=False
def emit():
    OUT.mkdir(parents=True,exist_ok=True)
    for n,prims in models.items():
        def fixed(x):return f'{x:.3f}'.rstrip('0').rstrip('.') if abs(x)>=.0005 else '0'
        def rgb(m):return ' '.join(str(v) for v in bytes.fromhex(paints[m]))
        text=''.join(rgb(m)+' '+' '.join(map(fixed,a+b+c))+'\n'for m,a,b,c in tris(prims))
        (OUT/(n+'.tri')).write_bytes(text.encode('ascii'))
    lines=['// Generated by KilnFigures.py. Positive scales only.','static constexpr FPart Castings[]={']
    for j,name in enumerate(joints()):
        tracks=[]
        for signal in ('cue','aux'):
            tiers=[any(p[1]==signal for p in models[tag(1,j,far)])for far in (False,True)]
            assert tiers[0]==tiers[1],(name,tiers)
            slot=channel(1,j,signal=='aux') if tiers[0] else -1
            assert not tiers[0] or slot>=0
            tracks.append(slot)
        lines.append(f'    {{TEXT("{tag(1,j)}"),{tracks[0]},{tracks[1]}}},')
    lines+=['};','static_assert(UE_ARRAY_COUNT(Castings)==FurnacebackDrive::Count);']
    for far in (False,True):
        meshes=[models[tag(1,j,far)]for j in range(len(joints()))]
        counts=[sum(1 for _ in tris(g))for g in meshes]
        sections=sum(1+len({p[1] for p in g}&{'cue','aux'})for g in meshes)
        print('low' if far else 'hero',sum(counts),'triangles',sections,'sections',counts)
    (SRC/'FurnacebackParts.inl').write_bytes(('\n'.join(lines)+'\n').encode())
    print(len(models),'meshes')
if __name__=='__main__':build();emit()
