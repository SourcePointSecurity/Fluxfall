"""Fluxfall • animated Canticle mesh gallery, Blender 5.
blender -b --factory-startup -t 2 --python-exit-code 1 -P Art/CanticleStudio.py
"""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here))
from math import radians,pi,sin,cos
import bpy
from mathutils import Vector
import CanticleArt as A

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
if hasattr(bpy.context.preferences.filepaths,'file_preview_type'):
    bpy.context.preferences.filepaths.file_preview_type='NONE'
scene=bpy.context.scene
scene.name='Canticles • eight school releases'
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
scene.render.fps=60
scene.frame_start=1
scene.frame_end=121
scene.render.engine='CYCLES'
scene.cycles.samples=16
scene.cycles.use_denoising=True
scene.render.resolution_x=1280
scene.render.resolution_y=720
scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG'
scene.view_settings.view_transform='AgX'
scene.view_settings.exposure=.24
scene.world=bpy.data.worlds.new('Nocturne')
scene.world.color=(.007,.017,.037)
if scene.world.node_tree:
    background=scene.world.node_tree.nodes.get('Background')
    if background:background.inputs['Color'].default_value=(.006,.017,.034,1)
def section(name):
    c=bpy.data.collections.new(name)
    scene.collection.children.link(c)
    return c
names=['Bellstorm','Iron Comet','Winter Crown','Starling','Twin Tide','Moon Mirror','Briar Choir','Noon Lance']
sets=[section(f'{i+1:02}    {name}') for i,name in enumerate(names)]
stage=section('09    Lighting')
inks={}
def material(title,color):
    if color in inks:return inks[color]
    m=bpy.data.materials.new(title+' • '+color)
    dye=tuple((v/255)**2.2 for v in bytes.fromhex(color))+(1.,)
    m.diffuse_color=dye
    if not m.use_nodes:m.use_nodes=True
    surface=m.node_tree.nodes.get('Principled BSDF')
    surface.inputs['Base Color'].default_value=dye
    surface.inputs['Roughness'].default_value=.31 if title!='pearl' else .23
    surface.inputs['Metallic'].default_value=.74 if title=='gold' else .18
    surface.inputs['Coat Weight'].default_value=.28
    if title=='spark':
        surface.inputs['Emission Color'].default_value=dye
        surface.inputs['Emission Strength'].default_value=3.9
    inks[color]=m
    return m

def mesh(name,parts):
    tag=name.split('_')[1]
    i=3 if tag=='wing' else list(A.DYES).index(tag)
    verts=[];faces=[];slots=[];ids=[]
    for title,pigment,v,f in parts:
        base=len(verts)
        verts.extend(v)
        faces.extend(tuple(n+base for n in row) for row in f)
        if pigment not in slots:slots.append(pigment)
        ids.extend([slots.index(pigment)]*len(f))
    data=bpy.data.meshes.new(name)
    data.from_pydata(verts,[],faces)
    assert not data.validate(verbose=True)
    for pig in slots:data.materials.append(material(pig,A.palette(name)[pig]))
    for p,k in zip(data.polygons,ids):p.material_index=k
    data.update()
    o=bpy.data.objects.new(name,data)
    sets[i].objects.link(o)
    o['runtime']='Content/Models/'+name+'.tri'
    o['school']=names[i]
    return o

kit={name:mesh(name,parts) for name,parts in A.build().items()}
def pose(o,n,at,angles,scale=1.):
    o.location=at
    o.rotation_euler=tuple(radians(v) for v in angles)
    o.scale=(scale,)*3
    for field in ('location','rotation_euler','scale'):
        o.keyframe_insert(data_path=field,frame=n)
def obj(tag):return kit['canticle_'+tag]
bird=obj('starling')
for wing in ('wing_l','wing_r'):obj(wing).parent=bird
for n in range(1,122,2):
    t=(n-1)/60
    wave=sin(t*pi)
    flap=30.*sin(14.5*t+.53*sin(5*t))+6.
    pose(obj('relay'),n,(0,-420,138+sin(t*9)*12),(0,-11,t*220),1.72)
    pose(obj('skyfall'),n,(0,-140,151+cos(t*2*pi)*39),(0,0,t*270),1.05)
    pose(obj('frost'),n,(0,140,43),(0,0,36+wave*15),.93+.085*wave)
    pose(bird,n,(0,420,132+wave*17),(sin(t*3.1)*7-16,26-5*sin(6*t),-34+wave*6),2.25)
    for side,tag in ((-1,'wing_l'),(1,'wing_r')):
        pose(obj(tag),n,(0,side*7,3),(side*flap,0,0))
    pose(obj('surge'),n,(0,-420,-122+sin(t*2*pi)*16),(wave*5,0,23),1.15)
    pose(obj('mirror'),n,(0,-140,-119),(wave*14,0,-25+wave*29),2.5)
    pose(obj('briar'),n,(0,140,-210),(0,0,18+wave*8),1.22+.06*cos(t*7))
    pose(obj('sun'),n,(0,420,-118),(t*174,0,-14+wave*9),1.14)
for n,text in [(1,'Release'),(9,'Noon Lance'),(20,'Starling first shot'),(41,'Iron Comet'),(60,'Winter Crown')]:
    scene.timeline_markers.new(text,frame=n)
def face(o,point=(0,0,0)):
    o.rotation_euler=(Vector(point)-o.location).to_track_quat('-Z','Y').to_euler()
def lamp(name,at,power,size,color):
    light=bpy.data.lights.new(name,'AREA')
    light.shape='DISK';light.size=size;light.energy=power;light.color=color
    o=bpy.data.objects.new(name,light)
    stage.objects.link(o);o.location=at;face(o)
lamp('Honey key',(510,-310,465),5100000,430,(1,.82,.68))
lamp('Blue fill',(316,519,20),3100000,690,(.57,.73,1.))
lamp('Grazing rim',(-340,0,427),7700000,580,(.63,.84,1.))
camera=bpy.data.cameras.new('Gallery')
camera.type='ORTHO';camera.ortho_scale=1170;camera.clip_end=5000
viewer=bpy.data.objects.new('Gallery',camera);stage.objects.link(viewer)
viewer.location=(1850,0,275);face(viewer)
scene.camera=viewer
scene.frame_set(16)
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type=='VIEW_3D':
            view=area.spaces.active
            view.clip_end=5000
            view.overlay.show_overlays=False
            view.shading.color_type='MATERIAL'
            view.region_3d.view_perspective='CAMERA'
bpy.ops.wm.save_as_mainfile(filepath=str(here/'Canticles.blend'),compress=True)
if '--preview' in sys.argv:
    scene.render.filepath=str(here.parent/'Saved'/'QACompanions13'/'Canticles.png')
    scene.cycles.samples=6
    bpy.ops.render.render(write_still=True)
