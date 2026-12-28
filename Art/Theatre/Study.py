"""Actual theatre kit, drawn on the C++ exported geometry. CPU only. No game captures."""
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
    objs[o.name[6:]]=o.data
    bpy.data.objects.remove(o,do_unlink=True)
def color(s):
    return tuple((int(s[i:i+2],16)/255)**2.2 for i in (0,2,4))+(1.,)
for label,shade in [('FF355C','ffe291'),('FFF0FF','fff0c0')]:
    m=bpy.data.materials['Enamel '+label]
    n=m.node_tree.nodes['Principled BSDF']
    n.inputs['Emission Color'].default_value=n.inputs['Base Color'].default_value=color(shade)
    n.inputs['Emission Strength'].default_value=3.
tones=[]
for k,s in enumerate('122239 1d2e42 586971 9d9281 347a81 d39b49 274553 58313b 28906e 72ad4f 64eafa ffc048 bbeaff accdef 445e62 78ddf8'.split()):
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
gates=0;lamps=[]
for row in csv.reader((root/'Art/Theatre/Samples'/('Site'+os.getenv('CUT','0')+'.csv')).open()):
    if not row:continue
    x,y,z,w,d,h,a,b,c=map(float,row[1:])
    if row[0] in ('course','cp','spawn','exit','boss','reward'):continue
    if row[0].isnumeric():
        key=int(row[0])
        if key & 67108864:continue
        shape=(bool(key&32),key&15)
        o=bpy.data.objects.new('masonry',objs[shape]);scene.collection.objects.link(o)
        o.location=(x,y,z);o.scale=(w,d,h)
        o.rotation_euler=Euler(tuple(math.radians(v) for v in (-c,-a,b)))
    elif row[0]=='gate':
        r=(0,[0,90,180][gates],0)
        place('door',(x,y,z),r);place('lock',(x,y,z+307),r);gates+=1
    elif row[0]=='prelude':place('badge',(x,y,z+6),size=(.84,.84,1))
    elif row[0]=='goal':place('badge',(x,y,z+8))
    elif row[0]=='secret':place('irispoint',(x,y,z+112))
    elif row[0]=='light':lamps.append((x,y,z))
    elif row[0]=='reefline':place('surf',(x,y,z),(a,b,c),(w,d,h))
    else:place(row[0],(x,y,z),(a,b,c),(w,d,h))
place('basket',(4990,5160,1940))
place('lunette',(-8670,5120,2580),(0,0,0),(1.2,1.28,1.28))
place('vellum',(-8710,5120,1730),(0,0,0),(1.32,1.92,1.92))
place('mandala',(-5120,5120,3190))
place('crown',(-5120,5120,3710))
place('clapper',(-5120,5120,3190))
place('goblet',(-8270,5120,1029))
DARK=bool(os.getenv('DARK'))
if DARK:
    lightblue=bpy.data.materials['Enamel FF355C'].copy()
    m=lightblue.node_tree.nodes['Principled BSDF']
    m.inputs['Emission Color'].default_value=m.inputs['Base Color'].default_value=(.023,.077,.135,1.)
    m.inputs['Emission Strength'].default_value=1.
    for tag in ['lunette','vellum','mandala','clapper','crown','goblet']:
        for i,k in enumerate(objs[tag].materials):
            if k.name=='Enamel FF355C' or tag in ('clapper','crown') and k.name=='Enamel FFF0FF':objs[tag].materials[i]=lightblue
scene.world=bpy.data.worlds.new('Nacre grotto');scene.world.use_nodes=True
bg=scene.world.node_tree.nodes['Background'];bg.inputs[0].default_value=(.29,.48,.73,1);bg.inputs[1].default_value=1.48
def face(o,p):o.rotation_euler=(Vector(p)-o.location).to_track_quat('-Z','Y').to_euler()
def light(p,rgb,e,d,kind='POINT',aim=None):
    L=bpy.data.lights.new('Practical',kind);L.color=rgb;L.energy=e
    if kind=='POINT':L.shadow_soft_size=d
    if kind=='AREA':L.shape='DISK';L.size=d
    obj=bpy.data.objects.new('Practical',L);scene.collection.objects.link(obj);obj.location=p
    if aim:face(obj,aim)
    return obj
gold=(1,.49,.21);blue=(.23,.75,1);rose=(1,.12,.21)
for i,t in enumerate(lamps):light(t,gold if i%3 else blue,1.8e7,178.)
for p,d,e,t in [
    ((-9740,-5300,930),1300,3.8e7,gold),((-5020,-6140,1260),1911,1.19e8,blue),
    ((-5350,-1980,1280),1220,7e7,rose),((-4390,-7900,773),1440,3.1e7,gold),
    ((2900,-5470,1250),1920,5.6e7,gold),((6950,-6080,1180),1510,8.1e7,blue),
    ((3250,3790,2110),2100,1.91e8,blue),((7860,7450,2420),1500,1.5e8,gold),
    ((-4800,5290,2940),2140,2.6e8,gold),((-7220,6830,1950),1450,1.2e8,rose),
    ((-7010,2860,2430),1690,3.1e8,blue),((-2140,4600,2010),1450,1.7e8,blue)]:
    if not DARK or p[0]>-7000:light(p,t,e,d*.4)
light((-5200,8670,1470),blue,1.2e8,1150,'AREA',(-5210,5140,2900))
if not DARK:light((-7380,5310,2190),gold,4.1e7,1340,'AREA',(-9200,5330,2100))
sun=light((-12400,-9900,6100),(1,.76,.48),4.9,1,'SUN',(-4500,-5200,0));sun.data.angle=.12
bpy.ops.object.camera_add()
cam=bpy.context.object;scene.camera=cam
scene.render.image_settings.color_depth='8'
scene.render.image_settings.color_mode='RGBA'
scene.cycles.denoiser="OPENIMAGEDENOISE"
cam.data.clip_start=5;cam.data.clip_end=76000.
scene.view_settings.look='AgX - Medium High Contrast'
frames=[
    ((-9600,-5200,161),(-7630,-5110,522),20),
    ((-8640,-6310,173),(-6640,-5030,495),18),
    ((-9230,-8080,192),(-9000,-10190,530),18),
    ((-7100,-5310,198),(-2700,-4830,717),23),
    ((-3940,-5450,178),(-2560,-5120,412),23),
    ((980,-5300,694),(3660,-4720,842),18),
    ((3080,-5290,689),(2050,-4560,810),21),
    ((5490,615,1208),(4830,5160,1551),20),
    ((3990,4580,1208),(1820,3340,785),16),
    ((3700,6690,180),(2130,7110,192),21),
    ((-958,5120,1192),(-5650,5120,2090),23),
    ((-2850,3760,1200),(-7500,5510,2180),22),
    ((-5420,7110,1260),(-8020,4470,2391),18),
    ((-7520,4810,1280),(-3700,5520,2550),19),
    ((-7520,2310,1290),(-7780,6900,2380),21),
    ((7150,8300,1270),(4100,4560,1790),20),
    ((1070,-4430,690),(2500,-3900,790),15),
    ((4230,-4350,717),(4340,-8090,870),17),
    ((-9300,-7680,196),(-11780,-9150,560),18)]
if os.getenv('BOARD'):exec((root/'Art/Theatre/Card.py').read_text('utf8'))
for i,(pos,focus,lens) in enumerate(frames):
    if os.getenv('PICK') and str(i) not in os.environ['PICK'].split(','):continue
    scene.render.filepath=str(root/'Art/Theatre/Samples'/('House%d.png'%i))
    cam.location=pos;cam.data.lens=lens;face(cam,focus)
    bpy.ops.render.render(write_still=True)

