from pathlib import Path
from mathutils import Vector
import bpy,sys,os
root=Path(__file__).resolve().parents[1]
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.cycles.device='CPU'
scene.cycles.samples=int(os.environ.get("SAMPLES",64));scene.cycles.max_bounces=3
scene.render.threads_mode='FIXED';scene.render.threads=1
scene.cycles.use_denoising=False
scene.render.image_settings.file_format='PNG'
scene.render.image_settings.color_mode='RGBA';scene.render.film_transparent=True
scene.render.resolution_x=scene.render.resolution_y=512;scene.render.resolution_percentage=100
scene.frame_set(int(os.environ.get('POSE',14)))
def look(o,p=(0.,0.,0.)):o.rotation_euler=(Vector(p)-o.location).to_track_quat('-Z','Y').to_euler()
if not scene.world:scene.world=bpy.data.worlds.new('Hangar')
scene.world.use_nodes=True
scene.world.node_tree.nodes.get('Background').inputs[0].default_value=(.27,.38,.57,1)
for tag in ('coffer','lid'):bpy.data.objects['tithe_'+tag].hide_render=True
for tag,c in [('body',(.34,1.,1.)),('fork',(.1,.8,1.)),('cannon',(1.,.28,.05))]:
    for slot in bpy.data.objects['tithe_'+tag].material_slots:
        if 'FF355C' not in slot.material.name:continue
        mat=slot.material.copy()
        slot.material=mat
        b=mat.node_tree.nodes.get('Principled BSDF')
        b.inputs['Emission Color'].default_value=(*c,1)
        b.inputs['Base Color'].default_value=(*c,1)
        b.inputs['Emission Strength'].default_value=2.3
scene.view_settings.look='AgX - Medium High Contrast'
def sun(power,c,p):
    bpy.ops.object.light_add(type='SUN',location=p)
    a=bpy.context.object;a.data.energy=power;a.data.color=c;a.data.angle=.16;look(a)
sun(4.1,(1,.9,.74),(4,-2,5));sun(3.,(.59,.92,1.),(-5,3,2));sun(1.2,(.49,.71,1.),(2,5,-3))
bpy.ops.object.camera_add()
cam=bpy.context.object;scene.camera=cam
cam.data.type='ORTHO';cam.data.clip_end=3200;cam.data.ortho_scale=310
cam.location=(439,291,423)
look(cam,(-26,-10,4))
out=root/'Content/Portraits'
out.mkdir(exist_ok=True,parents=True)
scene.render.filepath=str(out/'SkyTithe.png')
bpy.ops.render.render(write_still=True)

