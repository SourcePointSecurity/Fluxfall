"""Offline Blender 5.3 builder. No engine connection, editor import or live output."""
import bpy,sys,json,csv,hashlib,argparse,runpy
from pathlib import Path
from math import radians,atan,tan
from mathutils import Vector as V
sys.dont_write_bytecode=True
art=Path(__file__).resolve().parent
sys.path.insert(0,str(art))
import Craft,Instruments,Heavens,Studio
arg=argparse.ArgumentParser()
arg.add_argument('mode',choices=['draft','final','export'],default='export',nargs='?')
arg.add_argument('--out',type=Path,default=Path.cwd()/'SkylineExport')
arg.add_argument('--models',type=Path)
arg.add_argument('--context',type=Path)
arg.add_argument('--shots',nargs='+',default=['Front','Instrument','Wide','Moon'])
arg.add_argument('--quiet',action='store_true')
args=arg.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else [])
out=args.out.resolve();models=args.models.resolve() if args.models else out/'Models'
out.mkdir(exist_ok=True,parents=True);models.mkdir(exist_ok=True,parents=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.cycles.device='CPU'
scene.cycles.samples=26 if args.mode=='final' else 5
scene.cycles.max_bounces=4
scene.cycles.use_denoising=True
scene.render.threads_mode='FIXED'
scene.render.threads=5
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
scene.unit_settings.length_unit='CENTIMETERS'
scene.render.resolution_x=1600;scene.render.resolution_y=900
scene.render.resolution_percentage=100 if args.mode=='final' else 63
scene.render.image_settings.file_format='PNG'
scene.render.image_settings.color_mode='RGB'
scene.render.fps=30
scene.frame_start=1;scene.frame_end=325
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
scene.view_settings.exposure=.55
scene.render.film_transparent=False
for frame,name in [(1,'Reveal'),(51,'Opening'),(111,'Meridian turn'),(182,'Final lock'),(261,'Closure')]:
    scene.timeline_markers.new(name,frame=frame)
def collection(name):
    c=bpy.data.collections.new(name);scene.collection.children.link(c)
    return c
frame=collection('01  |  Transit instruments')
firm=collection('02  |  City and firmament')
studio=collection('03  |  Studio lighting and viewpoints')
origin=bpy.data.objects.new('UE preview · mirror Y only after export',None)
frame.objects.link(origin);origin.scale.y=-1
origin.empty_display_size=230
origin['axis guide']='+X away from the eye, +Y screen right in Unreal. Mesh data are unmirrored centimetres.'
def coord(v):
    return '0' if abs(v)<.0005 else f'{v:.3f}'.rstrip('0').rstrip('.')
manifest=[]
def publish(o,instances):
    mesh=o.data
    positions=[tuple(coord(x) for x in v.co) for v in mesh.vertices]
    colors=[' '.join(map(str,bytes.fromhex(m['tri_hex']))) for m in mesh.materials]
    rows=[]
    for face in mesh.polygons:
        a,b,c=face.vertices
        rows.append(colors[face.material_index]+' '+' '.join(positions[a]+positions[c]+positions[b])+'\n')
    payload=''.join(rows).encode('ascii')
    name='beacon_astrolabe_'+o.name+'.tri'
    (models/name).write_bytes(payload)
    manifest.append({'file':name,'triangles':len(rows),'sections':len(colors),
                     'instances':instances,'sha256':hashlib.sha256(payload).hexdigest()})
    print(name,len(rows),'triangles,',len(colors),'sections,',instances,'copies',flush=True)
parts=[]
for build,copies in [(Instruments.cradle,2),(Instruments.hand,2),(Heavens.city,1),
                     (Heavens.moon,1),(Heavens.charts,1),(Heavens.flakes,1)]:
    group=frame if copies==2 else firm
    obj=build().create(group);publish(obj,copies)
    for k in range(copies):
        o=obj if not k else obj.copy()
        if k:group.objects.link(o)
        o['part']=len(parts);o.parent=origin
        o.rotation_mode='ZYX'
        parts.append(o)
(out/'Catalog.json').write_bytes((json.dumps(manifest,indent=2)+'\n').encode())
if args.mode=='export':sys.exit(0)
arc=Studio.bridge(art/'Arc.csv',firm,origin)
arc.rotation_mode='ZYX'
parts.append(arc)
if not args.context:Studio.plaza(collection('04  |  Preview base · excluded from the export'),origin)
# Three fixed studio lights stand in for the existing light rig. The game
# changes no light sources. The stage's own sky carries the sky transition.
world=bpy.data.worlds.new('Meridian · sky approximation')
if not world.node_tree:world.use_nodes=True
scene.world=world
n=world.node_tree.nodes;l=world.node_tree.links
bg=n.get('Background')
coordnode=n.new('ShaderNodeTexCoord');coordnode.location=(-820,321)
split=n.new('ShaderNodeSeparateXYZ');split.location=(-650,321)
scale=n.new('ShaderNodeMath');scale.operation='MULTIPLY';scale.location=(-460,321)
scale.inputs[1].default_value=1.57;scale.use_clamp=True
tint=n.new('ShaderNodeMixRGB');tint.location=(-255,321)
l.new(coordnode.outputs['Generated'],split.inputs[0]);l.new(split.outputs[2],scale.inputs[0])
l.new(scale.outputs[0],tint.inputs[0]);l.new(tint.outputs[0],bg.inputs[0])
bg.inputs[1].default_value=1.11
def blend(a,b,f):
    return tuple((1-f)*x+f*y for x,y in zip(a,b))
def mix(row):
    level=float(row['level'])
    reveal=float(row['sky']) if not args.quiet else min(level,1)*.30
    mid=max(0,min(1,level-1));last=max(0,min(1,level-2))
    blue=blend(blend((.039,.075,.170),(.022,.106,.156),mid),(.153,.068,.142),last)
    night=blend(blend((.009,.021,.088),(.010,.033,.079),mid),(.071,.025,.098),last)
    return blend((.283,.134,.464),blue,reveal),blend((.025,.018,.107),night,reveal)
def point(p):
    return V((p[0],-p[1],p[2]))
def lamp(name,source,watts,rgb):
    data=bpy.data.lights.new(name,'SUN')
    data.energy=watts;data.color=rgb;data.angle=radians(4.)
    o=bpy.data.objects.new(name,data);studio.objects.link(o)
    o.location=point(source)*22000;o.rotation_euler=(-o.location).to_track_quat('-Z','Y').to_euler()
    return o
lamp('Peach key',(-.185,-1,.78),2.62,(1,.82,.7))
lamp('Argent bounce',(-1,.53,.1),1.72,(.45,.69,1))
lamp('Violet rim',(.73,1,.68),3.32,(.68,.57,1))
def camera(name,p,q,fov):
    data=bpy.data.cameras.new(name)
    data.lens=18/tan(radians(fov/2));data.clip_start=2.;data.clip_end=110000.
    o=bpy.data.objects.new(name,data);studio.objects.link(o)
    o.location=point(p);o.rotation_euler=(point(q)-o.location).to_track_quat('-Z','Y').to_euler()
    return o
cams={
    'Front':(camera('01 · Entry sightline',(0,0,166),(3200,0,270),94),92),
    'Late':(camera('02 · Final alignment',(0,0,166),(3200,0,270),94),236),
    'Instrument':(camera('03 · Meridian detail',(6420,8190,4180),(14500,9020,5400),72),157),
    'Wide':(camera('04 · Across the city',(1170,-3300,541),(12800,8570,4650),93),216),
    'Moon':(camera('05 · Transit',(6000,1800,5960),(21900,-1250,13680),51),152),
    'Reverse':(camera('06 · Outbound',(5180,1365,166),(-5400,-2200,2320),94),220),
    'Court':(camera('07 · From the well',(2650,0,166),(14000,1250,3090),94),205),
    'Dodge':(camera('09 · Strafe',(2310,924,166),(3200,0,238),94),216),
    'Near':(camera('10 · At ten metres',(2180,0,166),(3200,0,222),94),156),
    'Current':(camera('11 · First arc',(0,0,166),(3200,0,680),94),127),
    'Solar':(camera('12 · Solar arc',(0,0,166),(3200,0,680),94),199),
    'Storm':(camera('13 · Final alignment during approach',(0,0,166),(3200,0,270),94),199),
    'Overview':(camera('08 · Full frame',(-8250,380,2430),(14200,0,6900),68),205)
}
with (art/'Pose.csv').open(newline='') as stream:
    for row in csv.DictReader(stream):
        f=int(row['frame']);k=int(row['part'])
        o=parts[k]
        if args.quiet:o.hide_render=k not in (0,1,5)
        if not args.quiet or f==1:
            o.location=tuple(float(row[s]) for s in ('x','y','z'))
            o.rotation_euler=(-radians(float(row['roll'])),-radians(float(row['pitch'])),radians(float(row['yaw'])))
            for attr in ('location','rotation_euler'):o.keyframe_insert(attr,frame=f)
        power=float(row['power'])
        if args.quiet:power=(.37+.12*min(1,float(row['level']))) if k==5 else .27+.10*min(1,float(row['level']))
        value=min(max(0.,(float(row['level'])-2.)*1.7),1.)
        color=blend((.194,.713,1.19),(1.31,.604,.191),value*value*(3-2*value)) if k==8 else (1,1,1)
        o.color=color+(power*.5,);o.keyframe_insert('color',frame=f)
        if k==0:
            for s,rgb in zip((1,2),mix(row)):
                tint.inputs[s].default_value=rgb+(1.,)
                tint.inputs[s].keyframe_insert('default_value',frame=f)
if args.context:
    runpy.run_path(str(args.context.resolve()),init_globals={'origin':origin,'collection':collection,'point':point})
scene.camera=cams['Overview'][0];scene.frame_set(cams['Overview'][1])
if args.mode=='final' and not args.context and not args.quiet:
    bpy.ops.wm.save_as_mainfile(filepath=str(out/'Skyline.blend'),compress=True)
for key in args.shots:
    cam,f=cams[key];scene.camera=cam;scene.frame_set(f)
    scene.render.filepath=str(out/((key+'Quiet' if args.quiet else key)+'.png'))
    bpy.ops.render.render(write_still=True)
