"""Two articulated field bosses and lane plates. Blender 5.3.1, positive scales, +X forward.
Use --background --factory-startup --threads 1 --python Art/ConvoyGiants.py.
"""
import math
import sys
from pathlib import Path
from math import cos,sin,radians,pi
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Zephyr as z
from Zephyr import beam,ball,pipe,cube,leaf,arc,add,sub,polar,spokes,D,M,A,I,C,G,L,F,B,S,Q

# Dark beached iron, burgundy enamel and patinated copper. The storm kite
# uses ultramarine pinions, lilac enamel and an ivory porcelain skeleton.
palette=[
    "101924 414655 a02723 fde0ac d3562e f6bd56 48162c 289893 684039 fff0ff ff355c",
    "11192e 28315f 4f3bbf f8f1df 26649a 89e8e8 27234a ba86e5 f2a4c8 fff0ff ff355c",
]
species=['ferry','ray']
layout=[
   'hull bridge vent vent drive drive rod rod hammer hammer stack stack wheel wheel wheel wheel wheel wheel visor visor anchor anchor'.split(),
   'hull core relay relay port starboard tail tail fork fork line line fin fin rotor rotor halo halo fin fin'.split()
]
def begin(family,key):
    z.setup(family,key)
    z.colors=palette[family].split()
    z.stem='convoy_'+species[family]+'_'+key
def end():z.write((0,0,0))
def collar(c,r,a=0,b=2*pi,w=3,h=2,mat=I,n=12):
    # Circular trim normal to the forward axis.
    base=len(z.pts)
    arc((0,0,0),r,a,b,w,h,mat,n)
    z.pts[base:]=[add(c,(h,x,y)) for x,y,h in z.pts[base:]]
def axle(c,r,d,mat,n=12):
    beam(add(c,(0,-d*.5,0)),add(c,(0,d*.5,0)),r,mat,n)
def bezel(x,r,d,mat,n=14):
    beam((x-d*.5,0,0),(x+d*.5,0,0),r,mat,n)
def vein(a,b,r,mat):
    u=tuple(.57*x+.43*y for x,y in zip(a,b))
    beam(a,u,r,mat,7);beam(u,b,r,mat,7,.15*r)
def shelldeck(z0,z1,length,width,tip,mat):
    # Eight bends create the boat's plated prow with a narrow lower chine.
    pts=[]
    for h,k in [(z0,.85),(z1,1)]:
        path=[(-length+16,-width),(length-22,-width),(length,-width*.43),(length+tip,0),
              (length,width*.43),(length-22,width),(-length+16,width),(-length,width*.64),(-length,-width*.64)]
        pts.extend((x*k,y*k,h) for x,y in path)
    z.extrusion(pts,2,9,mat)
def wheel():
    begin(0,'wheel')
    # Positive Y is outboard. The pose mirrors by yaw, keeping face winding.
    axle((0,0,0),32,21,D,21)
    axle((0,10,0),30,5,M,21)
    axle((0,12,0),25.5,3,L,21)
    for t in spokes(18):
        a=cos(t);b=sin(t)
        heading=(-b,0,a)
        center=(33*a,0,33*b)
        for y in (-1,1):
            start=add(center,(-3*b,y*10,3*a))
            stop=add(center,(3*b,0,-3*a))
            beam(start,stop,3.2,M if y<0 else B,6)
    for j,t in enumerate(spokes(9)):
        a=cos(t);b=sin(t)
        beam((7*a,14,7*b),(25*a,14,25*b),3.3,A,7,5)
        beam((8*a,18,8*b),(23*a,18,23*b),1.34,G,6)
        axle((27*a,15,27*b),1.7,4,I,6)
    for r,y,w,m in [(13,16,5,C),(10,19,4,G),(7,22,5,D),(3,25,3,Q)]:
        axle((0,y,0),r,w,m,10)
    end()
def ferry():
    begin(0,'hull')
    for Z,T,X,Y,V,col in [(-36,-24,69,36,5,D),(-25,-7,84,49,5,M),(-7,-4,86,51,6,G),
                            (-4,11,89,51,8,A),(11,14,90,54,7,C),(14,21,86,52,7,L),(21,24,87,54,6,G)]:
        shelldeck(Z,T,X,Y,V,col)
    # Push bars protect the prow. Twelve littoral portholes with
    # individual rims and external braces along both sides.
    for side in (-1,1):
        for x in (-64,-39,-14,11,36,61):
            axle((x,51*side,1),8.3,5,M,10)
            axle((x,54*side,1),6.7,3.5,G,10)
            axle((x,56*side,1),5.2,3,D,10)
            axle((x,57*side,1),2.1,2,Q,8)
        for x in (-53,0,53):
            beam((x,26*side,-32),(x,56*side,-45),11,D,10)
            beam((x-11,31*side,-7),(x,45*side,-37),6,C,7)
            beam((x-7,38*side,-16),(x,48*side,-37),2.6,I,7)
        beam((90,12*side,-3),(56,56*side,4),5,D,7)
        beam((92,12*side,1),(58,53*side,9),2.7,I,7)
        for j in range(4):
            p=(70-j*7,side*(34+j*4),19)
            beam(p,add(p,(6,side*4,8)),3.2,C,7)
        for x in (-56,34):
            pipe((x,side*39,26),7,12,M,8)
            pipe((x,side*39,32),9,4,G,8)
        for h in (-23,10):
            beam((-86,side*30,h),(-86,side*43,h),4,M,7)
        beam((-80,side*46,18),(-49,side*49,32),3,G,7)
    # Diamond badge on the prow.
    for x,r,m in [(95,14,L),(97,12,I),(99,9,D),(101,6,Q)]:
        beam((x,0,3),(x+3,0,3),r,m,4)
    for i in range(9):
        beam((-86,-30+i*7,-10),(-87,-30+i*7,10),1.7,C,6)
    end()
    begin(0,'bridge')
    shelldeck(-16,11,67,42,4,M)
    shelldeck(10,14,67,43,5,G)
    shelldeck(14,29,63,43,4,A)
    shelldeck(29,34,61,40,4,L)
    shelldeck(33,36,62,41,6,I)
    for s in (-1,1):
        for x in (-48,-28,-8,12,32):
            cube((x,41*s,22),(13,4,12),D)
            cube((x,44*s,22),(10,1,7),F)
            cube((x,45*s,22),(1,2,8),G)
            beam((x,41*s,15),(x,53*s,10),1.7,I,5)
            cube((x,42*s,-2),(13,4,17),C)
        # Boilers and a row of pressure pipes.
        for x in (-38,10):
            pipe((x,s*21,28),15,22,D,12)
            pipe((x,s*21,38),17,5,M,12)
            pipe((x,s*21,42),13,3,G,12)
        beam((-32,s*35,41),(14,s*37,41),3,C,8)
        for j in range(4):
            y=(27+j*4)*s
            beam((53,y,4),(36,y,-14),1.85,G,7)
    pipe((4,0,37),17,12,L,14)
    pipe((4,0,44),14,4,I,12)
    ball((4,0,47),(11,11,7),D)
    pipe((4,0,53),6,4,Q,8)
    end()
    begin(0,'vent')
    for x,r,d,c in [(-8,24,20,L),(2,22,5,M),(6,24,4,G),(8,20,4,D),(11,17,4,Q)]:
        bezel(x,r,d,c,16)
    for j,t in enumerate(spokes(8,pi/8)):
        collar((10,0,0),21,t-.29,t+.29,5.,5.8,A,4)
        a=cos(t);b=sin(t)
        beam((12,21*a,21*b),(15,21*a,21*b),1.25,I,7)
        beam((12,16*a,16*b),(14,9*a,9*b),1.55,D,6)
    bezel(15,5,5,I,8)
    end()
    for key,mat in [('drive',C),('rod',A)]:
        begin(0,key)
        ball((0,0,0),14,L,10,5)
        for x,r,d,c in [(7,12,13,M),(17,10,13,mat),(23,12,3,G),(33,7,18,I),(45,8,11,M)]:
            bezel(x,r,d,c,10)
        for s in (-1,1):
            beam((0,11*s,0),(46,8*s,0),3.4,D,7)
            beam((14,12*s,0),(33,10*s,0),2.2,G,6)
            cube((20,s*4,10),(15,3,3),Q)
        ball((48,0,0),9,M,9,4)
        end()
    begin(0,'hammer')
    # Pile driver, counter-rotating sheave and bronze maul.
    for h,r,d,m in [(-33,21,9,D),(-27,23,3,G),(-19,21,14,A),(-10,20,4,M),
                    (0,19,20,C),(10,22,3,I),(17,16,13,D),(23,15,3,G),(32,11,16,A),(40,8,2,I)]:
        pipe((0,0,h),r,d,m,10)
    for t in spokes(10):
        cube(polar(21,t,-18),(5,6,9),L,t)
        cube(polar(23.5,t,-16),(2,3,5),Q,t)
        beam(polar(18,t,-5),polar(14,t,13),2.2,G,7)
        beam(polar(12,t,-29),polar(16,t,-43),4.6,I,6,1.1)
    for s in (-1,1):
        axle((0,19*s,0),9,5,D,10)
        axle((0,22*s,0),6,3,G,8)
        axle((0,24*s,0),3,3,I,6)
    end()
    begin(0,'stack')
    for h,r,d,m in [(0,17,7,D),(7,14,9,M),(15,13,5,C),(24,12,18,A),(31,13,4,I),(45,11,23,L),
                      (56,15,9,A),(60,17,3,G),(62,14,2,D),(63,11,2,Q)]:
        pipe((0,0,h),r,d,m,14)
    for j,t in enumerate(spokes(10)):
        beam(polar(13,t,36),polar(12,t,51),1.6,G,5)
        if not j%2:cube(polar(12,t,43),(1,3,11),Q,t)
    end()
    wheel()
    begin(0,'visor')
    for h,sz,m in [(2,41,D),(4,38,G),(7,34,A)]:
        cube((h,0,0),(6,sz,15),m)
    for i in range(5):cube((11,(i-2)*6,1),(5,3,10),I)
    cube((12,0,5),(4,28,2),Q)
    end()
    begin(0,'anchor')
    beam((0,0,0),(-32,0,-8),4,G)
    for t in (-1,1):
        beam((-26,0,-8),(-39,0,t*14-8),4.1,I,7,1.3)
        leaf((-23,0,-8),pi,21,5,19*t,5,A)
    axle((-4,0,0),7,10,M,8)
    axle((-4,0,0),4,13,Q,8)
    end()

def ray():
    begin(1,'hull')
    ball((-7,0,0),(73,38,26),D,20,8)
    ball((10,0,9),(61,33,24),M,18,7)
    for s in [-1,1]:
        for j in range(6):
            start=(40-j*16,s*(15+2*sin(j)),11-j*1.7)
            t=s*(pi-.64)
            leaf(start,t,34,11,17+3*sin(j),8,I)
            leaf(add(start,(0,0,3)),t,30,7,16,6,A)
            leaf(add(start,(0,0,4)),t,18,3,15,5,G)
            beam(add(start,(0,10*s,-20)),add(start,(-16,18*s,-15)),3,F,7)
        beam((38,9*s,2),(56,27*s,8),6,C,8)
        beam((55,27*s,8),(76,31*s,1),4,I,7,.25)
        beam((0,32*s,-7),(-37,31*s,-15),5,G,8)
        for j in range(4):
            x=18-12*j
            pipe((x,s*29,16),4,13,L,8)
            pipe((x,s*29,23),3,2,Q,7)
        for j in range(4):
            y=13+5*j
            beam((19,y*s,-11),(-38,y*s,-20),1.9,I,5)
    for j in range(5):
        t=30-j*17
        beam((t,0,15),(t-11,0,36),4.1,A,7,2.2)
        beam((t-8,0,32),(t-25,0,51-1.8*j),3.5,F,7,.24)
    end()
    begin(1,'core')
    for x,r,d,c in [(-6,23,11,A),(3,21,8,D),(9,19,4,G),(12,16,5,L)]:
        bezel(x,r,d,c,16)
    ball((13,0,0),(11,14,14),B,10,5)
    for j,t in enumerate(spokes(6)):
        collar((7,0,0),26,t-.37,t+.37,6,4,I,5)
        collar((10,0,0),26,t-.26,t+.32,3.1,3,A,4)
        beam((16,9*cos(t),9*sin(t)),(15,22*cos(t+.27),22*sin(t+.27)),2.25,D,6)
    bezel(23,4,4,Q,6)
    end()
    begin(1,'relay')
    # Hanging triangular cages, with faceted charge stones that brighten
    # independently. The front aperture remains clear of the beam prongs.
    bezel(-5,17,17,M,8)
    bezel(4,18,3,G,8)
    bezel(8,16,5,D,12)
    beam((8,0,-14),(13,0,0),3,Q,7,13)
    beam((13,0,0),(9,0,16),13,Q,7,2)
    for j,t in enumerate(spokes(3,pi*.5)):
        collar((7,0,0),22,t-.65,t+.65,5.8,7,I,5)
        collar((11,0,0),21,t-.45,t+.47,3,3,F,5)
        y=22*cos(t);h=22*sin(t)
        beam((5,y,h),(10,y*1.45,h*1.45),4,A,7,.65)
    pipe((0,0,-20),6,15,G,8)
    beam((0,0,-23),(0,0,-40),5.3,I,7,.45)
    end()
    for s,key in [(-1,'port'),(1,'starboard')]:
        begin(1,key)
        # A swept, layered ribbon of iridescent pinions. Each feather is
        # a tapered diamond section. The shoulder is a separate pivot.
        ball((0,0,1),(18,17,12),C)
        for j in range(7):
            y=s*(8+j*12)
            x=12-j*3
            t=s*(pi*.77+.019*j)
            k=58-j*4
            start=(x,y,j*2)
            leaf(start,t,k+13,11,23-j,7,D)
            leaf(add(start,(0,0,2)),t,k+11,10.25,24-j,7,I if j%3==0 else A)
            leaf(add(start,(0,0,6)),t,k,6.2,23-j,7,C if j%2==0 else F)
            leaf(add(start,(0,0,8)),t,k-5,2.4,21-j,7,G)
        for j in range(4):
            a=(16-j*6,s*(j*21),j*3+2)
            b=(12-j*6,s*(23+j*21),j*3+7)
            beam(a,b,7,C,8,6)
            beam(add(a,(4,0,2)),add(b,(4,0,2)),2.1,I,6)
            beam(add(a,(6,0,2)),add(b,(6,0,2)),1.28,Q,6)
            ball(a,(8,8,8),G,9,4)
        end()
    begin(1,'tail')
    ball((0,0,0),9,M)
    for j in range(5):
        x=5+j*10
        bezel(x,10-j*.86,8.4,A if j%2 else C,8)
        bezel(x+4,9-j*.86,2.7,I if j%2 else G,8)
        leaf((x,0,4),0,10,4,16-j*1.4,3,F)
    for s in [-1,1]:
        beam((1,s*6,-5),(48,s*4,-4),1.35,Q,7)
    end()
    begin(1,'fork')
    for j in (-1,1):
        beam((0,0,0),(9,j*8,-11),3.8,C,7)
        beam((9,j*8,-11),(28,j*9,-16),3.6,I,7,1.6)
        beam((26,j*9,-16),(42,j*10,-10),2.8,G,7,.14)
    ball((13,0,-9),(9,6,7),A)
    ball((19,0,-10),4,Q)
    end()
    begin(1,'line')
    for x,r,d,c in [(0,9,9,D),(6,8,5,G),(22,4,30,I),(32,7,9,M),(40,6,10,G),(48,8,6,L)]:
        bezel(x,r,d,c,8)
    for s in [-1,1]:
        beam((9,s*6,0),(39,s*7,0),1.9,F,7)
    for i in range(3):bezel(15+5*i,5,2,Q,8)
    end()
    begin(1,'fin')
    for j in range(3):
        a=(j*4,5*j,0)
        leaf(a,.85,40-j*4,7,23,5,I)
        leaf(add(a,(0,0,2)),.85,36-j*4,4.6,22,4,A)
        leaf(add(a,(0,0,3)),.85,23-j*3,2,20,4,G)
    end()
    begin(1,'rotor')
    bezel(0,16,14,D,15);bezel(-6,17,3,I,15)
    for t in spokes(8):
        y=12*cos(t);h=12*sin(t)
        beam((-10,0,0),(-12,y,h),2.1,G,7,4.5)
        collar((-8,0,0),16,t-.23,t+.31,4,3.2,A,4)
        collar((-11,0,0),16,t-.17,t+.12,1.5,2,Q,3)
    bezel(-13,5,4,M,9)
    end()
    begin(1,'halo')
    for t in spokes(6):
        collar((0,0,0),35,t-.475,t+.475,2.7,5,I,6)
        collar((3,0,0),35,t-.34,t+.34,1.6,2.3,G,6)
        collar((3,0,0),40,t-.18,t+.25,2.,3.,F,4)
        beam((1,29*cos(t),29*sin(t)),(4,40*cos(t),40*sin(t)),2.1,Q,7)
    end()
def plates():
    for k in [0,1]:
        begin(k,'mark')
        n=6 if not k else 4
        for t in spokes(n):
            w=pi/n
            arc((0,0,3),89,t-.84*w,t+.84*w,11,5,M,5)
            arc((0,0,6.4),89,t-.69*w,t+.69*w,5,2,Q,5)
            for s in (-1,1):
                a=polar(79,t-.18*s,5);b=polar(59,t,8)
                beam(a,b,4.9,I,5);beam(add(a,(0,0,4)),add(b,(0,0,4)),2.2,Q,5)
            if k:
                a=polar(32,t+.21,5);b=polar(53,t,5)
                beam(a,b,3,A,5);beam(add(a,(0,0,2)),add(b,(0,0,2)),1.4,Q,5)
        end()
    begin(0,'gap')
    for s in (-1,1):
        cube((0,s*78,4),(145,12,6),D)
        cube((0,s*78,8),(136,8,2),Q)
        for j in range(4):
            x=-54+j*34
            a=(x,s*34,5);b=(x+16,0,5)
            beam(a,b,4.6,G,6);beam(add(a,(0,0,4)),add(b,(0,0,4)),3,Q,6)
    end()

def rig(k):
    # The edit scene records the same pivots and forward axes as Unreal.
    from mathutils import Vector
    bpy=z.bpy
    root=bpy.data.objects.new(species[k]+'_pose',None);z.scene.collection.objects.link(root)
    root.location=(0,k*425-212,0)
    parts=[]
    seen=set()
    def addmesh(n):
        p=bpy.data.objects['convoy_'+species[k]+'_'+n]
        if n in seen:
            p=p.copy()
            p.animation_data_clear()
            z.scene.collection.objects.link(p)
        seen.add(n);p.parent=root;parts.append(p)
        return p
    for name in layout[k]:addmesh(name)
    for j in range(5):
        p=addmesh('gap' if not k and j==2 else 'mark')
        p.location=(600 if not k else 550+(-1)**j*240,230*(j-2),0)
        p.hide_render=True;p.hide_set(True)
    def place(i,p,r=(0,0,0),scale=1):
        o=parts[i];o.location=p;o.rotation_euler=r;o.scale=(scale,1,1)
    def span(i,start,stop):
        d=Vector(stop)-Vector(start)
        place(i,start,d.to_track_quat('X','Z').to_euler(),d.length/48)
    for f in range(1,182,2):
        t=2*pi*(f-1)/180
        heat=(1.-cos(t))*.5;wind=heat*heat
        fire=math.exp(-((f-120.)/8.)**2)
        p=sin(4*t);w=sin(3*t)
        if not k:
            deck=Vector((-8*fire,0,82+2*p))
            place(0,deck,(w*.04,-.12*fire,0))
            place(1,deck+Vector((-6,0,49+6*wind)),(.03*w,0,0))
            for j,s in enumerate((-1,1)):
                place(2+j,deck+Vector((63+14*wind,32*s,53+10*wind)),(.6*s*wind,0,0))
                shoulder=deck+Vector((9,54*s,39))
                elbow=deck+Vector((11-13*wind,93*s,39+48*wind))
                fist=deck+Vector((63+21*wind,111*s,10+57*wind-48*fire))
                span(4+j,shoulder,elbow);span(6+j,elbow,fist)
                place(8+j,fist,(.1*s,-.5*wind+.18*fire,0))
                place(10+j,deck+Vector((-41,21*s,85+9*wind)),(s*.08,-.08*wind,0))
                place(18+j,deck+Vector((69,32*s,78+10*wind)),(0,-.86*wind,0))
                place(20+j,deck+Vector((-58,s*54,27)),(0,.14*w+s*.23,.13*s))
            for j in range(6):
                s=2*(j%2)-1
                place(12+j,((j//2-1)*54,56*s,36),(0,s*4*t,0 if s>0 else pi))
        else:
            body=Vector((-7*fire,5*w,146+6*w+12*wind))
            place(0,body,(.08*w,-.07*p,0))
            place(1,body+Vector((60,0,0)),(1.2*p,0,0))
            a=body+Vector((-46,0,-4));b=a+Vector((-43,12*w,-16-10*wind))
            c=b+Vector((-41,14*sin(t*3-.5),-11+14*p))
            span(6,a,b);span(7,b,c)
            for j,s in enumerate((-1,1)):
                pivot=body+Vector((14,s*32,0))
                limb=body+Vector((34,s*50,6))
                relay=body+Vector((43+17*wind,s*(73+4*w),-49+14*wind))
                place(2+j,relay,(s*(.32*w+wind),0,0))
                flap=s*(.26*p-.12+.39*wind)
                place(4+j,pivot,(flap,0,0))
                loc=Vector((-3,s*82,15))
                from mathutils import Euler
                place(8+j,pivot+Euler((flap,0,0)).to_matrix()@loc,(flap,-.18*wind,0))
                span(10+j,limb,relay)
                place(12+j,c,(s*.34,0,s*1.86))
                place(14+j,body+Vector((-40,31*s,0)),(s*6*t,0,0))
                place(16+j,body+Vector((48+10*j,0,0)),(s*2*t,0,.1*s))
                place(18+j,body+Vector((6,s*29,-18)),(-.51*s,.21,.74*s))
        for o in parts[:len(layout[k])]:
            for tag in ('location','rotation_euler','scale'):o.keyframe_insert(tag,frame=f)
def main():
    ferry();ray();plates()
    print('Convoy meshes',z.totals)
    for k in [0,1]:
        tris=sum(z.totals['convoy_'+species[k]+'_'+v] for v in layout[k])
        print(species[k],len(layout[k]),'parts',tris,'triangles')
    if z.bpy:
        for k in [0,1]:rig(k)
        scene=z.scene;scene.frame_start=1;scene.frame_end=180;scene.render.fps=30
        scene.frame_set(65)
        path=str(z.root/'Art'/'ConvoyGiants.blend')
        z.bpy.ops.wm.save_as_mainfile(filepath=path)
        z.bpy.ops.wm.open_mainfile(filepath=path)
        animated=[o for o in z.bpy.data.objects if o.type=='MESH' and o.animation_data and o.animation_data.action]
        assert len(animated)==42
        print('PASS 42 animated parts')
if __name__=='__main__':main()

