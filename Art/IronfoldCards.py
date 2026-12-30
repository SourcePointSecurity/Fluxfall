"""Render the mobile guide's two mechanical studies directly from Blender.

        blender --background Art/Ironfold.blend --threads 2 --python-exit-code 1 --python Art/IronfoldCards.py

No material, transform or camera edits are saved to the source .blend. The
loop begins on the final parked pose, after the wheels have stopped. This
keeps the last frame and the first frame on matching axle positions.
"""
from pathlib import Path
import sys
import bpy
from mathutils import Vector
root=Path(__file__).resolve().parents[1]
scene=bpy.context.scene
assert Path(bpy.data.filepath).name=='Ironfold.blend'
camera=scene.camera
scene.render.engine='CYCLES'
scene.cycles.device='CPU'
scene.render.threads_mode='FIXED'
scene.render.threads=2
scene.render.use_persistent_data=True
scene.cycles.samples=4
scene.cycles.max_bounces=2
scene.cycles.diffuse_bounces=1
scene.cycles.glossy_bounces=1
scene.cycles.use_denoising=True
scene.render.resolution_x=720
scene.render.resolution_y=450
scene.render.resolution_percentage=100
scene.render.film_transparent=False
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
scene.view_settings.exposure=0
scene.render.image_settings.file_format='WEBP'
scene.render.image_settings.color_mode='RGB'
scene.render.image_settings.quality=88
scene.world.node_tree.nodes['Background'].inputs[0].default_value=(.035,.059,.126,1.)
scene.world.node_tree.nodes['Background'].inputs[1].default_value=.88
floor=bpy.data.materials['Blue slate'].node_tree.nodes.get('Principled BSDF')
floor.inputs['Base Color'].default_value=(.016,.030,.065,1.)
floor.inputs['Roughness'].default_value=.63
floor.inputs['Metallic'].default_value=.18
proof='--proof' in sys.argv
if proof:
    scene.render.image_settings.file_format='PNG'
target=root/('Saved/Release13/Classcraft/Contacts' if proof else 'Previews/Contacts')
def sample(t,start,end):
    v=max(0,min(1,(t-start)/(end-start)))
    return v*v*(3-2*v)
for actor in ['Crawler','Roller']:
    big=actor=='Crawler'
    group=bpy.data.collections[actor+' · drive assembly']
    group.hide_render=False
    bpy.data.collections[('Roller' if big else 'Crawler')+' · drive assembly'].hide_render=True
    bpy.data.objects[actor].location=(0,0,0)
    dest=target/actor
    dest.mkdir(parents=True,exist_ok=True)
    for j,t in enumerate(range(29,240,2),1):
        if proof and j not in (1,27,68,71):continue
        path=dest/f'{j:03d}.{"png" if proof else "webp"}'
        if '--resume' in sys.argv and path.exists() and path.stat().st_size>1024:continue
        scene.frame_set(t)
        # Follow the torso during the change of height, then leave the
        # framing steady through the release and recoil.
        height=sample(t,30,73 if big else 60)-sample(t,187,231 if big else 217)
        lens=(447+181*height) if big else (350+86*height)
        camera.data.ortho_scale=lens
        aim=Vector((4,0,71+(86 if big else 30)*height))
        offset=Vector((1200,-713 if big else -565,376))
        camera.location=aim+offset
        camera.rotation_euler=(-offset).to_track_quat('-Z','Y').to_euler()
        scene.render.filepath=str(path)
        bpy.ops.render.render(write_still=True)
        assert path.exists() and path.stat().st_size>1024
    print('PASS rendered',actor,flush=True)
