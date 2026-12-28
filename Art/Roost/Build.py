"""Roost studio. Builds original high and low shells and square portraits."""
from pathlib import Path
import sys,math,zlib,hashlib,csv,io,json,argparse,importlib
import bpy
import numpy as np
from math import sin,cos,radians
from mathutils import Vector as V
sys.dont_write_bytecode=True
art=Path(__file__).resolve().parent
sys.path.insert(0,str(art))
from Shell import SWATCHES
parser=argparse.ArgumentParser()
parser.add_argument('mode',choices=['draft','export','final'],default='export',nargs='?')
parser.add_argument('--out',type=Path,default=Path.cwd()/'RoostExport')
parser.add_argument('--models',type=Path)
parser.add_argument('--portraits',type=Path)
parser.add_argument('--species',nargs='+',type=int,default=[3,4])
parser.add_argument('--shots',nargs='+',default=['Portrait'])
parser.add_argument('--size',type=int,default=512)
parser.add_argument('--samples',type=int,default=10)
args=parser.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else [])
out=args.out.resolve()
models=(args.models or out/'Models').resolve()
portraits=(args.portraits or out/'Portraits').resolve()
for d in (out,models,portraits):d.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
sc=bpy.context.scene
sc.render.engine='CYCLES'
sc.cycles.device='CPU'
sc.cycles.max_bounces=6
sc.cycles.use_denoising=True
sc.cycles.samples=48 if args.mode=='final' else args.samples
sc.render.threads_mode='FIXED';sc.render.threads=5
sc.unit_settings.system='METRIC';sc.unit_settings.scale_length=.01
sc.unit_settings.length_unit='CENTIMETERS'
sc.render.resolution_percentage=100
sc.render.resolution_x=sc.render.resolution_y=768 if args.mode=='final' else args.size
sc.render.image_settings.file_format='PNG';sc.render.image_settings.color_mode='RGBA'
sc.render.image_settings.color_depth='8';sc.render.film_transparent=True
sc.render.fps=30;sc.frame_start=1;sc.frame_end=241
sc.view_settings.view_transform='AgX'
sc.view_settings.look='AgX - High Contrast'
sc.view_settings.exposure=.08
world=bpy.data.worlds.new('Roost laboratory')
if not world.node_tree:world.use_nodes=True
sc.world=world
bg=world.node_tree.nodes.get('Background')
bg.inputs[0].default_value=(.48,.61,.86,1);bg.inputs[1].default_value=.49
for frame,label in [(1,'Arrival'),(12,'Call'),(40,'Rest'),(70,'Travel'),(111,'Focus'),(112,'Strike'),
                    (140,'Joy'),(185,'Bank'),(210,'Second release'),(241,'Rest')]:
    sc.timeline_markers.new(label,frame=frame)
def collect(name,parent=None):
    c=bpy.data.collections.new(name);(parent or sc.collection).children.link(c);return c
def pivot(name,group):
    o=bpy.data.objects.new(name,None);group.objects.link(o)
    # Blender XYZ applies X, then Y, then Z. This is UE roll, pitch, yaw
    # after flipping the signs of roll and pitch, prior to the root mirror.
    o.rotation_mode='XYZ';o.empty_display_type='PLAIN_AXES';o.empty_display_size=1.8
    return o
def coord(v):return '0' if abs(v)<.0005 else f'{v:.3f}'.rstrip('0').rstrip('.')
def publish(o,name,channel):
    m=o.data
    coords=[tuple(coord(x) for x in v.co) for v in m.vertices]
    colors=[' '.join(map(str,bytes.fromhex(q['tri_hex']))) for q in m.materials]
    assert all(not c.startswith('255 ') or c in ('255 53 92','255 240 255') for c in colors)
    assert ('255 53 92' in colors)==(channel>=0),(name,channel,colors)
    rows=[]
    for face in m.polygons:
        a,b,c=face.vertices
        rows.append(colors[face.material_index]+' '+' '.join(coords[a]+coords[c]+coords[b])+'\n')
    data=''.join(rows).encode('ascii')
    assert len(rows)<=9300 and len(data)<=1048576,(name,len(rows),len(data))
    (models/(name+'.tri')).write_bytes(data)
    return {'model':name,'triangles':len(rows),'channel':channel,'bytes':len(data),'sha256':hashlib.sha256(data).hexdigest()}

samples=list(csv.DictReader(io.StringIO(zlib.decompress((art/'Rig.z').read_bytes()).decode('ascii'))))
class Companion:
    def __init__(self,Id,title,point):
        self.Id=Id;self.title=title;self.point=point
        data=importlib.import_module(title)
        roster=[x for x in samples if int(x['species'])==Id]
        group=collect(f'{Id}  |  {title}')
        self.high=collect('Surface / '+title,group)
        self.low=collect('Distance / '+title,group)
        motion=collect('Pose / '+title,group)
        self.root=pivot(title+' • UE preview',motion)
        self.root.location=point
        self.root.scale.y=-1
        self.body=pivot(title+' • root travel',motion)
        self.body.parent=self.root
        self.joints=[];self.lights=[];self.near=[];self.far=[]
        self.write=[]
        for row in roster:
            frame=int(row['frame']);i=int(row['joint']);j=int(row['parent']);signal=int(row['channel'])
            if frame==1:
                key=row['key']
                b=pivot(title+' · '+key,motion)
                b.parent=self.body if j<0 else self.joints[j]
                self.joints.append(b);lights=[]
                for low in (False,True):
                    shape=data.make(key,low)
                    name='skypet_'+title.lower()+'_'+key+('_lo' if low else '')
                    shape.name=name
                    o=shape.create(self.low if low else self.high)
                    o.parent=b;o.color=(1,1,1,.5)
                    if signal>=0:lights.append(o)
                    self.write.append(publish(o,name,signal))
                    (self.far if low else self.near).append(o)
                self.lights.append(lights)
            if args.mode=='export':continue
            if i==0:
                self.body.rotation_euler=(-radians(float(row['bank'])),-radians(float(row['slope'])),0)
                self.body.keyframe_insert('rotation_euler',frame=frame)
            b=self.joints[i]
            b.location=tuple(float(row[t]) for t in ('x','y','z'))
            b.rotation_euler=(-radians(float(row['roll'])),-radians(float(row['pitch'])),radians(float(row['yaw'])))
            b.scale=tuple(float(row[t]) for t in ('sx','sy','sz'))
            for attr in ('location','rotation_euler','scale'):b.keyframe_insert(attr,frame=frame)
            if signal>=0:
                for l in self.lights[i]:
                    l.color=(1,1,1,.5*float(row['eyes' if not signal else 'signal']))
                    l.keyframe_insert('color',frame=frame)
        for low in (0,1):
            q=self.write[low::2]
            print(title,['Near','Distance'][low],len(q),'parts',sum(p['triangles'] for p in q),
                  'triangles',sum(p['bytes'] for p in q),'bytes',flush=True)

def direction(turn,elev):
    a=radians(turn);b=radians(elev)
    return V((cos(a)*cos(b),sin(a)*cos(b),sin(b)))
def lighting(group,at,target,size,watts,col):
    lamp=bpy.data.lights.new('Softbox','AREA')
    lamp.energy=watts;lamp.color=col;lamp.size=size;lamp.shape='DISK'
    o=bpy.data.objects.new(lamp.name,lamp);group.objects.link(o)
    o.location=at;o.rotation_euler=(target-at).to_track_quat('-Z','Y').to_euler()

rigs=[Companion(Id,'Nori' if Id==3 else 'Cirrus',V((0,0 if Id==3 else 444,0))) for Id in args.species]
(out/'Catalog.json').write_bytes((json.dumps([row for rig in rigs for row in rig.write],indent=1)+'\n').encode())
if args.mode=='export':sys.exit(0)

views=collect('Studio • cameras and lights')
def show(rig,low=False):
    for p in rigs:
        for g in (p.high,p.low):
            g.hide_render=p!=rig or ((g is p.low)!=low)
            g.hide_viewport=g.hide_render
def make_camera(rig,look,which):
    f,yaw,up=look
    sc.frame_set(f);bpy.context.view_layer.update()
    rot=direction(yaw,up).to_track_quat('Z','Y')
    points=[]
    for o in rig.near:
        p=np.empty(len(o.data.vertices)*3,np.float32)
        o.data.vertices.foreach_get('co',p)
        world=np.array(o.matrix_world)
        points.append(p.reshape(-1,3)@world[:3,:3].T+world[:3,3])
    cloud=np.concatenate(points)
    local=cloud@np.array(rot.to_matrix())
    a=local.min(0);b=local.max(0)
    center=rot@V((a+b)*.5)
    dim=max((b-a)[:2])
    cam=bpy.data.cameras.new(f'{rig.title} / {which}')
    cam.type='ORTHO';cam.ortho_scale=dim/.83;cam.clip_end=640
    obj=bpy.data.objects.new(cam.name,cam);views.objects.link(obj)
    obj.rotation_euler=rot.to_euler()
    obj.location=center+rot@V((0,0,225))
    return obj
for rig in rigs:
    point=rig.point+V((0,0,2))
    lighting(views,point+V((71,-48,107)),point,111,174000,(1,.839,.72))
    lighting(views,point+V((-83,59,69)),point,81,214000,(.53,.81,1))
    lighting(views,point+V((41,92,9)),point,104,73000,(.81,.9,1))
    lighting(views,point+V((17,-56,-89)),point,87,43000,(.87,.72,.63))
    rig.views={
        'Portrait':(39,18,19) if rig.Id==3 else (45,4,22),
        'Side':(95,82,8),'Low':(68,33,16),'Rest':(39,44,18),
        'Call':(12,35,24),'Wind':(111,24,16),'Strike':(112,38,12),
        'Joy':(141,37,18),'Flight':(68,32,12),'Top':(89,46,57),'Rear':(97,149,18),
        'Front':(35,0,7),'Bank':(184,28,17)
    }
    show(rig)
    rig.cams={k:make_camera(rig,q,k) for k,q in rig.views.items() if k in args.shots or k in ('Portrait','Side','Flight','Rear','Wind','Strike','Call','Joy')}
show(rigs[0]);sc.frame_set(rigs[0].views['Portrait'][0]);sc.camera=rigs[0].cams['Portrait']
if args.mode=='final':
    guide=bpy.data.texts.new('Start here · Roost')
    guide.write("""FLUXFALL   /   SANCTUARY   /   FLYING COMPANIONS

The local mesh pivots and all 241 frames come from SkyPetMotion.h.
The preview root mirrors Y for Blender. Its child holds bank and pitch.
Each gameplay joint drives two mesh objects sharing the same origin.
The surface collection contains the close shells. Distance is the simplified set.
Pose holds the animated parent transforms. Keep Pose enabled while switching detail.

To switch pets, disable Surface / Nori and enable Surface / Cirrus for both the
viewport and the renderer. Choose the Cirrus camera in Scene Properties.
Use 0 on the numpad for the active camera. Blank space around the portrait is
intentional. The cameras below have been individually framed for the listed pose.

""")
    for rig in rigs:
        for key,cam in rig.cams.items():
            frame,yaw,pitch=rig.views[key]
            guide.write(f'Frame {frame:3d}    {cam.name}    {yaw}° azimuth   {pitch}° elevation\n')
        guide.write('\n')
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type!='VIEW_3D':continue
            v=area.spaces.active
            v.overlay.show_overlays=False
            v.shading.color_type='MATERIAL'
            v.shading.show_cavity=True
            v.region_3d.view_distance=100
            v.region_3d.view_perspective='CAMERA'
            v.region_3d.view_camera_zoom=9.
    sc.render.filepath='//RoostPreview.png'
    bpy.ops.wm.save_as_mainfile(filepath=str(out/'Roost.blend'),compress=True)
for rig in rigs:
    for k in args.shots:
        show(rig,k=='Low')
        sc.camera=rig.cams[k];sc.frame_set(rig.views[k][0])
        sc.render.filepath=str((portraits/f'Pet{rig.Id}.png') if k=='Portrait' else (out/(rig.title+k+'.png')))
        bpy.ops.render.render(write_still=True)
