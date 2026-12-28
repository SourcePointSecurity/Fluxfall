"""Run on the saved .blend via Blender --background."""
import bpy
from mathutils import Vector
from bpy_extras.object_utils import world_to_camera_view
sc=bpy.context.scene
C=sc.collection.children
assert len(C)==10 and sc.render.film_transparent
assert sc.render.engine=='CYCLES' and sc.cycles.device=='CPU' and sc.render.threads==1
assert len([o for o in sc.objects if o.type=='LIGHT'])==6
# Source-mesh watertightness and projection constraints, without evaluating every bevel.
total=0
for j,g in enumerate(C):
    assert g['Die index']==j
    assert g.hide_render==(j not in (0,7,9))
    assert g.hide_viewport==g.hide_render
    v=0
    margin=1
    for o in g.objects:
        assert o.type=='MESH'
        m=o.data
        assert len(m.materials)==1 and len(m.polygons)>3
        refs={}
        for f in m.polygons:
            assert f.area>.000001
            for k in f.edge_keys:refs[k]=refs.get(k,0)+1
        assert set(refs.values())=={2}
        v+=len(m.vertices)
        for pt in o.bound_box:
            p=world_to_camera_view(sc,sc.camera,o.matrix_world@Vector(pt))
            margin=min(margin,p.x,p.y,1-p.x,1-p.y)
            assert p.z>0
    assert margin>.022,(j,margin)
    print(g.name,len(g.objects),'elements',v,'vertices',round(margin,3),'canvas margin')
    total+=v
print('PASS studio reopened',total,'source vertices')
