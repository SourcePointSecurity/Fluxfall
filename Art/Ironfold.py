"""Blender 5.3 source for two transforming enemies in Fluxfall.

The C++ pose sweep exports floor-space samples to IronfoldMotion.csv. Blender
binds the same closed, pivot-local triangles the game uses and inserts a key
on each sampled frame. X is forward, Y is right and Z is up. All units are cm.

See Rounds/Ironfold.md for the headless build and verification commands.
"""
import csv
from pathlib import Path
import re
import sys
from math import cos,sin,pi,radians,sqrt
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Zephyr as z
from Zephyr import D,M,A,I,C,G,L,F,B,S,Q,beam,ball,pipe,arc,spokes,polar,cube,add,mul,sub,tr
root=Path(__file__).resolve().parents[1]
work=root/'Saved/Release13/Classcraft'
source=(root/'Source/Flux/IronfoldCatalog.h').read_text()
pieces=re.findall(r'\{"(ironfold_[a-z_]+)",(true|false)\}',source)
slots=24
stride=4+(slots-4)//2
assert len(pieces)==2*stride
base=['131a24','475767','ce5a34','e2e7d4','8c3528','e8ac51','202432','829bad','543829','fff0ff','ff355c']
# Enamel, shadow, marking. Iron remains common so the same articulation,
# lens and moving pistons read through all four finishes on both chassis.
livery=[
 [('cb5132','853133','f2d39a'),('4264a6','283560','f0c54c'),('218c81','134548','f4e2a9'),('dbdac5','727681','a02d40')],
 [('2297ae','135065','e8efae'),('ae3856','672246','f0d78a'),('7756aa','452f7a','62f2e5'),('dfa12b','83442c','e4f1db')]
]
lo=False
paint=0
def ringx(x,r,depth,t,y=0,h=0,n=None,end=None):
    beam((x-depth*.5,y,h),(x+depth*.5,y,h),r,t,n or (7 if lo else 14),end)
def ringy(x,y,h,r,depth,t,n=None):
    beam((x,y-depth*.5,h),(x,y+depth*.5,h),r,t,n or (7 if lo else 14))
def orient(c,d,t,pitch=0,roll=0,yaw=0):
    # Closed brick with three-axis tilt. Angle names follow the game.
    mark=len(z.pts)
    cube((0,0,0),d,t)
    x,y,w=map(radians,(roll,pitch,yaw))
    def place(v):
        a,b,q=v
        b,q=b*cos(x)+q*sin(x),q*cos(x)-b*sin(x)
        return add(c,tr((a*cos(y)-q*sin(y),b,q*cos(y)+a*sin(y)),w))
    z.pts[mark:]=list(map(place,z.pts[mark:]))
def slab(c,d,t,bevel=2,roof=.86):
    # Octagonal footprint with opposing bevels and a sloping shoulder.
    x,y,h=(a*.5 for a in d)
    r=min(x*.6,y*.6,bevel*1.4)
    v=min(h*.6,bevel)
    corners=[(-x,-y+r),(-x+r,-y),(x-r,-y),(x,-y+r),(x,y-r),(x-r,y),(-x+r,y),(-x,y-r)]
    strata=((-h,1.),(h,roof)) if lo else ((-h,roof),(-h+v,1.),(h-v,1.),(h,roof))
    z.extrusion([add(c,(a*r1,b*r1,q)) for q,r1 in strata for a,b in corners],len(strata),8,t)
def bow(c,d,t,bevel=2,roof=.84):
    mark=len(z.pts)
    slab((0,0,0),(d[1],d[2],d[0]),t,bevel,roof)
    z.pts[mark:]=[add(c,(h,a,b)) for a,b,h in z.pts[mark:]]
def rotor_arc(c,r,a,b,w,h,t,n=12):
    # Y-axis drum. A positive angle raises the nose.
    mark=len(z.pts)
    arc((0,0,0),r,a,b,w,h,t,n)
    z.pts[mark:]=[add(c,(x,-q,y)) for x,y,q in z.pts[mark:]]
def bolt(c,r=1.4,axis='x',col=F):
    if lo:return
    if axis=='x':ringx(c[0],r,1.6,col,c[1],c[2],6)
    elif axis=='y':ringy(*c,r,1.6,col,6)
    else:pipe(c,r,1.6,col,6)
def sink(c,n,w,h,along=1):
    if lo:return
    x,y,q=c
    for i in range(n):
        cube((x+along*(i-(n-1)*.5)*4,y,q),(2.3,w,h),D)
def pinstrip(c,r,t,n=8):
    if lo:return
    for a in spokes(n,pi/n):
        bolt(add(c,(0,r*cos(a),r*sin(a))),1.1,'x',t)
def emblem(c,w):
    # Stencil cut for each livery. Supplied in both LODs, never a decal.
    x,y,h=c
    if paint==0:
        for s in [-1,1]:orient((x,y+s*.21*w,h),(.85,w*.54,w*.19),I,roll=-s*31)
    elif paint==1:
        for s in [-1,1]:orient((x,y+s*.19*w,h),(.85,w*.13,w*.58),I,roll=-22)
    elif paint==2:
        orient(c,(.85,w*.8,w*.18),I);orient(c,(.91,w*.18,w*.67),I)
    else:
        orient(c,(.85,w*.51,w*.51),I,roll=45)
        orient((x+.25,y,h),(.86,w*.24,w*.24),C,roll=45)
def begin(part,k):
    z.setup(k,part)
    z.stem=part
    z.colors=base[:]
    if k==1:z.colors[M]='405873';z.colors[F]='86b1b4'
    z.colors[A],z.colors[C],z.colors[I]=livery[k][paint]
def finish():
    # Near and far assets use precisely the same pivots and lamp flags.
    z.write((0,0,0))
    if z.bpy:
        item=z.bpy.data.objects[z.stem]
        item.hide_render=True
        item.hide_set(True)
        item['paint_slot']=paint
        item['distant_mesh']=lo
def crawler_hull():
    # Inclined glacis, exposed lifting eyes and chamfered cheek armour.
    slab((-9,0,-2),(126,88,55),C,6,.76)
    slab((-11,0,1),(116,86,41),A,5,.91)
    slab((-4,0,23),(103,76,12),M,3)
    slab((7,0,29),(80,63,7),A,2)
    bow((43,0,-10),(27,83,28),L,4)
    bow((53,0,-9),(12,69,22),A,3)
    bow((58,0,-10),(6,43,12),C,1.5)
    emblem((61.5,0,-10),16)
    for s in [-1,1]:
        bow((40,30*s,11),(53,28,37),A,4,.72)
        bow((64,30*s,11),(8,19,20),C,2)
        bow((68.4,30*s,14),(3,15,6),I,1)
        bow((66.4,30*s,7),(2.2,13,3),L,.6)
        orient((-3,36*s,28),(54,5,5),I,yaw=s*3)
        if not lo:
            for i in range(3):
                orient((67.2,24*s+i*5*s,7),(2.3,2,4),G,roll=s*18)
            for a in (-14,14):bolt((59.3,a,-9),1.5)
            for i in range(3):
                pipe((-54,(-12+12*i)*s,30),4.3,4,A,7)
                pipe((-54,(-12+12*i)*s,32.5),2.9,1.3,D,7)
            # Armour panel seam and worn corner plate on each side.
            bow((52,32*s,-12),(16,10,17),I,2)
            for x in (-43,-21,1):
                bolt((x,42*s,0),2,'y')
            sink((-22,s*24,33),6,12,2.5)
    slab((-61,0,8),(22,59,35),M,4)
    if not lo:
        for i in range(8):
            cube((-72.5,-24+7*i,9),(3,3.4,23),D)
def crawler_sight():
    bow((-5,0,-1),(28,46,31),M,4,.71)
    bow((10,0,0),(17,40,26),D,3)
    bow((17,0,0),(9,35,19),G,2)
    bow((20,0,0),(7,31,17),L,2)
    bow((23,0,0),(5,26,12),Q,1)
    slab((12,0,14),(36,47,6),F,2)
    for i in [-1,1]:
        cube((26,i*6,0),(1.5,1.8,12),D)
        if not lo:
            bolt((21,i*16,7));bolt((21,i*16,-7))
            ringy(1,21*i,0,8,6,D,10)
            ringy(1,24*i,0,4,2,G,7)
    if not lo:
        for i in (-2,0,2):cube((26,i,0),(1.,.8,10),S)
def crawler_bore():
    # Axial barrel with two separated recoil collars and a pepperpot brake.
    bow((-9,0,0),(62,39,28),D,5)
    bow((9,0,2),(31,35,30),M,3)
    for x,d,r,t in [(21,14,15,G),(34,18,12,D),(60,45,9,F),(84,22,13,M),(96,4,14,G),(98,2,10,D)]:
        ringx(x,r,d,t)
    ringx(99,6,1,Q)
    for s in (-1,1):
        cube((0,17*s,-2),(31,3,6),G)
        if not lo:
            beam((15,12*s,0),(68,9*s,0),2.2,M,9)
            ringx(23,4.4,8,M,s*12,0,9)
            for x in [79,85,91]:cube((x,12.6*s,0),(3.2,2.1,6),D)
    if not lo:
        slab((-6,0,15),(39,23,5),L,1.5)
        sink((-7,0,17),7,17,3)
        for x in (37,44,62,70):ringx(x,10,3,M)
        pinstrip((98.6,0,0),12,F)
def crawler_keel():
    pipe((0,0,7),30,23,D,10 if lo else 18)
    pipe((0,0,16),26,26,M,9 if lo else 15,19)
    pipe((0,0,27),22,6,G,10 if lo else 16)
    slab((0,0,-5),(49,82,29),M,4)
    bow((23,0,-5),(13,48,21),D,3)
    for s in (-1,1):
        ringy(0,s*37,-5,16,17,D)
        ringy(0,s*38,-5,13,19,F)
        if not lo:
            for y in (7,14):orient((30,s*y,-5),(2,4,12),G,roll=s*23)
            beam((10,27*s,0),(18,12*s,32),4,F,8)
def track(tail):
    # A closed track carcass, road wheels and individual steel grousers.
    slab((0,0,0),(72,31,49),D,4)
    n=8 if lo else 13
    for s in (-1,1):
        rotor_arc((s*27,0,0),23,-pi/2+(pi if s<0 else 0),pi/2+(pi if s<0 else 0),8,35,L,n)
        cube((0,0,s*(24 if lo else 23)),(54,35,10 if lo else 8),L)
        ringy(27*s,0,0,18,33,M)
        if not lo:
            for i in range(9):
                a=-pi/2+(i+.5)*pi/9+(pi if s<0 else 0)
                orient((27*s+27.35*cos(a),0,27.35*sin(a)),(3.3,37,6.4),F if i==2 and tail else M,pitch=a*180/pi)
            for j in range(6):cube((-22.5+j*9,0,s*27.55),(6.8,37,2.9),M)
    for x in (-27,0,27):
        ringy(x,0,0,16 if x else 12,36,D,8 if lo else 15)
        ringy(x,0,0,12 if x else 8,38,F,8 if lo else 12)
        ringy(x,0,0,7.5 if x else 5,39,G if x==0 else M,7 if lo else 10)
        if not lo:
            ringy(x,0,0,4.4,40,D,8)
            for s in (-1,1):
                for a in spokes(5):bolt((x+7*cos(a),s*19.5,7*sin(a)),1,'y',L)
    slab((-7 if tail else 7,0,11),(40,32,18),F if tail else M,4)
    for s in (-1,1):
        orient((s*52,0,7),(5,31,17),G if tail else F,pitch=s*18)
        if not lo:orient((s*55,0,7),(3,20,5),D,pitch=s*18)
def crawler_track():track(False)
def crawler_tail():track(True)
def crawler_link():
    ringy(0,0,0,14,25,M,9 if lo else 14)
    bow((40,0,0),(65,24,29),D,4)
    bow((34,0,0),(46,31,36),F,5)
    ringx(67,11,24,G)
    ringy(78,0,0,16,31,D)
    ringy(78,0,0,11,35,M)
    ringy(78,0,0,6,37,G)
    for s in (-1,1):
        if not lo:
            orient((39,s*15,4),(26,2,6),D)
            for i in range(3):orient((32+i*6,s*16,4),(3,2,5),G,pitch=17)
            beam((11,s*9,-14),(58,s*9,-14),2.3,M,7)
def crawler_shank():
    ringx(38,11,69,M)
    ringx(28,8.5,46,F)
    bow((46,0,0),(47,31,34),L,4,.8)
    bow((50,0,4),(31,33,33),M,4,.8)
    ringy(81,0,0,12,27,F)
    ringy(81,0,0,7,31,G)
    if not lo:
        for x in (14,24,59,68):ringx(x,12.5,4,G)
        for s in (-1,1):
            beam((8,9*s,-13),(75,9*s,-13),2.8,F,9)
            bolt((47,17*s,1),3,'y')
            bolt((55,17*s,1),3,'y')
def crawler_pod():
    # Twin-stack breaching tubes. Door hinge location is (42, 0, 23).
    bow((-3,0,0),(89,47,49),C,5)
    bow((-9,0,0),(68,50,53),A,5)
    bow((38,0,0),(9,45,45),L,3)
    for s in (-1,1):
        for side in (-1,1):
            ringx(42,9,4,M,10.5*s,10.5*side,7 if lo else 12)
            ringx(43,7.8,4,D,10.5*s,10.5*side,7 if lo else 12)
            ringx(44.1,5.4,2.1,S,10.5*s,10.5*side,6 if lo else 10)
        slab((-8,23*s,0),(46,8,33),A,3)
        orient((14,25*s,1),(11,5,35),I,pitch=13)
        if not lo:
            orient((-12,27*s,2),(27,2,21),C)
            for j in range(4):orient((-20+6*j,28*s,2),(3,2,15),L,pitch=-14)
            for x in (22,-36):bolt((x,24.7*s,13),2.1,'y')
            for y in (9,17):cube((-48,10*s,y-13),(3,9,5),M)
    slab((-14,0,27),(42,31,4),C,1.4)
    sink((-14,0,29),7,20,2.5)
def crawler_shutter():
    ringy(0,0,0,3.2,47,F)
    bow((5.5,0,-22),(6.5,43,44),M,2)
    bow((8,0,-23),(4,35,34),D,1.2)
    for s in (-1,1):
        orient((10,s*10,-24),(2,14,4.6),G,roll=s*30)
        if not lo:
            orient((10,s*10,-16),(2,14,4.6),F,roll=s*30)
            for h in (-6,-39):bolt((9,s*17,h))
    bow((11,0,-35),(2,17,3),S,.45)
def crawler_yoke():
    ringx(28,10,54,D)
    ringx(43,13,23,M)
    for x in (4,22,37,55):ringx(x,12 if x<37 else 14,3,G if x==22 else F)
    if not lo:
        for s in (-1,1):
            beam((4,s*10,5),(60,s*10,5),3,M,8)
            beam((4,s*10,-5),(60,s*10,-5),2,F,8)
def crawler_flue():
    ringx(-4,11,59,D)
    ringx(5,15,23,M)
    ringx(-28,13,12,F)
    ringx(-35,10,3,L)
    ringx(-36.5,6,1.7,S)
    if not lo:
        for x in (-19,-12,18):ringx(x,14,3,G,0,0,12)
        for a in spokes(6):beam((1,14*cos(a),14*sin(a)),(19,14*cos(a),14*sin(a)),1.4,F,6)
def crawler_driver():
    # Grousers turn this exposed star under each track shoe. The brass
    # index contrasts with the surrounding teeth even from the far LOD.
    ringy(0,0,0,12.3,41,D,10 if lo else 15)
    ringy(0,0,0,8.5,42,F,8 if lo else 12)
    ringy(0,0,0,5.9,44,G,6)
    for j,a in enumerate(spokes(5 if lo else 7)):
        orient((10*cos(a),0,10*sin(a)),(8,42,3.4),G if j==0 else M,pitch=a*180/pi)
        if not lo:
            ringy(10*cos(a),0,10*sin(a),1.12,43,F,6)
    if not lo:
        ringy(0,0,0,2.8,45,D,6)
def roller_nave():
    # Split-shell gyroscope. Tailward fins and a sprung windshield enclose
    # the drive motor. A copper pectoral makes the front unambiguous in motion.
    ball((-2,0,-1),(44,34,42),C,10 if lo else 19,4 if lo else 8)
    ball((1,0,2),(43,35,36),A,10 if lo else 18,4 if lo else 7)
    bow((26,0,5),(25,57,42),C,6)
    bow((31,0,7),(15,51,31),L,4)
    for s in (-1,1):
        orient((14,19*s,28),(38,18,12),A,pitch=-16,roll=26*s)
        orient((14,19*s,34),(35,4,3),I,pitch=-16,roll=26*s)
        orient((19,21*s,-17),(37,15,12),A,pitch=22,roll=-19*s)
        orient((23,23*s,-13),(30,14,6),C,pitch=22,roll=-19*s)
        ringy(0,32*s,0,22,9,D,8 if lo else 16)
        ringy(0,35*s,0,17,9,F)
        ringy(0,37*s,0,14,11,L)
        if not lo:
            for i in range(3):
                orient((-18+6*i,23*s,22),(3.2,8,13),M,pitch=-31,roll=31*s)
            for a in spokes(6):
                bolt((18*cos(a),37*s,18*sin(a)),1.5,'y',G)
    bow((34,0,-15),(15,28,18),A,3,.78)
    emblem((42,0,-15),15)
    if not lo:
        slab((-9,0,39),(31,18,7),M,2)
        sink((-9,0,42),6,12,3)
        for i in range(3):
            orient((21-i*5,0,-30-i*2),(5,30,5),M,pitch=38)
def roller_iris():
    ringx(-5,21,22,D)
    ringx(6,22,9,M)
    ringx(11,20,8,G)
    ringx(14,17,7,L)
    ringx(17,14,7,F)
    ringx(19,12,6,D)
    ringx(21,10,5,Q,0,0,8 if lo else 15,7)
    ringx(23,3.5,3,S)
    for s in (-1,1):
        orient((14,14*s,12),(17,17,7),L,roll=s*29)
        if not lo:
            orient((16,14*s,16),(17,18,3),F,roll=s*29)
            ringy(-2,21*s,-4,7.5,7,M)
            bolt((-2,24.7*s,-4),3,'y',G)
            for a in (.14,.45,.76):bolt((15.5,17*s*cos(a),-17*sin(a)),1.2,'x')
def roller_fan():
    ringx(-1,21,24,D)
    ringx(-7,25,8,M)
    ringx(-13,21,6,L)
    ringx(-19,8,11,G)
    ringx(-24,5,4,S)
    for a in spokes(8 if not lo else 5):
        t=180*a/pi
        orient((-14,12*cos(a),12*sin(a)),(5,19,4),F,roll=-t+21)
        if not lo:
            orient((1,22*cos(a),22*sin(a)),(24,7,5),L,roll=-t)
            orient((0,26*cos(a),26*sin(a)),(14,2,3),G,roll=-t)
def roller_cradle():
    slab((0,0,-2),(36,45,22),L,3,.78)
    pipe((0,0,11),15,38,D,8 if lo else 12)
    pipe((0,0,22),18,6,F,8 if lo else 14)
    ringy(0,0,-6,10,56,M)
    for s in (-1,1):
        ringy(0,s*25,-6,6,8,G,7)
        beam((2,12*s,-3),(-7,10*s,33),4,M,7)
        if not lo:
            beam((7,18*s,1),(5,10*s,23),2.6,F,7)
            bolt((17,9*s,0),2,'x')
def roller_rim():
    # Each side is two half drums. The wheel stays hollow between the
    # stepped spokes. At full height the upper arc becomes a shoulder fan.
    for r,w,d,c in [(63,15,21,L),(58,7,24,C),(68,5,21,M)]:
        rotor_arc((0,0,0),r,-1.553,1.553,w,d,c,10 if lo else 22)
    for i in range(5):
        a=-1.215+i*.6075
        degrees=a*180/pi
        orient((37*cos(a),0,37*sin(a)),(49,12,9),M,pitch=degrees)
        orient((48*cos(a),0,48*sin(a)),(27,18,13),A,pitch=degrees)
        if not lo:
            orient((34*cos(a),0,34*sin(a)),(16,15,5),I,pitch=degrees)
            for s in (-1,1):bolt((49*cos(a),9*s,49*sin(a)),2,'y',G)
    for j in range(7):
        a=-1.341+j*.447
        rotor_arc((0,0,0),62,a-.186,a+.186,9,26,A if j!=3 else I,2 if lo else 4)
        if not lo:
            for s in (-1,1):
                rotor_arc((0,13*s,0),62,a-.12,a+.12,2,1.3,I if j!=3 else C,3)
    for j in range(14 if not lo else 8):
        n=14 if not lo else 8
        a=-pi/2+(j+.5)*pi/n
        orient((69.5*cos(a),0,69.5*sin(a)),(4.5,24,12 if not lo else 21),D,pitch=a*180/pi)
        if not lo:
            orient((71.7*cos(a),0,71.7*sin(a)),(1.45,17,7),M,pitch=a*180/pi)
    if not lo:
        for a in (-1.28,0,1.28):
            ringy(62*cos(a),0,62*sin(a),3,28,L,8)
            ringy(62*cos(a),0,62*sin(a),1.6,29,S,7)
def roller_haunch():
    ringy(0,0,0,9,20,D)
    ringx(27,7,52,M)
    bow((24,0,0),(32,19,23),L,3)
    bow((19,0,2),(21,22,24),F,3)
    ringy(58,0,0,11,22,D)
    ringy(58,0,0,7,25,G)
    if not lo:
        ringx(41,9,4,F)
        for s in (-1,1):
            beam((7,8*s,-8),(49,8*s,-8),2.5,G,7)
            bolt((17,11*s,2),2,'y',M)
def roller_stilt():
    ringx(26,6,48,F)
    ringx(41,8,27,L)
    bow((21,0,1),(21,15,20),D,2)
    bow((37,0,2),(19,19,21),M,3)
    ringy(61,0,0,8,19,M)
    ringy(61,0,0,4,22,G,7)
    if not lo:
        for x in (11,31,46):ringx(x,9,3,G,0,0,10)
        for s in (-1,1):beam((9,6*s,8),(57,6*s,8),2.3,F,7)
def roller_talon():
    bow((0,0,-1),(29,20,19),D,4,.76)
    slab((-8,0,-7),(31,24,9),M,2)
    for s in (-1,1):
        orient((15,8*s,-5),(26,8,8),F,pitch=-11,yaw=s*7)
        orient((24,9*s,-7),(12,7,6),G,pitch=-12,yaw=s*7)
        if not lo:
            bolt((1,10*s,-1),2,'y',F)
            orient((13,7*s,-1),(12,6,3),L,pitch=-23,yaw=s*7)
def roller_elbow():
    ringy(0,0,0,10,26,L)
    ringx(29,6,55,M)
    bow((24,0,0),(29,19,19),F,3)
    ringy(59,0,0,11,19,L)
    ringy(59,0,0,7,22,G)
    if not lo:
        for s in (-1,1):beam((7,7*s,-7),(52,7*s,-7),2.2,G,7)
        ringx(41,9,5,D)
def roller_sickle():
    # Double bevel. Cutting edge, steel back and glowing fuller are
    # independent, closed blades that meet at a hooked tip.
    ringy(0,0,0,11,18,D)
    ringy(0,0,0,7,21,G)
    ringy(0,0,0,4,24,M)
    bow((13,0,1),(25,16,17),L,2)
    bow((22,0,1),(12,21,23),M,3)
    stations=[(21,0,7),(38,5,10),(59,6,7),(75,0,4),(84,-12,.48)]
    def edge(base,high,width,t):
        line=[]
        for x,h,r in stations:
            d=max(.26,width*r)
            line.extend([(x,d,h+base*r),(x,d,h+high*r),(x,-d,h+high*r),(x,-d,h+base*r)])
        z.extrusion(line,len(stations),4,t)
    edge(-1.,1.,.52,F)
    edge(.36,1.1,.575,M)
    edge(-1.09,-.72,.56,S)
    if not lo:
        edge(-.39,-.22,.572,L)
        edge(-.11,.16,.55,G)
        for s in (-1,1):
            bolt((22,11*s,0),2,'y')
            orient((29,7*s,1),(17,4,6),D,pitch=24)
def roller_clutch():
    # The clutch lugs are also the two shoulder caps in the deployed form.
    ringy(0,0,0,21,15,D)
    ringy(0,0,0,19,17,M)
    ringy(0,0,0,14,19,G)
    ringy(0,0,0,11,22,L)
    ringy(0,0,0,7,24,S)
    if not lo:
        for a in spokes(9):
            ringy(17*cos(a),0,17*sin(a),1.85,19,F,6)
            orient((14*cos(a),0,14*sin(a)),(4,19,2.7),D,pitch=a*180/pi)
def roller_hook():
    # The opposing jaw opens at charge and meets the long edge on contact.
    ringy(0,0,0,7,20,L)
    ringy(0,0,0,4.3,22,G,7)
    bow((10,0,-3),(17,13,13),D,1.7)
    for y,t in [(4.8,M),(5.2,F)]:
        line=[]
        for x,h,r in [(10,-3,5.7),(28,-6,6.4),(46,-4,4.4),(62,6,.55)]:
            z1,z2=(h-r,h+r*.59) if t==M else (h+r*.4,h+r)
            w=y*min(1.,r/5)
            line.extend([(x,w,z1),(x,w,z2),(x,-w,z2),(x,-w,z1)])
        z.extrusion(line,4,4,t)
    if not lo:
        for i in range(4):
            x=17+i*8
            orient((x,0,-3 if i in (1,2) else -1),(3,8.5,5),G,pitch=25)
        ringy(0,0,0,2.3,23,D,6)
def roller_ram():
    ringx(13,2.3,26,F)
    ringx(8,3.8,14,L)
    ringy(0,0,0,4,18,M)
    ringy(26,0,0,4,17,G)
    if not lo:
        ringx(14,4,3,G,0,0,8)
        ringx(4,4.2,3,M,0,0,8)
def build():
    global lo,paint
    for (stem,has) in dict.fromkeys(pieces):
        k=1 if stem.startswith('ironfold_roller_') else 0
        for paint in range(4 if has=='true' else 1):
            for lo in [False,True]:
                begin(stem+(str(paint) if has=='true' else '')+('_lo' if lo else ''),k)
                globals()[stem[9:]]()
                finish()
    assert len(z.totals)==76
    for k in (4,5):
        for far in (False,True):
            print('Ironfold',k,'distant' if far else 'near',sum(z.totals[key(k,j,0,far)] for j in range(slots)),'tris')
def key(k,j,p=0,far=False):
    stem,has=pieces[(k-4)*stride+(j if j<4 else 2+j//2)]
    return stem+(str(p) if has=='true' else '')+('_lo' if far else '')
def motion_path():
    return work/'IronfoldMotion.csv'
def motion():
    values={}
    with motion_path().open(encoding='ascii',newline='') as h:
        for line in csv.DictReader(h):
            row=tuple(int(line[x]) for x in ('Kind','Frame','Slot'))
            assert row not in values
            values[row]=tuple(float(line[x]) for x in ('X','Y','Z','Pitch','Yaw','Roll','Extension','Fold','Wind','Recoil'))
    assert len(values)==2*slots*240
    return values
def rig():
    bpy=z.bpy
    bpy.context.preferences.filepaths.file_preview_type='NONE'
    from mathutils import Vector
    scene=z.scene
    scene.frame_start=1;scene.frame_end=240;scene.render.fps=30
    sheet=motion()
    base_objects=tuple(bpy.data.objects)
    collection=bpy.data.collections.new('Model library · alternate finishes and distance meshes')
    scene.collection.children.link(collection)
    for item in base_objects:
        scene.collection.objects.unlink(item)
        collection.objects.link(item)
    collection.hide_render=True;collection.hide_viewport=True
    for k,label in [(4,'Crawler'),(5,'Roller')]:
        group=bpy.data.collections.new(label+' · drive assembly')
        scene.collection.children.link(group)
        anchor=bpy.data.objects.new(label,None)
        anchor.location=(0,-127 if k==4 else 127,0)
        anchor.empty_display_type='PLAIN_AXES';anchor.empty_display_size=46
        group.objects.link(anchor)
        glow={}
        for j in range(slots):
            mesh=bpy.data.objects[key(k,j)].data
            joint=bpy.data.objects.new(label+f'.{j:02d}.'+key(k,j).split('_')[-1],mesh)
            group.objects.link(joint)
            joint.parent=anchor
            joint['slot']=j
            joint['base_model']=key(k,j)
            joint['far_model']=key(k,j,0,True)
            for i,m in enumerate(mesh.materials):
                if m.name not in ('Enamel FFF0FF','Enamel FF355C'):continue
                if m.name not in glow:
                    lamp=m.copy();lamp.name=label+' '+('pilot' if m.name.endswith('355C') else 'bar')
                    c=(1.,.26,.035,1.) if k==4 else (.054,.83,1.,1.)
                    lamp.diffuse_color=c
                    shader=lamp.node_tree.nodes.get('Principled BSDF')
                    shader.inputs['Base Color'].default_value=c
                    shader.inputs['Emission Color'].default_value=c
                    intensity=shader.inputs['Emission Strength']
                    for tick in range(1,241,2):
                        raw=sheet[(k,tick,j)]
                        intensity.default_value=1.4+(6.0*raw[8]+4.0*raw[9] if m.name.endswith('355C') else 0)
                        intensity.keyframe_insert('default_value',frame=tick)
                    glow[m.name]=lamp
                joint.material_slots[i].link='OBJECT'
                joint.material_slots[i].material=glow[m.name]
            # Use an equivalent continuous Euler around the signed seam.
            last=None
            for tick in range(1,241):
                x,y,h,p,yaw,r,e,d,w,recoil=sheet[k,tick,j]
                joint.location=(x,y,h)
                angles=[-r,-p,yaw]
                if last:
                    for i,a in enumerate(angles):
                        angles[i]=a+360*round((last[i]-a)/360)
                last=angles
                joint.rotation_euler=tuple(map(radians,angles))
                joint.scale=(e,1,1)
                for tag in ('location','rotation_euler','scale'):
                    joint.keyframe_insert(tag,frame=tick,group=label)
            assert joint.animation_data and joint.animation_data.action
            joint.animation_data.action.name=joint.name+' · transform and attack'
    for n,t in [('Vehicle',1),('Release locks',29),('Settle',76),('Stride',102),
                ('Prime',145),('Attack',166),('Hit',178),('Stow',187),('Drive',234)]:
        scene.timeline_markers.new(n,frame=t)
    # A neutral light stage for inspection. The .tri exports contain only the
    # original moving parts. Lights, floor and camera stay in the Blender study.
    group=bpy.data.collections.new('Studio · Blender only')
    scene.collection.children.link(group)
    def place(label,data,location,target):
        obj=bpy.data.objects.new(label,data)
        group.objects.link(obj);obj.location=location
        obj.rotation_euler=(Vector(target)-Vector(location)).to_track_quat('-Z','Y').to_euler()
        return obj
    world=bpy.data.worlds.new('Deck at dawn');world.use_nodes=True
    world.node_tree.nodes['Background'].inputs['Color'].default_value=(.16,.25,.37,1.)
    world.node_tree.nodes['Background'].inputs['Strength'].default_value=.45
    scene.world=world
    def area(label,loc,color,size,power):
        lamp=bpy.data.lights.new(label,'AREA');lamp.color=color;lamp.size=size;lamp.energy=power
        place(label,lamp,loc,(0,0,115))
    area('Softbox',(425,-170,550),(1,.86,.72),430,3900000)
    area('Skylight',(-200,-230,660),(.58,.82,1),400,2900000)
    area('Rim',(-460,230,255),(.41,.68,1),280,3700000)
    area('Front fill',(210,290,155),(.86,.93,1),230,1300000)
    floor=bpy.data.meshes.new('Blue floor')
    floor.from_pydata([(-2400,-3000,-.6),(2400,-3000,-.6),(2400,3000,-.6),(-2400,3000,-.6)],[],[(0,1,2,3)])
    mat=bpy.data.materials.new('Blue slate');mat.diffuse_color=(.044,.064,.086,1.)
    mat.use_nodes=True
    shade=mat.node_tree.nodes.get('Principled BSDF')
    shade.inputs['Base Color'].default_value=mat.diffuse_color
    shade.inputs['Roughness'].default_value=.64
    floor.materials.append(mat)
    stage=bpy.data.objects.new('Studio floor',floor);group.objects.link(stage)
    camera=bpy.data.cameras.new('Three quarter')
    camera.type='ORTHO';camera.ortho_scale=628;camera.clip_end=5400
    scene.camera=place('Three quarter',camera,(1200,-467,500),(0,0,135))
    scene.render.engine='CYCLES'
    scene.cycles.device='CPU'
    scene.cycles.samples=16;scene.cycles.max_bounces=4;scene.cycles.use_denoising=True
    scene.render.resolution_percentage=100;scene.render.resolution_x=1440;scene.render.resolution_y=920
    scene.render.image_settings.file_format='PNG'
    scene.frame_set(82)
    for screen in bpy.data.screens:
        for space in screen.areas:
            if space.type=='VIEW_3D':
                view=space.spaces.active
                view.region_3d.view_perspective='CAMERA'
                view.shading.color_type='MATERIAL'
                view.clip_end=7000
                view.overlay.show_extras=False
    target=root/'Art'/'Ironfold.blend'
    bpy.ops.wm.save_as_mainfile(filepath=str(target),compress=True)
    bpy.ops.wm.open_mainfile(filepath=str(target))
    meshes=[o for o in bpy.data.objects if 'slot' in o]
    assert len(meshes)==2*slots and all(o.animation_data and o.animation_data.action for o in meshes)
    scene=bpy.context.scene
    for tick in [1,12,30,58,78,108,135,161,166,192,224,240]:
        scene.frame_set(tick)
        for obj in meshes:
            k=4 if obj.parent.name=='Crawler' else 5
            row=sheet[k,tick,obj['slot']]
            assert max(abs(a-b) for a,b in zip(obj.location,row[:3]))<.001
            assert abs(obj.scale.x-row[6])<1.e-5
    print('PASS',2*slots,'animated assemblies, 240 frames at 30fps, model and pose round-trip')
    if '--proof' in sys.argv:render()
def render():
    bpy=z.bpy
    scene=bpy.context.scene
    scene.render.resolution_percentage=60;scene.cycles.samples=7
    for tick in (1,82,49,163):
        scene.frame_set(tick)
        scene.render.filepath=str(work/f'Ironfold{tick:03d}.png')
        bpy.ops.render.render(write_still=True)
if __name__=='__main__':
    if '--inspect' in sys.argv:
        assert z.bpy
        z.bpy.ops.wm.open_mainfile(filepath=str(root/'Art'/'Ironfold.blend'))
        render()
    else:
        build()
        if z.bpy:rig()
