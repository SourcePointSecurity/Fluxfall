"""Tempest wardens. python StormGuard.py writes .tri, Blender -b -t 2 -P StormGuard.py also creates the animated source."""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE if HERE.name!='Art' else HERE.parent/'Content'/'Models'
palette=dict(ink='0c1020',iron='344d5a',steel='b7c4cc',ochre='a6611a',sun='ffad20',coal='6b1430',copper='cd492b',
             hot='ff3c0c',sky='4bcdf9',crystal='cdb8ff',plum='602c80',lapis='2252ce',violet='8c42df',pink='ff20bc')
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
def gear_core(air):
    p,q,c,d=('crystal','sky','plum','pink') if air else ('sun','hot','ink','steel')
    part(('nimbus' if air else 'carapace')+'_core')
    for x,r,l,m in [(-3,18,12,'ink'),(3,16,5,p),(6,13,3,c),(8,11,3,q),(10,7.5,3,p)]:
        eye(m,x,0,0,r,l,18)
    # Radial irises with port windows. Keep outer diameter below the socket.
    count=3 if air else 6
    for j in range(count):
        a=tau*j/count
        def at(r,t):return (r*cos(a)-t*sin(a),r*sin(a)+t*cos(a))
        plate(c,9,5,[at(9,0),at(14,-5),at(20,-4),at(18,4),at(12,4)],'Shutter',.83)
        plate(q,11.6,1,[at(12,0),at(17,-2),at(16,2)],'Iris slit')
        if air:rim('sky',(9,0,0),19,1.2,2,6,arc=(a+.34,a+1.8))
    if air:
        beam(d,(11,0,0),(18,0,0),7,.6,6,'Ball lightning')
        rim('sky',(12,0,0),8,1,2,12)
    else:
        eye(c,12,0,0,6,3,6)
        eye(q,14,0,0,4,2,6)
        for s in sides:plate(d,14,.7,[(s*6,1),(s*9,3),(s*9,-3),(s*6,-1)])
def wheels():
    part('carapace_leg')
    # Local +Y is outboard. The fluted hub is visibly offset from the tread.
    hub('ink',(0,0,0),49,28,24,Y,'Drum')
    for y,r,w,d,m in [(0,50,5,23,'iron'),(14,48,4,4,'ochre'),(16,43,2,4,'hot'),(16,40,3,4,'iron'),(-14,47,4,3,'ochre')]:
        rim(m,(0,y,0),r,w,d,24,1)
    for i in range(24):
        a=tau*i/24
        # Asymmetric shoulders leave grooves for a clear rolling read.
        def link(y,lo,hi,skew):
            return [rot((r*cos(t),y,r*sin(t)),1,-a) for r,t in [(48,-.103+skew),(48,.103+skew),(hi,.085+skew),(lo,-.085+skew)]]
        loft('Chevron tread','iron' if i%4 else 'ochre',[link(-14,52,52,0),link(0,54,54,.046),link(14,52,52,0)])
    for i in range(8):
        a=i*tau/8
        def p(r,y,t=0):return (r*cos(a+t),y,r*sin(a+t))
        beam('iron',p(13,17),p(38,17,.27),7,4,5,'Turbine spoke')
        beam('ochre',p(19,22,.07),p(36,20.5,.26),2.6,1,4,'Spoke bevel')
        hub('ink',p(31,21,.21),2.3,3,6,Y)
    for y,r,d,c in [(17,22,7,'ink'),(21,19,5,'ochre'),(24,15,4,'iron'),(27,11,4,'ink'),(29,8,3,'hot')]:
        hub(c,(0,y,0),r,d,12,Y)
    for i in range(6):
        a=i*tau/6
        hub('iron',(16*cos(a),24,16*sin(a)),2.2,4,6,Y)
    beam('ochre',(0,30,0),(0,38,0),6,.5,6,'Ram stud')
def shell():
    # Design one elytron in the closed pose. The rear kingpin becomes its origin.
    part('carapace_arm',(-44,24,31))
    hub('ink',(-44,24,38),10,26,12,Z,'Kingpin')
    for z,m in [(28,'ochre'),(45,'sun'),(49,'ink')]:hub(m,(-44,24,z),11,3,10,Z)
    # Scuted plates overlap above the chassis and taper towards the rear.
    def scale(x,w,h,base=27):
        # Hollow cross-section. Crown meets along a narrow center rib. No filled slabs in the cavity.
        arc=[(.9,h+3),(w*.36,h),(w*.69,.2*base+.8*h),(w*.92,.49*base+.51*h),(w,base+8),(w*.86,base)]
        inside=[(.9,h-1),(w*.36-1,h-4),(w*.69-2,.2*base+.8*h-3),(w*.92-4,.49*base+.51*h-2),(w-4,base+8),(w*.86-3,base+2)]
        return [(x,y,z) for y,z in arc+inside[::-1]]
    def canopy(label,mat,rings):
        n=len(rings[0]);m=len(rings);last=(m-1)*n
        faces=[]
        for i in range(5):
            f=(i,i+1,n-2-i,n-1-i)
            faces.extend([tuple(reversed(f)),tuple(last+j for j in f)])
        for k in range(m-1):
            a,b=n*k,n*(k+1)
            faces.extend((a+i,a+(i+1)%n,b+(i+1)%n,b+i) for i in range(n))
        solid(label,mat,[v for r in rings for v in r],faces)
    canopy('Underwing','ink',[scale(-58,27,52,31),scale(-33,46,83,31),scale(8,56,86,31),scale(39,51,69,31),scale(54,45,62,31)])
    # Inboard hydraulic bow, vented black cuff and hot manifold, revealed at full deployment.
    beam('ink',(-45,26,38),(39,37,37),6,7,8,'Frame')
    beam('ochre',(-41,21,37),(35,32,37),3,3,6,'Hydraulic rod')
    for j in range(4):
        x=-27+17*j
        beam('coal',(x,29+j*2,36),(x-6,34+j*2,64),6,4,6,'Heat exchanger')
        beam('hot',(x,24+j*2,37),(x-5,30+j*2,62),2.2,1.5,5,'Coolant')
        beam('ochre',(x-5,30+j*2,62),(x-11,14,78),3,2,5,'Rib')
    for y in [10,29,42]:beam('ink',(41,y,31),(45,y,56),4,3,5,'Latch')
    for j,(a,b,w,h,w2,h2) in enumerate([(-63,-28,29,56,54,89),(-30,2,53,88,64,95),(0,27,63,94,63,87),(25,47,62,86,55,73)]):
        canopy('Elytron scale','coal' if j%2 else 'copper',[scale(a,w,h,28),scale(a+4,w+2,h+2,27),scale(b-4,w2,h2),scale(b,w2-3,h2-4,28)])
        canopy('Sun edging','sun' if j==3 else 'ochre',[scale(a+1,w+2,h+1,27),scale(a+4,w+3,h+3,27)])
        for k in range(3):
            t=(k+1)*.20
            xx=a+(b-a)*t;ww=w+t*(w2-w)+1.5;hh=h+t*(h2-h)+1.5
            beam('ink',(xx,ww*.90,29+(hh-27)*.50),(xx+5,ww*.71,28+(hh-27)*.78),2.4,1.8,5,'Louver')
            beam('hot',(xx,ww*.91,29+(hh-27)*.50),(xx+4,ww*.79,29+(hh-27)*.67),1.2,.8,4,'Exhaust')
        beam('sun',(a+2,5,h+2),(b-1,5,h2+1),3,2,5,'Spine')
    # Frontal blast doors form a beetle mask over the reactor.
    plate('ink',50,14,[(0,11),(35,12),(53,29),(52,53),(26,75),(0,78)],'Blast door')
    plate('copper',57,9,[(1,32),(30,22),(51,37),(50,52),(21,74),(1,74)],'Brow',.87)
    plate('ochre',61,6,[(2,52),(42,65),(21,78),(2,78)],'Crown',.9)
    plate('ink',63,5,[(6,48),(43,60),(48,49),(30,39),(13,40)],'Visor',.93)
    plate('hot',66,2,[(10,47),(44,56),(39,50),(20,44)],'Ocellus')
    plate('sun',67,1,[(12,47),(29,51),(20,46)],'Reflection')
    for j in range(3):eye('hot',65,37+j*4,41+j*3,1.55,3,6)
    plate('coal',59,8,[(1,13),(17,6),(38,19),(34,30),(1,39)],'Mandible root',.85)
    for j in range(4):
        z=14+6*j
        beam('ochre',(64,3,z),(64,16+j*3,z-4),2,1.7,5,'Grille')
    # Swept tusk and paired crown horns.
    for p,q,r,t,m in [((53,39,36),(71,47,16),11,8,'ink'),((71,47,16),(84,32,-2),9,5,'ochre'),
                       ((84,32,-2),(86,14,4),5,.4,'sun'),((47,12,67),(68,10,82),9,7,'ink'),
                       ((68,10,82),(69,13,99),7,4,'ochre'),((69,13,99),(57,11,116),4,.4,'sun')]:
        beam(m,p,q,r,t,7,'Horn')
    eye('ink',63,40,27,7,4,10)
    eye('sun',66,40,27,4,3,6)
    for z in [16,34,59,69]:eye('ink',65,4,z,1.8,2,6)
    for i in range(3):
        x=-21+21*i
        beam('ink',(x,24,82),(x-12,32,105-i*3),7,.4,6,'Crest')
        beam('sun',(x,26,86),(x-11,33,105-i*3),3,.4,5,'Crest edge')


def scarab():
    part('carapace_body')
    keel('ink',[(-9,0,-64,17,12),(-5,0,-46,43,25),(-3,0,-10,51,26),(-6,0,30,47,26),(-9,0,55,35,22),(-9,0,70,24,17)])
    hub('iron',(0,0,-31),18,81,14,Y,'Axle')
    for j in range(5):
        z=-54+j*15
        keel('coal',[(1,0,z,31+j*2,20),(2,0,z+11,41+j*1.9,24),(2,0,z+14,38+j*1.7,22)],'Belly lamella',10)
        beam('ochre',(36+j*1.9,-15,z+10),(36+j*1.9,15,z+10),2.4,n=5)
    eye('ink',24,0,45,25,9,20)
    rim('ochre',(29,0,45),25,4,4,24)
    for j in range(8):
        a=j*tau/8
        rim('hot',(31,0,45),24,2,2,3,arc=(a+.1,a+.61))
        eye('ink',32,22*cos(a),45+22*sin(a),1.6,3,6)
    for s in sides:
        # Toothed front plough and undercarriage feelers frame a smaller inner face.
        beam('iron',(-20,s*16,14),(-44,s*24,31),9,8)
        beam('iron',(33,s*12,8),(56,s*22,-12),10,7)
        beam('ochre',(56,s*22,-12),(65,s*15,-39),8,4)
        beam('sun',(65,s*15,-39),(71,s*4,-42),4,.4)
        eye('ink',57,s*20,-14,6,11,8)
        eye('hot',63,s*20,-14,3,2,8)
        for j in range(3):
            x=-16+19*j
            p=(x,s*20,7);q=(x+6,s*25,-13);u=(x+27,s*23,-33);v=(x+21,s*19,-61+j*6)
            beam('iron',p,q,6,5,6,'Folded leg')
            beam('copper',q,u,6,4,6,'Folded leg')
            beam('ochre',u,v,4,.5,6,'Hook')
        for j in range(3):
            z=5-j*6
            beam('ink',(51,s*2,z),(51,s*18,z+5),2.9,n=5)
            beam('hot',(53,s*4,z),(53,s*16,z+4),1.1,n=4)
        beam('copper',(12,s*11,58),(-1,s*20,77),5,4)
        beam('sun',(-1,s*20,77),(11,s*22,87),4,.45)
        beam('ink',(21,s*2,72),(18,s*14,77),5,4)
        beam('hot',(25,s*2,72),(22,s*14,77),2.4,1.5)
        # Paired rear exhaust pipes.
        for j in range(2):
            p=(-47,s*(10+15*j),7+j*6)
            hub('iron',p,8,22,10)
            rim('ochre',add(p,(-12,0,0)),8,2,4,12)
            eye('hot',-58,p[1],p[2],5,2,8)
    keel('coal',[(3,0,61,17,19),(0,0,78,18,16),(-6,0,85,8,9)])
    for j in range(4):
        z=-28+j*9
        eye('ink',-49,0,z,4,6,8)
    plate('ink',51,6,[(-20,-62),(20,-62),(26,-53),(17,-44),(-17,-44),(-26,-53)],'Plough')
    for j in range(7):
        y=(j-3)*6
        beam('iron',(53,y,-50),(65,y,-72+abs(j-3)*3),4.5,1,4,'Plough tooth')
    wheels()
    shell()
    gear_core(False)
def tempest():
    global spin
    part('nimbus_body')
    # Dark suspended robes. Three faceted layers pinch into trailing crystal drops.
    keel('ink',[(-8,0,-51,7,6),(-5,0,-32,15,13),(-5,0,-4,21,16),(-5,0,31,19,14),
                (-4,0,51,29,27),(-9,0,69,20,19),(-15,0,79,10,11)],'Torso')
    for j in range(9):
        a=tau*j/9
        x,y=cos(a),sin(a)
        p=(-6+x*15,y*15,20);q=(-7+x*24,y*24,-19);r=(-18+x*32,y*32,-43-(j%3)*12)
        beam('plum',p,q,7,9,5,'Mantle')
        beam('lapis' if j%2 else 'violet',q,r,9,.65,5,'Trailing cloth')
        beam('sky',add(q,(x*8,y*8,0)),add(r,(x*2,y*2,9)),1.7,.35,4,'Hem')
        if j%3==1:
            beam('crystal',add(r,(0,0,-4)),add(r,(0,0,-13)),2.8,.3,4,'Hail')
    for i in range(3):
        hub('plum',(-2,0,i*7),19+i,6,10,Z,'Waist cinch')
        hub('sky',(-2,0,i*7+3),19.3+i,1,10,Z,'Waist thread')
    # Hood wraps an inky mask. Air gaps separate the crown feathers.
    keel('plum',[(-4,0,63,14,12),(0,0,76,19,19),(-3,0,91,22,23),(-12,0,108,12,10),(-30,0,122,2,2)],'Hood')
    plate('ink',18,11,[(0,68),(-19,85),(-13,98),(0,103),(13,98),(19,85)],'Storm mask',.84)
    for s in sides:
        plate('violet',21,6,[(s*2,101),(s*17,98),(s*26,116),(s*17,112)],'Diadem',.76)
        plate('sky',24,3,[(s*2,83),(s*17,91),(s*13,85),(s*4,81)],'Lightning eye')
        plate('crystal',24,3,[(s*9,77),(s*26,96),(s*20,79),(s*11,71)],'Cheek blade',.79)
        for j in range(3):
            p=(-6-7*j,s*(12+6*j),86-4*j)
            q=(-17-8*j,s*(28+8*j),108-8*j)
            beam('lapis',p,q,7,2,5,'Crown pinion')
            beam('sky',add(p,(5,0,0)),add(q,(3,0,0)),1.8,.6,4)
        # Elongated hands framing a suspended orb.
        elbow=(-6,s*36,16);palm=(21,s*33,6)
        beam('plum',(-6,s*20,50),elbow,9,6,7,'Sleeve')
        beam('violet',elbow,palm,8,4,6,'Gauntlet')
        beam('crystal',add(elbow,(0,s*7,0)),add(palm,(0,s*4,0)),1.8,.4,4)
        for j in range(3):
            q=(32,s*(29+5*j),12-j*5)
            beam('ink',palm,q,2.6,1.8,5,'Finger')
            beam('sky',q,(38,s*(22+5*j),21-j*5),2,.36,4,'Claw')
        for j in range(2):
            p=(-7,s*(22+j*8),51)
            q=(-17,s*(40+j*8),63+j*6)
            beam('violet',p,q,11-j*3,4,5,'Pauldron')
            beam('crystal',q,(-23,s*(53+j*7),78+j*5),4,.25,5,'Pauldron tip')
    plate('pink',24,4,[(0,90),(-4,98),(0,108),(4,98)],'Cyclops')
    eye('ink',15,0,45,27,26,24)
    rim('crystal',(26,0,45),28,3,5,24)
    for j in range(3):
        a=j*tau/3
        rim('violet',(28,0,45),31,7,7,7,arc=(a+.1,a+1.88))
        rim('sky',(32,0,45),29,1.8,2,7,arc=(a+.25,a+1.71))
        eye('pink',32,26*cos(a),45+26*sin(a),2.5,4,6)
    # Glacial rain beads and a suspended lightning bolt across the mantle.
    for s in sides:
        for j in range(4):
            y=s*(6+5*j)
            p=(15,y,12);q=(19,y*1.25,-16+j*3);r=(12,y*1.7,-27+j*3)
            beam('crystal',p,q,1.25,.85,5,'Pendant chain')
            beam('sky',q,r,2.2,.4,5,'Rain bead')
        beam('lapis',(12,s*7,106),(5,s*9,122),5,2,6,'Crown')
        beam('crystal',(5,s*9,122),(-8,s*7,135),2,.26,5,'Crown tip')
        for j in range(3):
            z=84+j*5
            beam('crystal',(24,s*15,z),(25,s*22,z+7),1.3,.5,5,'Mask filament')
    plate('ink',21,5,[(0,-28),(10,-6),(7,12),(-7,12),(-10,-6)],'Pectoral',.78)
    plate('sky',24,2,[(-4,7),(4,7),(1,-2),(-6,-5)],'Discharge')
    plate('sky',24,2,[(6,0),(0,-18),(-1,-4)],'Fork')
    # A single boomerang-shaped vane in local YZ. Instantiate at 120 degree intervals.
    part('nimbus_leg',(-39,0,0))
    plate('ink',0,16,[(50,-18),(58,-48),(81,-56),(106,-13),(97,28),(72,52),(58,21)],'Vane',.91)
    plate('plum',8,9,[(56,-22),(64,-45),(82,-51),(104,-8),(92,25),(72,48),(61,21)],'Enamel',.91)
    # Long hooked tips describe the orbit, with clear negative spaces.
    for j in range(3):
        y=113-j*10;z=58+j*11
        p=(0,y-10,-12+j*9);q=(-4-j*4,y,30+j*12);u=(-15-j*2,y-25,z);v=(-21-j*2,y-32,z+13-j*3)
        beam('lapis',p,q,11-j,9-j,5,'Quill')
        beam('violet',q,u,9-j,5,5,'Quill')
        beam('crystal',u,v,5,.32,5,'Vapor point')
        beam('sky',add(q,(8,2,0)),add(u,(4,1,0)),2,1,4,'Plasma trace')
    for j in range(3):
        y=75+12*j
        beam('violet',(0,y,-21),(1,y-16,-59+9*j),9,.5,5,'Barb')
    plate('violet',12,6,[(56,-11),(62,-37),(84,-16),(92,9),(69,22)],'Shield',.8)
    for j in range(3):
        plate('sky',14,3,[(63+6*j,-22-4*j),(61+6*j,-26-4*j),(69+6*j,-19-4*j),(71+6*j,-14-4*j)],'Hash')
    for x,r,l,m in [(13,18,7,'ink'),(17,15,5,'crystal'),(19,12,5,'plum'),(21,10,5,'sky')]:
        eye(m,x,77,3,r,l,12)
    # Orbiting caster nodes are deliberately smaller than the true central weak point.
    eye('ink',24,77,3,8.4,3,12)
    plate('sky',26,3,[(76,-5),(71,3),(77,11),(82,3)],'Storm lance',.68)
    for k in range(3):
        a=tau*k/3
        rim('violet',(19,77,3),22,4,6,5,arc=(a+.04,a+1.4),label='Floating contact')
        rim('sky',(22,77,3),21,1,1.7,4,arc=(a+.18,a+.96),label='Contact insert')
        y,z=77+18*cos(a-.28),3+18*sin(a-.28)
        beam('crystal',(16,y,z),(26,y,z),3,.35,5,'Discharger')
    for k in range(4):
        y=97-k*5;z=4+k*8
        beam('ink',(10,y,z),(12,y-8,z+6),2.7,2,5,'Airfoil slot')
        beam('sky',(13,y,z),(14,y-6,z+4),1,.5,4,'Airfoil edge')
    for k in range(3):
        beam('plum',(1,65+k*10,-29),(3,61+k*9,-42),3.4,2.5,6,'Feather barb')
        beam('crystal',(3,61+k*9,-42),(4,58+k*10,-52),2.5,.35,5,'Feather barb')
    for j in range(5):
        a=pi*j/4-.5
        eye('ink',19,77+16*cos(a),3+16*sin(a),1.7,3,6)
    for s in sides:
        beam('crystal',(6,60,s*14),(10,47,s*6),5,.35,5,'Fork')
    # Three disconnected lightning arcs make one rigid halo behind the vanes.
    part('nimbus_arm')
    rim('plum',(-52,0,0),69,5,6,36)
    rim('sky',(-49,0,0),66,2,3,36)
    for i in range(3):
        spin=i*tau/3
        rim('violet',(-52,0,0),91,7,6,13,arc=(-.58,.96))
        rim('sky',(-49,0,0),89,2,3,12,arc=(-.58,.84))
        for j in range(6):
            a=-.5+.23*j
            beam('crystal',(-52,67*cos(a),67*sin(a)),(-52,87*cos(a+.15),87*sin(a+.15)),3,1.4,4,'Harp')
        plate('plum',-52,10,[(80,-21),(103,5),(100,30),(78,16)],'Lightning rod')
        plate('violet',-52,9,[(92,-7),(128,16),(112,20),(94,17)],'Lightning rod')
        plate('sky',-46,2,[(92,0),(118,14),(110,15),(95,10)],'Spark')
        for j in range(3):
            a=.5+j*.16
            beam('sky',(-52,89*cos(a),89*sin(a)),(-52,(116-7*j)*cos(a+.06),(116-7*j)*sin(a+.06)),3,.26,4,'Corona')
    gear_core(True)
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
if __name__=='__main__':
    scarab()
    tempest()
    write()

def build_scene():
    import bpy
    from mathutils import Vector
    from StormGuardQA import pose
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.unit_settings.system='METRIC'
    scene.unit_settings.scale_length=.01
    scene.render.fps=24
    scene.render.threads_mode='FIXED'
    scene.render.threads=2
    scene.frame_start=1
    scene.frame_end=97
    bpy.context.preferences.filepaths.save_version=0
    mats={}
    for key,hex_code in palette.items():
        m=bpy.data.materials.new(key)
        rgb=list(bytes.fromhex(hex_code))
        m['rgb']=rgb
        m.diffuse_color=tuple((u/255/12.92 if u<=10 else ((u/255+.055)/1.055)**2.4) for u in rgb)+(1,)
        mats[key]=m
    for name,shift in [('carapace',-146),('nimbus',146)]:
        collection=bpy.data.collections.new(name.title())
        scene.collection.children.link(collection)
        base=bpy.data.objects.new(name,None)
        collection.objects.link(base)
        base.location=(0,shift,85 if name=='carapace' else 100)
        base.empty_display_size=5
        meshsets={}
        pivots=[]
        for i,(key,pos,axis,angle,mirror,size) in enumerate(pose(name,0)):
            fullname=name+'_'+key
            pivot=bpy.data.objects.new(fullname,None)
            collection.objects.link(pivot)
            pivot.parent=base
            pivot.empty_display_size=4
            pivot.location=pos
            pivot['file']=fullname+'.tri'
            pivot['slot']=([4,5,0,1,2,3])[i]
            pivots.append(pivot)
            if key not in meshsets:
                meshsets[key]=[]
                for title,mat,pts,faces in models[fullname]:
                    mesh=bpy.data.meshes.new(title)
                    # Use the exact same diagonals on nonplanar quads as the deployed geometry.
                    triangles=[(f[0],f[j],f[j+1]) for f in faces for j in range(1,len(f)-1)]
                    mesh.from_pydata(pts,[],triangles)
                    assert not mesh.validate(verbose=True),title
                    mesh.update()
                    mesh.materials.append(mats[mat])
                    meshsets[key].append(mesh)
            for mesh in meshsets[key]:
                ob=bpy.data.objects.new(mesh.name,mesh)
                collection.objects.link(ob)
                ob.parent=pivot
        for f in range(1,98):
            u=(f-1)/96
            open_amount=max(0,min(1,(.35-abs(u-.5))/.22))
            open_amount*=open_amount*(3-2*open_amount)
            for i,(key,pos,axis,angle,sign,size) in enumerate(pose(name,u)):
                o=pivots[i]
                if key=='arm' and name=='carapace':angle=sign*radians(38)*open_amount
                if key=='core':size=1+.29*open_amount
                o.scale=(size,sign*size,size)
                o.rotation_euler[axis]=angle
                o.keyframe_insert(data_path='rotation_euler',index=axis,frame=f)
                if key=='core':o.keyframe_insert(data_path='scale',frame=f)
    scene.frame_set(49)
    cam=bpy.data.cameras.new('Warden study')
    obj=bpy.data.objects.new('Warden study',cam)
    scene.collection.objects.link(obj)
    obj.location=(720,0,201)
    obj.rotation_euler=(Vector((0,0,121))-obj.location).to_track_quat('-Z','Y').to_euler()
    cam.type='ORTHO'
    cam.ortho_scale=590
    cam.clip_end=1800
    scene.camera=obj
    scene.render.engine='BLENDER_WORKBENCH'
    scene.render.resolution_x=1400
    scene.render.resolution_y=850
    scene.render.resolution_percentage=100
    scene.display.shading.color_type='MATERIAL'
    scene.display.shading.show_cavity=True
    scene.display.shading.cavity_type='BOTH'
    scene.view_settings.view_transform='Standard'
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            area.spaces.active.region_3d.view_perspective='CAMERA'
            area.spaces.active.overlay.show_overlays=False
            area.spaces.active.shading.color_type='MATERIAL'
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'StormGuard.blend'),compress=True)
if __name__=='__main__' and 'bpy' in sys.modules:
    sys.path.insert(0,str(HERE))
    build_scene()
