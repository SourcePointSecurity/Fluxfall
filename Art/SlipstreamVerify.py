"""Blender 5.3 verification of the saved study, re-imported support, and every kinematic key."""
import bpy,sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from SlipstreamStudio import *
from SlipstreamCheck import groups,planes,rotor_test
from mathutils import Matrix
from collections import Counter
def check_mesh(name,g):
    lines=(OUT/(name+'.tri')).read_text().splitlines()
    prims=models[name]
    assert len(groups(prims,.012))==1 and not planes(prims),name
    assert len(lines)==len(g.polygons)==len(list(tris(prims)))
    unique=set();edges=Counter()
    for row,f in zip(lines,g.polygons):
        q=row.split()
        assert len(q)==12 and len(f.vertices)==3
        mat=g.materials[f.material_index]
        rgb=bytes.fromhex(mat['srgb'])
        tag=mat.name.split()[0]
        if tag=='eye':rgb=bytes((rgb[0],min(rgb[1],60),rgb[2]))
        assert bytes(map(int,q[:3]))==rgb,(name,mat.name,q[:3])
        a,b,c=f.vertices
        coords=[v for i in (a,c,b) for v in g.vertices[i].co]
        assert max(abs(v-float(w)) for v,w in zip(coords,q[3:]))<.00007,name
        u,v,w=[tuple(map(float,q[i:i+3])) for i in (3,6,9)]
        assert dot(cross(sub(v,u),sub(w,u)),cross(sub(v,u),sub(w,u)))>.000001
        key=tuple(sorted((u,v,w)))
        assert key not in unique,(name,key)
        unique.add(key);edges.update([(u,v),(v,w),(w,u)])
    assert all(edges[b,a]==val for (a,b),val in edges.items()),name
    return len(lines)
def verify():
    bpy.ops.wm.open_mainfile(filepath=str(HERE/'Slipstream.blend'))
    build()
    for col in bpy.data.collections:col.hide_viewport=False
    bpy.context.view_layer.update()
    assert len(models)==52
    assert all(n in bpy.data.meshes for n in models)
    total=sum(check_mesh(n,bpy.data.meshes[n]) for n in models)
    count=0;error=0
    for f in range(1,151):
        bpy.context.scene.frame_set(f)
        for t in NAMES:
            for n in range(3):
                for k,(p,(a,b,c),scale,power) in enumerate(poses()[t,n,f]):
                    obj=bpy.data.objects[rig_name(t,n,k)]
                    assert obj['part']==asset(t,n,mapping[k])
                    ang=Matrix.Rotation(radians(b),4,'Z')@Matrix.Rotation(-radians(a),4,'Y')@Matrix.Rotation(-radians(c),4,'X')
                    # Hidden LOD collections don't update under frame_set unless enabled.
                    expected=Matrix.Translation(p)@ang@Matrix.Diagonal(Vector((*scale,1)))
                    real=obj.matrix_basis
                    error=max(error,max(abs(real[j][i]-expected[j][i]) for j in range(3) for i in range(4)))
                    assert error<.00012,(f,t,n,k,error)
                    if k==(4 if n else 5):assert abs(obj['signal_power']-power)<.0001
                    count+=1
    print('Verified',len(models),'meshes',total,'unique triangles',count,'joint frames, max matrix error',error)
    rotor_test()
if __name__=='__main__':verify()
