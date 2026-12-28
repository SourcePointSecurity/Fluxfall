"""Brambleheart. Regenerative six-sepal carnivore, dimensions in cm."""
from math import *
from pathlib import Path
import sys
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
POR=OUT.parent/'Portraits'
palette=dict(ink='191228',wood='49233e',leaf='14766e',sage='78c69d',bone='f3e3b7',ruby='be3049',gold='df9445',wine='852337',
    lamp='ff6c92',note='ffb44a',sun='ff9273',amber='ef700e',sap='ffee7a')
def colors(i):return palette
def themeof(key):return 0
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
            coords=' '.join(f'{v:.4f}'.rstrip('0').rstrip('.') if abs(v)>=.00005 else '0' for v in a+b+c)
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


P=dict(hull=(0,0,245),ring=(100,0,315),eye=(137,0,315),petal=(0,0,92),arm=(18,109,178),whip=(122,0,0),leg=(69,69,120),foot=(84,0,-35))
def start(n,absolute=False):
    part('rootwake_'+n,P[n] if absolute else (0,0,0))
def roll(a):
    global spin
    spin=radians(a)
def leaf(m,rows,label='Blade',y=0):
    # X, Z, half width at the shoulders, lower and upper central flutes
    loft(label,m,[[(x,y+w*i,z+h) for i,h in [(0,-lo),(.77,-lo*.54),(1,0),(.84,hi*.38),(0,hi),(-.84,hi*.38),(-1,0),(-.77,-lo*.54)]] for x,z,w,lo,hi in rows])
def barb(m,a,b,c,r=4,n=5,label='Prickle'):
    pipe(m,[a,b,c],[r,r*.57,.4],n,label)
def petal():
    start('petal')
    # Rounded backs lock into the petal bearing. The hooks sweep in front of the eye.
    hub('ink',(0,0,0),13,62,10,Y,'Knuckle')
    for s in sides:
        hub('gold',(0,31*s,0),10,6,8,Y,'Ferrule')
    blade=[(-6,0,28,11,9),(13,-2,42,10,15),(38,-8,43,12,20),(65,-18,38,10,18),(84,-33,29,10,13),
           (99,-50,21,9,10),(108,-68,12,8,7),(112,-86,2,3,4)]
    leaf('ruby',blade,'Enamel')
    leaf('bone',[(15,-5,31,11,6),(39,-13,36,11,7),(65,-26,28,7,7),(86,-39,23,10,5),(100,-55,15,6,4),(105,-74,6,5,6),(105,-89,1,1,2)],'Fang')
    leaf('leaf',[(-5,1,15,6,15),(16,7,35,9,16),(35,5,31,9,15),(64,-2,11,6,5),(75,-13,3,4,6)],'Sepal')
    leaf('gold',[(0,13,4,3,5),(18,21,8,6,7),(37,16,4,6,5),(61,1,1,2,4)],'Keel')
    for s in sides:
        pipe('bone',[(3,s*19,8),(25,s*33,5),(57,s*35,-12),(82,s*27,-30),(100,s*17,-52),(111,s*6,-76)],[3,4,3,3,2,1],5,'Piping')
        barb('leaf',(14,s*17,8),(30,s*22,29),(54,s*19,36),8,label='Crown')
        for i in range(3):
            x=34+i*8;z=12-i*4
            pipe('gold',[(x-12,s*10,z+5),(x,s*(26-i*4),z-5),(x+6,s*(36-i),z-19)],[1.2,2.1,.7],4,'Veins')
    # Projecting nectar pod, dedicated lamp section
    p=(88,0,-26)
    oculus('ink',p,[(-19,10),(-14,17),(-5,25),(5,24),(9,19)],12,'Pod socket')
    rim('gold',add(p,(7,0,0)),24,6,5,12,label='Bezel')
    oculus('note',p,[(4,19),(13,18),(19,13),(22,7)],12,'Nectar')
    leaf('gold',[(33,-20,2,2,3),(67,-29,8,5,6),(92,-50,14,6,9),(104,-69,3,2,5)],'Tongue')
    leaf('ruby',[(70,-33,1,2,4),(88,-48,7,5,7),(94,-54,7,6,7),(101,-62,1,3,5)],'Taste')
    for i in range(4):
        roll(i*90+45)
        # Ring-local claws offset back from the center of the lens
        v=rot((0,0,-26),0,-spin)
        pipe('bone',[add(v,q) for q in ((83,0,20),(96,0,24),(105,0,14))],[4,3,1],5,'Calyx')
    roll(0)
def eye():
    start('eye')
    oculus('ink',(0,0,0),[(-57,20),(-38,43),(-15,54),(0,55),(17,51),(35,40),(45,29)],20,'Vitrous')
    rim('gold',(11,0,0),55,5,7,24,label='Gimbal')
    oculus('lamp',(0,0,0),[(30,37),(38,41),(45,34),(51,24),(54,11)],20,'Iris')
    for i in range(12):
        roll(30*i)
        leaf('leaf',[(-19,47,8,3,6),(5,50,14,5,5),(21,44,12,5,9),(34,39,8,6,6),(44,33,1,3,2)],'Sockets')
        pipe('gold',[(14,0,51),(29,0,46),(39,0,38),(45,0,29)],[2,3,2,.4],4,'Rays')
    roll(0)
    plate('ink',52,10,[(0,31),(10,11),(10,-11),(0,-31),(-10,-11),(-10,11)],'Pupil',.85)
    plate('bone',57,2,[(0,15),(2,1),(0,-14),(-2,-1)],'Slit',.6)
    lens('bone',(57,-5,10),3,3,8,'Reflection')
def ring():
    start('ring')
    rim('ink',(0,0,0),100,35,26,30,label='Bearing')
    rim('gold',(12,0,0),84,9,8,30,label='Lock')
    rim('leaf',(-8,0,0),104,15,20,30,label='Countershaft')
    for i in range(6):
        roll(60*i+30)
        pipe('bone',[(15,-22,68),(15,0,75),(15,22,68)],[1,4,1],5,'Milkteeth')
        hub('leaf',(0,0,92),16,72,8,Y,'Socket')
        for s in sides:
            hub('gold',(0,37*s,92),13,5,8,Y,'Pivot')
            hub('ink',(0,40*s,92),8,4,6,Y,'Pin')
        roll(i*60)
        leaf('leaf',[(-31,89,15,14,13),(-9,96,21,10,17),(12,109,11,12,11),(23,137,1,2,2)],'Outer bract')
        pipe('bone',[(-4,0,86),(6,0,106),(18,0,119),(23,0,137)],[4,7,4,1],5,'Bract edge')
        pipe('ruby',[(14,0,78),(21,0,89),(20,0,110)],[4,6,1],5,'Stamen')
    roll(0)


def hull():
    start('hull',True)
    column('wood',[(74,29,0,0,1),(94,56,0,0,1.17),(124,92,0,0,1),(144,86,-9,0,1.08),
        (178,68,-11,0,1.29),(221,86,-16,0,1.13),(270,89,-21,0,1.1),(301,70,-14,0,1.2),(338,47,-14,0,1),
        (358,23,-23,0,1)],16,pi/16,'Heartwood')
    oculus('ink',(24,0,315),[(-114,41),(-89,76),(-18,105),(35,97),(53,84),(61,83)],20,'Nacelle')
    rim('gold',(71,0,315),96,18,11,24,label='Pollen band')
    rim('leaf',(56,0,315),103,21,21,24,label='Receptacle')
    rim('gold',(0,0,125),91,17,11,20,2,label='Haunch')
    for j in range(4):
        sector(pi*(j+.5)/2)
        beam('ink',(49,0,111),(107,0,120),37,26,10,'Socket')
        hub('gold',(99,0,119),28,8,10,X,'Brass')
        for s in sides:
            pipe('leaf',[(42,s*24,82),(62,s*31,131),(44,s*32,168),(71,s*39,207)],[9,13,16,6],7,'Girdle')
            pipe('gold',[(39,s*20,92),(64,s*29,138),(57,s*34,169),(73,s*38,207)],[5,6,4,3],5,'Shunt')
        sector(pi*j/2)
        leaf('leaf',[(38,80,7,5,8),(74,103,31,13,15),(92,137,33,16,15),(85,166,17,15,17),(71,183,3,6,6)],'Shield')
        pipe('bone',[(52,0,81),(90,0,103),(106,0,141),(81,0,170)],[2,7,9,3],6,'Shield stripe')
    sector()
    for s in sides:
        beam('ink',(9,s*53,190),(18,s*119,178),36,27,12,'Shoulder')
        beam('gold',(15,s*93,176),(19,s*107,178),34,32,12,'Clutch')
        # Articulated bark with layered sheaths
        for i in range(5):
            x=-87+i*23
            pipe('leaf',[(x+18,s*66,173),(x,s*(82+i*3),216),(x+12,s*(81+i*3),286),(x+48,s*68,348)],[8,18,20,10],7,'Ribs')
            pipe('gold',[(x+1,s*(90+i*3),223),(x+8,s*(101+i*3),264),(x+23,s*89,315)],[2,3,1],5,'Groove')
        pipe('wood',[(-72,s*33,181),(-141,s*66,166),(-171,s*93,204),(-151,s*100,236),(-124,s*95,236),(-63,s*65,189)],[21,17,13,14,11,9],8,'Spiral')
        for i in range(3):
            barb('bone',(-110-i*23,s*(50+i*13),176+i*4),(-127-i*23,s*(54+i*13),145+i*8),(-115-i*25,s*(54+i*13),122+i*14),9)
        pipe('leaf',[(25,s*20,144),(34,s*23,196),(26,s*52,237),(21,s*47,272)],[17,25,27,14],8,'Throat')
        pipe('gold',[(37,s*23,139),(55,s*23,196),(46,s*45,236),(33,s*53,270)],[2,7,5,1],6,'Stripe')
        # The same chevron motif points up the sternum and across the rear reservoir.
        for i in range(3):
            z=139+21*i
            pipe('leaf',[(61,0,z-11),(46,s*50,z+7),(21,s*81,z+1)],[8,19,9],6,'Pectoral')
            pipe('gold',[(74,0,z-11),(60,s*55,z+5),(39,s*80,z+3)],[1.3,4,1],4,'Mantle fillet')
            pipe('leaf',[(-70,s*5,z+49),(-87,s*38,z+41),(-69,s*69,z+53)],[9,15,5],6,'Flank')
        for j in range(3):
            x=-26+j*18
            pipe('leaf',[(x+8,s*76,260),(x,s*105,306),(x-11,s*97,343),(x+4,s*61,389)],[7,13,10,4],6,'Sepal ridge')
            pipe('gold',[(x+3,s*103,284),(x,s*116,310),(x-9,s*104,344)],[1,4,1],4,'Sepal seam')
    # Back-facing seed vault and towering fan of flame-colored petals.
    rim('gold',(-85,0,315),51,14,12,20,label='Backplate')
    oculus('ruby',(-88,0,315),[(-19,18),(-12,32),(4,42),(23,37)],14,'Bulb')
    for k in range(-3,4):
        roll(k*21)
        def veer(p):return add(p,rot((0,0,292),0,-spin))
        h=202-abs(k)*9
        profile=[(-10,62,21,5),(-31,102,33,12),(-67,h-50,32,15),(-82,h-27,24,11),(-79,h-6,10,6),(-68,h,1,1)]
        def plume(m,d,w,f,label):
            loft(label,m,[[veer((x+d+dx*r*f,y*width*w,z+d*.65)) for dx,y in [(1,0),(.22,.86),(-.2,1),(-.89,.54),(-1,0),(-.89,-.54),(-.2,-1),(.22,-.86)]] for x,z,width,r in profile])
        plume('ruby' if k%2==0 else 'leaf',0,1,1,'Corolla')
        plume('bone',1,.26,1.18,'Nerve')
        pipe('gold',[veer((x-r+1,0,z)) for x,z,w,r in profile],[3,4,5,4,2,1],5,'Dorsal stripe')
        for s in sides:
            pipe('bone',[veer((x-r*.2,w*.93*s,z)) for x,z,w,r in profile[1:5]],[1,3,1.5,.6],4,'Sawtrim')
            barb('leaf',veer((-61,s*20,h-53)),veer((-78,s*28,h-31)),veer((-87,s*32,h-4)),8)
    roll(0)
def arm():
    start('arm')
    hub('ink',(0,0,0),24,39,10,Y)
    pipe('wood',[(0,0,0),(32,0,8),(74,0,-3),(103,0,4),(122,0,0)],[20,24,14,18,13],8,'Rind')
    leaf('leaf',[(0,7,12,18,9),(31,16,27,17,18),(58,17,20,16,13),(94,32,1,2,3)],'Dorsal spur')
    pipe('bone',[(9,0,16),(29,0,33),(58,0,28),(94,0,32)],[3,5,4,.5],5,'Bevel')
    for s in sides:
        pipe('leaf',[(5,s*13,0),(40,s*18,-7),(81,s*10,-8),(119,s*10,0)],[8,10,8,4],6,'Flexor')
        pipe('gold',[(10,s*20,-1),(46,s*25,-8),(81,s*17,-8),(114,s*13,0)],[2,4,2,1],5,'Vessel')
        barb('bone',(24,s*13,18),(40,s*23,31),(65,s*29,41),8)
        hub('gold',(0,s*20,0),14,7,8,Y,'Bud')
    for i in range(3):
        hub('gold',(86+10*i,0,1),18+i*2,6,9,X,'Wrap')
    hub('ink',(117,0,0),18,32,10,Y,'Pivot')
def whip():
    start('whip')
    hub('ink',(0,0,0),20,38,10,Y,'Knuckle')
    pipe('leaf',[(-5,0,0),(32,0,15),(72,0,20),(95,0,14),(119,0,0)],[14,18,13,9,.5],9,'Crescent')
    leaf('bone',[(6,-3,6,8,7),(26,-1,11,7,10),(68,7,8,6,9),(94,6,4,6,11),(118,0,1,1,1)],'Edge')
    pipe('sun',[(0,0,14),(34,0,32),(73,0,31),(96,0,21),(118,0,1)],[3,6,4,3,.8],5,'Burn')
    for s in sides:
        hub('leaf',(0,s*18,0),17,8,10,Y,'Knuckle')
        hub('bone',(0,s*22,0),13,4,10,Y,'Plate')
        hub('sun',(0,s*24,0),9,3,10,Y,'Spark')
        pipe('sun',[(0,s*16,0),(34,s*17,14),(72,s*12,20),(107,s*4,9)],[1,4,3,1],5,'Canal')
        for i in range(3):
            x=20+i*18
            barb('bone',(x,s*8,19),(x+10,s*15,33),(x+28,s*18,41-i*2),7)
    for i in range(3):
        x=28+i*21
        barb('bone',(x,0,0+i*3),(x+4,0,-10+i*3),(x-7,0,-20+i*3),6)
def legs():
    start('leg')
    pipe('ink',[(-9,0,0),(28,0,3),(71,0,-28),(84,0,-35)],[23,24,17,15],9,'Root')
    leaf('leaf',[(1,3,21,12,17),(29,11,30,16,19),(61,-4,26,19,17),(87,-9,15,13,14),(103,-3,1,2,3)],'Cuisse')
    pipe('bone',[(5,0,16),(28,0,29),(61,0,12),(84,0,5),(103,0,-3)],[2,5,6,4,1],5,'Stripe')
    for s in sides:
        hub('leaf',(84,s*14,-35),21,16,8,Y,'Base')
        hub('bone',(84,s*22,-35),14,6,8,Y,'Latch')
        pipe('leaf',[(9,s*16,-4),(35,s*22,-13),(65,s*14,-36),(84,s*16,-35)],[7,9,6,5],6,'Tendon')
        barb('bone',(36,s*18,7),(60,s*25,12),(83,s*29,21),7)
    start('foot')
    hub('ink',(0,0,0),19,37,9,Y,'Joint')
    column('ink',[(-85,22,18,0,1.1),(-72,17,13,0,1),(-51,14,-2,0,1),(-18,20,-7,0,1),(2,15,0,0,1)],9,tag='Shank')
    column('leaf',[(-63,7,11,0,1),(-44,17,1,0,1.3),(-13,23,-3,0,1.12),(-4,10,2,0,1.2)],8,tag='Greave')
    pipe('bone',[(11,0,-62),(17,0,-38),(21,0,-17),(9,0,-5)],[2,6,7,2],5,'Stripe')
    for i in (-1,0,1):
        x=34-9*abs(i)
        pipe('leaf',[(2,0,-54),(15,i*11,-66),(x,18*i,-76)],[11,11,7],6,'Talon')
        column('bone',[(-84.85,4,x+11,i*21,1.6),(-78,10,x,i*18,1),(-70,4,x-3,i*16,1)],6,tag='Hoof')
    barb('bone',(-19,0,-18),(-31,0,-38),(-24,0,-57),8)
def build():
    models.clear()
    for f in (hull,ring,petal,eye,arm,whip,legs):f()
if __name__=='__main__':
    build();write()


def pose(pitch=0,roll=0,arm=0,bob=0,stride=0,lift=0,aim=0,tilt=0,sink=0,retract=0,eye_roll=0):
    # right-handed Euler multiplication order explicitly matches UE FRotator semantics
    o=(0,0,bob+sink)
    R=[]
    def addpart(n,p,*e):
        def turn(v):
            for i,a in e:v=rot(v,i,a)
            return v
        R.append((n,p,e,turn))
    def offset(n):return add(o,P[n])
    addpart('hull',offset('hull'))
    addpart('ring',offset('ring'),(0,-radians(roll)))
    addpart('eye',sub(offset('eye'),(retract,0,0)),(0,-radians(eye_roll)),(1,-radians(tilt)),(2,radians(aim)))
    for i in range(6):
        a=-radians(roll+30+60*i)
        addpart('petal',add(offset('ring'),rot(P['petal'],0,a)),(1,-radians(pitch[i] if isinstance(pitch,list) else pitch)),(0,a))
    for i,s in enumerate(sides):
        w=arm if isinstance(arm,(int,float)) else arm[i]
        A,B,C=(66,2,28,-20),(64,34,44,9),(49,-22,24,-53)
        yaw,pit,wy,wp=(radians(j+(k-j)*w) if w>=0 else radians(j+(j-m)*w) for j,k,m in zip(A,B,C))
        p=add((18,s*109,178),o)
        addpart('arm',p,(1,-pit),(2,yaw*s))
        addpart('whip',add(p,R[-1][3](P['whip'])),(1,-wp),(2,wy*s))
    for i in range(4):
        a=pi/4+i*pi/2
        b=a+radians(stride)*(1 if i<2 else -1)
        l=lift if i%2==0 else max(-lift,0)
        pit=atan2(35,84)-asin((35+bob-max(l,0))/91)
        p=add(o,polar(69*sqrt(2),a,120))
        addpart('leg',p,(1,-pit),(2,b))
        addpart('foot',add(p,R[-1][3](P['foot'])),(2,b))
    return R

def posed(**params):
    return [(label,m,[add(p,f(v)) for v in points],faces) for n,p,angles,f in pose(**params) for label,m,points,faces in models['rootwake_'+n]]

