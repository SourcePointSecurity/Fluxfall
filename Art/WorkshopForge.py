"""Fluxfall 1.2.1 gunsmith module forge.
python -B Art/WorkshopForge.py --export --check
blender -b -t 2 --factory-startup -P Art/WorkshopStudio.py -- --render

Receiver coordinates use centimeters. Muzzle at exit plane, open sleeve behind,
grip below frame, magazine heel at local foot, stock at rear face, laser on left.
"""
from pathlib import Path
from collections import Counter
from math import sin,cos,pi,radians
import sys
ROOT=Path(__file__).resolve().parent
sys.path.insert(0,str(ROOT))
from AuroraForge import (library,start,shape,station,extrusion,box,arc,tube,beam,
    wire,polar,add,mul,sub,dot,cross,triangles,serialized,deserialize,spin,Y,Z,X)
from TackleForge import PAL,KEYS,profile,rivet,gill,bearing,cylinder,taper
OUT=ROOT.parent/'Content'/'Models'
STATIONS='muzzle barrel grip mag stock laser'.split()
NAMES=[
 'Ported brake|Felt suppressor|Split compensator|Flash cone|Vented choke|Whisper can|Jet diverter|Dragon crown',
 'Cutback|Fluted|Heavy sleeve|Long bore|Cooling rib|Lattice|Duplex|Prism tube',
 'Hand stop|Angled|Vertical|Bipod|Guard|Offset|Tether hook|Shock wedge',
 'Speed pull|Extended|Compact|Double stack|Heavy drum|Reserve box|Siphon|Dynamo',
 'Pad|Wire|Folded|Stabilizer|Counterweight|Carbon|Medic brace|Exoframe',
 'Crimson|Rangefinder|Mint|Pulse|Spotlight|Threat light|Arc emitter|Ring array']
NAMES=[x.split('|') for x in NAMES]
# Local emitter seats are also consumed by WorkshopRig.cpp.
LASERS=[7.43,8.44,6.13,7.82,7.91,8.43,9.52,8.64]
def key(s,t):return 'fit_%s_%d'%(STATIONS[s],t)
def seat(m,x,r,ri,d,n=12,b=.08):
    arc(m,(x,0,0),r,ri,d,n,lip=min(.29*d,b,.48*(r-ri)))
def cone(m,x,r,q,w,ri,n=16):
    # Hollow flared tube built from separate frustum staves.
    for j in range(n):
        pts=[]
        for dx,rad in ((-w/2,r),(w/2,q)):
            a,b=j*360/n,(j+1)*360/n
            pts.append([polar((x+dx,0,0),d,t) for t,d in ((a,ri),(a,rad),(b,rad),(b,ri))])
        shape('Flare',m,pts)
def fin(m,x,r,k,l,w,h,tilt=0):
    p=polar((x,0,0),r,k)
    box(m,*p,l,h,w,min(.16,w*.3,h*.3),(0,tilt,-k),'Cooling fin')
def port(t):
    seat('iron',.01,2.09,1.02,1.98)
    seat('gold',.82,2.18,1.66,.39)
    seat('signal',1.21,2.04,1.48,.35)
    if t==1:
        for j in range(3):
            x=1.79+j*1.98
            seat('band',x,2.18,1.04,.91,10)
            if j!=2:
                for k in (90,270):
                    arc('shade',(x+1.03,0,0),2.06,1.04,1.14,4,0,k-32,k+32,.1)
        seat('iron',6.46,2.03,1.22,1.)
    if t==2:
        seat('matt',7.34,2.11,1.02,12.1,20)
        for j in range(12):
            seat('strap' if j%2 else 'iron',1.82+j*.95,2.28,2.,.88,14)
        seat('band',13.35,2.22,1.09,1.26,16)
        for j in range(6):fin('matt',13.37,2.22,j*60,.63,.41,.19)
    if t==3:
        for k in (0,180):
            arc('shade',(3.55,0,0),2.01,1.11,4.67,8,0,k-71,k+71,.16)
            arc('blade',(6.13,0,0),2.46,1.11,1.08,8,0,k-68,k+68,.17)
            fin('gold',4.32,2.03,k,3.56,.67,.31)
        arc('iron',(3.61,0,0),2.1,1.24,4.82,3,0,247,293,.13)
    if t==4:
        cone('shade',4.35,1.92,2.88,6.17,1.22)
        seat('band',7.35,3.02,2.57,.83)
        for j in range(6):
            k=j*60
            beam('Reed','gold',polar((1.71,0,0),1.91,k),polar((7.,0,0),2.82,k),.16,None,6)
        seat('signal',6.78,2.93,2.54,.4)
    if t==5:
        cone('iron',5.4,2.34,1.73,8.24,1.11)
        for j in range(4):
            x=2.22+j*1.73
            seat('band',x,2.44-j*.16,1.78-j*.14,.72,16)
            for k in (0,180):
                fin('matt',x+.66,2.37-j*.156,k,.58,1.09,.18)
        seat('gold',9.27,1.88,1.15,.69)
        seat('signal',8.57,1.92,1.52,.56)
    if t==6:
        seat('shade',9.85,2.43,1.01,17.36,18)
        for x in (1.94,3.42,13.71,15.87,17.74):
            seat('band',x,2.53,2.21,.77,18)
        for k in range(0,360,45):
            fin('iron',8.41,2.47,k,8.86,1.27,.31)
            fin('signal',8.41,2.69,k,7.64,.26,.12)
        seat('gold',18.4,2.39,1.34,.64)
    if t==7:
        seat('matt',4.75,1.8,1.02,7.28)
        for k in (0,120,240):
            for j in range(3):
                arc(('band','shell','gold')[j],(2.17+j*2.41,0,0),2.69,1.63,1.92,5,0,k+12*j-44,k+12*j+44,.19)
                fin('signal',2.12+j*2.41,2.72,k+12*j,1.21,.44,.23)
        seat('band',8.63,2.27,1.07,1.26,8)
    if t==8:
        seat('shade',3.55,2.24,1.13,4.82,16)
        seat('gold',4.57,2.43,1.77,.74)
        seat('signal',5.47,2.47,1.88,.82)
        for j in range(8):
            k=j*45
            length=6.9 if j%2 else 4.37
            arc('band',(6.31,0,0),2.54,1.43,1.71,3,0,k-18,k+18,.14)
            taper('blade',polar((6.31,0,0),2.09,k),polar((6.31+length,0,0),2.48,k+10),.76,.13,6)
            fin('signal',6.74,2.64,k,1.45,.29,.21)
def sleeve(t):
    # Aft and fore rings use a common flat datum at x=-1.5 cm.
    length=(7.3,13.8,14.2,19.2,16.1,17.3,13.3,18.4)[t-1]
    a,b=-1.58-length,-1.58
    x=(a+b)*.5
    seat('iron',b,2.42,1.25,1.16)
    seat('iron',a,2.43,1.31,1.17)
    seat('signal',b-.82,2.29,1.34,.59)
    if t==1:
        seat('shade',x,2.18,1.27,length,10)
        for j in range(6):
            fin('band',x,2.13,60*j,3.91,1.32,.53)
    if t==2:
        seat('iron',x,1.87,1.18,length,12)
        for j in range(12):
            fin('band' if j%3==0 else 'shade',x,2.05,30*j,length-.68,.73,.68)
    if t==3:
        seat('shade',x,2.73,1.42,length,10)
        for q in (x-5.3,x-4.16,x+4.69,x+5.91):
            seat('band',q,2.84,2.52,.67,10)
        for k in (0,180):
            fin('gold',x,2.76,k,6.11,2.18,.37)
            fin('matt',x,2.99,k,4.97,.84,.17)
    if t==4:
        seat('band',x,1.78,1.09,length,16)
        for k in (0,180):
            fin('shade',x,1.89,k,length-.4,1.48,.79)
            fin('light',x,2.28,k,length*.71,.32,.21)
        for j in range(4):seat('iron',a+1.22+j*.89,2.27,1.48,.51)
    if t==5:
        seat('matt',x,1.94,1.23,length)
        seat('signal',x,2.07,1.85,length*.87,12)
        for j in range(10):
            seat('band' if j%3==0 else 'iron',a+1.42+j*1.42,2.74,1.89,.76,12)
    if t==6:
        seat('matt',x,1.8,1.28,length)
        for s in (-1,1):
            for k in range(0,360,90):
                rail=[polar((a+length*i/10,0,0),2.17,k+s*i*18) for i in range(11)]
                wire('band' if s<0 else 'shell',rail,.32,5)
        seat('signal',x,2.62,1.91,.72)
    if t==7:
        seat('shade',x,2.08,1.26,length)
        for s in (-1,1):
            for j in range(2):
                p=(x,s*2.37,(j-.5)*1.45)
                tube('iron',p,.72,length,0,8)
                tube('signal',add(p,(.26,0,0)),.75,length*.52,0,8)
                for f in (-.34,.34):tube('gold',add(p,(length*f,0,0)),.9,.74,0,8)
            fin('shell',x,3.1,90+90*s,length*.58,1.27,.36)
    if t==8:
        seat('matt',x,2.09,1.25,length)
        for j in range(6):
            k=60*j
            fin('band',x,2.12,k,length*.89,1.82,.72)
            fin('signal',x,2.53,k,length*.8,.97,.21)
            for f in (-.36,0,.36):fin('gold',x+f*length,2.67,k,.74,1.53,.49)
def rest(t):
    box('iron',0,0,.27,7.84,3.42,1.78,.54)
    box('band',0,0,-.68,6.89,3.71,.76,.31)
    rivet(-2.52,1.73,-.14,.42)
    rivet(2.52,1.73,-.14,.42)
    box('signal',0,0,-1.26,4.49,3.38,.49,.16)
    if t==1:
        profile('shade',[(-1,-.93),(2.51,-.93),(3.25,-5),(1.94,-5.47),(-.7,-3.46)],3.17)
        rivet(1.54,1.61,-3.27,.57)
    if t==2:
        profile('strap',[(-5.43,-.91),(3.17,-.91),(3.13,-5.09),(1.25,-5.87),(-5.43,-2.31)],3.35)
        for j in range(4):
            box('iron',-3.43+j*1.4,0,-2.73-j*.73,.75,3.78,1.32,.1,(-29,0,0))
    if t==3:
        beam('Grip','strap',(-1.47,0,-10.4),(0,0,-1),1.51,1.79,12)
        for j in range(7):tube('iron',(-1.26+.17*j,0,-9.8+1.21*j),1.84,.69,2,10)
        tube('band',(-1.61,0,-10.73),2.05,.95,2,10)
    if t==4:
        for sign in (-1,1):
            a=(0,sign*.91,-1.22);b=(4.8,sign*5.77,-8.31)
            taper('iron',a,b,1.23,.77,8)
            beam('Tendon','gold',(0,sign*.56,-1.73),(3.74,sign*4.23,-8.0),.34,None,6)
            box('strap',*b,3,2.12,1.22,.29)
            bead=add(a,(0,sign*.61,0))
            tube('band',bead,1.28,.88,1,10)
    if t==5:
        for y in (-1,1):
            path=[(-4,y,-.28),(-4.54,y,-3.44),(-2,y,-6.2),(2,y,-6.2),(4.54,y,-3.44),(4,y,-.28)]
            wire('shell',path,.74,7)
            wire('band',[(x,p*1.48,z) for x,p,z in path],.29)
        box('iron',0,0,-6.28,4.7,3.62,1.46,.43)
        gill(-1.48,1.81,-6.29,4,1,.97)
    if t==6:
        beam('Crank','band',(0,0,-1),(0,-3.31,-3.02),1.66,None,10)
        beam('Crank','shade',(0,-3.31,-3.02),(-1.71,-4.61,-9.6),1.78,None,10)
        for j in range(5):tube('iron',(-1.44+.31*j,-4.48+.26*j,-8.84+1.17*j),1.96,.66,2,9)
        tube('gold',(-1.74,-4.72,-9.96),2.04,.91,2,9)
    if t==7:
        profile('shell',[(-2.24,-1),(2.24,-1),(1.41,-3.31),(-1.41,-3.31)],3.53)
        arc('gold',(0,0,-5.18),2.91,1.62,2.67,16,1,38,349,.16)
        bearing(0,1.82,-2.18,1.02)
    if t==8:
        profile('shade',[(-4,-.91),(3,-.91),(4.21,-4.18),(2.19,-8.13),(-.12,-8.11),(-4.17,-2.41)],3.99)
        bearing(1.49,2.12,-4.48,2.18)
        for j in range(3):
            box('gold',-3.03+.73*j,0,-3.71-j*1.15,.78,4.23,.93,.21,(-24,0,0))
def overmold():
    # A ribbed vertical bearer for guns with a permanent front grip. The
    # underlying handle has a 4 x 4 cm nominal section and the seated length
    # is 8 cm. Leave the finger faces shallow to preserve the firing pose.
    box('strap',0,0,0,4.17,4.13,7.83,.42,label='Compression liner')
    for side in (-1,1):
        z=side*3.55
        box('iron',0,0,z,4.58,4.47,.81,.27,label='Split clamp')
        box('band',0,0,z+side*.36,4.51,4.39,.23,.081,label='Burnished lip')
        for x in (-1.34,1.34):rivet(x,2.21,z,.28)
    # End caps hold the latch and a narrow live status window.
    box('shade',0,0,-4.04,4.44,4.32,.45,.147)
    box('signal',0,0,2.97,4.26,4.32,.27,.093)
    for side in (-1,1):
        box('matt',0,side*2.04,-.15,3.68,.24,5.69,.09)
        for j in range(5):
            z=2.03-j*1.05
            box('iron',.48,side*2.16,z,2.44,.21,.51,.078,(12,0,0),'Chevron tread')
            box('shade',-1.21,side*2.16,z-.11,.84,.22,.49,.079,(-21,0,0),'Return tread')
    for j in range(4):
        box('matt',-2.08,0,1.97-j*1.33,.34,3.91,.63,.129,label='Finger rib')
    box('band',2.06,0,0,.26,1.21,4.94,.09,label='Latch')
    for y in (-.24,.24):box('gold',2.19,y,.16,.15,.18,4.04,.05)
def feed(t):
    box('iron',0,0,.06,6.19,4.15,1.68,.41)
    box('signal',0,0,-.9,5.91,4.13,.49,.15)
    box('band',0,0,-1.43,6.09,4.16,.84,.24)
    if t==1:
        for y in (-1,1):
            wire('strap',[(-2.5,y,-1),(-2.7,y,-3.5),(-1.6,y,-4.86),(1.58,y,-4.86),(2.71,y,-3.5),(2.5,y,-1)],.64,8)
        box('shade',0,0,-4.89,3.61,3.29,1.48,.37)
    if t==2:
        profile('shade',[(-2.67,-1.31),(2.73,-1.31),(4.01,-8.73),(-1.46,-8.73)],3.76)
        box('band',1.38,0,-8.93,6.13,4.16,.99,.27)
        for j in range(3):
            box('iron',-1.18+j*1.64,0,-5.19,.68,4.14,5.79,.21,(10,0,0))
    if t==3:
        profile('shade',[(-2.95,-1.29),(2.95,-1.29),(2.13,-3.67),(-1.74,-3.64)],3.98)
        gill(-1.62,1.98,-2.56,4,1.08,1.18)
        box('strap',.26,0,-3.62,4.4,3.9,.61,.17)
    if t==4:
        box('matt',0,0,-3.58,5.84,7.16,4.12,.49)
        for s in (-1,1):
            box('shade',0,s*3.66,-2.41,5.82,3.11,8.48,.69)
            box('band',0,s*3.66,-6.61,6.52,3.56,.89,.26)
            for k in range(3):
                box('iron',1.72*(k-1),s*5.21,-2.33,.61,.47,5.96,.09)
            box('gold',0,s*4.98,-1.15,6.21,1.1,.83,.18)
    if t==5:
        # Drum axle points through the side plate. Radial ribs and a numbered
        # status window remain visible while the receiver is in battery.
        p=(.64,0,-6.23)
        tube('iron',p,6.26,8.92,1,24)
        for k in range(12):
            a=k*30
            box('strap',*polar(p,6.21,a,0,1),.74,8.66,1.29,.26,(-a,0,0))
        for s in (-1,1):
            q=add(p,(0,4.61*s,0))
            tube('shade',q,5.67,.79,1,18)
            arc('gold',q,5.87,5.34,1.23,18,1)
            for k in range(8):
                a=45*k
                box('band',*polar(q,4.01,a,.44*s,1),2.21,.53,.8,.18,(-a,0,0))
        bearing(.64,5.19,-6.23,2.83)
    if t==6:
        box('shade',0,0,-5.63,11.03,10.89,8.33,.85)
        for z in (-2.16,-9.41):
            box('band',0,0,z,11.23,11.28,1.23,.38)
        for x in (-3.67,-1.28,1.28,3.67):
            box('iron',x,0,-5.93,1.02,11.3,5.89,.4)
            rivet(x,5.61,-3.38,.49)
        box('gold',0,0,-6.29,11.19,11.69,.81,.31)
    if t==7:
        tube('matt',(0,0,-5),2.78,7.16,2,12)
        tube('signal',(0,0,-5),2.85,4.63,2,12)
        for z in (-2.66,-7.4,-8.66):tube('band',(0,0,z),3.08,.94,2,12)
        for k in range(6):
            p=polar((0,0,-5),2.96,60*k,0,2)
            tube('iron',p,.53,5.69,2,7)
        for s in (-1,1):wire('gold',[(s*2.26,0,-1.33),(s*4.48,0,-2.49),(s*4.76,0,-6.22),(s*2,0,-8.43)],.51,7)
    if t==8:
        p=(0,0,-6.14)
        tube('matt',p,5.16,7.76,0,16)
        tube('signal',p,5.21,5.19,0,16)
        for s in (-1,1):
            tube('band',(s*3.03,0,-6.14),5.48,1.01,0,16)
            tube('shade',(s*4.19,0,-6.14),4.87,1.36,0,12)
            tube('gold',(s*4.96,0,-6.14),3.32,.71,0,12)
            tube('signal',(s*5.36,0,-6.14),1.84,.42,0,10)
        for k in range(9):
            a=k*40
            box('shell',*polar(p,5.36,a),5.65,.84,1.52,.24,(0,0,-a))
def rear(t):
    box('iron',0,0,0,2.49,4.91,5.83,.61)
    box('signal',-1.48,0,0,.56,4.86,5.61,.16)
    box('band',-2.27,0,0,1.08,5.12,5.83,.39)
    if t==1:
        box('strap',-3.68,0,-.83,2.27,5.07,8.71,.63,(-5,0,0))
        for j in range(5):
            box('matt',-4.92+j*.12,0,-4.16+j*1.67,.61,4.68,.93,.29)
    if t==2:
        for side in (-1,1):
            wire('band',[(-2,side*1.53,1.5),(-12,side*1.53,1.4),(-14,side*1.41,-4.27),(-2,side*1.53,-1.2)],.58,7)
        box('strap',-13,0,-1.69,2.14,4.76,7.81,.58,(-17,0,0))
    if t==3:
        tube('gold',(-3.07,0,0),2.02,6.83,2,10)
        profile('shade',[(-4.13,1.67),(6.93,2.54),(9,.7),(8.34,-1.43),(-2.88,-2.11)],1.88,-3.58)
        for k in range(5):
            box('matt',1.3+k*1.34,-4.51,.12,.81,.23,1.94,.1,(-19,0,0))
            box('signal' if k==4 else 'band',1.3+k*1.34,-4.66,.12,.33,.12,1.18,.04,(-19,0,0))
    if t==4:
        for z in (-1.75,1.75):
            tube('iron',(-7.53,0,z),1.08,10.04,0,10)
            tube('band',(-7.03,0,z),1.27,6.3,0,10)
            tube('gold',(-10.85,0,z),1.28,1.18,0,10)
        box('shade',-12.23,0,-1.24,3.11,5.39,9.14,.61)
        box('strap',-14.19,0,-1.23,1.26,5.47,8.84,.36)
    if t==5:
        box('shade',-5.21,0,-.9,5.3,6.29,8.02,.76)
        for j in range(4):
            box('iron',-5.29,0,-4.48+j*2.29,5.48,6.76,1.11,.36)
        box('strap',-8.62,0,-.98,1.92,6.21,8.42,.63)
        bearing(-5.23,3.48,-.67,2.04)
    if t==6:
        profile('strap',[(-2,2.37),(-10.86,2.85),(-13.12,-4.61),(-11.41,-6.33),(-2,-1.64)],4.87)
        for j in range(5):
            x=-4.09-j*1.52
            box('iron',x,0,-.11-j*.28,.84,5.09,3.38+.57*j,.24,(-17,0,0))
        box('band',-12.38,0,-1.94,1.43,5.11,9.95,.37,(-12,0,0))
    if t==7:
        profile('shade',[(-2,2.71),(-9,2.72),(-10.4,-4.76),(-7.56,-6.49),(-2,-2.26)],5.17)
        box('light',-6.23,0,-.86,4.77,5.46,4.63,.49)
        for side in (-1,1):
            for w,h in ((3.28,1.05),(1.05,3.26)):
                box('signal',-6.22,2.77*side,-.77,w,.15,h)
        box('strap',-10.16,0,-2.03,1.56,5.26,9.21,.51,(-9,0,0))
    if t==8:
        for y in (-1.68,1.68):
            wire('shade',[(-1,y,1.26),(-13,y,2.23),(-15,y,-5.08),(-2,y,-2.38)],.95,8)
            wire('gold',[(-3,y,-2),(-11.74,y,1.71)],.49)
            wire('band',[(-3,y,1.74),(-11,y,-4.07)],.59)
        box('strap',-15,0,-1.59,2.81,5.87,9.75,.88,(-11,0,0))
        bearing(-7.81,2.29,-.98,1.89)
def emitter(t):
    # Left-side mount at y=0. The beam exits y=-2.31 z=0.
    x=LASERS[t-1]
    box('iron',.83,-.34,0,6.44,2.14,3.48,.59)
    box('shade',.35,-1.6,0,5.27,1.89,3.93,.4)
    box('band',.21,-2.72,0,4.58,1.54,3.67,.48)
    for k in range(3):
        box('matt',-1.28+k*1.11,-3.47,0,.72,.23,1.62,.1,(-28,0,0))
        box('signal',-1.28+k*1.11,-3.61,0,.26,.15,.92,.05,(-28,0,0))
    p=(0,-2.31,0)
    def disk(m,a,r,w,n=10):tube(m,add(p,(a,0,0)),r,w,0,n)
    def bezel(m,a,r,b,w):arc(m,add(p,(a,0,0)),r,b,w,14,0,lip=.06)
    r=(1.03,1.26,1.07,1.59,2.04,1.65,1.89,2.13)[t-1]
    disk('iron',x*.5,r*.78,x-.47)
    disk('signal',x-.15,r*.71,.29)
    bezel('gold',x-.41,r,r*.69,.78)
    if t==1:
        disk('shade',4.81,1.03,1.77)
        disk('signal',5.97,.89,.34)
    if t==2:
        box('shade',3.43,-3.12,-.12,6.48,3.07,3.81,.49)
        for u in (3.07,4.01,5.27):
            box('signal',u,-4.71,-.31,.57,.24,1.56,.09)
    if t==3:
        for z in (-1.11,1.11):
            tube('band',(3.63,-2.44,z),.64,3.64)
            tube('signal',(5.52,-2.44,z),.55,.31)
    if t==4:
        for j in range(4):
            disk('signal' if j%2 else 'band',2.86+j*1.03,1.47,.59)
        for j in range(5):
            v=polar(p,1.55,72*j)
            tube('iron',add(v,(4.71,0,0)),.29,4.31,0,6)
    if t==5:
        disk('shade',4.79,1.8,3.7)
        bezel('band',6.74,2.11,1.52,1.44)
        for j in range(6):
            tube('iron',polar(p,2.,60*j,5.57),.38,2.29,0,7)
    if t==6:
        for z in (-1.39,1.39):
            box('iron',4.61,-2.78,z,4.77,2.97,1.56,.39)
            box('signal',4.71,-4.27,z,3.29,.43,.61,.12)
        disk('band',6.83,1.56,1.94)
    if t==7:
        disk('signal',5.47,1.69,4.93)
        for j in range(6):
            v=polar(p,1.86,60*j)
            tube('band',add(v,(5.36,0,0)),.57,6.8,0,8)
            taper('gold',add(v,(8.41,0,0)),add(v,(10.97,0,0)),.48,.11,7)
    if t==8:
        disk('matt',4.93,1.72,5.06)
        for j in range(4):
            disk('band',3.27+1.21*j,2.14,.63,12)
            disk('signal',3.86+1.21*j,2.05,.52,12)
        for k in range(8):
            tube('signal',polar(p,1.84,k*45,8.58),.23,.21,0,7)
MAKERS=(port,sleeve,rest,feed,rear,emitter)
def assemble():
    for s,build in enumerate(MAKERS):
        for t in range(1,9):
            start(key(s,t))
            build(t)
    start('fit_ray')
    taper('signal',(0,0,0),(100,0,0),.065,.138,5)
    start('fit_dot')
    tube('signal',(0,0,0),.9,.31,0,12)
    arc('signal',(0,0,0),1.37,1.21,.24,12,0)
    start('fit_grip_sleeve')
    overmold()
def check(name,export):
    raw=''.join(serialized((PAL[0][m],a,b,c) for m,a,b,c in triangles(library[name]))).encode('ascii')
    rows=list(deserialize(raw.splitlines()))
    total=Counter()
    swatches=set()
    distance=1.e5
    vol=0.
    for m,a,b,c in rows:
        n=cross(sub(b,a),sub(c,a))
        assert dot(n,n)>1.e-11,(name,a,b,c)
        vol+=dot(n,a)
        total.update([(a,b),(b,c),(c,a)])
        swatches.add(m)
        distance=min(distance,*((p[1]**2+p[2]**2)**.5 for p in (a,b,c)))
    assert vol>0 and all(v==total[b,a] for (a,b),v in total.items()),name
    if name.startswith(('fit_muzzle','fit_barrel')):assert distance>=.94,(name,distance)
    assert PAL[0]['signal'] in swatches and len(swatches)<=10
    assert len(rows)<4800 and len(raw)<400000,(name,len(rows),len(raw))
    path=OUT/(name+'.tri')
    if export:path.write_bytes(raw)
    assert path.read_bytes()==raw,name
    return len(rows),len(swatches),len(raw)

if __name__=='__main__':
    assemble()
    if '--export' in sys.argv or '--check' in sys.argv:
        for s in range(len(STATIONS)):
            data=[check(key(s,t),'--export' in sys.argv) for t in range(1,9)]
            print(STATIONS[s],list(map(sum,zip(*data))))
        for k in ('fit_ray','fit_dot','fit_grip_sleeve'):print(k,check(k,'--export' in sys.argv))
