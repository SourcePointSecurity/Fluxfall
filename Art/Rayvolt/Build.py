"""Rayvolt. Rebuild the two model sets, action poses, portrait and studio."""
from pathlib import Path
from math import cos,sin,radians
import sys,io,csv,json,argparse,zlib,hashlib
import bpy
import numpy as np
from mathutils import Vector as V
sys.dont_write_bytecode=True
studio=Path(__file__).resolve().parent
sys.path.insert(0,str(studio))
from Surface import Plate,material,linear
import Body,Optics,Wings
cli=argparse.ArgumentParser()
cli.add_argument('mode',choices=('draft','export','final'),default='export',nargs='?')
cli.add_argument('--out',type=Path,default=Path.cwd()/'RayvoltExport')
cli.add_argument('--models',type=Path)
cli.add_argument('--portraits',type=Path)
cli.add_argument('--shots',nargs='+',default=['Portrait'])
cli.add_argument('--size',type=int,default=512)
cli.add_argument('--samples',type=int,default=10)
cli.add_argument('--threads',type=int,default=4)
args=cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else [])
out=args.out.resolve()
models=(args.models or out/'Models').resolve()
portraits=(args.portraits or out/'Portraits').resolve()
for d in (out,models,portraits):d.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
sc=bpy.context.scene
sc.unit_settings.system='METRIC';sc.unit_settings.scale_length=.01;sc.unit_settings.length_unit='CENTIMETERS'
sc.frame_start=1;sc.frame_end=571;sc.render.fps=30
samples=list(csv.DictReader(io.StringIO(zlib.decompress((studio/'Rig.z').read_bytes()).decode('ascii'))))
assert len(samples)==31*571
def collection(name,parent=None):
    g=bpy.data.collections.new(name)
    (parent or sc.collection).children.link(g)
    return g
assembly=collection('RAYVOLT  •  THUNDER')
high=collection('01   Close   /   enamel and copper',assembly)
low=collection('02   Distance   /   simplified',assembly)
motion=collection('03   Mechanism   /   local pivots',assembly)
electric=collection('04   Current   /   filaments',assembly)
def make(name,far):
    g=Plate(name,far)
    node=name.split('_')[0]
    if node in ('brow','cheek'):Optics.brow(g,node=='brow')
    elif node in ('root','spine','fluke','whip'):Body.segment(g,['root','spine','fluke','whip'].index(node))
    elif node in ('keel','crown','clasper','barb'):getattr(Body,node)(g)
    elif node in ('arm','sail','foil'):getattr(Wings,node)(g)
    else:getattr(Optics,node)(g)
    return g.mirror(-1 if name.endswith('_l') else 1)
def clean(v):return '0' if abs(v)<.0005 else f'{v:.3f}'.rstrip('0').rstrip('.')
def fans(m,coords):
    # Reorder, without altering any face or its material, for the runtime's
    # two-vertex reuse on a coplanar fan. A new normal begins a new fan.
    points=np.asarray(coords,np.float32).astype(np.float64)
    tris=[];paint=[];follow={}
    for i,face in enumerate(m.polygons):
        a,c,b=face.vertices
        tris.append((a,b,c));k=face.material_index;paint.append(k)
        follow[k,a,c]=(i,b)
        follow[k,b,a]=(i,c)
        follow[k,c,b]=(i,a)
    T=points[np.array(tris)]
    N=np.cross(T[:,2]-T[:,0],T[:,1]-T[:,0])
    area=np.linalg.norm(N,axis=1)
    assert area.min()**2>1.e-9,(m.name,T[area.argmin()])
    N/=area[:,None]
    seen=set()
    for i,(x,y,z) in enumerate(tris):
        if i in seen:continue
        k=paint[i]
        best=[]
        for a,b,c in ((x,y,z),(y,z,x),(z,x,y)):
            run=[(i,a,b,c)]
            while (k,a,b) in follow:
                q,v=follow[k,a,b]
                if q in seen or q==i or max(abs(N[i]-N[q]))>9.8e-7:break
                run.append((q,a,v,b))
                b=v
            if len(run)>len(best):best=run
        for j,a,b,c in best:
            assert j not in seen
            seen.add(j)
            yield k,a,b,c
    assert len(seen)==len(tris)

def export(o,record):
    m=o.data
    coords=[tuple(clean(x) for x in v.co) for v in m.vertices]
    colors=[' '.join(map(str,bytes.fromhex(q['tri_hex']))) for q in m.materials]
    assert all(not c.startswith('255 ') or c in ('255 53 92','255 240 255') for c in colors)
    assert ('255 53 92' in colors)==(int(record['lamp'])>=0),(o.name,colors,record['lamp'])
    assert ('254 53 92' in colors)==(int(record['aux'])>=0),(o.name,colors,record['aux'])
    rows=[]
    for slot,a,b,c in fans(m,coords):
        rows.append(colors[slot]+' '+' '.join(coords[a]+coords[b]+coords[c])+'\n')
    data=''.join(rows).encode('ascii')
    assert len(rows)<=9300 and len(data)<=1048576,(o.name,len(rows),len(data))
    (models/(o.name+'.tri')).write_bytes(data)
    return {'name':o.name,'triangles':len(rows),'bytes':len(data),'sha256':hashlib.sha256(data).hexdigest()}
def pivot(name,parent):
    b=bpy.data.objects.new(name,None)
    motion.objects.link(b);b.parent=parent
    b.rotation_mode='XYZ';b.empty_display_type='PLAIN_AXES';b.empty_display_size=5.1
    return b
base=pivot('Rayvolt • world preview',None)
base.scale.y=-1.
bones=[];close=[];distant=[]
catalog=[];stock={}
for r in samples[:31]:
    j=int(r['joint']);p=int(r['parent']);key=r['key']
    b=pivot(f'{j:02} • {key}',bones[p] if p>=0 else base)
    bones.append(b)
    for lod,(dest,objects) in enumerate(((high,close),(low,distant))):
        name='rayvolt_'+key+('_lo' if lod else '')
        if name in stock:
            o=bpy.data.objects.new(name,stock[name]);dest.objects.link(o)
        else:
            g=make(key,bool(lod));g.name=name
            o=g.create(dest)
            stock[name]=o.data
            catalog.append(export(o,r))
        o.parent=b
        objects.append(o)
for kind,items in [('Near',close),('Distance',distant)]:
    print(kind,len(items),'moving parts',sum(len(o.data.polygons) for o in items),'posed triangles',flush=True)
(out/'Catalog.json').write_bytes((json.dumps(catalog,indent=1)+'\n').encode())
if args.mode=='export':sys.exit(0)

# Each camera is framed against the mesh at a labelled action.
views={
    'Portrait':(277,35,26),'Front':(479,0,4),'Hunt':(39,27,12),'Arrival':(4,-10,18),
    'Fork':(87,13,6),'Fire':(101,-17,9),'Dive':(201,-27,23),'Rear':(196,147,25),
    'Storm':(279,-33,9),'Recover':(383,19,18),'Break':(360,0,7),'Sky':(255,49,62),
    'Side':(91,88,9),'Below':(275,-42,-36),'Low':(277,35,26),'Range':(87,13,6),
    'Enrage':(474,-42,29),'Release':(493,36,14),'Vanes':(281,31,22),'Coil':(277,39,27)}
frames=set(range(1,572)) if args.mode=='final' else {views[k][0] for k in args.shots}
for r in samples:
    f=int(r['frame'])
    if f not in frames:continue
    i=int(r['joint']);b=bones[i]
    b.location=tuple(float(r[k]) for k in 'xyz')
    # Extrinsic XYZ applies roll then pitch then yaw. Mirror once at the preview root.
    b.rotation_euler=(-radians(float(r['roll'])),-radians(float(r['pitch'])),radians(float(r['yaw'])))
    for prop in ('location','rotation_euler'):b.keyframe_insert(prop,frame=f)
    if int(r['lamp'])>=0:
        color=tuple(float(r[k]) for k in ('lr','lg','lb'))
        for o in (close[i],distant[i]):
            o.color=tuple(x*.25 for x in color)+(1.,)
            o.keyframe_insert('color',frame=f)
    if int(r['aux'])>=0:
        color=tuple(float(r[k]) for k in ('ar','ag','ab'))+(1.,)
        slot=material('second').node_tree.nodes.get('Principled BSDF')
        for q in ('Base Color','Emission Color'):
            slot.inputs[q].default_value=color
            slot.inputs[q].keyframe_insert('default_value',frame=f)

wire=np.loadtxt(io.BytesIO(zlib.decompress((studio/'Arc.z').read_bytes())),dtype=np.float32).reshape(571,162,3)
def add_current():
    triangles=[];start=0
    for j in range(3):
        for nodes in (13,5):
            for k in range(nodes-1):
                for q in range(3):
                    a=start+3*k+q;b=start+3*k+(q+1)%3
                    triangles.extend(((a,b,b+3),(a,b+3,a+3)))
            start+=3*nodes
    mesh=bpy.data.meshes.new('Arc • sampled backbone')
    mesh.from_pydata(wire[0].tolist(),[],triangles)
    m=bpy.data.materials.new('Rayvolt / Corona')
    p=m.node_tree.nodes.get('Principled BSDF')
    p.inputs['Base Color'].default_value=linear('50D8FE')
    p.inputs['Emission Color'].default_value=(.25,1.31,2.02,1.)
    p.inputs['Emission Strength'].default_value=2.8
    mesh.materials.append(m)
    o=bpy.data.objects.new('Current · three loops and forks',mesh)
    electric.objects.link(o);o.parent=base
    b=o.shape_key_add(name='Reference',from_mix=False)
    keys=mesh.shape_keys;keys.use_relative=False
    for f in sorted(frames):
        r=samples[(f-1)*31]
        k=o.shape_key_add(name=f'Charge {f:03}',from_mix=False)
        k.data.foreach_set('co',wire[f-1].reshape(-1))
        k.interpolation='KEY_LINEAR'
        keys.eval_time=k.frame
        keys.keyframe_insert('eval_time',frame=f)
        light=float(r['arcs'])
        o.hide_render=o.hide_viewport=light<.02
        o.keyframe_insert('hide_render',frame=f)
        o.keyframe_insert('hide_viewport',frame=f)
        p.inputs['Emission Strength'].default_value=2.83*light
        p.inputs['Emission Strength'].keyframe_insert('default_value',frame=f)
    return o
filament=add_current()
for f,label in [(1,'Breach'),(39,'Glide'),(54,'Fork'),(97,'Fork release'),(135,'Dive'),
                (189,'Rush'),(235,'Storm'),(283,'Storm release'),(312,'Enraged'),(327,'Fork'),
                (358,'Break'),(412,'Resume'),(445,'Storm'),(493,'Storm release'),(554,'Return')]:
    sc.timeline_markers.new(label,frame=f)
sc.render.engine='CYCLES'
sc.cycles.device='CPU';sc.cycles.max_bounces=6;sc.cycles.use_denoising=True
sc.cycles.samples=54 if args.mode=='final' else args.samples
sc.render.threads_mode='FIXED';sc.render.threads=args.threads
sc.render.resolution_percentage=100
sc.render.resolution_x=sc.render.resolution_y=768 if args.mode=='final' else args.size
sc.render.image_settings.file_format='PNG';sc.render.image_settings.color_mode='RGBA'
sc.render.image_settings.color_depth='8';sc.render.film_transparent=True
sc.view_settings.view_transform='AgX';sc.view_settings.look='AgX - High Contrast'
sc.view_settings.exposure=-.21
world=bpy.data.worlds.new('Ionosphere')
if not world.node_tree:world.use_nodes=True
sc.world=world
bg=world.node_tree.nodes.get('Background')
bg.inputs[0].default_value=(.43,.61,1.,1);bg.inputs[1].default_value=.36
stage=collection('STUDIO   •   softboxes and cameras')
origin=V((0,0,150))
def light(label,offset,radius,power,color):
    data=bpy.data.lights.new(label,'AREA')
    data.energy=power;data.color=color;data.size=radius;data.shape='DISK'
    o=bpy.data.objects.new(label,data);stage.objects.link(o)
    o.location=origin+V(offset);o.rotation_euler=(-V(offset)).to_track_quat('-Z','Y').to_euler()
light('Warm key',(410,-285,535),411,4090000,(1.,.834,.68))
light('Ion edge',(-437,337,261),274,5490000,(.34,.72,1.))
light('Ice card',(399,298,29),492,1690000,(.71,.87,1.))
light('Amber bounce',(197,-249,-308),371,921000,(1.,.54,.31))
light('Twilight',(-168,-471,198),237,1870000,(.52,.39,1.))
# Studio-only contact reflections from the ceiling discharge and vane tips.
# These follow the same sockets as the three actual filaments.
for label,joint,where,power in (
        ('Crest glow',23,(-28.,0.,48.),13271.),
        ('Port glow',7,(-15.,-31.,36.),4920.),
        ('Starboard glow',8,(-15.,31.,36.),4920.)):
    data=bpy.data.lights.new(label,'POINT')
    data.color=(.17,.61,1.);data.shadow_soft_size=12.5
    node=bpy.data.objects.new(label,data);stage.objects.link(node)
    node.parent=bones[joint];node.location=where
    for frame in sorted(frames):
        data.energy=power*float(samples[(frame-1)*31]['arcs'])
        data.keyframe_insert('energy',frame=frame)
def set_lod(reduced):
    for group in (high,low):
        group.hide_render=group.hide_viewport=((group is low)!=reduced)
def snapshot(name,params):
    f,angle,lift=params
    sc.frame_set(f);bpy.context.view_layer.update()
    points=[]
    for o in close:
        q=np.empty(len(o.data.vertices)*3,dtype=np.float32)
        o.data.vertices.foreach_get('co',q)
        M=np.array(o.matrix_world)
        points.append(q.reshape(-1,3)@M[:3,:3].T+M[:3,3])
    if float(samples[(f-1)*31]['arcs'])>.02:points.append(wire[f-1]*np.array([1.,-1.,1.]))
    cloud=np.concatenate(points)
    y=radians(angle);z=radians(lift)
    rot=V((cos(y)*cos(z),sin(y)*cos(z),sin(z))).to_track_quat('Z','Y')
    local=cloud@np.array(rot.to_matrix())
    a=local.min(0);b=local.max(0)
    center=rot@V((a+b)*.5);width=max((b-a)[:2])
    cam=bpy.data.cameras.new(f'{name}   /   frame {f}')
    cam.type='ORTHO';cam.ortho_scale=width/.83;cam.clip_end=3600.
    o=bpy.data.objects.new(cam.name,cam);stage.objects.link(o)
    o.rotation_euler=rot.to_euler()
    o.location=center+rot@V((0,0,1000))
    return o
set_lod(False)
cameras={k:snapshot(k,q) for k,q in views.items() if k in args.shots or args.mode=='final'}
if args.mode=='final':
    sc.frame_set(views['Portrait'][0]);sc.camera=cameras['Portrait']
    sc.render.filepath='//RayvoltPreview.png'
    text=bpy.data.texts.new('Rayvolt   /   start here')
    text.write("""FLUXFALL    •    THUNDER
RAYVOLT     /    Animated high and distant shells

The thirty-one pivots sample RayvoltMotion.h. Object origins are the actual
mechanical joints. Both detail levels inherit those joints. Keep the Mechanism
collection active. Toggle both eye and camera columns of Close and Distance
when comparing detail. The Current collection carries three discharges and
their forks. Disable it for a profile without the luminous filaments.

The 30 fps motion study covers the entrance, Fork, Dive and Storm, an interrupted
charge and the enraged counterattack. The timeline markers label each release.
Movement across the world belongs to the gameplay controller. This study fixes
the actor in place to let you compare its profile at different speeds.

The +X axis points forward and Z is up. Only the preview root mirrors Y.
The 768-pixel camera framing leaves room for a clear UI border. To preview a
shot, choose the named scene camera and the frame given below.

""")
    for key,cam in cameras.items():
        text.write(f'{cam.name}    {views[key][1]}° azimuth    {views[key][2]}° elevation'+chr(10))
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type!='VIEW_3D':continue
            v=area.spaces.active
            v.overlay.show_overlays=False
            v.shading.color_type='MATERIAL'
            v.shading.show_cavity=True
            v.region_3d.view_distance=520
            v.region_3d.view_perspective='CAMERA'
            v.region_3d.view_camera_zoom=9.
    bpy.context.view_layer.update()
    bpy.ops.wm.save_as_mainfile(filepath=str(out/'Rayvolt.blend'),compress=True)
for key in args.shots:
    set_lod(key in ('Low','Range'))
    sc.camera=cameras[key];sc.frame_set(views[key][0])
    sc.render.filepath=str((portraits/'Rayvolt.png') if key=='Portrait' else out/(key+'.png'))
    bpy.ops.render.render(write_still=True)
