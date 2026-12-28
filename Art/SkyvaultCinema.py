"""Run with the authored Skyvault.blend as input, in background mode."""
import bpy,sys
from mathutils import Vector
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Skyvault import *
s=bpy.context.scene
s.frame_set(1)
s.world=bpy.data.worlds.new('Salt air');s.world.color=(.25,.34,.52)
s.render.engine='CYCLES'
s.cycles.device='CPU';s.cycles.samples=5;s.cycles.use_denoising=True;s.cycles.max_bounces=3
s.render.resolution_x=1088;s.render.resolution_y=536;s.render.resolution_percentage=100
s.render.film_transparent=True
s.view_settings.view_transform='AgX'
s.view_settings.look='AgX - Medium High Contrast'
s.render.image_settings.color_mode='RGBA'
cam=s.camera
cam.data.type='PERSP';cam.data.lens=50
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
    for obj in bpy.data.objects:
        if obj.type=='MESH':obj.hide_render=True
    for asset in {'hero':['base','rotor'],'gate':['portal','awning','console']}.get(kind,[kind]):
        obj=bpy.data.objects[filename(i,asset)];obj.hide_render=False
        obj.location.y=0
        if kind=='gate':
            obj.location.z+=635 if asset!='awning' else 646
            if asset=='console':obj.location.y=-176
        elif kind!='hero':obj.location.z=0
    if kind=='hero':
        aim=Vector((0,0,459));cam.location=aim+Vector((1370,-842,204))
        s.render.resolution_x=622;s.render.resolution_y=726
    else:
        aim=Vector((0,0,276));cam.location=aim+Vector((1371,-376,154))
        s.render.resolution_x=810;s.render.resolution_y=614
    cam.rotation_euler=(aim-cam.location).to_track_quat('-Z','Y').to_euler()
    s.render.filepath=str(HERE/('Skyvault_'+kind+str(i)+'.png'))
    bpy.ops.render.render(write_still=True)
for item in sys.argv[sys.argv.index('--')+1:]:render(int(item[-1]),item[:-1])

