"""Build an editable six-rig motion study using the native probe and game meshes.

Run Rounds/BreakshoreCrestStudy.cmd before this file. In Blender background mode,
pass -- --write to rebuild, -- --check to reopen and compare all joints, or
-- --check --stills to include local proof renders in Saved/Release14/Crest.
"""
import csv
import math
from pathlib import Path
import sys

import bpy
from mathutils import Vector

sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
import BreakshoreCrest as art

MODELS=art.ROOT/'Content'/'Models'
OUT=art.ROOT/'Saved'/'Release14'/'Crest'
SCENE=HERE/'BreakshoreCrest.blend'
ARGS=sys.argv[1+sys.argv.index('--'):] if '--' in sys.argv else []
SLOTS=('thigh','thigh','upper','upper','torso','head','shin','shin','foot','foot','hand','hand','crest','crest')
SOURCES=('ff355c','31eeff','ff390d','ff3c5e','ff3c0b','ff3c34')
LIGHTS=('ff2039','31eeff','ff390d','ff485e','ff980b','ff4334')
SYSTEMS=('Ram horn','Charge rail','Drop piston','Brake vane','Index cam','Volley prong')
INK={}

def read():
    assert art.native()==art.DEST.read_bytes()
    samples={}
    with (OUT/'Poses.csv').open() as f:
        for row in csv.reader(f):
            tag=tuple(map(int,row[:3]))
            assert tag not in samples
            samples[tag]=tuple(map(float,row[3:]))
    assert len(samples)==6*14*121
    return samples

def material(key,lit=False):
    tag=(key,lit)
    if tag in INK:return INK[tag]
    m=bpy.data.materials.new(('Light ' if lit else 'Paint ')+key)
    rgb=tuple((v/255)**2.2 for v in bytes.fromhex(key))+(1,)
    m.diffuse_color=rgb
    if m.node_tree is None:m.use_nodes=True
    b=m.node_tree.nodes.get('Principled BSDF')
    b.inputs['Base Color'].default_value=rgb
    b.inputs['Metallic'].default_value=.16 if lit else .42
    b.inputs['Roughness'].default_value=.27 if lit else .39
    if lit:
        b.inputs['Emission Color'].default_value=rgb
        b.inputs['Emission Strength'].default_value=2.6
    INK[tag]=m
    return m

def name(i,j):
    return f'{i+1:02} {art.ROLES[i][0]} / {j:02} '+(SLOTS[j].title() if j<12 else SYSTEMS[i])

def surfaces(i,j):
    if j<12:
        part=SLOTS[j]
        if i==0:part={'foot':'shoe','hand':'fist'}.get(part,part)
        key=art.ROLES[i][2]+'_near_'+part
        for line in (MODELS/(key+'.tri')).read_text('ascii').splitlines():
            tokens=line.split()
            dye=bytes(map(int,tokens[:3])).hex()
            if dye==SOURCES[i]:m=material(LIGHTS[i],True)
            else:m=material(dye)
            p=tuple(map(float,tokens[3:]))
            yield m,(p[0:3],p[6:9],p[3:6])
    if j not in (5,12,13):return
    fitting=art.fitting(i)
    palette=art.enamel(i)
    for s in ((-1,1) if j==5 else ((-1,) if j==12 else (1,))):
        v=[(x*.01,s*y*.01,z*.01) for x,y,z in fitting.vertices]
        for a,b,c,t in fitting.faces:
            signal=t==art.LAMP
            if signal!=(j==5):continue
            m=material(LIGHTS[i],True) if signal else material(palette[t])
            yield m,(v[a],v[c],v[b]) if s>0 else (v[a],v[b],v[c])

def piece(group,i,j):
    vertices=[];triangles=[];paints=[]
    for color,face in surfaces(i,j):
        first=len(vertices)
        vertices.extend(face)
        triangles.append((first,first+1,first+2));paints.append(color)
    data=bpy.data.meshes.new(name(i,j))
    data.from_pydata(vertices,[],triangles)
    data.update()
    assert not data.validate(),name(i,j)
    for m in dict.fromkeys(paints):data.materials.append(m)
    mapping={m:k for k,m in enumerate(data.materials)}
    for p,m in zip(data.polygons,paints):p.material_index=mapping[m]
    obj=bpy.data.objects.new(name(i,j),data)
    group.objects.link(obj)
    return obj

def build(poses):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc=bpy.context.scene
    sc.name='Six close encounters'
    sc.world=bpy.data.worlds.new('Harbor')
    sc.world.color=(.036,.054,.097)
    sc.render.fps=60;sc.frame_start=1;sc.frame_end=121
    sc.render.engine='CYCLES';sc.cycles.samples=8;sc.cycles.use_denoising=True
    sc.render.resolution_x=1800;sc.render.resolution_y=1130;sc.render.resolution_percentage=100
    sc.render.threads_mode='FIXED';sc.render.threads=6
    sc.unit_settings.system='METRIC';sc.unit_settings.scale_length=.01
    for f,tag in ((1,'Approach'),(31,'Aim'),(42,'Vanguard readies'),(57,'Tell'),(61,'Release'),(68,'Recoil'),(93,'Stun'),(121,'Recover')):
        sc.timeline_markers.new(tag,frame=f)
    for i,(label,role,*_) in enumerate(art.ROLES):
        group=bpy.data.collections.new(f'{i+1:02}   {label}   /   {SYSTEMS[i]}')
        sc.collection.children.link(group)
        root=bpy.data.objects.new(label,None)
        group.objects.link(root)
        root.location=(0,(i%3-1)*278,330 if i<3 else 78)
        root.rotation_euler.z=math.radians((14,-11,-17,17,-19,14)[i])
        root['combat_type']=role;root['reel']=f'foe{i+9:02}'
        root['movement']=SYSTEMS[i]
        root['read']='Frame 57 shows the warning. Frame 68 shows the recoil.'
        joints=[]
        for j in range(14):
            ob=piece(group,i,j)
            ob.parent=root if j<12 else joints[5]
            ob['socket']=j
            joints.append(ob)
            for frame in range(121):
                x,y,z,p,yaw,r,stretch=poses[i,frame,j]
                ob.location=(x,y,z)
                ob.rotation_euler=(-math.radians(r),-math.radians(p),math.radians(yaw))
                ob.scale=(1,1,stretch)
                for prop in ('location','rotation_euler','scale'):
                    ob.keyframe_insert(data_path=prop,frame=1+frame)
    center=Vector((0,0,222))
    bpy.ops.object.camera_add(location=(1250,0,245))
    cam=bpy.context.object;cam.name='All six';sc.camera=cam
    cam.rotation_euler=(center-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.type='ORTHO';cam.data.ortho_scale=861;cam.data.clip_end=5500
    for loc,tone,power,width in (((610,-250,780),(.82,.91,1),12500000,670),
                                 ((310,540,340),(1,.83,.61),4100000,520),
                                 ((-315,-30,610),(.53,.85,1),8500000,490),
                                 ((300,-330,60),(.49,.7,.92),1500000,310)):
        bpy.ops.object.light_add(type='AREA',location=loc)
        obj=bpy.context.object;obj.data.energy=power;obj.data.size=width;obj.data.color=tone
        obj.rotation_euler=(center-obj.location).to_track_quat('-Z','Y').to_euler()
    for a in bpy.context.screen.areas:
        if a.type=='VIEW_3D':
            v=a.spaces.active
            v.clip_end=6000
            v.region_3d.view_perspective='CAMERA'
            v.overlay.show_overlays=False
            v.shading.color_type='MATERIAL'
            v.shading.light='STUDIO'
    bpy.ops.object.select_all(action='DESELECT')
    ob=bpy.data.objects[name(0,13)]
    ob.select_set(True);bpy.context.view_layer.objects.active=ob
    sc.frame_set(57)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.filepaths.file_preview_type='NONE'
    bpy.ops.wm.save_as_mainfile(filepath=str(SCENE),compress=True)

def validate(poses):
    bpy.ops.wm.open_mainfile(filepath=str(SCENE))
    sc=bpy.context.scene
    assert len(sc.timeline_markers)==8
    joints=[(i,j,bpy.data.objects[name(i,j)]) for i in range(6) for j in range(14)]
    for i,j,ob in joints:
        assert ob.animation_data and ob.animation_data.action and len(ob.data.polygons)>0
        if j>=12:
            assert ob.parent.name==name(i,5)
            assert len(ob.data.polygons)==len(art.fitting(i).faces)-12
    n=0
    for frame in range(121):
        sc.frame_set(1+frame)
        for i,j,ob in joints:
            expect=poses[i,frame,j]
            rx,ry,rz=ob.rotation_euler
            actual=(*ob.location,math.degrees(-ry),math.degrees(rz),math.degrees(-rx),ob.scale.z)
            assert all(abs(a-b)<.001 for a,b in zip(actual,expect)),(frame,i,j,actual,expect)
            n+=1
    print('CrestStudio PASS',len(joints),'joints',n,'native Blender poses',SCENE.stat().st_size,'bytes')
    if '--stills' in ARGS:
        for frame,tag in ((57,'Tell'),(68,'Release')):
            sc.frame_set(frame)
            sc.render.filepath=str(OUT/(tag+'.png'))
            bpy.ops.render.render(write_still=True)

if __name__=='__main__':
    samples=read()
    if '--write' in ARGS:build(samples)
    validate(samples)
