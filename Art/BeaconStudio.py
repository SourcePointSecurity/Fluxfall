"""Blender 5.3 editable scene, animated gauges, studio camera and portrait lights."""
from pathlib import Path
import bpy,sys,math
from mathutils import Vector
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Beacon import *
import BeaconCheck
blend=HERE/'Beacon.blend'
def mat(i,key):
    label='Beacon'+' / '+key.title()
    if label in bpy.data.materials:return bpy.data.materials[label]
    m=bpy.data.materials.new(label)
    raw=list(bytes.fromhex(colors(i)[key]))
    m['rgb']=raw
    c=tuple((v/255)**2.2 for v in ([120,233,255]if key=="pulse" else raw))+(1,)
    m.diffuse_color=c
    if not m.node_tree:m.use_nodes=True
    tree=m.node_tree
    bs=tree.nodes.get('Principled BSDF')
    bs.inputs['Base Color'].default_value=c
    metal=key in ('steel','copper','jade','night')
    glass=key in ('glass','cup','nebula')
    glow=key in ('pulse',)
    soft=key in ('ink','dark')
    m.metallic=.82 if metal else .21 if glass else .05 if soft else .36
    m.roughness=.22 if glass else .36 if metal else .61 if soft else .34
    bs.inputs['Metallic'].default_value=m.metallic
    bs.inputs['Roughness'].default_value=m.roughness
    if not soft:
        bs.inputs['Coat Weight'].default_value=.81 if glass else .22
        bs.inputs['Coat Roughness'].default_value=.16 if glass else .31
    if glow:
        bs.inputs['Emission Color'].default_value=c
        bs.inputs['Emission Strength'].default_value=2.6 if key in ('rose','coal') else 1.34
    if not soft and not glow:
        edge=tree.nodes.new('ShaderNodeBevel')
        edge.location=(-325,-134);edge.samples=3
        edge.inputs['Radius'].default_value=.19 if glass else .39 if metal else .45
        tree.links.new(edge.outputs['Normal'],bs.inputs['Normal'])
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
def init():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    pref=bpy.context.preferences
    pref.filepaths.save_version=0
    pref.edit.use_global_undo=False
    s=bpy.context.scene
    s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01;s.unit_settings.length_unit='CENTIMETERS'
    s.frame_start=1;s.frame_end=240;s.render.fps=30
    s.render.threads_mode='FIXED';s.render.threads=2
    s.render.engine='CYCLES'
    s.cycles.device='CPU';s.cycles.samples=12;s.cycles.max_bounces=3;s.cycles.seed=247
    s.cycles.use_denoising=True
    s.render.resolution_x=1008;s.render.resolution_y=1152
    s.render.resolution_percentage=100
    s.render.image_settings.file_format='PNG'
    s.render.image_settings.color_mode='RGBA'
    s.render.film_transparent=True
    s.view_settings.view_transform='AgX'
    s.view_settings.look='AgX - Medium High Contrast';s.view_settings.exposure=.22
    s.world=bpy.data.worlds.new('Breakwater')
    s.world.color=(.105,.128,.18)

    return s
def collection(s,name):
    c=bpy.data.collections.new(name);s.collection.children.link(c);return c
def aim(o,p,t):
    o.location=p
    o.rotation_euler=(Vector(t)-Vector(p)).to_track_quat('-Z','Y').to_euler()
def studio(s):
    c=collection(s,'05   |   Breakwater')
    view=bpy.data.cameras.new('Stormwall')
    o=bpy.data.objects.new('Pilot',view)
    c.objects.link(o);s.camera=o
    aim(o,(391,-149,107),(0,0,108))
    view.lens=55;view.clip_end=5000
    for k,p,light,col,size in [('Dawn',(521,-520,593),12100000,(1,.74,.48),422),
                              ('Moon',(263,641,307),9800000,(.4,.72,1),314),
                              ('Rim',(-610,313,778),26600000,(1,.71,.43),320),
                              ('Kick',(-300,-468,40),8500000,(.3,.48,1),280)]:
        lamp=bpy.data.lights.new(k,'AREA')
        l=bpy.data.objects.new(k,lamp);c.objects.link(l);aim(l,p,(0,0,108))
        lamp.energy=light;lamp.color=col;lamp.shape='DISK';lamp.size=size

from BeaconPose import *
from mathutils import Euler
def euler(r):
    return Euler(tuple(radians(t)for t in (-r[2],-r[0],r[1])),'XYZ')
def node_name(n,s):return n.title()+(' L'if s<0 else ' R'if s>0 else '')
def present(scene):
    trays=[collection(scene,title)for title in ('01   |   Pilot house','02   |   Foundation','03   |   Rams','04   |   Fresnel signals')]
    nodes={}
    for n,s,p,r in pose(0):
        key='beacon_'+n
        parent=nodes.get(('arm'if n=='fist'else'lamp',s)) if n in ('fist','lens')else None
        idx={'hull':0,'leg':1,'arm':2,'fist':2,'lamp':3,'lens':3}[n]
        ob=partmesh(0,key,parent,trays[idx],models[key])
        ob.name=node_name(n,s)
        ob['component']=n;ob['side']=s
        nodes[(n,s)]=ob
        if n in ('hull','lens'):
            for j,m in enumerate(ob.data.materials):
                if tuple(m['rgb'])!=(255,53,92):continue
                look=m.copy();ob.data.materials[j]=look
                look.name=ob.name+' signal'
                bs=look.node_tree.nodes['Principled BSDF']
                events=[(1,'78e9ff',1.1),(44,'78e9ff',1),(78,'ffab34',1.34),(107,'ffab34',1.36)]
                z=123+int(s>0)*38
                events+= [(z-7,'fffdbd',2.1),(z,'fffdbd',4),(z+4,'fb672d',.65),(z+21,'ffab34',.9),(208,'78e9ff',1.22),(241,'78e9ff',1.1)]
                for f,col,k in events:
                    c=tuple((v/255)**2.2 for v in bytes.fromhex(col))+(1,)
                    for socket,val in [('Base Color',c),('Emission Color',c),('Emission Strength',k)]:
                        port=bs.inputs[socket];port.default_value=val;port.keyframe_insert(data_path='default_value',frame=f)
    for frame in range(241):
        t=frame/240
        for n,s,p,r in pose(t):
            ob=nodes[n,s]
            if n=='lens':
                p=P['lens'];r=(0,0,r[2])
            if n=='fist':
                d=motion(s,t)[3]
                p=(36,0,-47-d);r=O
            ob.location=p;ob.rotation_euler=euler(r)
            for field in ('location','rotation_euler'):ob.keyframe_insert(data_path=field,frame=frame+1)
    for title,f in [('Stride',1),('Arm beacons',48),('Port wind-up',105),('Port blow',124),('Starboard wind-up',145),('Starboard blow',162),('Cool',193)]:
        scene.timeline_markers.new(title,frame=f)
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            v=area.spaces.active;v.clip_end=5000
            v.region_3d.view_perspective='CAMERA';v.overlay.show_overlays=False;v.shading.color_type='MATERIAL'
    scene.frame_set(14)
    bpy.ops.wm.save_as_mainfile(filepath=str(blend),compress=True)

def check():
    bpy.ops.wm.open_mainfile(filepath=str(blend))
    scene=bpy.context.scene;err=0
    scene.frame_set(96)
    for n,side in [('lens',-1),('lens',1),('hull',0)]:
        m=next(m for m in scene.objects[node_name(n,side)].data.materials if tuple(m['rgb'])==(255,53,92))
        c=m.node_tree.nodes['Principled BSDF'].inputs['Emission Color'].default_value
        assert c[0]>c[2],tuple(c)
    for i in range(241):
        scene.frame_set(i+1)
        for n,s,p,r in pose(i/240):
            ob=scene.objects[node_name(n,s)]
            for v in (O,(12,23,4),(-3,17,11)):
                err=max(err,(ob.matrix_world@Vector(v)-Vector(transformed(v,p,r))).length)
    assert err<.001,err
    print('Transforms 2651 checked, error',err)
    scene.frame_set(14)
    return scene
if __name__=='__main__':
    build()
    s=init()
    studio(s);present(s)
    s=check()
    if '--render' in sys.argv:
        for f,name in [(14,'BeaconHero'),(106,'BeaconWarn')]:
            s.frame_set(f)
            if f!=14:
                aim(s.camera,(354,-119,87),(0,0,108));s.camera.data.lens=44
                s.render.resolution_x=1152;s.render.resolution_y=1008
            if '--study' in sys.argv:
                s.cycles.samples=4;s.render.resolution_percentage=38;name+='Test'
            s.render.filepath=str(HERE/(name+'.png'))
            bpy.ops.render.render(write_still=True)

