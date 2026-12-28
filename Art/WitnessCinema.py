"""Cycles macro portraits for all seven of the articulated masks."""
from pathlib import Path
import sys,bpy
from mathutils import Vector
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from WitnessPose import *
args=sys.argv[sys.argv.index('--')+1:]
small='--proof' in args
out=ROOT/'QA' if small else ART
s=bpy.context.scene
s.world=bpy.data.worlds.new('Moonlit')
s.world.color=(.12,.15,.24)
s.render.engine='CYCLES';s.cycles.device='CPU'
s.cycles.samples=4 if small else 12
s.cycles.use_denoising=True;s.cycles.max_bounces=3;s.cycles.use_adaptive_sampling=False
s.render.resolution_x=350 if small else 728;s.render.resolution_y=350 if small else 728
s.render.resolution_percentage=100
s.render.film_transparent=True;s.render.image_settings.color_mode='RGBA'
s.view_settings.view_transform='AgX';s.view_settings.look='AgX - Medium High Contrast'
lights=[]
for name,p,power,col,radius in [
        ('Dawn',(158,-148,190),495000,(1,.84,.68),137),
        ('Echo',(153,193,14),303000,(.54,.81,1),101),
        ('Stained glass',(96,-22,-126),54000,(.50,.73,1),103),
        ('Lava',(-143,-126,99),589000,(1,.41,.18),89),
        ('River',(-69,137,164),616000,(.38,.99,1),82)]:
    light=bpy.data.lights.new(name,'AREA');light.energy=power;light.color=col;light.size=radius
    ob=bpy.data.objects.new(name,light);s.collection.objects.link(ob)
    lights.append((ob,Vector(p)));ob.rotation_euler=(-Vector(p)).to_track_quat('-Z','Y').to_euler()
def render(i,f):
    s.frame_set(f+1)
    for m,name in enumerate(FORMS):bpy.data.collections[name.title()].hide_render=m!=i
    axis=Vector((1,-.33 if i%2==0 else .31,.065)).normalized()
    aim=Vector((13,(i-3)*225,157+channels(i,f)[3]))
    cam=s.camera;cam.location=aim+axis*392
    cam.rotation_euler=(-axis).to_track_quat('-Z','Y').to_euler()
    cam.data.ortho_scale=96 if i!=5 else 104
    for ob,p in lights:ob.location=aim+p
    s.render.filepath=str(out/('Witness'+FORMS[i].title()+str(f)+'.png'))
    bpy.ops.render.render(write_still=True)
tasks=[a for a in args if a!='--proof']
if not tasks:tasks=['%d.17'%i for i in range(7)]
for pair in tasks:render(*map(int,pair.split('.')))
