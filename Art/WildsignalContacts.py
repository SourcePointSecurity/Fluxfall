"""Offline bestiary previews. In Blender use --background Art/Wildsignal.blend
--threads 2 --python Art/WildsignalContacts.py. Optional -- --keyframes renders
the three initial posters only. The 45 odd frames are sampled directly from
the rig take saved in the source Blender file.
"""
import bpy,math,runpy,sys
from pathlib import Path
from mathutils import Vector
sys.dont_write_bytecode=True
root=Path(__file__).resolve().parents[1]
stage=runpy.run_path(str(root/'Art/WildsignalStudio.py'),run_name='stage')
scene=bpy.context.scene
scene.render.resolution_x=720
scene.render.resolution_y=450
scene.render.resolution_percentage=100
scene.render.image_settings.file_format='WEBP'
scene.render.image_settings.quality=88
scene.render.image_settings.color_mode='RGB'
scene.render.threads_mode='FIXED'
scene.render.threads=2
scene.render.use_persistent_data=True
scene.cycles.samples=5
scene.cycles.max_bounces=2
scene.cycles.diffuse_bounces=1
scene.cycles.glossy_bounces=1
scene.view_settings.exposure=-.44
stage['floor'].location.z=-84.85
lens=scene.camera
lens.data.type='ORTHO'
lens.data.clip_end=4300
# Source code and bulk take are separate from the runtime software.
# The floor is at the same root-relative height as in combat for the beetle.
settings={
 'Dart':(271, (0,-7,9), (-.11,-.015,.59), 321),
 'Skitter':(218,(0,0,-53), (0,0,.62), 416),
 'Kite':(393, (0,-17,11), (-.105,-.035,.51), 362)}
groups={cl.name.split(' ')[0]:cl for cl in bpy.data.collections if cl.name.endswith('| near')}
assert set(groups)==set(settings)
options=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
for name,(scale,focus,angles,alt) in settings.items():
    if '--only' in options and name!=options[options.index('--only')+1]:continue
    for label,coll in groups.items():
        coll.hide_render=coll.hide_viewport=label!=name
    actor=next(o for o in groups[name].objects if o.type=='EMPTY')
    actor.rotation_euler=angles
    target=Vector(focus)
    lens.location=(920,0,alt)
    lens.data.ortho_scale=scale
    lens.rotation_euler=(target-lens.location).to_track_quat('-Z','Y').to_euler()
    folder=root/'Previews'/'Contacts'/name
    folder.mkdir(parents=True,exist_ok=True)
    for i in range(1,46):
        if '--keyframes' in options and i!=1:continue
        frame=2*i-1
        output=folder/f'{i:03}.webp'
        if '--resume' in options and output.exists() and output.stat().st_size>1024:continue
        scene.frame_set(frame)
        t=min(1,max(0,(frame-39)/18))
        leap=math.sin(math.pi*t)
        if name=='Skitter':actor.location=(8*leap,0,12*leap)
        else:actor.location=(7*leap,0,-3*leap)
        bpy.context.view_layer.update()
        scene.render.filepath=str(output)
        bpy.ops.render.render(write_still=True)
        assert output.exists() and output.stat().st_size>1024,output
        print('Contacts',name,i,output.stat().st_size,flush=True)

