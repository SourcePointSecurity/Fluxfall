"""Thread the Gate. Blender 5.3.1, +X across the aperture, +Y outboard."""
from pathlib import Path
from math import sin,cos,pi,radians
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Zephyr as z
from Zephyr import beam,ball,pipe,cube,leaf,arc,add,polar,spokes,D,M,A,I,C,G,L,F,B,S,Q
palette="101b35 293b5a 138790 efe9c7 a34231 efb452 402c35 98ead6 75462e fff0ff ff355c"
keys=['jamb','wheel','wing','sill']
def begin(n):
    z.setup(0,n)
    z.colors=palette.split()
    z.stem='threadgate_'+n
def end():
    z.write((0,0,0))
def face(y,h,r,w,t,mat,n=14):
    beam((-t,y,h),(t,y,h),r,mat,n)
def ring(x,y,h,r,a,b,w,t,mat,n=10):
    q=len(z.pts);arc((0,0,0),r,a,b,w,t,mat,n)
    z.pts[q:]=[add((x,y,h),(k,i,j)) for i,j,k in z.pts[q:]]
def post():
    begin('jamb')
    # Anchored steel tripod with a telescoping piston and braided windings.
    for at,r,w,m in [(2,20,5,D),(6,18,3,M),(9,15,3,G),(16,12,13,D),(26,10,9,A),(31,9,4,I)]:
        pipe((0,0,at),r,w,m,8)
    for yaw in spokes(4,pi/4):
        beam(polar(17,yaw,5),polar(8,yaw,31),2.2,G,6)
        pipe(polar(16,yaw,8),2.4,3,I,7)
    pipe((0,0,94),6.4,124,D,8)
    for zz in [39,68,97,126]:
        pipe((0,0,zz),7.8,6,M,8)
        pipe((0,0,zz+5),8,2,G,8)
        pipe((0,0,zz+8),7,2,Q,8)
        for s in (-1,1):
            cube((7*s,0,zz+18),(1.5,5.5,15),A)
            cube((7.8*s,0,zz+18),(1.2,2.5,11),Q)
    for s in (-1,1):
        beam((s*2,8,21),(s*3,10,160),1.8,I,7)
        beam((s*2,-8,24),(s*2,-9,152),1.4,G,7)
    # Helical brass coil around the top of each post.
    for i in range(24):
        beam(polar(8,pi*i/5,134+i),polar(8,pi*(i+1)/5,135+i),1.1,G,5)
    pipe((0,0,160),9,8,I,9);pipe((0,0,166),8,8,C,8)
    for s in (-1,1):
        beam((0,s*3,165),(0,s*18,181),2.8,M,7)
        beam((0,s*18,181),(0,s*20,199),2.2,G,7)
        beam((0,s*17,197),(0,s*22,197),3.7,I,8)
    end()
def clock():
    begin('wheel')
    face(0,0,7,0,4,D,12)
    face(0,0,4,0,5.5,Q,8)
    for t in spokes(4):
        ring(0,0,0,16,t+.045,t+pi*.5-.045,4.8,6.5,A,7)
        ring(0,0,0,19,t+.15,t+pi*.5-.08,1.8,8,I,6)
        beam((0,3*cos(t),3*sin(t)),(0,15*cos(t),15*sin(t)),1.9,G,7)
        for s in (-1,1):
            ring(3.9*s,0,0,15.7,t+.22,t+1.23,2.4,1.6,Q,6)
        cube((0,17*cos(t),17*sin(t)),(7,3,3),M)
        face(17*cos(t),17*sin(t),1.35,0,4.1,G,7)
    end()
def wing():
    begin('wing')
    # Twin layered fans emerge over the dial when the gate opens. Each
    # side is painted, so a player can run through and look back at it.
    face(0,0,4,0,5,M)
    face(0,0,2,0,6,Q)
    for j in range(3):
        ty=(30-6*j);tz=16+j*13
        beam((0,0,0),(0,ty*.78,tz*.78),4.4,C if j==0 else A,7,4)
        beam((0,.71*ty,.71*tz),(0,ty,tz),4.1,I,7,.35)
        for s in (-1,1):
            beam((3.7*s,3,4),(3.4*s,.73*ty,.73*tz),1.05,G,6)
            beam((3.6*s,.53*ty,.53*tz),(2.5*s,.84*ty,.84*tz),1.25,Q,5)
    end()
def sill():
    begin('sill')
    # Low twin chevrons. The middle remains entirely open.
    for sign in (-1,1):
        for i in range(3):
            x=(i*16+16)*sign
            for j in (-1,1):
                beam((x,-15+j*11,2),(x+7*sign,-15,2),1.6,M,6)
                beam((x,-15+j*10,3.2),(x+7*sign,-15,3.2),1.2,Q,6)
    for i in range(3):
        cube((0,-25-i*13,2),(7,9,2),D)
        cube((0,-25-i*13,3.7),(4,7,1.5),Q)
    end()
def scene():
    bpy=z.bpy;S=z.scene;S.frame_start=1;S.frame_end=120;S.render.fps=30
    for s in (-1,1):
        group=bpy.data.objects.new('Thread_L' if s<0 else 'Thread_R',None)
        S.collection.objects.link(group);group.rotation_euler=(0,0,pi if s<0 else 0)
        group.location=(0,s*178,0)
        for i,n in enumerate(keys):
            o=bpy.data.objects['threadgate_'+n]
            if s>0:
                o=o.copy();S.collection.objects.link(o)
            o.parent=group
            for f in range(1,122,2):
                t=2*pi*(f-1)/120
                k=(1-cos(t))*.5
                o.location=(0,0,[0,194,183,0][i])
                o.rotation_euler=([0,2*t,.93*(1-k),0][i],0,0)
                for tag in ('location','rotation_euler'):
                    o.keyframe_insert(tag,frame=f)
    S.frame_set(61)
    path=str(z.root/'Art'/'ThreadGate.blend')
    bpy.ops.wm.save_as_mainfile(filepath=path)
    bpy.ops.wm.open_mainfile(filepath=path)
    parts=[o for o in bpy.data.objects if o.type=='MESH']
    assert len(parts)==8 and all(o.animation_data and o.animation_data.action for o in parts)
    print('PASS gate parts',len(parts))
if __name__=='__main__':
    post();clock();wing();sill()
    print('Meshes',z.totals,'Tris',sum(z.totals.values())*2)
    if z.bpy:scene()

