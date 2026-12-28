"""Render one or more CPU stills in the keyed scene, e.g. -- 0.290 1.190 2.320."""
import bpy,sys
from pathlib import Path
from mathutils import Vector
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from CustodianPose import *
args=sys.argv[sys.argv.index('--')+1:]
small='--proof' in args
s=bpy.context.scene
s.world=bpy.data.worlds.new('Dawn');s.world.color=(.22,.24,.32)
s.render.engine='CYCLES';s.cycles.device='CPU';s.cycles.samples=4 if small else 9
s.cycles.use_denoising=True;s.cycles.max_bounces=3;s.cycles.use_adaptive_sampling=False
s.render.resolution_x=s.render.resolution_y=500 if small else 960;s.render.resolution_percentage=100
s.render.film_transparent=True;s.render.image_settings.color_mode='RGBA'
s.view_settings.view_transform='AgX';s.view_settings.look='AgX - Medium High Contrast'
lights=[]
for name,p,power,col,radius in [
        ('Daylight',(410,-406,514),3970000,(1,.9,.75),308),
        ('Ice',(385,425,122),2160000,(.47,.74,1),228),
        ('Under',(430,-153,-254),740000,(.59,.79,1),240),
        ('Fire',(-274,-257,277),2110000,(1,.35,.14),141),
        ('Rim',(-327,357,272),3580000,(.19,.91,1),169)]:
    light=bpy.data.lights.new(name,'AREA');light.energy=power;light.color=col;light.size=radius
    ob=bpy.data.objects.new(name,light);s.collection.objects.link(ob)
    lights.append((ob,Vector(p)));ob.rotation_euler=(-Vector(p)).to_track_quat('-Z','Y').to_euler()
def render(i,f):
    s.frame_set(f)
    objects=[ob for ob in s.objects if ob.type=='MESH']
    for ob in objects:ob.hide_render=not ob.name.startswith(str(i)+'_')
    axis=Vector((1,-.41 if f<313 else .48,.09 if f<313 else .21)).normalized()
    r=(-axis).to_track_quat('-Z','Y')
    points=np.concatenate([a for _,_,a in posed(i,f-1)]).reshape((-1,3))
    points[:,1]+=(1-i)*968
    bb=points@np.array(r.to_matrix())
    aim=r@Vector((bb.max(axis=0)+bb.min(axis=0))*.5)
    cam=s.camera;cam.location=aim+axis*1253;cam.rotation_euler=r.to_euler()
    cam.data.ortho_scale=float(np.ptp(bb[:,:2],axis=0).max()*1.093)
    for ob,p in lights:ob.location=aim+p
    s.render.filepath=str(HERE/(('Proof' if small else 'Custodian')+CAST[i].replace(' ','')+str(f)+'.png'))
    bpy.ops.render.render(write_still=True)
for pair in args:
    if pair!='--proof':render(*map(int,pair.split('.')))
