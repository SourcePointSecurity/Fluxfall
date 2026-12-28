"""Editable Highline flight / field engineer portraits. Run with Blender 5.3 in background."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from expansion import *

portraits=OUT.parent/'Portraits'
portraits.mkdir(exist_ok=True)
ceramic=paint('Arctic enamel','f2eee2',.35)
frost=paint('Shadow glaze','a9c7d0')
azure=paint('Flight blue','12618a')
ocean=paint('Helm blue','174369')
sapphire=paint('Optic','101e37')
ice=paint('Cold trim','86f3f5',0)
safety=paint('Wing orange','f26620')
iris=paint('Canopy reflection','ffb43a',.65)
saffron=paint('Hot glass','ffde78',.45)
plum=paint('Plum','432946')
cassis=paint('Aubergine','754160')
leaf=paint('Sage','74a786')
pale=paint('Shoot','b8d984')
pine=paint('Evergreen','285947')
fern=paint('Juniper highlight','aac9a0')
bronze=paint('Tool brass','bf7438')

def slab(c,x,z,p,side=1,depth=1):
    return shield(c,x,0,z,[(y*side,h) for y,h in p],depth)

def ray(c,p,q,r):
    return beam(c,p,q,r,None,10)

def badge(botany,x,y,z,r):
    if not botany:
        for s in sides:
            slab(safety,x,z,[(r*u,r*v) for u,v in [(.1,.02),(.97,.51),(.75,.09),(.1,-.28)]],s,.74)
            slab(safety,x,z,[(r*u,r*v) for u,v in [(.15,-.4),(.63,-.1),(.53,-.34),(.15,-.59)]],s,.74)
        slab(ceramic,x+.56,z,[(r*u,r*v) for u,v in [(0,1),(.26,0),(0,-.81),(-.26,0)]],1,.96)
        slab(azure,x+1.07,z,[(r*u,r*v) for u,v in [(0,.55),(.105,.09),(0,-.25),(-.105,.09)]],1,.82)
    else:
        tube(bronze,x,y,z,1,r*.66,'x',6)
        tube(plum,x+.62,y,z,1,r*.56,'x',6)
        for k in range(6):
            a=pi*k/3+pi/2
            f=lambda v,w:(r*(v*cos(a)-w*sin(a)),r*(v*sin(a)+w*cos(a)))
            slab(fern if k%2 else leaf,x+1.4,z,[f(.23,0),f(.5,.21),f(.77,.18),f(.88,0),f(.77,-.18),f(.5,-.21)],1,.87)
            pt=f(.88,0)
            tube(saffron,x+1.9,pt[0],z+pt[1],.97,r*.097,'x',6)
        tube(saffron,x+2,y,z,1.18,r*.22,'x',6)

def foundation(botany):
    plate,under,accent,hue=(leaf,pine,saffron,plum) if botany else (ceramic,azure,safety,ocean)
    skin(black,[(0,0,-6,15,19),(1,0,7,18,24),(2,0,25,22,29),(-2,0,36,19,35),(-3,0,43,13,19)],18)
    for i in range(6):
        tube(under if i in (2,4) else black,0,0,41+2.14*i,2,14-(i%2)*1.6,'z',20)
    tube(accent,0,0,46.5,1.05,15,'z',24)
    for s in sides:
        solid(hue,(13,s*16,24),(19,27,27),4.1,(-28*s,3,0))
        solid(plate,(20,s*16,26),(12,23,19),2.9,(-25*s,8,-7*s))
        slab(under,26,24,[(8,0),(20,12),(27,8),(12,-9)],s,1.4)
        slab(accent,27,25,[(15,4),(20,10),(23,8),(17,2)],s,.9)
        segment(ink,(4,s*16,45),(23,s*10,16),7.3)
        segment(under,(6,s*16,44),(24,s*10,17),5.3)
        segment(accent,(8,s*15,43),(25,s*10,19),1.28)
        # Release blocks and inset latches.
        solid(gun,(19,s*13,36),(10,9,11),1.1,(-s*13,-17,0))
        solid(under,(23.9,s*13,35),(2,7,8),.43,(-s*13,-17,0))
        for j in range(3):box(accent,25+j*.44,s*13,32.9+j*1.65,1,4.8,.71,.14,-20)
        for i in range(2):
            box(black,20.5,s*(6+i*10),7.5,7,9.6,16,1.45)
            box(hue,24.1,s*(6+i*10),8,2.7,8,11,1)
            for j in range(4):
                box(under if j%2 else gray,25.6,s*(6+i*10),4+j*2.4,1.1,6,1.1,.15)
        tube(black,0,31*s,27,9,12,'y',16)
        solid(hue,(0,34*s,29),(26,23,24),4,(-s*21,2,0))
        solid(under,(1,35*s,34),(28,22,18),3,(-s*20,0,-s*8))
        solid(plate,(3,34*s,38),(29,22,13),3,(-s*19,0,-s*8))
        for i in range(3):
            solid(accent if i==0 else hue,(17,31*s+s*i*3,37-i*1.2),(2.6,1.6,6),.32,(0,-21,0))
        for z in (20,24,28):
            solid(gun,(13.9,34*s,z),(4.8,14,2.7),.7,(0,0,-s*5))
            tube(steel,16.63,35*s,z,1,.85,'x',6)
    for xx,rr,col in ((24,11,black),(27,10,under),(28.3,9,accent),(29,8.4,hue)):
        tube(col,xx,0,23,2.23,rr,'x',12)
    badge(botany,30.78,0,23,6.9)
    skin(hue,[(4,0,50,10,11),(4,0,56,15,14),(1,0,67,19,19),(-2,0,81,20,20),(-4,0,91,17,16),(-4,0,95,9,9)],18)
    for s in sides:
        for y,r,c in [(16,12,ink),(21,10.8,plate),(23,9.2,under),(24,7.1,gun),(25.5,5,accent),(26.3,3.1,hue)]:
            tube(c,0,s*y,71,3.22,r,'y',12)
        for j in range(6):
            a=pi*j/3
            tube(steel,8*cos(a),s*25,71+8*sin(a),1,.72,'y',6)

def canopy(c,rows,steps=20):
    # A compound-curved lens. The rim and light bands share the same surface.
    v=[];polys=[]
    for x,r,z,lift in rows:
        for i in range(steps+1):
            t=i/steps*2-1
            v.append((x-t*t*10.1,t*r,z+abs(t)**1.48*lift))
    for j in range(len(rows)-1):
        for i in range(steps):
            k=i+(steps+1)*j
            polys.append((k,k+1,k+2+steps,k+1+steps))
    m=bpy.data.meshes.new(c.name+' formed')
    m.from_pydata(v,[],polys)
    m.materials.append(c)
    o=bpy.data.objects.new(c.name+' lens',m)
    kit.col.objects.link(o);o.parent=kit.root
    return o

def tern():
    foundation(False)
    # Oxygen mask, pressure seals and vanes on the flight helmet.
    skin(ceramic,[(3,0,73,21,22),(2,0,84,22,23),(-1,0,94,18,19),(-4,0,99,12,13),(-7,0,100,5,6)],22)
    for s in sides:
        slab(frost,18.4,72,[(5,2),(21,6),(17,-9),(10,-18),(4,-13)],s,6.3)
        slab(azure,21.2,72,[(7,1),(18,4),(16,-7),(8,-14),(6,-8)],s,2)
        slab(safety,22.7,72,[(9,-4),(16,-2),(15,-5),(10,-9)],s,1.1)
        solid(ocean,(-14,s*29,45),(14,14,32),3,(-s*18,0,0))
        tube(steel,-12,s*31,59,7,6,'z')
        tube(ice,-12,s*31,62,3,4,'z')
        # Tapered winglets, with the lower one partially behind the shoulder.
        for k in range(2):
            slab(azure if k==0 else ceramic,-16-k*2,54,[(20,-10),(28,-6),(39+4*k,26-14*k),(36+4*k,27-14*k),(22,8)],s,6)
            slab(ice,-12.6-k*2,54,[(24,-5),(26,-2),(36+4*k,23-14*k),(35+4*k,22-14*k)],s,1.7)
        slab(ocean,5.5,77,[(15,2),(19,13),(32,23),(30,11),(22,-2)],s,5)
        slab(ceramic,8.3,77,[(18,1),(21,13),(31,22),(28,10),(24,6)],s,2)
        slab(safety,9.7,77,[(24,11),(31,21),(29,14),(24,9)],s,.7)
        solid(azure,(2,s*5.8,98.8),(17,5.4,4.6),1.05,(0,14,0))
        solid(frost,(5,s*5.8,100.34),(10,3.41,1.6),.52,(0,14,0))
    canopy(ink,[(22.6,17,64,11),(26.7,20,72,7),(26,21,84,1),(24.3,19.2,87,0)])
    canopy(azure,[(23.55,16.8,65.4,10.8),(27.12,19.4,72.5,6.4),(26.44,20.6,84.1,1.3)])
    canopy(sapphire,[(24.1,16.1,66.7,9.9),(27.6,19,73,6.2),(26.9,20.13,83.3,1.5)])
    canopy(safety,[(26.2,16.3,70.1,8.8),(28.2,18.8,73.4,6.6),(27.2,19.35,81.3,1.6)])
    canopy(iris,[(27.97,18.2,74.5,6),(27.49,18.88,80.5,1.7)])
    canopy(saffron,[(27.64,18.6,79.6,2.2),(27.59,18.82,80.64,1.94)])
    slab(ceramic,23,62,[(-9,1),(-4,8),(4,8),(9,1),(5,-9),(-5,-9)],1,6)
    slab(ocean,26.5,62,[(-6,1),(-3,5),(3,5),(6,1),(4,-7),(-4,-7)],1,1.5)
    for i in range(3):box(black,27.4,0,58+i*2.45,1,6+i,1,.22)
    for s in sides:
        tube(steel,23.6,s*9.1,58,4,4,'x',10)
        tube(azure,26,s*9.1,58,2,3.2,'x',10)
        tube(black,27.2,s*9.1,58,1,2.24,'x',10)
    badge(False,23.4,0,90,4.5)

def briar():
    foundation(True)
    # Brass ladder on a deployable pollinator pack.
    for s in sides:
        for h in (0,1):
            offset=6*h
            tube(bronze,-10,s*(23+offset),50,27+7*h,4.5,'z',10)
            tube(plum,-10,s*(23+offset),56,9,5,'z',10)
            tube(pale,-10,s*(23+offset),64+4*h,2.2,3.6,'z',10)
        for k in range(3):
            o=k*4.3
            blade=[(20+o,-9),(25+o,-5),(31+o,13-k*4),(30+o,25-k*5),(23+o,16-k*4)]
            slab(pine,-15-k*1.5,55,blade,s,6)
            slab(leaf if k!=1 else fern,-11.5-k*1.5,55,
                 [(22+o,-2),(27+o,3),(30+o,17-k*5),(29+o,21-k*5),(24+o,12-k*4)],s,1.53)
            ray(pale,(-10.6-k*1.5,s*(24+o),57),(-10.6-k*1.5,s*(29+o),72-k*5),.69)
    # Scalloped headpiece with a glass-lined central bud.
    skin(pine,[(1,0,73,20,22),(0,0,85,23,24),(-3,0,92,21,21),(-5,0,98,14,14)],18)
    skin(leaf,[(0,0,84,22,24),(-1,0,92,23,24),(-3,0,99,17,18),(-5,0,102,8,9)],18)
    for s in sides:
        slab(fern,16.3,90,[(2,1),(6,9),(19,8),(26,4),(22,-5),(15,-1)],s,7)
        slab(plum,20,90,[(4,0),(11,6),(22,4),(14,0)],s,1.4)
        slab(leaf,20.8,90,[(8,2),(13,5),(20,4),(14,2)],s,1)
        # Overlapping flexible jaw flanges, point-down.
        slab(pine,17.2,70,[(5,6),(20,11),(23,1),(17,-9),(10,-15)],s,8)
        slab(leaf,21.9,70,[(9,5),(21,9),(20,0),(13,-10),(9,-11)],s,2.7)
        slab(pale,23.6,70,[(14,3),(20,5),(18,1),(13,-5)],s,1.2)
        slab(cassis,24.6,70,[(8,4),(15,7),(13,2),(7,-9)],s,1.14)
    canopy(black,[(22.5,15,65,10),(24.9,20,76,3.3),(23,22,84,2.2),(21,22,87,1.9)])
    canopy(plum,[(23.9,16,70,7),(26.2,19,75,5),(24.91,21,84,1.1)])
    for s in sides:
        slab(bronze,25,81,[(2,1),(8,5),(17,3),(19,-.5),(12,-4),(6,-5)],s,4.11)
        slab(black,27.43,81,[(3,1),(8,4),(17,2.6),(17,-.35),(12,-3),(6,-4)],s,1.7)
        for i in range(3):
            yy=(6.9+i*3.65)*s
            tube(saffron if i==0 else iris,28.66,yy,80+i*.65,1.3,1.94-.22*i,'x',6)
            tube(ceramic,29.52,yy,80+i*.65,.7,1.02-.14*i,'x',6)
        slab(leaf,24.33,87,[(1,2),(11,5),(23,1),(9,1),(3,-3)],s,4)
        # Twin segmented collar hoses.
        path=[(10,s*18,43),(14,s*20,47),(21,s*16,54),(23,s*9,61)]
        for k in range(3):
            a=Vector(path[k]);b=Vector(path[k+1])
            ray(plum,a,b,2.8)
            for i in range(3):
                ray(bronze if k==0 else gun,a.lerp(b,i/3),a.lerp(b,i/3+.16),3.07)
    for x,r,c in [(22,10,plum),(24,8.9,bronze),(26,7.75,gun),(27,6.78,pine)]:
        tube(c,x,0,63,3.5,r,'x',6)
    for j in range(-2,3):
        for k in range(-2,3):
            u=j*2.45
            v=(k+(j%2)*.5)*2.64
            if u*u+v*v<26:tube(black,29,u,63+v,1,1.24,'x',6)
    tube(bronze,22,0,90,6,7,'x',6)
    tube(plum,25,0,90,2,5.9,'x',6)
    badge(True,26,0,90,4.77)
    # Triangular cyan locator on the organic side of each pack.
    for s in sides:
        tube(plum,15.21,s*35,39,6.55,5.51,'x',6)
        tube(pine,18.94,s*35,39,2.63,4.58,'x',6)
        tube(pale,20.59,s*35,39,1.52,3.34,'x',6)
        tube(leaf,21.5,s*35,39,1.15,1.29,'x',6)
    # Offset transmitter, linked to the drone's petal motif.
    ray(gun,(-6,-21,77),(-6,-33,94),1.7)
    tube(bronze,-6,-33,94,5,4.45,'x',6)
    tube(ink,-3,-33,94,2.5,3.69,'x',6)
    tube(saffron,-1.5,-33,94,1.89,2.31,'x',6)

ids=['Tern','Briar']
for name,fn,y in zip(ids,(tern,briar),(-59,59)):
    group(name,(0,y,0))
    fn()
    count=0
    for mesh in kit.col.objects:
        if mesh.type!='MESH':continue
        mesh.data.calc_loop_triangles()
        count+=len(mesh.data.loop_triangles)
    print(name,len(kit.col.objects),'pieces',count,'triangles')
    assert count>4300
frame('HighlinePilots',(0,0,51),(845,-180,145),247,(1696,944))
for i,name in enumerate(ids):
    for other in ids:
        bpy.data.collections[other].hide_render=name!=other
    y=(-59,59)[i]
    cam=scene.camera
    cam.location=(591,y-195,143)
    cam.rotation_euler=(Vector((0,y,52))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.ortho_scale=125
    scene.render.resolution_x=1008
    scene.render.resolution_y=1152
    scene.render.filepath=str(portraits/(name+'.png'))
    bpy.ops.render.render(write_still=True)

