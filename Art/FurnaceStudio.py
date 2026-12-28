"""Blender 5.3 editable scene, animated gauges, studio camera and portrait lights."""
from pathlib import Path
import bpy,sys,math
from mathutils import Vector
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from FurnaceFigures import *

blendfile=HERE/'Furnace.blend'
def mat(i,key):
    label=roster[i]+' / '+key.title()
    if label in bpy.data.materials:return bpy.data.materials[label]
    m=bpy.data.materials.new(label)
    raw=list(bytes.fromhex(colors(i)[key]))
    m['rgb']=raw
    display=bytes.fromhex(colors(i)['lamp']) if key=='pulse' else raw
    c=tuple((v/255)**2.2 for v in display)+(1,)
    m.diffuse_color=c
    if not m.node_tree:m.use_nodes=True
    tree=m.node_tree
    bs=tree.nodes.get('Principled BSDF')
    bs.inputs['Base Color'].default_value=c
    metal=key in ('metal','silver','steel','gold','shell','edge')
    glass=key in ('glass','light')
    glow=key in ('lamp','pulse')
    soft=key in ('ink','dark')
    m.metallic=.82 if metal else .21 if glass else .05 if soft else .36
    m.roughness=.26 if glass else .36 if metal else .61 if soft else .41
    bs.inputs['Metallic'].default_value=m.metallic
    bs.inputs['Roughness'].default_value=m.roughness
    if not soft:
        bs.inputs['Coat Weight'].default_value=.67 if glass else .14
        bs.inputs['Coat Roughness'].default_value=.16 if glass else .31
    if glow:
        bs.inputs['Emission Color'].default_value=c
        bs.inputs['Emission Strength'].default_value=1.82
    if not soft and not glow:
        edge=tree.nodes.new('ShaderNodeBevel')
        edge.location=(-325,-134);edge.samples=3
        edge.inputs['Radius'].default_value=.085 if glass else .118 if metal else .175
        tree.links.new(edge.outputs['Normal'],bs.inputs['Normal'])
    if not glow and not glass:
        noise=tree.nodes.new('ShaderNodeTexNoise')
        noise.location=(-801,341)
        noise.inputs['Scale'].default_value=88 if soft else 191
        noise.inputs['Detail'].default_value=3.78
        rough=tree.nodes.new('ShaderNodeMapRange')
        rough.location=(-541,366)
        rough.inputs['To Min'].default_value=m.roughness-.13
        rough.inputs['To Max'].default_value=m.roughness+.16
        tree.links.new(noise.outputs['Fac'],rough.inputs['Value'])
        tree.links.new(rough.outputs['Result'],bs.inputs['Roughness'])
    return m
def partmesh(i,key,parent,col,items):
    verts=[];faces=[];groups={};slots=[];ids=[]
    for label,m,pts,polys in items:
        v=len(verts);verts+=pts
        groups.setdefault(label,[]).extend(range(v,len(verts)))
        if m not in slots:slots.append(m)
        for f in polys:
            for k in range(1,len(f)-1):
                faces.append((v+f[0],v+f[k],v+f[k+1]))
                ids.append(slots.index(m))
    g=bpy.data.meshes.new(key)
    g.from_pydata(verts,[],faces)
    assert not g.validate(),key
    for tag in slots:g.materials.append(mat(i,tag))
    g.polygons.foreach_set('material_index',ids);g.update()
    o=bpy.data.objects.new(key,g)
    col.objects.link(o)
    for label,indices in groups.items():o.vertex_groups.new(name=label).add(indices,1,'REPLACE')
    o.parent=parent
    o['source']=key+'.tri'
    return o

from FurnaceMotion import *
from mathutils import Quaternion
labels=['Flight Deck','Pursuit','Discharge']
def scene_name(i,m):return roster[i]+' | '+labels[m]
frames=[240,42,66]
def frame(i,m):return 1+round(frames[m]*[.304,.094,.405][m])
def setup(s,i,m):
    s.render.engine='CYCLES';s.cycles.device='CPU';s.render.threads_mode='FIXED';s.render.threads=1
    s.cycles.use_denoising=True;s.cycles.samples=12
    s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
    s.render.fps=50;s.render.film_transparent=True
    s.render.image_settings.file_format='PNG';s.render.image_settings.color_mode='RGBA'
    s.render.resolution_x=1008;s.render.resolution_y=1152
    s.render.resolution_percentage=100
    s.view_settings.view_transform='AgX';s.view_settings.look='AgX - Medium High Contrast'
    s.world=bpy.data.worlds.new('Soft fill')
    s.world.color=(.18,.21,.29)
    cam=bpy.data.cameras.new('Portrait')
    ob=bpy.data.objects.new(cam.name,cam);s.collection.objects.link(ob)
    origin=Vector((3,-7.1 if i else -5.2,-6.5))if not m else Vector((10 if m==1 else 35,-3 if m==1 else -14,90))
    ob.location=origin+Vector((610,175 if i else 151,77) if not m else ((339,507,104) if m==1 else (324,517,164)))
    ob.rotation_euler=(origin-ob.location).to_track_quat('-Z','Y').to_euler()
    cam.type='ORTHO';cam.ortho_scale=(177 if i else 162) if not m else 240;cam.clip_end=2000
    s.camera=ob
    for name,location,energy,color,size in [
          ('Softbox',(145,-89,141),641000,(1,.89,.8) if i else (.86,.92,1),127),
          ('Spill',(80,164,57),371000,(.5,.71,1),126),
          ('Edge',(-108,36,116),772000,(.22,.88,.89) if i else (.29,.56,1),89),
          ('Kicker',(-62,-138,42),496000,(1,.5,.15) if i else (1,.39,.13),48),
          ('Bounce',(138,4,-98),152000,(.56,.61,.8),127)]:
        d=bpy.data.lights.new(name,'AREA')
        d.energy=energy;d.color=color;d.shape='DISK';d.size=size
        o=bpy.data.objects.new(name,d);s.collection.objects.link(o)
        o.location=origin+Vector(location);o.rotation_euler=(origin-o.location).to_track_quat('-Z','Y').to_euler()
    if m:
        d=bpy.data.lights.new('Ankle bounce','AREA')
        d.energy=33200;d.color=(.46,.81,1.);d.size=76
        o=bpy.data.objects.new('Ankle bounce',d)
        s.collection.objects.link(o)
        o.location=Vector((-71,51,8))
        o.rotation_euler=(Vector((0,0,16))-o.location).to_track_quat('-Z','Y').to_euler()
def payload():
    s=bpy.data.scenes.new('Recovery disc and mobile battery')
    setup(s,1,1)
    s.frame_start=1;s.frame_end=150
    s.camera.data.ortho_scale=229.
    s.camera.location=(329,425,281)
    s.camera.rotation_euler=(Vector((0,0,80))-s.camera.location).to_track_quat('-Z','Y').to_euler()
    objs=[]
    for j,name in enumerate(['furnace_cart','furnace_turret','furnace_barrel','furnace_disc']):
        o=partmesh(themeof(name),name,objs[j-1] if j in (1,2) else None,s.collection,models[name])
        objs.append(o)
    car,turret,tube,disc=objs
    turret.location=(0,0,52)
    tube.location=(2,0,26)
    for t in range(151):
        u=t/150
        yaw,elevation,recoil=keypath(u,[(0,-23,7,0),(.37,8,41,0),(.445,8,41,0),(.49,8,47,1),(.6,8,38,0),(.73,18,27,0),(1,-23,7,0)])
        turret.rotation_euler.z=radians(yaw)
        tube.rotation_euler.y=radians(-elevation)
        disc.location=(-31,27,135+3.41*sin(tau*u))
        disc.rotation_euler=(0,radians(62),radians(62))
        # Spin around the local disc axis with the blade plane presented to the camera.
        disc.rotation_mode='QUATERNION'
        q=Quaternion((0,0,1),radians(62))@Quaternion((0,1,0),radians(62))@Quaternion((0,0,1),3*tau*u)
        disc.rotation_quaternion=q
        tube.location=sub((2,0,26),spin(quat(elevation),(8*recoil,0,0)))
        for piece,prop in ((disc,'rotation_quaternion'),(disc,'location'),(turret,'rotation_euler'),(tube,'rotation_euler'),(tube,'location')):
            piece.keyframe_insert(data_path=prop,frame=t+1)
    s.frame_set(54)
    return s
def create():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    base=bpy.context.scene
    for i in range(2):
        for m in range(3):
            s=base if not i and not m else bpy.data.scenes.new(scene_name(i,m))
            s.name=scene_name(i,m)
            setup(s,i,m)
            col=s.collection
            parts=[]
            for j,p in enumerate(parents[:18 if m else 11]):
                name=key(i,j)
                ob=partmesh(i,name,parts[p] if j else None,col,models[name])
                ob['socket']=j;ob.rotation_mode='QUATERNION'
                parts.append(ob)
            if not m:
                name=roster[i].lower()+'_stand'
                partmesh(i,name,None,col,models[name])
            n=frames[m];s.frame_start=1;s.frame_end=n
            for f in range(n+1):
                t=f/n
                local=list(sample(i,m,t))
                for ob,(p,q) in zip(parts,local):
                    ob.location=p;qt=Quaternion((q[3],*q[:3]))
                    if f and qt.dot(ob.rotation_quaternion)<0:qt.negate()
                    ob.rotation_quaternion=qt
                    ob.keyframe_insert(data_path='location',frame=f+1)
                    ob.keyframe_insert(data_path='rotation_quaternion',frame=f+1)
            for name,t in ([('Check',.33),('Pulse',.4)] if not m else [('Drive',.03),('Chase',.52)]if m==1 else [('Load',.3),('Release',.4),('Settle',.91)]):
                s.timeline_markers.new(name,frame=1+round(n*t))
            s.frame_set(frame(i,m))
    extras=bpy.data.scenes.new('Weapon pins')
    for n,k in enumerate(['juno','cairn']):
        ob=partmesh(themeof(k),k,None,extras.collection,models[k]);ob.location.y=14*n
    payload()
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            v=area.spaces.active;v.clip_end=5000
            v.region_3d.view_perspective='CAMERA';v.overlay.show_overlays=False
            v.shading.color_type='MATERIAL'
    bpy.ops.wm.save_as_mainfile(filepath=str(blendfile),compress=True)
def verify():
    bpy.ops.wm.open_mainfile(filepath=str(blendfile))
    assert set(models)=={ob['source'][:-4] for ob in bpy.data.objects if 'source' in ob}
    err=0
    for i in range(2):
        for m in range(3):
            s=bpy.data.scenes[scene_name(i,m)]
            bpy.context.window.scene=s
            print(s.name,len(s.objects))
            for f in range(0,frames[m]+1,2):
                s.frame_set(f+1)
                bpy.context.view_layer.update()
                targets=world(sample(i,m,f/frames[m]))
                for ob in s.objects:
                    if 'socket' not in ob:continue
                    t=targets[ob['socket']]
                    for a in (A,(3,2,15)):
                        err=max(err,(ob.matrix_world@Vector(a)-Vector(apply(t,a))).length)
            print("Running error",err)
            s.frame_set(frame(i,m))
    print('Scene readback max error cm',err)
    assert err<.001
    bpy.context.window.scene=bpy.data.scenes[scene_name(0,0)]
def render():
    POR.mkdir(parents=True,exist_ok=True)
    for i,m in ((0,0),(1,0),(0,1),(1,2)):
        if '--battery' in sys.argv:continue
        s=bpy.data.scenes[scene_name(i,m)]
        bpy.context.window.scene=s
        s.frame_set(frame(i,m))
        bpy.context.view_layer.update()
        name=roster[i]+(labels[m] if m else '')+'.png'
        if '--study' in sys.argv:
            s.render.resolution_percentage=32;s.cycles.samples=4
            target=HERE/('Test'+name)
        else:target=(HERE if m else POR)/name
        s.render.filepath=str(target)
        bpy.ops.render.render(write_still=True,scene=s.name)
    s=bpy.data.scenes['Recovery disc and mobile battery']
    bpy.context.window.scene=s
    s.frame_set(54)
    if '--study' in sys.argv:s.render.resolution_percentage=32;s.cycles.samples=4
    s.render.filepath=str(HERE/('TestBattery.png'if '--study'in sys.argv else 'FurnaceBattery.png'))
    bpy.ops.render.render(write_still=True,scene=s.name)
if __name__=='__main__':
    build();create();verify()
    if '--render' in sys.argv:render()

