"""Blender 5.3 CPU studio, pose and runtime export inspection."""
import sys,math
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from BreadcrumbLayout import *
import bpy
from mathutils import Vector
def obj(s,name,data):
    o=bpy.data.objects.new(name,data);s.collection.objects.link(o);return o
def material(tag,lit=False):
    key='Inlay / '+tag+(' lit' if lit else '')
    if key in bpy.data.materials:return bpy.data.materials[key]
    m=bpy.data.materials.new(key)
    m['rgb']=list(bytes.fromhex(palette[tag]))
    c=tuple(x/3294.6 if x<=10 else ((x/255+.055)/1.055)**2.4 for x in bytes.fromhex(dict(glow='f5ebd2',key='52fff8').get(tag,palette[tag])))+(1,)
    m.diffuse_color=c
    if not m.node_tree:m.use_nodes=True
    bs=m.node_tree.nodes.get('Principled BSDF')
    bs.inputs['Base Color'].default_value=c
    bs.inputs['Metallic'].default_value=.6 if tag in ('brass','iron','ink') else .12
    bs.inputs['Roughness'].default_value=.41
    if tag in ('aqua','key','glow'):
        bs.inputs['Emission Color'].default_value=c
        bs.inputs['Emission Strength'].default_value={'aqua':1.65,'key':1.25,'glow':.88}[tag]
    if tag=='chalk' and lit:
        bs.inputs['Emission Color'].default_value=c
        bs.inputs['Emission Strength'].default_value=78/255
    return m
def layout_mesh(s,name,items):
    coords=[];indices=[];colors=[];labels={}
    for label,tag,verts,fs in items:
        start=len(coords);coords.extend(verts)
        indices.extend(tuple(start+i for i in face) for face in fs)
        colors.extend([list(palette).index(tag)]*len(fs))
        labels.setdefault(label,[]).extend(range(start,len(coords)))
    data=bpy.data.meshes.new(name)
    data.from_pydata(coords,[],indices);assert not data.validate()
    for tag in palette:data.materials.append(material(tag,name.startswith(('crumb_sill','Mounted sill'))))
    data.polygons.foreach_set('material_index',colors)
    data.update()
    out=obj(s,name,data)
    for label,vs in labels.items():out.vertex_groups.new(name=label).add(vs,1,'REPLACE')
    return out
def aim(o,eye,pos):
    o.location=eye;o.rotation_euler=(Vector(pos)-Vector(eye)).to_track_quat('-Z','Y').to_euler()
def setup(s,shade=False):
    s.render.engine='CYCLES';s.cycles.device='CPU';s.cycles.samples=4;s.cycles.max_bounces=2;s.cycles.use_denoising=True
    s.render.threads_mode='FIXED';s.render.threads=1;s.render.fps=30
    s.render.resolution_x=768;s.render.resolution_y=432;s.render.resolution_percentage=100
    s.render.image_settings.file_format='PNG';s.view_settings.view_transform='AgX'
    s.view_settings.look='AgX - Medium High Contrast'
    s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
    s.world=bpy.data.worlds.new(s.name);s.world.color=(.039,.08,.16) if shade else (.38,.52,.66)
    s.camera=obj(s,'Observer',bpy.data.cameras.new('Game'))
    s.camera.data.clip_end=1e5;s.camera.data.clip_start=1;s.camera.data.angle=math.radians(72)
    d=bpy.data.lights.new('Skylight','SUN');d.color=(.58,.78,1) if shade else (1,.85,.71)
    d.energy=.55 if shade else 2.3
    l=obj(s,d.name,d);aim(l,(-450,460,910),(0,0,0))
    d=bpy.data.lights.new('Pavement bounce','AREA');d.color=(.38,.65,.9);d.energy=9e5 if shade else 4e6;d.size=460
    aim(obj(s,d.name,d),(-390,-350,365),(0,0,155))
    s.frame_start=1;s.frame_end=121
def field(s):
    setup(s)
    for key in ('crumb_race','crumb_diamond'):
        ob=layout_mesh(s,key,models[key]);ob.location.z=3
        for frame in (1,61,121):
            ob.rotation_euler.z=math.radians((frame-1)*.75);ob.keyframe_insert(data_path='rotation_euler',frame=frame)
    part('Reference')
    deck('chalk',0,0,-8,6800,5100,16,50,'Snowfield')
    for k in range(3):
        G.basis=tau*k/3+math.radians(12)
        box('ink',268,0,5,17,45,10);box('ink',268,0,23,12,30,27);box('aqua',268,0,43,13,31,6)
    G.basis=0
    for i,(r,w,h,n,skip) in enumerate([(280,8,3,12,.045),(265,3,4,48,.35),(77,10,4,3,.15),(53,4,4,24,.13)]):
        for k in range(n):
            a=tau*k/n
            rim('glow' if i in (1,3) else 'aqua',(0,0,h),r,w,.44,5,2,(a,a+tau*(1-skip)/n))
    for side in sides:
        box('iron',420,side*738,250,1700,468,500)
        box('brass',420,side*738,365,1740,487,48)
    layout_mesh(s,'Reference | fixed bollards and lane',models['Reference'])
    cam=s.camera;aim(cam,(-1100,30,166),(0,0,220))
def door(s):
    setup(s,True)
    gs=door_set('Studio');g=gs[1]
    geom=[]
    for tag,a,b,c in faces('crumb_sill'):
        geom.append(('Sill',tag,[transform(g,t) for t in [a,c,b]],[(0,1,2)]))
    layout_mesh(s,'Mounted sill | geometry from .tri',geom)
    part('Booth')
    deck('iron',0,0,-9,5600,5500,18,50,'Ground')
    for sign in sides:
        box('iron',648,sign*480,300,47,540,600)
        box('ink',648,sign*240,151,49,60,302)
        box('glow',621,sign*240,198,6,17,152)
    box('ink',648,0,409,49,423,214)
    box('key',621,0,328,6,412,15)
    box('ink',1250,0,280,110,2900,560)
    box('iron',1182,0,210,30,2800,155)
    for k in range(-4,5):box('ink',1150,k*230,240,45,25,480)
    layout_mesh(s,'Study | Frost threshold',models['Booth'])
    aim(s.camera,(-40,95,166),(648,0,150))
    s.camera.data.angle=math.radians(65)
def workshop(s):
    setup(s)
    for key,p in zip(('crumb_race','crumb_diamond','crumb_sill'),((0,0,1),(0,0,0),(0,650,0))):
        m=layout_mesh(s,key,models[key]);m.location=p;m['part']=key+'.tri'
    aim(s.camera,(-1300,644,500),(0,250,190))
if __name__=='__main__':
    build();bpy.ops.wm.read_factory_settings(use_empty=True)
    s=bpy.context.scene;s.name='01 Relay | rotation';field(s)
    hall=bpy.data.scenes.new('02 Egress | mask');door(hall)
    shop=bpy.data.scenes.new('03 Fabrication | edit');workshop(shop)
    s.frame_set(29)
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'Breadcrumb.blend'),compress=True)
    if '--render' in sys.argv:
        for scene,frame,label in ((s,1,'Relay'),(s,61,'Angle'),(hall,1,'Door')):
            if '--door' in sys.argv and scene!=hall:continue
            scene.frame_set(frame)
            scene.render.filepath=str(HERE/('Breadcrumb'+label+'.png'))
            bpy.ops.render.render(scene=scene.name,write_still=True)

