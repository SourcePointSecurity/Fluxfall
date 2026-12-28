"""Blender 5.3 background builder. Native.py supplies the authored motion track."""
import sys,csv,json,hashlib
from math import radians,pi,sin,cos
from pathlib import Path
import bpy
from mathutils import Vector
art=Path(__file__).resolve().parent
home=art/'Exports'
(home/'Checks').mkdir(parents=True,exist_ok=True)
sys.dont_write_bytecode=True
sys.path.insert(0,str(art))
import Metal,Cores
mode=sys.argv[sys.argv.index('--')+1] if '--' in sys.argv else 'final'
models=home/'Content/Models'
cards=home/'Content/Portraits'
for d in (models,cards):d.mkdir(exist_ok=True,parents=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.cycles.device='CPU'
scene.cycles.samples=32 if mode=='final' else 10
scene.cycles.max_bounces=6
scene.cycles.use_denoising=True
scene.render.threads_mode='FIXED'
scene.render.threads=5
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
scene.unit_settings.length_unit='CENTIMETERS'
scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG'
scene.render.image_settings.color_mode='RGBA'
scene.render.fps=30
scene.frame_start=1;scene.frame_end=121
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
scene.render.film_transparent=True
scene.render.resolution_x=768;scene.render.resolution_y=576
world=bpy.data.worlds.new('Arsenal workshop')
if not world.node_tree:world.use_nodes=True
scene.world=world
bg=world.node_tree.nodes.get('Background')
bg.inputs['Color'].default_value=(.48,.61,.86,1);bg.inputs['Strength'].default_value=.74

def collection(name):
    c=bpy.data.collections.new(name);scene.collection.children.link(c);return c
def empty(name,point,group):
    o=bpy.data.objects.new(name,None)
    group.objects.link(o);o.location=point
    o.empty_display_type='CIRCLE';o.empty_display_size=3
    return o
def look(obj,target):
    obj.rotation_euler=(Vector(target)-obj.location).to_track_quat('-Z','Y').to_euler()
def camera(name,pos,focus,lens,group):
    data=bpy.data.cameras.new(name)
    data.lens=lens;data.clip_start=.1;data.clip_end=2200
    o=bpy.data.objects.new(name,data);group.objects.link(o)
    o.location=pos;look(o,focus)
    return o
def lamp(name,at,focus,size,watts,col,group):
    light=bpy.data.lights.new(name,'AREA')
    light.shape='DISK';light.size=size
    light.energy=watts;light.color=col
    o=bpy.data.objects.new(name,light);group.objects.link(o)
    o.location=at;look(o,focus);return o
def coord(v):return '0' if abs(v)<.00005 else f'{v:.4f}'.rstrip('0').rstrip('.')
manifest=[]
def publish(o):
    mesh=o.data
    positions=[tuple(coord(x) for x in v.co) for v in mesh.vertices]
    colors=[' '.join(map(str,bytes.fromhex(m['tri_hex']))) for m in mesh.materials]
    rows=[]
    for face in mesh.polygons:
        a,b,c=face.vertices
        rows.append(colors[face.material_index]+' '+' '.join(positions[a]+positions[c]+positions[b])+'\n')
    payload=''.join(rows).encode('ascii')
    name='beacon_gear_'+o.name+'.tri'
    (models/name).write_bytes(payload)
    manifest.append({'file':name,'triangles':len(rows),'sections':len(colors),'sha256':hashlib.sha256(payload).hexdigest()})

def effect(shape,loc,group,parent,index):
    o=shape.create(group);publish(o)
    o.parent=parent;o.color=(1,1,1,.51)
    # World effect samples stay isolated from the actual-scale hand models.
    # Launch and impact examples follow the receiver key on the pose sheet.
    for frame in range(1,122):
        t=(frame-78)/30
        a=0;ang=0;at=Vector(loc)
        if index==0 and 0<=t<=.18:a=1;at.x+=160*t;ang=8*t
        if index==1 and .18<=t<=.55:a=.6+2.2*(t-.18);ang=6*t
        if index==2 and 0<=t<=.34:
            a=1;at.x+=70*t;at.z+=6*sin(t*pi/.34)
        if index==3 and -.9<=t<=1.22:a=1
        if index==4 and 0<=t<=1.22:a=1;ang=t*1.2
        if index==5 and 0<=t<=1.22:a=max(0,sin(pi*(t%.7)/.7));ang=t*.9
        o.location=at
        f=max(.00001,a)*(.12 if index<3 else .09)
        o.scale=(f,f,f)
        o.rotation_euler=(ang,0,0) if index<3 else (0,0,ang)
        for prop in ('location','rotation_euler','scale'):o.keyframe_insert(data_path=prop,frame=frame)
    return o
def prepare():
    assemblies=[];parents=[];cameras=[];groups=[]
    for i,(kit,name) in enumerate(zip(Cores.groups(),('Giltspike','Murmur','Cinderwell'))):
        group=collection(f'{i+1:02d}  •  {name}')
        groups.append(group)
        center=Vector((0,i*60,0))
        base=empty(name+'   |   weapon socket',center,group);parents.append(base)
        pieces=[]
        for b in kit:
            obj=b.create(group);publish(obj);obj.parent=base;pieces.append(obj)
        assemblies.append(pieces)
        cameras.append(camera(name+'  •  detail',center+Vector((-12.5,-20.5,8.45)),center,73,group))
        lamp('Softbox',center+Vector((-9,-13,14)),center,14,5700,(1,.87,.75),group)
        lamp('Edge',center+Vector((8,8,13)),center,9,7400,(.56,.80,1),group)
        lamp('Bounce',center+Vector((6,-12,-6)),center,12,1800,(.66,.83,1),group)
    with (art/'Pose.csv').open() as stream:
        for row in csv.DictReader(stream):
            o=assemblies[int(row['kind'])-4][int(row['part'])]
            o.location=tuple(float(row[k]) for k in ('x','y','z'))
            o.rotation_euler=(-radians(float(row['roll'])),-radians(float(row['pitch'])),radians(float(row['yaw'])))
            o.color=(1,1,1,float(row['gain'])/3.)
            for prop in ('location','rotation_euler','color'):o.keyframe_insert(data_path=prop,frame=int(row['frame']))
    for i,b in enumerate(Cores.munitions()):
        k=(0,0,1,2,2,2)[i]
        effect(b,[(12,0,0),(36,0,0),(11,0,0),(20,0,-5),(20,0,-5),(20,0,-5)][i],groups[k],parents[k],i)
    for frame,label in [(1,'Idle'),(31,'Prepare'),(61,'Ready'),(78,'Fire'),(90,'Strike'),(101,'Reset')]:
        scene.timeline_markers.new(label,frame=frame)
    (home/'Checks/Models.json').write_bytes((json.dumps(manifest,indent=2)+'\n').encode())
    return cameras,groups
cameras,groups=prepare()
scene.frame_set(65);scene.camera=cameras[0]
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type=='VIEW_3D':
            area.spaces.active.region_3d.view_perspective='CAMERA'
            area.spaces.active.overlay.show_overlays=False
            area.spaces.active.shading.color_type='MATERIAL'
bpy.ops.wm.save_as_mainfile(filepath=str(home/'Arsenal.blend'),compress=True)
print('Exported',len(manifest),'parts with',sum(m['triangles'] for m in manifest),'triangles',flush=True)
for i,cam in enumerate(cameras):
    scene.camera=cam
    for j,g in enumerate(groups):g.hide_render=i!=j
    if mode!='build':
        scene.render.filepath=str(cards/f'HuntCore{i+1}.png')
        bpy.ops.render.render(write_still=True)
