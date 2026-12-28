"""Eclipse and Citadel. Run Blender -b -P Art/eclipse.py -- eclipse or citadel."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from legion import *
corona=paint('Corona','ff3c0c')
honey=paint('Sunstone','ffad20')
ochre=paint('Old gold','a6611a')
wine=paint('Oxblood','6b1430')
aqua=paint('Ice','4bcdf9')
iron=paint('Blue iron','344d5a')
brick=paint('Burnished copper','cd492b')

def nucleus(r,ice):
    r.part('core')
    c=aqua if ice else corona
    d=white if ice else honey
    for x,w,radius,tint in [(-4,14,17,ink),(2,6,16,d),(6,4,14,black),(9,3,11,c),(11,2,7,white),(12,2,5,c)]:
        tube(tint,x,0,0,w,radius,'x',16)
    for j in range(6 if ice else 9):
        a=2*pi*j/(6 if ice else 9)
        def tip(rad,t):return (rad*cos(a)-t*sin(a),rad*sin(a)+t*cos(a))
        shield(iron if ice else wine,8,0,0,[tip(12,-3),tip(12,2),tip(20,5),tip(18,-3)],5)
        shield(c,11,0,0,[tip(13,-1),tip(14,1),tip(18,3),tip(18,-1)],1.5)
    r.end()

def eclipse(r):
    r.part('body')
    # Overlapping dark abdomen rings and a sloping thorax lifted by the wing yokes.
    skin(wine,[(-26,0,-49,6,7),(-13,0,-22,13,13),(-5,0,8,14,17),(0,0,36,23,24),(0,0,56,22,27),(0,0,69,16,17)],12)
    for j in range(5):
        z=-43+j*13
        x=-22+j*5
        skin(ink,[(x,0,z,9+j,10+j),(x+5,0,z+8,13+j,16+j),(x+5,0,z+11,11+j,15+j)],10)
        diamond(x+17+j,0,z+8,6,honey)
    tube(ink,18,0,45,21,21,'x',16)
    hoop(honey,27,0,45,22,3,4,16)
    # Eclipsed sun disk behind the mask with a partial corona.
    tube(ink,-24,0,78,6,38,'x',28)
    hoop(honey,-24,0,78,38,4,8,28)
    hoop(corona,-22,0,78,43,2,5,28)
    for j in range(13):
        a=j*pi/12
        beam(honey,(-24,40*cos(a),78+40*sin(a)),(-24,(52+j%2*10)*cos(a),78+(52+j%2*10)*sin(a)),4,.3,4)
    skin(ash,[(6,0,62,10,12),(7,0,78,18,22),(4,0,91,19,18),(0,0,101,7,10)],12)
    diamond(24,0,87,9,honey)
    diamond(26,0,87,5,corona)
    for s in sides:
        beam(ink,(1,s*15,46),(0,s*40,53),10)
        beam(honey,(20,s*5,72),(17,s*24,86),7,2,5)
        beam(corona,(24,s*6,75),(20,s*19,84),3,1.6,6)
        beam(ochre,(9,s*10,94),(18,s*27,117),4,.3,6)
        for j in range(5):
            beam(honey,(9+j*1.7,s*(11+j*3),96+j*4),(9+j*1.7,s*(13+j*4),106+j*4),2,.25,4)
        for j in range(2):
            a=(10,s*16,21-j*16)
            b=(22,s*(32+j*4),6-j*14)
            d=(31,s*(25+j*5),-19-j*19)
            beam(ochre,a,b,5,3)
            beam(ink,b,d,5,2)
            beam(honey,d,(40,d[1]-s*8,d[2]+3),3,.2,5)
    r.end()
    r.part('leg')
    beam(ink,(0,0,0),(-26,0,-34),8,6)
    tube(honey,-25,0,-34,16,7,'y',8)
    beam(wine,(-26,0,-34),(-14,0,-65),10,4,6)
    beam(honey,(-14,0,-65),(6,0,-77),4,.3,4)
    for j in range(3):tube(corona,-22+j*2,0,-43-5*j,2,9-j,'z',8)
    r.end()
    r.part('arm')
    # A single wing mounted along positive local Y. The negative side mirrors Y.
    tube(black,0,0,0,24,14)
    tube(honey,0,0,0,26,10)
    tube(ink,0,0,0,28,7)
    tube(corona,0,0,0,29,4)
    for cells in [
        [(2,-6),(3,14),(41,48),(95,69),(124,73),(120,54),(105,28),(81,4),(53,-7)],
        [(3,-3),(52,-6),(87,-17),(98,-33),(76,-36),(78,-55),(54,-48),(49,-77),(29,-53)]]:
        shield(ink,0,0,0,cells,9)
    for side in sides:
        def leaf(c,points,z=5.6):shield(c,side*z,0,0,points,2.6)
        leaf(ochre,[(10,8),(43,44),(116,68),(98,29),(69,2),(37,-3)])
        leaf(wine,[(12,4),(35,-5),(79,-17),(67,-26),(51,-38),(44,-61),(25,-38)])
        for poly in [[(16,12),(44,42),(64,48),(53,33)],[(27,13),(50,27),(42,11)],[(64,34),(69,49),(108,64),(87,42)],
                     [(54,8),(80,13),(98,33),(76,30)],[(18,-4),(35,-11),(39,-39),(28,-32)],[(46,-14),(75,-20),(54,-32)]]:
            leaf(honey,poly,7.4)
        for j in range(5):
            y=112-j*8
            z=54-j*10
            diamond(9*side,y,z,4,corona)
        for y,z,d in [(67,27,18),(45,-26,11)]:
            for x,rad,c in [(8,1,black),(10,.78,corona),(12,.57,ink),(14,.3,white)]:
                tube(c,side*x,y,z,2.4,rad*d,'x',12)
        for p,q in [((10,11),(47,46)),((47,46),(122,72)),((8,-4),(44,-66)),((10,0),(71,-16))]:
            beam(honey,(side*6,*p),(side*6,*q),2.3,1,5)
    r.end()
    r.parts['arm'].scale.y=-1
    nucleus(r,False)

def citadel(r):
    r.part('body')
    r.spine(iron,True)
    # Three-stage plated shoulders and rearmost exhaust stacks.
    box(iron,-15,0,38,37,86,61,7)
    box(ink,-15,0,67,41,84,18,3)
    for s in sides:
        for j in range(2):
            x,y,h=-26+16*j,s*31,100-j*11
            tube(black,x,y,h-22,44,8,'z',10)
            tube(steel,x,y,h-10,18,8.4,'z',10)
            tube(ink,x,y,h,5,9,'z',10)
            tube(corona,x,y,h+2.6,1,6,'z',10)
            for k in range(3):tube(brick,x,y,h-5-5*k,2,9,'z',10)
        for k in range(3):
            solid(iron if k!=1 else brick,(5,s*(34+5*k),75-10*k),(56,29,14),2,(-s*14,0,0))
        segment(ochre,(18,s*30,77),(25,s*15,20),10)
        for j in range(3):box(white,33,s*(27+j*6),74-j*1.6,2,3,10,.4,-20)
        segment(black,(1,15*s,2),(0,s*27,-25),20)
        segment(iron,(9,16*s,4),(8,s*28,-19),15)
    box(black,4,0,80,37,42,36,6)
    box(iron,6,0,95,41,46,15,3)
    box(brick,13,0,90,33,49,7,1.5)
    box(ink,22,0,82,12,41,11,2)
    box(aqua,28,0,83,2,33,4)
    for j in range(-3,4):
        box(steel,26,j*4.7,71,7,2.8,11,1,-10)
        if j%2:box(black,29,j*4.7,83,2,2,7)
    for j in (-1,0,1):box(iron,10,j*16,105,34,10,9,1)
    box(ink,23,0,14,16,35,20,2)
    for k in range(4):box(brick,31,0,9+4*k,4,30,2,.4,-14)
    r.end()
    r.shin(iron,True)
    r.part('arm')
    tube(ink,0,0,0,35,18,'y')
    tube(brick,0,0,0,38,13,'y')
    tube(gray,0,0,0,40,8,'y')
    segment(black,(-4,0,-9),(-21,0,-49),22)
    segment(iron,(-7,0,-21),(-14,0,-42),34)
    segment(ink,(-18,0,-45),(28,0,-54),25)
    for s in sides:
        beam(steel,(3,s*13,-3),(19,s*13,-50),4)
        beam(brick,(11,s*13,-22),(17,s*13,-44),5)
    # Hammer gauntlets with telescoping rams and glowing knuckle batteries.
    shield(ink,28,0,-47,[(-19,-38),(-24,-23),(-24,38),(-15,45),(15,45),(24,38),(24,-23),(19,-38)],30)
    for j in range(3):
        z=-19-23*j
        box(iron,44,0,z,12,49,22,3)
        box(brick,50,0,z,7,45,12,2)
        for jx in (-1,0,1):
            y=jx*14
            tube(ink,54,y,z,5,6,'x',8)
            tube(gun,57,y,z,3,4.7,'x',8)
            tube(aqua,59,y,z,2,2.9,'x',8)
    for s in sides:
        tube(gray,27,s*20,-49,83,5,'z',8)
        tube(black,27,s*20,-69,31,7,'z',8)
        beam(steel,(27,s*20,-83),(27,s*20,-99),7,.3,5)
    r.end()
    nucleus(r,True)

def motion(r,flying):
    for t in range(49):
        phase=t*pi/24
        pulse=sin(phase*.5)**6
        def key(obj,prop='rotation_euler'):obj.keyframe_insert(prop,frame=t+1)
        core=r.parts['core'];core.rotation_euler.x=phase;key(core)
        if flying:
            r.root.location.z=20+10*sin(phase)
            key(r.root,'location')
        for s,suffix in [(-1,''),(1,'_right')]:
            arm=r.parts['arm'+suffix]
            leg=r.parts['leg'+suffix]
            if flying:
                arm.rotation_euler.x=s*radians(12+24*sin(phase*2)+32*pulse)
                leg.rotation_euler.y=radians(13+10*cos(phase*2))
            else:
                arm.rotation_euler.y=radians(10*s*sin(phase)-29*pulse+28*sin(phase*.5)**16)
                leg.rotation_euler.y=radians(13*s*sin(phase))
                if t==0:
                    leg['foot']=[list(o.matrix_local@v.co) for o in leg.children for v in o.data.vertices]
                leg.location.z=-min((leg.rotation_euler.to_matrix()@Vector(v)).z for v in leg['foot'])+6*max(0,s*cos(phase))*sin(phase)**2
                key(leg,'location')
            key(leg);key(arm)
    scene.frame_start=1;scene.frame_end=48;scene.render.fps=24
    scene.frame_set(1)

name=sys.argv[-1]
if name in ('eclipse','citadel'):
    flying=name=='eclipse'
    rig=Rig(name,0,0)
    (eclipse if flying else citadel)(rig)
    motion(rig,flying)
    frame(name.title(),(0,0,151 if flying else 108),(940,-206,243),410 if flying else 323,(1200,980))
    scene.frame_set(24 if flying else 16)
    scene.render.filepath='//'+name.title()+'-pose.png'
    bpy.ops.render.render(write_still=True)

