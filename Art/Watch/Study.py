"""Actual Watchs kit, drawn on the C++ exported geometry. CPU only. No game captures."""
import bpy,os,csv,math
from pathlib import Path
from mathutils import Vector,Euler,Matrix
root=Path(__file__).resolve().parents[2]
scene=bpy.context.scene
scene.render.engine='CYCLES';scene.cycles.device='CPU'
scene.cycles.samples=int(os.environ.get("SAMPLES",6));scene.cycles.max_bounces=2
scene.render.threads_mode='FIXED';scene.render.threads=1
scene.cycles.use_denoising=bool(os.getenv("CLEAN"))
scene.render.image_settings.file_format='PNG';scene.render.resolution_percentage=100
scene.render.resolution_x=704;scene.render.resolution_y=396
cut=int(os.getenv('CUT','0'))
dst=cut
line=('mill','jade','brass')[dst]
kit='watch_'+line+'_'
objs={}
for o in list(scene.objects):
    if o.name.startswith(kit):objs[o.name[len(kit):]]=o.data
    bpy.data.objects.remove(o,do_unlink=True)
def color(s):
    return tuple((int(s[i:i+2],16)/255)**2.2 for i in (0,2,4))+(1.,)
for label,shade in [('FF355C',('ffbc68','ffb44f','ffe264')[dst]),('FFF0FF',('ffeac1','75ffcb','fe8543')[dst])]:
    m=bpy.data.materials['Enamel '+label]
    n=m.node_tree.nodes['Principled BSDF']
    n.inputs['Emission Color'].default_value=n.inputs['Base Color'].default_value=color(shade)
    n.inputs['Emission Strength'].default_value=3.
tones=[]
for k,s in enumerate(('122239 1d2e42 677475 8b938c 87877f d27926 2b535c 66412b 28906e 72ad4f 64eafa ffc048 bbeaff accdef 445e62 78ddf8',
'111c2f 192d34 344f52 435a5d 4a5662 988046 2b3044 6b3e4f 28906e 72ad4f ffa44e ffc048 bbeaff accdef 445e62 78ddf8',
'1b213b 28283c 594f4d 5b5b63 7d4d3e e6913a 2b3041 553435 28906e 72ad4f 4beaff ff3883 bbeaff accdef 445e62 78ddf8')[dst].split()):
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
    return o
for circle in (True,False):
    if circle:bpy.ops.mesh.primitive_cylinder_add(vertices=28,radius=.5,depth=1.)
    else:bpy.ops.mesh.primitive_cube_add(size=1.)
    o=bpy.context.object
    for i,m in enumerate(tones):
        x=o.data.copy();x.materials.append(m)
        objs[circle,i]=x
    bpy.data.objects.remove(o,do_unlink=True)
def stone(i,loc,scale,angles=(0,0,0),circle=False):
    o=bpy.data.objects.new('tile',objs[circle,i]);scene.collection.objects.link(o)
    o.location=loc;o.scale=scale
    a,b,c=angles
    o.rotation_euler=Euler(tuple(math.radians(v)for v in (-c,-a,b)))
    return o
scene.world=bpy.data.worlds.new('Sky');scene.world.use_nodes=True
bg=scene.world.node_tree.nodes['Background']
def face(o,p):o.rotation_euler=(Vector(p)-o.location).to_track_quat('-Z','Y').to_euler()
def light(p,rgb,e,d,kind='POINT',aim=None):
    L=bpy.data.lights.new('Practical',kind);L.color=rgb;L.energy=e
    if kind=='POINT':L.shadow_soft_size=d
    if kind=='AREA':L.shape='DISK';L.size=d
    obj=bpy.data.objects.new('Practical',L);scene.collection.objects.link(obj);obj.location=p
    if aim:face(obj,aim)
    return obj
gold=(1,.49,.21);blue=(.23,.75,1);rose=(1,.12,.21)
sky=(.37,.71,.95),(.42,.71,.62),(.94,.46,.26)
bg.inputs[0].default_value=(*sky[dst],1.)
bg.inputs[1].default_value=[1.02,1.32,.9][dst]
shade=(1.,.86,.67),(.51,.92,.91),(1.,.74,.49)
sun=light([(-3900,-6700,7850),(-1700,1400,7100),(-6300,-2700,5200)][dst],shade[dst],[6.1,4.65,6.1][dst],1,'SUN',(0,0,0));sun.data.angle=.14
bpy.ops.object.camera_add(location=(0,0,1200))
cam=bpy.context.object;scene.camera=cam
scene.cycles.denoiser="OPENIMAGEDENOISE"
cam.data.clip_start=5;cam.data.clip_end=76000.
scene.view_settings.look='AgX - Medium High Contrast'
def render(out,eye,target,lens=31):
    cam.location=eye
    face(cam,target)
    cam.data.lens=lens
    scene.render.filepath=str(out)
    bpy.ops.render.render(write_still=True)
def bulb(p,rgb,e,reach):
    return light(p,rgb,e,reach)
def volume(k,loc,extent):
    return stone(k,loc,extent)
def setup():
    lights=[]
    for row in csv.reader((root/'Art/Watch/Samples'/('Site'+str(cut)+'.csv')).open()):
        if not row:continue
        x,y,z,w,d,h,a,b,c=map(float,row[1:])
        if row[0].isnumeric():
            key=int(row[0])
            if key&67108864:continue
            stone(key&15,(x,y,z),(w,d,h),(a,b,c),bool(key&32))
        elif row[0]=='light':lights.append((x,y,z))
        elif row[0] in objs:place(row[0],(x,y,z),(a,b,c),(w,d,h))
    # Unshadowed fill and rim approximation, inverse to the key.
    light((2140,3900,3134),[(.24,.55,.85),(.28,.65,.69),(.26,.39,.71)][dst],[1.3,1.8,1.04][dst],1,'SUN',(0,0,0)).data.use_shadow=False
    if dst==1:
        bulb((0,5143,327),gold,3.5e7,261)
        light((100,0,4118),(.77,.94,.88),4.e8,3710,'AREA',(0,0,0))
    for i,p in enumerate(lights):bulb(p,[gold,blue,rose][dst] if i%2==1 else [blue,gold,blue][dst],2.5e7,180)
if os.getenv('BOARD'):exec((root/'Art/Watch/Card.py').read_text('utf8'))
else:
    setup()
    import re
    data=(root/'Source/Flux/WatchViews.cpp').read_text()
    marks=re.findall(r'\{TEXT\("(Watch\w+)"\),\{([^}]+)\},\{([^}]+)\}\}',data)
    assert len(marks)==18
    scene.render.resolution_x=576;scene.render.resolution_y=324
    for n,(name,eye,target) in enumerate(marks[6*dst:6*(dst+1)]):
        if os.getenv('VIEW') and n not in [int(q)for q in os.getenv('VIEW').split(',')]:continue
        render(root/'Art/Watch/Samples'/(name+str(cut)+'.png'),tuple(map(float,eye.split(','))),tuple(map(float,target.split(','))),21)

