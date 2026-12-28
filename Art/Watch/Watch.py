"""Build all three original Redoubt kits and pose their marquee mechanisms."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
sys.dont_write_bytecode=True
import Craftsman, Vistas, Paths, Outworks, Engines, Craft, Freight
from Builder import *
for d in range(3):
    Craftsman.build(d)
    Vistas.build(d)
    Paths.build(d)
    Outworks.build(d)
    Craft.build(d)
    Freight.build(d)
    Engines.tower(d)
    (Engines.sails,Engines.gongwork,Engines.salvage)[d]()
assert len(catalog)==180,len(catalog)
print('Watch',len(totals),'models',sum(totals.values()),'triangles')
if bpy:
    scene.frame_start=1
    scene.frame_end=562
    scene.render.fps=30
    for name,p in catalog:
        o=bpy.data.objects[name]
        line,tag=name.split('_')[1:]
        d=codes.index(line)
        dur=(15.8,12.6,18.4)[d]
        if tag in ('crown','bearing','drop','axle','pylon'):
            shift={'crown':(580,0,1620),'bearing':(672,0,1620),'drop':(1003,0,1178),'axle':(428,0,1620),'pylon':(0,0,0)}[tag]
            p=add((60100.,32842*d,3210.),shift)
            o.location=p
        if tag in ('crown','bearing','drop','lever','banner','brace','swarm','screen'):
            for j in range(96):
                t=j*6/30.
                a=t*2*pi/dur
                w=.5-.5*cos(a)
                u=w*w*(3.-2.*w)
                o.rotation_euler.x=0.
                if tag=='crown':o.rotation_euler.x=(a,radians(9*sin(a)),radians(-18+36*u))[d]
                if tag=='bearing':o.rotation_euler.x=-1.6*a
                if tag=='lever':o.rotation_euler.x=radians(61*w)
                if tag=='drop':o.location.z=p[2]-(152*w,882*u,768*u)[d]
                if tag=='banner':o.rotation_euler.x=.21*sin(t*2.91)
                if tag=='brace':o.location.z=p[2]+3.7*w
                if tag=='screen':o.location.z=p[2]+336*u
                if tag=='swarm':o.location.y=p[1]+348*sin(a)
                o.keyframe_insert(data_path='rotation_euler',frame=1+j*6)
                o.keyframe_insert(data_path='location',frame=1+j*6)
    scene.frame_set(1)
    bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art/Watch/Watch.blend'),compress=True)

