"""Kiln · five modular animated field tools. Units cm, +X sight, +Z up."""
from KilnKit import *
from functools import lru_cache
A=(0,0,0)
RIGS=('cadence','bellows','cleaver','trident','pitch')
TIPS=(29,72,59,65,53)
STROKES=(3.6,4.4,3.2,4.7,4.2)
GRIPS=[('pair',(-5.88,-7.18,-7.93),A),('cradle',(31.25,-9.37,-8.34),A),('cradle',(30.25,-8.9,-7.32),A),('vertical',(16.43,-6.16,-7.91),(-2,0,0)),('cradle',(31.75,-8.69,-10.2),A)]
LOADS=[('load',(-4.8,-5.8,-15.31),A),('box',(12,-13.6,-20.3),A),('box',(13,-12.52,-19.1),A),('load',(6.29,-5.88,-11.21),A),('box',(12,-14.4,-21.5),A)]
PALETTE.update({k:tuple(bytes.fromhex(v)) for k,v in dict(
    graph='364553',steel='718699',silver='c5d4db',vermilion='bb3525',burgundy='652639',
    navy='214066',enamel='259895',cream='f1d9ab',copper='c48243',lime='ccdb4a',
    violet='583c91',sepia='925437',teal='0e716f',sun='fe3d12',mint='58ffdf',rose='ff2d73').items()})
def stamp(x,y,z,clr,txt):
    # Stencil strip and recessed service serial, facing the inspect camera.
    for s in sides:
        panel('Dataplate','black',(x,s*y,z),X,Z,5.17,1.52,.22,.16)
        for j in range(12):
            box('silver' if j!=10 else clr,x-2.25+.18*j,s*(y+.13),z,.07 if j%3 else .15,.08,.81 if j%4 else 1.1)
        for j,digit in enumerate(txt):
            bits=[119,36,93,109,46,107,123,37,127,111][int(digit)]
            for k,(a,b,flat) in enumerate([(0,1,1),(-.46,.5,0),(.46,.5,0),(0,0,1),(-.46,-.5,0),(.46,-.5,0),(0,-1,1)]):
                if bits&(1<<k):box(clr,x+s*(1.83-j*1.02+a*.8),s*(y+.14),z+b*.47,.6 if flat else .13,.09,.1 if flat else .33)
def port(x,y,r,metal,trimcolor,depth=6):
    # Recessed mouth, turned crown and clamping nut.
    z=2.5
    arc('black',(x-depth*.5,y,z),r*.89,r*.64,depth-.44,16)
    arc(metal,(x-1.04,y,z),r,r*.78,2.08,16,lip=.19)
    arc(trimcolor,(x-2.39,y,z),r*.945,r*.81,.45,16)
    tube('void',(x-depth+.18,y,z),r*.7,.16,0,16)
    for j in range(8):
        a=45*j
        box('graph',*polar((x-1.19,y,z),r,a),1.16,.13,.26,rot=(0,0,-a),label='Port flutes')
def plaque(w,material):
    # Receiver hard point shared with all 10 operator pins.
    box('graph',-6.2,0,3,3.18,w*2,5.61,.43,label='Operator bridge')
    panel('Plaque',material,(-7.01,-3.07,3.1),X,Z,3.58,4.69,.65,.48)
    box('black',-7.06,-3.16,3.12,2.44,.89,3.11,.19)
def fork(x,z,clr,edge,width,angle):
    # Faceted, open rear notch. Zero fill across the aiming ray.
    shoe(x,width*2+.36,z)
    for s in sides:
        a=(x,s*width,z+.44);b=(x,s*(width-.47),11.55)
        beam('Fork','graph',a,b,.59,.45,8)
        beam('Facing',edge,add(a,(-.39,0,.24)),add(b,(-.33,0,0)),.29,.22,6)
        box(clr,x-.64,s*(width-.52),10.76,.24,.34,.47,.08,rot=(0,0,s*angle),label='Index')
        box('black',x,s*(width+.09),9.35,1.51,.73,1.34,.24)
        bolt((x-.74,s*(width+.09),9.35),(-1,0,0),.32)
def carrier(name,x,z,r,thread,signal,n=12):
    # Rotating sealed cartridge, centered on its own bore at (x,0,z).
    arc('black',(x,0,z),r-.23,r-1.05,thread,20,lip=.16)
    for side in sides:
        arc('steel',(x+side*thread*.397,0,z),r,r-.46,.71,20,lip=.13)
    for j in range(n):
        a=j*360/n
        p=polar((x,0,z),r-.21,a)
        box('graph',*p,thread*.68,.6,1.48,.14,(0,0,-a),name)
        box(signal if j%3==0 else 'silver',*polar((x,0,z),r+.09,a),thread*.52,.13,.38,rot=(0,0,-a),label='Phase tracer')
def latch(x1,x2,y,z,primary,clr):
    # Two sprung rails joined across the breech.
    for s in sides:
        tube('steel',((x1+x2)/2,s*y,z),.49,x2-x1,0,10)
        box(primary,x1+2,s*y,z,4.45,1.27,1.83,.34,label='Slide lock')
        for j in range(5):
            box('black',x1+.68*j+.65,s*(y+.65),z,.3,.13,1.33,rot=(14,0,0),label='Thumb cuts')
        tube(clr,(x1-.21,s*y,z),.28,.16,0,8)
        for j in range(3):tube('graph',(x2-j*.69,s*y,z),.63,.34,0,10)
    box('graph',x1+.51,0,z,1.4,2*y,1.51,.24)
def drum(x,z,w,r,primary,clr):
    p=x,0,z
    tube('graph',p,r,w,0,20)
    for i in range(10):
        a=i*36
        box(primary,*polar(p,r-.02,a),w*.86,.58,2.26,.19,(0,0,-a),'Scallop')
        box('black',*polar(p,r+.28,a),w*.57,.09,1.12,rot=(0,0,-a))
    for s in sides:
        q=add(p,(w*s*.5,0,0))
        arc('steel',q,r+.35,r-.52,.95,20,lip=.16)
        arc(primary,add(q,(.21*s,0,0)),r-.53,r*.59,.84,20,lip=.17)
        tube('black',q,r*.62,1.19,0,12)
        tube('steel',add(q,(.53*s,0,0)),r*.37,.76,0,8)
        for j in range(8):
            a=45*j
            tube(clr if j%2 else 'black',polar(q,r*.77,a,.625*s),.27,.19,0,8)
def cradle(x,z,w,primary):
    box('graph',x,0,z,16,w,3.51,.75,label='Support')
    for j in range(7):
        box('black',x+2.04*j-6.2,0,z-.34,1.29,w+.39,3.13,.29,label='Overmold')
    for s in sides:
        box(primary,x,s*(w*.5+.11),z+.61,15.52,.39,1.52,.18)
        bolt((x-6.56,s*(w*.5+.29),z+.61),mul(Y,s),.44)
        bolt((x+6.56,s*(w*.5+.29),z+.61),mul(Y,s),.44)
def compass(x,z,r,trimcolor,clr,shade):
    # Rear chronograph case with sector bezel.
    p=(x,0,z)
    arc(trimcolor,p,r,r-.41,.87,24,lip=.16)
    tube(shade,(x+.28,0,z),r-.31,.83,0,24)
    arc('black',(x-.19,0,z),r-.39,r-.65,.25,24)
    for j in range(24):
        a=15*j
        box(clr if j%6==0 else 'silver',*polar(p,r-.89,a,-.334),.209,.38 if j%3==0 else .22,.1,rot=(0,0,-a),label='Bezel')
def needle(x,z,r,clr):
    tube('steel',(x,0,z),.62,.45,0,12)
    tube('black',(x-.25,0,z),.41,.15,0,8)
    extrusion(clr,[(-.19,z+.45),(.19,z+.45),(0,z+r-.93)],x,.21,axis=0,label='Pointer')
    box('silver',x,0,-.75+z,.26,.44,.86,.09)
def cadence():
    n=RIGS[0];p='burgundy';q='cream';l='sun'
    begin(n,'frame');spine(p,l,2.65);plaque(2.58,q)
    station(p,[(-8,0,1.72,4.78,4.01,.87),(-4,0,1.54,5.55,4.46,.92),(7,0,1.39,5.55,4.1,.71),(19,0,1.11,4.45,3.88,.67),(24,0,.71,4,2.95,.31)])
    for s in sides:
        extrusion(q,[(2,-.21),(2.55,1.83),(16.12,1.77),(13.1,-1.21),(5,-1.22)],2.62*s,.47,draft=.95)
        bolt((4,2.86*s,.73),mul(Y,s))
        slant('copper',11.66,2.88*s,.41,3,1,1.54,.56,-27)
        tube('graph',(16,s*2,.17),.65,10,0,12)
        for j in range(4):tube('copper',(18+j*.67,s*2,.17),.73,.31,0,10)
        box('black',21,2.04*s,.22,4.38,.79,1.14,.21)
    stamp(8,2.88,.27,p,'30')
    trim('steel',10.56,1.49,7,3.71,-.95)
    tube('graph',(15,0,2.5),1.83,23,0,16)
    port(29,0,2.27,'steel','copper')
    for j in range(4):arc('black',(23.17+j*.69,0,2.5),2.16,1.61,.31,12)
    box('graph',-1.12,0,4.32,13,5.66,3.15,.48)
    compass(-8.61,3.68,2.91,'copper',l,'black')
    for s in sides:
        arc('steel',(-8.63,0,3.68),3.26,2.9,.66,7,a=68+90*s,b=111+90*s)
        for j in range(3):bolt((-8.98,s*2.99,3.2+.51*j),(-1,0,0),.19)
    begin(n,'rotor')
    needle(-9.17,3.68,2.91,l)
    for s in sides:box(l,-9.32,s*.29,3.08,.14,.19,.64)
    begin(n,'action')
    station('vermilion',[(-5.34,0,6.24,4.57,1.85,.35),(-4.4,0,6.13,5.38,2.83,.49),(4.33,0,6.13,5.38,2.83,.39),(15.1,0,5.07,4.82,3.85,.42),(23,0,5.12,4.11,3.52,.57)])
    for s in sides:
        box(p,5.01,2.51*s,4.77,18.64,.68,2.16,.31)
        slant('black',-3.11,2.864*s,4.81,8,.64,1.85,.38,-18)
        box('copper',8.35,2.88*s,4.91,9.18,.14,.24)
        for j in range(4):box('black',15.47+1.62*j,s*2.24,5.22,.93,.38,2.35,.17,(16,0,0))
        tube('copper',(-4.86,s*1.68,6.35),.56,1.42)
    trim('black',4.12,1.27,8,2.22,7.14,-5)
    fork(-2.68,7.55,l,'copper',1.97,18)
    box(p,20,0,7.21,4,3.11,1.15,.19);bead(20.53,7.73,l)
    for s in sides:box('steel',20.62,1.31*s,8.63,2,.5,2.97,.18,(0,0,14*s))
    begin(n,'mag')
    extrusion('steel',[(-5.82,-10.43),(-2.73,-10.67),(-3.51,-15),(-7.83,-14.6)],0,3.12)
    box(p,-5.1,0,-13.43,5.49,4.01,2.32,.39,(5,0,0))
    box('copper',-5.56,0,-14.68,5.66,4.36,.51,.21)
    box('black',-5.86,0,-15.3,5.83,4.57,.85,.21)
    for s in sides:slant(q,-6.96,s*2.02,-13.34,5,.87,1.23,.48,17)
def bellows():
    n=RIGS[1];p='navy';q='copper';l='sun'
    begin(n,'frame');spine(p,l,3.7);plaque(3.61,q)
    station(p,[(-17,0,2.95,5.61,5.96,1.56),(-12,0,2.94,7.88,7.93,1.44),(17,0,2.94,8.21,7.94,1.43),(23,0,2.5,9.58,8.44,1.4),(31,0,2.5,8.91,7.87,1.6)])
    bumper(-17.6,0,2.95,5.86,6.63,q);cradle(36,-2.48,6.33,p)
    tube('graph',(45,0,2.5),3.19,41,0,20)
    for x in (28,37,57):
        arc(p,(x,0,2.5),4.65,3.04,3.12,16,lip=.48)
        arc(q,(x+.79,0,2.5),4.81,4.34,.52,16)
    port(72,0,3.59,'black',q,10)
    for j in range(7):arc('steel',(59.53+j*1.09,0,2.5),3.93-j*.081,2.96,.52,12)
    for s in sides:
        tube(q,(33,s*4.2,2.51),.76,9.82)
        box('graph',11.32,s*4.04,3.07,18.1,1.18,5.56,.44)
        extrusion(p,[(3,4.08),(6,5.11),(15,5.11),(19,3.12),(18,.7),(3,.7)],s*4.57,.83)
        bolt((4.33,s*4.97,2.87),mul(Y,s),.56)
        slant('black',13.45,5.01*s,2.51,5,1.01,2.74,.59,27)
        wire(q,[(-13,s*3.84,1.75),(-9,4.11*s,5.03),(-5,4.11*s,5.03),(0,4.11*s,4.21),(4,s*4.52,5.48)],.33)
        for j in range(6):box('steel',20.96+j*1.16,4.55*s,2.61,.61,.81,4.26,.16)
    stamp(9,5,2.91,q,'31')

    box('graph',6.1,0,7,25.38,4.46,1.27,.21)
    fork(5.38,7.68,l,q,2.44,0)
    box('black',57,0,7.58,3,4,1.45,.19);bead(57,7.9,l)
    for s in sides:box(p,57,s*1.81,9.13,2,.71,2.63,.28)
    # Linked belt curls over a feed tray to the magazine.
    box('black',11,-6,2.25,9.41,5.56,4.45,.35)
    for j in range(7):
        a=radians(15*j);y=-6-5*sin(a);z=-1+5*cos(a)
        tube('brass',(11,y,z),.66,6.89)
        tube('graph',(10,y,z),.74,1.32)
        tube('steel',(14.53,y,z),.47,.73)
    box('graph',11,-10.89,-2.82,8.49,2.46,3.34,.17)
    begin(n,'rotor')
    carrier('Turbine',47,2.5,5.4,14.48,l,15)
    for j in range(3):arc(q,(47+(j-1)*1.39,0,2.5),5.65,5.12,.64,20)
    begin(n,'action');latch(-7,14,3.6,5.97,p,l)
    faceplate(-7.62,0,5.84,4.29,1.87,l,'31',.51)
    begin(n,'mag');drum(12,-9.34,11.55,8.59,p,q)
    box('graph',12,-9.01,-6.42,8.51,4.91,5.05,.46)
    for j in range(4):box(q,9+j*2,-11.48,-6.44,1,.34,3.53)
def cleaver():
    n=RIGS[2];p='vermilion';q='cream';l='sun'
    begin(n,'frame');spine(p,l,3.46);plaque(3.51,p)
    station('graph',[(-15,0,.35,5.63,7.88,1.12),(-8,0,2.52,7.64,8.47,1.16),(17,0,2.52,8.63,8.54,1.37),(24,0,2.5,10.24,6.54,1.57)])
    bumper(-15.61,0,.32,5.63,8.14,p)
    cradle(35,-1.62,6.53,'graph')
    for s in sides:
        y=s*2.72
        tube('black',(36,y,2.5),1.84,36,0,16)
        port(59,y,2.44,'steel',p,8)
        for j in range(4):arc('graph',(54.42+.69*j,y,2.5),2.32,1.87,.39,12)
        for j in range(3):arc(p,(26.61+j*4.91,y,2.5),2.37,1.72,3.86,12,lip=.31)
        box('graph',32,4.82*s,2.42,13.92,1.16,2.56,.33)
        slant('black',26.86,s*5.42,2.42,10,1.13,1.59,.66,-24)
        box(p,12.19,4.61*s,2.73,17.01,1.49,5.19,.61)
        box('black',15.89,5.33*s,2.52,7.33,.28,3.12,.12)
        slant(q,13.31,s*5.47,2.42,4,1.44,2.17,.83,32)
        for j in range(3):
            x=-11+2.42*j
            tube('black',(x,s*3.76,1.71),1.16,5.26,2)
            tube(p,(x,s*3.76,4.06),1.09,2.22,2)
            tube('brass',(x,s*3.76,5.17),1.17,.58,2)
        wire(q,[(1.6,s*3.68,4.71),(5,s*4.17,6.24),(16,s*4.17,6.24),(22,s*4.65,4.31)],.22)
    stamp(8,5.36,2.79,q,'32')
    box('black',6,0,6.84,24.42,6.71,1.21,.29)
    fork(1,7.44,l,p,2.91,-15)
    for s in sides:
        box('black',37,s*2.72,6.61,2.35,1.57,4.53,.43)
        bead(37,8.51,l,s*2.72)
    begin(n,'action')
    latch(-2.74,17.57,3.93,5.36,p,l)
    box(p,10.3,0,7.41,7.64,6.89,1.38,.49)
    trim('steel',7.48,1.28,5,5.61,8.21)
    for s,suffix in ((-1,'rotor'),(1,'cam')):
        begin(n,suffix);y=s*2.72
        arc('graph',(45.31,y,2.5),2.19,1.85,8.51,16,lip=.18)
        for j in range(6):
            a=60*j
            box(p,*polar((45.31,y,2.5),2.27,a),8,.5,1.83,.21,(0,0,-a),'Choke')
            box(l,*polar((45.31,y,2.5),2.53,a),5,.17,.43,rot=(0,0,-a))
        for d in sides:arc('steel',(45.31+3.89*d,y,2.5),2.61,2.06,.74,16,lip=.11)
    begin(n,'mag')
    box('graph',13,0,-7.94,12,13,15.42,.86)
    for s in sides:
        box(p,13,s*6.53,-8.82,10.61,.97,10.79,.47)
        for j in range(4):box('black',9.56+2.25*j,7.09*s,-8.85,1.18,.35,8.99,.16)
    box('black',13,0,-15.66,12.72,14.49,1.92,.41)
    box(q,13,0,-14.59,12.27,14.22,.53,.19)
def trident():
    n=RIGS[3];p='teal';q='white';l='ice'
    begin(n,'frame');spine(p,l,3.04,True);plaque(3.1,q)
    station(p,[(-16,0,3.82,4.8,4.8,.87),(-6,0,3.12,6.41,7.61,1.03),(16,0,3.12,6.41,7.61,1.03),(27,0,2.8,5.26,6.15,.91),(36,0,2.5,4.28,4.21,1.06)])
    bumper(-16.91,0,3.71,5,5.73,q,4)
    tube('black',(47,0,2.5),1.71,29,0,16)
    port(65,0,2.41,'graph',q,8)
    for j in range(7):arc('steel',(55.48+j*.86,0,2.5),2.31,1.53,.45,12)
    for s in sides:
        extrusion(q,[(2.86,1.1),(4,4.34),(16,4.34),(34,3.82),(28,1.24)],3.23*s,.62,draft=.96)
        slant(p,12.51,3.57*s,2.71,3,1.13,2.24,.57,23)
        for j in range(6):box('graph',18.14+2*j,3.58*s,2.63,1.14,.35,1.48,.14,(24,0,0))
        wire('steel',[(27,2.64*s,2.1),(35,2.41*s,1.45),(49,2.41*s,1.45),(54,1.14*s,2.5)],.46,8)
        wire(p,[(27,2.64*s,3.44),(35,2.41*s,4.12),(49,2.41*s,4.12),(54,1.14*s,2.5)],.52,8)
        bolt((30.6,3.57*s,3.12),mul(Y,s))
    stamp(8,3.55,2.71,p,'33')
    box('black',6,0,6.65,24.82,4.71,1.22,.32)
    trim('graph',18.58,1.45,6,3.97,6.41,-3)
    # Precision sight with twin optomechanical bridges, a clear bore and sunshade.
    for x in (1,12):
        shoe(x,5.65,7.18)
        arc('graph',(x,0,11),4.09,3.24,3.76,20,lip=.26)
        arc('steel',(x-1.97,0,11),3.96,3.17,.63,24,lip=.14)
        for s in sides:
            a=90+90*s
            arc(l,(x-2.31,0,11),3.75,3.43,.13,3,a=a-15,b=a+15)
    arc(p,(6.5,0,11),3.66,3.13,9.19,20)
    arc('black',(16,0,11),3.74,3.12,5.92,20,lip=.31)
    for j in range(3):arc(q,(15.1+j,0,11),3.96,3.66,.41,20)
    for k in (1,2):
        tube('black',(6.34,3.69 if k==1 else 0,14.69 if k==2 else 11),1.56,2.11,k,16)
        tube('steel',(6.34,4.7 if k==1 else 0,15.7 if k==2 else 11),1.65,.85,k,16)
    box('black',52,0,7.1,1.31,.96,6.89,.21);bead(52,9.46,l)
    compass(-18.97,3.71,2.74,'steel',l,'black')
    begin(n,'rotor')
    for j in range(3):
        a=120*j+90
        box(l if j==0 else 'white',*polar((-19.42,0,3.71),1.02,a),.42,1.31,.65,.11,(0,0,-a),'Burst index')
    tube('graph',(-19.4,0,3.71),.78,.49,0,12)
    begin(n,'action');latch(-4.91,15,3.14,5.52,p,l)
    begin(n,'mag')
    station('graph',[(5.6,0,-6.32,4.56,12.56,.47),(7.45,0,-7.65,5.17,15.01,.66),(13.94,0,-7.65,5.31,15,.61),(14.65,0,-7.44,4.66,14.86,.47)])
    for s in sides:
        box(p,10.3,s*2.64,-7.28,7.22,.69,11.78,.27)
        for j in range(4):box('graph',7.94+j*1.48,s*2.96,-7.46,.79,.31,9.52,.14,(5,0,0))
    box(q,10.61,0,-14.36,9.48,6.15,1.48,.33)
def pitch():
    n=RIGS[4];p='violet';q='lime';l='mint'
    begin(n,'frame');spine(p,l,3.62);plaque(3.61,q)
    station(p,[(-14,0,.94,6,6,1.38),(-9,0,2.54,7.84,8.63,1.57),(12,0,2.54,8.32,9.05,1.46),(20,0,2.5,10,10,2.4)])
    bumper(-14.44,0,1.06,6.2,6.54,q)
    cradle(34,-4.39,7,p)
    arc('black',(34,0,2.5),4.67,3.41,36.83,24)
    arc('steel',(51,0,2.5),5.61,4.48,4,24,lip=.42)
    arc(q,(51.45,0,2.5),5.83,5.48,.91,24)
    tube('void',(21,0,2.5),4.14,1.31,0,20)
    for j in range(4):arc('graph',(25.63+4*j,0,2.5),4.79,3.23,.83,16)
    for x in (22,41):
        arc(p,(x,0,2.5),6.05,4.34,4,16,lip=.36)
        arc('steel',(x-.84,0,2.5),6.27,5.81,.91,16)
    for s in sides:
        box('graph',11,s*4.38,2.57,15.24,1.94,6.31,.61)
        box(p,11,s*5.24,2.57,13.95,1.04,5.51,.48)
        slant(q,12.38,s*5.76,2.63,4,1.28,3.52,.68,23)
        wire('steel',[(12,4.58*s,4.42),(18,6.91*s,4.42),(43,6.91*s,4.42),(49,4.59*s,3.37)],.39,8)
        for j in range(5):tube('graph',(17.83+j*.64,s*6.91,4.42),.61,.44)
        box('black',45,4.82*s,2.71,5.85,1.5,4.62,.31)
        slant(q,43.51,s*5.58,2.74,3,1.31,2.96,.59,-24)
    stamp(8,5.77,2.47,q,'34')
    # Graduated high projecting quadrant for the timed charge.
    box('black',4,0,7.06,11.48,6.68,1.74,.28)
    for s in sides:
        box('graph',3,4.11*s,11.32,2.31,.94,9.6,.34)
        box('steel',3,4.13*s,15.82,2.81,1.61,1.31,.32)
        for j in range(6):
            box(l if j==2 else q,2.14,s*(3.38-.14*(j%2)),9.03+j,1.16,1.45+(j%2)*.66,.18)
        bolt((1.57,s*4.11,15.83),(-1,0,0),.52)
    box('graph',3,0,16.13,2.46,8,.83,.17)
    faceplate(1.21,0,16.11,4.83,1.73,l,'34',.48)
    box(p,43,0,8.11,4.69,2.43,1.53,.28);bead(43,8.53,l)
    begin(n,'action')
    latch(-4.7,14,3.98,5.33,p,l)
    for j in range(4):box('steel',-4.61+j*1.51,0,6.41,.82,5.36,1.3,.21)
    begin(n,'rotor')
    carrier('Seal ribs',31.5,2.5,6.31,13.61,l,12)
    for j in range(6):
        a=j*60
        box('lime',*polar((30,0,2.5),6.55,a),1.83,.41,2.31,.15,(0,0,-a),'Dose marker')
    begin(n,'mag')
    drum(12,-9.74,11.68,9.41,p,q)
    box('graph',12,0,-2.11,11.1,15.16,5.69,.61)
    for s in sides:
        for j in range(4):box(q,8.52+2.31*j,s*7.61,-2.79,1.11,.39,2.44,.16)
def locations(i,cycle=0,stroke=0,index=0):
    n=RIGS[i]
    yield n+'_frame',A,A
    yield n+'_mag',A,A
    yield n+'_action',(-STROKES[i]*stroke,0,0),A
    for side in ((-1,1) if i==2 else (-1,)):
        pivot=(0,side*2.72 if i==2 else 0,(3.68,2.5,2.5,3.71,2.5)[i])
        roll=(0,0,(-60+120*cycle,360*cycle,side*63*index,120*cycle,60*cycle)[i])
        shift=(3.61*index if i==2 else 0,0,0)
        yield n+('_rotor' if side==-1 else '_cam'),add(sub(pivot,spin(pivot,roll)),shift),roll
def serialized(tris):
    for c,a,b,d in tris:
        color=' '.join(str(i) for i in c)
        coords=' '.join(f'{v:.4f}'.rstrip('0').rstrip('.') if abs(v)>=.00005 else '0' for v in a+d+b)
        yield f'{color} {coords}\n'
@lru_cache(None)
def read(key):
    return list(deserialize(data(key,OUT)))
def assembled(i,cycle=0,stroke=0,index=0):
    for k,p,r in locations(i,cycle,stroke,index):
        for c,a,b,d in read(k):
            yield c,*(add(p,spin(v,r)) for v in (a,b,d))
def build():
    library.clear()
    for factory in (cadence,bellows,cleaver,trident,pitch):factory()
    from KilnDetail import details
    details()
def export():
    OUT.mkdir(parents=True,exist_ok=True)
    read.cache_clear()
    for name,prims in library.items():
        (OUT/(name+'.tri')).write_bytes(''.join(serialized((PALETTE[m],a,b,c) for m,a,b,c in triangles(prims))).encode())
    for i,n in enumerate(RIGS):
        rows=list(serialized(assembled(i)))
        (OUT/(n+'_preview.tri')).write_bytes(''.join(rows).encode())
        print(n,len(rows),'active',sum(len(set(m for _,m,*_ in library[k])) for k,*_ in locations(i)),'sections')
if __name__=='__main__':
    build();export()
