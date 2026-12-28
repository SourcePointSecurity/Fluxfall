"""Carillon, the walking cathedral. +X faces the listener."""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
POR=OUT.parent/'Portraits'

palette=dict(ink='091021',night='203452',ultra='405882',stone='aec1c9',pearl='f2e4c6',gold='ebba63',bronze='ad6134',
             copper='723622',red='a02733',jade='328787',lamp='ffecd1',note='ffbc52',sun='ffda6b')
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

P={'hull':(0,0,200),'spire':(0,0,334),'crown':(0,0,334),'bell':(123,0,51),
   'pendulum':(130,0,215),'plate':(130,0,215),'arm_l':(20,-109,224),'arm_r':(20,109,224),
   'leg':(56,56,170),'foot':(94,0,-58)}
def start(n,absolute=False):
    part('carillon_'+n,P[n] if absolute else (0,0,0))
def diamond(m,x,y,z,h,w,d,tag='Lozenge'):
    plate(m,x,d,[(y,z-h),(y+w,z),(y,z+h),(y-w,z)],tag,.68)
def crownwork():
    # Gear rim and radial flying buttresses. The center clears the fixed organ axle.
    start('crown',True)
    rim('night',(0,0,393),54,25,22,24,2,label='Rotor')
    rim('gold',(0,0,403),58,22,6,24,2,label='Bearing')
    rim('bronze',(0,0,383),57,24,5,24,2)
    for j in range(3):
        sector(j*tau/3)
        spine('night',[(39,20,383,403,3,4),(64,18,383,414,4,6),(114,11,389,405,3,4),(136,13,389,410,3,4)],'Gantry')
        for s in sides:
            band('bronze',s*13,6,[(54,382),(123,390),(120,398),(56,392)],'Bridge')
            band('gold',s*12,4,[(51,405),(64,415),(130,408),(128,402)],'Cornice')
            beam('gold',(62,s*13,407),(119,s*13,393),2.35,n=5)
        hub('bronze',(123,0,386),11,16,10,Z,'Socket')
        hub('gold',(123,0,411),14,5,10,Z)
        beam('pearl',(123,0,412),(123,0,435),9,1,6,'Pinnacle')
        hub('lamp',(123,0,418),7.8,4,8,Z)
        sector(j*tau/3+pi/3)
        band('gold',0,12,[(40,395),(70,413),(59,385),(46,381)],'Tooth')
        diamond('lamp',62,0,399,7,4,6)
    # Bell opening faces the ground. Hollow underside with clapper visible when high.
    start('bell')
    def shell(m,rows,n=16):
        loft('Bell casting',m,[[polar(r,tau*i/n,z) for i in range(n)] for z,r in rows],True)
    hub('bronze',(0,0,-7),7,21,10,Z)
    hub('gold',(0,0,-16),13,6,12,Z)
    shell('bronze',[(-16,10),(-23,25),(-34,29),(-52,31),(-67,37),(-75,47),(-82,45),(-82,40),(-62,26),(-34,22),(-24,8)])
    shell('night',[(-28,25),(-33,30),(-54,33),(-61,36),(-62,30)])
    for z,r,d in [(-26,28,4),(-60,37,4),(-75,47,3),(-81,46,3)]:
        rim('gold',(0,0,z),r,5,d,16,2)
    rim('note',(0,0,-68),42,7,6,16,2,label='Resonant seam')
    for j in range(8):
        sector(j*tau/8)
        diamond('gold',31.3,0,-44,15,10,5,'Framing')
        diamond('note',34.23,0,-44,11,6,3.6,'Sound window')
        beam('gold',(15,0,-17),(29.9,0,-35),2.45,1.55,5)
    sector()
    hub('night',(0,0,-48),6,68,8,Z)
    column('note',[(-96,5),(-89,11),(-80,10),(-75,5)],8)
def organ():
    start('spire',True)
    column('night',[(260,41),(280,33),(367,27),(381,24),(409,24),(425,33)],16)
    for k in range(12):
        sector(tau*k/12)
        h=(366,351,337,352)[k%4]
        hub('bronze',(40,0,(273+h)/2),9,h-273,8,Z,'Pipe')
        for z in (286,h-5):hub('gold',(40,0,z),10.4,5,8,Z)
        face('ink',48,0,h-20,3.2,10,17,2)
        box('lamp',49.9,0,h-24,2,6,6)
        hub('ink',(40,0,h),6,2,8,Z)
    for k in range(12):
        sector(tau*(k+.5)/12)
        h=329+12*(k%2)
        beam('gold',(44,0,270),(44,0,h),3.85,2.5,6)
        hub('bronze',(44,0,h-10.46),5,7,6,Z)
        hub('lamp',(44,0,298),4.75,11,6,Z)
    sector()
    column('bronze',[(409,30),(418,49),(424,51),(433,42),(452,19)],16)
    for z,r in [(417,50),(426,52),(452,22)]:hub('gold',(0,0,z),r,4,16,Z)
    for i in range(8):
        sector(i*tau/8)
        beam('gold',(46,0,427),(12,0,459),3,1.41,6)
        beam('pearl',(43,0,426),(43,0,455),6,1.22,6)
    for j in range(4):
        sector(j*pi/2)
        # Perforated quatrefoil crown, alarm vane.
        beam('gold',(28,0,440),(30,0,473),4,1.17,5)
        rim('gold',(31,0,464),9,2.81,3,12,0)
        diamond('lamp',32,0,464,7,4,3)
    sector()
    column('gold',[(452,11),(462,17),(480,6),(498,1)],8)
    hub('lamp',(0,0,468),15,7,8,Z)
def body():
    start('hull',True)
    column('night',[(128,34),(139,68),(153,81),(188,87),(235,88),(254,78),(264,56)],12,pi/12)
    for z,r,d,m in [(141,74,7,'bronze'),(156,83,5,'gold'),(174,88,11,'bronze'),(231,92,6,'gold'),(244,91,12,'bronze'),(261,77,7,'night'),(267,61,6,'gold')]:
        column(m,[(z-d/2,r-4),(z+d*.3,r),(z+d/2,r)],12,pi/12)
    for j in range(12):
        sector(tau*j/12)
        # Slender clerestories and lancet arches under the belfry.
        plate('bronze',85,9,[(-18,179),(18,179),(18,212),(0,231),(-18,212)],'Arcade')
        plate('ink',89,5,[(-14,182),(14,182),(14,210),(0,225),(-14,210)],'Glass')
        if j not in (0,3,9):
            for k in (-1,0,1):
                h=35-11*abs(k)
                box('lamp',91.4,k*8,185+h*.5,3,4,h,'Slit')
        diamond('gold',89,0,245,11,10,10)
        sector(tau*(j+.5)/12)
        band('night',0,15,[(62,155),(91,159),(97,232),(73,247)],'Pillar')
        beam('gold',(88,0,161),(95,0,230),4,2.2,6)
        beam('gold',(84,0,231),(84,0,254),8,3,6)
        if j%3!=1:
            sector(tau*j/12)
            plate('red',75,6,[(-15,153),(15,153),(14,131),(0,114),(-14,131)],'Pennant')
            diamond('gold',78,0,136,9,5,3)
    sector()
    for s in sides:
        hub('night',(20,s*97,224),30,35,12,Y,'Shoulder')
        hub('gold',(20,s*99,224),31.6,7,12,Y)
    # Choir loft around the central pipe organ base
    for j in range(12):
        sector(j*tau/12)
        band('night',0,19,[(47,260),(84,241),(63,276),(47,281)],'Rampart')
        beam('gold',(79,0,249),(54,0,277),3.1,2.2,5)
        diamond('pearl',69,0,259,7,4,6)
    sector()
    hub('bronze',(93,0,215),30,28,16,X)
    hub('ink',(115,0,215),17,31,16,X)
    hub('gold',(119,0,215),22,8,16,X)
    # Rear winding key and mechanical dial
    sector(pi)
    hub('ink',(97,0,206),50,24,20)
    rim('gold',(110,0,206),52,6,12,24)
    rim('bronze',(113,0,206),39,8,10,24)
    for j in range(12):radial('pearl',117,39,j*tau/12,206,5,12,3)
    for a,d in [(1.16,33),(2.43,27)]:radial('gold',121,d*.5,a,206,6,d+4,4)
    lens('lamp',(126,0,206),9,10,10)
    sector()
def pendulum():
    start('pendulum')
    # Long gilded lyre with expanding dial at the pendulum's lower end.
    hub('bronze',(6,0,0),17,20)
    for s in sides:
        pipe('gold',[(5,s*7,0),(5,s*12,-40),(5,s*8,-79),(5,s*14,-99)],3,6)
    box('night',4,0,-51,8,12,91)
    box('sun',8,0,-49,4,5,88)
    for z in [-17,-28,-78]:box('bronze',6,0,z,13,28,5)
    z=-121
    oculus('night',(0,0,z),[(-5,24),(-2,32),(10,34),(15,30)],20)
    rim('gold',(9,0,z),37,6,15,24)
    rim('sun',(16,0,z),30,4,5,20)
    for j in range(12):
        a=j*tau/12
        radial('gold',17,33,a,z,5,10 if j%3 else 17,3.7)
    lens('sun',(17,0,z),21,17,16)
    diamond('gold',25,0,z,17,10,3)
    diamond('sun',27,0,z,11,6,3)
    start('plate')
    oculus('night',(0,0,0),[(12,21),(17,39),(26,44),(30,38)],16)
    rim('gold',(29,0,0),43,5,11,20)
    hub('bronze',(31,0,0),32,8,16)
    for j in range(12):
        radial('pearl',35,30,j*tau/12,0,4,11,3)
    hub('ink',(35.75,0,0),24,4,24)
    for j in range(12):
        a=(.5+j)*tau/12
        radial('gold',36.31,29,a,0,3,6,1.52)
    for a,d in [(1.98,24),(.74,17)]:
        radial('gold',40,d*.39,a,0,6,d+6,3.2)
    diamond('lamp',43,0,0,7,7,4)
    # Tall and short marks at quarters.
    for j in range(4):
        a=tau*j/4
        radial('gold',34.46,39,a,0,6,17,9)
        radial('lamp',37,39,a,0,4,10,4.4)
    for s in sides:
        plate('night',26,15,[(s*18,15),(s*69,44),(s*76,-15),(s*47,-66),(s*24,-35)],'Escutcheon',.78)
        plate('bronze',36,8,[(s*24,14),(s*65,35),(s*65,-10),(s*45,-54),(s*30,-32)],'Gilding',.88)
        for j in range(3):
            a=42+7*j
            plate('gold',40+j*.3,7,[(s*(a-2),10+j*5),(s*(a+3),17+j*5),(s*(a+3),-6),(s*(a-2),-18-j*6)],'Pipe motif')


def legs():
    start('leg')
    hub('ink',(0,0,0),23,49,12,Y)
    spine('night',[(-8,24,-26,19,7,5),(23,29,-37,26,8,8),(65,22,-45,6,7,6),(95,19,-63,-23,5,6)],'Cuisses')
    spine('bronze',[(8,25,8,24,5,6),(28,31,13,38,6,8),(75,22,-15,12,4,5),(96,16,-30,-15,4,7)],'Carapace')
    for s in sides:
        band('gold',s*23,7,[(12,28),(29,35),(83,-2),(85,-11),(11,19)],'Strake')
        band('ink',s*24,5,[(12,5),(62,-11),(74,-34),(25,-21)],'Recess')
        for j in range(3):
            x=25+10*j;z=-6-j*4
            band('bronze',s*27,4,[(x,z),(x+6,z-2),(x+10,z-14),(x+4,z-12)],'Rib')
        beam('gold',(17,15*s,-25),(71,15*s,-56),4,n=6)
    # Raised crow-step running down the armored thigh, pinning a porcelain fleur.
    spine('night',[(25,17,25,39,3,4),(57,14,9,25,3,5),(84,11,-10,6,3,4)],'Fascia')
    for s in sides:
        beam('gold',(24,15*s,39),(61,12*s,19),3.41,2.82,6)
        beam('gold',(61,12*s,19),(85,9*s,4),2.86,2.13,6)
    for j in range(3):
        x=31+j*14;z=35-j*8.17
        band('bronze',0,21-2*j,[(x-5,z-1),(x-3,z+6),(x+8,z-1),(x+6,z-6)],'Scale')
    spine('night',[(76,17,-44,-10,5,5),(98,18,-63,-9,5,6),(118,15,-56,-29,5,6)],'Kneecap')
    diamond('gold',117,0,-40,18,12,6)
    diamond('ink',120,0,-40,12,7,6)
    diamond('bronze',123,0,-40,8,4,3)
    hub('ink',(94,0,-58),23,39,10,Y)
    hub('bronze',(94,0,-58),17,51,10,Y)
    hub('gold',(94,0,-58),10,55,8,Y)
    start('foot')
    spine('ink',[(-21,17,-24,1,5,4),(8,17,-85,4,5,4),(37,16,-91,-35,5,4)],'Greave')
    beam('bronze',(-10,0,-10),(14,0,-89),10,7,8)
    for s in sides:
        beam('gold',(-9,s*14,-15),(8,s*14,-71),3.73,n=6)
    column('night',[(-87,16,30,0,1),(-50,22,29,0,1),(-10,20,12,0,1),(3,11,16,0,1)],8,pi/8)
    for j in range(3):
        face('bronze',34+5*j,0,-15-13*j,11,36-3*j,13,4)
    diamond('gold',51,0,-43,15,9,6)
    for s in sides:
        beam('bronze',(32,s*14,-78),(41,s*14,-32),4.13,3.65,6)
        beam('gold',(38,s*14,-73),(45,s*14,-47),2.27,2.13,5)
        band('night',s*13,9,[(38,-82),(46,-83),(60,-98),(46,-96)],'Tread')
    face('ink',51,0,-65,11,20,16,4)
    diamond('bronze',57,0,-65,9,7,5)
    spine('ink',[(-5,20,-112,-97,3,5),(27,28,-112,-78,5,6),(62,22,-112,-94,4,5)],'Sole')
    for s in sides:
        spine('bronze',[(19,12,-99,-81,4,5),(40,11,-107,-80,4,5),(69,10,-111,-100,2,3)],'Toe',14*s)
        beam('gold',(40,14*s,-82),(63,14*s,-98),3,n=5)
def arms():
    for s in sides:
        start('arm_l' if s<0 else 'arm_r')
        hub('night',(0,s*9,0),35,25,12,Y)
        hub('bronze',(0,s*23,0),31,12,12,Y)
        hub('gold',(0,s*30,0),21,7,12,Y)
        hub('night',(0,s*35,0),14,8,8,Y)
        hub('lamp',(0,s*40,0),7,6,8,Y)
        spine('night',[(9,18,-27,22,5,5),(65,14,-30,0,5,5),(102,14,-16,5,4,4)],'Crank')
        band('bronze',s*16,12,[(5,28),(65,6),(74,-8),(19,5)],'Cam')
        band('gold',s*23,6,[(18,18),(66,1),(63,-4),(22,9)],'Fluting')
        band('red',s*13,9,[(24,-12),(56,-13),(47,-63),(26,-46)],'Flag')
        for j in range(2):
            x=29+9*j
            band('gold',s*18,3,[(x,-27-j*7),(x+6,-29-j*7),(x+5,-40-j*8),(x,-38-j*8)],'Braid')
        beam('gold',(12,0,-24),(56,0,-41),6,5,8)
        beam('bronze',(50,0,-39),(84,0,-11),8,5,8)
        hub('bronze',(75,0,-15),22,41,10,Y)
        hub('gold',(75,0,-15),15,46,10,Y)
        oculus('night',(0,0,0),[(78,12),(92,21),(114,16),(121,10)],10)
        for j in range(3):
            hub('gold',(96+j*10,0,0),22-j*3.2,5,10)
        oculus('pearl',(0,0,0),[(113,8),(130,10),(156,5),(172,2)],8)
        for j in sides:
            band('bronze',0,8,[(105,3*j),(103,15*j),(117,27*j),(140,11*j)],'Fork')
        for j in range(8):
            a=tau*j/8
            y=s*40
            hub('bronze',(24*cos(a),s*29.8,24*sin(a)),3.8,5,5,Y)
        for j in range(4):
            x=39+j*7
            band('night',s*24.7,3.8,[(x-2,10-j*3),(x+1,9-j*3),(x+3,4-j*3),(x,5-j*3)],'Ramp')
        # Bone-white baton spear along the copper fork.
        lens('lamp',(159,0,0),10,17,8)
        hub('gold',(153,0,0),11,6,8)
def build():
    models.clear();body();crownwork();organ();pendulum();legs();arms()
def placed(phase=0,swing=0,rock=0,open=False):
    for n in P:
        if n in ('leg','foot','bell') or (open and n=='plate'):continue
        if n.startswith('arm'):
            yield n,P[n],(0,radians(3),radians(35)*(-1 if n=='arm_l' else 1));continue
        yield n,P[n],(0,0,phase) if n=='crown' else (swing,0,0) if n=='pendulum' else (0,0,0)
    for j in range(3):
        a=phase+j*tau/3
        yield 'bell',polar(123,a,385),(rock,0,a)
    for j in range(4):
        a=pi/4+j*pi/2
        hip=polar(56*sqrt(2),a,170)
        yield 'leg',hip,(0,0,a)
        yield 'foot',add(hip,rot(P['foot'],2,a)),(0,0,a)
def pose(*args):
    items=[]
    for n,p,t in placed(*args):
        for label,m,vs,fs in models['carillon_'+n]:
            items.append((label,m,[add(p,rot(rot(rot(v,0,t[0]),1,t[1]),2,t[2])) for v in vs],fs))
    return items
if __name__=='__main__':
    build();write()
    x=pose()
    print('Full assembly',sum(1 for _ in tris(x)),'triangles',sum(len(set(i[1] for i in models['carillon_'+n])) for n,*_ in placed()),'sections')

