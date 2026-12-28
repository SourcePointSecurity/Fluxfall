"""Additional weapons with reload-ready magazines and bare preview meshes."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from expansion import *
def grip(c):
    box(ink,-3,0,-6,5.4,4.1,13,.7,-15)
    box(c,-3,0,-6,4,4.3,9,.5,-15)
    for j in range(5):
        box(black,-2-.4*j,0,-3.4-j*1.4,3.4,4.5,.64,0,-10)
    box(black,2.2,0,-4.6,9,1.4,.9,.15)
    box(black,6,0,-2,1,1.4,5,.15,10)
    box(steel,2.1,0,-1.8,.8,.92,3,.15,22)
    box(gun,-1,0,2.5,11.6,5.6,7,.5)
    box(ink,-6.9,0,2.6,.72,4.7,4.5,.2)
    box(gray,-3,0,6.1,3.7,5.3,1.3,.3)
    for side in sides:
        box(black,-3,side*2.13,7.6,2.4,1.2,2.7,.13)
        box(blue,-4.27,side*2.13,8,.2,.7,.7)
        for j in range(3):box(ink,-4+j,side*2.85,4,.49,.19,2,0,-17)
        tube(black,-3.3,side*2.87,1.5,.51,.84,'y',8)
        tube(steel,-3.3,side*3.14,1.5,.23,.43,'y',6)
def stock(c,solid_stock=False):
    if solid_stock:
        box(c,-16,0,.9,21,5.7,7.7,1.27,-7)
        box(black,-16,0,4.5,14,5.8,2.7,.5)
        for i in range(4):
            box(gun,-23+1.66*i,0,.6,1,5.92,3.85,0,17)
    else:
        for h in (4,-1):
            beam(gray,(-6,0,2),(-24,0,h),1.1)
        box(c,-10,0,2,7,4.1,4.5,.48)
        box(c,-22,0,3.4,7,4.33,3.65,.44)
        segment(ink,(-25,0,-5),(-15,0,0),2)
    box(black,-26,0,-.1,3.48,5.8,11,.65,-6)
    box(gun,-28,0,-.2,1.4,5.57,10.68,.32,-6)
def sight(x):
    box(black,x,0,5.8,2.1,2.8,4.8,.4)
    box(blue,x,0,8.45,.9,.73,1.6)
def brake(x,c,r=2.5):
    tube(c,x-4,0,2.5,8,r,'x',10)
    for i in range(3):
        tube(ink,x-1.4-i*1.8,0,2.5,.79,r+.19,'x',10)
    tube(ink,x-.1,0,2.5,.2,r*.65)
def cylinder(x,z,rad,w,c,shells):
    tube(gun,x,0,z,w,rad,'x',16)
    for j in range(shells):
        a=j*pi*2/shells
        y=rad*.75*sin(a)
        h=z+rad*.75*cos(a)
        tube(ink,x,y,h,w*.94,rad*.3,'x',8)
        tube(c,x-w*.42,y,h,w*.22,rad*.25,'x',8)
        tube(black,x-w*.54,y,h,w*.06,rad*.13,'x',8)
    tube(c,x,0,z,w*.18,rad*1.07,'x',16)
def stick(x,c,angle=13):
    box(ink,x,0,-7,7.95,4.6,17,.7,angle)
    box(c,x,0,-7,6.64,4.79,13,.43,angle)
    for j in range(3):
        box(black,x+j*1.86-1.86,0,-7,1.05,5.1,11,.1,angle)
    box(gun,x-7*sin(radians(angle)),0,-14,9,5.39,2.4,.36,angle)
def barrel(length,offset,r=1.33):
    tube(ink,(length+offset)/2,0,2.5,length-offset,r)
def revolver():
    grip(copper)
    box(copper,7,0,6.5,22,5.3,2.04,.45)
    box(copper,8,0,-1.65,16,4.2,1.48,.25)
    box(copper,14.4,0,2.7,4,5,8,.45)
    box(black,22,0,3.75,16,4.5,6.5,.55)
    box(copper,23,0,6.8,15,4.8,1.9,.37)
    for i in range(5):box(ink,17+i*2.5,0,6.7,1.4,5,1,.1,17)
    tube(steel,22,0,.3,13,1.3)
    barrel(36,14,1.68)
    brake(36,copper,3)
    sight(28)
    for side in sides:
        tube(gold,14,side*2.6,3,.48,1.01,'y',8)
    return lambda:cylinder(7,2.46,3.61,9,copper,6)
def scatter():
    grip(gold)
    stock(gold,True)
    box(gold,8,0,3,20,7.43,7,.7)
    box(black,23,0,2.5,16,7.84,7.54,.74)
    box(wood,33,0,-.44,14,6.48,5,.82)
    for i in range(7):box(black,27+1.9*i,0,-1,.89,6.67,4,.19)
    barrel(59,20,2.4)
    tube(steel,43,0,-1.53,25,1.59)
    for x in (29,44,49):tube(gray,x,0,2.5,1.3,2.82)
    brake(59,gold,3.23)
    for i in range(6):
        tube(flame,1+i*2.46,-4.1,2.6,5.76,1.12,'z',10)
        tube(gold,1+i*2.46,-4.1,5.8,.92,1.22,'z',10)
    sight(48)
    def drum():
        tube(black,14,0,-5,12,8,'y',16)
        tube(gold,14,0,-5,12.5,7,'y',16)
        tube(ink,14,0,-5,13,5.95,'y',16)
        tube(gun,14,0,-5,13.4,3,'y',12)
        for i in range(9):
            a=i*2*pi/9
            tube(wood,14+4.4*cos(a),0,-5+4.4*sin(a),13.32,1.26,'y',8)
    return drum
def coil():
    grip(white)
    stock(white)
    box(white,13,0,2,29,7,7,.67)
    box(ink,17,0,5.7,38,5,2,.3)
    barrel(88,23,1.67)
    tube(blue,54,0,2.5,49,2.42)
    for i in range(12):
        tube(ink,33+i*3.7,0,2.5,2.15,4.1,'x',10)
        tube(copper,33+i*3.7,0,2.5,1.1,4.36,'x',10)
    for s in sides:
        box(white,54,s*3.44,5,54,2.54,2.78,.47)
        box(ink,16,s*3.45,2,16,.4,3.5,.16)
        for j in range(6):box(blue,10+j*2.13,s*3.76,2,1.34,.27,2)
    box(black,29,0,-1,15,6.7,4,.4)
    tube(white,78,0,2.5,6,5,'x',10)
    brake(88,gun,3.44)
    box(gun,9,0,7,13,4,3,.4)
    tube(black,9,0,11,31,3.4)
    for x in (-3,22):
        tube(white,x,0,11,7,4)
        tube(blue,x,0,11,1.4,4.12)
    tube(black,-6.7,0,11,.48,3.7)
    tube(teal,-7,0,11,.37,3.2)
    box(blue,-7.3,0,11,.16,.12,5.8)
    box(blue,-7.3,0,11,.16,5.8,.12)
    tube(gun,7,0,14,4,2.4,'z')
    return lambda:stick(12,copper,8)
def rotary():
    grip(flame)
    stock(flame,True)
    box(gun,10,0,2,24,9,8,.8)
    tube(ink,25,0,2.5,19,7,'x',16)
    tube(flame,24,0,2.5,11,7.37,'x',16)
    for j in range(6):
        a=2*pi*j/6
        y=4.19*cos(a)
        z=2.5+4.19*sin(a)
        tube(gray,54,y,z,44,1.84)
        tube(ink,75.92,y,z,.16,1.15)
    for x in (36,53,70):
        tube(ink,x,0,2.5,5.44,6.7,'x',16)
        tube(flame,x,0,2.5,2,6.93,'x',16)
    box(black,26,0,-5,16,6,3,.5)
    for j in range(7):
        box(gray,1+j*2.27,0,3.13,.91,9.13,4.41,.13,15)
    def belt():
        box(olive,11,0,-8,17,12,15,1.02)
        box(ink,11,0,-2,18,13,3,.48)
        for j in range(7):
            tube(gold,11,-6.83-.36*j,1-j*2,9,1)
            tube(gun,10,-6.83-.36*j,1-j*2,2,1.05)
    return belt
def vector():
    grip(moss)
    stock(moss)
    box(moss,12,0,3,25,6.57,7,.6)
    box(black,11,0,-3,11,6,9,.65,21)
    box(gun,24,0,1,11,6.67,6.31,.61)
    box(ink,22,0,-5,4,4.6,9,.49,9)
    box(gun,8,0,6.45,21,4.5,1.75,.27)
    barrel(46,23)
    tube(ink,36,0,2.5,19.95,3.54)
    for i in range(8):tube(gray,29+i*2,0,2.5,.91,3.66)
    tube(jade,41,0,2.5,1.01,3.67)
    for j in range(5):box(black,3+j*2.8,0,2,1.4,6.82,4,.14,-25)
    sight(24)
    return lambda:stick(8,jade,24)
def pulse():
    grip(violet)
    stock(violet)
    box(ink,13,0,2.3,32,6.92,7.31,.86)
    box(violet,11,0,4.76,26,7.41,3.9,.68)
    box(gun,22,0,-4,4,4.23,10,.41,10)
    barrel(65,19,2)
    tube(amethyst,42,0,2.5,30,3)
    for j in range(7):
        tube(violet,30+4*j,0,2.5,2,4,'x',8)
    for sign in sides:
        box(gun,40,sign*2.82,5.45,31,2.22,2.67,.5)
        box(black,11,sign*3.68,3,17,.61,2.78,.15)
        for j in range(5):
            box(laser,5+j*2.9,sign*4,3,1.6,.21,1.86,.07,22)
        beam(violet,(48,sign*3.53,5.4),(64,sign*4,6.44),2.12,.46,6)
    tube(ink,56,0,2.5,6,4.06)
    tube(laser,59,0,2.5,2,3.89)
    tube(gun,61,0,2.5,4,3.77)
    sight(54)
    return lambda:stick(11,violet,-15)
if __name__=='__main__':
    for idx,(create,pose) in enumerate(zip((revolver,scatter,coil,rotary,vector,pulse),('pistol','shotgun','sniper','lmg','smg','rifle'))):
        group(create.__name__,(-63+(idx%2)*128,0,52-49*(idx//2)))
        magazine=create()
        body=set(kit.col.objects)
        magazine()
        bare=list(kit.col.objects)
        mag=[o for o in bare if o not in body]
        export('_preview')
        export('_mag',mag)
        gloves(pose)
        export(objects=[o for o in kit.col.objects if o not in mag])
        for part in set(kit.col.objects)-set(bare):
            part.hide_render=True
            part.hide_set(True)
    frame('Foundry',(21,0,0),(88,-670,145),263,(1750,1000))
