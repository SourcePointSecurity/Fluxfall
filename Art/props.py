"""Fluxfall environmental objects. One game mesh per prop, pivot at floor center."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from build import *
from math import cos, sin, pi
enamel=paint('Scarlet enamel','d72e33')
ice=paint('Polar blue','22adce')
violet=paint('Indigo','8145ea')
lilac=paint('Plasma','d1b9ff')
jade=paint('Rescue','39fa84')
pine=paint('Rescue shell','168365')

def stack(parts,n=20):
    for c,z1,z2,r in parts:
        tube(c,0,0,(z1+z2)/2,z2-z1,r,'z',n)
def polar(theta,r,y,z):
    a=radians(theta)
    return r*cos(a)-y*sin(a), r*sin(a)+y*cos(a),z
def plate(c,theta,r,y,z,depth,width,height,roll=0,bev=0,tilt=0):
    solid(c,polar(theta,r,y,z),(depth,width,height),bev,(roll,tilt,theta))
def band(c,z,r,thickness,depth,n=16):
    for j in range(n):
        plate(c,360*j/n,r,0,z,thickness,2*r*math.tan(pi/n)*1.01,depth)
def knob(x,y,z):
    for c,d,r,h in [(black,0,5,3),(gray,2,4,2),(steel,3,2.6,2)]:
        tube(c,x,y,z+d,h,r,'z',8)
def fuel():
    group('fuel',(0,-175,0))
    stack([(black,0,8,41),(gray,4,8,42),(enamel,6,98,36),(black,16,21,38),
           (red,19,21,38.2),(black,80,86,38),(red,80,82,38.2),
           (gun,95,102,40),(steel,97,99,41),(enamel,102,104,35)])
    # Protected valve and fill port.
    tube(black,0,0,108,8,5,'z',10)
    for a in range(0,360,60):
        plate(enamel,a,9,0,112,14,2.5,3)
    band(enamel,112,15,3,6)
    tube(steel,0,0,112,5,4,'z',6)
    knob(19,13,106)
    knob(-18,-14,106)
    for a in range(45,360,90):
        plate(black,a,36,0,51,6,8,90,bev=1)
        for z in (12,90):
            plate(gray,a,36,0,z,8,11,10,bev=1)
        for z in (31,36,41):
            plate(gold,a,39,0,z,1,7,2,roll=-15)
    for a in range(0,360,90):
        # High visibility hazard diamond with black exclamation mark.
        plate(black,a,35,0,52,3,25,25,roll=45,bev=.7)
        plate(gold,a,37,0,52,1.1,21,21,roll=45)
        plate(black,a,38,0,55,1.1,4.5,12)
        plate(black,a,38,0,45,1.1,4.5,4.5)
        plate(black,a,35,0,74,4,19,5,bev=.5)
        plate(red,a,37,0,74,1,14,2)
    export()

def frost():
    group('frost',(0,-63,0))
    stack([(black,0,10,41),(steel,5,9,42),(ice,9,20,36),(black,18,23,38),
           (ice,21,90,30),(blue,25,85,31),(gun,87,94,39),(ice,94,99,37),
           (white,99,104,32),(gray,104,111,20),(black,111,114,17),(blue,114,115,13)],16)
    for a in range(45,360,90):
        plate(white,a,33,0,56,10,11,94,bev=2)
        plate(navy,a,38,0,56,4,7,56,bev=.8)
        plate(blue,a,40.25,0,56,1,3,46)
        for z in (18,93):
            plate(gray,a,35,0,z,10,13,12,bev=1)
    for a in range(0,360,90):
        plate(ice,a,31,0,55,7,32,61,bev=2)
        plate(navy,a,34,0,55,4,32,33,bev=1)
        for j in range(3):
            plate(blue,a,36.5+j*.18,0,55,1,2.8,28,roll=60*j)
        for z in (31,77):
            for j in range(3):
                plate(white,a,34,0,z+j*2.5,3,21,1)
        plate(black,a,14,0,114.5,7,4,1)
    for z in (13,97): band(blue,z,37,1.5,2,16)
    export()

def cache():
    group('cache',(0,49,0))
    box(black,0,0,6,78,57,12,2)
    box(pine,0,0,23,75,55,36,4)
    box(gun,0,0,35,80,60,6,1)
    box(white,0,0,44,78,58,15,3)
    box(black,0,0,51,36,36,4,1)
    box(jade,0,0,54,26,8,1.9)
    box(jade,0,0,54,8,26,2)
    for a in range(0,360,90):
        radius=37 if a%180==0 else 27
        plate(black,a,radius,0,20,3,23,22,bev=.7)
        plate(jade,a,radius+2,0,20,1.3,6,17)
        plate(jade,a,radius+2,0,20,1.4,17,6)
        for s in (-1,1):
            plate(black,a,radius,16*s,20,4,4,24,bev=.6)
            plate(gray,a,radius,16*s,35,6,6,11,bev=.6)
            plate(steel,a,radius+2.3,16*s,37,1.4,4,5)
        plate(pine,a,radius,0,45,5,17,6,bev=.8)
        plate(jade,a,radius+2.5,0,45,1,13,2)
    for x in (-33,33):
        for y in (-23,23):
            box(black,x,y,25,13,13,49,2)
            box(gray,x,y,45,14,14,15,2)
            tube(steel,x,y,53,2,3.4,'z',6)
        for i in range(3):box(black,x*.74,-8+i*8,51,6,4,2,.4)
    export()

def reactor():
    group('reactor',(0,164,0))
    stack([(black,0,12,44.4),(gray,7,12,45),(violet,11,20,40),(lilac,19,23,38),
           (black,23,31,35),(gray,31,38,30),(violet,38,122,18),
           (lilac,40,121,19),(gray,121,128,29),(black,126,133,35),
           (violet,132,145,41),(lilac,137,140,42),(gray,145,150,30),
           (black,150,154,22),(violet,154,157,20),(lilac,157,160,15)],12)
    for j in range(6):
        z=45+j*14
        tube(violet,0,0,z,7,25,'z',12)
        tube(black,0,0,z,3,26,'z',12)
    for a in range(45,360,90):
        plate(gun,a,36,0,79,10,14,126,bev=2)
        plate(violet,a,40,0,80,6,11,92,bev=1)
        plate(lilac,a,43,0,80,1,4,74)
        for z in (23,136):
            plate(black,a,36,0,z,15,17,22,bev=2.5)
            plate(gray,a,43,0,z,2,10,12,bev=.4)
            plate(violet,a,44,0,z,1,7,8)
    for a in range(0,360,90):
        plate(black,a,27,0,79,7,28,29,roll=45,bev=2)
        plate(violet,a,31,0,79,2,24,24,roll=45)
        plate(lilac,a,33,-2,85,2,6,16,roll=-30)
        plate(lilac,a,33,0,79,2.2,14,4)
        plate(lilac,a,33,2,73,2,6,16,roll=-30)
        for j in range(4):
            plate(steel,a,39,-8+j*5,15,2,2,6,roll=-18)
    export()

fuel()
frost()
cache()
reactor()
camera=bpy.data.objects.new('Props',bpy.data.cameras.new('Props'))
scene.collection.objects.link(camera)
scene.camera=camera
camera.location=(720,-246,280)
camera.rotation_euler=(Vector((0,0,66))-camera.location).to_track_quat('-Z','Y').to_euler()
camera.data.type='ORTHO'
camera.data.ortho_scale=456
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
scene.render.resolution_x=1650
scene.render.resolution_y=870
scene.render.resolution_percentage=100
scene.render.filepath='//Props.png'
for area in bpy.context.screen.areas:
    if area.type=='VIEW_3D':
        space=area.spaces.active
        space.region_3d.view_perspective='CAMERA'
        space.overlay.show_overlays=False
        space.shading.color_type='MATERIAL'
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'Props.blend'))
bpy.ops.render.render(write_still=True)
