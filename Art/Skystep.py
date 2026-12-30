"""Skystep. Modular salvage platforms in UE centimetres, and their three prize indicators.

blender -b --factory-startup -t 2 --disable-autoexec --python-exit-code 1 -P Art/Skystep.py
Use -- --check to compare the evaluated meshes with the shipped triangle files.
"""
from pathlib import Path
from math import pi, sin, cos
from mathutils import Vector
import bpy,sys
art=Path(__file__).resolve().parent
out=art.parent/'Content/Models'
check='--check' in sys.argv
scene=bpy.context.scene
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
mats={}
objects=[]
ink='182633'
slate='384f5c'
teal='087179'
steel='94b4bf'
ivory='e6e0bc'
gilt='e69538'
ruby='b94427'
shine='47f7e3'
ore='ffbc42'
aura='b484ff'
def material(rgb):
    if rgb not in mats:
        m=bpy.data.materials.new('Signal '+rgb if rgb in (shine,ore,aura) else 'Enamel '+rgb)
        m.diffuse_color=tuple((n/255.)**2.2 for n in bytes.fromhex(rgb))+(1.,)
        m.metallic=.72 if rgb in (ink,steel,slate,gilt) else .26
        m.roughness=.32
        mats[rgb]=m
    return mats[rgb]
def finish(c,at,rot,r):
    o=bpy.context.object
    o.location=at
    o.rotation_euler=rot
    o.data.materials.append(material(c))
    if r:
        bevel=o.modifiers.new('Edge radius','BEVEL')
        bevel.width=r
        bevel.segments=1
    objects.append((o,c))
    return o
def box(c,x,y,z,a,b,d,r=0,yaw=0,pitch=0):
    bpy.ops.mesh.primitive_cube_add(size=1)
    bpy.context.object.dimensions=(a,b,d)
    bpy.ops.object.transform_apply(location=False, rotation=False,scale=True)
    return finish(c,(x,y,z),(0,pitch,yaw),min(r,.42*min(a,b,d)))
def disk(c,x,y,z,r,h,n=12):
    bpy.ops.mesh.primitive_cylinder_add(vertices=n,radius=r,depth=h)
    finish(c,(x,y,z),(0,0,0),0)
def loop(c,at,r,t):
    bpy.ops.mesh.primitive_torus_add(major_radius=r,minor_radius=t,major_segments=32,minor_segments=6)
    finish(c,at,(pi/2,0,0),0)
def save(key,offset):
    bpy.context.view_layer.update()
    geo=bpy.context.evaluated_depsgraph_get()
    rows=[]
    assembly=bpy.data.objects.new(key,None)
    scene.collection.objects.link(assembly)
    assembly.empty_display_size=20
    for ob,rgb in objects:
        g=ob.evaluated_get(geo)
        m=g.to_mesh()
        m.calc_loop_triangles()
        color=' '.join(str(n) for n in bytes.fromhex(rgb))
        for face in m.loop_triangles:
            tri=[g.matrix_world@m.vertices[i].co for i in face.vertices]
            a,b,c=tri
            assert (b-a).cross(c-a).length>.00001, key
            coords=' '.join(f'{v:.3f}'.rstrip('0').rstrip('.') if abs(v)>=.0005 else '0' for pt in (a,c,b) for v in pt)
            rows.append(color+' '+coords+'\n')
        g.to_mesh_clear()
    for ob,rgb in objects:ob.parent=assembly
    target=out/('skystep_'+key+'.tri')
    raw=''.join(rows).encode('ascii')
    if check:assert target.read_bytes()==raw,key
    else:target.write_bytes(raw)
    print('SKYSTEP',key,len(rows),len(objects))
    objects.clear()
    assembly.location=offset
    return assembly
# Each stage rises 84 cm with 360 x 342 cm of planted contact. The inlaid
# treads, directional bars and countersunk studs stay below the collision cap.
box(ink,0,0,42,354,336,76,5)
for z in (6,75):box(slate,0,0,z,360,342,12,2)
for sign in (-1,1):
    box(teal,0,sign*166,41,332,8,52,2)
    box(teal,sign*176,0,42,8,304,56,2)
    for side in (-1,1):
        box(slate,sign*152,side*147,40,54,46,73,5)
        box(gilt,sign*156,side*152,54,47,37,18,4)
        box(ink,sign*156,side*152,39,47,37,6)
        for j in range(3):box(steel,sign*(68+j*17),side*170,46,8,2,35,0,pitch=-.31*sign)
    box(ink,0,sign*169,45,116,4,33,1)
    box(shine,0,sign*171,50,92,1,9)
    box(steel,sign*178,0,40,2,184,4)
save('hull',(0,0,0))
box(ink,0,0,80.2,357,339,5,1)
for s in (-1,1):
    box(slate,0,s*119,82,340,67,3,1)
    box(gilt,0,s*159,82.5,334,13,2.5,.5)
    box(shine,0,s*148,83,205,5,1.5)
    for j in range(-5,6):
        box(steel,j*26,s*116,83.6,11,45,.7,0,.36*s)
    for k in (-1,1):
        disk(ink,154*k,119*s,83.5,9,.9,8)
        disk(steel,154*k,119*s,83.8,4.6,.4,6)
    for j in range(3):
        x=-95+j*80
        box(shine if j==2 else ivory,x,s*33,83.35,80,17,1.3,0,-.54*s)
    if s<0:box(ink,-178,0,44,4,164,43,1.2)
    box(shine,-180,s*27,46,1,57,10).rotation_euler.x=-.30*s
save('tread',(0,0,0))
# Hinged-insignia language, readable from either direction. Each prize
# is visually distinct without relying on colour vision.
for prize,c in enumerate((ore,shine,aura)):
    loop(ink,(0,0,0),38,3.9)
    loop(c,(0,0,0),34.3,2.2)
    for i in (0,pi/2,pi,pi*1.5):
        box(gilt,40*cos(i),0,40*sin(i),12,11,9,1.4,0,-i)
    if prize==0:
        for i in range(3):
            box(c,0,0,-11+i*11,38-i*6,11,8,1.2)
    elif prize==1:
        for x in (-13,0,13):
            box(c,x,0,-4,9,11,28,1)
            box(c,x,0,14,8,10,8,1,0,.785)
    else:
        box(c,0,0,0,28,12,28,2,0,pi/4)
        box(ink,0,0,0,13,15,13,1,0,pi/4)
        for side in (-1,1):box(c,0,0,side*24,5,6,8,1)
    badge=save(('alloy','weapon','tome')[prize],((prize-1)*106,0,160))
    for f,z,r in ((1,158,0),(21,170,pi/2),(41,158,pi),(61,146,1.5*pi),(81,158,pi*2)):
        badge.location.z=z;badge.rotation_euler.z=r
        badge.keyframe_insert(data_path='location',frame=f)
        badge.keyframe_insert(data_path='rotation_euler',frame=f)
scene.frame_start=1;scene.frame_end=80;scene.frame_set(1)
if not check:
    path=art/'Skystep.blend'
    bpy.ops.wm.save_as_mainfile(filepath=str(path),compress=True)
    bpy.ops.wm.open_mainfile(filepath=str(path),load_ui=False,use_scripts=False)
    assert len(bpy.data.actions)==3
print('SKYSTEP ART PASS')
