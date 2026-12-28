"""Operator gear and first-person badges. Render cosmetic profiles using Blender."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from expansion import *
from mathutils import Matrix
names=['vega','moss','lux']
palettes=[(gold,ash,orange),(jade,white,moss),(amethyst,ink,violet)]

def sign(idx,x,y,z,r,front=1):
    bright,base,color=palettes[idx]
    if idx==0:
        for s in sides:
            shield(gold,x,y,z,[(u*s*r,v*r) for u,v in [(0,-.75),(.98,.48),(.2,.28),(0,.02)]],.14*r)
            shield(orange,x,y,z,[(u*s*r,v*r) for u,v in [(.14,-.8),(.82,.02),(.82,-.28),(.28,-.88)]],.14*r)
    if idx==1:
        box(jade,x,y,z,.16*r,.54*r,1.64*r)
        box(jade,x,y,z,.17*r,1.64*r,.54*r)
    if idx==2:
        shield(amethyst,x,y,z,[(0,r),(-.65*r,0),(0,-r),(.65*r,0)],.13*r)
        shield(violet,x+front*r*.11,y,z,[(0,.59*r),(-.35*r,0),(0,-.59*r),(.35*r,0)],.13*r)

def badge(idx):
    bright,base,color=palettes[idx]
    group(names[idx],(0,0,0))
    # Inset on camera-facing side of rear receiver.
    box(ink,-6.54,-3.21,3.04,1.28,3.9,4.13,.31)
    tube(color,-7.32,-3.27,3.11,.6,2.11,'x',8)
    tube(black,-7.69,-3.27,3.11,.31,1.82,'x',8)
    sign(idx,-7.98,-3.27,3.11,1.62,-1)
    # Wrist patch oriented up. The right wrist pose is identical on all guns.
    before=set(kit.col.objects)
    tube(black,0,0,0,.84,3.12,'x',12)
    tube(color,.5,0,0,.34,2.96,'x',12)
    tube(ink,.77,0,0,.31,2.57,'x',12)
    sign(idx,1.12,0,0,2.28)
    m=Matrix.Translation((-11.29,6.99,-6.4)) @ Matrix.Rotation(-pi/2,4,'Y')
    bpy.context.view_layer.update()
    for o in set(kit.col.objects)-before:
        o.matrix_basis=m @ o.matrix_basis
    export()
    kit.col.hide_render=True
    kit.col.hide_viewport=True
for i in range(3):badge(i)
for i,name in enumerate(names):
    bright,base,color=palettes[i]
    group(name+'_bust',(0,104*(i-1),0))
    skin(base,[(0,0,0,18,24),(0,0,18,24,31),(-2,0,34,20,38),(-4,0,46,14,17)],12)
    tube(black,0,0,49,16,14,'z')
    tube(gray,0,0,47,2,15,'z')
    tube(color,0,0,50,2,15,'z')
    for s in sides:
        box(ink,0,s*33,29,26,22,21,5)
        solid(color,(0,s*33,34),(30,23,17),4,(-s*24,0,0))
        solid(base,(2,s*34,29),(30,24,13),4,(-s*24,0,0))
        segment(black,(4,s*20,45),(18,s*13,9),9)
        segment(color,(8,s*20,44),(21,s*13,10),6)
        for j in range(3):box(gray,21-j,s*(13+j),13+j*5,4,6,1.8,.35,-21)
        box(black,24,s*11,7,3,11,12,.8)
        for j in range(3): box(gun,26,s*11,3+j*3,1,8,1)
        tube(black,0,s*17,68,9,10,'y',10)
        tube(color,0,s*22,68,3,7,'y',10)
        tube(gray,0,s*24,68,2,4,'y',10)
    tube(ink,21,0,28,6,10,'x',10)
    tube(color,24,0,28,2,9,'x',10)
    tube(ink,25,0,28,1.6,8,'x',10)
    sign(i,27,0,28,7.6)
    skin(ink,[(4,0,52,11,10),(2,0,59,18,16),(0,0,77,18,19),(-3,0,88,14,15),(-4,0,90,9,10)],12)
    if i==0:
        # Ranger helmet, pitched brow and communications headset.
        skin(ash,[(0,0,72,20,20),(-2,0,84,21,21),(-5,0,92,17,16),(-5,0,95,8,9)])
        box(color,14,0,79,20,39,6,2,10)
        box(ink,18,0,68,8,39,16,3)
        box(gold,22,0,70,3,33,8,1)
        for s in sides:
            box(copper,24,s*13,70,1,5,7,.3)
            segment(steel,(18,s*15,65),(21,s*7,56),5)
        box(gun,22,0,59,7,16,12,2,12)
        for j in range(-2,3):box(black,26,j*2.5,59,1,1.35,8)
        beam(ink,(-8,-19,66),(-17,-24,102),2)
        beam(orange,(-17,-24,102),(-18,-24,106),2)
        beam(ink,(0,-23,68),(20,-20,55),1.6)
        beam(ink,(20,-20,55),(29,-8,56),1.6)
        box(gray,29,-8,56,4,7,4,.8)
    elif i==1:
        # Rescue hard shell with a full mask and filter canisters.
        skin(white,[(0,0,70,22,19),(-2,0,88,20,20),(-2,0,94,14,14),(-2,0,95,10,9)])
        box(ink,17,0,71,10,38,15,4)
        box(teal,21,0,71,5,33,10,2)
        box(blue,24,0,70,1,25,2)
        box(white,20,0,58,10,21,14,3,12)
        box(moss,20,0,85,6,14,14,2)
        sign(i,24,0,85,7)
        for s in sides:
            front(21,12*s,58,6,moss)
            tube(moss,-14,22*s,40,28,6,'z')
            tube(jade,-14,22*s,48,8,7,'z')
            tube(steel,-14,22*s,55,5,5,'z')
    else:
        # Crystal crown over a tapered mask and raised mantle.
        for s in sides:
            beam(violet,(0,s*16,69),(-7,s*34,104),9,.5,5)
            beam(amethyst,(3,s*20,79),(-7,s*31,100),4,.5,4)
            beam(violet,(-1,s*29,35),(-14,s*44,63),9,.4,4)
            beam(amethyst,(7,s*31,37),(-6,s*42,58),3,.4,4)
            shield(violet,16,0,73,[(s*2,11),(s*16,18),(s*18,-6),(s*6,-21)],7)
            segment(amethyst,(21,s*2,67),(21,s*16,77),3)
        shield(ink,21,0,69,[(-6,9),(0,14),(6,9),(0,-18)],4)
        sign(i,24,0,82,12)
        diamond(24,0,60,5,amethyst)
        hoop(violet,-17,0,72,32,2,4,28)
frame('Operators',(0,0,51),(840,-139,150),322,(1800,756))
# Render individual portraits from a common angle.
for i,name in enumerate(names):
    for other in names:
        bpy.data.collections[other+'_bust'].hide_render=other!=name
    y=104*(i-1)
    cam=scene.camera
    cam.location=(575,y-221,141)
    cam.rotation_euler=(Vector((0,y,51))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.ortho_scale=117
    scene.render.resolution_x=672
    scene.render.resolution_y=768
    scene.render.filepath='//'+name.title()+'.png'
    bpy.ops.render.render(write_still=True)

