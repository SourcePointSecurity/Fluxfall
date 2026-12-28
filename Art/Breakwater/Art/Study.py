"""Actual tower kit, drawn on the C++ exported geometry. CPU only. No game captures."""
import bpy,os,csv,math
from pathlib import Path
from mathutils import Vector,Euler,Matrix
root=Path(__file__).resolve().parents[1]
scene=bpy.context.scene
scene.render.engine='CYCLES';scene.cycles.device='CPU'
scene.cycles.samples=int(os.environ.get("SAMPLES",6));scene.cycles.max_bounces=2
scene.render.threads_mode='FIXED';scene.render.threads=1
scene.cycles.use_denoising=False
scene.render.image_settings.file_format='PNG';scene.render.resolution_percentage=100
scene.render.resolution_x=704;scene.render.resolution_y=396
objs={}
for o in list(scene.objects):
    objs[o.name[7:]]=o.data
    bpy.data.objects.remove(o,do_unlink=True)
def color(s):
    return tuple((int(s[i:i+2],16)/255)**2.2 for i in (0,2,4))+(1.,)
for label,shade in [('FF355C','ffe291'),('FFF0FF','fff0c0')]:
    m=bpy.data.materials['Enamel '+label]
    n=m.node_tree.nodes['Principled BSDF']
    n.inputs['Emission Color'].default_value=n.inputs['Base Color'].default_value=color(shade)
    n.inputs['Emission Strength'].default_value=3.
tones=[]
for k,s in enumerate('122239 233449 617c8c c1bea6 f3e4c6 d28137 2a5c67 693729 28906e 72ad4f 64eafa ffc048 bbeaff accdef 445e62 78ddf8'.split()):
    m=bpy.data.materials.new('stone'+s);m.use_nodes=True
    p=m.node_tree.nodes['Principled BSDF']
    p.inputs['Base Color'].default_value=color(s);p.inputs['Roughness'].default_value=.62
    if k>9:p.inputs['Emission Color'].default_value=color(s);p.inputs['Emission Strength'].default_value=1.7
    tones.append(m)
def place(label,loc,angles=(0,0,0),size=(1,1,1)):
    o=bpy.data.objects.new(label,objs[label]);scene.collection.objects.link(o)
    o.location=loc;o.scale=size
    pitch,yaw,roll=angles
    o.rotation_euler=Euler(tuple(math.radians(v)for v in (-roll,-pitch,yaw)))
for circle in (True,False):
    if circle:bpy.ops.mesh.primitive_cylinder_add(vertices=28,radius=.5,depth=1.)
    else:bpy.ops.mesh.primitive_cube_add(size=1.)
    o=bpy.context.object
    for i,m in enumerate(tones):
        x=o.data.copy();x.materials.append(m)
        objs[circle,i]=x
    bpy.data.objects.remove(o,do_unlink=True)
for row in csv.reader((root/'Scratch'/'Site.csv').open()):
    if not row:continue
    x,y,z,w,d,h,a,b,c=map(float,row[1:])
    if row[0].isnumeric():
        key=int(row[0])
        if key & 67108864:continue
        shape=(bool(key&32),key&15)
        o=bpy.data.objects.new('masonry',objs[shape]);scene.collection.objects.link(o)
        o.location=(x,y,z);o.scale=(w,d,h)
        o.rotation_euler=Euler(tuple(math.radians(v) for v in (-c,-a,b)))
    else:place(row[0],(x,y,z),(a,b,c),(w,d,h))
place('gallery',(9910,0,1735));place('cap',(9910,0,2524));place('cog',(9910,0,2241))
place('fresnel',(9910,0,2524),(0,196,0))
place('wreck',(2120,3660,0));place('cloth',(2672,3660,484),(0,174,0))
for x,y,z in [(1430,0,0),(3968,0,512),(9090,0,1024),(2120,3660,0),(4608,-3072,512),(9250,1180,1024)]:
    place('key' if y==0 else 'locker',(x,y,z+5))
    if y>0:place('sextant',(x,y,z+97),(0,180,0),(.53,.53,.53))
scene.world=bpy.data.worlds.new('Maritime')
scene.world.color=(.24,.47,.65)
scene.world.use_nodes=True
bg=scene.world.node_tree.nodes['Background'];bg.inputs[0].default_value=(.43,.66,.84,1);bg.inputs[1].default_value=.93
def face(o,p):o.rotation_euler=(Vector(p)-o.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.light_add(type='SUN',location=(-6300,4300,7800))
sun=bpy.context.object;sun.data.energy=3.6;sun.data.angle=.09;sun.data.color=(1,.77,.47);face(sun,(0,0,0))
bpy.ops.object.camera_add()
cam=bpy.context.object;scene.camera=cam
cam.data.clip_start=3;cam.data.clip_end=50000.
frames=[
    ((-3240,5540,5540),(4730,0,620),28),
    ((70,0,162),(3200,0,492),22),
    ((620,2840,285),(2000,3650,270),23),
    ((1100,-2048,453),(4370,-1740,867),18),
    ((4820,1024,678),(8770,360,1550),21),
    ((8240,-860,2660),(9910,0,2570),28)]
for i,(pos,focus,lens) in enumerate(frames):
    scene.render.filepath=str(root/'Scratch'/('Harbour%d.png'%i))
    cam.location=pos;cam.data.lens=lens;face(cam,focus)
    bpy.ops.render.render(write_still=True)

