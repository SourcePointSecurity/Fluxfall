"""Reopen the saved master and compare actual mesh, vertex loops and animation with the shipped data."""
import sys,bpy,math
from pathlib import Path
from mathutils import Vector
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from CisternStudio import angle,wheel
from Cistern import *
s=bpy.context.scene
obs={ob.name:ob for ob in s.objects if ob.type=='MESH'}
assert len(obs)==32
count=0;keys=0
for name,ob in obs.items():
    assert ob['runtime']==name+'.tri'
    mesh=ob.data
    pts=[tuple(p.co) for p in mesh.vertices]
    colors=[tuple(m['export_rgb'])for m in mesh.materials]
    uv=mesh.uv_layers.active.data
    assert len(uv)==3*len(mesh.polygons) and len(ob.vertex_groups)
    with open(OUT/ob['runtime'],'rt',encoding='ascii')as fd:
        for row,f in zip(fd,mesh.polygons,strict=True):
            q=list(map(float,row.split()))
            assert colors[f.material_index]==tuple(q[:3])
            a,b,c=f.vertices
            assert max(abs(d-e)for d,e in zip(pts[a]+pts[c]+pts[b],q[3:]))<.00058
            n=f.normal
            u=Vector(X if abs(n.z)>.97 else Z).cross(n).normalized()
            v=n.cross(u)
            pair=[uv[k].uv for k in f.loop_indices]
            da,db=pair[1]-pair[0],pair[2]-pair[0]
            assert da.x*db.y-da.y*db.x>0,(name,f.index)
            for j,w in zip(f.vertices,pair):
                p=Vector(pts[j])
                assert max(abs(w.x-p.dot(u)/150),abs(w.y-p.dot(v)/150))<.00001
            count+=1
for col in s.collection.children:col.hide_viewport=False
bpy.context.view_layer.update()
for f in range(1,290):
    s.frame_set(f)
    for i in range(2):
        val=obs[filename(i,'valve')]
        con=obs[filename(i,'console')]
        assert (val.location-con.location-Vector((22,0,106))).length<.0001
        assert abs(val.rotation_euler.x-wheel(f))<1.e-5
        keys+=1
        for lo in (False,True):
            ob=obs[filename(i,'rotor',lo)]
            assert ob.location.z==470
            assert ob.users_collection[0].hide_render==lo
            assert abs(ob.rotation_euler.z-angle(i,f))<1.e-5,(ob.name,f,ob.rotation_euler.z,angle(i,f))
            keys+=1
print('Reopened and verified',len(obs),'meshes',count,'triangles',keys,'motion samples')



assert len(bpy.data.scenes)==3
for i in range(2):
    scene=bpy.data.scenes[titles[i]]
    pieces=[o for o in scene.objects if 'link' in o]
    assert len(pieces)>=21
    for o in pieces:assert o.data==obs[o['link']].data
print('Verified two linked gallery studies')
