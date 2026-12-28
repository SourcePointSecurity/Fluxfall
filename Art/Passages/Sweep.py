"""Blender readback test and independent swept-motion plate clearance."""
from math import sin,cos,radians
from pathlib import Path
import bpy
from mathutils import Vector,Matrix
from mathutils.bvhtree import BVHTree
root=Path(__file__).resolve().parents[2]
samples=0
for o in bpy.data.objects:
    if not o.type=='MESH':continue
    triangles=(root/'Content/Models'/(o.name+'.tri')).read_text('ascii').splitlines()
    assert len(triangles)==len(o.data.polygons),o.name
    for line,p in zip(triangles,o.data.polygons):
        trip=list(map(float,line.split()[3:]))
        close=max(abs(a-b)for a,b in zip(trip,(x for k in reversed(p.vertices) for x in o.data.vertices[k].co)))
        assert close<.00061,(o.name,close)
        samples+=1
assert len(bpy.data.objects)==156
print('Readback',len(bpy.data.objects),samples,'faces',flush=True)
def mesh(name):
    m=bpy.data.objects['pass_'+style+'_'+name].data
    return [v.co.copy() for v in m.vertices], [tuple(p.vertices) for p in m.polygons]
def build(pair,rot=Matrix.Identity(3),shift=(0,0,0)):
    return BVHTree.FromPolygons([rot@v+Vector(shift)for v in pair[0]],pair[1],all_triangles=True)
errors=0
for d,style in enumerate(('rise','dig','rain')):
    rotor,head,spool,axle,portal,door=map(mesh,('rotor','array','spool','axle','portal','door'))
    a,b=map(build,(head,axle))
    areas=[0,0]
    for i in range(0,360,5):
        for k,(m,t,axis,offset) in enumerate(((rotor,a,'X' if d else 'Z',(0,0,0 if d else -368)),(spool,b,'X',(132,0,0)))):
            r=Matrix.Rotation(radians(i),3,axis)
            hits=t.overlap(build(m,r,offset))
            if hits:
                # A rotating spindle shares its journal by design.
                f=[m[0][idx]for j,h in hits for idx in m[1][h]]
                outermost=max(((v.y**2+(v.x if axis=='Z' else v.z)**2)**.5)for v in f)
                areas[k]=max(areas[k],round(outermost,1))
    # Closed panels and marker motion cannot overlap a standing capsule
    # on either passage landing. The free opening must admit pursuit.
    hull=BVHTree.FromPolygons([Vector((x,y,z))for x in (-315.,315.)for y in(-446.,446.)for z in (1.,588.)],[(0,2,3,1),(6,4,5,7),(4,0,1,5),(2,6,7,3),(1,3,7,5),(2,0,4,6)])
    for i in [-1,1]:
        for k,q in enumerate([build(portal,Matrix.Rotation(0 if i>0 else radians(180),3,'Z'),(151*i,0,0)),build(door,shift=(0,794*i,0))]):
            assert not hull.overlap(q),(d,i,k)
    print('Tested',style,144,'motion samples. Radius of outermost journal contact',areas,flush=True)
    errors+=int(areas[0]>128 or areas[1]>84)
assert not errors,errors
print('Blender sweep PASS')

