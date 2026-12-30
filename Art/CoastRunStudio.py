"""Blender readback of the ten crossing meshes. Only writes a proof to Saved."""
import bpy
from pathlib import Path
from mathutils import Vector
from math import radians

root=Path(__file__).resolve().parents[1]
out=root/'Saved/Release13/CoastRun'
out.mkdir(exist_ok=True,parents=True)
assert bpy.app.background and not bpy.context.preferences.filepaths.use_scripts_auto_execute
bpy.ops.wm.open_mainfile(filepath=str(root/'Art/CoastRun.blend'),load_ui=False,use_scripts=False)
scene=bpy.context.scene
parts={obj.name[9:]:obj for obj in scene.objects if obj.name.startswith('coastrun_')}
assert len(parts)==10
for name,obj in parts.items():
    assert not obj.data.validate() and obj.type=='MESH'
    rows=(root/f'Content/Models/coastrun_{name}.tri').read_text('ascii').splitlines()
    assert len(rows)==len(obj.data.polygons)
    for row,face in zip(rows,obj.data.polygons):
        rgb=int(obj.data.materials[face.material_index].name[-6:],16)
        assert list(map(int,row.split()[:3]))==[rgb>>16,rgb>>8&255,rgb&255]
        points=[v for i in reversed(face.vertices) for v in obj.data.vertices[i].co]
        assert all(abs(a-b)<.00055 for a,b in zip(points,map(float,row.split()[3:])))
print('PASS full crossing mesh readback,',sum(len(obj.data.polygons) for obj in parts.values()),'triangles')

scene.render.engine='CYCLES'
scene.cycles.device='CPU'
scene.cycles.samples=5
scene.cycles.max_bounces=3
scene.cycles.use_denoising=True
scene.render.threads_mode='FIXED'
scene.render.threads=1
scene.render.resolution_x=1164
scene.render.resolution_y=784
scene.render.resolution_percentage=100
scene.render.film_transparent=False
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
scene.view_settings.exposure=.35
scene.render.image_settings.file_format='PNG'
world=scene.world or bpy.data.worlds.new('Night sky')
scene.world=world
world.use_nodes=True
world.node_tree.nodes['Background'].inputs[0].default_value=(.073,.119,.21,1)
world.node_tree.nodes['Background'].inputs[1].default_value=.72
slate=bpy.data.materials.new('Studio slate')
slate.use_nodes=True
shader=slate.node_tree.nodes['Principled BSDF']
shader.inputs['Base Color'].default_value=(.023,.046,.084,1)
shader.inputs['Roughness'].default_value=.54
def slab(x,z,w):
    bpy.ops.mesh.primitive_cube_add(size=1,location=(x,0,z-88))
    p=bpy.context.object
    p.scale=(w,1600,176)
    p.data.materials.append(slate)
slab(0,-117,1920)
slab(-357,-8,680)
def use(name,p,ratio,rotation):
    ob=parts[name]
    ob.location=p
    ob.rotation_euler=tuple(radians(k) for k in rotation)
    ob.scale=(ratio,)*3
    return ob
use('geyser',(-80,-184,-9),.256,(0,0,-23))
use('paddle',(-84,0,50),.219,(-6,0,-37))
body=use('ray',(-81,184,52),.193,(2,26,29))
for name,s in [('port',-1),('starboard',1)]:
    hinge=use(name,(0,s*64,0),1,(s*23,0,0))
    hinge.parent=body
use('kite',(63,-192,-51),.187,(6,36,-61))
use('standard',(53,-58,-96),.22,(-1,0,11))
use('terrace',(90,0,-117),.08,(0,0,180))
use('seed',(53,182,-61),.247,(13,18,-32))
use('stripe',(202,0,-122),.716,(0,0,180))
for location,energy,size,tint in [
        ((184,-242,470),4330000,246,(1,.85,.73)),
        ((136,237,210),1620000,252,(.55,.82,1.)),
        ((-332,14,220),2780000,214,(.57,.88,1.))]:
    bpy.ops.object.light_add(type='AREA',location=location)
    o=bpy.context.object
    o.rotation_euler=(-o.location).to_track_quat('-Z','Y').to_euler()
    o.data.energy=energy
    o.data.size=size
    o.data.color=tint
bpy.ops.object.camera_add(location=(920,0,429))
cam=bpy.context.object
scene.camera=cam
cam.data.type='ORTHO'
cam.data.ortho_scale=565
cam.data.clip_end=3200
cam.rotation_euler=(Vector((0,0,-21))-cam.location).to_track_quat('-Z','Y').to_euler()
scene.render.filepath=str(out/'Studio.png')
bpy.ops.render.render(write_still=True)
