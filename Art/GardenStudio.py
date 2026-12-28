"""Blender 5 • original animated greenhouse equipment and focus portraits.
blender -b -t 2 --factory-startup --disable-autoexec --python-exit-code 1 -P GardenStudio.py
"""
import sys,math
from pathlib import Path
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here))
sys.dont_write_bytecode=True
import bpy
from mathutils import Vector
from math import pi,radians,sin,cos
import GardenArt as G
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
sc.name='Glass garden    •    Animation'
sc.unit_settings.system='METRIC'
sc.unit_settings.scale_length=.01
sc.render.fps=60
sc.frame_start=1
sc.frame_end=130
sc.render.engine='CYCLES'
sc.cycles.samples=20
sc.cycles.use_denoising=True
sc.render.resolution_x=768
sc.render.resolution_y=768
sc.render.resolution_percentage=100
sc.render.film_transparent=True
sc.render.image_settings.file_format='PNG'
sc.render.image_settings.color_mode='RGBA'
sc.render.image_settings.color_depth='8'
sc.render.image_settings.compression=35
sc.render.use_file_extension=True
sc.view_settings.view_transform='AgX'
sc.view_settings.exposure=.25
sc.world=bpy.data.worlds.new('Cold ambient fill')
sc.world.color=(.16,.205,.33)
materials={}
def ink(pig,code):
    key=pig,code
    if key in materials:return materials[key]
    col=[(x/255)**2.2 for x in bytes.fromhex(code)]
    m=bpy.data.materials.new(pig+' • '+code)
    m.diffuse_color=(*col,1.)
    m.use_nodes=True
    node=m.node_tree.nodes.get("Principled BSDF")
    node.inputs['Base Color'].default_value=(*col,1.)
    hard=pig in ('gold','brass','carbon','root')
    node.inputs['Metallic'].default_value=.81 if hard else .15
    node.inputs['Roughness'].default_value=.26 if hard else .31
    node.inputs['Coat Weight'].default_value=.28 if hard else .45
    if pig in ('glow','vein'):
        node.inputs['Emission Color'].default_value=(*col,1.)
        node.inputs['Emission Strength'].default_value=1.65 if pig=='glow' else .68
    materials[key]=m
    return m

def collection(name):
    c=bpy.data.collections.new(name)
    sc.collection.children.link(c)
    return c
kit=collection('01    •    Equipped meshes at game scale')
desk=collection('02    •    Focus reliefs')
stage=collection('03    •    Lighting')
def obj(name,parts,dest,bypass=False):
    v=[];f=[];tags=[];surfaces=[]
    for label,m,verts,faces in parts:
        if m not in surfaces:surfaces.append(m)
        base=len(v)
        v.extend(verts)
        f.extend([tuple(base+j for j in face)for face in faces])
        tags.extend([surfaces.index(m)]*len(faces))
    mesh=bpy.data.meshes.new(name+' • millwork')
    mesh.from_pydata(v,[],f)
    if mesh.validate(verbose=True):raise ValueError('Invalid geometry '+name)
    mesh.update()
    for pigment in surfaces:mesh.materials.append(ink(pigment,G.palette(name.split(' •')[0])[pigment]))
    for poly,i in zip(mesh.polygons,tags):poly.material_index=i
    o=bpy.data.objects.new(name,mesh)
    o['elements']=len(parts)
    o['triangles']=sum(len(q)-2 for q in f)
    dest.objects.link(o)
    if bypass:
        bevel=o.modifiers.new('Relief edge highlights','BEVEL')
        bevel.segments=3
        bevel.width=.018
        bevel.limit_method='ANGLE'
        bevel.angle_limit=radians(18)
        bevel.harden_normals=True
        o.modifiers.new('Broad surface normals','WEIGHTED_NORMAL')
    return o
equipment={}
for i,(name,items) in enumerate(G.build().items()):
    o=obj(name,items,kit)
    o['export']=name+'.tri'
    equipment[name]=o
    o.hide_render=True
    o.location=(0,0,0) if i<2 else (36+9*(i-2),0,13)
    o.show_name=False

for i in (7,8):
    name='focus'+str(i)
    G.charm(i==8)
    relief=obj(name+' • display',G.C.models[name],desk,True)
    relief['portrait']='Focus%d.png'%i
    # Render the same relief design, before it is fitted into the wrist.
    relief.location=(0,(i-7)*8,0)
    relief.hide_render=True
    relief.hide_set(True)

def key(o,n,pos,rot,size):
    o.location=pos
    o.rotation_euler=tuple(radians(a) for a in rot)
    o.scale=size
    for path in ('location','rotation_euler','scale'):o.keyframe_insert(data_path=path,frame=n)

vine=equipment['garden_stem'];petals=equipment['garden_crown']
for i in list(range(1,30))+list(range(30,111,4))+list(range(111,131)):
    t=(i-1)/60;u=min(1,t/.24);drop=max(.01,min(1,(2.15-t)/.23))
    h=max(.01,u*u*(3-2*u)*(1+.17*sin(pi*u))*drop)
    yaw=(1-u)*84+8*sin(4*t)
    key(vine,i,(0,0,0),(0,0,yaw),(.75+.25*h,.75+.25*h,h))
    key(petals,i,(0,0,88*h),(sin(4*t)*3,sin(4*t)*5,yaw+t*57),(max(.01,u*drop),)*3)
for name,o in equipment.items():
    if name.endswith('_orbit') or name.endswith('_heart') or name.endswith('facet'):
        anchor=tuple(o.location)
        for i in range(1,29,2):
            t=(i-1)/60; charge=min(1,max(.01,t/.12));release=max(.01,min(1,(.38-t)/.137))
            k=charge*release
            key(o,i,(anchor[0]+max(0,t-.18)*17,anchor[1],anchor[2]+2*sin(t*6)),
                (t*(430 if name.endswith('orbit')else -95),7*sin(t*11),-5),(k,k,k))
sc.timeline_markers.new('Plant',frame=1)
sc.timeline_markers.new('Catch window',frame=16)
sc.timeline_markers.new('Wither',frame=116)
sc.frame_set(22)
def lamp(name,pos,power,size,rgb):
    data=bpy.data.lights.new(name,'AREA')
    data.shape='DISK';data.energy=power;data.size=size;data.color=rgb
    o=bpy.data.objects.new(name,data);stage.objects.link(o);o.location=pos
    return o
lights=[
    lamp('Key • cream',(5,-4,6),560,4,(1.,.885,.725)),
    lamp('Sky strip',(4,4,2.5),370,3,(.55,.769,1)),
    lamp('Underlight',(1,-3,-4),225,3,(.36,.62,1)),
    lamp('Copper rim',(-1,4,4),590,3,(1,.54,.23))]
cam=bpy.data.objects.new('Portrait lens',bpy.data.cameras.new('Orthographic • engraving'))
stage.objects.link(cam);sc.camera=cam
cam.data.type='ORTHO'
cam.data.ortho_scale=5.12;cam.data.clip_start=.01;cam.data.clip_end=3000
points=[(l,Vector(l.location)) for l in lights]+[(cam,Vector((10,-2.12,1.67)))]
def pose(center):
    for target,local in points:
        target.location=local+center
        target.rotation_euler=(-local).to_track_quat('-Z','Y').to_euler()
folder=here.parent/'Content'/'Portraits'
folder.mkdir(exist_ok=True,parents=True)
for o in desk.objects:
    o.hide_render=False
    pose(Vector(o.location))
    sc.render.filepath=str(folder/o['portrait'])
    bpy.ops.render.render(write_still=True)
    o.hide_render=True
# Save a useful editable rig, camera view and a relative output path.
for o in kit.objects:o.hide_render=False
pose(Vector((0,0,60)));cam.data.ortho_scale=151
for l in lights:
    vec=l.location-Vector((0,0,60));l.location+=vec*25;l.data.energy*=900;l.data.size*=26
sc.render.filepath='//Garden-preview'
for area in bpy.context.screen.areas:
    if area.type=='VIEW_3D':
        space=area.spaces.active
        space.shading.color_type='MATERIAL'
        space.region_3d.view_distance=192
        space.region_3d.view_location=Vector((22,0,56))
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(here/'Garden.blend'),compress=True)
print('Garden Blender PASS',len(kit.objects),len(desk.objects),sum(o["triangles"]for o in kit.objects))
