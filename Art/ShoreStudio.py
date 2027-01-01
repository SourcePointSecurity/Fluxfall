"""Create the editable animation library and render the in-game portraits.

Blender 5.3: blender --background --factory-startup --python Art/ShoreStudio.py -- --write
Requires the matching Art/ShorePoses.z clip from Rounds/ShoreMotion.cpp.
With --draft the only outputs are low resolution contact renders in QA/Shore.
"""
import sys,os,math,zlib
from pathlib import Path
from math import radians,cos,sin
import bpy
import numpy as np
from mathutils import Euler,Vector
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
from ShorePets import Sculpt,SPECS,LABELS,ROOT,palette,d
DRAFT='--draft' in sys.argv
WRITE='--write' in sys.argv
assert DRAFT!=WRITE
N=300
DEST=ROOT/'Art'/'ShorePets.blend'
QA=ROOT/'QA'/'Shore'
FRAMING={11:(27,44,27),12:(12,27,12),13:(55,42,17),14:(99,51,18),
         15:(155,43,28),16:(82,31,29),17:(178,39,24),18:(41,47,18),
         19:(69,28,23),20:(174,15,33)}
def linear(s):return tuple(v/3294.6 if v<=10 else ((v/255+.055)/1.055)**2.4 for v in bytes.fromhex(s))+(1,)
def ceramic(id,label):
    mat=bpy.data.materials.new(LABELS[id-11]+' / '+label)
    cols=palette(id)
    rgba=linear(cols['glow' if label=='cue' else 'bone' if label=='star' else label])
    mat.diffuse_color=rgba;mat.use_nodes=True
    graph=mat.node_tree;nodes=graph.nodes
    p=nodes.get('Principled BSDF')
    p.inputs['Base Color'].default_value=rgba
    hard=label in ('joint','brass','polish','trim','steel')
    p.inputs['Roughness'].default_value=.28 if hard else .42
    p.inputs['Metallic'].default_value=.77 if hard else .18
    if label in ('cue','star'):
        p.inputs['Emission Color'].default_value=rgba
        p.inputs['Emission Strength'].default_value=2.8 if label=='cue' else 1.5
    else:
        p.inputs['Coat Weight'].default_value=.22
        scale=nodes.new('ShaderNodeTexCoord');scale.location=(-980,60)
        noise=nodes.new('ShaderNodeTexNoise');noise.location=(-760,60)
        noise.inputs['Scale'].default_value=2.9 if hard else 1.26
        noise.inputs['Detail'].default_value=3.4
        graph.links.new(scale.outputs['Object'],noise.inputs['Vector'])
        relief=nodes.new('ShaderNodeBump');relief.location=(-440,-85)
        relief.inputs['Strength'].default_value=.14
        relief.inputs['Distance'].default_value=.054
        graph.links.new(noise.outputs['Fac'],relief.inputs['Height'])
        graph.links.new(relief.outputs['Normal'],p.inputs['Normal'])
        mix=nodes.new('ShaderNodeMixRGB');mix.location=(-465,225)
        mix.inputs[1].default_value=tuple(c*.65 for c in rgba[:3])+(1.,)
        mix.inputs[2].default_value=tuple(min(c*1.18+.014,1.) for c in rgba[:3])+(1.,)
        graph.links.new(noise.outputs['Fac'],mix.inputs[0])
        graph.links.new(mix.outputs['Color'],p.inputs['Base Color'])
    return mat

def animation(ob,frames,selected):
    # Reflect Y and yaw into Blender coordinates, preserving the positive
    # roll around each forward axis. Keep quaternion signs continuous.
    ob.rotation_mode='QUATERNION'
    keys=[];previous=None
    for x,y,z,p,a,r,sx,sy,sz in frames:
        q=Euler((radians(r),-radians(p),-radians(a)),'XYZ').to_quaternion()
        if previous is not None and q.dot(previous)<0:q.negate()
        previous=q
        keys.append((x,-y,z,*q,sx,sy,sz))
    if DRAFT:
        row=keys[selected-1]
        ob.location=row[:3];ob.rotation_quaternion=row[3:7];ob.scale=row[7:]
        return
    act=bpy.data.actions.new(ob.name+' / Field')
    slot=act.slots.new('OBJECT',ob.name)
    layer=act.layers.new('Articulated response')
    strip=layer.strips.new(type='KEYFRAME')
    bag=strip.channelbag(slot,ensure=True)
    data=ob.animation_data_create()
    data.action=act;data.action_slot=slot
    keys=np.asarray(keys,dtype=np.float32).T
    for column,values in enumerate(keys):
        channel,index=('location',column) if column<3 else ('rotation_quaternion',column-3) if column<7 else ('scale',column-7)
        if np.ptp(values)<1.e-6:
            getattr(ob,channel)[index]=values[0]
            continue
        f=bag.fcurves.new(data_path=channel,index=index)
        f.keyframe_points.add(N)
        f.keyframe_points.foreach_set('co',np.stack((np.arange(1,N+1,dtype=np.float32),values),axis=1).ravel())
        for k in f.keyframe_points:k.interpolation='LINEAR'
        f.update()

def body(s,id,model,motion):
    col=bpy.data.collections.new(LABELS[id-11]);s.collection.children.link(col)
    mats={};pieces=[]
    for n,(key,kind,origin,parent,index) in enumerate(model.bones):
        verts=[];faces=[];surfaces=[];polish=[]
        for part,ma,points,fs in d.models[key]:
            offset=len(verts)
            verts.extend((x,-y,z) for x,y,z in points)
            faces.extend(tuple(offset+a for a in f[::-1]) for f in fs)
            surfaces.extend([ma]*len(fs))
            polish.extend([part=='Enamel']*len(fs))
        mesh=bpy.data.meshes.new(key)
        mesh.from_pydata(verts,[],faces)
        assert not mesh.validate(),key
        mesh.update()
        materials={}
        for role in dict.fromkeys(surfaces):
            if role not in mats:mats[role]=ceramic(id,role)
            materials[role]=len(materials)
            mesh.materials.append(mats[role])
        for poly,token,smooth in zip(mesh.polygons,surfaces,polish):
            poly.material_index=materials[token];poly.use_smooth=smooth
        ob=bpy.data.objects.new(key,mesh);col.objects.link(ob)
        ob['Mode']=kind;ob['Order']=n
        if parent!=-1:ob.parent=pieces[parent]
        pieces.append(ob)
        animation(ob,motion[:,n,:],FRAMING[id][0])
    return col

def prepare(s):
    s.name='Far Shore companions'
    s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
    s.render.engine='CYCLES'
    s.cycles.device='CPU';s.cycles.samples=5 if DRAFT else 20
    s.cycles.max_bounces=3;s.cycles.use_denoising=True
    s.render.threads_mode='FIXED';s.render.threads=3
    s.render.film_transparent=True
    s.render.resolution_x=s.render.resolution_y=448 if DRAFT else 1536
    s.render.resolution_percentage=100
    s.render.image_settings.file_format='PNG';s.render.image_settings.color_mode='RGBA'
    s.world=bpy.data.worlds.new('Offshore light');s.world.color=(.23,.28,.38)
    s.view_settings.view_transform='AgX';s.view_settings.look='AgX - Medium High Contrast'
    s.render.fps=30;s.frame_start=1;s.frame_end=N
    for n,title in [(1,'Lookout'),(53,'Call'),(76,'Stride'),(120,'Vault'),(150,'Bank'),(174,'Prime'),(187,'Strike'),(218,'Spell link'),(255,'Release'),(285,'Celebrate')]:
        s.timeline_markers.new(title,frame=n)
    col=bpy.data.collections.new('Studio');s.collection.children.link(col)
    for label,at,size,power,tint in [
        ('Canopy',(112,-74,143),83,246000,(1.,.95,.81)),
        ('Breakers',(-106,80,102),73,314000,(.57,.79,1.)),
        ('Silt',(117,116,47),94,131000,(.77,.87,1.)),
        ('Amber',(-87,-92,44),45,91700,(1.,.39,.15)),
        ('Fill',(71,-17,-51),53,48100,(.76,.93,1.))]:
        light=bpy.data.lights.new(label,'AREA')
        light.size=size;light.energy=power;light.color=tint
        o=bpy.data.objects.new(label,light);col.objects.link(o)
        o.location=at;o.rotation_euler=(Vector((0,0,13))-o.location).to_track_quat('-Z','Y').to_euler()
    cam=bpy.data.cameras.new('Cabinet lens')
    s.camera=bpy.data.objects.new('Inspection',cam);col.objects.link(s.camera)
    cam.type='ORTHO';cam.clip_end=2000
def pick(s,i,bank):
    for cid,col in bank.items():
        col.hide_render=col.hide_viewport=cid!=i
    frame,az,el=FRAMING[i]
    s.frame_set(frame);bpy.context.view_layer.update()
    axis=Vector((cos(radians(az))*cos(radians(el)),-sin(radians(az))*cos(radians(el)),sin(radians(el))))
    rot=axis.to_track_quat('Z','Y');inv=rot.inverted()
    samples=[inv@(ob.matrix_world@v.co) for ob in bank[i].objects for v in ob.data.vertices]
    bounds=np.asarray([tuple(p) for p in samples])
    span=bounds.max(axis=0)-bounds.min(axis=0)
    loc=rot@Vector((bounds.min(axis=0)+.5*span).tolist())
    s.camera.location=loc+axis*270.
    s.camera.rotation_euler=rot.to_euler()
    s.camera.data.ortho_scale=max(span[:2])/.895
    return span
def run():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    QA.mkdir(exist_ok=True,parents=True)
    data=np.frombuffer(zlib.decompress((ROOT/'Art'/'ShorePoses.z').read_bytes()),'<f4')
    assert data.size==N*244*9
    s=bpy.context.scene
    prepare(s);bank={};cursor=0
    for i in SPECS:
        temp=Sculpt(i)
        end=cursor+len(temp.bones)*9*N
        poses=data[cursor:end].reshape(N,len(temp.bones),9);cursor=end
        bank[i]=body(s,i,temp,poses)
    assert sum(len(c.objects) for c in bank.values())==244
    if WRITE:
        pick(s,15,bank)
        s.render.filepath='//../QA/Shore/Studio.png'
        bpy.ops.wm.save_as_mainfile(filepath=str(DEST),compress=True)
    for i in SPECS:
        span=pick(s,i,bank)
        path=QA/('Draft%d.png'%i) if DRAFT else ROOT/'Content'/'Portraits'/('Pet%d.png'%i)
        s.render.filepath=str(path)
        bpy.ops.render.render(write_still=True)
        assert path.stat().st_size>20000
        print('ShoreStudio rendered',LABELS[i-11],np.round(span,2),'cm',flush=True)
    print('ShoreStudio PASS 10 companions 244 joints 300 frames',flush=True)
if __name__=='__main__':run()
