"""Compare the saved Blender scene to game triangles and the encounter pose replay."""
from pathlib import Path
import sys,bpy
from mathutils import Vector
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from HighCourtQA import read
from HighCourtPose import frame,sequence
from HighCourt import *
scene=bpy.context.scene
assert scene.render.fps==30 and scene.frame_end==91
assert not any(x.library for x in bpy.data.objects)
build()
worst=[0.,0.,0.,0.]
def geometry(i,n,p):
    name=filename(i,p)
    raw=bpy.data.objects[name+' master '+str(n)].data
    assert len(raw.vertices)==sum(len(d[2])for d in models[name])
    obj=bpy.data.objects[name+' '+str(n)]
    m=obj.data
    source=list(read(i,p))
    assert len(m.polygons)==len(source)
    assert m.uv_layers['LocalDetail']
    uv=m.uv_layers['LocalDetail'].data
    for j,(rgb,a,b,c) in enumerate(source):
        f=m.polygons[j]
        slot=m.materials[f.material_index].name.split(' / ')[1]
        channel=slot.split()[0]
        assert 'critical' in slot or p!='core' or channel!='dynamic'
        assert hexof(i,channel)==rgb
        pitch=25 if channel in ('dye',('gold','steel','gilt')[i])else 61
        for v,k in zip((a,c,b),f.loop_indices):
            q=m.vertices[m.loops[k].vertex_index].co
            worst[0]=max(worst[0],max(abs(q[l]-v[l]) for l in range(3)))
            k2=f.loop_start+(k-f.loop_start+1)%3
            q2=m.vertices[m.loops[k2].vertex_index].co
            worst[1]=max(worst[1],abs((q2-q).length-(uv[k].uv-uv[k2].uv).length*pitch))
        normal=Vector(unit(cross(sub(c,a),sub(b,a))))
        assert f.normal.dot(normal)>.999
    return len(source)
triangles=0
for i in range(3):
    for n,p in enumerate(parts):
        triangles+=geometry(i,n,p)
    assert bpy.data.objects[titles[i]+' rig'].animation_data
for n in range(91):
    scene.frame_set(n+1)
    for i in range(3):
        pose=frame(i,**sequence(n))
        root=bpy.data.objects[titles[i]+' rig']
        for k,p in enumerate(parts):
            o=bpy.data.objects[filename(i,p)+' '+str(k)]
            assert o.parent==root
            xyz,(pitch,roll),scale=pose[k+1]
            worst[2]=max(worst[2],(Vector(xyz)-o.location).length)
            worst[3]=max(worst[3],abs(o.rotation_euler.x+radians(roll)),abs(o.rotation_euler.y+radians(pitch)))
            assert abs(o.scale.x-scale)<1.e-5
            assert abs(root.location.z-pose[0][0][2])<1.e-4
            assert abs(root.rotation_euler.y+radians(pose[0][1][0]))<1.e-5
            assert abs(root.scale.x-pose[0][2])<1.e-5
            if k==5:
                ctr=root.matrix_world@Vector((30,0,45))
                assert (o.matrix_world.translation-ctr).length<.001
print('Maximum position, UV edge length, pose offset in cm and angular error in radians',worst)
assert all(w<.0002 for w in worst)
print('PASS',triangles,'assembled triangles, 3 x 91 Blender poses, palette, UV metric and core centers')

