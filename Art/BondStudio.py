"""Fluxfall • Bond Arts. Build and inspect five animated enamel emblems.
blender -b --factory-startup -t 2 --python-exit-code 1 -P Art/BondStudio.py
"""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here))
from math import radians,pi,sin,cos
import bpy
from mathutils import Vector
import BondFigures as A

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
if hasattr(bpy.context.preferences.filepaths,'file_preview_type'):
    bpy.context.preferences.filepaths.file_preview_type='NONE'
scene=bpy.context.scene
scene.name='Bond Arts'
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
scene.render.fps=60
scene.frame_start=1
scene.frame_end=181
scene.render.engine='CYCLES'
scene.cycles.samples=20
scene.cycles.use_denoising=True
scene.render.resolution_x=1280
scene.render.resolution_y=720
scene.render.resolution_percentage=100
scene.view_settings.view_transform='AgX'
scene.view_settings.exposure=.38
scene.world=bpy.data.worlds.new('Indigo')
scene.world.color=(.006,.016,.034)
if scene.world.node_tree:
    bg=scene.world.node_tree.nodes.get('Background')
    if bg:bg.inputs['Color'].default_value=(.004,.016,.031,1)
def section(name):
    c=bpy.data.collections.new(name)
    scene.collection.children.link(c)
    return c
def item(group,name,data=None):
    o=bpy.data.objects.new(name,data)
    group.objects.link(o)
    return o
inks={}
def pigment(name,color):
    if color in inks:return inks[color]
    m=bpy.data.materials.new(name+' '+color)
    dye=tuple((v/255)**2.2 for v in bytes.fromhex(color))+(1.,)
    m.diffuse_color=dye
    node=m.node_tree.nodes.get('Principled BSDF')
    node.inputs['Base Color'].default_value=dye
    node.inputs['Metallic'].default_value=.82 if name=='gold' else .33
    node.inputs['Roughness'].default_value=.24
    node.inputs['Coat Weight'].default_value=.37
    if name=='spark':
        node.inputs['Emission Color'].default_value=dye
        node.inputs['Emission Strength'].default_value=3.7
    inks[color]=m
    return m
def model(group,name,parts):
    data=bpy.data.meshes.new(name)
    verts=[];faces=[];slots=[];ids=[]
    for _,key,v,f in parts:
        base=len(verts)
        verts.extend(v)
        faces.extend(tuple(n+base for n in row) for row in f)
        if key not in slots:slots.append(key)
        ids.extend([slots.index(key)]*len(f))
    data.from_pydata(verts,[],faces)
    assert not data.validate(verbose=True)
    for key in slots:data.materials.append(pigment(key,A.palette(name)[key]))
    for p,k in zip(data.polygons,ids):p.material_index=k
    data.update()
    return item(group,name,data)
def smooth(x):
    u=max(0,min(1,x))
    return u*u*(3.-2*u)
def animate(o,i):
    y,z=((-55,22),(0,22),(55,22),(-32,-26),(32,-26))[i]
    for frame in range(1,182,2):
        t=(frame-1)/60
        # Ramp up in the same .46s as the live charge. The recovery motion
        # differs between bracing, mechanical rotation, lift, dive and hops.
        load=smooth(t/.46)
        q=max(0.,t-.46)
        beat=(q/(.61,.45,.78,1.,.26)[i])%1.
        accent=smooth((1.-beat)*3.)*smooth(beat*6.) if q>0 else 0.
        amp=load*(1.-smooth((q-1.7)/.72))
        roll=[5.*sin(t*7.),-80*q,sin(t*3.)*12,12*sin(3.*q),22*sin(12.*q)][i]
        yaw=25.*cos(t*2*pi/3)+12.*sin(q*4.)
        rise=[1.,2.,4.,-6.,4.][i]
        o.location=(0,y,z+2.4*load+rise*accent*amp)
        o.rotation_euler=(radians(roll*amp),radians(7*cos(5*t)),radians(yaw))
        o.scale=(.94+.074*amp*accent,)*3
        for field in ('location','rotation_euler','scale'):
            o.keyframe_insert(data_path=field,frame=frame)
for i,(tag,parts) in enumerate(A.build().items()):
    name=tag.split('_')[1].title()+' • '+A.titles[i]
    group=section('0'+str(i+1)+'  '+name)
    o=model(group,tag,parts)
    o['source']='Content/Models/'+tag+'.tri'
    o['pulse interval']=(.61,.45,.78,0.,.26)[i]
    animate(o,i)
stage=section('Lighting')
def face(o):
    o.rotation_euler=(-o.location).to_track_quat('-Z','Y').to_euler()
def lamp(name,pose,watt,size,tint):
    l=bpy.data.lights.new(name,'AREA')
    l.shape='DISK';l.size=size;l.energy=watt;l.color=tint
    o=item(stage,name,l);o.location=pose;face(o)
lamp('Amber',(74,-34,33),43000,44,(1.,.85,.66))
lamp('Aqua',(38,77,-24),35500,64,(.64,.85,1.))
lamp('Rim',(-29,43,55),80000,61,(.47,.75,1.))
camera=bpy.data.cameras.new('Medals')
camera.type='ORTHO';camera.ortho_scale=183;camera.clip_end=2000
o=item(stage,'Medals',camera)
o.location=(360,0,18);face(o)
scene.camera=o
for f,label in [(1,'Windup'),(29,'Ready'),(56,'Clockfire'),(76,'Springwell'),(128,'Last beat')]:
    scene.timeline_markers.new(label,frame=f)
scene.frame_set(35)
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type=='VIEW_3D':
            view=area.spaces.active
            view.clip_end=5000
            view.overlay.show_overlays=False
            view.shading.color_type='MATERIAL'
            view.region_3d.view_perspective='CAMERA'
out=here/'BondArts.blend'
bpy.ops.wm.save_as_mainfile(filepath=str(out),compress=True)
bpy.ops.wm.open_mainfile(filepath=str(out))
for key in A.DYES:
    o=bpy.data.objects['bond_'+key]
    assert len(o.data.materials)==5 and o.animation_data.action and len(o.data.polygons)>100
if '--preview' in sys.argv:
    scene=bpy.context.scene
    scene.render.filepath=str(here.parent/'Saved'/'QACompanions13'/'BondArts.png')
    scene.cycles.samples=6
    bpy.ops.render.render(write_still=True)
