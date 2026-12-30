"""Headless Blender review of the three Wildhunt mechanisms.

    blender -b --factory-startup -t 2 --python-exit-code 4 --python Art/WildhuntForgeStudio.py

Generates an editable pose study under Saved/Release13/Atelier53.
Run python -B Art/WildhuntForge.py --publish to promote the portable copy. The existing Wildhunt bodies, cuts in WildhuntForge.py and
packed 4K MechPlate source provide all geometry and surface detail.
"""
from pathlib import Path
from math import sin, cos, radians, pi
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import bpy
from mathutils import Vector, Matrix
import WildhuntForge as f

w=f.w
f.build()
assert f.packed()==f.TABLE.read_text(encoding='ascii')
w.prism()
w.weevil()
w.sentry()
output=f.HERE.parent/'Saved/Release13/Atelier53'
(output/'Art').mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.cycles.device='CPU'
scene.render.threads_mode='FIXED'
scene.render.threads=2
scene.cycles.samples=12
scene.cycles.use_denoising=True
scene.cycles.max_bounces=3
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
scene.render.resolution_x=1664
scene.render.resolution_y=678
scene.render.resolution_percentage=100
scene.render.fps=24
scene.render.filepath='//Renders/WildhuntForge.png'
scene.render.image_settings.file_format='PNG'
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
scene.world=bpy.data.worlds.new('Open hangar')
scene.world.color=(.024,.046,.088)
if scene.world.node_tree:
    scene.world.node_tree.nodes.get('Background').inputs[0].default_value=(.024,.046,.088,1.)
camera=bpy.data.cameras.new('Hangar')
camera.type='ORTHO'
camera.ortho_scale=626
camera.clip_start=5
camera.clip_end=3000
scene.camera=bpy.data.objects.new('Hangar',camera)
scene.collection.objects.link(scene.camera)
scene.camera.location=(0,-860,207)
scene.camera.rotation_euler=(Vector((0,0,110))-scene.camera.location).to_track_quat('-Z','Y').to_euler()
for x,y,z,p,b,color in [(-315,-340,380,3900000,310,(1,.83,.66)),
                         (305,-270,240,3200000,195,(.57,.79,1.)),
                         (0,140,350,4650000,340,(.69,.88,1.)),
                         (0,-160,24,490000,215,(.82,.86,1.))]:
    lamp=bpy.data.lights.new('Bay lamp',type='AREA')
    obj=bpy.data.objects.new('Bay lamp',lamp)
    scene.collection.objects.link(obj)
    obj.location=(x,y,z)
    obj.rotation_euler=(Vector((0,0,108))-obj.location).to_track_quat('-Z','Y').to_euler()
    lamp.shape='DISK'
    lamp.energy,lamp.size,lamp.color=p,b,color

plate=bpy.data.materials.new('Stamped plate')
if plate.node_tree is None:
    plate.use_nodes=True
nodes=plate.node_tree.nodes
link=plate.node_tree.links.new
p=nodes.get('Principled BSDF')
v=nodes.new('ShaderNodeVertexColor')
v.layer_name='Pigment'
link(v.outputs[0],p.inputs['Base Color'])
link(v.outputs[0],p.inputs['Emission Color'])
boost=nodes.new('ShaderNodeMath')
boost.operation='MULTIPLY'
boost.inputs[1].default_value=3.1
link(v.outputs[1],boost.inputs[0])
link(boost.outputs[0],p.inputs['Emission Strength'])
tex=nodes.new('ShaderNodeTexImage')
tex.image=bpy.data.images.load(str(f.HERE/'T_MechPlate.tga'))
tex.image.colorspace_settings.name='Non-Color'
tex.image.alpha_mode='CHANNEL_PACKED'
tex.image.pack()
assert tex.image.packed_file and tuple(tex.image.size)==(4096,4096)
tex.image.filepath_raw='//T_MechPlate.tga'
split=nodes.new('ShaderNodeSeparateColor')
xy=nodes.new('ShaderNodeCombineXYZ')
xy.inputs[2].default_value=1
link(tex.outputs[0],split.inputs[0])
for i in range(2):
    link(split.outputs[i],xy.inputs[i])
normal=nodes.new('ShaderNodeNormalMap')
normal.inputs[0].default_value=.49
link(xy.outputs[0],normal.inputs['Color'])
link(normal.outputs[0],p.inputs['Normal'])
p.inputs['Metallic'].default_value=.54
p.inputs['Roughness'].default_value=.36

# Reflection converts +X forward and +Y right to the frontal review camera.
basis=Matrix(((0,-1,0),(-1,0,0),(0,0,1)))


def color(name,new,unit):
    rgb=f.COATS[name] if new else int(w.palette[name],16)
    if (new and name=='tell') or (not new and name=='pink' and unit==2):
        rgb=(0x47e4ff,0xff36ad,0xff9e43)[unit]
    lit=1. if name in ('tell','sky','pink','hot') else .48 if name in ('ice','ember') else 0.

    def channel(x):
        v=x/255
        return v/12.92 if v<.04045 else ((v+.055)/1.055)**2.4

    return (channel(rgb>>16),channel((rgb>>8)&255),channel(rgb&255),lit)


def solid(key,parent,group,unit,sign=1,scars=False):
    new=key in f.ORDER
    pts=[]
    triangles=[]
    paint=[]
    uvs=[]
    for m,a,b,c in w.tris(w.models[key]):
        if (m in f.WEAR)!=scars:
            continue
        # New casts have the same hundredth-centimetre packing as the native table.
        poly=[Vector(tuple(round(x,2) for x in pt) if new else pt) for pt in (a,b,c)]
        if sign<0:
            poly[1],poly[2]=poly[2],poly[1]
        for pt in poly:
            pt.y*=sign
        n=(poly[2]-poly[0]).cross(poly[1]-poly[0]).normalized()
        u=Vector((1,0,0) if abs(n.z)>.97 else (0,0,1)).cross(n).normalized()
        v=n.cross(u)
        triangles.append(tuple(range(len(pts),len(pts)+3)))
        for pt in poly:
            pts.append(basis@pt)
            uvs.extend((pt.dot(u)/24,pt.dot(v)/24))
            paint.extend(color(m,new,unit))
    name=key+(' | exposed alloy' if scars else '')
    geo=bpy.data.meshes.new(name)
    geo.from_pydata(pts,[],triangles)
    geo.materials.append(plate)
    geo.uv_layers.new().data.foreach_set('uv',uvs)
    geo.color_attributes.new(name='Pigment',type='FLOAT_COLOR',domain='CORNER').data.foreach_set('color',paint)
    assert not geo.validate(), name
    geo.update()
    part=bpy.data.objects.new(name,geo)
    group.objects.link(part)
    part.parent=parent
    return part


def keyframe(obj,frame,pos,rot):
    obj.location=basis@Vector(pos)
    pitch,yaw,roll=map(radians,rot)
    mat=Matrix.Rotation(yaw,3,'Z')@Matrix.Rotation(-pitch,3,'Y')@Matrix.Rotation(-roll,3,'X')
    obj.rotation_mode='QUATERNION'
    axis=(basis@mat@basis).to_quaternion()
    if obj.rotation_quaternion.dot(axis)<0:
        axis.negate()
    obj.rotation_quaternion=axis
    obj.keyframe_insert(data_path='location',frame=frame)
    obj.keyframe_insert(data_path='rotation_quaternion',frame=frame)


scene.frame_start=1
scene.frame_end=97
for unit,family in enumerate(w.NAMES):
    group=bpy.data.collections.new(family.title())
    scene.collection.children.link(group)
    anchor=bpy.data.objects.new(family.title(),None)
    group.objects.link(anchor)
    anchor.location=((-212,0,12),(-8,0,52),(196,0,-48))[unit]
    anchor.rotation_euler.z=radians((9,-7,-10)[unit])
    joints={}
    parts=[]
    for slot,_,_ in w.pose(family,0):
        node=solid(family+'_'+slot,anchor,group,unit)
        joints[slot]=node
        parts.append(node)
    hinges=[]
    for i,name in enumerate(f.FAMILIES[unit]):
        sign=f.move(name,i,0)[2]
        node=solid(name,joints[f.JOINTS[unit][i]],group,unit,sign)
        scars=solid(name,node,group,unit,sign,True)
        for t,hidden in ((1,True),(61,True),(62,False),(84,False),(85,True)):
            scars.hide_render=hidden
            scars.hide_viewport=hidden
            scars.keyframe_insert(data_path='hide_render',frame=t)
            scars.keyframe_insert(data_path='hide_viewport',frame=t)
        hinges.append((node,name))
    for frame in range(1,98,2):
        time=(frame-1)/24.
        wind=(.70,.78,1.15)[unit]
        travel=wind-(.4 if unit==2 else 0.)
        after=time-2.25
        charge=max(0.,min(1.,(after+wind)/travel))
        if after>0:
            charge=max(0.,1.-after/.34)
        recoil=w.smooth(after/.055)*(1-w.smooth((after-.055)/.235))
        pace=1-w.smooth((time-.4)/.6)+w.smooth((time-3.1)/.8)
        phase=time*pi*2*(1.25,2.75,.5)[unit]
        for part,(slot,pos,rot) in zip(parts,w.pose(family,charge,phase,pace,recoil)):
            if unit==0 and slot=='shield':
                rot=(rot[0],rot[1],rot[2]-6*w.smooth(charge))
            keyframe(part,frame,pos,rot)
        draw=w.smooth(charge)
        for i,(part,key) in enumerate(hinges):
            s=1 if i%2 else -1
            pos,rot,_=f.move(key,i,draw,recoil,0,s*(1-draw)*pace*sin(phase),
                             (1-draw)*sin(2*phase+s*.7),.7 if 62<=frame<85 else 0.)
            keyframe(part,frame,pos,rot)
scene.frame_set(53)
bpy.ops.wm.save_as_mainfile(filepath=str(output/'Art'/'WildhuntForge.blend'),compress=True,relative_remap=False)
if '--model-only' not in sys.argv:
    scene.render.filepath=str(output/'WildhuntForge.png')
    bpy.ops.render.render(write_still=True)
print('Wildhunt Forge Blender PASS',len(scene.objects),'objects',scene.frame_end,'frames')
