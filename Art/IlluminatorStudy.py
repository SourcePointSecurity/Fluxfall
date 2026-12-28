"""Load Illuminator.blend and supply -- destination.png optional frame, weather (night / day)."""
from pathlib import Path
import sys,bpy
from mathutils import Vector
args=sys.argv[sys.argv.index('--')+1:]
sc=bpy.context.scene;sc.frame_set(int(args[1])if len(args)>1 else 44)
day=len(args)>2 and args[2]=='day'
assert len([o for o in sc.objects if o.type=='EMPTY' and o.animation_data])==15
def new(label,data):
    o=bpy.data.objects.new(label,data);sc.collection.objects.link(o);return o
for label,vec,color,power in [('Key',(1.25,-1.3,1.8),(1,.81,.65),5.05),('Rim',(-.55,.79,1.01),(.55,.85,1.),3.4),('Fill',(.89,.75,-.62),(.49,.75,1.),1.6)]:
    data=bpy.data.lights.new(label,'SUN');data.energy=power*(1.26 if day else 1);data.angle=.16;data.color=color
    o=new(label,data);o.rotation_euler=Vector(vec).to_track_quat('Z','Y').to_euler()
sc.world=bpy.data.worlds.new('Pier');sc.world.color=(.54,.72,.83)if day else (.033,.056,.106)
bpy.ops.mesh.primitive_plane_add(size=3000,location=(0,0,0))
m=bpy.data.materials.new('Jetty')
n=m.node_tree.nodes['Principled BSDF']
n.inputs['Base Color'].default_value=(.74,.85,.91,1.)if day else (.018,.034,.069,1.)
n.inputs['Roughness'].default_value=.66 if day else .49
bpy.context.object.data.materials.append(m)
cam=new('Bench',bpy.data.cameras.new('Study'));sc.camera=cam
cam.data.type='ORTHO';cam.data.ortho_scale=281;cam.data.clip_end=5000
eye=Vector((1,-.32,.22)).normalized()
cam.location=eye*786+Vector((0,0,36+(sc.frame_current-1)*.169))
cam.rotation_euler=eye.to_track_quat('Z','Y').to_euler()
sc.render.engine='CYCLES';sc.cycles.device='CPU';sc.cycles.samples=9;sc.cycles.use_denoising=True
sc.render.threads_mode='FIXED';sc.render.threads=1
sc.render.resolution_x=1250;sc.render.resolution_y=562;sc.render.resolution_percentage=100
sc.render.film_transparent=False;sc.view_settings.look='AgX - Medium High Contrast'
sc.render.image_settings.file_format='PNG';sc.render.image_settings.color_mode='RGB'
sc.render.filepath=str(Path(args[0]).resolve())
bpy.ops.render.render(write_still=True)
