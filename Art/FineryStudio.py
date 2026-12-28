"""Create the Finery master and orthographic UI plates from the same quantized meshes."""
import bpy,sys,argparse
from math import radians,sin,cos
from pathlib import Path
from mathutils import Vector,Matrix
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
import Finery as F
parser=argparse.ArgumentParser()
parser.add_argument('--blend',action='store_true')
parser.add_argument('--proof',action='store_true')
parser.add_argument('--spin',action='store_true')
parser.add_argument('--samples',type=int)
parser.add_argument('ids',nargs='*',type=int)
args=parser.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else [])
dest=HERE.parent/('QA' if args.proof or args.spin else 'Content/Portraits')
dest.mkdir(exist_ok=True,parents=True)
size=172 if args.spin else 230 if args.proof else 740
samples=args.samples or (4 if args.spin or args.proof else 15)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0

def rgb(code):
    return tuple((i/255.)**2.2 for i in bytes.fromhex(code))
def finish(k,name):
    label=F.SETS[k]+' | '+name
    if label in bpy.data.materials:return bpy.data.materials[label]
    surface=bpy.data.materials.new(label)
    if not surface.node_tree:surface.use_nodes=True
    light=name=='lamp'
    c=rgb(F.GLOWS[k] if light else F.PALETTES[k][name])
    kind={
        'lining':(.12,.56),'iron':(.64,.38),'enamel':(.42,.29),'edge':(.49,.29),
        'brass':(.81,.32),'gilt':(.84,.24),'silk':(.31,.37),'stone':(.31,.21),
        'pearl':(.35,.32),'lamp':(.08,.23)
    }
    metal,rough=kind[name]
    surface.diffuse_color=(*c,1)
    surface.metallic=metal;surface.roughness=rough
    tree=surface.node_tree
    b=tree.nodes.get('Principled BSDF')
    b.inputs['Base Color'].default_value=(*c,1)
    b.inputs['Roughness'].default_value=rough
    b.inputs['Metallic'].default_value=metal
    if name in ('enamel','stone','pearl'):
        b.inputs['Coat Weight'].default_value=.41
        b.inputs['Coat Roughness'].default_value=.23
    if light or name=='stone':
        b.inputs['Emission Color'].default_value=(*c,1)
        b.inputs['Emission Strength'].default_value=2.46 if light else .28
    if not light:
        tc=tree.nodes.new('ShaderNodeTexCoord');tc.location=(-980,170)
        noise=tree.nodes.new('ShaderNodeTexNoise');noise.location=(-765,180)
        noise.inputs['Scale'].default_value=20. if name=='lining' else 12.
        noise.inputs['Detail'].default_value=2.5
        noise.inputs['Roughness'].default_value=.68
        tree.links.new(tc.outputs['Object'],noise.inputs['Vector'])
        roughmix=tree.nodes.new('ShaderNodeMapRange');roughmix.location=(-405,160)
        roughmix.inputs['To Min'].default_value=rough-.093
        roughmix.inputs['To Max'].default_value=rough+.093
        tree.links.new(noise.outputs['Fac'],roughmix.inputs['Value'])
        tree.links.new(roughmix.outputs['Result'],b.inputs['Roughness'])
        bump=tree.nodes.new('ShaderNodeBump');bump.location=(-370,-170)
        bump.inputs['Strength'].default_value=.18 if name!='lining' else .35
        bump.inputs['Distance'].default_value=.006 if name!='lining' else .007
        tree.links.new(noise.outputs['Fac'],bump.inputs['Height'])
        tree.links.new(bump.outputs['Normal'],b.inputs['Normal'])
    return surface
def make(item):
    group=bpy.data.collections.new(item.label)
    group['catalogue']=item.idx
    group['bounds_cm']=item.dim
    group['faces']=item.faces
    for label in dict.fromkeys(a for a,_,_,_ in item.order):
        verts=[];colors=[];faces=[];inks=[]
        for g,m,v,f in item.order:
            if g!=label:continue
            if m not in inks:inks.append(m)
            colors.extend([inks.index(m)]*len(f))
            off=len(verts)
            faces.extend((a+off,b+off,c+off)for a,b,c in f)
            verts.extend(v)
        mesh=bpy.data.meshes.new(label)
        mesh.from_pydata(verts,[],faces)
        for ink in inks:mesh.materials.append(finish(item.set,ink))
        mesh.polygons.foreach_set('material_index',colors)
        mesh.update()
        assert not mesh.validate(verbose=True),item.label
        obj=bpy.data.objects.new(label,mesh);group.objects.link(obj)
    return group
def stage(scene):
    scene.render.engine='CYCLES';scene.cycles.device='CPU'
    scene.render.threads_mode='FIXED';scene.render.threads=1
    scene.cycles.samples=samples
    scene.cycles.use_denoising=True;scene.cycles.seed=88
    scene.cycles.max_bounces=3;scene.cycles.diffuse_bounces=1;scene.cycles.glossy_bounces=2
    scene.cycles.sample_clamp_indirect=4
    scene.render.resolution_x=scene.render.resolution_y=size
    scene.render.resolution_percentage=100
    scene.render.image_settings.file_format='PNG';scene.render.image_settings.color_mode='RGBA'
    scene.render.film_transparent=True
    scene.world=bpy.data.worlds.new('Cloud')
    scene.world.color=(.19,.238,.36)
    scene.unit_settings.system='METRIC';scene.unit_settings.scale_length=.01
    scene.view_settings.view_transform='AgX';scene.view_settings.look='AgX - Medium High Contrast'
    scene.view_settings.exposure=-.16
def camera(sc):
    data=bpy.data.cameras.new('Orthographic')
    data.type='ORTHO';data.clip_start=.05;data.clip_end=2000
    lens=bpy.data.objects.new('Orthographic',data);sc.collection.objects.link(lens)
    sc.camera=lens
    return lens
def boxlight(sc,p,w,h,energy,c):
    d=bpy.data.lights.new('Light strip','AREA')
    d.shape='RECTANGLE';d.size=w;d.size_y=h;d.energy=energy;d.color=c
    o=bpy.data.objects.new('Light strip',d);sc.collection.objects.link(o)
    o.location=p;o.rotation_euler=(-Vector(p)).to_track_quat('-Z','Y').to_euler()
def lights(sc):
    boxlight(sc,(16,-4,1),8,17,1360,(1,.83,.73))
    boxlight(sc,(14,-9,16),13,6,4380,(1,.79,.58))
    boxlight(sc,(10,13,6),7,18,2820,(.38,.63,1))
    boxlight(sc,(-6,3,14),14,3.5,5980,(1,.83,.6))
    boxlight(sc,(-7,-9,4),4,14,3120,(.26,.68,1))
    boxlight(sc,(-8,11,-5),6,11,2540,(1,.48,.21))
    boxlight(sc,(7,-7,-10),16,3,1050,(.55,.73,1))
def instance(sc,group):
    obj=bpy.data.objects.new(group.name,None)
    obj.instance_type='COLLECTION';obj.instance_collection=group
    obj.empty_display_type='PLAIN_AXES';obj.empty_display_size=.25
    sc.collection.objects.link(obj)
    return obj
def frame(cam,item,ob,spin=None):
    piece=item.piece
    pitch=radians([12,24,30,15][piece])
    yaw=radians([-15,-29,-18,-24][piece])
    tilt=radians([-8,-12,-6,8][piece])
    if spin is not None:
        yaw=radians(spin)
        tilt=0
    ray=Vector((cos(yaw)*cos(pitch),sin(yaw)*cos(pitch),sin(pitch)))
    axis=(-ray).to_track_quat('-Z','Y').to_matrix()@Matrix.Rotation(tilt,3,'Z')
    k=10./max(item.dim)
    ob.scale=(k,)*3
    world=axis.transposed()
    pts=[world@(Vector(p)*k) for _,m,v,f in item.order for p in v]
    lo=Vector(map(min,zip(*pts)));hi=Vector(map(max,zip(*pts)))
    mid=(lo+hi)*.5
    cam.matrix_world=Matrix.Translation(axis@Vector((mid.x,mid.y,35)))@axis.to_4x4()
    cam.data.ortho_scale=max(hi.x-lo.x,hi.y-lo.y)/.871
    if spin is not None:cam.data.ortho_scale=16.
def render(ids):
    studio=bpy.context.scene;studio.name='Inlay lightbox'
    stage(studio);cam=camera(studio);lights(studio)
    for idx in ids:
        item=F.model(idx);g=make(item)
        ob=instance(studio,g)
        for spin in ([-20,52,131,203] if args.spin else [None]):
            frame(cam,item,ob,spin)
            stem=f'Spin{idx}_{spin}' if args.spin else f'Proof{idx}' if args.proof else f'Inlay{idx}'
            studio.render.filepath=str(dest/(stem+'.png'))
            bpy.ops.render.render(write_still=True)
        bpy.data.objects.remove(ob,do_unlink=True)
def master():
    scene=bpy.context.scene;scene.name='Finery gallery'
    stage(scene)
    scene.render.resolution_x=1750;scene.render.resolution_y=1350
    scene.render.film_transparent=False
    scene.world.color=(.018,.031,.063)
    studio=bpy.data.scenes.new('Casting bench')
    stage(studio);cam=camera(studio);lights(studio)
    studio.frame_start=1;studio.frame_end=24
    for idx in range(24):
        item=F.model(idx);item.export()
        g=make(item)
        # Keep source meshes editable directly in the gallery. Linked bench
        # instances subtract the collection offset to rotate about local zero.
        scene.collection.children.link(g)
        g.instance_offset=(0,(item.set-2.5)*36,(1.5-item.piece)*38.0)
        for body in g.objects:
            body.location=g.instance_offset
            body['signal_hex']=F.GLOWS[item.set]
            body['mesh_basename']='inlay'+str(idx)
        ob=instance(studio,g)
        frame(cam,item,ob)
        for at,on in [(idx,False),(idx+1,True),(idx+2,False)]:
            ob.hide_render=ob.hide_viewport=not on
            for name in ('hide_viewport','hide_render'):ob.keyframe_insert(data_path=name,frame=at)
        for name in ('location','rotation_euler'):cam.keyframe_insert(data_path=name,frame=idx+1)
        cam.data.keyframe_insert(data_path='ortho_scale',frame=idx+1)
        studio.timeline_markers.new(g.name,frame=idx+1)
    studio.frame_set(1)
    studio.render.filepath='//../QA/Bench'
    show=camera(scene)
    scene.render.filepath='//../QA/Gallery.png'
    show.location=(355,-34,130)
    show.rotation_euler=(-show.location).to_track_quat('-Z','Y').to_euler()
    show.data.ortho_scale=233
    boxlight(scene,(157,-56,132),260,128,510000,(1,.8,.64))
    boxlight(scene,(99,148,15),87,240,365000,(.48,.75,1))
    boxlight(scene,(-152,18,103),240,98,470000,(.5,.9,1))
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            area.spaces.active.region_3d.view_perspective='CAMERA'
            area.spaces.active.shading.color_type='MATERIAL'
    for path in ('Finery.py','FineryStudio.py'):bpy.data.texts.load(str(HERE/path),internal=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'Finery.blend'))
if args.blend:master()
else:render(args.ids or range(24))
