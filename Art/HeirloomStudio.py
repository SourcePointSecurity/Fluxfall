"""blender -b --factory-startup -t 2 --python Art/HeirloomStudio.py -- --proof"""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import bpy
from mathutils import Vector
from Heirloom import *
from HeirloomPose import pose,ease
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
build()
write()
sc=bpy.context.scene
sc.unit_settings.system='METRIC'
sc.unit_settings.scale_length=.01
sc.frame_start=1;sc.frame_end=96;sc.render.fps=48
sc.render.engine='CYCLES';sc.cycles.device='CPU'
sc.render.threads_mode='FIXED';sc.render.threads=2
sc.cycles.samples=8;sc.cycles.max_bounces=3;sc.cycles.use_denoising=True
sc.render.resolution_percentage=100
sc.render.resolution_x=880;sc.render.resolution_y=790
sc.render.image_settings.file_format='PNG'
sc.world=bpy.data.worlds.new('After midnight')
sc.world.color=(.102,.105,.215)
sc.view_settings.view_transform='AgX'
sc.view_settings.look='AgX - Medium High Contrast'
def make_obj(name,dat=None,parent=None):
    o=bpy.data.objects.new(name,dat)
    sc.collection.objects.link(o)
    o.parent=parent
    return o
def srgb(h):
    return [((i/255+.055)/1.055)**2.4 for i in bytes.fromhex(h)]
mats={}
def surface(h,k):
    tag=k if h==lamp else h
    if tag in mats:return mats[tag]
    c=hues.get(k,hues['case']) if h==lamp else srgb(h)
    m=bpy.data.materials.new('Light / '+k if h==lamp else '#'+h)
    m.diffuse_color=(*c,1)
    m.use_nodes=True
    p=m.node_tree.nodes.get('Principled BSDF')
    p.inputs['Base Color'].default_value=(*c,1)
    p.inputs['Roughness'].default_value=.31 if h in (gold,glint,bronze) else .42
    p.inputs['Metallic'].default_value=.76 if h in (gold,glint,bronze,iron) else .24
    if h==lamp:
        p.inputs['Emission Color'].default_value=(*c,1)
        p.inputs['Emission Strength'].default_value=1.1
    mats[tag]=m
    return m
pivot=make_obj('Fall to earth');pivot.empty_display_size=3
objects={}
for k,p in models.items():
    pts=[];faces=[];indexes=[];paints=[]
    geo=bpy.data.meshes.new('heirloom_'+k)
    for label,h,v,f in p:
        if h not in paints:paints.append(h);geo.materials.append(surface(h,k))
        indices=[tuple(len(pts)+i for i in a) for a in f]
        indexes.extend([paints.index(h)]*len(f))
        pts.extend(v);faces.extend(indices)
    geo.from_pydata(pts,[],faces)
    geo.update()
    for poly,index in zip(geo.polygons,indexes):poly.material_index=index
    assert not geo.validate()
    if k=='far':
        proxy=make_obj('heirloom_far',geo);proxy.hide_render=True;proxy.hide_set(True);continue
    ob=objects[k]=make_obj('heirloom_'+k,geo,pivot)
    ob.location=anchor[k]
    ob['units']='cm'
    ob['motion']=k
objects['second']=make_obj('heirloom_clasp.R',objects['clasp'].data,pivot)
objects['clasp'].location.y=-23
objects['second'].location=(31,23,21)
objects['rose'].parent=objects['lid']
def animate(obj,channels):
    for channel in channels.split():obj.keyframe_insert(data_path=channel)
for frame in range(1,97):
    sc.frame_set(frame)
    age=(frame-48)/48
    l,r,p,y,z,j,s,spin,bloom,scale=pose(ease(5,46,frame),age)
    pivot.scale=(scale,)*3;animate(pivot,'scale')
    for k,theta in [('clasp',l),('second',r),('lid',p)]:
        o=objects[k];o.rotation_euler.y=-radians(theta)
        animate(o,'rotation_euler')
    rose=objects['rose'];rose.rotation_euler.z=radians(y);rose.location=(29,0,15+z)
    animate(rose,'rotation_euler location')
    seed=objects['seed'];seed.rotation_euler.z=radians(spin)
    seed.location=(7,0,j);seed.scale=(max(.001,s),)*3
    animate(seed,'rotation_euler location scale')
    for k,c in hues.items():
        bsdf=mats[k].node_tree.nodes.get('Principled BSDF')
        for name,val in [('Emission Color',(*(c if age<0 else (1.,.48,.04)),1)),('Emission Strength',bloom)]:
            prop=bsdf.inputs[name];prop.default_value=val;prop.keyframe_insert('default_value')
for f,label in [(1,'Rest'),(40,'Unlock'),(48,'Pick up'),(73,'Amber reveal'),(94,'Gone')]:
    sc.timeline_markers.new(label,frame=f)
def point(o,at):o.rotation_euler=(Vector(at)-o.location).to_track_quat('-Z','Y').to_euler()
camera=make_obj('Hero',bpy.data.cameras.new('Portrait lens'))
camera.data.clip_end=15000
camera.location=(178,-108,116);camera.data.lens=55
sc.camera=camera
def light(label,pos,tint,power,size):
    d=bpy.data.lights.new(label,'AREA')
    d.energy=power;d.color=tint;d.shape='DISK';d.size=size
    o=make_obj(label,d);o.location=pos;point(o,(0,0,26))
light('Launchpad / warm',(103,-69,137),(1.,.81,.68),295000,107)
light('Skylight / blue',(-28,84,115),(.36,.64,1.),460000,95)
light('Rim / lilac',(-84,-56,70),(.76,.38,1.),195000,75)
light('Catchlight',(109,44,52),(.91,.91,1.),90000,62)
bpy.ops.mesh.primitive_plane_add(size=12000,location=(0,0,-.07))
floor=bpy.context.object;floor.name='Studio floor Ã¢â‚¬Â¢ proof only'
floor.data.materials.append(surface('1e2440','floor'))
for frame,at in [(1,27),(42,31),(69,46),(85,45),(96,23)]:
    sc.frame_set(frame);point(camera,(0,0,at));animate(camera,'rotation_euler')
sc.frame_set(1)
bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'Heirloom.blend'),compress=True)
if '--proof' in sys.argv:
    for frame in (1,73,42):
        sc.frame_set(frame);sc.render.filepath=str(HERE/f'Heirloom{frame}.png')
        bpy.ops.render.render(write_still=True)
