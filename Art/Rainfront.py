"""Mechanical weather monuments. Build with Blender in centimetres, Z up.
The forty parts have the same rests and pivots used by the Rainfront stage.
"""
from pathlib import Path
from math import pi,cos,sin,radians
import sys, hashlib
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Zephyr as g
from Zephyr import D,M,A,I,C,G,L,F,B,S,Q,spokes,arc,pipe,beam,cube,ball,leaf,polar,add

schemes=[
    '143d50 327c97 73d6dc fef2ca d48942 eac576 087384 88b7c8 184868',
    '271e28 584047 a4402e fed88c d34b16 e4a646 ac371d b7351d 6f4146',
    '122e35 375d59 379770 f9d592 e26832 eabc6d 448354 97c16d 2f8c92',
    '442830 794139 b26d38 fce2a5 367e85 d2a543 546638 d76f2b 663a2e',
    '192d50 40668a 75b3da e8f8fa d0904d e8bd7f 2e5a7e d2eaec 196298',
    '1e2a48 3d5576 b74145 faf2da df3841 e7c279 4a6991 73b0ae 0b5468',
    '372238 644153 e0b35f fde3ac 9c4761 dd882a 993542 ba7050 b4864c',
    '181a41 333778 5676b9 b6ede9 884792 dcb586 284874 c87bc3 72589f',
    '142732 354857 a74043 fee0a4 c84159 e3ab50 168a78 fe797c c53447',
    '2b2542 514768 73b786 e4efd1 8daf34 d5b251 5d784c 8591c2 39a480']
def setup(n,part):
    g.setup(0,part)
    g.stem=f'rain_{n:02d}_'+part
    g.colors=(schemes[n]+' fff0ff ff355c').split()

def put(n,part):
    x,y=(n%5)*2360,(n//5)*5180
    top=1420 if n==5 else 1720 if n==6 else 1220 if n==3 else 1090
    z=dict(collar=top,turn=top+332,pan=0,needle=0)[part]
    if part in ('pan','needle'):y-=2100
    # Contract the material groups for small distant moving parts.
    g.groups[:]=[I if c==F else c for c in g.groups]
    g.write((x,y,z))

def collar(n):
    setup(n,'collar')
    order=[8,6,7,8,6,6,8,7,6,8][n]
    # Three bearing races, a split bronze seal and two cable looms.
    for z,r,h,c,top in [(-381,110,46,D,104),(-338,118,36,G,120),(-165,115,312,M,103),
        (-82,178,65,A,177),(-26,197,61,D,202),(28,200,49,I,193),(72,176,58,G,145),
        (112,129,48,D,123),(167,103,91,M,91),(215,120,15,S,118),(233,114,22,C,110)]:
        pipe((0,0,z),r,h,c,20,top)
    for j,t in enumerate(spokes(order)):
        p=lambda r,h:polar(r,t,h)
        beam(p(112,-731),p(141,-415),18,C,8)
        beam(p(141,-415),p(183,-62),9,I,6)
        beam(p(121,-363),p(174,-62),19,M,6)
        for z in (-644,-481,-309,-216,-144):
            cube(p(122 if z<-450 else 145,z),(61,39,23),G if z==-309 else D,t)
        cube(p(206,2),(24,59,94),A,t)
        cube(p(222,16),(17,30,23),S,t)
        ball(p(207,69),(14,14,12),G,6,4)
        if n in (0,2,7):
            leaf(p(123,-165),t,256,54,123,51,A)
            leaf(p(133,-245),t,202,43,-88,66,L)
        elif n in (3,4,6,8):
            beam(p(191,-135),p(286,31),13,I,6)
            beam(p(282,14),p(286,151),24,A,6,6)
            ball(p(286,36),(16,16,16),S,6,3)
        else:
            beam(p(167,-91),p(287,-232),14,G,6)
            cube(p(294,-179),(70,57,194),D,t)
            cube(p(329,-173),(11,37,144),C,t)
            for w in (-149,-204):cube(p(338,w),(11,36,13),S,t)
    put(n,'collar')

def turn(n):
    setup(n,'turn')
    pipe((0,0,-21),89,133,D,18,76)
    pipe((0,0,39),108,29,G,24,108)
    ball((0,0,119),(88,88,101),S,14,7)
    if n==0:
        # A nodal fountain with four spiral falls over a turquoise bowl.
        pipe((0,0,29),134,94,A,28,312)
        pipe((0,0,75),313,13,I,32,313)
        for t in spokes(4):
            path=[polar(54+j*12,t+j*.098,85+316*sin(j*pi/21)) for j in range(22)]
            for j in range(21):beam(path[j],path[j+1],9-j*.18,S if j%5<3 else A,5)
            for j in range(3):ball(polar(292,t+j*.21,104+j*31),(12,12,21),I,8,4)
            arc((0,0,63),329,t,t+1.22,34,32,G,14)
    elif n==1:
        # Kiln manifold with a partially open iris.
        for t in spokes(8):
            beam(polar(106,t,41),polar(227,t,257),36,A,7,21)
            beam(polar(222,t,249),polar(141,t,462),24,M,7,12)
            cube(polar(226,t,254),(48,68,31),I,t)
            for j in range(4):
                a=t+j*.135
                ball(polar(143-j*22,a,49+92*j),(32,32,57),C if j%2 else S,7,4)
            arc((0,0,259),238,t,t+.611,22,21,G,8)
        pipe((0,0,422),137,48,C,18,163)
    elif n==2:
        # Giant rain lily, fully separate vein and sepal clusters.
        for j,t in enumerate(spokes(11)):
            leaf((0,0,62),t,385,84,162,112,L)
            leaf((0,0,63),t+.27,272,68,119,121,I)
            beam(polar(36,t,84),polar(149,t,250+j%3*62),9,G,5)
            ball(polar(152,t,250+j%3*62),(17,17,27),S,8,4)
    elif n==3:
        # Tilted bronze sundial and horizon ruler.
        for j,t in enumerate(spokes(32)):
            a=polar(345,t,139)
            b=polar(345,t+pi/16,139)
            beam(a,b,17,G,7)
            cube(polar(309,t,135),(54 if j%4 else 111,19,16),S if j%4==0 else I,t)
        for t in spokes(4):beam(polar(55,t,53),polar(328,t,130),22,M,6)
        for v in (-1,1):
            beam((v*391,0,146),(0,0,447 if v==1 else 276),25,I,6,7)
            beam((0,0,87),(v*381,0,146),24,A,7,17)
        beam((0,0,49),(0,0,516),32,C,8,7)
    elif n==4:
        # Radial ice-breaker with crystal masts.
        for j,t in enumerate(spokes(6)):
            beam(polar(65,t,78),polar(329,t,236),46,I,6,24)
            pipe(polar(249,t,209),44,219,A,6,51)
            pipe(polar(249,t,390),51,149,S,6,2)
            for s in (-1,1):
                beam(polar(202,t,166),polar(323,t+.28*s,337),21,G,6,6)
                beam(polar(114,t,115),polar(186,t+.31*s,217),19,I,6,2)
        pipe((0,0,291),64,327,A,6,39)
        pipe((0,0,514),39,145,S,6,4)
    elif n==5:
        # A league cup with open handles and a twelve-point laurel.
        pipe((0,0,143),60,159,G,24,119)
        pipe((0,0,276),113,153,I,28,236)
        pipe((0,0,361),230,38,G,28,227)
        for s in (-1,1):
            points=[(s*x,0,z) for x,z in ((213,336),(331,370),(347,261),(285,172),(98,164))]
            for a,b in zip(points,points[1:]):beam(a,b,23,G,8)
        for t in spokes(12):
            ball(polar(227,t,367),(15,15,14),S,6,3)
            leaf(polar(147,t,211),t+.6,111,36,159,72,A)
        ball((0,0,446),(91,91,91),S,16,8)
        for t in spokes(5):cube(polar(86,t,443),(14,47,47),D,t)
    elif n==6:
        # Zodiac clock. Every spoke touches both physical races.
        for j,t in enumerate(spokes(16)):
            start=(0,76*cos(t),263+76*sin(t))
            point=(0,309*cos(t),263+309*sin(t))
            out=(0,403*cos(t),263+403*sin(t))
            beam(start,point,10,G,6)
            beam(point,out,21 if j%2==0 else 9,I,7,4)
            for r in (87,316):
                beam((0,r*cos(t),263+r*sin(t)),(0,r*cos(t+pi/8),263+r*sin(t+pi/8)),13,A,6)
            ball(point,(20,16,16),S,6,4)
        beam((-125,0,263),(125,0,263),72,C,11)
        ball((0,0,264),(153,73,73),S,14,8)
    elif n==7:
        # Lantern jelly with captive bead chains.
        ball((0,0,345),(289,289,166),A,22,9)
        for j,t in enumerate(spokes(12)):
            last=polar(34,t,504)
            for r,z in ((142,491),(259,428),(297,345),(263,267),(197,212)):
                pt=polar(r,t,z);beam(last,pt,11,I,5);last=pt
            for q in range(4):
                pt=polar(227+q*17,t+.19*q,211-71*(q+1))
                beam(last,pt,7,C,5)
                ball(pt,(14,14,23),G if q%2 else S,6,4)
                last=pt
    elif n==8:
        # Pair of parasol canopies with suspended silk lanterns.
        for i,t in enumerate(spokes(12)):
            leaf((0,0,422),t,371,125,-134,18,C if i%2 else I)
            leaf((0,0,519),t+.11,221,68,-142,12,G)
            a=polar(339,t,291)
            beam((0,0,402),a,10,M,6)
            b=polar(342,t,120+(i%2)*58)
            beam(a,b,5,G,6)
            ball(b,(29,29,51),S if i%2==0 else A,9,5)
            pipe(add(b,(0,0,-46)),25,20,G,7)
        pipe((0,0,342),24,511,D,14,8)
        ball((0,0,598),(29,29,39),S,9,6)
    else:
        # Three eccentric induction coils around a captive lodestone.
        for j,t in enumerate(spokes(3)):
            def node(x):return (cos(t)*(215+102*cos(x)),sin(t)*(215+102*cos(x)),231+271*sin(x))
            for u in spokes(24):beam(node(u),node(u+pi/12),19,I if u<pi else G,7)
            for u in spokes(6):ball(node(u),(24,24,26),S,6,4)
            beam(polar(58,t,66),node(1.5*pi),23,D,7)
        ball((0,0,222),(89,89,167),C,14,7)
        pipe((0,0,441),39,90,S,6,4)
    put(n,'turn')

def pan(n):
    setup(n,'pan')
    # Edge-only gasket, kept below the boot soles. The animated water
    # surface, its normals and its caustic field are constructed in Unreal.
    for j,t in enumerate(spokes(16)):
        arc((0,0,5.75),558,t+.021,t+pi/8-.021,34,2.42,M,6)
        arc((0,0,6.42),532,t+.008,t+pi/8-.008,8,1.18,G,5)
        mid=t+pi/16
        pipe(polar(556,mid,7.23),9,2.2,I,6)
        for q in (1,2,4,5):
            cube(polar(553,t+q*pi/48,7.32),(35,8,1.74),S if j%3==1 else A,t+q*pi/48)
        if j%2==0:
            for w in (0,1,2):
                cube(polar(593+19*w,t,4.57),(13,65-17*w,3.67),C if w else I,t)
    put(n,'pan')

def needle(n):
    setup(n,'needle')
    for j,t in enumerate(spokes(4)):
        arc((0,0,8.7),517,t+.028,t+1.181,9,5.1,G,15)
        arc((0,0,9.3),518,t+1.19,t+1.54,14,6.6,S,6)
        for s in (-1,1):
            beam(polar(518,t+1.51,9.1),polar(518+24*s,t+1.45,9.1),4,I,5)
        for i in range(n%3+2):
            pipe(polar(534,t+1.173+i*.048,9.7),6.9,6.3,S if i==n%3 else A,7)
    put(n,'needle')

def animate():
    scene=g.scene
    scene.frame_start=1;scene.frame_end=361;scene.render.fps=30
    for n in range(10):
        for key in ('turn','needle'):
            obj=g.bpy.data.objects[f'rain_{n:02d}_{key}']
            obj.rotation_mode='XYZ'
            rest=obj.location.copy()
            for frame in range(0,361,6):
                beat=2*pi*frame/360
                if key=='turn':
                    obj.rotation_euler[2]=beat*(1 if n%2 else -1)
                    obj.rotation_euler[0]=radians(6)*sin(beat*2+n)
                    obj.location[2]=rest.z+29.*sin(beat*2+n)
                else:
                    obj.rotation_euler[2]=-2*beat
                    obj.location[2]=rest.z+6.*(1.+sin(beat*3+n))
                obj.keyframe_insert('rotation_euler',frame=frame+1)
                obj.keyframe_insert('location',frame=frame+1)
    scene.frame_set(1)
    assert len([o for o in scene.objects if o.type=='MESH'])==40
    g.bpy.ops.wm.save_as_mainfile(filepath=str(g.root/'Art/Rainfront.blend'))
def verify():
    seen=set()
    for k,n in g.totals.items():
        f=g.out/(k+'.tri')
        lines=f.read_bytes()
        assert len(lines.splitlines())==n
        assert all(line.startswith((b'255 240 255 ', b'255 53 92 ')) for line in lines.splitlines() if line.startswith(b'255 ')), k
        seen.add(hashlib.sha256(lines).hexdigest())
    assert len(seen)==40,len(seen)
    print('Rainfront',len(seen),'meshes',sum(g.totals.values()),'triangles',max(g.totals.values()),'peak')
if __name__=='__main__':
    for n in range(10):
        collar(n);turn(n);pan(n);needle(n)
    if g.bpy:animate()
    verify()
