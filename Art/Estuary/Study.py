"""Actual farm kit, drawn on the C++ exported geometry. CPU only. No game captures."""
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
objs={}
for o in list(scene.objects):
    objs[o.name[8:]]=o.data
    bpy.data.objects.remove(o,do_unlink=True)
def color(s):
    return tuple((int(s[i:i+2],16)/255)**2.2 for i in (0,2,4))+(1.,)
for label,shade in [('FF355C','ffe291'),('FFF0FF','fff0c0')]:
    m=bpy.data.materials['Enamel '+label]
    n=m.node_tree.nodes['Principled BSDF']
    n.inputs['Emission Color'].default_value=n.inputs['Base Color'].default_value=color(shade)
    n.inputs['Emission Strength'].default_value=3.
tones=[]
for k,s in enumerate('122239 272940 55737c 7c9b86 f8dba9 e79842 285855 924b35 28906e 72ad4f 64eafa ffc048 bbeaff accdef 445e62 78ddf8'.split()):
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
for row in csv.reader((root/'Art/Estuary/Route'/'Site.csv').open()):
    if not row:continue
    x,y,z,w,d,h,a,b,c=map(float,row[1:])
    if row[0]=='route':continue
    if row[0].isnumeric():
        key=int(row[0])
        if key & 67108864:continue
        shape=(bool(key&32),key&15)
        o=bpy.data.objects.new('masonry',objs[shape]);scene.collection.objects.link(o)
        o.location=(x,y,z);o.scale=(w,d,h)
        o.rotation_euler=Euler(tuple(math.radians(v) for v in (-c,-a,b)))
    elif row[0] in ('arrival','spawn','elite'):pass
    elif row[0] in ('start','goal','secret','risk','departure','vista'):
        place('stamp',(x,y,z+4.))
        if row[0]=='secret':place('fruiting',(x,y,z+108))
        if row[0]=='risk':place('wheel',(x,y,z+109),(83.,0.,0.))
        if row[0]=='goal' and x==-6220:
            place('armature',(x,y,z+170))
            for j in range(4):
                a=j*math.pi/2
                place('finlet',(x+57*math.cos(a),y+57*math.sin(a),z+139),(-38,j*90,0))
    elif row[0]=='chest':
        if os.getenv('BOARD'):continue
        place('chest',(x,y,z+3));place('lid',(x-37,y,z+64))
    else:
        place(row[0],(x,y,z),(a,b,c),(w,d,h))
        if row[0]=='sign':
            for i in range(-1,2):
                d=math.radians(b)
                place('bulb',(x-47*i*math.sin(d),y+47*i*math.cos(d),z+133),(0,b,0))
        if row[0] in ('weir','hive','turbine'):
            place(dict(weir='ladle',hive='reel',turbine='vane')[row[0]],(x,y,z+470),(0,34.,0.))
place('packet',(6400,-4500,2100),(0,140,0))
place('sail',(6400,-4500,2351))
place('courier',(6230,3010,722))
scene.world=bpy.data.worlds.new('Maritime')
scene.world.color=(.24,.47,.65)
scene.world.use_nodes=True
bg=scene.world.node_tree.nodes['Background'];bg.inputs[0].default_value=(.43,.66,.84,1);bg.inputs[1].default_value=.93
def face(o,p):o.rotation_euler=(Vector(p)-o.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.light_add(type='SUN',location=(-6300,4300,7800))
sun=bpy.context.object;sun.data.energy=3.6;sun.data.angle=.09;sun.data.color=(1,.77,.47);face(sun,(0,0,0))
bpy.ops.object.camera_add()
cam=bpy.context.object;scene.camera=cam
scene.cycles.denoiser="OPENIMAGEDENOISE"
cam.data.clip_start=3;cam.data.clip_end=50000.
frames=[
    ((-11870,-10540,13800),(0,80,120),25),
    ((66,-217,167),(90,-6110,290),19),
    ((-230,-4790,195),(0,-8880,573),26),
    ((-740,-6740,275),(0,-8710,465),25),
    ((4270,-7620,158),(4311,-8500,123),21),
    ((2860,3550,726),(5740,6570,956),21),
    ((5400,5960,703),(5230,7399,987),26),
    ((-280,3640,731),(-5980,3450,1490),20),
    ((-4170,3771,1220),(-7020,6180,1570),23),
    ((-4320,5530,180),(-4500,2501,247),20),
    ((-5010,7850,1310),(-5110,9970,838),21),
    ((4190,-6090,1490),(6030,-4240,2130),30),
    ((-5540,2440,1192),(-6220,2950,1194),31),
    ((6380,2690,697),(6180,3650,787),22),
    ((1940,-7970,230),(2380,-8910,159),25),
    ((4800,5810,211),(5690,5510,123),21)]
def practical(P,C,E,size=70):
    L=bpy.data.lights.new('Practical','POINT');L.energy=E;L.color=C;L.shadow_soft_size=size
    obj=bpy.data.objects.new('Practical',L);scene.collection.objects.link(obj);obj.location=P
    return obj
for pt,col in zip([(4460,-8430,317),(5650,5670,320),(-6610,3280,412)],[(1,.55,.22),(.55,1,.68),(.31,.5,1)]):practical(pt,col,1100000)
if os.getenv('BOARD'):exec((root/'Art/Estuary/Board.py').read_text('utf-8'))
for i,(pos,focus,lens) in enumerate(frames):
    if os.getenv('PICK') and str(i) not in os.environ['PICK'].split(','):continue
    scene.render.filepath=str(root/'Art/Estuary/Route'/('Farm%d.png'%i))
    cam.location=pos;cam.data.lens=lens;face(cam,focus)
    bpy.ops.render.render(write_still=True)
