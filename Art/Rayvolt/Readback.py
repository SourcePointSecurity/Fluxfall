"""Validate the reopened Blender file against the runtime's pose and wire samples."""
from pathlib import Path
from mathutils import Matrix
from math import radians
import bpy,csv,zlib,numpy as np,io
here=Path(__file__).resolve().parent
sc=bpy.context.scene
assert 'Rayvolt   /   start here' in bpy.data.texts
assert sc.frame_end==571 and sc.render.fps==30 and sc.render.film_transparent
assert sc.frame_current==277 and sc.camera.name.startswith('Portrait')
assert sc.render.resolution_x==sc.render.resolution_y==768
groups={}
for group in bpy.data.collections:
    if group.name.startswith(('01','02')):
        group.hide_viewport=False
        groups[int(group.name[:2])]={int(o.parent.name.split()[0]):o for o in group.objects}
        assert len(group.objects)==31
assert len(groups)==2 and len([o for o in bpy.data.objects if o.type=='MESH'])==63
filament=bpy.data.objects['Current · three loops and forks']
keys=filament.data.shape_keys
assert len(keys.key_blocks)==572 and not keys.use_relative
with io.StringIO(zlib.decompress((here/'Rig.z').read_bytes()).decode('utf8')) as s:rows=list(csv.DictReader(s))
wire=np.loadtxt(io.BytesIO(zlib.decompress((here/'Arc.z').read_bytes())),dtype=np.float32).reshape(571,486)
buffer=np.zeros(486,dtype=np.float32)
count=0
visible=0
error=0.
verts=0.
for f in range(1,572):
    sc.frame_set(f)
    bpy.context.view_layer.update()
    poses={}
    for row in rows[(f-1)*31:f*31]:
        parent=int(row['parent'])
        i=int(row['joint'])
        get=lambda k:float(row[k])
        rot=lambda k,axis,sign:Matrix.Rotation(radians(sign*get(k)),4,axis)
        local=Matrix.Translation([get(key) for key in 'xyz'])@rot('yaw','Z',1)@rot('pitch','Y',-1)@rot('roll','X',-1)
        W=(Matrix.Diagonal((1.,-1.,1.,1.)) if parent<0 else poses[parent])@local
        poses[i]=W
        for group in (1,2):
            mesh=groups[group][i]
            delta=max(abs(a-b) for u,v in zip(mesh.matrix_world,W) for a,b in zip(u,v))
            assert delta<.001,(f,mesh.name,delta)
            error=max(error,delta)
            if int(row['lamp'])>=0:
                for j,k in enumerate(('lr','lg','lb')):assert abs(mesh.color[j]-.25*get(k))<.001,(f,mesh.name,k)
            count+=1
    key=keys.key_blocks[f'Charge {f:03}']
    assert abs(keys.eval_time-key.frame)<.001,(f,keys.eval_time,key.frame)
    key.data.foreach_get('co',buffer)
    assert np.max(abs(buffer-wire[f-1]))<.001,f
    dark=float(row['arcs'])<.02
    assert filament.hide_viewport==filament.hide_render==dark
    if not dark:
        obj=filament.evaluated_get(bpy.context.evaluated_depsgraph_get())
        obj.data.vertices.foreach_get('co',buffer)
        delta=np.max(abs(buffer-wire[f-1]))
        assert delta<.001,(f,delta)
        verts=max(verts,delta)
        visible+=1
msg=f'PASS {count} studio mesh transforms, max matrix difference {error:.7f}, 63 meshes, 571 frames\nPASS {wire.size//3} filament vertices, {visible} active frames, max visible vertex delta {verts:.7f}'
print(msg)

