"""Render in-game fitting room icons with Blender in background after Tailor.py."""
from pathlib import Path
import bpy
from mathutils import Vector
from math import radians
HERE=Path(__file__).resolve().parent
out=HERE.parent/'Content'/'Portraits'
out.mkdir(exist_ok=True,parents=True)
bpy.ops.wm.open_mainfile(filepath=str(HERE/'Tailor.blend'))
s=bpy.context.scene
s.frame_set(1)
s.render.engine='CYCLES'
s.cycles.samples=10
s.cycles.use_denoising=True
s.cycles.max_bounces=3
s.cycles.seed=872
s.render.resolution_x=512
s.render.resolution_y=512
s.render.image_settings.file_format='PNG'
s.render.image_settings.color_mode='RGBA'
s.render.film_transparent=True
s.camera.location=(480,0,105)
s.camera.rotation_euler=(Vector((0,-4,23))-s.camera.location).to_track_quat('-Z','Y').to_euler()
s.camera.data.ortho_scale=73
s.view_settings.view_transform='AgX'
s.view_settings.look='AgX - Medium High Contrast'
s.view_settings.exposure=.55
for i,name in enumerate(['Reef','Skiff','Lantern','Ballast','Tideslip','Foundry'],1):
    for coll in s.collection.children:
        coll.hide_render=coll.name!=name
    ob=bpy.data.objects[name+' station']
    ob.location=(0,0,0)
    s.render.filepath=str(out/('Plate%d.png'%i))
    bpy.ops.render.render(write_still=True)

