"""Seven enemy kits, pivoted and exported independently for the UE runtime."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
import build as kit
from build import *
from math import cos,sin,pi
purple=paint('Iris','a263fc')
crimson=paint('Crimson','c81841')
brass=paint('Brass','d79044')
iron=paint('Anodised','253043')
mint=paint('Jade','26b19f')
pearl=paint('Porcelain','fff5de')
scale=[1,.95,1.22,1,1,1.6,1.54]
names=['charger','ranged','tank','drone','assassin','titan','seraph']
colors=[orange,purple,gold,mint,crimson,brass,pearl]
sides=(-1,1)
def pin(c,a,b,r,tip=None,n=8):
    """Tapered structural pin or luminous wedge."""
    a,b=Vector(a),Vector(b)
    v=b-a
    obj=solid(c,(a+b)*.5,(2*r,2*r,v.length),0,sides=n)
    if tip is not None:
        for vert in obj.data.vertices:
            if vert.co.z>0:
                vert.co.x*=tip/r
                vert.co.y*=tip/r
    obj.rotation_euler=v.to_track_quat('Z','Y').to_euler()
    return obj
def ray(c,a,b,w,t=1):
    # Square section with a diamond point.
    return pin(c,a,b,w,t,4)
def ring(c,x,y,z,r,thick,depth,n=20,axis='x'):
    for j in range(n):
        a=2*pi*j/n
        if axis=='x':
            solid(c,(x,y+r*cos(a),z+r*sin(a)),(depth,thick,2*r*math.tan(pi/n)*1.03),0,(360*j/n,0,0))
        else:
            solid(c,(x+r*cos(a),y+r*sin(a),z),(thick,2*r*math.tan(pi/n)*1.03,depth),0,(0,0,360*j/n))
def lens(x,y,z,r,c):
    for step,(mat,radius) in enumerate([(gray,1.16),(black,1),(c,.74),(black,.45),(c,.32)]):
        tube(mat,x+step*r*.12,y,z,.4*r,r*radius,'x',12)
def part(tag):
    dx,dy,dz={'body':(0,0,85),'arm':(0,-36,138),'leg':(0,-17,85)}[tag]
    group(name+'_'+tag,(0,dy,dz))
def finish():
    export()
    # Use an instance of the left limb for its right counterpart.
    root=kit.root
    loc=root.location.copy()
    root.location=place+loc*k
    root.scale=(k,k,k)
    if loc.y:
        o=bpy.data.objects.new(kit.col.name+' other side',None)
        o.instance_type='COLLECTION'
        o.instance_collection=kit.col
        o.location=(0,-2*loc.y*k,0)
        scene.collection.objects.link(o)

def legs():
    part('leg')
    big=idx in [2,5]
    fast=idx in [0,4,6]
    width=27 if big else 15 if fast else 19
    knee=15 if fast else 5
    heel=-11 if fast else -4
    tube(black,0,0,0,width+1,10,'y',8)
    segment(iron,(0,0,-3),(knee,0,-38),width*.83,width*.78)
    segment(accent,(7,0,-6),(knee+8,0,-28),width*.66,width*.94)
    for s in sides:
        pin(steel,(-3,s*width*.4,-5),(knee-5,s*width*.4,-35),2.3)
        pin(black,(-3,s*width*.4,-5),(knee-7,s*width*.4,-24),3.1)
    tube(black,knee,0,-37,width+2,width*.55,'y',10)
    tube(gray,knee,0,-37,width+4,width*.34,'y',8)
    tube(glow,knee,0,-37,width+5,width*.14,'y',8)
    segment(iron,(knee,0,-38),(heel,0,-74),width*.82,width*.74)
    if fast:
        ray(accent,(knee+8,0,-34),(heel+4,0,-70),10)
        ray(steel,(knee+8,0,-39),(knee+16,0,-24),7,.6)
        segment(glow,(knee+13,0,-42),(heel+10,0,-62),2,4)
        for s in sides:
            pin(gray,(knee-10,s*6,-42),(heel-4,s*6,-73),2.2)
        tube(black,heel,0,-72,16,7,'y',8)
        for s in sides:
            segment(gun,(heel,0,-71),(9,s*5,-80),7)
            box(accent,11,s*5,-81,18,7,8,1.2)
        box(black,heel-1,0,-80,12,14,10,1)
        if idx==6: ray(brass,(-3,0,-56),(-34,0,-32),6,.3)
    else:
        box(accent,knee+9,0,-39,15,width+1,20,3,-5)
        box(black,knee+17,0,-39,2,width-5,6,.8)
        box(glow,knee+18,0,-39,1,width-10,2)
        box(gray,4,0,-58,22,width,25,3,13)
        for j in range(3):
            box(black,15-j,0,-51-j*5,6,width-4,3.4,0,13)
        tube(black,heel,0,-72,width+2,8,'y',8)
        box(iron,3,0,-79,39,width+5,12,2)
        box(accent,14,0,-76,19,width+4,9,2,10)
        if big:
            for s in sides:
                box(gray,22,s*8,-81,11,13,8,1.5)
                pin(black,(-7,11*s,-40),(-15,11*s,-70),5)
                pin(steel,(-8,11*s,-45),(-12,11*s,-60),5.2)
    finish()

def chassis():
    box(iron,0,0,1,28,39,18,4)
    tube(gray,0,0,17,37,11,'z')
    for j in range(3):
        tube(black,0,0,10+j*7,4,14,'z')
        box(iron,12,0,11+j*7,10,19+j*4,6,1,10)
        box(accent,17,0,11+j*7,2,9,3)
    for s in sides:
        pin(gray,(0,s*14,2),(-4,s*20,42),4)
        pin(iron,(0,s*14,2),(-3,s*17,18),5)
        tube(black,0,s*27,53,20,10,'y',8)
        segment(gray,(-5,s*8,25),(0,s*28,57),11)
    tube(black,0,0,66,19,9,'z')
    box(iron,-1,0,45,34,43,37,7)
def charger():
    # Ram mask, booster pack and short forward horns.
    for s in sides:
        solid(orange,(11,s*16,47),(23,27,36),5,(s*-26,8,0))
        segment(black,(22,s*8,36),(22,s*23,55),6,8)
        segment(red,(25,s*8,36),(25,s*23,55),2,3)
        pin(black,(-21,s*15,30),(-28,s*15,72),8)
        pin(orange,(-21,s*15,40),(-27,s*15,65),9)
        pin(gray,(-27,s*15,68),(-31,s*15,82),6,9)
        pin(red,(-31,s*15,82),(-32,s*15,83),7)
    lens(21,0,47,8,red)
    box(gun,9,0,75,35,34,28,6)
    box(orange,14,0,83,32,37,16,4,-8)
    box(black,26,0,76,12,35,13,3)
    for s in sides:
        segment(red,(32,s*2,75),(32,s*14,79),2.9)
        pin(iron,(10,s*16,78),(17,s*28,80),8,6)
        ray(steel,(17,s*28,80),(46,s*35,94),7,.6)
        box(orange,26,s*9,67,13,8,16,2,12)
    box(black,31,0,66,8,15,11,2)
    for j in range(-2,3): box(gray,35,j*3,66,2,1.4,9)
    ray(steel,(23,0,86),(42,0,96),8,.4)
def ranged():
    # Forward optical gimbal, paired range finders and swept telemetry fins.
    box(purple,6,0,49,35,48,29,5)
    for s in sides:
        segment(gun,(14,s*6,30),(19,s*21,57),8)
        for i in range(3):box(black,23,s*16,41+i*5,5,11,3,0,-14)
        segment(iron,(-14,s*16,38),(-22,s*22,83),9)
        ray(purple,(-22,s*22,78),(-39,s*32,111),9)
        pin(blue,(-21,s*22,75),(-30,s*26,96),1.4)
    lens(25,0,50,9,blue)
    box(iron,0,0,79,22,28,22,3)
    tube(black,11,0,81,34,14)
    tube(purple,9,0,81,15,16)
    lens(27,0,81,12,blue)
    for s in sides:
        tube(gray,7,16*s,81,17,5)
        tube(blue,16,16*s,81,2,3)
    pin(gray,(-8,0,87),(-13,0,111),1.6)
    pin(blue,(-13,0,109),(-14,0,114),2)
def tank():
    box(gun,-7,0,47,48,62,52,7)
    box(gold,11,0,44,37,59,42,6,-10)
    box(iron,29,0,45,9,45,25,3,-10)
    for i in range(4):box(gray,33+i,0,37+i*5,6,37,2)
    for s in sides:
        box(iron,-21,23*s,77,30,22,28,3,-8)
        for j in range(3):
            tube(black,-6,23*s,69+j*8,7,4.6)
            tube(red,-2,23*s,69+j*8,2,2.6)
        box(gold,-29,23*s,94,23,24,6,2)
        box(black,31,24*s,54,9,8,13,2)
        box(red,36,24*s,55,1,5,8)
    box(black,5,0,79,42,38,28,6)
    box(gold,5,0,90,45,41,13,4)
    box(red,26,0,82,3,31,6,1)
    box(iron,24,0,70,15,40,16,3)
    for i in range(-2,3):box(gray,32,i*6,71,3,3,10,1)
def assassin():
    # Split cowl and crossed scabbards.
    box(crimson,7,0,51,35,49,24,5)
    for s in sides:
        segment(black,(23,s*2,38),(23,s*23,58),7)
        segment(red,(26,s*2,38),(26,s*23,58),2)
        ray(crimson,(14,s*19,55),(-10,s*31,77),13)
        segment(iron,(-17,-s*18,18),(-18,s*28,84),7)
        segment(gray,(-18,s*28,84),(-19,s*44,106),5)
        segment(crimson,(-18,s*34,92),(-19,s*36,95),6)
        segment(gray,(-18,s*19,86),(-18,s*33,76),3)
        ray(crimson,(-4,s*14,7),(-32,s*27,-33),12,.7)
    box(black,5,0,79,27,28,30,6)
    for s in sides:
        ray(crimson,(4,s*9,86),(-13,s*19,111),9,.8)
        segment(red,(19,s*1,79),(19,s*11,84),2.6)
        ray(gray,(17,s*10,75),(21,s*2,62),5,.6)
    box(red,19,0,73,1,2,14)
    ray(crimson,(10,0,92),(27,0,83),7,.6)
def titan():
    # Siege foundry: a raging furnace between two banks of exhaust towers.
    box(iron,-7,0,42,52,68,53,8)
    box(brass,9,0,43,40,63,49,6)
    for s in sides:
        for j in range(3):
            y=s*(20+j*10)
            h=113-j*13
            pin(black,(-21,y,35),(-29,y,h),6.6)
            pin(brass,(-24,y,60),(-29,y,h-6),7.4)
            tube(iron,-29,y,h,8,8,'z')
            tube(red,-29,y,h+4,2,6,'z')
            tube(gold,-29,y,h+5,2,4,'z')
        segment(black,(26,14*s,27),(26,32*s,63),12)
        segment(brass,(32,15*s,26),(32,33*s,64),10)
        for j in range(3):box(red,38,(20+j*4)*s,34+j*8,4,7,3)
        ray(brass,(0,s*21,3),(12,s*31,-24),14)
    tube(black,29,0,46,11,21,'x',16)
    tube(red,35,0,46,3,17,'x',16)
    tube(gold,37,0,46,3,13,'x',16)
    for i in range(-2,3):box(black,39,i*6,46,4,2.8,34)
    box(black,8,0,82,37,43,31,6)
    box(brass,8,0,95,36,39,11,3)
    for s in sides:
        segment(red,(27,2*s,81),(27,17*s,88),4)
        box(brass,28,s*15,76,10,9,11,2)
        tube(gray,5,21*s,85,10,10,'y')
        pin(brass,(5,22*s,85),(23,43*s,101),10,6)
        pin(steel,(23,43*s,101),(40,45*s,126),6,.6)
        for j in range(3):
            ray(steel,(29,s*(5+j*4),71),(31,s*(5+j*4),62-j*2),3.2,.5)
    ray(brass,(28,0,96),(33,0,73),8,.6)
def seraph():
    # Halo, split porcelain mask and six tapered wings on articulated struts.
    ring(brass,-16,0,93,35,5,6,32)
    ring(blue,-12,0,93,35,1.5,1,32)
    for j in range(-4,5):
        a=j*pi/9
        ray(brass,(-16,35*sin(a),93+35*cos(a)),(-16,49*sin(a),93+49*cos(a)),4,.4)
    for s in sides:
        segment(brass,(21,0,26),(21,25*s,59),9)
        segment(pearl,(23,4*s,37),(12,s*27,66),13)
        ray(pearl,(11,16*s,54),(-2,s*47,81),16)
        ray(pearl,(5,12*s,6),(-14,s*32,-36),14)
        ray(brass,(11,15*s,6),(1,s*29,-21),7)
        pin(iron,(-16,10*s,42),(-35,47*s,60),9)
        for j in range(3):
            end=Vector((-62+j*6,s*(92+16*j),135-j*38))
            start=Vector((-35,41*s,59-j*6))
            segment(brass,start,start.lerp(end,.67),8)
            ray(pearl,start.lerp(end,.29),end,15,.35)
            ray(blue,start.lerp(end,.38)+Vector((9,0,-3)),end+Vector((0,0,-3)),4,.4)
            for q in range(3):
                p=start.lerp(end,.38+q*.15)
                ray(brass,p,p+Vector((-8,13*s,-23+q*4)),6,.6)
    lens(22,0,48,11,blue)
    box(iron,4,0,80,28,29,30,6)
    for s in sides:
        ray(pearl,(8,10*s,90),(18,6*s,64),10,2)
        segment(blue,(20,0,81),(19,14*s,86),2.7)
        ray(brass,(7,s*14,89),(-3,s*22,112),6,.3)
    ray(pearl,(11,0,95),(22,0,80),9,.6)
    box(blue,21,0,77,2,3,17)
def arms():
    part('arm')
    big=idx in [2,5]
    w=30 if big else 19
    tube(black,0,0,0,w,12,'y')
    tube(gray,0,0,0,w+2,8,'y')
    tube(glow,0,0,0,w+3,4,'y')
    box(accent,1,0,7,37 if big else 25,w+4,22 if big else 16,4)
    segment(iron,(0,0,-3),(-6,0,-32),w*.8,w*.71)
    segment(gray,(6,0,-9),(0,0,-27),w*.5,w*.82)
    tube(black,-6,0,-32,w+1,w*.46,'y')
    tube(accent,-6,0,-32,w+3,w*.28,'y')
    tube(gray,-6,0,-32,w+4,w*.15,'y')
    if idx in (0,4,5):
        segment(iron,(-6,0,-33),(20,0,-55),w*.84,w*.82)
        segment(accent,(0,0,-29),(24,0,-49),w*.71,w*.88)
        box(black,25,0,-55,w,w,w,4)
        if idx==0:
            for y in (-7,0,7):
                pin(gray,(26,y,-50),(40,y,-63),4,3)
                ray(steel,(40,y,-63),(32,y,-78),4,.45)
            box(orange,32,0,-52,9,23,10,2)
            for i in range(3):box(black,37,-7+i*7,-52,3,3,7)
        elif idx==4:
            segment(iron,(7,0,-68),(42,0,-36),5)
            segment(crimson,(37,0,-49),(23,0,-34),5)
            ray(steel,(34,0,-39),(86,0,9),8,.25)
            ray(red,(34,0,-46),(86,0,8),3,.25)
            ray(crimson,(-4,0,-27),(-27,0,-18),7,.5)
        else:
            box(iron,29,0,-54,42,39,46,6)
            box(brass,42,0,-54,25,43,51,4)
            box(black,54,0,-54,10,38,46,3)
            for y in (-13,0,13):
                for z in (-69,-54,-39):pin(gray,(56,y,z),(66,y,z),7,2,4)
            for s in sides:
                for i in range(3):box(red,31,s*22,-67+i*12,17,2,4)
            for x in (-10,3,16):ray(steel,(x,0,15),(x+6,0,36),6,.6)
    elif idx==2:
        box(gun,13,0,-29,46,28,30,4)
        tube(gold,29,0,-29,27,19)
        tube(iron,44,0,-29,10,18)
        for i in range(6):
            y=11*cos(i*pi/3)
            z=-29+11*sin(i*pi/3)
            tube(gray,53,y,z,26,5,'x',8)
            tube(black,66,y,z,4,5,'x',8)
            tube(red,68,y,z,1,3,'x',8)
        ring(black,59,0,-29,16,3,6,12)
        for i in range(3):box(black,19,0,4+i*5,4,23,3)
    elif idx==1:
        tube(black,17,0,-31,53,11)
        tube(purple,15,0,-31,27,13)
        tube(gun,44,0,-31,22,9)
        tube(blue,50,0,-31,17,5)
        for s in sides:
            box(gray,51,s*7,-31,30,6,13,2)
            box(blue,53,s*7,-24,19,2,1)
            box(black,17,s*12,-31,17,4,7,1)
            box(blue,18,s*14,-31,13,1,3)
        lens(27,0,-17,5,red)
    else:
        segment(pearl,(-8,0,-33),(24,0,-39),18)
        tube(iron,28,0,-38,21,13)
        lens(37,0,-38,11,blue)
        ring(brass,36,0,-38,17,3,5)
        for i in range(6):
            y=16*sin(i*pi/3)
            z=16*cos(i*pi/3)
            ray(pearl,(30,y,-38+z),(58,y*.82,-38+z*.82),6,.5)
    finish()
def drone():
    part('body')
    tube(iron,0,0,29,49,23,'x',8)
    tube(mint,8,0,29,22,26,'x',8)
    lens(24,0,29,17,red)
    for s in sides:
        segment(black,(0,10*s,30),(0,36*s,50),10)
        pin(gray,(-5,15*s,11),(-25,17*s,0),5)
        ray(mint,(-19,12*s,37),(-55,18*s,63),10)
        box(black,9,17*s,3,26,11,10,2)
        tube(gray,26,17*s,3,20,4)
        tube(red,37,17*s,3,3,3)
    box(black,0,0,0,25,21,16,4)
    box(mint,4,0,-6,19,19,8,2)
    finish()
    part('arm')
    ring(iron,0,0,0,29,5,8,24,'z')
    ring(mint,0,0,3,29,5.5,3,24,'z')
    tube(gun,0,0,0,15,7,'z')
    tube(blue,0,0,8,2,4,'z')
    for j in range(5):
        a=2*pi*j/5
        solid(black,(14*cos(a),14*sin(a),0),(22,6,2),.45,(18,0,72*j))
        solid(blue,(23*cos(a),23*sin(a),0),(4,6,2.1),.45,(18,0,72*j))
    finish()
    part('leg')
    pin(black,(0,0,0),(-26,0,-4),6)
    tube(iron,-25,0,-11,26,11,'z')
    tube(mint,-25,0,-8,9,12,'z')
    pin(gray,(-25,0,-21),(-25,0,-31),8,13)
    pin(blue,(-25,0,-31),(-25,0,-44),8,.5)
    finish()
# Place the lineup across the horizontal screen axis with a shallow three-quarter view.
for idx,name in enumerate(names):
    k=scale[idx]
    place=Vector((0,[-685,-523,-343,-150,32,270,610][idx],35 if idx==3 else 0))
    accent=colors[idx]
    glow=blue if idx in [1,3,6] else red
    if idx==3:
        drone()
    else:
        part('body')
        chassis()
        [charger,ranged,tank,None,assassin,titan,seraph][idx]()
        finish()
        arms()
        legs()
camera=bpy.data.objects.new('Lineup',bpy.data.cameras.new('Lineup'))
scene.collection.objects.link(camera)
scene.camera=camera
camera.location=(1600,-465,322)
camera.rotation_euler=(Vector((0,35,174))-camera.location).to_track_quat('-Z','Y').to_euler()
camera.data.type='ORTHO'
camera.data.clip_end=5000
camera.data.ortho_scale=1560
scene.render.engine='BLENDER_WORKBENCH'
scene.display.shading.light='STUDIO'
scene.display.shading.color_type='MATERIAL'
scene.display.shading.show_cavity=True
scene.display.shading.cavity_type='WORLD'
scene.display.shading.show_specular_highlight=True
scene.display.shading.background_type='WORLD'
scene.world=bpy.data.worlds.new('Studio')
scene.world.color=(.034,.047,.061)
scene.view_settings.view_transform='Standard'
scene.view_settings.exposure=.88
scene.render.resolution_x=2600
scene.render.resolution_y=840
scene.render.resolution_percentage=100
scene.render.filepath='//Bestiary.png'
for area in bpy.context.screen.areas:
    if area.type=='VIEW_3D':
        space=area.spaces.active
        space.clip_end=5000
        space.region_3d.view_perspective='CAMERA'
        space.overlay.show_overlays=False
        space.shading.color_type='MATERIAL'
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'Bestiary.blend'))
bpy.ops.render.render(write_still=True)


