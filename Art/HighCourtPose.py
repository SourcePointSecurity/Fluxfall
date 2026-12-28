"""Replay of the six transforms in Encounter.cpp with constant world yaw.
Inputs are evaluated engine quantities (movement and bank after integration).
Wind is elapsed fraction of the warning. Hit is remaining seconds of B.Strike.
Returns actor, legs, arms, breastplate, heart in floor and local centimeters.
"""
from math import sin,cos,pi,radians
from HighCourt import scales,joints
def ease(t):return min(1,max(0,t))**2*(3-2*min(1,max(0,t)))
def frame(i,age=1.8,phase=.56,stride=0,bank=0,wind=0,hit=0,flash=0,stun=0,rage=False,scale=1.):
    W=ease(wind);H=ease(hit/.34)
    rising=bank*(16 if i==2 else 5)
    lift=(78+sin(age*3.4+phase*.15)*24+stride*8+W*17-H*21) if i==2 else 0
    swing=stride*sin(phase)*29
    bob=abs(swing)*.15+sin(age*3+phase)*1.3
    lean=-6*stride+6*flash+W*12-H*15
    if stun:lean=-31+sin(age*54)*4
    S=scales[i]*scale
    root=((0,0,lift+85*S+bob-7*H),(lean,swing*.11+rising),S)
    result=[root]
    for k,pos in enumerate(joints):
        side=1 if k%2 else -1
        pitch=roll=0;size=1
        if k<2:
            if i==2:
                pitch=-17+sin(age*4)*6-stride*16+W*24
                roll=-rising*.74+side*W*16
            else:
                rise=max(0,side*cos(phase))**2*stride
                cross=bank*side*sin(phase)
                pos=(-rise*5,side*17+cross*3,15*rise-bob/S)
                pitch=side*swing*(1-.61*abs(bank))
                roll=cross*12-rising
        elif k<4:
            pitch=-side*swing+W*93+H*39
            roll=-side*((6+W*22) if i==1 else (22+W*52+sin(age*3)*10))
            if stun>=.25:pitch,roll=-21+4*sin(age*32),side*14
        elif k==5:
            roll=age*(260 if rage else 95)+W*90
            size+=.29*W+.13*flash
        result.append((pos,(pitch,roll),size))
    return result
def sequence(n):
    t=n/30.
    # Three seconds. Advance, charge for .8 s, fire and recover.
    phase=.56+min(1,t)*3.6+max(0,t-2.5)*2
    movement=(1-ease(t-.25))*.9+ease((t-2.5)*2)*.5
    return dict(age=t+1,phase=phase,stride=movement,wind=(t-1.1)/.8 if 1.1<t<=1.9 else 0,
        hit=.34-(t-1.9) if 1.9<t<2.24 else 0,flash=ease(1-abs(t-2.45)/.13))

