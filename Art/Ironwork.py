from IronParts import *
from functools import lru_cache
A=(0,0,0)
RIGS=('reed','ox','kite')
TIPS=[(69,0,2.5),(77,0,2.5),(43,0,2.5)]
PIN=[(0,-3.15,0)]*3
SUPPORT=[('cradle',(32,-8.51,-5.495)),('cradle',(32,-8.415,-4.86)),('vertical',(16.58,-5.99,-7.07))]
ANGLES=[A,A,(-2,0,0)]
LOADS=[('load',(8.42,-5.15,-8.43)),('box',(12,-14.38,-17.05)),('load',(8.42,-5.18,-11.98))]
LAMP=('honey','coal','aqua')
PALETTE.update({k:tuple(bytes.fromhex(v)) for k,v in dict(
    hunter='266254',brass='c38140',steel='89949c',silver='cedee7',
    rust='ba4725',honey='ff3d22',coal='4abfff',aqua='31f9e6',navy='22448a',leather='884129').items()})
def rivet(p,n,m='silver',r=.23):
    beam('Brilliant',m,add(p,mul(n,-.08)),add(p,mul(n,.09)),r,r*.76,7)
def sweep(title,m,path,width,axis=Y):
    # Chamfer and roll a convex profile, in the local XZ plane, about its centroid.
    center=tuple(sum(a)/len(path) for a in zip(*path))
    shape(title,m,[[add(add(center,mul(sub(v,center),k)),mul(axis,d)) for v in path] for d,k in width])
def wing(title,m,poly,y,s,w=.33,d=.94):
    sweep(title,m,[(x,s*y,z) for x,z in poly],[(-.18,1),(w*.75,1),(w,d)],mul(Y,s))
def trimline(name,m,p,q,r=.07,n=6):
    beam(name,m,p,q,r,r,n)
def backlogo(x,z,clr,scale):
    # Two elliptical magneto-optic resonators. Gear motif repeated on the backs and flats.
    for s in sides:
        p=(x-.04*s,s*.51*scale,z)
        arc(clr,p,.72*scale,.52*scale,.31,18)
def slot(x,y,z,s,r,primary='brass'):
    tube('void',(x,s*y,z),r,.23,1,12)
    tube(primary,(x,s*(y+.123),z),r*.75,.08,1,8)
    box('black',x,s*(y+.178),z,r*1.01,.061,r*.27,rot=(-32,0,0))
def louver(x,y,z,s,m,span=.7):
    # Oval vent with narrow burnished edges set into the side fairings.
    dpad('Air intake','void',(x,s*y,z),(-.37,0,.92),mul(Y,s),span,.43,.1,.136)
    box(m,x-.18,s*(y+.05),z-.089,.083,.055,span*.75,rot=(21,0,0),label='Chisel')
def bridge(i,clr):
    # Operator badge is a separate mesh. Only the near mounting points actually touch.
    p=abs(PIN[i][1])
    box('black',-6.15,0,2.59,3.1,4.41,4.16,.37,label='Lock')
    panel('Ensign',clr,(-7,-p-1.05,2.79),X,Z,3.58,4.44,.65,.48)
    box('black',-7.06,-p-1.14,3.12,2.44,.89,3.11,.19)
    if i:
        for z in [1.76,4.31]:
            box('gun',-6.27,-3.22,z,2.17,2.35,.81,.21,label='Badge standoff')
            box('brass',-6.63,-3.48,z,1.76,.28,.83,.103,label='Insulator')
    for s in sides:
        box('steel',-5.76,-p-.47,3+.85*s,1.57,1.49,.65,.14)
def bracket(s,p,clr='cobalt'):
    # Replaceable hood at the corners of the eyepiece.
    x,y,z=p
    wing('Brow',clr,[(x-1,z-.57),(x+.92,z-.57),(x+.9,z+.72),(x-.64,z+.77)],y,s,.34)
    slot(x,y+.36,z,.41,s)

COAT=('hunter','rust','navy')
def armor(i):
    # Split receiver around the breech. Standoff surfaces end at -4.01 and 7.28.
    m=COAT[i];led=LAMP[i];n=RIGS[i]
    begin(n,'frame');spine(m,'brass',2.49);bridge(i+1 if i<2 else 2,'steel')
    station('gun',[(-8,0,2.32,4.51,4.72,.64),(-4,0,2.57,5.65,5.32,.76),(4,0,2.6,6.11,5.6,.84),(6.86,0,2.61,6.87,5.95,.83)],'Lower')
    tube('gun',(2.65,0,-.03),.64,2.03,1,10)
    box('black',12,0,.08,13.12,6.12,2.16,.47,label='Bed')
    box('steel',12,0,5.24,13.38,5.71,.74,.23,label='Ramp')
    box(m,10.87,0,6.13,16.32,5.67,1.51,.35,label='Riser')
    panel('Prism rail','gun',(11,0,6.96),X,Y,6.7,4.3,.64,.39,.94)
    for s in sides:
        # Integral attachment bosses on left face, spare plate opposite.
        dpad('Coupler pad','gun',(5,3.38*s,2.55),X,mul(Y,s),5.46,4.92,1.26,.48)
        for x in (3.04,6.9):
            for z in (.91,4.18):
                slot(x,4.02,z,s,.38)
        slant('brass',4.03,4.04*s,2.55,4,.64,1.74,.28,31)
        for k in range(4):
            box('steel',8.7+k*1.54,2.42*s,6.76,.72,.95,.56,.14,label='Locator')
        bolt((6.3,s*2.12,6.87),Z,.35)
        bolt((15.83,s*2.12,6.87),Z,.35)
        # Fore and rear stops
        box('gun',18.75,s*2.15,2.56,2.45,2.79,6.47,.48)
        wing('Latch',m,[(16.67,4.4),(17.73,-.2),(20.45,-.51),(21.5,3.59),(19.85,5.9)],3.57,s,.45)
        slot(19,4.04,2.49,s,.62)
        # Contour of the backstrap and chip-resistant grip ridges
        for j in range(6):
            x,z=-2.66-j*.32,-3.12-1.09*j
            box('black',x,s*2.326,z,1.87,.054,.39,rot=(9,0,0))
            box(m,x-.72,s*2.37,z-.095,.16,.038,.34,rot=(9,0,0))
    box('black',18.81,0,3,3.28,4.7,4.95,.25)
    # Split rear optic with family-specific aperture shape.
    x=(-3.7,-4.6,-2.24)[i]
    station('gun',[(-8,0,4.08,4.02,2.58,.59),(-5,0,4.74,5.32,3.25,.5),(3.8,0,5.14,5.04,3.12,.59)],'Cheek')
    box(m,x+.2,0,6.82,6.32,5.53,1.73,.31,label='Arch foot')
    shoe(x,4.33,7.35)
    for s in sides:
        for j in range(4):box('silver',x-1.61+j*1.04,2.77*s,6.59,.21,.09,.71,rot=(-27,0,0))
        # Split fiber rear posts, calibrated toothed rollers, each different in silhouette
        tilt=(10,-14,24)[i]
        track=1.87
        box('gun',x,track*s,9.74,1.92,.94,3.26,.27,(0,0,tilt*s),'Aperture')
        box('brass',x-.94,track*s,9.82,.12,.64,2.91,.043,(0,0,tilt*s),'Gold edge')
        box('black',x-1.02,track*s,9.82,.13,.52,2.56,.041,(0,0,tilt*s),'Liner')
        box(led,x-1.09,(track+.69*sin(radians(tilt)))*s,10.52,.13,.27,.56,.04,(0,0,tilt*s),'Lamp')
        tube('steel',(x,s*2.82,8.48),.85,1.68,1,14)
        tube('black',(x,s*3.52,8.48),.98,.86,1,14)
        for j in range(10):
            a=j*36
            box('brass' if not j else led,*polar((x,s*3.6,8.48),.954,a,axis=1),.27,.62,.21,rot=(a,0,0))
        slot(x,4,8.48,s,.7)
    if i==0:
        arc('gun',(x,0,10.9),2.72,2.07,1.36,18,a=4,b=176,lip=.17)
        arc('brass',(x-.66,0,10.9),2.52,2.36,.21,18,a=5,b=175)
    if i==1:
        box('gun',x,0,11.61,1.98,4.14,.57,.19)
        box('silver',x-.94,0,11.69,.12,3.67,.23)
    for s in sides:
        box('steel',x-1.14,s*1.44,8.39,.61,1.23,.73,.11)
        box(led,x-1.49,s*1.45,8.46,.15,.89,.29)
    # Visible digital inspection tab and opposing physical battery latch
    faceplate(-7.83,0,4.18,3.59,1.54,led,('12','60','09')[i],.53)
    for s in sides:
        panel('Latch','black',(-6.82,2.28*s,4.59),X,Z,2.94,1.68,.57,.34)
        slot(-6.45,2.55,4.63,s,.43)
def front(i,x):
    m=COAT[i];led=LAMP[i]
    box('gun',x,0,5.95,3.73,3.52,4.44,.51,label='Front tower')
    shoe(x,3.72)
    bead(x,7.94,led)
    for s in sides:
        slot(x,1.78,6.4,s,.64)
        box(m,x,s*1.78,9.35,1.73,.74,3.14,.21,rot=(0,0,13*s))
        box('silver',x-.86,s*1.94,10,.14,.45,1.1,rot=(0,0,13*s))
    if i==1:arc('black',(x,0,10.6),2.43,1.96,1.41,16,a=-6,b=186,lip=.11)
def crown(i,x):
    m=COAT[i]
    # Exit aperture and true segmented vanes, cut deep enough to throw shadows.
    p=(x-5.2,0,2.5)
    bore=(1.21,.78,.68)[i]
    outside=(2.76,2.36,2.85)[i]
    arc('black',p,outside-.31,bore,9.81,18,lip=.21)
    arc('steel',(x-.49,0,2.5),outside-.25,bore+.055,.98,18,lip=.14)
    arc('brass',(x-.87,0,2.5),outside-.13,bore+.16,.38,18)
    arc(m,(x-8.33,0,2.5),outside+.1,bore+.31,1.54,18,lip=.17)
    order=(9,6,12)[i]
    for j in range(order):
        a=360*j/order
        arc(m if j%3 else 'steel',(x-4.32,0,2.5),outside,bore+.245,5.64,4,a=a,b=a+224/order,lip=.13)
        if not j%2:
            d=a+112/order
            box('brass',*polar((x-6.,0,2.5),outside,d),1.56,.12,.31,rot=(0,0,-d))
def back(i):
    m=COAT[i];led=LAMP[i]
    # Compact length behind hand keeps the camera clear even during aiming.
    if i==0:
        station('leather',[(-21,0,.2,4.16,7.34,.59),(-18,0,.64,4.91,7.52,.82),(-13,0,1.64,4.68,5.19,.64),(-6.2,0,1.81,3.86,4.22,.63)],'Laminated stock')
        for s in sides:
            for j in range(4):
                wire('brass',[(-20.67,s*2.13,-1+j*.87),(-17.74,s*2.46,-.36+j*.86),(-12.88,s*2.31,.16+j*.72),(-9.2,s*2.1,.78+j*.56)],.07,5)
            wing('Stock pad',m,[(-21,1.87),(-20.5,4.18),(-12.1,4.2),(-13.62,2.36)],2.25,s,.31)
            slot(-17.8,2.52,3.1,s,.46)
        bumper(-21.36,0,.2,4.87,8.06,'brass')
        box(m,-13.83,0,3.92,11.17,4.12,1.02,.19)
        scale('brass',-18.36,-.26,4.46,14,.62,axis=2)
    elif i==1:
        station('black',[(-21,0,-.34,5.21,8.63,.48),(-17,0,.46,5.63,7.64,.61),(-8,0,1.59,4.82,5.68,.6),(-6,0,2.08,4.32,4.52,.59)])
        for s in sides:
            tube('steel',(-12.72,2.37*s,.8),.7,9.57,0)
            for j in range(6):tube(m,(-16.87+j*1.18,2.37*s,.8),.86,.55,0,8)
            wing('Buttress',m,[(-20.94,-2.7),(-20.9,3.15),(-16.48,3.44),(-16.61,-1.39)],2.57,s,.48)
            for z in (2.56,-1.35):slot(-19.62,3.05,z,s,.51)
        bumper(-21.86,0,0,6.11,9.55,m)
        box('gun',-14.5,0,3.74,12.91,4.45,1.18,.33)
        dial((-19.87,-.04,3.32),1.6,led,53)
    else:
        for s in sides:
            tube('gun',(-11.82,1.65*s,2.33),.62,9.52,0)
            tube('brass',(-9.21,1.65*s,2.33),.76,2.61,0)
            wire('gun',[(-8,1.6*s,1.39),(-14,1.61*s,-1.83),(-17,1.61*s,-1.62)],.56,8)
            tube(m,(-16.04,s*1.71,2.33),.95,2.7,0,10)
            box(led,-16.1,s*1.72,3.27,1.53,.33,.16)
        bumper(-17.34,0,.26,4.84,7.37,m)
    # Bright rear-index near the player's thumb.
    for j in range(3):box(led,-8.08,-.71+.71*j,5.01,.09,.43,.12)
    box('black',-8.01,0,5.02,.11,2.68,.42)


def reed():
    armor(0);back(0)
    # Long shroud over a polished sliding feed tube.
    tube('gun',(40.8,0,2.5),2.02,42.31,0,18)
    tube('steel',(39.47,0,-1.47),1.52,40.02,0,18)
    tube('black',(40,0,-1.51),1.63,27.8,0,16)
    for x in (21,52.4,57.5):
        for z,r in ((2.5,2.33),(-1.47,1.87)):
            tube('hunter',(x,0,z),r,1.91,0,14)
            tube('brass',(x+.44,0,z),r+.1,.28,0,14)
        box('gun',x,0,.32,1.85,3.52,2.15,.24)
    arc('brass',(59,0,-1.47),1.83,1.42,1.23,14,lip=.12)
    for j in range(5):tube('gun',(59+.36*j,0,-1.47),1.58-.11*j,.44,0,14)
    # Fluted rib with open air gaps.
    box('black',38.31,0,5.28,37.33,1.66,.72,.21)
    for j in range(10):
        x=21.65+j*3.57
        box('brass',x,0,4.68,1.67,1.41,.81,.16,rot=(18,0,0))
        box('hunter',x,0,5.64,2.7,1.35,.27,.1)
    for s in sides:
        tube('gun',(38,s*1.86,3.43),.33,34,0,10)
        for j in range(6):
            tube('brass',(22.35+5.3*j,s*1.86,3.43),.43,1.26,0,8)
        # Action cradle rails with actual shell channel, visible open on right.
        box('steel',12.1,s*2.63,1.12,10.1,.77,.62,.13)
        box('steel',12.1,s*2.63,4.59,10.1,.77,.71,.13)
        for j in range(6):
            box('brass',8.6+j*1.42,s*3,4.63,.16,.16,.38)
    box('hunter',12.4,-2.4,2.7,9.78,.61,3.12,.24)
    box('black',12.2,-2.8,2.78,8.12,.55,1.61,.22)
    box('steel',12.3,-3.3,2.64,8.46,.57,.54,.13)
    front(0,56.18);crown(0,69)
    begin('reed','action')
    box('gun',7.37,0,2.56,.53,4.36,2.41,.12,label='Breech')
    for s in sides:box('gun',10.54,s*1.89,2.61,6.63,.87,2.37,.18)
    box('gun',14.88,-1.89,2.61,3.51,.87,2.36,.18)
    box('steel',10.78,2.45,2.63,6.51,.95,2.28,.14)
    box('black',10.83,2.93,2.6,5.47,.23,1.38,.11)
    for j in range(5):box('brass',9.11+j*.83,3.07,2.6,.37,.12,.9,rot=(-28,0,0))
    box('gun',15.75,-3.43,2.5,2.98,.86,1.72,.21)
    box('gun',15.56,-2.36,2.5,2.96,2.1,1.13,.15)
    tube('steel',(16.87,-4.46,2.52),.55,2.98,1,10)
    tube('black',(16.87,-5.68,2.52),.87,1.91,1)
    for j in range(5):tube('brass',(16.87,-6.38+.32*j,2.52),.94,.11,1)
    # The loading tube is a removable paired cassette with a forward thumb loop.
    begin('reed','mag')
    box('gun',12.35,0,-2.48,10.66,4.29,3.83,.39)
    box('hunter',12.34,0,-4.4,10.76,4.28,1.13,.31)
    station('black',[(7.8,0,-5.67,4,2,.23),(8.5,0,-5.71,4.34,2.24,.44),(17.36,0,-5.56,4.37,2.57,.31)],'Tube clip')
    for s in sides:
        tube('leather',(12.33,s*1.17,-6),1.19,8.89,0,12)
        for x in (8.41,16.52):
            tube('brass',(x,s*1.17,-6),1.31,.75,0)
        for j in range(6):box('gun',9.48+j*1.08,s*2.21,-5.6,.54,.41,2.1,rot=(9,0,0))
    box('hunter',12.36,0,-7.36,9.74,4.86,1.12,.32)
    box('black',12.36,0,-8.06,10.49,4.77,1.16,.33)
    begin('reed','pump')
    station('leather',[(29.9,0,-1.47,4.96,4.22,.84),(31.2,0,-1.45,5.62,4.87,.88),(41.5,0,-1.42,5.24,4.46,.91),(43.61,0,-1.38,5.76,4.85,.72)],'Wrapped pump')
    for j in range(9):
        x=31.8+1.26*j
        arc('hunter' if j in (0,8) else 'gun',(x,0,-1.47),2.96,2.43,.73,13,a=138,b=402,lip=.11)
    for s in sides:
        box('hunter',36.91,2.43*s,-.65,14.67,1.04,1.9,.28)
        box('brass',36.4,2.96*s,-.68,11.6,.13,.55,.054)
        for j in range(3):box('black',32.14+j*.87,s*3.05,-.7,.38,.17,.43,rot=(-22,0,0))
        slot(42.26,2.97,-.66,s,.46)
        tube('steel',(29,s*2.23,-.11),.41,6.8,0,10)
    begin('reed','shell')
    tube('rust',(11,0,2.5),.998,5.46,0,16)
    tube('brass',(8.6,0,2.5),1.06,1.3,0,16)
    tube('brass',(7.96,0,2.5),1.15,.28,0,16)
    tube('gun',(7.76,0,2.5),.43,.17,0,10)
    for j in range(3):tube('black',(12.33+j*.32,0,2.5),1.023,.13,0,16)
    tube('black',(13.7,0,2.5),.79,.15,0,12)


def ox():
    armor(1);back(1)
    tube('gun',(44.35,0,2.5),1.84,50.19,0,18)
    tube('black',(38.34,0,-.48),1.67,38.4,0,14)
    tube('steel',(59.52,0,-.48),1.03,9.55,0)
    # Heat shield sandwiches with a full-thickness bridge interrupted at each oval vent.
    for j in range(9):
        x=21.86+j*4.65
        tube('black',(x,0,2.5),2.47,1.36,0,14)
        tube('steel',(x+.21,0,2.5),2.56,.33,0,14)
        box('gun',x,0,5.33,1.6,4.81,1.41,.24)
    box('gun',39.36,0,6.01,42.27,4.57,1.23,.27)
    trim('steel',21.14,1.69,23,3.89,6.69)
    for s in sides:
        for z in (.83,4.92):
            box('rust',39.71,s*2.47,z,42.16,1.06,1.62,.28)
        for j in range(9):
            x=21.11+j*4.7
            box('rust',x,s*2.68,2.7,1.57,.89,4.6,.17,rot=(-24,0,0),label='Exhaust baffle')
            box('brass',x,s*3.13,2.71,.69,.092,2.61,rot=(-24,0,0))
            slot(x+.91,3.06,.85,s,.36)
        box('black',37.61,s*2.54,-.33,25.69,.91,1.81,.17)
        box('gun',37.47,s*2.61,-1.62,16.14,.87,1.53,.29)
        for j in range(8):
            x=30.62+j*2
            box('steel',x,s*3.05,-1.34,.81,.35,1.55,.12)
        # Reinforced forward lugs, twin steam governors.
        tube('gun',(59.57,s*1.63,-.61),.79,10.81)
        for j in range(4):
            tube('brass',(61.6+j*.88,s*1.63,-.61),.94,.4,0,10)
    box('black',37.52,0,-2.29,16.33,5.48,1.91,.53,label='Forearm block')
    for j in range(7):box('gun',31.28+j*2.1,0,-3.23,.93,5.13,.61,.18)
    tube('gun',(63.51,0,2.5),2.16,1.77,0,16)
    tube('gun',(66.58,0,2.5),2.18,2.73,0,16)
    box('rust',63.47,0,1.25,2.92,5.4,5.41,.72)
    front(1,63.8);crown(1,77)
    # Belt transfer table on the right side and winding gate on the left.
    box('gun',12.96,-1.65,2.32,11.31,4.04,3.66,.46)
    box('black',12.57,-3.65,2.52,10.21,1.16,3.15,.33)
    box('steel',12.15,-4.27,2.52,9.93,.62,1.1,.15)
    box('steel',12.24,2.66,2.47,11.7,3.86,3.41,.22)
    for x in (8.22,16.85):
        box('gun',x,6.21,3.49,1.14,8.47,3.82,.29,label='Feed shoe')
        box('rust',x,6.61,5.37,1.31,8.68,1.05,.2)
        for y in (4.8,9.4):bolt((x,y,5.9),Z,.41)
    box('rust',12.51,10.09,1.34,9.52,1.69,6.55,.36,label='Hopper')
    box('gun',12.61,9.82,5.25,9.71,2.36,1.68,.32)
    for j in range(6):
        box('brass',10.02+j*1.04,10.97,1.5,.41,.21,3.92,rot=(10,0,0))
    # Inboard guide conceals the first advancing shell. Endcaps show the rotating sprocket.
    box('black',12.43,3.01,5.24,9.37,2.33,1.51,.36)
    for j in range(4):box('rust',9.71+j*1.89,3.08,6.01,.84,2.09,.37,.09)
    box('gun',12.38,6.47,1.02,9.68,7.56,1.15,.21)
    box('black',12.35,8.07,2.75,8.59,2.18,3.33,.23)
    begin('ox','mag')
    box('gun',12.7,0,-3.11,10.96,5.74,4.78,.62)
    box('black',12.72,0,-9.03,12.21,12.7,10.74,.78,label='Belt cassette')
    box('rust',12.73,0,-4.6,12.87,13.23,2.15,.43)
    box('gun',12.73,0,-14.19,12.81,13.16,1.18,.39)
    for s in sides:
        panel('Canvas','gun',(12.69,6.31*s,-9.77),X,Z,9.61,7.89,.8,1.07)
        panel('Dye','rust',(12.73,6.71*s,-9.51),X,Z,8.63,6.75,.24,.88)
        panel('Lock','black',(12.72,6.87*s,-9.56),X,Z,5.06,3.58,.2,.37)
        slant('brass',11.1,s*6.98,-9.56,4,1.03,2.42,.51)
        for x in [7.53,17.9]:
            box('steel',x,6.41*s,-9.12,1.22,.96,10.76,.19)
            for z in (-5.06,-12.84):bolt((x,6.87*s,z),mul(Y,s),.43)
    for j in range(7):
        box('gun',6.54,-5.38+1.76*j,-9.71,.37,.79,6.68,.13)
        box('black',12.74,-5.38+1.76*j,-14.87,10.71,.86,.67,.13)
    begin('ox','action')
    box('gun',16.19,-4.53,2.57,3.35,.91,2.68,.27)
    for j in range(4):
        box('brass',15.11+j*.58,-5,2.62,.28,.11,1.42,rot=(-18,0,0))
    tube('steel',(16.7,-5.61,2.61),.52,2.37,1)
    box('black',16.71,-6.98,2.5,2.11,1.48,3.2,.34)
    for j in range(4):box('rust',16.68,-7.24,1.49+j*.68,2.14,1.17,.28,.096)
    begin('ox','roller')
    tube('gun',(12,5,2.5),1.26,10.44,0,18)
    for x in (6.87,17.13):
        tube('rust',(x,5,2.5),1.44,.65,0,18)
        tube('brass',(x,5,2.5),.8,.98)
        tube('black',(x,5,2.5),.47,1.13,0,8)
        for j in range(6):
            a=j*60
            box('silver',*polar((x,5,2.5),1.07,a),.77,.29,.33,rot=(0,0,-a))
    for j in range(6):
        a=j*60
        box('steel',*polar((12,5,2.5),1.32,a),9.28,.51,.64,.14,rot=(0,0,-a))
    begin('ox','belt')
    for j in range(6):
        y=3.17+j*1.55
        tube('brass',(11.47,y,4.75),.632,4.63,0,10)
        tube('steel',(9.27,y,4.75),.701,.42,0,10)
        beam('Shoulder','brass',(13.72,y,4.75),(14.36,y,4.75),.63,.41,10)
        beam('Tip','rust',(14.26,y,4.75),(15.93,y,4.75),.43,.13,10)
        arc('gun',(12.11,y,4.75),.76,.58,.88,10)
        if j<5:box('black',12.08,y+.77,4.75,1.21,.59,.81,.11)


def kite():
    armor(2);back(2)
    tube('gun',(27.1,0,2.5),1.82,16.77,0,18)
    station('navy',[(19.38,0,2.85,5.62,6.72,.74),(22.38,0,2.85,6.13,6.53,.95),(26.7,0,3.18,5.44,5.92,.79),(33.88,0,2.53,4.35,4.74,.68)],'Venturi')
    for s in sides:
        # Split suppressor yoke and flutter vanes.
        wing('Flare','steel',[(20.14,.2),(20.53,5.11),(27.84,5.13),(33.41,2.35),(31.8,.66)],2.47,s,.66)
        wing('Insulator','black',[(20.84,1.23),(21.39,4.69),(27.8,4.55),(32.19,2.55),(30.8,1.26)],3.14,s,.19)
        for j in range(6):
            x=21.94+j*1.47
            box('navy',x,s*3.48,2.92,.78,.63,2.87-.22*j,.15,rot=(31,0,0))
            box('brass',x-.26,s*3.8,3.37,.22,.1,.93,rot=(31,0,0))
        tube('steel',(20,2.54*s,-1.5),1.38,1.55,1,14)
        slot(20,3.32,-1.5,s,.94)
    trim('gun',20.76,1.45,5,3.63,6.12)
    box('gun',20.18,0,-.63,3.88,5.23,1.77,.15)
    front(2,29.57);crown(2,43)
    box('black',12.04,0,2.68,11.05,4.39,4.17,.36)
    for s in sides:
        for z in (.94,4.37):
            box('steel',12.15,s*2.54,z,10.19,.99,.75,.12)
        box('black',12.37,s*2.51,2.59,10.33,.91,2.64,.13)
    begin('kite','grip')
    tube('black',(20,0,-1.5),1.61,4.25,1)
    station('gun',[(18.55,0,-6,3.28,7,.63),(20,0,-5.75,4.41,8.6,.61),(23.8,0,-5.44,4.33,9.1,.64),(24.21,0,-5.15,3.68,8.1,.62)],'Fold')
    box('black',21.3,0,-2.33,6.71,4.49,1.32,.21)
    for s in sides:
        panel('Foam','black',(21.56,s*2.18,-6.1),X,Z,3.63,6.08,.31,.14)
        for j in range(5):
            box('navy' if j==1 else 'steel',21.66,s*2.31,-4.42-.88*j,2.65,.09,.34,rot=(8,0,0))
        slot(21.42,2.12,-8.92,s,.36)
    box('navy',21.46,0,-10.07,5.91,4.55,1.12,.21)
    box('brass',21.15,0,-10.56,4.12,3.84,.44,.14)
    begin('kite','mag')
    box('black',10.62,0,-3.25,6.12,4.33,4.86,.32)
    shape('Magazine','gun',[[(x,y,z) for x,y in rounded(mid,0,6.08,4.29,.66)] for z,mid in [(-17,12.25),(-11,11.11),(-6,10.66),(-2,10.55)]])
    for s in sides:
        wing('Window','black',[(9.41,-4),(12.48,-4.06),(13.66,-15.3),(10.81,-15.38),(9.84,-9.57)],2.12,s,.15)
        for j in range(7):
            x=10.82+.2*j
            box('brass' if j<5 else 'navy',x,s*2.29,-5.63-j*1.34,1.81,.1,.55,.031,rot=(-9,0,0))
        for j in range(3):
            box('black',12.08,s*2.23,-13.63-j*1.01,5.58,.39,.41,rot=(-4,0,0))
    box('navy',12.36,0,-17.33,7.15,4.75,1.87,.21)
    box('black',12.35,0,-18.12,7.73,4.54,1.07,.18)
    begin('kite','action')
    box('steel',13.19,0,2.56,8.33,6.44,2.22,.44)
    for s in sides:
        wing('Slide','navy',[(10.03,1.57),(11,3.68),(17.31,3.61),(16.31,1.51)],3.17,s,.55)
        for j in range(4):
            box('silver',12.29+j*.81,3.74*s,2.57,.24,.13,1.63,rot=(29,0,0))
        tube('gun',(16.33,3.91*s,2.62),.57,1.27,1,10)
        box('black',16.38,4.52*s,2.57,1.81,.98,2.58,.31,rot=(19,0,0))
        for j in range(3):box('brass',16.39,5.05*s,1.93+.67*j,1.01,.16,.27)
def build():
    library.clear();reed();ox();kite()
    from IronMarks import marks
    marks()
def magazine(t,i=1):
    d=smooth(.16,.4,t)*(1-smooth(.46,.7,t));h=sin(pi*d)
    return (-4*d-4*h,2*d+(3 if t<.43 else -4)*h,-32*d),(-20*d,(16 if t<.43 else -19)*h,5*d-14*h),d<.96
def fold(t,k):return 55*smooth(.2,.35,t)*(1-smooth(.48,.63,t))+6*k
def locations(i,kick=0,t=0,full=True,pump=0,turn=0,eject=0):
    n=RIGS[i]
    yield n+'_frame',A,A,1
    p,r,show=magazine(t,i)
    yield n+'_mag',p,r,1 if show else 0
    yield n+'_action',(-(6.4,5.2,3.2)[i]*kick,0,0),A,1
    if i==0:
        yield 'reed_pump',(-8.8*pump,0,0),A,1
        q=(11,0,2.5);a=max(0,(eject-.24)/.76);r=(35*a,115*a*a,0)
        yield 'reed_shell',add(sub(q,spin(q,r)),(0,25*eject,11*a-8*a*a)),r,int(full)
    if i==1:
        q=(12,5,2.5);r=(0,0,60*turn)
        yield 'ox_roller',sub(q,spin(q,r)),r,1
        yield 'ox_belt',(0,-1.55*turn,0),A,1
    if i==2:
        q=(20,0,-1.5);r=(fold(t,kick),0,0)
        yield 'kite_grip',sub(q,spin(q,r)),r,1

def serialized(tris):
    for c,a,b,d in tris:
        color=' '.join(str(i) for i in c)
        coords=' '.join(f'{v:.4f}'.rstrip('0').rstrip('.') if abs(v)>=.00005 else '0' for v in a+d+b)
        yield color+' '+coords+'\n'
@lru_cache(None)
def read(k):return list(deserialize(data(k,OUT)))
def assembled(i,kick=0,t=0,full=True,**kw):
    for k,p,r,s in locations(i,kick,t,full,**kw):
        if s:
            for c,a,b,d in read(k):
                yield c,*(add(p,spin(mul(v,s),r)) for v in (a,b,d))
def export():
    OUT.mkdir(parents=True,exist_ok=True);read.cache_clear()
    for name,parts in library.items():
        (OUT/(name+'.tri')).write_bytes(''.join(serialized((PALETTE[m],a,b,c) for m,a,b,c in triangles(parts))).encode())
        print(name,len(read(name)),len({m for m,*_ in read(name)}))
    for i,n in enumerate(RIGS):
        rows=list(serialized(assembled(i)))
        (OUT/(n+'_preview.tri')).write_bytes(''.join(rows).encode())
        print(n,len(rows),'active',sum(len(set(m for _,m,*_ in library[k])) for k,*_ in locations(i)),'sections')
if __name__=='__main__':build();export()

