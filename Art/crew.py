"""Second operator team. Run with Blender 5.3 -b -P Art/crew.py"""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from expansion import *
from mathutils import Matrix
ids=['flint','nyx','sol']
buff=paint('Flint steel','7e898d')
onyx=paint('Onyx','272142')
sea=paint('Sea glass','0896ac')
cherry=paint('Coral','ce2e36')
palettes=[(buff,flame,orange),(onyx,sea,blue),(white,cherry,gold)]
lagoon=paint('Lagoon','00ad9e')
petrol=paint('Deep sea','0b4d53')
magenta=paint('Orchid','dd197c')
mulberry=paint('Mulberry','581243')
pearl=paint('Opal','ffe0f6')
palettes.extend([(petrol,lagoon,blue),(onyx,magenta,laser)])
ids.extend(['rook','iris'])
def emblem(i,x,y,z,r,sign=1):
    def p(c,points,layer=0):
        shield(c,x+sign*.1*r*layer,y,z,[(a*r,b*r) for a,b in points],.13*r)
    if i==0:
        p(orange,[(-.85,.63),(-.85,-.23),(0,-.95),(.85,-.23),(.85,.63),(.43,.63),(.43,.28),(.17,.28),(.17,.8),(-.17,.8),(-.17,.28),(-.43,.28),(-.43,.63)])
        p(ink,[(-.39,0),(0,-.52),(.39,0)],1)
    if i==1:
        p(blue,[(0,-.94),(-.86,.59),(-.36,.36),(0,-.23),(.36,.36),(.86,.59)])
        p(sea,[(-.18,.54),(0,.97),(.18,.54),(0,.12)])
    if i==2:
        for j in range(8):
            a=j*pi/4
            def pt(d,t):return (d*cos(a)-t*sin(a),d*sin(a)+t*cos(a))
            p(gold,[pt(.49,-.17),pt(.49,.17),pt(1 if j%2==0 else .86,0)])
        tube(orange,x,y,z,.14*r,.4*r,'x',10)
    if i==3:
        # Rook tower with castellations and a central keyway.
        p(blue,[(-.67,.6),(-.67,.01),(-.45,-.2),(-.45,-.5),(-.63,-.5),(-.63,-.7),(.63,-.7),(.63,-.5),(.45,-.5),(.45,-.2),(.67,.01),(.67,.6),(.35,.6),(.35,.33),(.15,.33),(.15,.66),(-.15,.66),(-.15,.33),(-.35,.33),(-.35,.6)])
        p(ink,[(-.12,-.44),(-.12,-.06),(0,.06),(.12,-.06),(.12,-.44)],1)
    if i==4:
        for s in sides:
            p(laser,[(-.96,0),(-.45,s*.45),(0,s*.58),(.45,s*.45),(.96,0),(.42,s*.27),(0,s*.38),(-.42,s*.27)])
        p(pearl,[(0,-.33),(-.2,0),(0,.33),(.2,0)])
def badge(i):
    base,tint,glow=palettes[i]
    group(ids[i],(0,0,0))
    badge_y=-4.63 if i>=3 else -3.25
    box(black,-6.55,badge_y+(.58 if i>=3 else .01),3,1.46,5.42 if i>=3 else 4.25,4.37,.48)
    tube(tint,-7.44,badge_y,3,.47,2.21,'x',10)
    tube(ink,-7.72,badge_y,3,.32,1.98,'x',10)
    emblem(i,-8.1,badge_y,3,1.92,-1)
    before=set(kit.col.objects)
    tube(black,0,0,0,.77,3.21,'x',12)
    tube(tint,.5,0,0,.4,3.05,'x',12)
    tube(ink,.82,0,0,.33,2.7,'x',12)
    emblem(i,1.21,0,0,2.49)
    m=Matrix.Translation((-11.29,6.99,-6.4))@Matrix.Rotation(-pi/2,4,'Y')
    bpy.context.view_layer.update()
    for part in set(kit.col.objects)-before:part.matrix_basis=m@part.matrix_basis
    export()
    kit.col.hide_render=kit.col.hide_viewport=True
eclipse_team=sys.argv[-1]=='eclipse'
team=[3,4] if eclipse_team else [0,1,2]
for i in team:badge(i)
def bust(i):
    base,tint,glow=palettes[i]
    skin(black,[(1,0,0,18,21),(3,0,23,21,30),(-1,0,35,17,35),(0,0,45,14,19)],12)
    tube(gun,0,0,47,17,12,'z')
    for j in range(3):tube(tint if j==1 else black,0,0,42+j*4,2.8,13,'z')
    for s in sides:
        solid(base,(12,s*17,26),(19,24,23),4,(s*-23,10,0))
        solid(tint,(20,s*19,28),(7,22,8),1.6,(s*28,-7,0))
        segment(black,(6,s*17,42),(22,s*10,11),6.6)
        segment(glow,(9,s*17,43),(25,s*10,12),2)
        box(ink,23,s*9,6,9,14,11,1.5)
        for j in range(3):box(gray,28,s*9,3+j*3,1,9,1)
        tube(black,0,19*s,70,8,11,'y')
        tube(tint,0,23*s,70,4,8,'y')
        tube(gray,0,25*s,70,2,5,'y',8)
        tube(black,0,26*s,70,1.3,3,'y',6)
    tube(ink,23,0,25,7,10)
    tube(tint,27,0,25,2,9)
    tube(black,28,0,25,1.3,8)
    emblem(i,29.7,0,25,7.3)
    skin(ink,[(6,0,51,10,12),(3,0,65,18,20),(0,0,80,18,20),(-3,0,91,12,16)],12)
def flint():
    for s in sides:
        solid(gun,(0,s*34,29),(30,24,25),5,(-s*17,0,0))
        solid(buff,(0,s*34,37),(31,25,15),3,(-s*17,0,0))
        for j in range(3):box(orange,16,s*(27+4*j),34-j,2,2,8,.4,-18)
        box(black,15,s*26,20,9,11,17,2)
        for j in range(4):box(gray,19.5,s*26,15+3*j,1,9,1.4)
        tube(gun,-12,s*19,48,43,7,'z')
        tube(orange,-12,s*19,62,6,7.3,'z')
        tube(black,-12,s*19,72,9,6,'z')
    box(buff,0,0,80,42,41,34,7)
    box(black,12,0,74,24,43,24,5)
    box(flame,17,0,85,22,44,7,1.68,5)
    box(orange,24,0,75,3,37,10,1)
    box(ink,25.7,0,75,1,35,2)
    for s in sides:
        for j in range(2):box(copper,26,s*(13+j*3),75,1,1.2,9)
        box(gun,20,s*15,63,12,12,17,2,16)
        front(26,15*s,64,4.5,steel)
    box(black,22,0,60,12,20,16,3,9)
    for j in range(-2,3):box(buff,28,j*3.6,60,2,2,10,.3,9)
    for y in (-9,0,9):
        box(gun,0,y,95,26,5,6,1.1)
        box(flame,12,y,95,4,5,5,1)
def nyx():
    for s in sides:
        solid(onyx,(0,32*s,30),(22,23,21),5,(-s*20,0,0))
        segment(sea,(11,s*27,37),(15,s*42,22),4)
        beam(onyx,(-9,s*23,27),(-30,s*42,70),11,.6,5)
        beam(blue,(-2,s*24,26),(-26,s*40,65),3,.35,4)
        segment(black,(13,16*s,28),(19,s*21,9),8)
        for j in range(3):segment(gray,(21,s*(16+j),12+j*4),(23,s*(23+j),16+j*4),2.2)
    skin(onyx,[(-4,0,49,18,27),(0,0,72,24,26),(-2,0,92,19,21),(-14,0,104,5,4)],10)
    shield(black,22,0,71,[(-20,8),(-12,18),(0,21),(12,18),(20,8),(14,-9),(0,-20),(-14,-9)],7)
    for s in sides:
        segment(blue,(26,2*s,71),(26,16*s,79),3.25)
        beam(sea,(16,17*s,87),(-4,30*s,106),8,.4,5)
        beam(sea,(26,15*s,67),(26,1*s,52),4,.3,5)
        segment(onyx,(27,s*2,79),(24,s*17,88),6)
        segment(blue,(26,s*4,85),(24,s*12,89),1.5)
    diamond(26,0,82,4,blue)
    for j in range(3):box(gun,26,0,57+j*3,2,5+j*3,1.4)
def sol():
    for s in sides:
        solid(white,(0,33*s,28),(29,25,22),5,(-s*23,0,0))
        solid(cherry,(0,33*s,34),(30,26,15),4,(-s*23,0,0))
        for j in range(3):
            beam(gold,(-3,s*(22+j*5),37),(-18,s*(32+j*8),69-j*10),6,.21,5)
        front(15,33*s,36,5,gold)
    hoop(gold,-19,0,75,28,3,4,28)
    skin(white,[(5,0,53,13,11),(1,0,73,21,18),(-2,0,89,19,20),(-3,0,96,10,14)],10)
    shield(cherry,18,0,77,[(-19,11),(-5,6),(0,16),(5,6),(19,11),(15,-6),(0,-21),(-15,-6)],6)
    for s in sides:
        segment(ink,(22,0,72),(22,18*s,78),7)
        segment(gold,(26,1*s,73),(26,16*s,78),3)
        beam(white,(21,12*s,67),(21,3*s,54),4,.5,4)
    diamond(23,0,85,6,gold)
    beam(gold,(23,0,72),(28,0,59),4,.5,4)
    beam(cherry,(0,0,90),(-20,0,107),9,.5,4)
def rook():
    # A powered welder in a mobile exosuit, with a fold-down loupe.
    for s in sides:
        tube(gun,-7,32*s,30,22,16,'y',12)
        solid(lagoon,(0,s*34,37),(31,24,24),4,(-s*16,0,0))
        solid(petrol,(3,s*36,35),(29,26,13),3,(-s*16,0,0))
        for j in range(3):box(gold,18,s*(29+j*5),39-j*1.4,2,2.7,7,.25,-20)
        box(ink,16,32*s,23,7,15,12,1.2)
        for j in range(3):box(steel,20,32*s,20+j*3,2,11,1.3,.12)
        tube(black,-15,s*27,55,52,6,'z')
        for j in range(3):tube(lagoon,-15,s*27,59+7*j,5,6.4,'z')
        segment(gray,(-13,s*23,51),(-6,s*14,63),5)
        beam(black,(15,s*18,9),(22,s*25,41),3)
        beam(steel,(19,s*21,23),(22,s*25,41),2)
    skin(lagoon,[(3,0,54,16,15),(0,0,68,23,23),(0,0,88,22,23),(-6,0,98,13,16)],12)
    box(petrol,8,0,87,37,48,14,2,-10)
    box(lagoon,8,0,91,44,49,6,2,-8)
    for y in (-14,0,14):box(white,1,y,97,25,5,6,1)
    box(ink,18,0,77,19,42,21,4,-8)
    box(blue,28,0,79,2,32,6,1,-8)
    box(steel,24,0,61,13,21,16,2,11)
    box(black,30,0,61,3,18,14,1,10)
    for j in range(4):box(lagoon,31+j*.41,0,56+3*j,2,13,1.6)
    for s in sides:
        tube(petrol,17,17*s,62,18,7)
        tube(ink,25,17*s,62,6,6)
        for j in range(3):box(steel,28.1,17*s,59+j*3,1,7,1.1)
        box(gun,29,14*s,80,2,2,6)
    segment(gold,(6,-26,77),(29,-16,78),4.5)
    tube(gold,28,-10,78,10,10)
    front(34,-10,78,7.3,blue)
    tube(white,38,-10,78,1,2)
    beam(black,(-21,-26,72),(-21,-26,101),1)
    tube(blue,-21,-26,101,3,1.8,'z')
def iris():
    # Paired orbital vanes, an asymmetric crescent and a segmented hunting visor.
    for s in sides:
        solid(mulberry,(0,33*s,27),(26,27,19),4,(-s*23,0,0))
        for j in range(3):
            beam(onyx,(-5,s*(29+j*4),22),(-18,s*(35+j*5),60-j*10),8,.35,5)
            beam(magenta,(3,s*(29+j*4),22),(-13,s*(35+j*5),59-j*10),4,.3,5)
        for j in range(3):segment(pearl,(12,s*(25+j*4),31-j*2),(17,s*(28+j*4),27-j*2),2)
        segment(black,(12,s*24,14),(20,s*15,38),6)
        segment(laser,(15,s*24,15),(22,s*16,34),1.5)
    # Planetary arcs hang off-axis behind the helmet.
    for j in range(21):
        a=(j-5)*pi/15
        b=a+pi/15
        def arc(t):return (-17+6*cos(t),34*cos(t),69+36*sin(t))
        beam(magenta,arc(a),arc(b),2.7 if j%5 else 4,None,6)
        if j%5==0:tube(pearl,*arc(a),7,2.7)
    skin(mulberry,[(6,0,50,13,11),(4,0,65,19,20),(1,0,81,21,21),(-1,0,95,14,17),(-1,0,99,8,9)],12)
    shield(black,20,0,74,[(0,21),(-21,8),(-18,-6),(-5,-20),(0,-22),(5,-20),(18,-6),(21,8)],9)
    for s in sides:
        segment(magenta,(26,s*2,73),(24,18*s,85),7)
        beam(laser,(29,s*3,74),(28,s*18,84),2.4,.75,5)
        beam(pearl,(24,s*18,80),(27,s*5,54),5,.6,5)
        beam(magenta,(8,s*16,87),(-24,s*26,103),7,.5,4)
        beam(onyx,(23,s*4,90),(15,21*s,82),6,3,5)
        tube(magenta,2,s*26,70,6,9,'y',10)
        tube(laser,2,s*30,70,3,6,'y',10)
    diamond(27,0,84,9,magenta)
    diamond(29,0,84,6,pearl)
    diamond(31,0,84,4,laser)
    for j in range(4):box(magenta,25,0,56+j*3,2,3+j*2,1.1)
def place(i):return (119 if eclipse_team else 111)*(team.index(i)-(len(team)-1)/2)
for i in team:
    group(ids[i]+'_portrait',(0,place(i),0))
    bust(i)
    (flint,nyx,sol,rook,iris)[i]()
if eclipse_team:frame('Pathfinders',(0,0,52),(810,-127,144),250,(1500,915))
else:frame('Outriders',(0,0,52),(810,-127,144),350,(1810,765))
for i in team:
    name=ids[i]
    for other in team:bpy.data.collections[ids[other]+'_portrait'].hide_render=other!=i
    y=place(i)
    cam=scene.camera
    cam.location=(575,y-216,141)
    cam.rotation_euler=(Vector((0,y,52))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.ortho_scale=124 if eclipse_team else 122
    scene.render.resolution_x=672
    scene.render.resolution_y=768
    scene.render.filepath=str(OUT.parent/'Portraits'/(name.title()+'.png'))
    bpy.ops.render.render(write_still=True)
