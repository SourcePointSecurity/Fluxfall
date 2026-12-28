"""Second weapon workbench. Run Blender -b -P Art/forge.py -- 38 or 39."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from foundry import *
crimson=paint('Enamel','bc2530')
mint=paint('Viridian','15866c')
azure=paint('Storm blue','237bad')
ruby=paint('Ruby','cc2974')
gripgray=paint('Graphite grip','35424b')

def receiver(c,d,w):
    grip(c)
    box(black,7,0,.4,19,d,4.1,.6)
    box(c,8,0,3.37,20,d+.3,4.82,.75)
    box(gun,10,0,5.91,25,d*.78,1.2,.21)
    for side in (-1,1):
        y=side*(d*.5+.18)
        box(ink,8,y,3.57,15,.36,2.2,.15)
        box(gray,10,y*1.05,3.66,8,.43,1.8,.12)
        box(steel,7,y*1.12,3.7,.63,.5,1.66)
        box(black,3,y,1,5,.5,1.4,.17,-15)
        tube(steel,2,y*1.1,1.3,.33,.49,'y',8)
        for i in range(3):
            box(ink,12+i*1.47,y,1.55,.86,.49,1.17,0,-15)
        for x in (0,16):
            tube(ink,x,y,3.39,.51,.64,'y',8)
            tube(steel,x,y+side*.3,3.39,.24,.36,'y',6)
        box(gun,-4.37,y*.75,6.8,1.51,1.2,.71,.13)
        for j in range(w):box(gold,5+j*.72,y,1.22,.36,.3,.84)
def rails(x1,x2,z=6.82):
    box(ink,(x1+x2)/2,0,z-.54,x2-x1,3.14,.83,.17)
    for j in range(int((x2-x1)/1.81)):box(gun,x1+1+j*1.81,0,z,1.12,3.88,.69,.1)
def cable(c,points,r=.34):
    for a,b in zip(points,points[1:]):beam(c,a,b,r,None,6)
def magbox(x,c):
    box(ink,x,0,-6.9,8,5.7,12,.86)
    box(c,x,0,-8,7.55,5.81,8,.4)
    box(black,x,0,-12.36,8.66,6.29,1.58,.25)
    for j in range(-1,2):box(gun,x+j*2.23,0,-7,1.04,6,7,.14,6)
    for s in sides:
        box(gray,x,3.1*s,-11,6,.37,.61)
def holo(x,c):
    box(black,x,0,7,7,6,1.25,.21)
    for s in sides:
        box(c,x,2.62*s,8.77,2.5,.72,3.04,.14)
        tube(gun,x,2.79*s,7.4,1.84,1.05,'y',8)
    box(gun,x,0,10.32,2.57,5.87,.61,.12)
def lance():
    receiver(azure,6.34,1)
    stock(white)
    box(white,28,0,2,23,6.61,7,.68)
    rails(0,37)
    barrel(94,28)
    for s in sides:
        box(black,28,s*3.31,2.2,17,.55,3.7,.17)
        for j in range(6):box(blue,22+j*2.36,s*3.65,2.2,1,.43,2.55,0,-22)
        beam(black,(32,2.9*s,-1),(53,3.6*s,-4.4),1.3)
        beam(gray,(52,3.6*s,-4.4),(66,4*s,-4.5),1.03)
        tube(gun,34,s*4,-1,2,1.59,'y',8)
        tube(steel,34,s*5.1,-1,.41,.71,'y',8)
        box(azure,59,2.4*s,4.67,42,1.65,2.23,.22)
        box(white,47,3.1*s,1.72,19,1.4,2.4,.2)
    tube(blue,61,0,2.5,43,2)
    for i in range(10):tube(ink,40+4.46*i,0,2.5,2,2.71,'x',8)
    tube(black,81,0,2.5,6.2,3.48)
    tube(azure,84,0,2.5,1.1,3.62)
    brake(94,gray,2.77)
    for x in (4,17):box(ink,x,0,8,4,5,4,.41)
    tube(ink,9,0,12,31,3.34)
    for x in (-3,21):
        tube(azure,x,0,12,6.91,4.13)
        for j in (-2,0,2):tube(black,x+j,0,12,.83,4.29)
    tube(black,-6.51,0,12,.71,3.99)
    tube(teal,-6.95,0,12,.36,3.38)
    tube(black,9,0,15,4.7,2.26,'z')
    tube(gray,9,0,16.84,.67,2.52,'z')
    for s in sides:
        tube(gun,9,s*3.27,12,3,2.13,'y')
        tube(steel,9,s*5,12,.4,1.79,'y')
    box(blue,-7.21,0,12,.17,.13,6.1)
    box(blue,-7.21,0,12,.17,6.1,.13)
    cable(black,[(7,-3.64,3.8),(7,-7,3.8),(10,-7.3,1.4)],.65)
    tube(gun,10,-7.3,1.4,2.4,1.14,'y')
    return lambda:magbox(10,azure)
def hammer():
    receiver(crimson,7.69,2)
    stock(wood,True)
    box(black,22,0,2.2,14,9.43,7.75,.97)
    for side in sides:
        y=2.35*side
        tube(black,44,2.35*side,2.5,40,2.27)
        tube(gray,32,y,2.5,23,2.41)
        for i in range(3):tube(steel,55+i*3.06,y,2.5,1.6,2.56)
        tube(crimson,63,y,2.5,2,2.43)
        tube(black,63.81,y,2.5,.38,1.68)
        tube(crimson,20,side*4.74,2.3,1.38,2.8,'y')
        tube(steel,20,side*5.51,2.3,.51,1.52,'y')
        box(black,20,side*5.83,2.3,2,.14,.36)
        segment(gun,(17,side*3.1,5.3),(10,side*3.1,8),1.14)
    box(wood,34,0,-.9,19,8.29,3.5,.65)
    for i in range(8):box(black,27+i*2,0,-1,.9,8.46,3.1,.2)
    box(gun,41,0,5,30,1.64,.81,.19)
    for j in range(4):
        tube(crimson,4+j*3,-4.75,3,6,1.29,'z')
        tube(gold,4+j*3,-4.75,6.1,.86,1.4,'z')
    sight(55)
    def mag():
        tube(ink,12,0,-6,11,7.37,'y',16)
        tube(wood,12,0,-6,11.44,6.42,'y',16)
        tube(gun,12,0,-6,11.88,5.72,'y',16)
        for j in range(8):
            a=2*pi*j/8
            x,z=12+4.23*cos(a),-6+4.23*sin(a)
            tube(gold,x,0,z,12.22,1.28,'y',8)
            tube(black,x,0,z,12.44,.61,'y',8)
        tube(crimson,12,0,-6,12.7,2.64,'y')
        tube(steel,12,0,-6,13,1.06,'y')
    return mag
def fang():
    receiver(mint,5.8,3)
    # Compact folding stock, pronged muzzle and angled forward grip.
    for s in sides:
        beam(steel,(-4,2*s,3),(-21,2*s,2),.88)
        tube(gun,-7,2*s,3,2,1.54,'y',8)
    box(ink,-21,0,-1,3.89,5.33,10,.87,-7)
    box(mint,-18,0,2,8,4.76,4,.53)
    for x in (-18,-16):
        box(black,x,0,2,.96,4.99,2,0,-18)
    box(black,20,0,1.9,14,6,6,.52)
    box(ink,22,0,-5.8,4.8,4.64,10,.48,11)
    for j in range(4):box(gun,22-j*.4,0,-4-j*1.48,4.64,4.9,.6)
    barrel(41,25,2)
    tube(gun,32,0,2.5,11.9,3.45,'x',8)
    for j in range(4):tube(ink,28+j*2.55,0,2.5,.95,3.61,'x',8)
    for s in sides:
        beam(mint,(34,2.67*s,3.4),(40.5,2.99*s,5.93),1.21,.34,5)
        box(mint,21,3*s,2,10,.83,4,.16)
        for j in range(4):box(black,18+j*2,3.42*s,2,1,.32,2.46,0,-12)
    rails(0,25)
    holo(8,mint)
    sight(24)
    def mag():
        box(ink,11,0,-4,6,4.52,8,.52,-9)
        box(gun,12.5,0,-10,6,4.52,7,.45,-19)
        box(ink,15,0,-15,6,4.52,6,.43,-31)
        box(mint,16,0,-17,7,4.81,2.1,.37,-30)
        for x,z,t in [(11,-5,-9),(12.5,-10,-19),(15,-15,-31)]:
            for s in sides:box(jade,x+s*1.53,0,z,.62,4.79,4,0,t)
    return mag
def cannon():
    receiver(olive,7.72,4)
    stock(gun,True)
    box(ink,24,0,2,26,11,10,.97)
    box(olive,31,0,2,17,11.4,10.46,.7)
    rails(-2,36)
    tube(black,53,0,2.5,36,4.77,'x',12)
    for i in range(8):tube(gray,41+i*2.66,0,2.5,1.33,5.76,'x',12)
    tube(olive,64,0,2.5,8,6.22,'x',12)
    brake(79,gun,5.23)
    for s in sides:
        segment(black,(19,s*5,4),(21,s*5,8),2)
        segment(black,(33,s*5,4),(31,s*5,8),2)
        box(gun,26,s*5,8.65,13,2.54,2.37,.43)
        for j in range(4):box(black,23+j*2,s*5,8.65,.88,2.62,2.59,.11)
        box(ink,32,s*5.8,2,11,.62,5,.32)
        for j in range(4):box(orange,29+j*2.1,s*6.13,2,1.18,.17,3,0,15)
    def mag():
        box(gun,12,0,-8,16,12.6,14,.92)
        box(black,12,0,-2,17,13,3,.47)
        box(olive,12,0,-9,16.5,13,8,.54)
        for i in range(6):
            y,z=-6-i*.38,1-i*2.42
            tube(copper,11,y,z,10,1.12)
            tube(gold,6,y,z,1.14,1.21)
            tube(black,10,y,z,2.1,1.22)
            beam(steel,(16,y,z),(18.5,y,z),1.1,.18)
    return mag
def prism():
    receiver(ruby,6.74,5)
    stock(ruby)
    box(black,20,0,2,15,7.65,6,.74)
    box(ink,22,0,-5.4,4.6,4.4,10,.62,9)
    rails(-2,23)
    holo(6,ruby)
    tube(blue,47,0,2.5,48,2.2,'x',6)
    for j in range(6):
        x=29+6*j
        tube(ink,x,0,2.5,3,4,'x',6)
        tube(ruby,x,0,2.5,1.3,4.39,'x',6)
    for a in [0,2*pi/3,4*pi/3]:
        y=4.3*sin(a)
        z=2.5+4.3*cos(a)
        beam(gun,(23,y,z),(60,y,z),1.54,None,6)
        beam(ruby,(49,y,z),(70.41,y*1.35,2.5+1.35*(z-2.5)),2.11,.19,4)
        beam(laser,(28,y*1.23,2.5+1.23*(z-2.5)),(56,y*1.23,2.5+1.23*(z-2.5)),.5,None,6)
    for s in sides:
        cable(laser,[(6,s*3.55,3),(10,s*5.16,6),(14,s*5.15,6),(19,s*3.8,3)],.38)
        box(steel,21,s*3.95,3,3,1,3,.21)
    def mag():
        box(ink,11,0,-3.4,8.18,5.1,6,.76)
        tube(ruby,11,0,-8,7.77,3.25,'z',8)
        tube(blue,11,0,-9,4.85,3.36,'z',8)
        tube(gun,11,0,-12,2.8,3.67,'z',8)
        for j in range(4):
            a=pi*j/2
            beam(black,(11+3*cos(a),3*sin(a),-5),(11+3*cos(a),3*sin(a),-11),.72,None,6)
    return mag
def carriage(name):
    # All geometry remains in weapon-local centimeters. Slide in negative X.
    if name=='lance':
        for s in sides:
            beam(black,(43,3.51*s,5.77),(67,3.51*s,5.77),.82)
            beam(steel,(49,3.51*s,5.77),(63,3.51*s,5.77),.88)
            box(azure,60,3.68*s,4.25,12,1.46,4.18,.46)
            box(ink,60,4.41*s,4.35,10,.47,2.07,.18)
            for j in range(4):box(blue,57+j*2,4.64*s,4.37,1.25,.24,1.27,0,-18)
            tube(gun,65,4.31*s,5.66,.87,.67,'y',8)
    elif name=='hammer':
        for s in sides:
            tube(steel,40,4.39*s,2.61,22,.68)
            box(black,41,4.86*s,2.6,11.31,1.17,3.15,.36)
            box(crimson,41,5.39*s,2.6,9,.48,2.74,.18)
            for x in (38,44):
                tube(ink,x,5.62*s,2.6,.46,.81,'y',8)
                tube(steel,x,5.93*s,2.6,.24,.44,'y',6)
            for i in range(3):box(gold,40+i,5.69*s,2.6,.51,.23,1.33,0,-19)
    elif name=='fang':
        box(gun,11,-3.51,3.69,8.14,1.37,2.33,.34)
        box(mint,9,-4.13,3.69,4.17,.69,2.23,.11)
        tube(steel,11.5,-5.12,3.9,3.86,.7,'y',8)
        box(ink,11.5,-7.12,3.9,4.62,1.62,1.86,.23)
        for x in (10,11,12,13):
            box(gripgray,x,-7.94,3.9,.45,.29,1.58)
        box(jade,9,-4.52,3.69,2.11,.17,.55)
        box(steel,10,3.49,3.67,8.51,.61,1.76,.14)
    elif name=='cannon':
        for s in sides:
            tube(black,49,6.05*s,2.5,22,1.37)
            tube(steel,52,6.05*s,2.5,11,1.43)
            tube(olive,44,6.05*s,2.5,9.33,1.98,'x',10)
            for j in range(3):tube(black,41+j*2.51,6.05*s,2.5,.91,2.09,'x',10)
            box(gun,52,5.87*s,4.18,6.7,2.15,2.45,.27)
            box(orange,52,6.95*s,4.18,4.7,.41,.91,.12)
    elif name=='prism':
        for j in range(3):
            a=2*pi*j/3
            y,z=5.41*sin(a),2.5+5.41*cos(a)
            beam(ruby,(31,y,z),(48,y,z),1.25,None,6)
            beam(ink,(36,y,z),(44,y,z),1.44,None,6)
            for i in range(3):
                x=37+2.5*i
                beam(blue,(x,y,z),(x+1,y,z),1.58,None,6)
            beam(violet,(46,y,z),(49,y,z),1.54,.98,6)

def make(f,pose,where):
    group(f.__name__,where)
    attach=f()
    body=set(kit.col.objects)
    attach()
    bare=list(kit.col.objects)
    mag=[o for o in bare if o not in body]
    carriage(f.__name__)
    actions=[o for o in kit.col.objects if o not in bare]
    bare+=actions
    export('_action',actions)
    export('_preview')
    export('_mag',mag)
    gloves(pose)
    export(objects=[o for o in kit.col.objects if o not in mag and o not in actions])
    for o in set(kit.col.objects)-set(bare):
        o.hide_render=True
        o.hide_set(True)
if sys.argv[-1]=='38':
    make(lance,'sniper',(-7,0,20))
    make(hammer,'shotgun',(5,0,-19))
    frame('Siege',(22,0,0),(148,-630,182),141,(1620,1040))
if sys.argv[-1]=='39':
    make(fang,'smg',(11,0,38))
    make(cannon,'lmg',(-3,0,1))
    make(prism,'rifle',(0,0,-36))
    frame('Tempest',(23,0,0),(140,-630,133),138,(1540,1330))
