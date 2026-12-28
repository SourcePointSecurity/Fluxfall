"""Reopen the studio, compare closed master geometry, keyed rotation and mounted preview."""
import bpy,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
from BreadcrumbLayout import *
build()
work=bpy.data.scenes['03 Fabrication | edit']
assert len(bpy.data.scenes)==3
seen=0
for n in ('crumb_diamond','crumb_sill','crumb_race'):
    ob=next(o for o in work.objects if o.get('part')==n+'.tri')
    verts=[p for _,tag,v,polys in models[n] for p in v]
    expected=[tag for _,tag,v,polys in models[n] for f in polys]
    assert len(ob.data.polygons)==len(expected)
    assert len(verts)==len(ob.data.vertices)
    for point,q in zip(verts,ob.data.vertices):
        assert max(map(abs,sub(point,q.co)))<.00004
        seen+=1
    for m,poly in zip(expected,ob.data.polygons):
        assert bytes(list(ob.data.materials[poly.material_index]['rgb'])).hex()==palette[m]
gate=bpy.data.scenes['02 Egress | mask']
mount=next(ob for ob in gate.objects if ob.name.startswith('Mounted sill'))
assert len(mount.data.polygons)==72
scene=bpy.data.scenes['01 Relay | rotation']
for frame in range(1,122):
    scene.frame_set(frame)
    a,b=(scene.objects[k].rotation_euler.z for k in ['crumb_race','crumb_diamond'])
    assert abs(a-b)<.00001
    if frame in (1,61,121):assert abs(a-(frame-1)*pi/240)<.00001
print('PASS',seen,'vertices, color IDs, threshold and 121-frame paired rotation')

