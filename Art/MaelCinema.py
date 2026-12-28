import bpy,sys
from pathlib import Path
from mathutils import Vector
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from MaelPose import *
s=bpy.context.scene
s.world=bpy.data.worlds.new('Twilight');s.world.color=(.17,.24,.36)
s.render.engine='CYCLES';s.cycles.device='CPU';s.cycles.samples=8;s.cycles.use_denoising=True;s.cycles.max_bounces=3
s.render.resolution_x=884;s.render.resolution_y=824;s.render.resolution_percentage=100
s.render.film_transparent=True;s.render.image_settings.color_mode='RGBA'
s.view_settings.view_transform='AgX';s.view_settings.look='AgX - Medium High Contrast'
lights=[]
for name,pos,power,col,size in [
        ('Key',(268,-285,318),2130000,(1,.89,.72),193),
        ('Bounce',(316,390,162),1450000,(.42,.72,1),210),
        ('Face',(269,-124,-54),392000,(.59,.79,1),140),
        ('Fire',(-264,-181,132),1510000,(1,.27,.09),87),
        ('Rim',(-213,260,219),2740000,(.24,.87,1),151)]:
    l=bpy.data.lights.new(name,'AREA');l.energy=power;l.color=col;l.size=size
    o=bpy.data.objects.new(name,l);s.collection.objects.link(o)
    lights.append((o,Vector(pos)));o.rotation_euler=(-Vector(pos)).to_track_quat('-Z','Y').to_euler()
def render(i,f):
    s.frame_set(f)
    scene=[ob for ob in bpy.data.objects if ob.type=='MESH']
    for ob in scene:ob.hide_render=not ob.name.startswith(str(i)+'_')
    pts=[ob.matrix_world@Vector(q) for ob in scene if not ob.hide_render for q in ob.bound_box]
    d=Vector((1,-.38 if f<90 else .64,.08 if f<90 else .32)).normalized()
    r=(-d).to_track_quat('-Z','Y')
    bb=[r.inverted()@v for v in pts]
    bounds=[(min(v),max(v))for v in zip(*bb)]
    aim=r@Vector(tuple(.5*(a+b)for a,b in bounds))
    cam=s.camera;cam.location=aim+d*930;cam.rotation_euler=r.to_euler()
    cam.data.ortho_scale=max((b-a)*(1.07 if j==0 else 1.16)for j,(a,b)in enumerate(bounds[:2]))
    for ob,p in lights:ob.location=aim+p
    s.render.filepath=str(HERE/(('MaelKraken'if i==0 else'MaelHydra')+str(f)+'.png'))
    bpy.ops.render.render(write_still=True)
for pair in sys.argv[sys.argv.index('--')+1:]:render(int(pair[0]),int(pair[1:]))

