"""Run Native.py, then launch Blender 5.3 in background with this script."""
from pathlib import Path
import csv, json, sys, math, hashlib
import bpy
from mathutils import Vector
HERE=Path(__file__).resolve().parent
sys.dont_write_bytecode=True
sys.path.insert(0,str(HERE))
from Foundry import linear,SWATCHES
import Foxfire, Peal
MODE=sys.argv[sys.argv.index('--')+1] if '--' in sys.argv else 'final'
OUT=HERE.parents[1]/'Content/Models'
OUT.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.cycles.device='CPU'
scene.cycles.samples=24 if MODE=='final' else 9
scene.cycles.max_bounces=5
scene.cycles.use_denoising=True
scene.render.threads_mode='FIXED'
scene.render.threads=5
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
scene.unit_settings.length_unit='CENTIMETERS'
scene.render.resolution_percentage=100 if MODE=='final' else 68
scene.render.image_settings.file_format='PNG'
scene.render.fps=30
scene.frame_start=1;scene.frame_end=253
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
scene.render.film_transparent=False
def collection(name):
    c=bpy.data.collections.new(name);scene.collection.children.link(c);return c
def mount(name,where,group):
    o=bpy.data.objects.new(name,None)
    o.empty_display_type='CIRCLE';o.empty_display_size=10
    group.objects.link(o);o.location=where
    return o
def number(x):
    return '0' if abs(x)<.00005 else f'{x:.4f}'.rstrip('0').rstrip('.')
def export(o):
    mesh=o.data;verts=[tuple(number(x) for x in v.co) for v in mesh.vertices]
    slots=[' '.join(map(str,bytes.fromhex(m['tri_hex']))) for m in mesh.materials]
    lines=[]
    for face in mesh.polygons:
        assert len(face.vertices)==3
        a,b,c=face.vertices
        # The project's unindexed reader derives (P2 - P0) cross (P1 - P0).
        lines.append(slots[face.material_index]+' '+' '.join(verts[a]+verts[c]+verts[b])+'\n')
    payload=''.join(lines).encode('ascii')
    assert len(payload)<8*1024**2 and len(lines)<100000
    (OUT/('beacon_'+o.name+'.tri')).write_bytes(payload)
    return {'name':o.name,'triangles':len(lines),'sections':len(slots),'bytes':len(payload),'sha256':hashlib.sha256(payload).hexdigest()}

def shaders():
    for m in bpy.data.materials:
        if 'swatch' not in m or len(SWATCHES[m['swatch']])<4:continue
        q=SWATCHES[m['swatch']]
        n=m.node_tree.nodes;l=m.node_tree.links;p=n.get('Principled BSDF')
        obj=n.new('ShaderNodeObjectInfo');obj.location=(-550,0)
        gain=n.new('ShaderNodeMath');gain.operation='MULTIPLY';gain.location=(-265,-140)
        gain.inputs[1].default_value=q[3]*3
        l.new(obj.outputs['Alpha'],gain.inputs[0]);l.new(gain.outputs[0],p.inputs['Emission Strength'])
        if m['swatch']=='lilac':
            l.new(obj.outputs['Color'],p.inputs['Base Color'])
            l.new(obj.outputs['Color'],p.inputs['Emission Color'])

def curves(objects):
    seen=set()
    with (HERE/'Checks/Poses.csv').open(newline='') as f:
        for row in csv.DictReader(f):
            k=int(row['frame']);name=row['part']
            seen.add(name)
            o=objects[name]
            o.location=tuple(float(row[v]) for v in ('x','y','z'))
            o.rotation_euler=tuple(float(row[v]) for v in ('rx','ry','rz'))
            o.scale=[float(row['scale'])]*3
            earned=(name.startswith('peal_note') and int(row['notes'])>=int(name[-1])) or (name=='peal_ripple' and o.scale.x>=1)
            color=linear('F1BC58' if earned else 'B28BFF')
            if name.startswith('foxfire_'):color=linear('FF883E')
            o.color=(*color[:3],float(row['light'])/3.)
            for prop in ['location','rotation_euler','scale','color']:o.keyframe_insert(data_path=prop,frame=k)
    assert seen==set(objects)
    for mark,name in [(1,'Rest'),(31,'Launch'),(96,'Arrive'),(111,'Diversion'),(161,'Second diversion')]+[(22+42*k,f'Peal {k+1}') for k in range(6)]:
        scene.timeline_markers.new(name,frame=mark)

def look(o,at):
    o.rotation_euler=(Vector(at)-o.location).to_track_quat('-Z','Y').to_euler()
def camera(name,at,focus,lens):
    data=bpy.data.cameras.new(name);obj=bpy.data.objects.new(name,data)
    data.lens=lens;data.clip_start=.2;data.clip_end=2200
    studio.objects.link(obj);obj.location=at;look(obj,focus);return obj
def light(name,at,focus,size,watts,color):
    data=bpy.data.lights.new(name,'AREA')
    data.shape='DISK';data.size=size;data.energy=watts
    data.color=color
    obj=bpy.data.objects.new(name,data);studio.objects.link(obj);obj.location=at;look(obj,focus)
    return obj
def workbench():
    world=bpy.data.worlds.new('Deep harbour');world.use_nodes=True;scene.world=world
    bg=world.node_tree.nodes.get('Background')
    bg.inputs['Color'].default_value=(.25,.32,.47,1);bg.inputs['Strength'].default_value=.6
    m=bpy.data.materials.new('Slate');m.use_nodes=True
    p=m.node_tree.nodes.get('Principled BSDF')
    p.inputs['Base Color'].default_value=linear('223342')
    p.inputs['Roughness'].default_value=.58
    mesh=bpy.data.meshes.new('Plinth')
    # Seamless cyclorama behind the two separate camera bays.
    verts=[];faces=[]
    for bay in (0,1):
        start=len(verts)
        sweep=[(-370,0)]+[(130+72*math.sin(i*math.pi/56),72-72*math.cos(i*math.pi/56)) for i in range(29)]+[(202,430)]
        for pos,z in sweep:
            for x in (-360,360):
                verts.append((x,pos,z) if not bay else (820+pos,-x,z))
        for i in range(start,len(verts)-2,2):faces.append((i,i+1,i+3,i+2))
    mesh.from_pydata(verts,[],faces)
    for p in mesh.polygons:p.use_smooth=True
    mesh.materials.append(m)
    stage=bpy.data.objects.new('Stage',mesh);studio.objects.link(stage)
    light('Softbox',(126,-156,197),(0,0,44),141,935000,(1,.84,.73))
    light('Cold edge',(-84,104,162),(-8,0,42),110,1050000,(.48,.78,1))
    light('Silk',(-130,-149,76),(-16,0,28),119,276000,(.82,.95,1))
    light('Brass',(775,28,60),(820,0,19),48,79000,(1,.83,.68))
    light('Instrument rim',(857,-20,50),(820,0,19),42,46000,(.61,.68,1))
    light('Instrument card',(764,-46,29),(820,0,19),55,16500,(.55,.74,1))

def shoot(cam,name,frame,w=1344,h=896):
    scene.camera=cam
    scene.frame_set(frame)
    scene.render.resolution_x=w;scene.render.resolution_y=h
    if MODE=='build':return
    scene.render.filepath=str(HERE/(name+'.png'))
    bpy.ops.render.render(write_still=True)

if __name__=='__main__':
    fox=collection('01 • Foxfire   /   Rill')
    bell=collection('02 • Peal   /   Orris')
    studio=collection('03 • Lighting and cameras')
    master=mount('Scout · ground contact',(0,0,0),fox)
    hanger=mount('Bell · camera offset',(820,0,19),bell)
    objects={};manifest=[]
    for parts,group,base in [(Foxfire.assembly(),fox,master),(Peal.assembly(),bell,hanger)]:
        for part in parts:
            obj=part.create(group);manifest.append(export(obj))
            obj.parent=base;objects[obj.name]=obj
    (HERE/'Checks/Manifest.json').write_bytes((json.dumps(manifest,indent=2)+'\n').encode())
    shaders();curves(objects);workbench()
    a=camera('Foxfire • three quarter',(161,-279,125),(-8,0,41),72)
    b=camera('Peal • players view',(758,25,32),(820,0,20),69)
    c=camera('Foxfire • stride',(3,-310,76),(-8,0,40),62)
    d=camera('Peal • rest',(752,3,27),(820,0,20),68)
    scene.camera=a;scene.frame_set(1)
    scene.render.resolution_x=1344;scene.render.resolution_y=896
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type=='VIEW_3D':
                area.spaces.active.region_3d.view_perspective='CAMERA'
                area.spaces.active.overlay.show_overlays=False
                area.spaces.active.shading.color_type='MATERIAL'
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'Firefly.blend'),compress=True)
    print('Exported',len(objects),'parts',sum(m['triangles'] for m in manifest),'triangles',flush=True)
    shoot(a,'Foxfire',1)
    shoot(b,'Peal',150,924,1152)
    if MODE in ('final','inspect'):
        shoot(c,'Stride',56)
        shoot(d,'Waiting',1,924,1152)
