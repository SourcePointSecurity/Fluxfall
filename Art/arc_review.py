"""Reopen the source, check the keyed parts, then rebuild from runtime triangles."""
from pathlib import Path
from collections import Counter
import sys
import bpy
from mathutils import Vector,Matrix
sys.dont_write_bytecode=True
root=Path(__file__).resolve().parent
sys.path.insert(0,str(root))
from validate import arc_budget
assets=root.parent/'Content'/'Models'
bpy.ops.wm.open_mainfile(filepath=str(root/'Arcanum.blend'))
stage=bpy.context.scene
assert (stage.frame_start,stage.frame_end,stage.render.fps)==(1,48,24)
parts={name:name for name in arc_budget}
parts.update(wolf_fore_right='wolf_fore',wolf_hind_right='wolf_hind')
nodes={name:bpy.data.objects[name] for name in parts}
raw={}
for key in arc_budget:
    rows=[line.split() for line in (assets/(key+'.tri')).read_text(encoding='ascii').splitlines()]
    raw[key]=[(tuple(map(int,row[:3])),[tuple(map(float,row[j:j+3])) for j in (9,6,3)]) for row in rows]
for name,node in nodes.items():
    # The hierarchy may animate, but a moving child must not change triangle-space pivots.
    points=[]
    for ob in node.children:
        if ob.type!='MESH':continue
        mesh=ob.data
        mesh.calc_loop_triangles()
        for tri in mesh.loop_triangles:
            for idx in tri.vertices:
                pos=ob.matrix_local@mesh.vertices[idx].co
                points.append((tuple(mesh.materials[0]['rgb']),tuple(round(x,3) for x in pos)))
    assert Counter(points)==Counter((rgb,v) for rgb,face in raw[parts[name]] for v in face),name
poses={}
feet={name:[Vector(v) for _,face in raw[parts[name]] for v in face] for name in parts if name.startswith(('wolf_fore','wolf_hind'))}
for number in range(1,50):
    stage.frame_set(number)
    world={k:v.matrix_world.copy() for k,v in nodes.items()}
    poses[number]=world
    ground=[min((world[name]@v).z for v in vs) for name,vs in feet.items()]
    assert abs(min(ground))<.006 and max(ground)<4.01,(number,ground)
    assert abs(ground[0]-ground[3])<.006 and abs(ground[1]-ground[2])<.006,(number,ground)
    assert abs(world['wolf_head'].translation.z-world['wolf_body'].translation.z-12)<.01
    assert abs(world['wolf_tail'].translation.x+46)<.01
    assert (world['fireball'].translation-world['fireball_mantle'].translation).length<.001
    low=min((world['tome_rune']@Vector(v)).z for _,face in raw['tome_rune'] for v in face)
    assert low>15,(number,low)
for key in parts:
    assert max(abs(e) for row in poses[1][key]-poses[49][key] for e in row)<.0001,key
print('Source vertex colors and pivots match all shipped triangles. 49 poses passed on 12 instances.')
# expansion initializes a fresh empty scene. Keep only the file data and sampled transforms.
from expansion import frame,paint,scene
colors={}
meshes={}
for name,tris in raw.items():
    verts=[];faces=[];ids=[];palette={}
    for rgb,face in tris:
        ids.append(palette.setdefault(rgb,len(palette)))
        if rgb not in colors:colors[rgb]=paint(bytes(rgb).hex(),bytes(rgb).hex())
        k=len(verts)
        verts.extend(face);faces.append((k,k+1,k+2))
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(verts,[],faces)
    for rgb in palette:mesh.materials.append(colors[rgb])
    mesh.polygons.foreach_set('material_index',ids)
    assert not mesh.validate(),name
    meshes[name]=mesh
for key,name in parts.items():
    obj=bpy.data.objects.new(key,meshes[name])
    scene.collection.objects.link(obj)
    obj.matrix_world=poses[7][key]
frame('ArcReview',(33,0,51),(422,-609,381),319,(1640,916))
