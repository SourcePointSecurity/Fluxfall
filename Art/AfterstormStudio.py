"""Afterstorm / four mechanically indexed weapons.
The common Fluxfall grip, pin, magazine envelope, solids and export format are
shared with Aurora. Each instrument and all moving parts use receiver space.
"""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
ART=next(a for a in [HERE]+[p/'Art' for p in HERE.parents] if (a/'AuroraForge.py').is_file())
sys.path[:0]=[str(HERE),str(ART)]
import AuroraForge as g
from AuroraForge import *
HERE=Path(__file__).resolve().parent
from collections import defaultdict
OUT=HERE.parent/'Content/Models'
NAMES='mainspring turnstile crosstie palisade'.split()
CAST='persimmon bluequeens railgreen saltwhite'.split()
LIGHT='dynamo horizon railway thunder'.split()
PALETTE.update({k:tuple(bytes.fromhex(v)) for k,v in dict(
    persimmon='da4d28',bluequeens='27386e',railgreen='1a7168',saltwhite='e8e4d1',
    dynamo='a4ff46',horizon='ffa453',railway='67eaff',thunder='f684ff',
    marigold='f6b03d',pearl='eee4ca',cobalt='3952bf',glass='234250',
    bronze='a46142',nickel='a7b6be',mirror='d7e0e1',oxide='513430',
    carbon='27303f').items()})
MARK='pearl marigold pearl cobalt'.split()
B=(53.8,35.6,90.6,68.2)
REAR=(-14.6,-10.,-22.2,-17.4)
AIM=(44,29,72,42)
ZLIGHT=(2.85,3.24,2.75,2.5)
SLOTS='frame mag action rotor pawl_l pawl_r trigger cam iron'.split()
def part(i,key):
    begin(NAMES[i],key)
def resume_part(i,key):
    g.active=library[NAMES[i]+'_'+key]
def grip(i):
    # Shared handle and badge standoffs, amber-gold brass drive.
    with_bind(i,armor)
    resume_part(i,'frame')
    # Leave the chamber physically open along its full stroke.
    if i==1:g.active[:]=[q for q in g.active if q[0] not in ('Bed','Ramp')]
    # One common side yoke. All four receivers carry the same 22 operator pins.
    part(i,'trigger')
    extrusion('steel',[(1.84,.86),(3.04,.86),(2.45,-2.14),(1.71,-2.24),(1.93,-1.09)],0,.85,label='Finger lever')
    beam('Pull shoe','steel',(2.08,0,-2.11),(3.12,0,-3.51),.366,.288,9)
    tube('black',(3.07,.125,-3.32),.475,1.25,1,12,'Break roller')
    for s in sides:
        tube('steel',(3.07,.125+s*.64,-3.32),.27,.09,1,8)
        box('black',2.325,.455*s,-1.18,.26,.065,1.14,rot=(-6,0,0),label='Relief')
        tube('brass',(2.49,.45*s,.47),.29,.21,1,8)
def with_bind(i,fn):
    # Isolate shared fixtures. No mutation remains on return.
    old=g.RIGS,g.COAT,g.LAMP
    try:
        g.RIGS,g.COAT,g.LAMP=[NAMES[i]]*6,[CAST[i]]*6,[LIGHT[i]]*6
        fn(5 if i==1 else 0)
    finally:g.RIGS,g.COAT,g.LAMP=old
def reservoir(i):
    with_bind(i,stockmag)
    resume_part(i,'mag')
    if i==1:
        for s in sides:
            box('brass',-4.42,2.359*s,-13.88,6.12,.17,.18)
            for j in range(6):
                tube('brass',(-6.79+.91*j,2.445*s,-14.7),.206,.1,1,9)
        return
    m,c,band=CAST[i],LIGHT[i],MARK[i]
    for s in sides:
        for j in range(4):
            xx=9.55+j*.314;zz=-6.58-2.39*j
            if i==0:
                box(m,xx,s*2.235,zz,1.21,.23,1.56,.069,rot=(8,0,0),label='Tape')
                box('steel',xx,s*2.371,zz,.3,.075,.84,rot=(8,0,0))
            elif i==2:
                box('brass',xx,s*2.235,zz,.32,.21,1.93,.069,rot=(8,0,0),label='Spring')
                box(band,xx-.54,s*2.218,zz,.12,.11,1.08,rot=(8,0,0))
            else:
                box(band,xx,s*2.258,zz,.98,.18,1.71,.059,rot=(25,0,0),label='Chamber')
        if i==3:
            for j in (range(3) if s>0 else ()):
                tube(band,(13.4,1.25*(j-1),-17.28),.46,1.01,2,8)
        else:bolt((13.15,s*2.32,-17.02),mul(Y,s),.31)
def yoke(i):
    # Shallow bridge and sunk channel under the action. Casing escape on +Y.
    m,c,b=CAST[i],LIGHT[i],MARK[i]
    if i!=1:
        box('black',12.46,0,2.48,11.54,4.51,4.64,.37,label='Port liner')
        for s in sides:
            box('steel',12.26,s*2.54,.965,11.28,.63,.31,rot=(0,0,0),label='Runner')
            box('steel',12.26,s*2.53,4.59,11.28,.76,.31,label='Runner')
    else:
        station('gun',[(6.35,0,1,5.9,6,.66),(7.33,0,1,6.5,6.9,.75),(7.94,0,1,6.02,6.72,.46)],'Cylinder breech')
        box('gun',12.33,0,4.75,13.44,3.53,1.25,.33,label='Sight bridge')
        box('gun',12.09,0,-2.32,11.58,1.94,.97,.3,label='Cylinder strap')
        tube('black',(12.,0,.78),.47,10.9)
        for s in sides:
            line('brass',(7.78,1.35*s,4.12),(17,1.35*s,4.12),.154)
            slant('black',8.85,1.802*s,4.66,9,.79,.54,.37)
    for s in sides:
        box('black',12.07,s*2.834,6,8.33,.08,1.11,label='Side insert')
        for j in range(8):
            box('steel',8.6+.79*j,2.907*s,6.07,.29,.127,.74,rot=(21,0,0),label='Grill')
        box(b,15.32,2.902*s,6.11,1.43,.115,.52)
        box(c,15.91,2.968*s,6.11,.19,.063,.35)
    if i!=1:
        for s in sides:
            wing('Well',m,[(6.99,.51),(17.55,.51),(16.31,-2.81),(7.09,-3.3)],2.66,s)
            bolt((14.97,2.98*s,-1.64),mul(Y,s),.36)
            slant(b,8.14,3.02*s,-1.86,4,1.04,1.45,.61,21)
        box('gun',15.54,0,-1.38,3.32,5.17,2.65,.37,label='Rake')
def drive(i):
    # Breech bolt, separated from the hand, encoder and side mounts.
    m,c,b=CAST[i],LIGHT[i],MARK[i]
    part(i,'action')
    if i==1:
        station('steel',[(22.2,0,2.35,4.5,3.07,.53),(23.25,0,2.5,4.99,3.71,.53),(28.69,0,2.5,4.89,3.55,.57)],'Compensator')
        for s in sides:
            box('black',25.32,2.56*s,2.58,5.98,.46,2.43,.15,label='Link')
            slant(c,23.82,2.804*s,2.58,5,.76,1.44,.49,19)
            box('steel',26.37,s*2.91,1.36,4.49,.37,.23)
    else:
        for s in sides:
            lo=[11.38,0,13.44,12.29][i];hi=17.24
            d=hi-lo
            box('steel',(lo+hi)/2,2.63*s,2.77,d,.71,3.21,.18,label='Action slide')
            # Bright witness flashes as the breech travels back.
            box('brass',(lo+hi)/2,2.969*s,2.69,d-.45,.27,2.32,.095,label='Latch')
            box('black',(lo+hi)/2,3.135*s,2.64,d-.75,.18,1.66,.06,label='Guide')
            slant(c,lo+1.17,s*3.254,2.68,3,(d-2.34)*.5,1.22,.37)
            for x in (lo+.45,hi-.45):
                tube('gun',(x,s*3.04,3.77),.21,.18,1,8)
def butt(i):
    m,c,b=CAST[i],LIGHT[i],MARK[i];x=REAR[i];z=ZLIGHT[i]
    w=(6.81,5.62,6.24,7.88)[i]
    h=(6.31,6.41,6.34,7.21)[i]
    station('black',[(x+.07,0,z,w-.29,h-.41,.89),(x+.45,0,z,w,h,.91),(-7.77,0,2.75,5.68,5.2,.83),(-3,0,2.71,4.89,5.1,.66)],'Buttstock')
    # Cheekbone fitted parallel to the upper rail. Negative space below.
    top=[6.56,6.73,6.52,6.69][i]
    station(m,[(x+.29,0,top-1.04,w-.32,1.95,.48),(x+1.28,0,top-.83,w-.17,1.66,.34),
        (-5.89,0,top-.74,5.84,1.45,.36),(-1,0,top-.74,5.69,1.45,.37),(2.92,0,top-.82,5.54,1.54,.41)],'Cheekbone')
    # Etched horizon stripe and a short slotted rail with exposed screws.
    for s in sides:
        box('black',-.73,s*2.69,top-1.42,6.57,.55,1.31,.16,label='Tape stock')
        slant('steel',-2.94,s*3.016,top-1.36,6,.68,.89,.25,-22)
        box(b,-1.05,s*2.34,top+.028,5.74,.39,.11)
        box(b,x+.43,s*(w*.5-.93),top-.91,.62,.55,1.67,.11)
    for j in range(4 if i!=1 else 2):
        d=-2.49-j*1.46
        panel('Scallop','gun',(d,0,top+.04),X,Y,1.134,3.89,.26,.31)
        for s in sides:
            box('steel',d,s*1.789,top+.186,.468,.31,.079)
    if i==1:return
    # Bolted skeleton butt. No surface connects straight through the magwell.
    low=[-4.73,0,-5.14,-3.66][i]
    station('gun',[(x+.27,0,low+.93,w-.23,2.01,.43),(x+1.62,0,low+1.06,w-.39,2.42,.62),(-8.66,0,-.72,4.43,1.67,.51)],'Brace')
    for s in sides:
        panel('Isolator',m,(x+1,s*(w/2-.42),-.79),Z,mul(X,s),7.51,1.81,.76,.44,.91)
        if i==0:
            # Small bird's-foot vents and replaceable runner shoes.
            wing('Attenuator',m,[(x+.55,-.32),(-8.53,.59),(-9.71,3.81),(x+.48,3.81)],w*.5-.31,s,.59)
            for j in range(4):louver(x+1.21+j*.88,w*.5+.32,1.73,s,'black',1.82)
        if i==2:
            wing('Pad',m,[(x+.81,1.52),(-9.42,1.52),(-10.65,4.98),(x+.47,4.98)],w*.5-.27,s,.49)
            slant('brass',x+2.33,(w*.5+.26)*s,3.24,8,1.04,1.49,.25,22)
            wire('brass',[(x+.96,2.92*s,-3.47),(-11.18,2.71*s,-.05),(-9.21,2.34*s,.39)],.166)
            bolt((x+1.24,s*(w*.5+.12),3.72),mul(Y,s))
        if i==3:
            wing('Ceramic ear',m,[(x+.84,3.17),(-10.17,1.12),(-9.46,-.24),(x+2.59,-1.67)],w*.5-.44,s,.64)
            slant(b,x+2.85,(w*.5+.211)*s,.38,4,1.03,1.87,.73,41)
        bolt((x+1,s*(w*.5),-2.45),mul(Y,s),.37)
    # Air gills on the butt facing the pilot.
    for j in range(4):
        box('black',x+.06,0,low+.4+.384*j,4.03 if j==0 else .73,4.22,.21,label='Pad groove')
        if j<3:box('steel',x-.34,0,low+.4+.384*j,.18,3.87,.085)
def rails(i):
    m,c,b=CAST[i],LIGHT[i],MARK[i]
    station('gun',[(17.74,0,2.56,6.58,5.57,.93),(24.94,0,2.49,6.14,6.35,1.09),(27.34,0,2.38,4.86,5.64,.85),(42.,0,2.34,4.89,5.58,.68)],'Lower')
    saddle(42.93 if i!=2 else 45.1)
    box('black',35.42,0,-.74,11.28,4.84,1.98,.41,label='Welt')
    for s in sides:
        # An invariant centerline lets the paired glove remain closed under full recoil.
        panel('Support pad','black' if i!=3 else 'gun',(34.42,2.381*s,1.43),X,Z,14.97,4.15,.42,.72,.95)
        for j in range(7):
            xx=29.44+1.62*j
            box(m if j%4 else b,xx,s*2.602,1.64,.794,.22,3.02,.069,rot=(-19-(i*7),0,0),label='Wrapped grip')
            box('black',xx+.08,s*2.736,1.34,.37,.081,2.17,rot=(-19-(i*7),0,0),label='Wrapped grip')
        box(m,34.26,s*2.29,4.18,14.22,.61,1.51,.21,label='Grip bar')
        for j in range(6):box('gun',30.21+1.68*j,s*2.618,4.21,1.31,.11,.69)
        for xx in (28.46,40.13):bolt((xx,s*2.61,4.22),mul(Y,s),.37)
    # Color-coded hand stop placed behind the cradle.
    box('black',26.52,0,-1.26,2.57,5.83,3.07,.49,label='Hand stop')
    box(m,26.62,0,-1.91,1.87,6.25,1.66,.38,label='Stop shoe')
    for s in sides:box(b,26.49,s*3.12,-1.81,.61,.24,.69)
def sight(i):
    part(i,'iron')
    m,c,b=CAST[i],LIGHT[i],MARK[i]
    x=(-3.66,-2.6,-5.45,-1.49)[i];f=AIM[i]
    shoe(x,4.47,7.02)
    for s in sides:
        if i==0:
            # Bastion ears with asymmetric height break.
            panel('Ear','steel',(x,s*1.73,9.32),(.78,0,1),(-.84,0,.61),3.98,.84,1.36,.26)
            box('black',x+.61,s*1.81,10.28,1.15,1.48,1.56,.24,label='Horn')
            box(c,x-.023,s*1.81,10.33,.16,.63,.87,.053,label='Fiber')
        if i==1:
            # U-notch, asymmetric inner and outer milestones.
            box('black',x,s*1.59,9.,1.81,1.81,3.51,.27,label='Shoe')
            box('brass',x,s*1.61,10.46,2.22,1.78,1.09,.21,label='Winglet')
            tube(c,(x-1.134,1.52*s,10.42),.34,.22,0,14)
        if i==2:
            box('gun',x,s*1.79,8.39,1.74,.67,2.58,.18,(0,0,-s*15),'Tang')
        if i==3:
            beam('Leaf','black',(x,s*1.97,7.57),(x,s*2.27,11.39),.91,.55,7)
            tube(c,(x-.63,2.17*s,10.27),.34,.31,0,10)
            beam('Brace',b,(x,s*2.2,10.29),(x+3.8,s*2.21,6.75),.36,.68,6)
    if i==2:
        arc('gun',(x,0,11),2.63,1.47,1.88,24,lip=.27)
        arc('brass',(x-1.01,0,11),2.09,1.59,.44,24,lip=.1)
        for a in range(0,360,30):
            delta=6 if a%90 else 9
            arc(c if a%90==0 else 'black',(x-1.268,0,11),1.99,1.67,.11,3,a=a-delta,b=a+delta)
    else:
        box('black',x,0,8.27,2.09,3.89,1.51,.39)
        for j in range(-2,3):
            tube('steel',(x-1.064,.64*j,8.33),.131,.13,0,8)
    # Front post seats on a fixed bridge upstream from all moving tips.
    box('gun',f,0,6.24,2.86,3.16,2.13,.33,label='Post')
    box('brass',f,0,7.39,1.89,2.94,.41,.12)
    box('black',f,0,8.92,1.02,.63,2.61,.17)
    box(c,f-.5,0,10.06,.24,.38,.55,.06)
    for s in sides:
        beam('Guard','gun',(f,1.03*s,7.37),(f,s*1.82,10.03),.39,.23,6)
def instrument(i,r):
    # Depth-engraved bezel. The center remains open for dynamic state.
    m,c,b=CAST[i],LIGHT[i],MARK[i];x,z=REAR[i],ZLIGHT[i]
    tube('black',(x+.16,0,z),r+.14,.94,0,24)
    arc(m,(x,0,z),r+.34,r-.11,.71,24,lip=.17)
    arc('brass',(x-.44,0,z),r+.11,r-.22,.46,24,lip=.09)
    tube('black',(x-.39,0,z),r-.193,.24,0,24)
    for j in range(12):
        a=15+j*30
        p=polar((x-.722,0,z),r-.056,a)
        box(c if j%3==2 else b,*p,.123,.193,.28 if j%3==2 else .154,rot=(0,0,-a),label='Tape')
def chamber(i,xx,r,yy=0,rr=.67):
    m,c,b=CAST[i],LIGHT[i],MARK[i]
    p=(xx,yy,2.5)
    arc('black',p,r,rr,5.06,20)
    arc('steel',add(p,(2.14,0,0)),r+.05,rr+.09,.79,20,lip=.19)
    arc(m,add(p,(-.32,0,0)),r+.23,r-.17,3.52,20,lip=.26)
    arc(c,add(p,(1.34,0,0)),r+.25,r+.06,.28,20)
    for j in range(6):
        a=j*60
        arc('black',add(p,(-.72,0,0)),r+.28,r+.14,1.69,3,0,a-11,a+11)
def mainspring():
    i=0;m,c,b=CAST[i],LIGHT[i],MARK[i];x,z=REAR[i],ZLIGHT[i]
    rails(i)
    # Exposed left rack and pinion in a dark recess, exhaust slots on the right.
    xx=18.42
    tube('black',(xx,-3.26,2.5),2.267,.53,1,20)
    arc('gun',(xx,-3.49,2.5),2.15,1.87,.43,20,axis=1,lip=.09)
    beam('Crosspiece','brass',(xx,-4.31,2.5),(xx,-2.65,2.5),.48,.48,12)
    for sign in sides:
        height=2.5+2.71*sign
        box('black',18.34,-3.41,height,16.21,1.15,.58,.17,label='Dovetail')
        tube('steel',(18.34,-4.03,height),.18,16.84,0,8)
    for basis in (10.28,26.27):
        panel('Rivet',m,(basis,-3.88,2.5),Z,X,6.45,1.16,1.61,.34)
        for h in (.11,4.91):bolt((basis,-4.681,h),mul(Y,-1),.42)
    wing('Shroud',m,[(17.97,4.64),(23.52,5.49),(27.19,3.81),(24.25,-.21),(19.42,-.21)],3.11,1,.32)
    slant('gun',19.87,3.44,2.68,6,.94,2.66,.49,-17)
    box('black',21.68,3.441,.78,5.48,.23,.77)
    box(c,21.68,3.58,.78,4.77,.13,.36)
    for j in range(4):
        box(m,20+j*1.7,0,5.77,1.19,4.35,.74,.22,label='Cooling fins')
    station('gun',[(41.48,0,2.45,4.74,5.27,.71),(43.41,0,2.53,5.8,6.71,.98),(45.55,0,2.51,5.84,6.55,.65),(46.22,0,2.5,5.26,5.93,.66)])
    tube('gun',(47.67,0,2.5),1.84,4.77,0,16)
    for j in range(3):
        arc('steel' if j else c,(46.49+j*.78,0,2.5),2.63,1.69,.53,16,lip=.11)
    for s in sides:
        slot(44.14,2.926,2.55,s,1.41,'steel')
        box(c,43.61,s*2.858,4.64,1.09,.16,.55)
    chamber(i,B[i]-2.535,1.98)
    # Torquemeter with translucent-looking enamel and a sprung needle.
    instrument(i,2.31)
    for j in range(15):
        a=211-j*17.13
        box(c if j>=12 else 'steel',*polar((x-.542,0,z),1.784,a),.089,.39 if j%2==0 else .22,.111,rot=(0,0,-a),label='Redline')
    number(b,x-.52,0,z-.92,'53',.36)
    part(i,'rotor')
    p=(xx,-3.979,2.5)
    tube('gun',p,1.581,.57,1,22)
    arc('brass',(xx,-4.128,2.5),1.589,1.06,.39,24,1,lip=.075)
    for j in range(14):
        a=360*j/14
        dpad('Pinion tooth','brass',polar(p,1.676,a,axis=1),(-sin(radians(a)),0,cos(radians(a))), (cos(radians(a)),0,sin(radians(a))),.25,.53,.323,0)
    for j in range(7):
        a=360*(j+.25)/7
        arc(c if j==0 else 'black',(xx,-4.36,2.5),1.539,1.241,.108,4,1,a-11,a+11)
        tube('steel',polar(p,.86,a,-.325,1),.14,.084,1,8)
    slot(xx,4.36,2.5,-1,.57,'steel')
    for sign,k in zip(sides,('pawl_l','pawl_r')):
        part(i,k)
        h=2.5+2.184*sign
        box('gun',xx,-3.936,h,11.95,.54,.53,.12,label='Rack')
        for j in range(-6,7):
            box('steel',xx+j*.781,-3.974,h-sign*.37,.264,.52,.23,label='Tooth')
        box(m,xx-2*sign,-4.437,h,7.81,.41,.87,.132,label='Flyweight')
        box(b,xx-2*sign,-4.639,h,6.16,.11,.416)
        slant(c,xx-2.3*sign, -4.709,h,3,.65,.56,.29,-25*sign)
    part(i,'cam')
    # Zero begins at 211Ã‚Â° (camera sees +Y on screen right).
    p=(x-.67,0,z)
    beam('Needle','brass',polar(p,.39,31),polar(p,1.867,211),.219,.051,7)
    beam('Tritium',c,polar(p,.76,211,-.129),polar(p,1.8,211,-.079),.104,.054,6)
    tube('steel',p,.43,.37,0,10)
    tube('black',add(p,(-.21,0,0)),.22,.11,0,7)
def turnstile():
    i=1;m,c,b=CAST[i],LIGHT[i],MARK[i];x,z=REAR[i],ZLIGHT[i]
    station(m,[(16.75,0,1.67,5.21,6.49,.87),(18.29,0,1.74,6.92,8.1,1.18),(20.48,0,1.76,6.08,7.64,.84),(22.1,0,1.69,5.37,7.35,.68)],'Forcing cone')
    for s in sides:
        panel('Escutcheon','gun',(19.54,s*3.19,1.82),X,Z,3.36,5.47,.71,.62)
        slot(19.16,3.61,2.39,s,1.11)
        box(c,19.21,s*3.58,.58,1.39,.156,.35)
        box('steel',25.8,s*1.43,-.31,8.6,.6,.65,.14,label='Shuttle rail')
        box('brass',24.79,s*1.88,-.31,6.59,.39,.4,.1,label='Shuttle runner')
        slot(29.67,2.509,1.16,s,.669)
        slant(m,30.04,2.503*s,3.2,3,.44,1.83,.211,-24)
    station('gun',[(18.83,0,-1.43,5.24,1.36,.51),(27.39,0,-1.23,4.82,1.91,.55),(31.2,0,-.19,3.44,1.38,.46)],'Bore weight')
    station(m,[(28.89,0,2.52,4.68,5.66,.85),(30.88,0,2.3,4.97,6.08,.69),(31.46,0,2.44,4.13,5.13,.62)])
    tube('gun',(25.62,0,2.5),1.51,9.94,0,16)
    for j in range(3):arc('brass',(21.64-j*.54,0,2.5),1.79,1.41,.47,16,lip=.08)
    chamber(i,B[i]-2.535,2.12,rr=.97)
    # Locking hammer swings in an open yoke on the lower rear edge.
    for s in sides:
        wing('Hammer cheeks',m,[(x+.33,1.74),(x+.66,3.86),(-6.93,3.1),(-6.68,.19),(x+.62,-1.15)],2.68,s,.42)
        bolt((x+1.43,s*3.103,1.02),mul(Y,s),.47)
        box('brass',x+.02,s*1.13,.54,.64,.67,3.22,.18,label='Hammer seat')
    instrument(i,2.16)
    for j in range(6):
        a=90+j*60
        tube('gun',polar((x-.51,0,z),1.343,a),.56,.19,0,10)
        tube('marigold',polar((x-.615,0,z),1.343,a),.38,.096,0,8)
    part(i,'rotor')
    # Six independent chamber liners. The upper port indexes to Z2.50.
    p=(12.36,0,.78)
    tube('gun',p,1.445,8.28,0,18)
    for j in range(6):
        a=90+60*j
        q=polar(p,1.72,a)
        tube('steel',q,.927,8.41,0,14)
        arc(m,add(q,(-.31,0,0)),1.041,.797,6.61,14,lip=.18)
        for d in (-3.21,3.1):arc('brass',add(q,(d,0,0)),1.049,.82,.46,14,lip=.098)
        box(c if j==0 else 'black',*polar(p,2.737,a,-.43),4.39,.137,.44,rot=(0,0,-a),label='Load light')
        tube('black',add(q,(4.16,0,0)),.55,.13,0,10)
        tube('brass',add(q,(-4.173,0,0)),.69,.132,0,10)
        for k in range(3): box(b,*polar(p,2.758,a,1.61+.43*k),.198,.143,.59,rot=(0,0,-a),label='Load chevron')
    for d in (-3.86,3.81):arc('brass',add(p,(d,0,0)),2.53,2.21,.387,21,lip=.05)
    part(i,'pawl_l')
    # A floating index ring duplicates the cylinder angle where the player can read it.
    p=(x-.78,0,z)
    arc('steel',p,1.93,1.742,.214,24)
    arc(c,p,1.93,.851,.296,8,a=65,b=115)
    box(c,x-.783,0,z+.71,.31,.38,1.21,.06)
    tube('brass',p,.646,.48,0,14)
    tube('black',add(p,(-.256,0,0)),.366,.156,0,6)
    part(i,'pawl_r')
    extrusion('gun',[(x-.15,-.89),(x-.23,.29),(x-1.32,.54),(x-2.45,1.77),(x-2.55,1.19),(x-1.1,-.915)],0,1.177,label='Hammer')
    box(m,x-2.32,0,1.55,1.22,2.19,.57,.146,rot=(-26,0,0),label='Spur')
    for j in range(4):
        box('brass',x-2.677+j*.231,0,2.032-j*.113,.133,1.96,.179,rot=(-26,0,0))
    part(i,'cam')
    p=(26,0,-2.38)
    box(m,*p,7.29,3.97,.86,.24,label='Indexing weight')
    for s in sides:
        box('brass',26,1.89*s,-2.43,5.17,.33,.427)
        slant('black',24.91,s*2.096,-2.43,5,.47,.54,.32)
def crosstie():
    i=2;m,c,b=CAST[i],LIGHT[i],MARK[i];x,z=REAR[i],ZLIGHT[i]
    rails(i)
    # Long rail with brass powder elevators and a shutter on each side.
    for s in sides:
        wing('Runner',m,[(17.92,.03),(19.42,5.49),(23.42,5.54),(26.61,3.62),(24.52,-.11)],3.15,s,.38)
        box('brass',21.62,s*3.56,2.74,6.04,.142,1.36)
        box('black',21.63,s*3.67,2.74,5.57,.14,1.05)
        scale('steel',19.39,s*3.764,2.43,9,.57,1,.193)
        tube('brass',(21.1,s*3.391,1.68),.257,6.54)
        for j in range(6):
            box('black',18.91+j*.993,s*3.587,4.46,.74,.147,.72)
            box(c if j>3 else b,18.91+j*.993,s*3.681,4.46,.21,.11,.53)
    box(m,21.65,0,5.38,7.23,5.59,1.35,.29,label='Rail block')
    for j in range(8):
        xj=18.5+.9*j
        box('gun',xj,0,6.19,.62,4.12,.69,.11,label='Rail tie')
    # Telescopic spring rails on split dampers. First-person sightline above.
    tube('gun',(62.49,0,2.5),1.48,43.26,0,18)
    for xx in [43.13,70.78,76.25]:
        box(m,xx,0,2.34,2.71,6.14,6.21,.69,label='Strut')
        for s in sides:
            slot(xx,3.1,2.43,s,.97,'steel')
            line('brass',(xx+.68,2.38*s,4.66),(xx-.72,2.38*s,4.66),.15)
    for s in sides:
        tube('steel',(57.03,s*2.58,2.47),.44,28.11,0,10)
        for k in range(5):
            xx=45.12+1.16*k
            tube('black',(xx,2.58*s,2.47),.724,1.08,0,9)
            tube('brass',(xx+.43,2.58*s,2.47),.776,.21,0,9)
        box('gun',60.53,s*1.31,.54,24.12,.64,.48,label='Wire channel')
    for j in range(8):
        tube('gun',(46.54+j*2.91,0,2.5),1.83,.58,0,12)
    tube('gun',(81.113,0,2.5),1.846,9.896,0,18)
    for j in range(9):
        q=(78.33+j*.991,0,2.5)
        arc(c if j in (0,8) else m,q,2.28,1.69,.684,14,lip=.09)
    chamber(i,B[i]-2.536,2.38,rr=.73)
    instrument(i,2.44)
    for j in range(12):
        a=j*30
        box('brass',*polar((x-.56,0,z),1.77,a),.165,.51,.1,rot=(0,0,-a),label='Stop')
    # sight through a physical illuminated dustglass with a retainer and notches
    tube('glass',(x-.544,0,z),1.36,.215,0,22)
    number(b,x-.691,0,z,'55',.51)
    part(i,'rotor')
    arc('brass',(x-.888,0,z),2.097,1.39,.28,30)
    for j in range(3):
        a=120*j+6
        arc('black',(x-1.033,0,z),2.027,1.451,.062,9,0,a,a+103)
        arc(c,(x-1.079,0,z),1.916,1.539,.088,8,0,a+15,a+91)
        box('steel',*polar((x-1.072,0,z),1.77,a+104),.217,.52,.13,rot=(0,0,-a-104))
    for s,k in zip(sides,('pawl_l','pawl_r')):
        part(i,k)
        tube(m,(62.64,s*2.58,2.47),.792,13.03,0,10)
        for j in range(5):
            tube('brass',(57.17+j*.86,2.58*s,2.47),.839,.46,0,10)
        box('steel',63.47,s*2.579,3.65,9.44,.92,1.44,.21,label='Inductor')
        box(c,63.51,s*2.582,4.43,8.8,.49,.26)
        box('gun',68.17,s*2.58,2.65,1.88,2.11,3.18,.32)
        box('brass',67.69,s*2.57,4.23,.46,1.89,.27)
    part(i,'cam')
    # Counterbalance faces the shooter and visibly torques when the rifle cycles.
    p=(20.32,-3.51,.07)
    tube('black',p,.71,.75,1,13)
    beam('Hinge','brass',p,(16.12,-4.71,-1.23),.351,.46,11)
    tube('gun',(16.11,-4.73,-1.25),.667,1.71,1,11)
    tube(c,(16.11,-5.61,-1.25),.47,.27,1,11)
    bolt((20.32,-3.96,.07),mul(Y,-1),.386)
def palisade():
    i=3;m,c,b=CAST[i],LIGHT[i],MARK[i];x,z=REAR[i],ZLIGHT[i]
    rails(i)
    # Ceramic cheeks and independent choke. Barrels rotate around the axis.
    for s in sides:
        wing('Folded plate',m,[(17.44,.18),(17.61,4.85),(21.14,6.57),(26.32,4.55),(24.13,-1.19)],3.17,s,.64)
        wing('Arrow',b,[(18.4,.58),(20.62,5.68),(22.13,5.07),(19.98,.03)],3.869,s,.13)
        slot(23.1,3.841,2.41,s,1.34)
        slant('gun',22.32,3.845*s,4.75,3,.66,.77)
        box('black',26.24,s*2.82,3.01,1.43,1.19,3.02,.31)
        tube(c,(26.24,s*3.45,2.95),.38,.16,1,11)
    box('black',21.87,0,5.66,6.77,6.05,1.78,.48)
    box(b,21.86,0,6.58,5.01,5.06,.38,.167)
    for j in range(4):
        box(m,20.+1.17*j,0,6.79,.75,4.44,.32,.112)
    station('gun',[(41.11,0,2.11,5.08,5.73,.78),(44.08,0,2.35,8.91,8.37,1.68),(45.74,0,2.5,9.68,9.55,1.49)],'Thrust bearing')
    tube('gun',(46.37,0,2.5),3.2,1.44,0,24)
    arc(b,(45.62,0,2.5),4.88,3.75,1.34,24,lip=.26)
    for s in sides:slot(44.43,4.704,2.39,s,1.37,'brass')
    instrument(i,2.813)
    for j in range(4):
        a=j*90
        box(c,*polar((x-.79,0,z),2.74,a),.322,.39,.31,rot=(0,0,-a),label='Cardinal')
        for k in range(1,5):
            q=a+18*k
            box('steel',*polar((x-.577,0,z),2.29,q),.17,.34,.12,rot=(0,0,-q))
    part(i,'rotor')
    for s in (-1,0,1):
        off=s*3.117
        tube('gun',(55.69,off,2.5),1.42,17.22,0,14)
        chamber(i,B[i]-2.535,1.263,off,.91)
        for j in range(6):
            tube('steel',(50.14+j*.91,off,2.5),1.517,.53,0,10)
        for j in range(-1,2):
            yy=s*3.39
            box(m,58.74,yy,2.5+j*1.28,6.43,2.47,.86,.22,label='Sleeve')
            if j:box(b,58.33,yy,2.5+j*1.728,3.47,2.34,.121)
    box('black',48.17,0,2.5,2.11,9.18,3.51,.48,label='Rotating block')
    box('gun',62.23,0,2.5,1.16,9.43,3.38,.22,label='Bore tie')
    for s in sides:
        box('steel',48.11,4.59*s,2.5,1.65,.39,2.27,.151,label='Leaf')
        box(c,48.09,4.81*s,2.5,.68,.17,1.51)
    # Receiver witness shows actual firing axis during transition.
    part(i,'cam')
    box('brass',x-.834,0,z,.571,4.56,1.541,.188,label='Witness')
    for s in (-1,0,1):
        tube('gun',(x-1.138,1.403*s,z),.648,.411,0,14)
        tube(c,(x-1.343,1.403*s,z),.476,.175,0,12)
    for s,k in zip(sides,('pawl_l','pawl_r')):
        part(i,k)
        p=(x+1.58,3.78*s,3.14)
        tube('black',p,.58,.91,1,12)
        beam('Hinge','brass',p,(-13.62,4.211*s,4.66),.37,.27,8)
        wing('Vent',b,[(-14.01,3.07),(-13.62,5.33),(-10.74,5.54),(-10.47,3.39)],4.14,s,.352)
        slant(c,-13.11,4.506*s,4.21,4,.706,1.3,.361,-19)
        slot(x+1.58,4.29,3.14,s,.41,'brass')
def shellwork(i):
    """Four different instrument housings behind the carrier.
    Each vent has an inset land, not just a dark rectangle on the casting.
    Ripple-free at print scale: bright inlays sit 0.02 cm proud or more.
    """
    resume_part(i,'frame')
    m,c,b=CAST[i],LIGHT[i],MARK[i];x,z=REAR[i],ZLIGHT[i]
    plate='gun'
    def slit(px,py,pz,w,d,angle=0,clr='steel'):
        box(clr,px,py,pz,w,d,.081,rot=(0,angle,0),label='Enamel key')
    def cut(p,q,r=.035,clr='brass'):
        beam('Foil engraving',clr,p,q,r,r,5)
    def capscrew(p,d=.18):
        tube('black',p,d+.057,.15,0,9)
        tube('steel',add(p,(-.078,0,0)),d,.068,0,9)
        box('black',*add(p,(-.119,0,0)),.049,d*1.34,d*.37,rot=(0,0,33),label='Keyseat')
    if i==0:
        # Recessed tail air brake and two forward-facing white enamel darts.
        # The paired scoops of the vent follow the torquemeter redline.
        for s in sides:
            wing('Escapement',plate,[(x-.39,3.34),(x+.34,4.71),(x+3.28,5.51),(x+5.23,4.71),(x+4.26,4.03),(x+.77,3.18)],3.08,s,.52)
            wing('Intake',m,[(x+.07,3.62),(x+.69,4.54),(x+3.71,5.18),(x+4.56,4.76),(x+4.04,4.47),(x+.67,3.64)],3.61,s,.173)
            for j in range(3):
                box('black',x+1.53+.81*j,s*3.791,4.31+.184*j,.45,.066,.58,rot=(32,0,0),label='Intake port')
            tube('gun',(x-.14,s*2.641,z+1.71),.462,1.23,0,9)
            capscrew((x-.79,s*2.641,z+1.71),.25)
            panel('Brake bumper',m,(x+.108,2.97*s,-1.86),Z,Y,4.74,1.066,.91,.21)
            for j in range(6):
                box('black',x-.365,s*2.968,-3.46+j*.614,.193,.78,.247,rot=(0,0,s*18),label='Bumper groove')
            slit(x+2.88,1.91*s,6.564,3.32,.291,-s*23,b)
            slit(x+2.28,1.77*s,6.592,2.37,.107,-s*23,b)
        panel('Governor rail',plate,(x+3.826,0,6.57),X,Y,5.13,1.53,.36,.43)
        for j in range(7):
            slit(x+2.166+j*.54,0,6.773,.27,1.1,0,c if j==4 else 'black')
        capscrew((x-.53,0,-2.22),.35)
        box('black',x+.24,0,-2.24,1.39,1.29,1.27,.29,label='Pad lock')
    elif i==1:
        # Knurled hammer boss, gold scallops & opposed horn motif.
        for s in sides:
            arc('brass',(x-.25,0,z),2.706,2.38,.57,8,a=(7 if s>0 else 103),b=(77 if s>0 else 173),lip=.12)
            for j in range(4):
                a=(10 if s>0 else 117)+16*j
                tube('black',polar((x-.55,0,z),2.534,a),.122,.089,0,8)
            wing('Horn',m,[(x-.26,2.78),(x+.04,4.42),(x+1.9,5.39),(x+5.44,5.14),(x+3.79,3.87),(x+1.34,3.25)],2.637,s,.49)
            wing('Gilt',b,[(x+.39,3.34),(x+.6,4.584),(x+1.67,5.036),(x+3.94,4.97),(x+2.93,4.39)],3.13,s,.11)
            wing('Horn chisel','gun',[(x+.72,3.65),(x+.87,4.487),(x+1.76,4.89),(x+3.28,4.821),(x+2.86,4.592)],3.246,s,.042)
            for j in range(3):
                tube(b,(x+1.16+j*.54,s*3.314,4.285+j*.152),.133-.017*j,.073,1,7)
            tube('brass',(x+.08,s*2.312,z-1.12),.389,1.06,0,9)
            capscrew((x-.449,s*2.312,z-1.12),.207)
            slit(x+2.336,s*1.925,6.751,2.8,.152,s*8,b)
            for j in range(4):
                slit(x+1.62+.641*j,s*1.337,6.773,.372,.397,44,'brass')
        panel('Flight lock','black',(x+2.46,0,6.748),X,Y,3.35,1.52,.29,.428)
        for j in range(6):
            slit(x+1.263+.479*j,0,6.904,.239,1.036,0,'brass' if j==0 else 'steel')
        # Match the rear cylinder signal to one unique ignition chamber.
        resume_part(i,'rotor')
        for j in range(6):
            p=(12.36,0,.78)
            a=90+60*j
            for k in range(5):
                off=-3.011+.381*k
                arc('brass',polar(p,1.72,a,off),1.091,.945,.118,5,0,a-37,a+37)
        resume_part(i,'frame')
    elif i==2:
        # A long telescope cheek comb and nested distance ladder.
        for s in sides:
            wing('Sliding eye relief',plate,[(x-.45,4.1),(x+.04,5.94),(x+2.51,6.517),(x+10.75,6.12),(x+10.16,5.32),(x+1.47,4.46)],2.61,s,.674)
            wing('Bone inlay',b,[(x+1.09,5.72),(x+2.48,6.19),(x+8.06,6.04),(x+7.46,5.76)],3.286,s,.07)
            cut((x+1.19,3.352*s,5.48),(x+8.064,3.352*s,5.64),.047)
            # Carry the blue rail line through to the folded setting.
            panel('Stock shoe','black',(x+.3,s*2.282,-3.159),Z,Y,3.632,1.452,1.5,.31)
            tube('brass',(x-.389,s*2.285,-3.158),.568,.615,0,10)
            capscrew((x-.737,s*2.285,-3.158),.311)
            tube('black',(x+.379,s*2.769,z+2.16),.496,1.92,0,8)
            capscrew((x-.613,s*2.769,z+2.16),.249)
            for j in range(7):
                slit(x+1.773+j*1.626,s*2.019,6.554,1.42,.136,0,'brass' if j==0 else b)
        panel('Distance ladder',plate,(x+6.82,0,6.498),X,Y,11.83,2.77,.417,.44)
        box('black',x+6.81,0,6.706,10.84,1.89,.153)
        for j in range(19):
            slit(x+1.903+j*.55,0,6.813,.163,1.674 if j%3==0 else .81,0,c if j==6 else 'steel')
    else:
        # Interlocking ceramic shield and angular cobalt sight guards.
        for s in sides:
            cap=[(2.38,2.14),(3.69,3.19),(4.262,2.62),(4.262,-2.13),(3.08,-2.699),(2.344,-1.67)]
            extrusion(m,[(s*h,z+v)for h,v in cap],x-.02,.936,axis=0,draft=.913,label='Wing guard')
            inset=[(3.168,1.81),(3.82,2.284),(3.882,-1.748),(3.11,-2.086)]
            extrusion(b,[(s*h,z+v)for h,v in inset],x-.538,.223,axis=0,draft=.932,label='Wing enamel')
            for j in (-1,0,1):
                tube('black',(x-.704,s*3.583,z+j*.873),.351,.178,0,8)
                tube(c if j==0 else 'steel',(x-.81,s*3.583,z+j*.873),.213,.134,0,8)
            panel('Heel',b,(x+.46,s*3.371,-2.159),Z,Y,3.28,1.27,1.39,.289)
            capscrew((x-.27,s*3.363,-2.789),.32)
            slit(x+3.754,2.338*s,6.704,5.394,.363,-s*8,b)
            slit(x+5.142,1.762*s,6.705,4.479,.19,-s*8,b)
            for j in range(4):
                slit(x+1.337+.872*j,1.157*s,6.716,.428,.697,17*s,'gun')
        panel('Pivot track','gun',(x+6.367,0,6.717),X,Y,3.79,2.799,.276,.487)
        for j in range(3):
            panel('Read head',b,(x+5.265+1.086*j,0,6.913),X,Y,.819,2.03,.239,.21)
            slit(x+5.265+1.086*j,0,7.033,.295,1.188,0,c if j==1 else 'steel')
def muzzleworks(i):
    # Receiver-specific silhouettes at the far end of the lever.
    # Preserve a clear 1.08 cm shaft along all six discharge axes.
    m,c,b=CAST[i],LIGHT[i],MARK[i]
    resume_part(i,'frame')
    if i==0:
        # Two crescent deflectors with front bleeds and a visible key.
        for s in sides:
            wing('Sidekick',m,[(43.46,-.44),(45.73,4.24),(50.82,3.63),(52.72,.62),(49.27,-.22)],2.36,s,.853)
            wing('Sidekick inset','gun',[(44.106,.081),(45.977,3.913),(50.529,3.25),(51.81,.872),(49.53,.376)],3.215,s,.157)
            for j in range(5):
                q=46.289+j*1.035
                louver(q,3.382,2.319-.074*j,s,c if j==1 else 'steel',2.13-.194*j)
            slot(44.927,3.361,.848,s,.423,'steel')
            wing('Tip enamel',b,[(48.69,.68),(52.028,.864),(52.327,1.262),(49.24,1.135)],3.314,s,.125)
        panel('Anvil insert','gun',(48.75,0,-.552),X,Y,7.43,3.768,1.771,.41)
        for j in range(5):box('steel',46.4+j*1.184,0,-1.38,.453,3.04,.369)
    elif i==1:
        # A very deep octagonal muzzle weight with a brass leading edge.
        # Hammer boss and bore weight echo one another on either side.
        for s in sides:
            wing('Heel','gun',[(28.9,-.623),(29.12,-.038),(32.68,2.126),(34.724,.719),(33.282,-1.186)],1.868,s,.756)
            wing('Dovetail',m,[(29.34,-.489),(32.466,1.607),(34.054,.866),(33.055,-.76)],2.632,s,.168)
            slot(32.772,2.829,.307,s,.681)
            for j in range(3):
                wing('Gilt ladder',b,[(30.697+j*.391,1.136+j*.311),(30.94+j*.391,1.283+j*.311),(30.98+j*.391,.175+j*.313),(30.756+j*.391,.049+j*.313)],2.435,s,.192)
            # Triune frieze on the facing of the forcing cone.
            for j in range(3):
                q=(19.194,s*3.598,3.837)
                box(b,q[0]+.562*(j-1),q[1],q[2],.302,.097,.433 if j!=1 else .646,rot=(0,12,0),label='Foil')
        arc('brass',(34.578,0,2.5),2.635,1.787,.416,8,lip=.107)
        for a in range(0,360,45):
            tube('gun',polar((34.834,0,2.5),2.406,a+22.5),.134,.182,0,7)
    elif i==2:
        # Ladder bridge aligned with the electrical return rods. Clip feet
        # stay outside the mechanism's full telescoping excursion.
        for j in range(2):
            xx=70.834+j*5.405
            for s in sides:
                wing('Bridge foot',m,[(xx-.688,.35),(xx-.735,4.766),(xx+.137,5.259),(xx+1.024,4.635),(xx+.924,.49)],3.074,s,.465)
                for k in range(3):box('gun',xx+.126,3.533*s,1.134+k*.81,.847,.106,.29,rot=(9,0,0))
                box(b,xx-.25,s*1.547,5.611,1.81,.271,.19)
        for s in sides:
            beam('Bus',m,(71.814,s*2.87,1.012),(76.216,s*2.87,1.012),.528,.665,8)
            beam('Capillary',c,(71.277,s*3.13,3.705),(76.77,s*3.13,3.705),.238,.241,8)
        # Flared, chisel-ended accelerator
        arc('brass',(87.35,0,2.5),2.738,2.148,.412,17,lip=.078)
        for a in (30,150,270):
            arc('gun',(87.186,0,2.5),2.994,2.551,4.631,4,0,a-21,a+21,lip=.11)
            for j in range(3):
                q=polar((85.956+j*1.088,0,2.5),2.956,a)
                box(b,*q,.386,.156,.961,rot=(0,0,-a),label='Ladder tooth')
    else:
        # A rotating fan. The vanes stay in the outer third of the bank.
        resume_part(i,'rotor')
        for s in sides:
            station('gun',[(51.11,4.37*s,2.5,.843,1.267,.227),
                           (55.56,4.647*s,2.5,1.719,3.321,.677),
                           (60.83,4.699*s,2.5,1.583,4.489,.48),
                           (64.136,4.46*s,2.5,1.199,3.575,.433)],'Fan fork')
            wing('Fork cover',b,[(55.166,1.123),(55.243,3.851),(60.721,4.374),(62.34,2.338),(60.767,.511)],5.201,s,.476)
            slant('black',56.072,5.697*s,2.46,5,1.077,2.153,.521,27)
            for o in (-1,1):
                beam('Signal spine',c,(55.57,s*4.7,2.5+1.607*o),(60.371,s*4.7,2.5+2.232*o),.136,.198,7)
            slot(54.316,5.218,2.5,s,.466,'steel')
        for j in (-1,0,1):
            arc(b,(66.389,j*3.117,2.5),1.554,1.072,.247,13,lip=.078)
def pack(i):
    for slot in SLOTS:
        k=NAMES[i]+'_'+slot
        pieces=library[k]
        fn={'graph':'gun','void':'black','silver':'steel','ivory':MARK[i]}
        if slot!='frame':
            if i==3:fn[CAST[i]]='steel'
            else:fn[MARK[i]]='steel'
        if slot in ['pawl_l','pawl_r','cam','iron']:
            fn['gun']='black'
        if slot in ['trigger','action']:fn[CAST[i]]='gun'
        if slot=='trigger':fn['brass']='steel'
        if slot=='action':fn['gun']='black'
        if slot=='mag':
            fn['brass']='steel' if i!=1 else 'brass'
            if i!=1:fn[MARK[i]]='steel'
        if slot=='iron':fn['brass']='steel'
        pieces[:]=[(t,fn.get(m,m),v,f) for t,m,v,f in pieces]
def build():
    library.clear()
    for i,(n,create) in enumerate(zip(NAMES,(mainspring,turnstile,crosstie,palisade))):
        grip(i);reservoir(i);drive(i);sight(i)
        resume_part(i,'frame')
        yoke(i);butt(i);create();shellwork(i);muzzleworks(i);pack(i)
def export():
    assert OUT.resolve()==Path(__file__).resolve().parents[1]/'Content/Models'
    OUT.mkdir(parents=True,exist_ok=True)
    for i,n in enumerate(NAMES):
        body=b''
        total=0;sections=0
        for slot in SLOTS:
            k=n+'_'+slot
            chunks=library[k]
            t=list(serialized((PALETTE[m],a,b,c) for m,a,b,c in triangles(chunks)))
            data=''.join(t).encode('ascii')
            (OUT/(k+'.tri')).write_bytes(data)
            body+=data
            count=len(set(PALETTE[m] for _,m,*_ in chunks))
            sections+=count;total+=len(t)
            print(f'{slot} {len(t)} x{count}',end='; ')
        print(n,total,sections)
        (OUT/(n+'_preview.tri')).write_bytes(body)
if __name__=='__main__':build();export()
