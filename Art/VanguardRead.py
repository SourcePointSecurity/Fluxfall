"""Blender readback. Verify linear colors, authoring normals and 27,720 rig transforms."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
import bpy
from mathutils import Vector
from VanguardStudy import *
build()
seen=0;error=0.;sole=999;measured=set()
for i in range(1,5):
    scene=bpy.data.scenes[titles[i-1]]
    bpy.context.window.scene=scene
    for collection in scene.collection.children:collection.hide_viewport=False
    joints=[o for o in scene.objects if o.type=='MESH']
    assert len(joints)==33
    for ob in joints:
        key=ob['tri'][:-4]
        assert key==asset(i,ob['part'],ob['far'])
        if key in measured:continue
        measured.add(key)
        cs,vs=read(key);rows=list(zip(map(tuple,cs),*vs.transpose((1,0,2))))
        assert len(ob.data.polygons)==len(rows)
        for (c,*pts),poly in zip(rows,ob.data.polygons):
            assert tuple(ob.data.materials[poly.material_index]['sRGB'])==c
            for k,p in zip(poly.vertices,pts):
                assert max(map(abs,sub(ob.data.vertices[k].co,p)))<.00052
    for f in range(1,211):
        scene.frame_set(f)
        scene.view_layers[0].update()
        for o in joints:
            k=o['part']
            p,r,sz,spin,w,flags=samples()[i,f][k]
            err=(o.matrix_world@Vector((1,2,3))-Vector(w)).length
            error=max(error,err);seen+=1
            assert err<.0001,(i,f,k,o.name,err)
            if k in (9,10):
                sole=min(sole,min((o.matrix_world@v.co).z for v in o.data.vertices))
assert len(measured)==88 and seen==27720 and sole>-.001
print('PASS',seen,'matrices,',len(measured),'assets, max witness error',error,'minimum boot Z',sole)
