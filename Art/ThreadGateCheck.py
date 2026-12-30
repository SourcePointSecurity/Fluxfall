"""Validate the four authored game meshes and a two-post pose in Blender."""
from pathlib import Path
from math import isfinite
import sys
root=Path(__file__).resolve().parents[1]
tri=root/'Content'/'Models'
total=0
for n in ('jamb','wheel','wing','sill'):
    data=(tri/f'threadgate_{n}.tri').read_bytes()
    assert len(data)<1024*1024
    faces=data.splitlines()
    assert 0<len(faces)<9300
    colors=set()
    for line in faces:
        a=line.split()
        assert len(a)==12
        rgb=tuple(map(int,a[:3]))
        colors.add(rgb)
        assert min(rgb)>=0 and max(rgb)<=255
        assert rgb[0]<255 or rgb in [(255,53,92),(255,240,255)]
        assert all(len(x.partition(b'.')[-1])<=3 for x in a[3:])
        xyz=list(map(float,a[3:]))
        assert all(isfinite(x) and abs(x)<1024 for x in xyz)
        u,v=([xyz[3*i+j]-xyz[j] for j in range(3)] for i in (1,2))
        assert sum((u[j]*v[j-1]-v[j]*u[j-1])**2 for j in range(3))>1e-9
    assert (255,53,92) in colors and len(colors)<=10
    total+=len(faces)
print('PASS ThreadGate files 4, triangles',2*total)
try:
    import bpy
except ImportError:
    sys.exit(0)
from mathutils import Vector
bpy.ops.wm.open_mainfile(filepath=str(root/'Art'/'ThreadGate.blend'))
scene=bpy.context.scene
for n in ('Thread_L','Thread_R'):
    root_obj=bpy.data.objects[n]
    assert len(root_obj.children)==4
    for key in ('wheel','wing'):
        obj=next(o for o in root_obj.children if key in o.name)
        scene.frame_set(1)
        initial=obj.rotation_euler.x
        scene.frame_set(51)
        assert abs(obj.rotation_euler.x-initial)>.3
print('PASS paired wing and wheel loops')
if '--render' in sys.argv:
    scene.frame_set(61)
    scene.render.engine='CYCLES';scene.cycles.samples=5;scene.cycles.use_denoising=True
    scene.render.resolution_x=780;scene.render.resolution_y=430;scene.render.resolution_percentage=100
    scene.render.image_settings.file_format='PNG'
    scene.world=bpy.data.worlds.new('Background');scene.world.color=(.095,.14,.22)
    bpy.ops.mesh.primitive_plane_add(size=5000,location=(0,0,-1))
    plane=bpy.context.object
    mat=bpy.data.materials.new('Ground');mat.diffuse_color=(.026,.038,.058,1)
    plane.data.materials.append(mat)
    for loc,col,energy,spread in [((-175,265,440),(1,.84,.69),1950000,310),((130,-330,380),(.35,.69,1),2400000,220),((-255,-90,145),(.81,.9,1),960000,300)]:
        bpy.ops.object.light_add(type='AREA',location=loc)
        light=bpy.context.object;light.data.color=col;light.data.energy=energy;light.data.size=spread
        light.rotation_euler=(Vector((0,0,132))-light.location).to_track_quat('-Z','Y').to_euler()
    bpy.ops.object.camera_add(location=(-980,160,305))
    cam=bpy.context.object;scene.camera=cam
    cam.data.type='ORTHO';cam.data.ortho_scale=542;cam.data.clip_end=4000
    cam.rotation_euler=(Vector((0,0,114))-cam.location).to_track_quat('-Z','Y').to_euler()
    scene.render.filepath=str(root/'Saved'/'Release13'/'ThreadGate.png')
    bpy.ops.render.render(write_still=True)
