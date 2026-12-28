"""Run with the authored Cistern.blend as input, in background mode."""
import bpy,sys
from mathutils import Vector
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Cistern import *
s=bpy.context.scene
s.frame_set(1)
s.world=bpy.data.worlds.new('Salt air');s.world.color=(.25,.34,.52)
s.render.engine='CYCLES'
s.cycles.device='CPU';s.cycles.samples=9;s.cycles.use_denoising=True;s.cycles.max_bounces=3
s.render.resolution_x=1088;s.render.resolution_y=536;s.render.resolution_percentage=100
s.render.film_transparent=True
s.view_settings.view_transform='AgX'
s.view_settings.look='AgX - Medium High Contrast'
s.render.image_settings.color_mode='RGBA'
cam=s.camera
cam.data.type='PERSP';cam.data.lens=46
for name,pos,power,col,size in [
        ('Key',(817,-745,1195),54300000,(1,.9,.71),712),
        ('Bounce',(724,1441,307),22400000,(.42,.7,1),780),
        ('Face',(41,-2191,84),23500000,(.74,.85,1),1732),
        ('Gold',(-1183,-647,156),22400000,(1,.42,.14),305),
        ('Rim',(-673,1103,1071),43500000,(.2,.75,1),421)]:
    l=bpy.data.lights.new(name,'AREA');l.energy=power;l.color=col;l.size=size
    o=bpy.data.objects.new(name,l);s.collection.objects.link(o)
    o.location=Vector((0,0,180))+Vector(pos);o.rotation_euler=(-Vector(pos)).to_track_quat('-Z','Y').to_euler()
def render(i,kind):
    low='--draft' in sys.argv
    if kind=='hero':
        for obj in s.objects:
            if obj.type=='MESH':obj.hide_render=True
        for asset in ['base','rotor']:
            obj=bpy.data.objects[filename(i,asset)]
            obj.hide_render=False;obj.location.y=0
        s.view_settings.exposure=-.68 if i else -.24
        aim=Vector((0,0,432))
        cam.location=aim+Vector((1488,-445,263) if i else (1450,-420,189))
        cam.rotation_euler=(aim-cam.location).to_track_quat('-Z','Y').to_euler()
        s.render.resolution_x=792;s.render.resolution_y=946
        scene=s
    else:
        scene=bpy.data.scenes[titles[i]]
        scene.camera=bpy.data.objects[kind+' | '+str(i)]
        scene.frame_set(26)
    if low:
        scene.render.resolution_percentage=36
        scene.cycles.samples=2
    scene.render.filepath=str(HERE/(('Draft' if low else 'Cistern_')+kind+str(i)+'.png'))
    bpy.ops.render.render(write_still=True,scene=scene.name)
for item in sys.argv[sys.argv.index('--')+1:]:
    if not item.startswith('--'):render(int(item[-1]),item[:-1])
