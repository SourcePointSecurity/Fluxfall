"""Blender 5.3 / Causeway. Three working belfries, their pendulums and inlaid forecourts.

Run with --background --factory-startup --python Art/Causeway.py.
The runtime uses the same local pivots and arc profiles as this scene.
"""
from pathlib import Path
from math import cos, sin, pi
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Zephyr as geo
from Zephyr import beam,cube,arc,ball,leaf,spokes,add,tr,pipe,polar,D,M,A,I,C,G,L,F,B,S,Q

materials=[
    "172534 384251 c26e3b f4e9c5 cb3d22 f3bc53 26626a 1eb9b5 962844",
    "0e2538 245271 28959d e9f4da cf5425 f6cd78 2b536c 89c9d1 596fa0",
    "231531 672852 b76f74 eedcba c8336b f9ad6c 176c70 57cd9a c45997"
]
keys=('sun','brine','fig')
def start(n,key):
    geo.setup(n,key)
    geo.stem='causeway_'+keys[n]+'_'+key
    geo.colors=(materials[n]+' fff0ff ff355c').split()

def finish(position):
    # The merged static groups are read by CisternBatch. The independent
    # mechanical rotors use the single-part loader and its moving lamp.
    assert len(geo.faces)*3<32768
    geo.write(position)

def belfry(n):
    start(n,'frame')
    for side in (-1,1):
        # Steel posts have a matching static 164 x 164 cm collision hull in game.
        p=(0,side*612,0)
        for z,r,h,col,top in [(18,104,35,D,101),(44,103,19,M,95),(63,92,20,G,83),
                               (151,86,170,A,76),(243,83,18,I,91),(259,91,15,M,84),
                               (457,83,385,M,79),(653,81,14,A,104),(680,101,41,G,97),
                               (704,99,10,D,91),(732,87,46,I,61)]:
            pipe(add(p,(0,0,z)),r,h,col,10,top)
        for t in spokes(8,pi/8):
            beam(add(p,polar(83,t,85)),add(p,polar(83,t,645)),7,G if n!=1 else A,5)
            if n==1:
                beam(add(p,polar(87,t,305)),add(p,polar(87,t,593)),4,S,5)
            else:
                cube(add(p,polar(85,t,399)),(9,21,182),C if n==2 else F,t)
        for sign in (-1,1):
            x=sign*88
            for j in (-1,0,1):
                cube((x,side*612+j*28,150),(8,13,90-32*abs(j)),S)
            for z in (243,674):
                beam((x,side*612,z),(x+sign*19,side*612,z),13,D,10)
                beam((x+sign*19,side*612,z),(x+sign*24,side*612,z),9,G,8)
        if n==0:
            # Tall tiled sun fins are laminated, with copper leading edges.
            for j in range(4):
                z=892-58*j
                a=(0,side*(510+72*j),745)
                b=(0,side*(485+104*j),z+53)
                beam(a,b,42,A if j%2 else C,5,5)
                beam(add(a,(34,0,0)),b,4,G,6,2)
            for j in range(7):
                y=side*(252+43*j)
                z=793+23*j
                cube((0,y,z),(50,37,78),C if j%2 else I)
                cube((-27,y,z-8),(5,34,10),G)
                cube((27,y,z-8),(5,34,10),G)
            for x in (-55,55):
                beam((x,side*630,679),(x,side*176,898),22,G,6)
                beam((x,side*555,651),(x,side*201,823),7,S,5)
        elif n==1:
            # A paired aqueduct. Side drops end outside the transit line.
            for j,r in enumerate((86,55,39)):
                a=side*(558+75*j)
                pipe((0,a,818),r,139+68*j,I if j!=1 else M,12)
                for z in (785,868+32*j):pipe((0,a,z),r+8,10,A,12)
                pipe((0,a,906+35*j),r+5,15,G,12)
            for j in range(6):
                y=side*(298+52*j)
                z=824-42*j
                beam((0,y,z),(0,y,850),9,M,6)
                pipe((0,y,z),19,25,I,8,12)
                ball((0,y,z-19),10,S,6,3)
        else:
            # A spiral canopy, with blossoms and an interior string of lights.
            for j in range(9):
                t=j*2.4
                origin=(0,607*side,686)
                leaf(origin,t,180+74*(j%3),84,66+67*(j%3),121,F if j%3 else L)
                if j%2==0:
                    a=add(origin,polar(132,t,760-686))
                    beam(a,add(a,(0,0,-112)),3,G,5)
                    ball(add(a,(0,0,-124)),(28,28,44),C)
                    pipe(add(a,(0,0,-126)),31,8,S,10)
            beam((0,619*side,720),(0,297*side,838),26,A,9,12)
            beam((0,596*side,784),(0,317*side,912),21,M,7,8)
            for j in range(6):
                a=(0,side*(298+46*j),793-14*j)
                ball(a,(12,12,29),I if j%2 else S,7,3)
    if n==0:
        for x in (-31,31):
            beam((x,-523,932),(x,523,932),15,M,6)
            beam((x,-515,949),(x,515,949),7,G,5)
        for y in range(-5,6):
            cube((0,89*y,945),(83,24,77-6*abs(y)),G)
    if n==1:
        for i in (-1,1):
            beam((i*51,-664,855),(i*51,664,855),49,M,12)
            for j in range(-5,6):beam((i*51,112*j-7,855),(i*51,112*j+7,855),55,A,10)
        cube((0,0,917),(208,1456,38),I)
        cube((0,0,944),(190,1444,19),G)
    if n==2:
        for x in (-51,51):
            pts=[(x,j*61,893+46*cos(j*.49)) for j in range(-11,12)]
            for j in range(len(pts)-1):
                beam(pts[j],pts[j+1],19 if j%2==0 else 14,A,7)
                if abs(j-10)<6:
                    leaf(pts[j],(0 if x>0 else pi)+.28*cos(j*.9),160,51,39,39,F if j%3 else L)
    # Upper center suspension. The pivot is at Z=704 with a 162 cm reach.
    for x in (-68,68):
        beam((x,0,923),(x,0,704),9,M,6)
        for z in (786,835,894):
            pipe((x,0,z),14,11,G,8)
    beam((-108,0,704),(108,0,704),14,D,10)
    for x in (-1,1):
        beam((84*x,0,704),(111*x,0,704),27,G,12)
        beam((112*x,0,704),(116*x,0,704),14,S,12)
    finish((n*2470,0,0))

def rotor(n):
    start(n,'wheel')
    # Local X is the axle. Export the radial face in YZ.
    pipe((0,0,0),50,81,D,16)
    pipe((0,0,0),34,91,G,12)
    for side in (-1,1):
        for i in range(3):
            arc((0,0,side*21),119,i*2*pi/3+.03,(i+1)*2*pi/3-.03,13,15,G if n!=1 else A,14)
        for t in spokes(6):
            beam(polar(19,t,side*25),polar(120,t,side*20),6,M,6)
            pipe(polar(116,t,side*29),7,11,I,8)
    if n==0:
        for j,t in enumerate(spokes(12)):
            leaf((0,0,0),t,193 if j%2==0 else 161,28,4,14,G if j%2 else C)
            beam(polar(77,t,0),polar(174 if j%2==0 else 149,t,0),4,Q,6)
            ball(polar(126,t),10,G)
    elif n==1:
        for t in spokes(9):
            beam(polar(58,t),polar(134,t+.16),10,A,8)
            p=polar(152,t+.16)
            cube(p,(43,74,59),I,t+.16)
            cube(polar(175,t+.16),(5,76,23),Q,t+.16)
            for s in (-1,1):
                cube(polar(153,t+.16,s*32),(39,44,6),M,t+.16)
                pipe(polar(153,t+.16,s*36),9,5,G,7)
    else:
        for j,t in enumerate(spokes(9)):
            leaf(polar(37,t-.1),t+.35,149,39,11,12,F if j%2 else C)
            leaf(polar(21,t-.12),t+.18,116,31,-14,-12,I if j%2 else L)
            ball(polar(108,t+.12),10,Q,7,4)
    geo.pts[:]=[(z,x,y) for x,y,z in geo.pts]
    finish((n*2470,0,704))

def rose(n):
    start(n,'rose')
    # The signal ring lies on Z=5, above the decorative rose and walkable slab.
    for i in range(4):
        bearing=i*pi*.5
        for r,w,col in [(82,10,G),(188,6,G),(261,15,I),(300,7,A)]:
            arc((0,0,3.25),r,bearing+.055,bearing+1.513,w,.55,col,9)
    for i,t in enumerate(spokes(12)):
        cube(polar(233,t,3.51),(32,11,.3),I,t)
        if n==0:
            beam(polar(40,t,3),polar(178,t+.1,3),1.1,C,4)
            beam(polar(40,t+.2,3),polar(178,t+.1,3),1.1,G,4)
            cube(polar(288,t,3.62),(35,35,.62),F,t+.7854)
        elif n==1:
            arc(polar(87,t,3),62,t-.78,t+.78,8,1,I,9)
            cube(polar(174,t+.26,3),(27,26,.41),C,t+.56)
        else:
            for k in (-1,1):
                arc(polar(109,t+.29*k,3),42,t-.87-k*.77,t+.87-k*.77,5,.7,G if i%2 else F,7)
            pipe(polar(124,t,3.15),17,.67,C if i%2 else I,6)
    pipe((0,0,3.25),51,.64,G,24)
    pipe((0,0,3.75),42,.39,M,16)
    finish((n*2470,0,0))

if __name__=='__main__':
    for n in range(3):
        belfry(n);rotor(n);rose(n)
    print(geo.totals, sum(geo.totals.values()))
    if geo.bpy:
        geo.scene.frame_start=1;geo.scene.frame_end=240;geo.scene.render.fps=30
        for n,key in enumerate(keys):
            rotor_part=geo.bpy.data.objects['causeway_'+key+'_wheel']
            for k in range(9):
                rotor_part.rotation_euler[0]=k*pi/4*(1 if n==0 else -1) if n!=2 else .58*sin(k*pi/4)
                rotor_part.keyframe_insert('rotation_euler',frame=1+30*k)
        geo.scene.frame_set(1)
        geo.bpy.ops.wm.save_as_mainfile(filepath=str(geo.root/'Art/Causeway.blend'))
