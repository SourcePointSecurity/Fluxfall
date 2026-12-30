"""Thruster standards for the three wave officers. Blender 5.3 or CPython.
Run Blender in background with --factory-startup --python Art/Standards.py.
Each closed vane rotates about its brass shoulder hinge in local centimetres.
"""
import sys
from pathlib import Path
from math import radians, sin, cos
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Zephyr as z
from Zephyr import beam, cube, ball, band, D,M,A,I,C,G,L,F,B,S
root=Path(__file__).resolve().parents[1]
# Dark frame, warm or cool enamel, white signal ceramic and hot lamp.
inks=['1e111a 502522 b6361c ffebca e46a26 faba58 7c3426 ff9254 c8473d',
      '0a1a34 18385d 0a7197 d2fff9 64c9ee e7ab42 2451c1 80e2ff 6993c4',
      '121f22 234548 228e77 ebffcf 58caa1 f7cd85 236872 89efa6 e3836a']
def plate(side,coords,col,depth=1.7,x=0):
    # Order in the YZ plane determines the normal of both beveled caps.
    a=[(side*y,h) for y,h in coords]
    if sum(p[0]*q[1]-p[1]*q[0] for p,q in zip(a,a[1:]+a[:1]))<0:a.reverse()
    mid=(sum(p[0] for p in a)/len(a),sum(p[1] for p in a)/len(a))
    ring=[(x+x0,mid[0]+(p[0]-mid[0])*r,mid[1]+(p[1]-mid[1])*r)
          for x0,r in ((-depth,.84),(-.58*depth,1.),(.65*depth,1.),(depth,.85)) for p in a]
    z.extrusion(ring,4,len(a),col)

def vane(n,s):
    z.setup(0,'officer')
    z.stem=f'standard_{n}_'+('port' if s<0 else 'starboard')
    z.colors=(inks[n]+' fff0ff ff355c').split()
    def p(y,h,x=0):return (x,s*y,h)
    # Hollow octagonal hinge, counterweight and twin fork.
    beam((-5,0,0),(5,0,0),9,D,8)
    beam((5,0,0),(7,0,0),7,G,8)
    beam((7,0,0),(8,0,0),4,S,6)
    beam(p(1,3),p(15,35),4.6,M,6,3.)
    beam(p(5,5),p(20,26),1.4,G,8)
    beam(p(4,9,-3),p(5,-13,-3),2.5,D,6,1.)
    for k in range(3):
        beam(p(2+k*2,6+k*5),p(3+k*2,8+k*5),4.6,G if k==0 else A,7)
    if n==0:
        # Back-raked feather fan and three hot apertures.
        for j in range(3):
            y=6+j*7;h=25+j*6
            q=[(y,h),(y+11,h-4),(31+11*j,85-8*j),(18+9*j,62-5*j)]
            plate(s,q,A if j!=1 else D,3,1-j*2)
            beam(p(y+3,h+6,4-j*2),p(29+11*j,79-8*j,4-j*2),2.3,S,5,.4)
            beam(p(y+8,h,4-j*2),p(32+11*j,82-8*j,4-j*2),1.3,G,6,.25)
        plate(s,[(4,20),(28,27),(32,38),(13,34)],G,2,5)
    elif n==1:
        # Forked lightning conductor with three independently supported tines.
        plate(s,[(6,18),(18,11),(46,57),(17,41)],M,3,0)
        plate(s,[(13,36),(26,29),(43,83),(28,71)],I,2,1)
        for j in range(3):
            y=38+6*j
            beam(p(y-15,45-5*j),p(y,70-5*j),3.5,A,6,1.7)
            beam(p(y,70-5*j),p(y+2,79-5*j),1.7,S,6,.4)
        for a,b in [((38,76),(15,40)),((15,40),(31,41)),((31,41),(10,13))]:
            beam(p(*a,5),p(*b,5),2.4,S,5)
    else:
        # Hollow kite with a floating amber lens.
        frame=[(12,20),(3,57),(29,86),(48,54)]
        for a,b in zip(frame,frame[1:]+frame[:1]):
            beam(p(*a),p(*b),4,M,6)
            beam(p(*a,3.6),p(*b,3.6),1.6,G,6)
        for j in range(3):
            plate(s,[(11+4*j,37+5*j),(24+3*j,45+5*j),(22+3*j,51+5*j),(12+3*j,44+5*j)],A,1.5,-3)
        ball(p(23,54),(5,10,13),D,10,6)
        ball(p(23,54,4),(4,7,10),S,10,5)
        beam(p(23,49,8),p(23,59,8),1.8,I,6)
    z.write((0,(n-1)*190+s*17,0))
    if z.bpy:
        o=z.bpy.data.objects[z.stem]
        o['signal']=['Fire lane','Twin arcs','Shield relay'][n]
        for k,r in ((1,8),(24,15),(40,-9),(48,-3),(58,20),(80,8)):
            o.rotation_euler.x=s*radians(r)
            o.keyframe_insert(data_path='rotation_euler',frame=k)

for n in range(3):
    for s in (-1,1):vane(n,s)
if z.bpy:
    z.scene.frame_start=1;z.scene.frame_end=80;z.scene.render.fps=30
    f=root/'Art/Standards.blend'
    z.bpy.ops.wm.save_as_mainfile(filepath=str(f),compress=True)
    z.bpy.ops.wm.open_mainfile(filepath=str(f))
    assert len(z.bpy.data.objects)==6
    for ob in z.bpy.data.objects:assert ob.animation_data and ob.animation_data.action and not ob.data.validate()
print('Officer wings',z.totals)

