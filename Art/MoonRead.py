"""Blender readback. Verify linear colors, authoring normals and 17,820 rig transforms."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
import bpy
from mathutils import Vector
from MoonStudy import *
build()
seen=0;error=0.;sole=999;measured=set()
for i in range(3):
    scene=bpy.data.scenes[titles[i]]
    bpy.context.window.scene=scene
    for collection in scene.collection.children:collection.hide_viewport=False
    joints=[o for o in scene.objects if o.type=='MESH']
    assert len(joints)==33
    for ob in joints:
        key=ob['tri'][:-4]
        assert key==filename(i,ob['part'],ob['far'])
        if key in measured:continue
        measured.add(key)
        rows=data(key)
        assert len(ob.data.polygons)==len(rows)
        for (c,*pts),poly in zip(rows,ob.data.polygons):
            assert tuple(ob.data.materials[poly.material_index]['sRGB'])==c
            for k,p in zip(poly.vertices,pts):
                assert max(map(abs,sub(ob.data.vertices[k].co,p)))<.00052
    for f in range(1,181):
        scene.frame_set(f)
        scene.view_layers[0].update()
        for o in joints:
            k=o['part']
            p,r,sz,w=samples()[i,f][k]
            err=(o.matrix_world@Vector((1,2,3))-Vector(w)).length
            error=max(error,err);seen+=1
            assert err<.0001,(i,f,k,o.name,err)
            if k in (11,14,17,20):
                sole=min(sole,min((o.matrix_world@v.co).z for v in o.data.vertices))
print('PASS',seen,'matrices,',len(measured),'assets, max witness error',error,'minimum paw Z',sole)
assert len(measured)==63 and seen==17820 and sole>-.001
