"""Eclipse arsenal. Local X forward, Z up. Animate additive actions and detachable magazines."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from forge import *
plasma=paint('Electric violet','743be2')
glacier=paint('Polar ice','70edfd')
oxide=paint('Hot steel','d14325')
smoke=paint('Slate armor','46516b')
toxic=paint('Ion lime','b9df31')
ocean=paint('Abyss','0d444f')

def socket(x,s,z,r=.56):
    tube(black,x,s,z,.54,r,'y',8)
    tube(steel,x,s*1.04,z,.47,r*.55,'y',6)

def vortex():
    # Paired helical waveguides and a stator cage enclosing the coolant stream.
    receiver(plasma,6.82,1)
    stock(white)
    rails(-2,25)
    holo(8,plasma)
    box(ink,21,0,2.2,13,8,8.1,.9)
    box(white,23,0,1.8,9,8.36,7.5,.86)
    box(black,22,0,-5.8,4.8,4.6,10,.55,11)
    for s in sides:
        socket(21,4.32*s,1.7,1.7)
        for j in range(3):box(plasma,24+j*1.1,s*4.28,2,.55,.34,3,0,-18)
        cable(glacier,[(3,s*3.4,4),(6,s*4.2,5.5),(16,s*4.2,5.5),(19,s*4.31,3)],.38)
    tube(glacier,48,0,2,49,1.87,'x',12)
    for x in (29,46,64):
        tube(black,x,0,2,3.8,5.45,'x',12)
        tube(plasma,x,0,2,2,5.68,'x',12)
        tube(blue,x-.48,0,2,.42,5.8,'x',12)
    for j in range(3):
        pts=[]
        for i in range(29):
            a=pi*(i/7+2*j/3)
            pts.append((29+1.25*i,3.5*sin(a),2+3.5*cos(a)))
        cable(white if j==1 else plasma,pts,.92)
    tube(ink,68,0,2,7,4.15)
    tube(white,70,0,2,2.6,4.5)
    tube(plasma,72,0,2,4,3.6)
    tube(black,73.91,0,2,.18,2.59)
    tube(glacier,73.96,0,2,.08,1.54)
    def magazine():
        box(ink,11,0,-2,9,5,5,.6)
        for x in (9,13):
            tube(plasma,x,0,-8,11,2.13,'z',10)
            tube(glacier,x,0,-8,7,2.32,'z',10)
            for z in (-6,-10):tube(ink,x,0,z,.73,2.51,'z',10)
        box(white,11,0,-13,9.4,6.1,2.72,.55)
        box(black,11,0,-14.6,8.8,5.65,1,.27)
    def action():
        for s in sides:
            box(ink,47,s*5.98,2,31,1.4,3.45,.44)
            box(white,48,s*6.55,2,24,1,3.65,.4)
            box(plasma,48,s*7.1,2,19,.45,2.13,.21)
            for j in range(7):box(glacier,41+j*2.3,s*7.33,2,1,.19,1.54,0,18)
            socket(37.57,s*7,2)
            socket(58.15,s*7,2)
    return magazine,action

def breaker():
    # Three barrels at the vertices of a triangle, with a brass shell caddy.
    receiver(oxide,7.61,2);stock(wood,True)
    box(smoke,21,0,1.9,18,11.2,10.1,1.3)
    box(ink,28,0,1.9,5,11.4,10.4,1.1)
    rails(-1,29,7.6)
    for s in sides:
        socket(23,5.65*s,2,3.51)
        tube(oxide,23,6.05*s,2,.36,2.43,'y',10)
        for j in range(3):box(gold,22+j,s*6.33,2,.41,.29,2.2,0,-14)
        box(black,16,5.67*s,2,6,.54,6,.21)
        for j in range(4):box(steel,14+j*1.44,6*s,2,.53,.23,4,0,-20)
    for j in range(4):
        x=1+3.35*j
        tube(crimson,x,-4.92,3,7,1.45,'z')
        tube(gold,x,-4.92,6.6,1.17,1.51,'z')
        tube(black,x,-4.92,7.24,.21,.62,'z')
        box(black,x,-6.41,2.8,3.36,.52,2.6,.15)
    for y,z in [(0,4.9),(2.81,.11),(-2.81,.11)]:
        tube(black,48,y,z,38,2.63)
        tube(gray,57,y,z,9,2.76)
        tube(oxide,63,y,z,4.67,2.78)
        tube(gun,66.6,y,z,2.8,2.7)
        tube(ink,67.91,y,z,.18,1.92)
        for j in range(3):tube(ink,54+j*2.44,y,z,1.03,2.84)
    box(black,35,0,-3,13,7,2.5,.48)
    for i in range(5):box(wood,31+i*2,0,-3.61,1.31,7.25,2,.28)
    box(black,60,0,8,7,2.18,1.64,.25)
    box(orange,60,0,9,4,.72,1.45,.24)
    def magazine():
        box(ink,10,0,-7,8.9,9.7,12.7,.96)
        for s in sides:
            for j in range(4):
                z=-3.31-2.64*j
                tube(oxide,10,4.78*s,z,7.22,1.28)
                tube(gold,6.5,4.78*s,z,1.06,1.33)
                tube(black,5.92,4.78*s,z,.24,.64)
            box(black,11,5.91*s,-7.5,2.36,.95,11,.22)
        box(wood,10,0,-13.2,10.2,12.53,3.22,.45)
        box(black,10,0,-14.84,10.56,12.69,1.45,.33)
    def action():
        for s in sides:
            tube(steel,42,4.67*s,4.58,21,.76)
            box(ink,45,4.72*s,1.8,14,2.75,8.6,.6)
            box(wood,45,5.38*s,1.4,13.6,2.21,6.54,.53)
            for j in range(6):box(black,40+j*2,s*6.39,1.38,.81,.37,5,.14,-14)
            box(oxide,49,s*5.08,5.55,4,2.69,2.62,.38)
        box(ink,45,0,-3.03,14,10.87,2.2,.4)
    return magazine,action

def needle():
    receiver(ocean,6.1,3);stock(smoke)
    box(white,26,0,2.35,23,6.51,7.44,.9)
    rails(-2,34)
    for s in sides:
        for j in range(7):box(black,19+j*2.12,3.27*s,2.24,.78,.36,3.18,0,24)
        segment(ink,(37,2.13*s,1),(62,4*s,-5.14),1.45)
        tube(ocean,35,3.19*s,.8,2.89,2.24,'y',10)
        socket(35,4.65*s,.8,.94)
        cable(blue,[(10,s*3.42,2.5),(14,s*4.4,3.4),(21,s*4.4,5.53),(32,s*3.13,5.53)])
        box(black,62,s*2.5,2.5,58,1.82,4,.33)
        box(ocean,75,s*2.91,2.5,29,1.39,4.34,.32)
        box(glacier,74,s*3.59,2.5,25,.24,1.33,.1)
        box(white,92,s*2.18,2.5,12,2.62,5.41,.35)
        for j in range(3):box(ink,90+j*2.4,s*3.43,2.5,1.12,.3,3.19,0,-15)
    tube(blue,66,0,2.5,61,1.32,'x',8)
    for x in (4,20):box(ink,x,0,8,4.9,5.27,4.8,.5)
    tube(black,11,0,12.1,30,3.51)
    for x in (-2,24):
        tube(ocean,x,0,12.1,7.64,4.59,'x',16)
        for j in (-2,0,2):tube(ink,x+j,0,12.1,.89,4.86,'x',16)
    tube(ink,-6.2,0,12.1,.83,4.62,'x',16)
    tube(teal,-6.77,0,12.1,.39,3.96,'x',16)
    tube(ink,-7,0,12.1,.25,3.09,'x',16)
    box(blue,-7.25,0,12.1,.16,5.86,.12)
    box(blue,-7.25,0,12.1,.16,.12,5.86)
    tube(steel,10,0,15.68,3.21,2.59,'z')
    tube(ink,10,0,16.96,1.31,2.83,'z')
    for s in sides:
        tube(black,10,4*s,12.1,4,2.51,'y')
        tube(white,10,6*s,12.1,.46,2.31,'y')
        tube(ocean,10,6.31*s,12.1,.37,1.79,'y')
    def magazine():
        magbox(11,ocean)
        for s in sides:
            box(black,11,3.11*s,-7.17,6.31,.41,4.5,.26)
            for j in range(4):box(blue,9.1+1.24*j,3.39*s,-7,.68,.31,3.11)
    def action():
        for s in sides:
            box(white,55,3.8*s,2.41,21,1.33,5.31,.33)
            box(gun,55,4.43*s,2.41,18,.53,3.8,.15)
            for j in range(7):box(blue,49+j*2,4.73*s,2.41,.77,.22,2.53,0,20)
            tube(steel,62,3.91*s,4.9,16,.53)
        for j in range(4):
            box(black,46+j*4,0,5,2.13,8,1.4,.26)
            box(ocean,46+j*4,0,5.7,1.64,6.84,.77)
    return magazine,action

def cyclone():
    receiver(smoke,8.36,4);stock(gun,True)
    box(black,25,0,.91,24,14.1,12.7,1.35)
    box(smoke,30,0,1,12,14.73,13,1.54)
    tube(ink,36,0,0,8,8.84,'x',16)
    tube(toxic,38,0,0,2.18,9.08,'x',16)
    for s in sides:
        tube(gun,20,s*7.34,1,3.35,5.67,'y',12)
        tube(ink,20,s*9,1,1.41,4.8,'y',12)
        for i in range(6):
            a=i*pi/3
            socket(20+3.26*cos(a),s*9.81,1+3.26*sin(a),.76)
        tube(toxic,20,s*10,1,.56,1.97,'y',8)
        segment(black,(13,5*s,4),(17,5*s,9),2.76)
        box(gun,24,5*s,9.07,17,2.5,2.6,.37)
        box(ink,32,5*s,7.6,4,2.7,4.2,.4)
        for j in range(5):
            box(ink,19+j*2.47,5*s,9,1.3,2.73,2.81,.13)
            box(toxic,26+j*1.84,s*7.4,2.1,1.13,.44,4.42,0,-15)
    rails(1,17)
    def magazine():
        tube(black,10,0,-7.2,15,8.77,'y',16)
        tube(smoke,10,0,-7.2,15.7,7.92,'y',16)
        tube(ink,10,0,-7.2,16,6.24,'y',16)
        tube(toxic,10,0,-7.2,16.35,3.88,'y',12)
        tube(black,10,0,-7.2,16.63,2.62,'y',10)
        for j in range(9):
            a=2*pi*j/9
            tube(gray,10+6.42*cos(a),0,-7.2+6.42*sin(a),16.31,.86,'y',6)
        for j in range(6):
            z=1.77-j*2.22
            y=-6-4*sin(j*.41)
            tube(copper,9,y,z,8.42,1.02)
            tube(gold,4.87,y,z,.77,1.06)
            tube(ink,7.58,y,z,1.8,1.09)
            beam(steel,(13,y,z),(15,y,z),1,.21)
    def action():
        # Rotate on X about (0,0,0), independently of the receiver's optic axis.
        tube(black,60,0,0,42,2.14)
        for x,r,d,c in [(43,8,5,gun),(46,8.22,1.9,toxic),(60,7.74,3.4,smoke),(74,8,5,ink),(76,8.16,1.55,toxic)]:
            tube(c,x,0,0,d,r,'x',18)
        for j in range(6):
            a=j*pi/3
            y,z=5.1*cos(a),5.1*sin(a)
            tube(gun,60,y,z,44,2.26)
            tube(black,63,y,z,13,2.36)
            tube(steel,79,y,z,5.98,2.39)
            tube(ink,81.91,y,z,.18,1.62)
            for x in (48,50,52,54):tube(ink,x,y,z,1,2.37)
            tube(gold,61,7.1*cos(a),7.1*sin(a),4.6,.77,'x',8)
            tube(steel,73,8.02*cos(a),8.02*sin(a),3.72,.73,'x',8)
    return magazine,action

def rigpart(name,objects,stroke):
    pivot=bpy.data.objects.new(name,None)
    kit.col.objects.link(pivot)
    pivot.parent=kit.root
    for obj in objects:obj.parent=pivot
    for t in range(49):
        kick=max(0,sin(pi*t/10)) if t<=10 else 0
        drop=sin(pi*(t-14)/30)**2 if 14<=t<=44 else 0
        if stroke:
            pivot.location.x=-stroke*kick
            if name=='cyclone_action':pivot.rotation_euler.x=2*pi*min(1,t/16)
        else:
            pivot.location=(-4*drop,-3*drop,-16*drop)
            pivot.rotation_euler.y=radians(21*drop)
        for prop in ('location','rotation_euler'):pivot.keyframe_insert(prop,frame=t+1)
    scene.frame_start=1;scene.frame_end=48;scene.render.fps=24
    scene.frame_set(1)

for factory,pose,x,h,stroke in [(vortex,'rifle',5,78,5),(breaker,'shotgun',8,29,7),(needle,'sniper',-6,-22,6),(cyclone,'lmg',2,-71,3)]:
    name=factory.__name__
    group(name,(x,0,h))
    reload,fire=factory()
    body=list(kit.col.objects)
    reload()
    mag=[o for o in kit.col.objects if o not in body]
    fire()
    bare=list(kit.col.objects)
    action=[o for o in bare if o not in body and o not in mag]
    export('_mag',mag)
    export('_action',action)
    export('_preview')
    gloves(pose)
    arms=[o for o in kit.col.objects if o not in bare]
    export(objects=body+arms)
    for o in arms:o.hide_render=True;o.hide_set(True)
    rigpart(name+'_mag',mag,0)
    rigpart(name+'_action',action,stroke)
frame('Helix',(30,0,0),(189,-692,157),207,(1390,1780))
