"""ORRERY. Articulated maritime automaton in centimeters. Python authoring and Blender scene export."""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians,degrees,atan2,acos
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
# Slightly muted metal so the signal surfaces and specular peaks carry the hierarchy.
palette=dict(ink='11162b',night='352e68',lapis='3761a4',sea='167e80',iron='536582',
             steel='bcc9d6',ivory='fff0cd',brass='c37d31',sun='f4c357',ice='57ecff',hot='ff400d')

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
    global current,offset,spin
    current=models[name]=[]
    offset=pivot;spin=0
def solid(label,mat,verts,faces):
    pts=[sub(rot(p,0,spin),offset) for p in verts]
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
        return add(p,q if axis==0 else (q[1],q[0],q[2]))
    loft(label,mat,[[v(arc[0]+(arc[1]-arc[0])*i/n,t,rad) for t,rad in
        [(-depth/2,r-w),(depth/2,r-w),(depth/2,r),(-depth/2,r)]] for i in range(n+int(not sealed))],sealed)
def plate(mat,x,depth,coords,label='Inlay',shrink=1):
    # Convex outlines in the YZ plane, cast with a slight draft towards the front.
    y0,z0=map(lambda a:sum(a)/len(a),zip(*coords))
    loft(label,mat,[[(x+dx,y0+(y-y0)*s,z0+(z-z0)*s) for y,z in coords] for dx,s in [(-depth/2,1),(depth/2,shrink)]])
def keel(mat,sections,label='Hull',n=12):
    loft(label,mat,[[(x+rx*cos(i*tau/n),y+ry*sin(i*tau/n),z) for i in range(n)] for x,y,z,rx,ry in sections])
def eye(mat,x,y,z,r,l,n=12):hub(mat,(x,y,z),r,l,n)
def tris(prims):
    for label,m,verts,faces in prims:
        for face in faces:
            for j in range(1,len(face)-1):
                yield m,verts[face[0]],verts[face[j+1]],verts[face[j]]
def write():
    for key,prims in models.items():
        lines=[]
        for mat,a,b,c in tris(prims):
            color=' '.join(str(v) for v in bytes.fromhex(palette[mat]))
            coords=' '.join(f'{v:.3f}'.rstrip('0').rstrip('.') if abs(v)>=.0005 else '0' for v in a+b+c)
            lines.append(f'{color} {coords}\n')
        (OUT/(key+'.tri')).write_bytes(''.join(lines).encode('ascii'))
        print(key,len(lines),len(set(m for _,m,*_ in prims)))

def tube(m,sections,title='Spun housing',n=12,closed=False):
    loft(title,m,[[(x+r*cos(tau*j/n),y+r*sin(tau*j/n),z) for j in range(n)] for x,y,z,r in sections],closed)
def lathe(m,rings,n=12,closed=False,label='Circular collar'):
    tube(m,[(0,0,z,r) for z,r in rings],label,n,closed)
def band(m,y,d,coords,title='Inset',shrink=1):
    x0,z0=map(lambda a:sum(a)/len(a),zip(*coords))
    loft(title,m,[[(x0+(x-x0)*s,k,z0+(z-z0)*s) for x,z in coords] for s,k in [(1,y-d/2),(shrink,y+d/2)]])
def box(m,x,y,z,l,w,h,title='Inset'):
    band(m,y,w,[(x-l/2,z-h/2),(x+l/2,z-h/2),(x+l/2,z+h/2),(x-l/2,z+h/2)],title)
def ship(m,profile,label='Waterline'):
    # Octagonal chamfered stations, forward +X.
    loft(label,m,[[(x,y+w*j,z+h*k) for j,k in [(-1,.5),(-.73,1),(.73,1),(1,.5),(1,-.46),(.59,-1),(-.59,-1),(-1,-.46)]] for x,y,z,w,h in profile])
def at(a,r,z):return (r*cos(a),r*sin(a),z)

def section(m,x,d,points,label='Gold leaf',draft=.89):
    plate(m,x,d,points,label,draft)
def polar(a,r,y=0):
    return r*cos(a)-y*sin(a),r*sin(a)+y*cos(a)
def plaque(m,x,d,a,coords,tag='Dial index',shrink=.86):
    section(m,x,d,[polar(a,r,t) for r,t in coords],tag,shrink)
def arc(m,x,r,w,d,a,b,n=8,label='Radial bead'):
    rim(m,(x,0,0),r,w,d,n,0,(a,b),label)
def jeweled(m,x,y,z,r,h,n=10):
    loft('Cut cabochon',m,[[(xx,y+q*r*cos(tau*i/n),z+q*r*sin(tau*i/n)) for i in range(n)] for xx,q in [(x-h*.5,.72),(x,1),(x+h*.68,.72),(x+h,.32)]])
def optic():
    part('orrery_eye')
    # The eye remains inside a 34 cm sphere, under the innermost bearing.
    loft('Optic housing','ink',[[(x,r*cos(tau*i/20),r*sin(tau*i/20)) for i in range(20)]
        for x,r in [(-27,10),(-19,22),(-4,30),(8,28),(16,23),(22,19)]])
    rim('brass',(-1,0,0),30.7,4,7,20)
    rim('sun',(11,0,0),27.7,4,3,20)
    rim('ivory',(17,0,0),24,4,5,20)
    eye('ink',20,0,0,20.2,6,20)
    rim('hot',(23,0,0),18.9,4,3,20)
    eye('ink',25,0,0,15.6,3,16)
    # Layered iris, split vertical pupil and a pair of asymmetric light catches.
    jeweled('hot',27,0,0,14.7,4.4,16)
    section('ink',31,2.8,[(-4.6,0),(-1.4,10),(1.4,10),(4.6,0),(1.4,-10),(-1.4,-10)],'Pupil')
    section('ivory',31.9,.85,[(2,6),(5,10),(9,8),(8,4),(4,3)],'Catchlight')
    eye('ivory',31,-7,-4,1.45,1.5,7)
    for i in range(8):
        a=tau*i/8
        plaque('brass',20,4,a,[(18,-2),(24,-3),(23.5,3),(18,1)],'Iris petal')
        plaque('ink',22.1,.8,a,[(19.5,-.66),(22.9,-1.14),(22.9,1.14),(19.5,.66)])
        plaque('sun',24.5,2.6,a+.29,[(15,-.38),(18.8,-1.1),(18.8,1.1),(15,.38)])
        for j in range(2):
            # Narrow black cuts in the radiant iris, outside the visible pupil.
            plaque('ink',24.68,.52,a+.095+j*.11,[(16,-.28),(18.5,-.15),(18.5,.15),(16,.28)])
    for s in sides:
        hub('brass',(-6,s*23,0),7,7,10,Y,'Pupil gimbal')
        hub('ink',(-6,s*27,0),5,2,8,Y)
def dials():
    part('orrery_iris')
    # Smallest ring. Three illuminated sickles framing the central hot pupil.
    rim('ink',(0,0,0),41,5,6,32)
    rim('brass',(2,0,0),41.9,2.1,4,32)
    for i in range(3):
        a=tau*i/3+pi/6
        arc('ivory',4,39,3.5,3,a-.75,a+.54,7)
        arc('ice',5.7,38,1.37,1.5,a-.63,a+.26,6)
        plaque('brass',5,5,a+.75,[(36,-3),(39,-8),(43,-3),(42,4),(37,6)],'Pivot')
        p=(7.7,*polar(a+.75,39.5))
        hub('ink',p,3.3,2,8)
        hub('ice',add(p,(1,0,0)),1.7,2,6)
    part('orrery_horizon')
    # The divided meridian has four cardinal spears and winged compass points.
    rim('night',(0,0,0),54,5,7,32)
    rim('sun',(2,0,0),55.2,1.85,5,32)
    for i in range(4):
        a=tau*i/4
        arc('brass',3.5,51.2,2.5,3,a+.16,a+1.41,8)
        for j in range(5):
            b=a+(j+1)*pi/12
            r=59.2 if j==2 else 56.9
            plaque('ivory',5.5,4,b,[(51,-1.6),(r,-.81),(r,.81),(51,1.6)],'Minute scale')
        plaque('brass',5,7,a,[(46.7,0),(51,-10),(61,0),(51,10)],'Compass spear')
        plaque('ink',9,2,a,[(48,0),(51,-7),(59.6,0),(51,7)])
        plaque('ice',10,2.4,a,[(48.8,0),(51,-4.4),(57.4,0),(51,4.4)])
        for s in sides:
            plaque('sun',7.5,3,a,[(51,s*9),(55,s*5),(58,s*12),(56,s*11)],'Fleur')
    part('orrery_orbit')
    # Largest gimbal. Three deployment lights separated by counterweight fins.
    rim('ink',(0,0,0),70,4,8,36)
    rim('brass',(3,0,0),71.2,3,6,36)
    for i in range(3):
        a=tau*i/3+pi/2
        arc('sun',5.8,68,2.4,2,a+.16,a+1.91,11)
        arc('ice',-3,71,2,3,a+.29,a+1.78,10)
        for s in sides:
            plaque('brass',3,7,a,[(66,s*2),(74,s*2),(76,s*18),(71,s*12)],'Bowsprit')
            plaque('ink',7,3,a,[(69,s*4),(73,s*5),(74,s*13)],'Wing face')
            plaque('sun',5,6,a+pi/3,[(67,s*2),(81,s*.6),(70,s*6)],'Needle')
        p=polar(a,74)
        eye('ink',2,*p,10,13,10)
        eye('sun',9,*p,8.8,4,10)
        eye('ink',11,*p,6.7,3,10)
        jeweled('ice',13,*p,5.85,4.6,8)
        for j in range(6):
            q=a+.37+j*.27
            plaque('sun',6.5,2,q,[(68,-1.4),(72,-1.3),(72,1.3),(68,1.4)],'Fine index')
        for s in sides:
            # Engraved clock tabs with V and double slash indices.
            q=a+pi/3+s*.406
            plaque('brass',4,6,q,[(65,-5),(71,-6),(76,-5),(76,5),(71,6),(65,5)],'Watch tablet')
            plaque('ink',7.6,2,q,[(66,-4),(75,-4),(75,4),(66,4)],'Watch face')
            for j in sides:
                start=1.93*j if s==1 else .38*j
                end=1.93*j if s==1 else 2.6*j
                beam('sun',(9,*polar(q,67.6,start)),(9,*polar(q,73.4,end)),.77,n=4,label='Watch mark')


def armor():
    part('orrery_hull')
    keel('ink',[(-20,0,-22,22,26),(-18,0,-13,26,46),(-19,0,5,30,53),(-27,0,35,36,67),
        (-28,0,65,32,64),(-26,0,81,27,41),(-27,0,94,21,22)],'Pressure mantle',10)
    keel('night',[(-42,0,-7,15,35),(-48,0,31,25,56),(-50,0,69,26,56),(-46,0,92,17,45)],'Backplate',8)
    # Spinal housing with exposed radial teeth and a tapered pendant.
    for x,r,l,m in [(-66,39,15,'ink'),(-74,35,7,'brass'),(-78,30,6,'night'),(-82,15,6,'sun'),(-85,11,4,'ink'),(-87,7,5,'ice')]:
        eye(m,x,0,49,r,l,12)
    for i in range(8):
        a=tau*i/8
        section('brass',-82,5,[(y,z+49) for y,z in (polar(a,r,k) for r,k in [(16,-3),(30,-2),(30,2),(16,3)])],'Escapement')
    # Bore never enters the orbiting annuli. A descending keel keeps the silhouette bipedal.
    eye('ink',6,0,57,28,28,12)
    eye('brass',16,0,57,24,12,12)
    eye('ink',24,0,57,16,12,12)
    section('brass',8,12,[(-35,2),(35,2),(26,-19),(0,-42),(-26,-19)],'Keel apron')
    section('night',15,7,[(-26,-3),(26,-3),(21,-15),(0,-35),(-21,-15)])
    for i in range(3):
        d=i*7
        section('sun',20,3,[(-12+i*2,-8-d),(12-i*2,-8-d),(0,-16-d)],'Rank')
    for s in sides:
        # Fixed shoulder towers. The telescopes pivot independently in front.
        beam('ink',(-24,s*33,32),(-21,s*99,25),25,18,8)
        for y,r,l,m in [(57,30,26,'night'),(68,29,7,'brass'),(76,23,14,'ink'),(83,23,4,'sun')]:
            hub(m,(-22,s*y,28),r,l,10,Y)
        beam('brass',(-43,s*53,86),(-17,s*87,27),10,8,6)
        beam('ink',(-42,s*36,86),(-20,s*73,34),12,13,6)
        hub('ink',(-49,s*50,67),22,32,10,Y)
        hub('brass',(-49,s*66,67),15,5,10,Y)
        # Hip trunnions and boiler pipes.
        hub('night',(-20,s*32,3),20,26,10,Y)
        hub('brass',(-20,s*46,3),16,6,10,Y)
        hub('ink',(-20,s*51,3),9,7,8,Y)
        beam('brass',(-46,s*15,21),(-64,s*16,98),9,6,8)
        beam('ink',(-64,s*16,96),(-64,s*16,110),8,7,8)
        beam('ice',(-64,s*16,108),(-64,s*16,113),6,n=6)
        for j in range(3):
            beam('brass',(-59,s*(28+j*8),43),(-72,s*(32+j*8),82-j*3),4,n=6)
        for z in (-1,8,17):
            section('ivory',7,10,[(s*12,z),(s*43,z+10),(s*43,z+15),(s*12,z+5)],'Pilothouse grille')
        for i in range(3):
            eye('ink',5,s*(51+i*7),24,2.75,8,6)
            eye('sun',9,s*(51+i*7),24,1.6,2,6)
        # Chained vents on the reverse side. A close flanking player sees a
        # deliberate second face instead of an unfinished extruded rear cap.
        for j in range(3):
            y=(12+12*j)*s
            beam('ink',(-74,y,76-j*5),(-74,y,89-j*5),5,n=6)
            beam('brass',(-78,y,77-j*5),(-78,y,87-j*5),2,n=5)
def sail(s):
    part('orrery_port' if s<0 else 'orrery_starboard')
    def vane(m,x,d,pts,title='Solar blade',k=.91):
        section(m,x,d,[(s*y,z) for y,z in pts],title,k)
    # Fan vanes are elongated and split, with negative space between the tips.
    for i in range(3):
        y=13+i*24;z=97-i*i*10
        base=i*8
        vane('ink',-6+5*i,13,[(base-7,3),(base,35),(y+3,z),(y+13,z-25),(base+18,6)])
        vane('brass',1+5*i,8,[(base-4,12),(base+2,36),(y+3,z),(y+12,z-26),(base+13,17)])
        vane('night',6+5*i,6,[(base+1,24),(base+4,37),(y+3,z-10),(y+8,z-26),(base+11,21)])
        vane('ice',10+5*i,3,[(base+5,34),(y+3,z-14),(base+10,29)],'Navigation slit')
        vane('sun',10.8+5*i,2,[(base+4,24),(base+10,22),(base+12,24),(base+6,26)],'Vane ferrule')
        vane('sun',-14+5*i,4,[(base+1,25),(y+2,z-8),(base+12,18)],'Rear filigree')
    vane('night',0,29,[(-12,-4),(9,-23),(55,-1),(51,30),(3,29)],'Fan nacelle')
    vane('brass',16,7,[(1,-9),(14,-14),(50,6),(48,21),(6,16)])
    vane('ink',20,6,[(6,-6),(16,-9),(44,6),(44,15),(9,11)])
    for i in range(3):
        vane('sun',24,3,[(18+6*i,0+3*i),(21+6*i,-1+3*i),(26+6*i,8+2*i),(22+6*i,9+2*i)],'Gill')
    for x,r,d,m in [(14,16,17,'ink'),(23,12,6,'brass'),(26,9,4,'night'),(29,5,4,'ice')]:
        eye(m,x,s*4,0,r,d,8)
    beam('brass',(-9,s*30,10),(-14,s*58,28),5,3,6)
    beam('sun',(-14,s*58,28),(-16,s*78,32),3,.8,5)
def cannon():
    part('orrery_lance')
    # Balanced around Y. Both arms share this source, winding and finish data.
    for y,r,l,m in [(0,24,35,'night'),(0,20,44,'brass'),(0,14,50,'ink'),(0,9,53,'sun'),(0,5,56,'ice')]:
        hub(m,(0,y,0),r,l,10,Y)
    for x,r,d,m in [(-25,15,21,'ink'),(-34,11,8,'brass'),(23,18,32,'ink'),(21,19,11,'brass'),
             (46,14,34,'night'),(35,16,5,'sun'),(61,15,6,'brass'),(76,11,29,'ink'),
             (91,14,17,'brass'),(101,15,7,'ink'),(105,14,4,'sun'),(108,11,4,'ink'),(110,8,3,'ice')]:
        eye(m,x,0,0,r,d,10)
    for i in range(4):
        a=tau*i/4+pi/4
        def p(x,r):return (x,*polar(a,r))
        beam('brass',p(21,16),p(55,15),3.7,2.9,6)
        beam('ice',p(62,12),p(87,11),2.15,1.6,5)
        beam('sun',p(86,12),p(103,12),2.4,n=5)
        plaque('sun',29,6,a,[(12,-2),(18,-3),(18,3),(12,2)],'Cog')
    band('ink',0,12,[(2,18),(11,29),(37,29),(57,19),(43,13),(16,11)],'Rangefinder')
    band('brass',0,14,[(9,21),(15,28),(31,28),(46,21)],'Armored telescope')
    eye('ice',49,0,23,4,7,6)
    for s in sides:
        for i in range(3):
            band('sun',s*17,5,[(39+i*6,-5),(43+i*6,-5),(48+i*6,5),(44+i*6,5)],'Counter')
        for i in range(5):
            a=i*tau/5
            hub('ink',(13*cos(a),s*22,13*sin(a)),2,3,5,Y,'Date wheel')
        for j in range(2):
            beam('ink',(-44-j*9,s*8,18),(-42-j*9,s*8,-8),6,n=6,label='Coolant return')
            beam('brass',(-44-j*9,s*8,13),(-44-j*9,s*8,6),6.3,n=6,label='Filter collar')
        beam('ink',(-16,s*8,11),(-37,s*8,24),5,3,6)
        beam('brass',(-37,s*8,24),(-65,s*8,17),4,3,6)
        beam('ink',(-65,s*8,17),(-60,s*8,-16),3,4,6)
        beam('ink',(-60,s*8,-16),(-29,s*8,-4),4,6,6)


def legs():
    part('orrery_thigh')
    for y,r,d,m in [(0,15,21,'ink'),(0,12,27,'brass')]:
        hub(m,(0,y,0),r,d,8,Y)
    beam('ink',(0,0,-7),(0,0,-34),12,9,8)
    for s in sides:
        beam('brass',(-6,s*10,-3),(-6,s*9,-34),4,2.8,6)
    section('night',9,13,[(-11,-4),(11,-4),(14,-17),(7,-30),(-7,-30),(-14,-17)],'Thigh casting')
    section('brass',16,4,[(-10,-10),(10,-10),(12,-20),(0,-29),(-12,-20)])
    section('ink',18,3,[(-8,-14),(8,-14),(0,-26)])
    section('ice',20,2,[(-5,-16),(5,-16),(0,-23)])
    part('orrery_shin')
    for r,d,m in [(14,27,'ink'),(11,31,'sun'),(7,35,'night')]:
        hub(m,(0,0,0),r,d,8,Y)
    beam('ink',(0,0,-6),(0,0,-39),13,9,8)
    section('brass',9,14,[(-15,1),(0,10),(15,1),(11,-22),(0,-34),(-11,-22)],'Gaiter')
    section('night',16,5,[(-12,0),(0,6),(12,0),(9,-22),(0,-31),(-9,-22)])
    for i in range(3):
        q=-3-i*5
        for s in sides:
            beam('sun',(19,s*7,q),(19,s*.3,q-4),1.2,n=5)
    for s in sides:
        beam('brass',(-8,s*7,-3),(-9,s*6,-20),4,n=6)
        beam('ink',(-9,s*6,-20),(-6,s*6,-36),3,n=6)
        hub('ink',(0,s*18,0),5.6,3,8,Y,'Knee gimbal')
        hub('sun',(0,s*19,0),3.5,3,6,Y,'Knee gimbal')
    part('orrery_boot')
    keel('ink',[(5,0,-14,22,16),(5,0,-10,24,17),(3,0,-4,21,16),(0,0,4,13,12)],'Stomper',8)
    keel('brass',[(5,0,-9,24,16),(5,0,-6,24,16),(3,0,-3,20,15)],'Skirt',8)
    for s in sides:
        ship('night',[(7,7*s,-5,6,6),(21,7*s,-7,7,7),(32,7*s,-9,6,5)],'Cloven cleat')
        section('sun',32,2,[(s*2,-6),(s*11,-6),(s*10,-11),(s*3,-11)],'Strike face')
        hub('ink',(0,s*11,0),8,7,8,Y)
        hub('brass',(0,s*15,0),5,4,8,Y)
    band('brass',0,13,[(-14,-8),(-21,-6),(-19,5),(-10,0)],'Heel')
def create():
    models.clear()
    optic();dials();armor();legs();cannon()
    for s in sides:sail(s)
def scene():
    import bpy
    from mathutils import Vector
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    s=bpy.context.scene
    s.unit_settings.system='METRIC'
    s.unit_settings.scale_length=.01
    s.render.engine='BLENDER_WORKBENCH'
    s.render.resolution_x=1350;s.render.resolution_y=1120
    s.render.threads_mode='FIXED';s.render.threads=1
    s.render.fps=24;s.frame_end=193
    s.display.shading.color_type='MATERIAL'
    s.display.shading.show_cavity=True
    s.view_settings.view_transform='Standard'
    mats={}
    for name,code in palette.items():
        m=bpy.data.materials.new(name)
        rgb=bytes.fromhex(code)
        m.diffuse_color=tuple(((val/255+.055)/1.055)**2.4 for val in rgb)+(1,)
        m['rgb']=list(rgb)
        mats[name]=m
    root=bpy.data.objects.new('ORRERY',None)
    s.collection.objects.link(root)
    root.location=(0,0,85)
    root.empty_display_size=5
    pivots=[];pool={}
    for i,(name,p,r) in enumerate(cycle(0)):
        label='orrery_'+name
        group=bpy.data.collections.new(label)
        s.collection.children.link(group)
        pivot=bpy.data.objects.new(label,None)
        pivot.parent=root;pivot.empty_display_size=3
        pivot['file']=label+'.tri';pivot['slot']=i
        group.objects.link(pivot)
        pivots.append(pivot)
        if name not in pool:
            pool[name]=[]
            for title,m,vs,fs in models[label]:
                mesh=bpy.data.meshes.new(title)
                mesh.from_pydata(vs,[],[(f[0],f[j],f[j+1]) for f in fs for j in range(1,len(f)-1)])
                assert not mesh.validate(verbose=True)
                mesh.update()
                mesh.materials.append(mats[m])
                pool[name].append(mesh)
        for mesh in pool[name]:
            ob=bpy.data.objects.new(mesh.name,mesh)
            ob.parent=pivot
            group.objects.link(ob)
    for f in range(1,194):
        for obj,(_,p,(pitch,yaw,roll)) in zip(pivots,cycle((f-1)/24)):
            obj.location=p
            obj.rotation_euler=(-radians(roll),-radians(pitch),radians(yaw))
            obj.keyframe_insert(data_path='location',frame=f)
            obj.keyframe_insert(data_path='rotation_euler',frame=f)
    for k,v in [('Patrol',1),('Raise telescopes',30),('Broadside',51),('Lock horizon',84),
                ('Sweep',93),('Three-body charge',117),('Release',137),('Braked',156)]:
        s.timeline_markers.new(k,frame=v)
    cam=bpy.data.cameras.new('Officer study');cam.type='ORTHO';cam.ortho_scale=420;cam.clip_end=1600
    ob=bpy.data.objects.new('Officer study',cam)
    ob.location=(810,-233,205)
    ob.rotation_euler=(Vector((0,0,122))-Vector(ob.location)).to_track_quat('-Z','Y').to_euler()
    s.collection.objects.link(ob);s.camera=ob
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            region=area.spaces.active
            region.region_3d.view_perspective='CAMERA'
            region.overlay.show_overlays=False
            region.shading.color_type='MATERIAL'
    s.frame_set(130)
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'Orrery.blend'),compress=True)


CENTER=(46,0,57)
def move(v,r):
    pit,yaw,roll=r
    return rot(rot(rot(v,0,-radians(roll)),1,-radians(pit)),2,radians(yaw))
def smooth(t):
    t=min(1,max(0,t));return t*t*(3-2*t)
def stride(s,w,movement,down):
    t=s*sin(w)*movement; lift=max(0,s*cos(w))**2*movement
    hip=(-26,s*32,-4-down)
    foot=(-25+17*t,s*32,-71+12*lift)
    x,y,z=sub(foot,hip);d=sqrt(x*x+z*z)
    a=atan2(x,-z)+acos((d*d+37*37-38*38)/(2*d*37))
    knee=add(hip,(37*sin(a),0,-37*cos(a)))
    shank=atan2(foot[0]-knee[0],knee[2]-foot[2])
    yield 'thigh',hip,(degrees(a),0,0)
    yield 'shin',knee,(degrees(shank),0,0)
    yield 'boot',foot,(0,0,0)
def pose(walk,moveamt,spin,c,mode,k,exposed,aim=(-5,0),hurt=0):
    down=1.6*moveamt*sin(walk*2)+4.6*exposed+2*k
    yield 'hull',(-3*k,0,-down),(-3*exposed+2*k,2*moveamt*sin(walk),1.6*moveamt*cos(walk))
    eye=add(CENTER,(-3*k,0,0))
    yield 'eye',eye,(aim[0]+5*k-7*exposed,aim[1],-4*hurt)
    for s in sides:yield from stride(s,walk,moveamt,down)
    for s in sides:
        ready=c if mode!=2 else 0
        pitch=-22+22*ready+aim[0]*ready+9*k-9*exposed
        yaw=s*(3-6*ready)
        yield 'lance',(-15-9*k,s*104,24-down),(pitch,yaw,0)
    sweep=c*(1 if mode==2 else .47)
    for s,name in zip(sides,('port','starboard')):
        yield name,(-49,s*51,58-down),(-7-8*exposed,0,s*(-7+21*sweep+25*exposed+6*k))
    q=radians(spin)
    unlocked=(1-exposed)*(1-c*.66)
    for name,p,y,r in [('iris',24*sin(q),11*cos(q),-1.91*spin),
                       ('horizon',-15*cos(q*.73),16*sin(q*.73),1.22*spin+45),
                       ('orbit',9*sin(q*.82),-11*cos(q*.82),-.72*spin)]:
        yield name,CENTER,(p*unlocked,y*unlocked,r)
def cycle(t):
    mode=0 if t<2.74 else 1 if t<4.61 else 2
    fire=[2.08,3.83,5.67][mode];age=t-fire
    wind=[.86,1.09,1.06][mode]
    c=smooth(1+age/wind)*(1-smooth(age/.34))
    k=smooth(age/.06)*(1-smooth((age-.06)/.23))
    exposed=smooth((t-5.97)/.29)*(1-smooth((t-7.2)/.62))
    movement=1-smooth((t-.82)/.46)+smooth((t-7.48)/.48)
    def integrated(start,duration):
        return max(0,min(duration,t-start))
    spin=44*t+sum(117*integrated(t0,.64) for t0 in [1.5,3.22,5.05])-44*integrated(6.1,1.25)
    return pose(t*tau*1.5,movement,spin,c,mode,k,exposed,(-4+4*cos(2*t),9*sin(t*3)))
if __name__=='__main__':
    create()
    OUT.mkdir(parents=True,exist_ok=True)
    write()
    if 'bpy' in sys.modules:scene()

