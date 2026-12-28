"""Reopen Blender and evaluate the staged assemblies at every 5 degree phase."""
from pathlib import Path
import sys,bpy,math
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Starfall import *
from StarfallContact import inspect
from mathutils.bvhtree import BVHTree
from mathutils import Vector
def tree(rows):
    vs=[]
    for row in rows:vs.extend(row)
    return BVHTree.FromPolygons(vs,[(k,k+1,k+2) for k in range(0,len(vs),3)],all_triangles=True)
def exported(name):
    for _,a,c,b in tris(models[name]):yield a,b,c
def plate_geo(k):
    filename='plate'+str(k)+'.tri'
    folders=(OUT,ROOT/'Saved/Undertow/Runtime/Content/Models')
    src=next(q/filename for q in folders if (q/filename).exists())
    for row in src.read_bytes().splitlines():
        t=row.split()
        yield tuple(add((5.5,0,-26),tuple(map(float,t[j:j+3]))) for j in (3,9,6))
ROOT=next(p for p in HERE.parents if (p/'Content/Models/hand_trigger.tri').exists())
def rig():
    build();inspect(True)
    bpy.ops.wm.open_mainfile(filepath=str(HERE/'Starfall.blend'))
    count=0
    for name in models:
        o=bpy.data.objects[name]
        g=o.data
        lines=(OUT/o['source']).read_bytes().splitlines()
        assert len(lines)==len(g.polygons)
        for row,f in zip(lines,g.polygons):
            a=row.split()
            assert tuple(int(u) for u in g.materials[f.material_index]['rgb'])==tuple(map(int,a[:3]))
            for k,index in zip((3,9,6),f.vertices):
                v=tuple(map(float,a[k:k+3]))
                assert math.dist(v,g.vertices[index].co)<.001
            count+=1
    print('Reopened',count,'tris',flush=True)
    for i in range(2):
        body=list(exported(deck(i)))
        static=tree(body)
        wheel=list(exported(extra[i]))
        subparts=list(bpy.data.objects[extra[i]].data.vertices)[::17]
        for f in range(1,242):
            bpy.context.scene.frame_set(f)
            obj=bpy.data.objects[extra[i]]
            for v in subparts:
                expect=add(pivots[i],rot(v.co,0,-(f-1)*tau*(4.5,-8)[i]/1800))
                assert math.dist(obj.matrix_local@v.co,expect)<.001
        for k in range(1,7):
            guard=tree(plate_geo(k))
            for t in range(0,360,5):
                rotated=[tuple(add(pivots[i],rot(v,0,radians(t))) for v in points) for points in wheel]
                rotor=tree(rotated)
                assert not rotor.overlap(guard),(i,k,t,'plate')
                if k==1:
                    contacts=rotor.overlap(static)
                    for a,b in contacts:
                        radial=min(math.hypot(y,z) for x,y,z in wheel[a])
                        assert radial<=3.5,(i,k,t,radial,rotated[a],body[b])
        print('Checked 432 armor combinations and 241 keyed phases for',roster[i])
if __name__=='__main__':rig()
