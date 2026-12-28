"""Keeper Instruments. Blender background, CPU, one thread."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import KeeperInstruments as k
import bpy
import AuroraStage as studio
from mathutils import Vector
from math import radians
FILE=k.HERE/'KeeperInstruments.blend'
def setup(i,frames):
    gun,style,id,hue=k.FAMILIES[i]
    scene=bpy.data.scenes.new(str(id)+' '+style.title())
    scene.unit_settings.system='METRIC'
    scene.unit_settings.scale_length=.01
    scene.frame_start=1;scene.frame_end=121;scene.render.fps=60
    scene.render.threads_mode='FIXED';scene.render.threads=1
    scene.render.engine='CYCLES'
    scene.cycles.samples=12;scene.cycles.use_denoising=True;scene.cycles.device='CPU'
    scene.cycles.max_bounces=4
    scene.render.film_transparent=True
    scene.render.resolution_x=640;scene.render.resolution_y=400;scene.render.resolution_percentage=100
    scene.render.image_settings.file_format='PNG';scene.render.image_settings.color_mode='RGBA'
    scene.view_settings.view_transform='AgX'
    scene.view_settings.look='AgX - Medium High Contrast'
    scene.view_settings.exposure=.53
    scene.world=bpy.data.worlds.new('Mist '+str(id));scene.world.use_nodes=True
    scene.world.node_tree.nodes.get('Background').inputs[0].default_value=(.43,.55,.74,1)
    name='Frame %d'%id
    col=bpy.data.collections.new(name)
    scene.collection.children.link(col)
    root=studio.create(scene,style.title(),None,None,col)
    subjects={}
    for part in frames[0][1]:
        o=subjects[part]=studio.model(scene,col,part,root)
        for f,(t,pose) in enumerate(frames):
            if f and pose[part]==frames[0][1][part] and all(row[1][part]==pose[part] for row in frames):break
            p,r,visible=pose[part]
            studio.anim(o,p,r,frame=f+1 if any(row[1][part]!=pose[part]for row in frames) else None)
            if part.endswith('_mag'):
                o.hide_render=o.hide_viewport=not visible
                o.keyframe_insert(data_path='hide_render',frame=f+1)
                o.keyframe_insert(data_path='hide_viewport',frame=f+1)
        o['Runtime stem']=part
    for f,title in [(1,'Latched'),(11,'Impulse'),(17,'Wind'),(34,'Answer'),(62,'Reload'),(108,'Seat'),(121,'Rest')]:
        scene.timeline_markers.new(title,frame=f)
    center=Vector({1:(19,0,0),3:(26,0,0),5:(10,0,-1)}[i])
    s=.61 if i==5 else 1
    def light(vec,power,size,color,n):studio.light(scene,center+Vector(vec)*s,center,power*s*s,size*s,color,n)
    light((-33,-37,63),85680,38,(1,.94,.85),'Daybreak')
    light((47,31,39),134100,30,(.44,.76,1),'Sea rim')
    light((31,-16,-29),34200,21,(1,.51,.24),'Brass bounce')
    light((-39,14,18),66800,23,(1,.86,.7),'Fill')
    scene.frame_set(1)
    cam=scene.camera=studio.camera(scene,'Plate '+style,center+Vector({1:(-88,-130,41),3:(-104,-153,54),5:(-98,-79,34)}[i]),center,38)
    cam.rotation_euler.rotate_axis('Z',radians(-12))
    cam.data.type='ORTHO'
    # Fit projected corners to the portrait with a 5% perimeter.
    bpy.context.window.scene=scene
    bpy.context.view_layer.update()
    coords=[cam.matrix_world.inverted()@o.matrix_world@v.co for o in subjects.values()for v in o.data.vertices]
    x,y,z=zip(*coords)
    cam.location+=cam.matrix_world.to_quaternion()@Vector(((min(x)+max(x))/2,(min(y)+max(y))/2,0))
    cam.data.ortho_scale=max(max(x)-min(x),(max(y)-min(y))*1.6)*1.085
    target=Vector({1:(48,-5,9),3:(53,-10,5),5:(26,-5,6)}[i])
    studio.camera(scene,'Mechanism '+style,target+Vector((-22,-29,12)),target,54 if i==1 else 42)
    return scene
def create():
    k.build()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    original=bpy.context.scene
    frames=k.movie()
    for i in k.FAMILIES:setup(i,frames[i])
    bpy.data.scenes.remove(original)
    bpy.ops.wm.save_as_mainfile(filepath=str(FILE),compress=True)
def verify():
    bpy.ops.wm.open_mainfile(filepath=str(FILE))
    frames=k.movie()
    dest=k.HERE.parent/'Content/Portraits'
    dest.mkdir(exist_ok=True,parents=True)
    for i,(gun,style,id,hue) in k.FAMILIES.items():
        scene=bpy.data.scenes[str(id)+' '+style.title()]
        bpy.context.window.scene=scene
        parts={o['part']:o for o in scene.objects if 'part'in o}
        err=0.
        for f,(_,poses) in enumerate(frames[i]):
            scene.frame_set(f+1)
            for n,(p,r,vis) in poses.items():
                o=parts[n]
                assert o.hide_render!=vis,n
                for test in [(0,0,0),(26,3.3,0)]:
                    target=Vector(k.add(p,k.spin(test,r)))
                    err=max(err,(o.matrix_world@Vector(test)-target).length)
        print('Reopen',style,len(parts),'parts, 121 sampled poses, max distance',err,flush=True)
        assert err<.0001
        scene.frame_set(1)
        if '--render' in sys.argv or '--draft' in sys.argv:
            scene.render.filepath=str(dest/('Beacon%d.png'%id))
            if '--draft'in sys.argv:
                scene.cycles.samples=3;scene.render.resolution_percentage=75
                scene.render.filepath=str(k.HERE/(style+'.png'))
            bpy.ops.render.render(write_still=True,scene=scene.name)
        if '--detail'in sys.argv:
            scene.frame_set(17)
            scene.camera=scene.objects['Mechanism '+style]
            scene.render.filepath=str(k.HERE/('Keeper'+style.title()+'.png'))
            bpy.ops.render.render(write_still=True,scene=scene.name)
if __name__=='__main__':
    if '--existing' not in sys.argv:create()
    verify()
