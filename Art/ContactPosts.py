"""Two original field-guide stills from the Signal Works authored poses.
blender --background Art/SignalWorks.blend --threads 1 --python-exit-code 1 --python Art/ContactPosts.py
No changes are saved to the source .blend.
"""
from pathlib import Path
from math import radians
import bpy
from mathutils import Vector

root=Path(__file__).resolve().parents[1]
scene=bpy.context.scene
assert Path(bpy.data.filepath).name=='SignalWorks.blend'
camera=scene.camera
scene.render.engine='CYCLES'
scene.cycles.device='CPU'
scene.render.threads_mode='FIXED'
scene.render.threads=1
scene.render.use_persistent_data=True
scene.cycles.samples=6
scene.cycles.max_bounces=3
scene.cycles.diffuse_bounces=1
scene.cycles.glossy_bounces=1
scene.cycles.use_denoising=True
scene.render.resolution_x=720
scene.render.resolution_y=405
scene.render.resolution_percentage=100
scene.render.film_transparent=False
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
scene.view_settings.exposure=0
scene.render.image_settings.file_format='WEBP'
scene.render.image_settings.color_mode='RGB'
scene.render.image_settings.quality=91
scene.world=bpy.data.worlds.new('After hours')
scene.world.use_nodes=True
scene.world.node_tree.nodes['Background'].inputs[0].default_value=(.035,.059,.126,1.)
scene.world.node_tree.nodes['Background'].inputs[1].default_value=.88
floor=bpy.data.materials.new('Slate')
floor.use_nodes=True
shader=floor.node_tree.nodes['Principled BSDF']
shader.inputs['Base Color'].default_value=(.016,.030,.065,1.)
shader.inputs['Roughness'].default_value=.63
shader.inputs['Metallic'].default_value=.18
bpy.ops.mesh.primitive_plane_add(size=6000,location=(0,0,540))
bpy.context.object.data.materials.append(floor)
mounts={obj['Role']:obj for obj in scene.objects if 'Role' in obj}
assert len(mounts)==11
dest=root/'Previews'/'Contacts'
dest.mkdir(parents=True,exist_ok=True)
# The camera is pulled back for an uncut view of the second pose.
for filename,tick,roles,lens in [('Longglass',145,(1,18),440),('Flight',59,(0,4,9),576)]:
    scene.frame_set(tick)
    for n,obj in mounts.items():
        group=obj.users_collection[0]
        group.hide_render=n not in roles
        if n not in roles:continue
        rank=roles.index(n)
        spread=rank-.5*(len(roles)-1)
        obj.location=(-abs(spread)*18,spread*(181 if tick==145 else 163),625)
        obj.rotation_euler.z=radians((-51,40)[rank] if tick==145 else (-34,30,-25)[rank])
    camera.data.ortho_scale=lens
    target=Vector((6,0,638 if tick==145 else 736))
    camera.location=target+Vector((1300,0,175))
    camera.rotation_euler=(target-camera.location).to_track_quat('-Z','Y').to_euler()
    out=dest/(filename+'.webp')
    scene.render.filepath=str(out)
    bpy.ops.render.render(write_still=True)
    assert out.is_file() and out.stat().st_size>1024
    print('PASS',filename,flush=True)
