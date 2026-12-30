"""Blender 5.3 portrait capture. Open Operators48.blend, then run this file.
-- [Name ...] [--test] renders the named pilots or all 26. Add --resume to
skip completed portraits. Rendering never changes the source scene on disk.
"""
from pathlib import Path
import sys,math,bpy
from mathutils import Vector
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from OperatorRoster import ROOT,PROOF,ROSTER
args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
test='--test' in args
full='--full' in args
output=PROOF/'portraits' if test or full else ROOT/'Content/Portraits'
output.mkdir(parents=True,exist_ok=True)
pilots=[p for p in ROSTER if p.name in args] or ROSTER
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.cycles.device='CPU'
scene.render.threads_mode='FIXED'
scene.render.threads=3
scene.cycles.use_denoising=True
scene.cycles.samples=4 if test else 12
scene.cycles.max_bounces=4
scene.cycles.diffuse_bounces=2
scene.cycles.glossy_bounces=2
scene.cycles.use_adaptive_sampling=True
scene.cycles.adaptive_threshold=.08
scene.render.image_settings.file_format='PNG'
scene.render.image_settings.color_mode='RGBA'
scene.render.film_transparent=True
scene.render.resolution_x=1120
scene.render.resolution_y=1280
scene.render.resolution_percentage=50 if test else 100
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
scene.view_settings.exposure=.34
scene.world.color=(.31,.35,.48)
camera=scene.camera
fixtures=[]
for label,pos,power,tint,radius in [
  ('Dawn',(145,-88,161),593000,(1.,.89,.74),161),
  ('Fill',(93,168,84),367000,(.52,.79,1.),144),
  ('Edge',(-118,39,146),731000,(.21,.82,.95),95),
  ('Low',(-77,-138,43),534000,(1.,.51,.24),65),
  ('Bounce',(122,18,-95),137000,(.59,.64,.87),124)]:
    light=bpy.data.lights.new(label,'AREA')
    light.energy=power;light.color=tint;light.shape='DISK';light.size=radius
    item=bpy.data.objects.new(label,light)
    scene.collection.objects.link(item)
    fixtures.append((item,Vector(pos)))
for p in pilots:
    path=output/(p.name+('_full' if full else '')+'.png')
    if '--resume' in args and path.is_file() and path.stat().st_size>50000:continue
    for group in scene.collection.children:
        group.hide_render=not group.name.startswith(str(p.i)+' /')
        if group.hide_render:continue
        for obj in group.objects:
            if obj.type=='EMPTY':root=obj;continue
            j=obj['joint']
            obj.hide_render=(j>=18 if full else 11<=j<=17 or j>=19)
            if j==18:
                obj.hide_set(full)
                obj.location=(0.,0.,138.08)
    frame=(114+(p.i%9) if full else 7+(p.i*17)%70)
    scene.frame_set(frame)
    focus=Vector(root.location)+Vector((0,-1.3,89. if full else 129.))
    side=.43 if p.helm in (0,2,5,7,9) else -.06
    camera.location=focus+Vector((730.,730*side,43.))
    camera.rotation_euler=(focus-camera.location).to_track_quat('-Z','Y').to_euler()
    camera.data.type='ORTHO'
    # Fit all visible extremities, including the most extended shoulder,
    # the rotating tool and the stand. Preserve a small alpha border.
    bpy.context.view_layer.update()
    view=camera.matrix_world.inverted()
    points=[(view@obj.matrix_world)@v.co for obj in root.users_collection[0].objects
            if obj.type=='MESH' and not obj.hide_render for v in obj.data.vertices]
    x,y=[(min(q[axis] for q in points),max(q[axis] for q in points)) for axis in (0,1)]
    camera.location+=camera.rotation_euler.to_matrix()@Vector((sum(x)*.5,sum(y)*.5,0.))
    camera.data.ortho_scale=max((x[1]-x[0])*8./7.,y[1]-y[0])*1.125
    for obj,offset in fixtures:
        obj.location=focus+offset
        obj.rotation_euler=(focus-obj.location).to_track_quat('-Z','Y').to_euler()
    print('Capturing',p.name,p.power,'frame',frame,flush=True)
    scene.render.filepath=str(path)
    bpy.ops.render.render(write_still=True)
print('Portrait output',output)
