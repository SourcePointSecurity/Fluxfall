"""Shared assembly, material and inspection tools for the eight 2K dies."""
import bpy,math
import numpy as np
from mathutils import Matrix,Euler,Vector
from pathlib import Path
import struct
from functools import lru_cache

HERE=Path(__file__).resolve().parent
ROOT=HERE.parent
DIES=('Bell','Ivy','Coal','Nacre','Astral','Knot','Flint','Wing')
def read_motion(source,magic):
    with source.open('rb') as f:
        tag,count,frames,fps,channels,width=struct.unpack('<6I',f.read(24))
        assert tag==magic and width==9
        data=np.frombuffer(f.read(),dtype='<f').reshape(count,frames,channels,width)
        assert np.isfinite(data).all()
    return data,frames,fps

def receiver(row):
    x,y,z,pitch,yaw,roll,px,py,pz=row
    # Local geometry has the same axes as the serialized rig. Unreal positive
    # pitch and roll rotate opposite to Blender's Y and X rotations.
    r=Euler((-math.radians(roll),-math.radians(pitch),math.radians(yaw)),'XYZ').to_matrix().to_4x4()
    pivot=Vector((px,py,pz))
    r.translation=Vector((x,y,z))+pivot-r.to_3x3()@pivot
    return r

def curves(ob,matrices):
    ob.rotation_mode='QUATERNION'
    points=[];quats=[];previous=None
    for m in matrices:
        q=m.to_quaternion()
        if previous is not None and previous.dot(q)<0:q.negate()
        previous=q
        points.append(tuple(m.translation));quats.append(tuple(q))
    action=bpy.data.actions.new('Motion  '+ob.name)
    slot=action.slots.new('OBJECT',ob.name)
    track=action.layers.new('Physical travel')
    strip=track.strips.new(type='KEYFRAME')
    bag=strip.channelbag(slot,ensure=True)
    animation=ob.animation_data_create()
    animation.action=action;animation.action_slot=slot
    frames=np.arange(len(points),dtype=np.float32)+1
    for prop,keys in (('location',points),('rotation_quaternion',quats)):
        for axis,v in enumerate(np.array(keys,dtype=np.float32).T):
            f=bag.fcurves.new(data_path=prop,index=axis)
            # Remove only redundant constant holds, preserving every boundary.
            keep=np.ones(len(v),dtype=bool)
            keep[1:-1]=(v[1:-1]!=v[2:])|(v[1:-1]!=v[:-2])
            f.keyframe_points.add(int(keep.sum()))
            f.keyframe_points.foreach_set('co',np.stack((frames[keep],v[keep]),axis=1).ravel())
            for k in f.keyframe_points:k.interpolation='LINEAR'
            f.update()

@lru_cache(None)
def plate(index):
    path=HERE/f'T_Atelier_{DIES[index]}.tga'
    im=bpy.data.images.load(str(path),check_existing=True)
    im.alpha_mode='CHANNEL_PACKED';im.colorspace_settings.name='Non-Color'
    assert tuple(im.size)==(2048,2048)
    if not im.packed_file:im.pack()
    return im

def linear(rgb):
    return tuple(x/3294.6 if x<=10 else ((x/255+.055)/1.055)**2.4 for x in rgb)+(1.,)
@lru_cache(None)
def alloy(index,role,pigment):
    ink=linear(pigment)
    code=bytes(pigment).hex()
    name='  '.join((DIES[index],role,code))
    m=bpy.data.materials.new(name)
    m['Source pigment']=code
    m.diffuse_color=ink
    m.use_nodes=True
    tree=m.node_tree
    p=tree.nodes.get('Principled BSDF')
    p.location=(544,1)
    tree.nodes.get('Material Output').location=(865,20)
    p.inputs['Base Color'].default_value=ink
    p.inputs['Metallic'].default_value=.25 if role=='seal' else .65
    p.inputs['Roughness'].default_value=.45 if role=='seal' else .315
    if role=='light':
        p.inputs['Metallic'].default_value=.08
        p.inputs['Emission Color'].default_value=ink
        p.inputs['Emission Strength'].default_value=3.4
        return m
    def node(kind,name,x,y):
        n=tree.nodes.new(kind);n.label=name;n.location=(x,y)
        return n
    link=tree.links.new
    image=node('ShaderNodeTexImage','2K die',-1045,90)
    image.image=plate(index)
    separate=node('ShaderNodeSeparateColor','R G tangent slope, B polish',-656,-120)
    link(image.outputs['Color'],separate.inputs['Color'])
    join=node('ShaderNodeCombineColor','Raised engraving',-405,-320)
    link(separate.outputs['Red'],join.inputs['Red'])
    link(separate.outputs['Green'],join.inputs['Green'])
    join.inputs['Blue'].default_value=1.
    normal=node('ShaderNodeNormalMap','Stamp',-92,-320)
    normal.inputs['Strength'].default_value=.35 if role=='seal' else .71
    link(join.outputs['Color'],normal.inputs['Color'])
    link(normal.outputs['Normal'],p.inputs['Normal'])
    rough=node('ShaderNodeMapRange','Brushed steel',-342,-11)
    rough.inputs['To Min'].default_value=.32 if role=='seal' else .17
    rough.inputs['To Max'].default_value=.625 if role=='seal' else .49
    link(separate.outputs['Blue'],rough.inputs['Value'])
    link(rough.outputs['Result'],p.inputs['Roughness'])
    worn=node('ShaderNodeMixRGB','Oxide wear',-34,350)
    worn.inputs[1].default_value=ink
    worn.inputs[2].default_value=tuple(min(.83,value*1.01+.038) for value in ink[:3])+(1.,)
    link(image.outputs['Alpha'],worn.inputs[0])
    link(worn.outputs[0],p.inputs['Base Color'])
    return m

def textured_mesh(name,pieces,color,period=6.31):
    m=bpy.data.meshes.new(name)
    points=[];faces=[];slots=[];materials=[];labels=[]
    for label,role,positions,polys in pieces:
        material=color(role)
        if material not in materials:materials.append(material)
        slot=materials.index(material)
        base=len(points)
        points.extend(positions)
        labels.append((label or 'Casting',base,len(points)))
        for poly in polys:
            for j in range(1,len(poly)-1):
                faces.append((base+poly[0],base+poly[j],base+poly[j+1]))
                slots.append(slot)
    assert points and faces,name
    points=np.round(np.asarray(points,dtype=np.float64),4)
    triangles=np.asarray(faces,dtype=np.int32)
    m.from_pydata(points.tolist(),[],faces)
    assert not m.validate(),name
    for material in materials:m.materials.append(material)
    m.polygons.foreach_set('material_index',np.asarray(slots,dtype=np.int32))
    # Planar projection by face. XZ for side panels, XY for top rails and YZ
    # for cut ends. Stamped detail follows a moving component through travel.
    pos=points[triangles]
    axis=np.abs(np.cross(pos[:,1]-pos[:,0],pos[:,2]-pos[:,0])).argmax(1)
    u=np.where((axis==0)[:,None],pos[:,:,1],pos[:,:,0])/period
    v=np.where((axis==2)[:,None],pos[:,:,1],pos[:,:,2])/period+u*.053
    uv=m.uv_layers.new(name='Die 2K')
    uv.data.foreach_set('uv',np.stack([u,v],axis=2).astype(np.float32).ravel())
    m.update()
    o=bpy.data.objects.new(name,m)
    for label,start,end in labels:
        group=o.vertex_groups.get(label) or o.vertex_groups.new(name=label)
        group.add(list(range(start,end)),1.,'REPLACE')
    return o

def geometry_test(o,path):
    m=o.data
    p=np.empty((len(m.vertices),3),dtype=np.float32)
    m.vertices.foreach_get('co',p.ravel())
    faces=np.empty((len(m.polygons),3),dtype=np.int32)
    m.loops.foreach_get('vertex_index',faces.ravel())
    index=np.empty(len(m.polygons),dtype=np.int32)
    m.polygons.foreach_get('material_index',index)
    pigments=np.asarray([list(bytes.fromhex(mat['Source pigment'])) for mat in m.materials])[index]
    data=np.fromstring(path.read_text('ascii'),sep=' ').reshape(-1,12)
    assert np.array_equal(pigments,data[:,:3]),o.name
    target=data[:,3:].reshape(-1,3,3)[:,[0,2,1]]
    assert np.abs(p[faces]-target).max()<.00012,o.name
    return len(faces)

def lights(scene,name,center,span,degrees=(.41,-1.,.27),samples=16):
    scene.unit_settings.system='METRIC';scene.unit_settings.scale_length=.01
    scene.world=bpy.data.worlds.new(name+'  Velvet')
    scene.world.color=(.083,.115,.155)
    r=scene.render;r.engine='CYCLES';scene.cycles.device='CPU';scene.cycles.samples=samples
    scene.cycles.max_bounces=3;scene.cycles.use_denoising=True
    r.threads_mode='FIXED';r.threads=2
    r.resolution_x=1536;r.resolution_y=848;r.resolution_percentage=100
    r.image_settings.file_format='PNG';r.image_settings.color_mode='RGB'
    scene.view_settings.view_transform='AgX';scene.view_settings.look='AgX - Medium High Contrast'
    rig=bpy.data.collections.new(name+'  Light bay')
    scene.collection.children.link(rig)
    target=Vector(center)
    def spot(n,p,size,power,hue):
        source=bpy.data.lights.new(name+'  '+n,'AREA')
        source.energy=power*span*span;source.color=hue;source.size=size*span
        o=bpy.data.objects.new(source.name,source);rig.objects.link(o)
        o.location=target+span*Vector(p)
        o.rotation_euler=(target-o.location).to_track_quat('-Z','Y').to_euler()
    spot('Dawn',(.7,-.68,1.),.92,19.,(1.,.88,.73))
    spot('Ivory',(-.41,-1.,.32),.59,7.9,(.72,.87,1.))
    spot('Silhouette',(-.28,.54,.59),.74,17.,(.59,.77,1.))
    spot('Apron',(.18,-.46,-.45),.73,2.8,(1.,.69,.42))
    camera=bpy.data.cameras.new(name+'  Inspection')
    scene.camera=bpy.data.objects.new(camera.name,camera);rig.objects.link(scene.camera)
    camera.type='ORTHO';camera.ortho_scale=span;camera.clip_end=2000.
    scene.camera.location=target+Vector(degrees).normalized()*(span*2.65)
    scene.camera.rotation_euler=(target-scene.camera.location).to_track_quat('-Z','Y').to_euler()
    r.filepath='//../Saved/AtelierChecks/'+name+'.png'

def tray(scene,output,samples=8,frame=1,percent=72):
    scene.frame_set(frame);scene.render.filepath=str(output)
    scene.cycles.samples=samples;scene.render.resolution_percentage=percent
    bpy.ops.render.render(scene=scene.name,write_still=True)
