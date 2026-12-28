"""Build portrait coins from the same raised ornament carried by the thermal lamp."""
import bpy,sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from SkyvaultStudio import *
bpy.ops.wm.read_factory_settings(use_empty=True)
s=bpy.context.scene
s.world=bpy.data.worlds.new('Sky');s.world.color=(.22,.3,.41)
s.render.engine='CYCLES';s.cycles.device='CPU';s.cycles.samples=8;s.cycles.max_bounces=2;s.cycles.use_denoising=True
s.render.threads_mode='FIXED';s.render.threads=1
s.render.resolution_x=s.render.resolution_y=512;s.render.resolution_percentage=100
s.render.image_settings.color_mode='RGBA';s.render.film_transparent=True
s.view_settings.look='AgX - Medium High Contrast'
def point(tag,source,p):
    ob=bpy.data.objects.new(tag,source);s.collection.objects.link(ob)
    ob.location=p;ob.rotation_euler=(Vector((0,0,3))-Vector(p)).to_track_quat('-Z','Y').to_euler()
    return ob
cam=bpy.data.cameras.new('Medallion');cam.type='ORTHO';cam.ortho_scale=70
s.camera=point('Study',cam,(160,-27,22))
for tag,p,power,color,size in [('Sun',(66,-53,71),105000,(1,.84,.64),59),('Moon',(32,96,44),86700,(.67,.79,1),39),('Sky',(-24,-23,48),65000,(1,.77,.48),37),('Return',(62,24,-56),39000,(.65,.88,1),33)]:
    l=bpy.data.lights.new(tag,'AREA');l.energy=power;l.color=color;l.size=size
    point(tag,l,p)
folder=OUT.parent/'Portraits';folder.mkdir(exist_ok=True,parents=True)
for i in range(4):
    if '--last' in sys.argv and i<3:continue
    n=filename(i,'medal');part(n);medallion(i,standalone=True)
    ob=mount(n,models[n]);s.collection.objects.link(ob)
    s.render.filepath=str(folder/('Skyvault%d.png'%i))
    bpy.ops.render.render(write_still=True)
    ob.hide_render=True


