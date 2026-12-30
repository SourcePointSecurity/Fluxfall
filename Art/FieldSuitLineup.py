"""Render a comparison of the eight families, each on another operator.
Use Blender 5.3 in background mode on Art/FieldSuit.blend with this script.
This is a temporary display scene. It never saves over the working rig.
"""
from pathlib import Path
from math import radians
import bpy
from mathutils import Vector,Matrix

root=Path(__file__).resolve().parents[1]
dest=root/'Saved/Release13'
dest.mkdir(exist_ok=True,parents=True)
scene=bpy.context.scene
rig=bpy.data.objects['Atelier | live fitting']
objects=[o for o in scene.objects if o.type=='MESH']
assert len(objects)==257 and len(rig.pose.bones)==39
for ob in objects:ob.hide_set(False)
families='Breakwater Heartroot Starweave Firewatch Quickdraw Hourglass Deepwell Highcall'.split()
pilots=[0,11,9,12,19,20,5,16]
directions=[18,-20,13,33,-24,163,-31,12]
positions=[(i-3.5)*117 for i in range(8)]
camera=scene.camera
camera.location=(1100,0,116)
camera.rotation_euler=(Vector((0,0,81))-camera.location).to_track_quat('-Z','Y').to_euler()
camera.data.ortho_scale=938
camera.data.clip_end=3300
scene.render.resolution_x=2304
scene.render.resolution_y=586
scene.cycles.samples=6
scene.render.threads=1
scene.world.color=(.004,.009,.016)
scene.view_settings.view_transform='AgX'
gallery=bpy.data.collections.new('Field suit comparison')
scene.collection.children.link(gallery)
for ob in scene.objects:
    if ob.type=='LIGHT':ob.hide_render=True
def label(name,color):
    m=bpy.data.materials.new(name)
    m.diffuse_color=(*color,1.)
    if not m.node_tree:m.use_nodes=True
    shader=m.node_tree.nodes['Principled BSDF']
    shader.inputs['Base Color'].default_value=(0,0,0,1)
    shader.inputs['Roughness'].default_value=1.
    shader.inputs['Specular IOR Level'].default_value=0.
    shader.inputs['Emission Color'].default_value=(*color,1.)
    shader.inputs['Emission Strength'].default_value=1.25
    return m
ink=label('Ecru lettering',(.95,.985,1.))
dim=label('Blue lettering',(.31,.6,.84))
def write(text,y,z,size,mat):
    curve=bpy.data.curves.new(text,'FONT');curve.body=text
    curve.size=size;curve.align_x='CENTER';curve.align_y='CENTER'
    curve.materials.append(mat)
    ob=bpy.data.objects.new(text,curve);gallery.objects.link(ob)
    ob.location=(45.,y,z);ob.rotation_euler=camera.rotation_euler
def lamp(at,target,tone,intensity,size):
    d=bpy.data.lights.new('Studio source','AREA')
    d.energy=intensity;d.color=tone;d.size=size
    o=bpy.data.objects.new('Studio source',d)
    gallery.objects.link(o)
    o.location=at;o.rotation_euler=(Vector(target)-o.location).to_track_quat('-Z','Y').to_euler()
for j in range(4):
    y=positions[j*2]+58.5
    lamp((212,y-133,243),(0,y,94),(1.,.87,.77),690000,174)
    lamp((-123,y+104,219),(0,y,94),(.44,.76,1.),670000,161)
    lamp((196,y+76,46),(0,y,84),(.57,.76,1.),336000,155)
# Bake snapshots in the temporary render scene only. Each model is a true
# evaluated surface from the rig, including every finger and both thumbs.
for k,(hero,line,y,spin) in enumerate(zip(pilots,families,positions,directions)):
    scene.frame_set(6+k*29)
    picked=[]
    for o in objects:
        if o['pilot']>=0 and o['pilot']!=hero:continue
        slot=o['slot']
        if 0<=slot<14 and o['cut']!=k:continue
        if slot>=14 and o['cut']>=10:continue
        picked.append(o)
    assert len(picked)==69
    graph=bpy.context.evaluated_depsgraph_get()
    transform=Matrix.Translation((0,y,0))@Matrix.Rotation(radians(spin),4,'Z')
    for ob in picked:
        if ob['pilot']==hero and ob['joint']==4:pilot=ob.name.split(' | ')[0]
        mesh=bpy.data.meshes.new_from_object(ob.evaluated_get(graph))
        copy=bpy.data.objects.new(line+' '+ob.name,mesh)
        gallery.objects.link(copy)
        copy.matrix_world=transform@ob.matrix_world
    write(line.upper(),y,-14,9.7,ink)
    write(f'{k+1:02d}    /    '+pilot.upper(),y,-25,6.43,dim)
for ob in objects:ob.hide_render=True
rig.hide_render=True
scene.render.filepath=str(dest/'FieldSuitLineup.png')
bpy.ops.render.render(write_still=True)
print('FieldSuitLineup PASS eight sets / 552 evaluated models')
