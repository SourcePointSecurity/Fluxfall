"""Rotation clearance from exported data, no bpy scene needed. Run inside Blender for mathutils."""
from pathlib import Path
import sys,math
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Cistern import *
from mathutils.bvhtree import BVHTree
from mathutils import Vector
def read(i,k):
    buf=[]
    for row in (OUT/(filename(i,k)+'.tri')).read_text().splitlines():
        n=list(map(float,row.split()))[3:]
        buf.extend((tuple(n[:3]),tuple(n[3:6]),tuple(n[6:])))
    return buf
def tree(pts):
    return BVHTree.FromPolygons(pts,[(j,j+1,j+2) for j in range(0,len(pts),3)],all_triangles=True,epsilon=0)
def inspect(i):
    for tier in ('','_lo'):
        lower=read(i,'base'+tier);upper=read(i,'rotor'+tier)
        gap=470+min(v[2]for v in upper)-max(v[2]for v in lower)
        assert 1<=gap<=4
        body=tree(lower)
        for a in range(36):
            # Verify material on every horizontal ray through the central support.
            ca,sa=cos((a+.031)*tau/36),sin((a+.031)*tau/36)
            for z in range(6,456,8):
                _,_,_,distance=body.ray_cast((500*ca,500*sa,z+.129),(-ca,-sa,0),420)
                assert distance and distance<=401,(i,tier,a,z,distance)
        support=sum(t[2]<3 and hypot(*t[:2])<=(166 if i==0 else 136) for t in upper)
        assert support>=12 and tree(upper).ray_cast((.21,.13,-1),(0,0,1),3)[0]!=None,(i,support)
        print(names[i],tier,'360 degree rotor clearance',gap,'cm')
    fixed=read(i,'console')
    mobile=read(i,'valve')
    post=tree(fixed)
    minimum=100.
    # Only the inserted journal may enter the static console.
    for deg in range(360):
        wheel=[add((22,0,106),rot(p,0,radians(deg))) for p in mobile]
        collisions=tree(wheel).overlap(post)
        assert collisions,(i,deg,'detached shaft')
        for ti,_ in collisions:
            assert all(hypot(q[1],q[2]-106)<8.22 for q in wheel[ti*3:ti*3+3]),(deg,ti)
        for p in wheel[::13]:
            if hypot(p[1],p[2]-106)>10:
                minimum=min(minimum,post.find_nearest(p)[3])
    assert minimum>.5,minimum
    print(names[i],'360 valve poses, crank/plate sample clearance %.2f cm'%minimum)
for i in range(2):inspect(i)
