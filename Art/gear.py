"""Generate the indoor equipment chest. Run Blender -b -P Art/gear.py."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from expansion import *
from mathutils import Matrix
iris=paint('Anodized iris','963ef3')
velvet=paint('Deep violet','4f238d')
platinum=paint('Satin alloy','d0cbd9')
group('gear',(0,0,0))

def seal(loc,rot,size):
    before=set(kit.col.objects)
    # A floating cache above two stacked plates. Reused on lid and all four walls.
    tube(ink,0,0,0,1.4,12,'x',8)
    tube(velvet,.78,0,0,.68,10.85,'x',8)
    tube(black,1.22,0,0,.66,10,'x',8)
    shield(blue,1.8,0,4,[(-8,0),(0,4.35),(8,0),(0,-4.35)],.54)
    for j in [-.45,-4.85]:
        shield(blue,1.8,0,j,[(-8,1.5),(0,-2.7),(8,1.5),(8,-.9),(0,-5),(-8,-.9)],.54)
    m=Matrix.Translation(loc) @ rot @ Matrix.Scale(size,4)
    bpy.context.view_layer.update()
    for obj in set(kit.col.objects)-before:
        obj.matrix_basis=m@obj.matrix_basis
box(ink,0,0,6,77,57,12,2.5)
box(velvet,0,0,20,75,55,32,4)
box(black,0,0,33,78,58,8,2)
box(iris,0,0,41,77,57,15,3)
box(velvet,0,0,47,70,50,6,2)
box(ink,0,0,49.5,41,41,3,1)
for s in sides:
    # Armored corner skids, recessed magenta strip and double over-center latches.
    for t in sides:
        box(black,34*s,24*t,24,10.5,11.7,48,2)
        box(gun,34*s,24*t,46,12,12,14,2.5)
        tube(steel,34*s,24*t,53,3.5,3.8,'z',8)
        tube(ink,34*s,24*t,54.4,1.2,2,'z',6)
        box(iris,37*s,24*t,20,5,10,24,1.4)
        box(ink,39*s,24*t,20,2,7,16,.6)
        box(laser,39.8*s,24*t,20,.35,3.6,12)
        box(gun,37*s,15*t,32,6,6,23,.93)
        box(platinum,39*s,15*t,37,2,7,10,.52)
        box(black,39.7*s,15*t,38,.6,5,4)
        box(blue,39.94*s,15*t,38,.1,3,1.5)
        tube(steel,38*s,15*t,29,7.4,1.69,'y',8)
        box(iris,20*s,23*t,18,19,11,23,1.9)
        for j in range(4):
            box(black,(13+j*3.8)*s,28.5*t,16,2,1.23,13,0,16*s)
    box(black,38*s,0,42,2.5,22,5,.81)
    box(laser,39.4*s,0,42,.54,17,2)
    box(gun,38*s,0,8,3,27,5,.91)
    box(iris,0,28*s,19,26,1.62,26,1)
    box(black,0,28*s,40,29,3,12,1)
    box(steel,0,29*s,42,21,1.56,3,.41)
    for t in sides:box(gun,t*11,29*s,40,4,1.8,7,.42)
    # Locking rails across the lid.
    box(black,s*25,0,50,8.8,48,7,1.5)
    box(iris,s*25,0,53,6,40,3,.8)
    for j in range(5):
        box(platinum,s*25,6*j-12,54,4,3,1.82,.38)
    box(laser,s*18.3,0,51.53,1.8,32,1,.2)
    seal((37.41*s,0,21),Matrix.Rotation(0 if s>0 else pi,4,'Z'),1.08)
    seal((0,27.87*s,19),Matrix.Rotation(s*pi/2,4,'Z'),1)
seal((0,0,51.43),Matrix.Rotation(-pi/2,4,'Y'),1.52)
export()
frame('Gear',(0,0,27),(265,-310,236),136,(1350,1060))
