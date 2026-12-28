"""Extra player-facing trim. All dimensions in centimeters."""
from KilnKit import *
import KilnKit as kit
def active(tag):
    kit.active=library[tag]
def row(x,y,z,n,clr):
    for j in range(n):box(clr,x+j*.63,y,z,.32,.77,.08,rot=(0,24,0),label='Training marks')
def valve(p,metal,col,scale=1):
    x,y,z=p
    arc(metal,p,1.41*scale,1.13*scale,.55,12,lip=.11)
    tube('black',p,1.16*scale,.4)
    tube('graph',(x-.19,y,z),.86*scale,.21,0,8)
    for a in range(0,360,90):
        box(col,*polar(p,.68*scale,a,-.32),.14,.49*scale,.29*scale,rot=(0,0,-a))
    tube('steel',(x-.37,y,z),.41*scale,.3,0,8)
def sight_detail(model,hue):
    for s in sides:
        # Milled endplate joints, recessed screws and calibration strip.
        x,z=((-2.68,7.55),(5.38,7.68),(1,7.44))[model]
        box(hue,x-2.33,s*1.21,z,.29,.55,.63,.08)
        box('steel',x-2.42,s*1.21,z,.19,.23,.37)
        bolt((x-2.23,s*1.84,z),(-1,0,0),.29)
    scale('silver',x-2.267,-.76,z-.14,7,.25,0,.092)
def details():
    active('cadence_frame')
    # Counterweight saddle and machined keeper. Pie-slice indices show the tap window.
    for j in range(10):
        a=22+j*15.1
        box('cream' if 3<=j<=6 else 'vermilion',*polar((-8.56,0,3.68),2.76,a,-.493),.22,.23,.37,rot=(0,0,-a))
    for s in sides:
        for j in range(3):
            box('black',3.91+j*1.13,s*2.42,-.85,.72,.97,.45,.13)
        tube('steel',(18.73,s*1.19,-1.34),.36,3.19)
        bolt((17.19,s*1.19,-1.34),(-1,0,0),.27)
    active('cadence_action')
    sight_detail(0,'burgundy')
    for s in sides:
        bolt((-5.55,s*1.68,6.35),(-1,0,0),.39)
        wire('cream',[(9.27,s*1.68,7.08),(15.4,s*1.47,6.94),(18.68,s*1.12,6.91)],.11)
        box('copper',4.26,s*1.98,7.46,4.57,.51,.37,.097)
    panel('Thumb plate','black',(1.19,0,7.51),X,Y,2.36,3.42,.21,.26)
    row(.66,0,7.63,3,'cream')
    active('bellows_frame')
    sight_detail(1,'copper')
    # Reservoir pressure lights, knurled shroud and inset cooling stack.
    box('graph',-13.43,0,6.79,9,5.63,1.58,.41)
    box('black',-13.4,0,7.55,7.91,4.76,.35,.17)
    for j in range(7):box('steel',-16.51+j*1.02,0,7.84,.47,3.68,.44,rot=(5,0,0))
    for s in sides:
        box('copper',-13.46,s*2.54,7.52,7.89,.57,.43,.14)
        bolt((-17.93,s*2,6.78),(-1,0,0),.36)
    for j in range(3):
        box('sun' if j==1 else 'silver',-18.03,(j-1)*.84,6.79,.36,.52,.52,.11)
    active('bellows_action')
    # Paired rails run parallel to the receiver, the plate slides above the motor.
    for s in sides:
        tube('copper',(-5.74,s*3.41,6.82),.36,3.21)
    active('cleaver_frame')
    sight_detail(2,'vermilion')
    # An over-and-under feed indicator with protected brass caps.
    box('vermilion',-8.54,0,5.86,10.68,5.66,2.46,.41,label='Feed inhibitor')
    for s in sides:
        tube('graph',(-12.02,s*1.38,5.82),1.34,4.69,0,14)
        valve((-14.37,s*1.38,5.82),'brass','sun',.86)
        for j in range(3):
            box('black',-10.61+1.32*j,s*1.44,7.07,.87,1.97,.23,.11,(0,s*14,0))
        for j in range(3):
            x=-11+2.42*j
            tube('black',(x,s*3.76,5.48),.54,.13,2,12)
            tube('brass',(x,s*3.76,5.59),.32,.17,2,8)
    active('trident_frame')
    for j in range(16):
        a=j*22.5
        box('graph',*polar((6.34,0,15.72),1.64,a,0,2),.27,.24,.59,rot=(0,a,0),label='Elevation knob')
        box('black',*polar((1,0,11),4.09,a),2.18,.31,.56,rot=(0,0,-a),label='Rubber armor')
    for s in sides:
        tube('steel',(-11.4,s*2.53,5.64),.55,9,0,12)
        for j in range(5):tube('black',(-14.61+j*.91,s*2.53,5.64),.67,.47)
        bolt((-2.37,s*2.27,7.19),(-1,0,0),.41)
    box('graph',-13.18,0,6.14,6.76,5,.82,.26)
    row(-15.41,0,6.61,7,'white')
    active('pitch_frame')
    # Rear stop with positive-lock rail, dosage fill and twin fusing conduits.
    station('graph',[(-15.57,0,4.87,5.47,3.62,.72),(-12,0,5.16,6.33,4.01,.62),(-7.19,0,5.17,6.38,4.53,.72)])
    box('black',-15.67,0,5.35,.53,5.11,1.87,.17)
    for j in range(7):
        box('mint' if j<4 else 'steel',-15.99,-1.83+j*.61,5.41,.23,.31,.65+.09*j,rot=(0,0,-14),label='Ampoule readout')
    for s in sides:
        wire('lime',[(-14.22,s*2.19,6.51),(-10.17,s*2.19,7.16),(-7.85,s*2.19,7.16)],.26)
        bolt((-15.62,s*1.96,3.98),(-1,0,0),.36)
    active('pitch_action')
    for j in range(4):
        box('graph',-4.61+j*1.51,0,7.14,.61,4.81,.22,.08)
        box('lime',-4.61+j*1.51,0,7.26,.47,1.16,.1)

