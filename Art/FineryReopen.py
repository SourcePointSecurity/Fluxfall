"""Open Finery.blend and compare each animated frame, palette and triangle to the .tri payload."""
import bpy,sys
from pathlib import Path
from mathutils import Vector
from bpy_extras.object_utils import world_to_camera_view as screen
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
import Finery as F
scene=bpy.data.scenes['Casting bench']
bpy.context.window.scene=scene
complete=0
def record(ink,p):
    return (ink,*(round(v,3)for k in p for v in k))
for i in range(24):
    scene.frame_set(i+1)
    bpy.context.view_layer.update()
    current=[o for o in scene.objects if o.instance_type=='COLLECTION' and not o.hide_render and not o.hide_viewport]
    assert len(current)==1,(i,len(current))
    obj=current[0]
    group=obj.instance_collection
    assert group['catalogue']==i and group in bpy.data.scenes['Finery gallery'].collection.children.values()
    seen=[];points=[]
    for part in group.objects:
        mesh=part.data
        assert part['mesh_basename']==f'inlay{i}'
        vs=[v.co+part.location-group.instance_offset for v in mesh.vertices]
        points.extend(vs)
        for f in mesh.polygons:
            assert len(f.vertices)==3
            a,b,c=f.vertices
            s=mesh.materials[f.material_index].name.split(' | ')[1]
            seen.append(record(F.PALETTES[i//4][s],[vs[a],vs[c],vs[b]]))
    ref=[]
    for line in (F.DEST/f'inlay{i}.tri').read_text().splitlines():
        parts=line.split()
        ref.append((bytes(map(int,parts[:3])).hex(),*map(float,parts[3:])))
    assert sorted(ref)==sorted(seen),(i,len(ref),len(seen))
    proj=[screen(scene,scene.camera,obj.matrix_world @ p) for p in points]
    x,y,z=zip(*proj)
    clearance=min(min(x),min(y),1-max(x),1-max(y))
    print(i,len(ref),'clearance',round(clearance,5))
    assert min(z)>1 and .062<clearance<.067,(i,clearance,min(z))
    complete+=len(ref)
print('Finery re-opened. All 24 symbols and study frames align.',complete,'triangles')
