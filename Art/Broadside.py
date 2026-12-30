"""Opening district warden vanes. Local +X faces the camera, local +Y points to port.
Run Blender 5.3 with --background --factory-startup --python Art/Broadside.py.
"""
from pathlib import Path
from math import sin,cos,pi
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Zephyr as geo
from Zephyr import beam,spokes,ball,cube,D,M,A,I,C,G,L,Q

def vane():
    geo.setup(0,'feather')
    geo.stem='broadside_vane'
    geo.colors='142336 39516a 408183 f1e5c3 a84c31 f5b65c 256779 80c0b6 b94310 fff0ff ff355c'.split()
    # Enamel pin and pivot, strapped across two swept brass plumes.
    for x,y,r,cap in [(-6,-18,13,D),(-1,-18,11,G),(1,-18,9,M),(2,-18,6,I),(3,-18,4,Q)]:
        beam((x,y,0),(x+2,y,0),r,cap,12)
    for t in spokes(6,pi/6):
        beam((1,-18+9*cos(t),9*sin(t)),(4,-18+9*cos(t),9*sin(t)),1.1,G,6)
    for s in (-1,1):
        root=(-4,-18,8*s)
        beam(root,(-7,-39,31*s),5,A,5,1)
        beam(root,(-3,-19,40*s),4,G,6,.6)
        beam(root,(-5,-10,25*s),5,D,6,3)
        # Two pairs of converging illuminated guide strips.
        for k in range(2):
            a=(1,11-18*k,24*s)
            b=(1,34-18*k,0)
            beam(a,b,7,D,8,6)
            beam((4,a[1],a[2]),(4,b[1],0),5.6,I if k==0 else G,8)
            beam((8,a[1],a[2]),(8,b[1],0),3.7,Q,6)
            ball((6,a[1],a[2]),(4,5,5),G,8,3)
            ball((9,a[1],a[2]),(2,3,3),Q,8,3)
    cube((-3,-2,0),(9,62,9),A)
    for y in (-4,3,10):
        cube((2.6,y,0),(3,3,7),G)
    ball((5,34,0),6,I,9,3)
    ball((9,34,0),4,Q,8,3)
    assert len(geo.faces)<4200 and len(set(geo.groups))<=10
    geo.write((0,117,170))
    print(geo.totals)
    if geo.bpy:
        geo.scene.frame_start=1;geo.scene.frame_end=121;geo.scene.render.fps=30
        a=geo.bpy.data.objects['broadside_vane']
        b=a.copy();geo.scene.collection.objects.link(b);b.name='Starboard'
        for side,part in ((1,a),(-1,b)):
            for k in range(13):
                t=k*pi/6
                part.rotation_euler[0]=(0 if side>0 else pi)+side*.15*sin(t)
                part.location=(0,side*(117+9*cos(t)),170+7*sin(t))
                for key in ('rotation_euler','location'):
                    part.keyframe_insert(key,frame=1+k*10)
        geo.scene.frame_set(1)
        geo.bpy.ops.wm.save_as_mainfile(filepath=str(geo.root/'Art/Broadside.blend'))
if __name__=='__main__':vane()
