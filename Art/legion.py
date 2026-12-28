"""Mechanical factions. Blender -b -P Art/legion.py -- 33, 34, 35, 36 or 37."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from expansion import *
blood=paint('Oxide','ac2033')
lime=paint('Caustic','9ddd31')
cyan=paint('Aqua','22bdcc')
plum=paint('Twilight','602c80')
platinum=paint('Satin steel','b7c4cc')
buff=paint('Limestone','c3a880')

def plates(c,axis=1):
    for s in sides:
        segment(ash,(16,s*16,28),(11,s*30,56),13)
        segment(c,(21,s*16,29),(15,s*30,57),8)
        for i in range(3):box(ink,22-i*1.6,s*(19+i*3),36+i*7,3,8,2,0,-8)
def mech_arm(c):
    tube(black,0,0,0,22,12,'y')
    tube(gray,0,0,0,25,8,'y',8)
    segment(ink,(0,0,-5),(-9,0,-29),15)
    segment(c,(6,0,-7),(-3,0,-25),12,19)
    tube(black,-9,0,-30,21,9,'y')
    tube(gray,-9,0,-30,23,5,'y')
    segment(gun,(-10,0,-30),(14,0,-39),18)
    for s in sides:
        beam(steel,(-7,8*s,-29),(14,8*s,-36),2)
def cable(c,points,r=3,n=6):
    for a,b in zip(points,points[1:]):beam(c,a,b,r,None,n)
def crown(c,x,y,z,s):
    beam(c,(x,y,z),(x-6,y+s*6,z+24),6,.35,4)
    beam(gold,(x+2,y,z),(x+1,y+s*5,z+17),2,.3,4)
def bastion(r):
    r.part('body')
    r.spine(gun,True)
    plates(cyan)
    for s in sides:
        box(ink,-17,26*s,59,27,18,62,4)
        box(cyan,-16,26*s,77,29,19,9,1.5)
        box(gray,-13,26*s,93,24,17,7,1)
        for j in range(3):box(steel,-12,26*s,31+j*7,28,19,3)
        tube(ink,0,s*12,16,21,6,'x')
        segment(cyan,(12,11*s,11),(15,19*s,-19),10,14)
    box(ash,0,0,81,36,36,29,7)
    box(steel,4,0,88,38,38,15,4,-6)
    box(cyan,8,0,93,34,23,9,2)
    box(black,20,0,78,13,38,15,3)
    for i in range(-3,4):
        box(blue,27,i*4,79,2,2.35,7-abs(i),.4)
        box(gray,23,i*4,68,7,2,6,.6)
    r.end()
    r.shin(cyan,True)
    r.part('arm')
    mech_arm(cyan)
    # Segmented riot mantlets with stepped edge rails.
    segment(black,(6,0,-38),(26,0,-24),19)
    shield(ink,25,0,-23,[(-20,36),(-11,50),(11,50),(20,36),(20,-35),(10,-59),(0,-66),(-10,-59),(-20,-35)],14)
    for s in sides:
        shield(cyan,33,0,-23,[(s,44),(11*s,44),(18*s,34),(18*s,-29),(4*s,-57)],4)
        segment(steel,(36,s*17,8),(36,s*17,-52),3)
        segment(blue,(37,s*13,-8),(37,s*8,-50),2)
        for z in (7,-51):tube(black,38,s*17,z,3,2.2,'x',6)
    box(black,36,0,4,6,30,18,2)
    for j in range(-2,3):box(gold,39,j*5,4,2,2.5,11)
    front(35,0,-26,7,blue)
    r.end()

def scorpion(r):
    r.part('body')
    r.spine(blood)
    plates(gold)
    skin(ash,[(3,0,59,13,15),(8,0,72,24,26),(1,0,85,19,22),(0,0,93,10,12)])
    for s in sides:
        segment(blood,(25,2*s,80),(18,23*s,85),10)
        segment(red,(29,3*s,78),(22,18*s,81),4)
        beam(steel,(23,11*s,72),(28,s*7,60),5,.5,5)
        for j in range(2):
            a=(-11,18*s,27-j*16)
            b=(-21,(50+j*9)*s,20-j*23)
            beam(ink,a,b,6)
            beam(blood,b,(-11,(70+j*6)*s,-25-j*22),7,.6,5)
    # With the root behind the spine, the stinger curls over the helmet.
    tail=[(-13,0,4),(-45,0,17),(-63,0,57),(-57,0,97),(-29,0,124),(12,0,132),(45,0,122)]
    for j,(a,b) in enumerate(zip(tail,tail[1:])):
        beam(blood,a,b,14-j*.8,11-j*.8,8)
        tube(black,*b,23-j,10,'y',10)
        tube(gold,*b,24-j,5,'y',8)
    beam(orange,tail[-1],(62,0,92),10,.35,5)
    beam(red,(54,0,116),(63,0,93),4,.25,5)
    r.end()
    r.shin(blood)
    r.part('arm')
    mech_arm(blood)
    box(blood,17,0,-32,32,29,21,4)
    front(34,0,-31,9,orange)
    for s in sides:
        segment(ash,(26,s*9,-28),(40,s*19,-13),10)
        beam(blood,(40,s*19,-13),(61,s*12,9),8,5,6)
        beam(steel,(61,s*12,9),(66,s*2,14),6,.4,4)
        for j in range(3):beam(gold,(45+j*5,s*(17-2*j),j*5-8),(46+j*5,s*(10-2*j),j*5-8),3,.5,4)
    r.end()
def specter(r):
    r.part('body')
    skin(onyx,[(0,0,-17,5,8),(-2,0,15,13,16),(-2,0,44,21,29),(0,0,62,18,31),(0,0,69,12,16)],10)
    tube(ink,19,0,45,16,12)
    for s in sides:
        tube(ash,0,29*s,53,19,8,'y')
        for j in range(3):
            beam(plum,(-4,s*(15+j*6),55-j*5),(-21,s*(28+j*9),-9-j*10),12-j,.5,5)
            beam(laser,(5,s*(16+j*6),48-j*5),(-20,s*(28+j*9),-8-j*10),2.2,.35,4)
        beam(violet,(3,18*s,56),(-19,47*s,94),12,.5,4)
    skin(plum,[(7,0,63,15,22),(7,0,87,22,24),(-5,0,103,17,13),(-24,0,113,2,2)])
    shield(ink,28,0,81,[(-16,7),(0,17),(16,7),(13,-7),(0,-22),(-13,-7)],6)
    for s in sides:
        beam(steel,(30,15*s,88),(31,2*s,62),4,.35,5)
        segment(laser,(31,1*s,78),(31,10*s,83),3)
    diamond(32,0,88,5,amethyst)
    hoop(violet,-20,0,80,34,2,3)
    r.end()
    r.part('leg')
    for j in range(3):
        beam(onyx,(-j*4,-4+j*4,9),(-18-j*6,-6+j*5,-55+j*6),8,.5,5)
        beam(violet,(4-j*4,-4+j*4,1),(-18-j*6,-6+j*5,-55+j*6),3,.4,4)
    r.end()
    r.part('arm')
    beam(ink,(0,0,0),(-9,0,-30),8)
    beam(violet,(-10,0,-30),(13,0,-45),10,7,5)
    hoop(amethyst,17,0,-45,12,1.7,3,12)
    front(16,0,-45,8,laser)
    for j in (-1,0,1):
        beam(plum,(13,j*6,-47),(36,j*9,-63),4,2,5)
        beam(steel,(36,j*9,-63),(45,j*8,-53),2.3,.2,4)
    r.end()

def sapper(r):
    r.part('body')
    r.spine(olive)
    for s in sides:
        for j in range(3):
            tube(ink,-23,(16+8*j)*s,56,68,6,'z',8)
            tube(orange,-23,(16+8*j)*s,70,26,6.3,'z',8)
            tube(gray,-23,(16+8*j)*s,90,10,5,'z',8)
            tube(red,-23,(16+8*j)*s,97,5,3,'z',8)
        cable(gold,[(-22,19*s,72),(4,28*s,69),(21,22*s,50),(18,15*s,32)],2.8)
        box(black,16,s*17,41,14,11,26,2)
        for i in range(4):box(orange,23,s*17,32+6*i,1.4,8,3,0,-15)
    box(gun,1,0,81,31,32,29,5)
    tube(olive,4,0,94,11,23,'z')
    tube(gold,4,0,90,4,25,'z')
    box(black,14,0,79,13,37,17,3)
    for s in sides:front(21,9*s,80,6,red)
    box(orange,17,0,66,14,20,11,2)
    for j in range(-2,3):box(black,24,j*3,66,1,1.8,8)
    r.end()
    r.shin(olive)
    r.part('arm')
    mech_arm(olive)
    tube(black,25,0,-37,37,14)
    tube(orange,26,0,-37,18,15)
    for j in range(6):
        a=2*pi*j/6
        front(44,9*sin(a),-37+9*cos(a),4,red)
    for j in range(3):box(ink,19+6*j,0,-22,2,10,3,0,-20)
    r.end()

def monk(r):
    r.part('body')
    r.spine(sand)
    skin(orange,[(0,0,-29,19,33),(0,0,-13,18,31),(0,0,5,15,24)])
    for s in sides:
        for i in range(5):
            a=pi*i/10
            tube(wood,20-i*2,s*(14+10*sin(a)),30+7*i,10,5,'x',8)
            tube(gold,25-i*2,s*(14+10*sin(a)),30+7*i,2,2,'x',8)
        beam(sand,(9,9*s,1),(23,21*s,-47),9,.4,4)
        tube(gold,1,s*16,72,10,7,'y',10)
    skin(buff,[(3,0,60,10,10),(3,0,76,18,19),(0,0,92,18,18),(0,0,100,10,11)],12)
    tube(wood,0,0,96,6,17,'z')
    tube(gold,0,0,102,8,9,'z')
    tube(ink,0,0,111,12,5,'z')
    box(ink,16,0,81,12,33,11,2)
    for s in sides:segment(blue,(23,3*s,81),(23,13*s,82),2.6)
    diamond(19,0,91,5,gold)
    shield(wood,19,0,68,[(-11,4),(0,0),(11,4),(9,-2),(0,-7),(-9,-2)],4)
    diamond(21,0,64,4,gold)
    for j in range(2):
        segment(wood,(13,5,61-j*3),(9,18,58-j*3),3)
        segment(wood,(13,-5,61-j*3),(9,-18,58-j*3),3)
    r.end()
    r.shin(sand)
    r.part('arm')
    mech_arm(orange)
    beam(sand,(12,0,-39),(28,0,-21),10)
    box(wood,28,0,-19,14,15,15,3)
    for i in range(4):box(sand,30,-6+i*4,-8,6,3.52,18,1)
    hoop(gold,35,0,-17,18,2.4,3)
    front(35,0,-17,6,blue)
    r.end()

def wasp(r):
    r.part('body')
    skin(ink,[(-26,0,-23,3,4),(-19,0,3,15,18),(0,0,40,21,23),(-2,0,61,20,19),(0,0,75,7,9)])
    for i in range(3):
        tube(lime,-20+i*6,0,-10+i*9,4,11+i*4,'z')
    beam(gun,(-25,0,-20),(-40,0,-44),6,.4,5)
    tube(ink,19,0,45,17,13)
    for s in sides:
        beam(lime,(1,11*s,60),(0,39*s,53),11,6,6)
        front(15,11*s,64,9,blue)
        beam(steel,(14,s*16,39),(31,19*s,11),4,.4,5)
        beam(ink,(2,s*9,69),(-7,s*20,93),2.2)
        beam(blue,(-7,s*20,93),(-9,s*23,98),2.5)
    r.end()
    r.part('leg')
    beam(gun,(0,0,6),(19,0,-18),9,7,8)
    tube(lime,21,0,-15,20,8)
    front(32,0,-15,7,blue)
    r.end()
    r.part('arm')
    # Vertical paired propulsors pivot outwards in flight.
    tube(ink,0,0,0,15,8)
    for s in sides:
        segment(lime,(-4,0,s*3),(-9,0,s*23),8)
        hoop(gun,-8,0,26*s,20,5,8)
        hoop(lime,-4,0,26*s,20,2,2)
        for j in range(5):
            a=j*2*pi/5
            segment(steel,(-7,0,s*26),(-7,17*sin(a),s*26+17*cos(a)),3)
        front(-5,0,26*s,6,blue)
    r.end()

onyx=paint('Obsidian','252039')
def lineup(title,functions,places,lifts,extent,height,boss=False):
    rigs=[]
    for f,y,lift in zip(functions,places,lifts):
        r=Rig(f.__name__,y,lift)
        f(r)
        r.core(boss)
        rigs.append(r)
    for r in rigs:r.animate()
    for f in [1,10,19,25,34,43,49]:
        scene.frame_set(f)
        bpy.context.view_layer.update()
        for r in rigs:
            core=r.parts['core']
            assert (core.location-Vector((30,0,130))).length<1e-4
            assert abs(core.rotation_euler.x-2*pi*(f-1)/48)<.001
            if r.name not in ('specter','wasp'):
                feet=[]
                for key in ('leg','leg_right'):
                    feet.append(min((o.matrix_world@v.co).z for o in r.parts[key].children for v in o.data.vertices))
                assert abs(min(feet))<.12,(r.name,f,feet)
            if f==10:assert not r.parts['arm'].rotation_euler.to_matrix().is_identity
    print('Seven keyed pose tests passed',title)
    scene.frame_set(1)
    frame(title,(0,0,height),(1000,-196,210),extent,(1570,1030))
    scene.frame_set(19)
    scene.render.filepath='//'+title+'-pose.png'
    bpy.ops.render.render(write_still=True)
if sys.argv[-1]=='33':lineup('Ironclad',[bastion,scorpion],[-96,77],[0,0],392,111)
if sys.argv[-1]=='34':lineup('Blackout',[specter,sapper],[-84,84],[15,0],397,113)
if sys.argv[-1]=='35':lineup('Vigil',[monk,wasp],[-87,85],[0,15],362,103)

def hydra(r):
    r.part('body')
    r.spine(moss,True)
    plates(gold)
    for side in (-1,0,1):
        y=side*67
        z=98-19*abs(side)
        x=8-13*abs(side)
        pts=[(-20,side*10,34),(-26,side*41,46),(-18,side*60,65),(x,y,z)]
        if side==0:pts=[(-15,0,45),(-23,0,68),(x,y,z)]
        for a,b in zip(pts,pts[1:]):
            beam(teal,a,b,17,14,10)
            for t in (.22,.64):
                q=Vector(a).lerp(Vector(b),t)
                beam(gold,q,q+(Vector(b)-Vector(a))*.1,17,16,10)
        # Cobras each have their own flared neck, swept horns, two fangs and split jaw.
        shield(teal,x-9,y,z,[(-26,16),(-14,23),(14,23),(26,16),(27,-1),(16,-23),(-16,-23),(-27,-1)],10)
        skin(moss,[(x+10,y,z-11,17,12),(x+8,y,z+6,23,20),(x-4,y,z+14,19,15)],10)
        box(ink,x+26,y,z-8,24,25,13,3)
        box(teal,x+28,y,z-2,23,28,9,3)
        box(teal,x+23,y,z-16,22,25,5,1.7,-9)
        for s in sides:
            beam(gold,(x,y+13*s,z+9),(x-19,y+29*s,z+31),8,.3,5)
            beam(white,(x+39,y+10*s,z-3),(x+41,y+9*s,z-19),3,.3,5)
            segment(ink,(x+24,y+3*s,z+4),(x+17,y+17*s,z+10),6)
            segment(blue,(x+27,y+4*s,z+3),(x+21,y+16*s,z+8),3.5)
            tube(black,x+39,y+6*s,z-1,2,2.2,'x',8)
            for i in range(3):
                box(gold,x-2,y+s*(20+i*.5),z+9-7*i,7,8,3)
        diamond(x+20,y,z+11,6,gold)
    for s in sides:
        beam(ink,(-12,s*20,4),(-40,s*60,-26),12,8,6)
        beam(moss,(-40,s*60,-26),(-2,s*89,-38),9,4,6)
        beam(gold,(-2,s*89,-38),(22,s*95,-24),5,.2,5)
    r.end()
    r.shin(teal,True)
    r.part('arm')
    mech_arm(teal)
    tube(gun,23,0,-36,37,15,'x',10)
    tube(gold,24,0,-36,11,16,'x',10)
    front(43,0,-36,11,blue)
    for j in range(6):
        a=2*pi*j/6
        beam(white,(36,14*cos(a),-36+14*sin(a)),(59,9*cos(a),-36+9*sin(a)),5,.4,4)
    r.end()

def regent(r):
    r.part('body')
    r.spine(platinum,True)
    # Layered fan cloak and shoulder-mounted pennants.
    shield(blood,-21,0,10,[(-24,65),(-61,42),(-87,-58),(-42,-42),(-20,-79),(0,-58),(20,-79),(42,-42),(87,-58),(61,42),(24,65)],9)
    for s in sides:
        segment(gold,(-16,58*s,50),(-16,85*s,-44),4)
        for j in range(3):
            x=-20-j*6
            y=48+19*j
            z=57-19*j
            beam(ash,(-23,20*s,46),(x,y*s,z),7)
            beam(gold,(x,y*s,z),(x,(y+15)*s,z+62),5,.2,4)
            shield(blood,x,0,0,[(s*(y+12),z+48),(s*(y+28),z+39),(s*(y+11),z+27)],3)
        beam(gold,(0,20*s,59),(-18,61*s,102),11,.5,5)
        segment(gold,(21,15*s,31),(13,32*s,57),9)
        segment(ink,(24,18*s,36),(15,30*s,54),4)
        for j in range(3):
            tube(gold,11+2*j,s*(26-j*4),53-j*7,18,3.21,'x',8)
        beam(gold,(8,s*12,5),(9,s*29,-36),12,.5,5)
    skin(ash,[(6,0,62,11,9),(3,0,78,21,20),(0,0,96,22,22)],10)
    for s in sides:
        shield(white,20,0,77,[(s*3,14),(s*21,18),(s*18,-1),(s*6,-15)],5)
        segment(blue,(24,s*2,78),(24,s*17,85),4)
        beam(gold,(18,s*15,78),(20,s*7,59),4,.3,4)
    diamond(25,0,89,9,gold)
    diamond(27,0,90,4,blue)
    tube(gold,0,0,105,9,25,'z',12)
    tube(blood,0,0,105,3,25.25,'z',12)
    for j in range(9):
        a=2*pi*j/9
        beam(gold,(22*cos(a),22*sin(a),108),(29*cos(a),29*sin(a),134-10*(j%2)),6,.3,4)
        tube(blue,25*cos(a),25*sin(a),112,5,3,'z',8)
    r.end()
    r.shin(platinum,True)
    r.part('arm')
    mech_arm(white)
    box(gold,0,0,8,35,31,11,3)
    box(black,19,0,-39,17,18,16,2)
    tube(gold,29,0,-37,49,4,'z',10)
    box(gold,29,0,-14,8,36,6,1)
    front(32,0,-14,6,blue)
    shield(platinum,29,0,0,[(-11,-11),(-8,39),(0,62),(8,39),(11,-11),(0,-6)],6)
    shield(white,33,0,0,[(0,-7),(0,59),(7,39),(10,-10)],2)
    beam(blue,(34,0,-7),(34,0,49),2,.2,4)
    beam(gold,(29,0,-58),(29,0,-68),6,.45,4)
    r.end()
if sys.argv[-1]=='36':lineup('Hydra',[hydra],[0],[0],397,110,True)
if sys.argv[-1]=='37':lineup('Regent',[regent],[0],[0],397,110,True)

