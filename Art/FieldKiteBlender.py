"""One editable Highline Support study with petal hinges and operator pins."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import bpy
from mathutils import Vector
from FieldKite import *
create()
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
scene.render.fps=24
scene.render.threads_mode='FIXED'
scene.render.threads=2
scene.frame_start=1
scene.frame_end=97
materials={}
for key,rgb in PALETTE.items():
    m=bpy.data.materials.new(key)
    m['rgb']=rgb
    m.diffuse_color=tuple(u/3294.6 if u<=10 else ((u/255+.055)/1.055)**2.4 for u in rgb)+(1,)
    materials[key]=m
meshes={}
def edit(name,ordinal=0):
    col=bpy.data.collections.new(name+str(ordinal))
    scene.collection.children.link(col)
    pivot=bpy.data.objects.new(name,None)
    col.objects.link(pivot)
    pivot.empty_display_size=.5
    if name not in meshes:
        meshes[name]=[]
        for label,mat,pts,faces in library[name]:
            mesh=bpy.data.meshes.new(label)
            mesh.from_pydata(pts,[],[(p[0],p[j],p[j+1]) for p in faces for j in range(1,len(p)-1)])
            assert not mesh.validate()
            mesh.materials.append(materials[mat])
            mesh.update()
            meshes[name].append(mesh)
    for mesh in meshes[name]:
        ob=bpy.data.objects.new(mesh.name,mesh)
        col.objects.link(ob)
        ob.parent=pivot
    return pivot
edit('kite_body')
for i in range(3):
    ob=edit('kite_arm',i)
    ob.location,yaw=hinge(i)
    ob.rotation_euler.z=radians(yaw)
    ob['socket_cm']=(22.,0.,-4.5)
    for f in range(1,98):
        t=(f-1)/96
        ob.rotation_euler.y=-radians(6-18*cos(tau*t))
        ob.keyframe_insert('rotation_euler',index=1,frame=f)
for j,n in enumerate(['tern','briar']):
    ob=edit(n)
    # Display transforms only. The local coordinates stay in receiver space.
    ob.rotation_euler.z=pi
    ob.scale=(2.5,2.5,2.5)
    ob.location=(-15,-28+32*j,-29)
cam=bpy.data.cameras.new('Scout study')
obj=bpy.data.objects.new('Scout study',cam)
scene.collection.objects.link(obj)
obj.location=(151,-48,32)
obj.rotation_euler=(Vector((0,0,-6))-obj.location).to_track_quat('-Z','Y').to_euler()
cam.type='ORTHO';cam.ortho_scale=95
scene.camera=obj
scene.render.engine='BLENDER_WORKBENCH'
scene.render.resolution_x=1100;scene.render.resolution_y=720
scene.display.shading.color_type='MATERIAL'
scene.display.shading.show_cavity=True
scene.display.shading.cavity_type='BOTH'
scene.view_settings.view_transform='Standard'
for area in bpy.context.screen.areas:
    if area.type=='VIEW_3D':
        area.spaces.active.region_3d.view_perspective='CAMERA'
        area.spaces.active.overlay.show_overlays=False
        area.spaces.active.shading.color_type='MATERIAL'
scene.frame_set(49)
bpy.ops.wm.save_as_mainfile(filepath=str(BASE/'FieldKite.blend'),compress=True)
bpy.ops.wm.open_mainfile(filepath=str(BASE/'FieldKite.blend'))
scene=bpy.context.scene
for f in range(1,98):
    scene.frame_set(f)
    for i in range(3):
        ob=bpy.data.objects['kite_arm'+('.%03d'%i if i else '')]
        p,yaw=hinge(i)
        r=(6-18*cos(tau*(f-1)/96),yaw,0)
        expected=add(p,spin((22,0,-4.5),r))
        assert math.dist(ob.matrix_world@Vector((22,0,-4.5)),expected)<.001
for n in library:
    actual=Counter()
    for ob in bpy.data.objects[n].children:
        m=ob.data
        rgb=tuple(m.materials[0]['rgb'])
        for poly in m.polygons:
            for j in poly.vertices:actual[rgb,tuple(round(q,3) for q in m.vertices[j].co)]+=1
    desired=Counter((c,q) for c,*tri in deserialize(data(n,DEST)) for q in tri)
    for (rgb,q),count in (actual-desired).items():
        assert any(c==rgb and math.dist(q,v)<.0018 for c,v in desired)
    assert sum(actual.values())==sum(desired.values())
print('PASS deployed vertex/color checks and 291 transformed emitter positions')
