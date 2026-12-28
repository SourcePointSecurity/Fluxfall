"""Reopen Railhead.blend. Verify trajectories in the authored cm space and ray-test both kinds of signal."""
import bpy,sys
from pathlib import Path
from mathutils import Vector
from mathutils.bvhtree import BVHTree
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
from RailheadQA import *
def tree(i,kind):
    rows=list(read(filename(i,kind)))
    vs=[p for _,q in rows for p in q]
    labels=[rgb for rgb,q in rows]
    tree=BVHTree.FromPolygons(vs,[(k,k+1,k+2)for k in range(0,len(vs),3)],all_triangles=True)
    return tree,labels
def visible(i):
    bvh,labels=tree(i,'landing')
    low=1.;sky=0
    for z in (96,166,225):
        for a in range(-75,76,5):
            r=radians(a)
            eye=Vector((436*cos(r),436*sin(r),z))
            hits=0
            for u in range(-28,29,4):
                for v in range(-28,29,4):
                    aim=Vector((-u*sin(r),u*cos(r),136+v))
                    p,n,j,d=bvh.ray_cast(eye,(aim-eye).normalized())
                    if j is not None and labels[j]=='ff355c':hits+=1
            low=min(low,hits/225)
            sky+=1
    print(names[i],sky,'views. Minimum visible fraction',round(low,3))
    assert low>.105
def animation():
    scene=bpy.context.scene
    for c in scene.collection.children:c.hide_viewport=False
    peak=0.;checks=0
    for f in range(1,242):
        scene.frame_set(f)
        t=(f-1)*tau/240
        for i in range(4):
            base=Vector((-970*cos(t),(i-1.5)*780,9+6*sin(4*t)))
            for m in ['car','car_lo','rotor']:
                ob=bpy.data.objects[filename(i,m)]
                ref=Vector((113,0,0))
                expected=base+ref
                if m=='rotor':
                    expected=base+Vector((0,0,310))+Vector(rot(ref,2,(1 if i%2 else -1)*(.2+tau*(1-cos(t)))))
                gap=(expected-ob.matrix_world@ref).length
                peak=max(peak,gap)
                checks+=1
    print('Trajectory',checks,'transforms, max error',peak)
    assert peak<.002
if __name__=='__main__':
    animation()
    for i in range(4):visible(i)
