"""Blender contact proof showing the six landmark identities in a shared light rig."""
import bpy,math,runpy,sys
from mathutils import Vector
from pathlib import Path
sys.dont_write_bytecode=True
root=Path(__file__).resolve().parents[1]
bpy.ops.wm.open_mainfile(filepath=str(root/'Art/Wildcoast.blend'))
scene=bpy.context.scene
if not scene.world: scene.world=bpy.data.worlds.new('Slate')
if not scene.camera:
    bpy.ops.object.camera_add()
    scene.camera=bpy.context.object
    scene.camera.data.type='ORTHO'
for obj in list(scene.objects):
    if obj.type!='MESH':continue
    obj.hide_render=not obj.name.endswith('landmark')
    if obj.hide_render:continue
    n=('lava','tide','island','dune','team','hill').index(obj.name.split('_')[1])
    obj.scale=(.117,.117,.117)
    obj.rotation_euler.z=math.radians(27.)
    obj.location=(2 if n>=3 else -146,(n%3-1)*151, -111 if n>=3 else -34)
for swatch in list(bpy.data.materials):
    if not swatch.name.startswith('Enamel'):continue
    swatch['rgb']=True
    if swatch.name.endswith('FFF0FF'):swatch.name='Glow · lamp'
stage=runpy.run_path(str(root/'Art/WildsignalStudio.py'),run_name='wildcoast')
floor=stage['floor']
floor.location.z=-111
bpy.ops.mesh.primitive_cube_add(size=1,location=(-211,0,-72.5))
slab=bpy.context.object
slab.scale=(253,1264,77)
slab.data.materials.append(floor.data.materials[0])
scene.render.resolution_x=1332
scene.render.resolution_y=888
scene.render.resolution_percentage=100
scene.render.threads_mode='FIXED'
scene.render.threads=1
scene.cycles.samples=6
scene.camera.location=(901,0,394)
scene.camera.rotation_euler=(Vector((-72,0,-9))-scene.camera.location).to_track_quat('-Z','Y').to_euler()
scene.camera.data.ortho_scale=492
scene.camera.data.clip_end=5510
scene.render.filepath=str(root/'Saved/Release13/Insignia/WildcoastStudio.png')
bpy.ops.render.render(write_still=True)

