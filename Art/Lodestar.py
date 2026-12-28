from FoundryParts import *
from functools import lru_cache
A=(0,0,0)
RIGS=('sundog','chasm','bellvine','krait')
TIPS=[(x,0,2.5)for x in [57,64,63,75]]
PIN=[(0,-3.15,0)]*4
SUPPORT=[('vertical',(16.58,-5.99,-7.07)),('cradle',(32,-8.51,-5.495)),('cradle',(32,-8.415,-4.86)),('cradle',(32,-8.415,-4.86))]
ANGLES=[(-2,0,0),A,A,A]
LOADS=[('load',(8.42,-5.18,-11.98)),('load',(8.42,-5.15,-8.43)),('load',(8.42,-5.18,-11.98)),('box',(12,-14.38,-17.05))]
LAMP=('rose','ice','mint','arcblue')
COAT=('vermilion','marine','verdigris','ochre')
PALETTE.update({k:tuple(bytes.fromhex(v)) for k,v in dict(brass='c38140',steel='89949c',silver='cedee7',rose='ff356e',ice='73e5ff',mint='44f7e1',arcblue='61c5ff',pulse='ff2951',vermilion='b32e44',marine='275691',verdigris='1b705f',ochre='d57d1a',ivory='e6d9c5',grape='593d78',patina='368d91',tundra='5985b7').items()})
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
def handle(i):
    m=COAT[i];led=LAMP[i];n=RIGS[i]

    tube('black',(20,0,-1.5),1.61,4.25,1)
    station('gun',[(18.55,0,-6,3.28,7,.63),(20,0,-5.75,4.41,8.6,.61),(23.8,0,-5.44,4.33,9.1,.64),(24.21,0,-5.15,3.68,8.1,.62)],'Fold')
    box('black',21.3,0,-2.33,6.71,4.49,1.32,.21)
    for s in sides:
        panel('Foam','black',(21.56,s*2.18,-6.1),X,Z,3.63,6.08,.31,.14)
        for j in range(5):
            box(m if j==1 else 'steel',21.66,s*2.31,-4.42-.88*j,2.65,.09,.34,rot=(8,0,0))
        slot(21.42,2.12,-8.92,s,.36)
    box(m,21.46,0,-10.07,5.91,4.55,1.12,.21)
    box('brass',21.15,0,-10.56,4.12,3.84,.44,.14)
def saddle():
    box('black',37.52,0,-2.29,16.33,5.48,1.91,.53,label='Forearm block')
    for j in range(7):box('gun',31.28+j*2.1,0,-3.23,.93,5.13,.61,.18)
def pack0(i):
    n=RIGS[i];m=COAT[i];led=LAMP[i]
    begin(n,'mag')
    box('black',10.62,0,-3.25,6.12,4.33,4.86,.32)
    shape('Magazine','gun',[[(x,y,z) for x,y in rounded(mid,0,6.08,4.29,.66)] for z,mid in [(-17,12.25),(-11,11.11),(-6,10.66),(-2,10.55)]])
    for s in sides:
        wing('Window','black',[(9.41,-4),(12.48,-4.06),(13.66,-15.3),(10.81,-15.38),(9.84,-9.57)],2.12,s,.15)
        for j in range(7):
            x=10.82+.2*j
            box('brass' if j<5 else m,x,s*2.29,-5.63-j*1.34,1.81,.1,.55,.031,rot=(-9,0,0))
        for j in range(3):
            box('black',12.08,s*2.23,-13.63-j*1.01,5.58,.39,.41,rot=(-4,0,0))
    box(m,12.36,0,-17.33,7.15,4.75,1.87,.21)
    box('black',12.35,0,-18.12,7.73,4.54,1.07,.18)
def pack1(i):
    n=RIGS[i];m=COAT[i];led=LAMP[i]
    begin(n,'mag')
    box('gun',12.35,0,-2.48,10.66,4.29,3.83,.39)
    box(m,12.34,0,-4.4,10.76,4.28,1.13,.31)
    station('black',[(7.8,0,-5.67,4,2,.23),(8.5,0,-5.71,4.34,2.24,.44),(17.36,0,-5.56,4.37,2.57,.31)],'Tube clip')
    for s in sides:
        tube('tundra',(12.33,s*1.17,-6),1.19,8.89,0,12)
        for x in (8.41,16.52):
            tube('brass',(x,s*1.17,-6),1.31,.75,0)
        for j in range(6):box('gun',9.48+j*1.08,s*2.21,-5.6,.54,.41,2.1,rot=(9,0,0))
    box(m,12.36,0,-7.36,9.74,4.86,1.12,.32)
    box('black',12.36,0,-8.06,10.49,4.77,1.16,.33)
def pack2(i):
    n=RIGS[i];m=COAT[i];led=LAMP[i]
    begin(n,'mag')
    box('gun',12.7,0,-3.11,10.96,5.74,4.78,.62)
    box('black',12.72,0,-9.03,12.21,12.7,10.74,.78,label='Belt cassette')
    box(m,12.73,0,-4.6,12.87,13.23,2.15,.43)
    box('gun',12.73,0,-14.19,12.81,13.16,1.18,.39)
    for s in sides:
        panel('Canvas','gun',(12.69,6.31*s,-9.77),X,Z,9.61,7.89,.8,1.07)
        panel('Dye',m,(12.73,6.71*s,-9.51),X,Z,8.63,6.75,.24,.88)
        panel('Lock','black',(12.72,6.87*s,-9.56),X,Z,5.06,3.58,.2,.37)
        slant('brass',11.1,s*6.98,-9.56,4,1.03,2.42,.51)
        for x in [7.53,17.9]:
            box('steel',x,6.41*s,-9.12,1.22,.96,10.76,.19)
            for z in (-5.06,-12.84):bolt((x,6.87*s,z),mul(Y,s),.43)
    for j in range(7):
        box('gun',6.54,-5.38+1.76*j,-9.71,.37,.79,6.68,.13)
        box('black',12.74,-5.38+1.76*j,-14.87,10.71,.86,.67,.13)
def pack3(i):
    n=RIGS[i];m=COAT[i];led=LAMP[i]
    begin(n,'cradle')
    station('black',[(29.9,0,-1.47,4.96,4.22,.84),(31.2,0,-1.45,5.62,4.87,.88),(41.5,0,-1.42,5.24,4.46,.91),(43.61,0,-1.38,5.76,4.85,.72)],'Wrapped pump')
    for j in range(9):
        x=31.8+1.26*j
        arc(m if j in (0,8) else 'gun',(x,0,-1.47),2.96,2.43,.73,13,a=138,b=402,lip=.11)
    for s in sides:
        box(m,36.91,2.43*s,-.65,14.67,1.04,1.9,.28)
        box('brass',36.4,2.96*s,-.68,11.6,.13,.55,.054)
        for j in range(3):box('black',32.14+j*.87,s*3.05,-.7,.38,.17,.43,rot=(-22,0,0))
        slot(42.26,2.97,-.66,s,.46)
        tube('steel',(29,s*2.23,-.11),.41,6.8,0,10)
def magazine(t,i=1):
    d=smooth(.16,.4,t)*(1-smooth(.46,.7,t));h=sin(pi*d)
    return (-4*d-4*h,2*d+(3 if t<.43 else -4)*h,-32*d),(-20*d,(16 if t<.43 else -19)*h,5*d-14*h),d<.96

def chassis(i):
    armor(i); m=COAT[i];lamp=LAMP[i]
    cap=('ivory','tundra','brass','gun')[i]
    # Deep box keel, alloy strips and enamel comb.
    x=(-16,-20,-14,-21)[i]
    station('black',[(x,0,1.55,4.31,6.4,.74),(-10,0,2.76,4.19,3.87,.65),(-7,0,2.74,4.09,4,.54)],'Keel')
    station(m,[(x-.48,0,4.5,4.92,2.92,.57),(-8.78,0,5.35,5.32,3.11,.68),(-4.7,0,5.23,5.87,3.42,.54),(3.7,0,5.13,5.79,3.38,.62)],'Cheekpiece')
    bumper(x-.91,0,(2.08,-.43,-1.27,2.08)[i],5.1,8.06,cap)
    if i in (1,2):
        for s in sides:
            beam('Strut','steel',(x-.54,s*1.95,-2.14),(x+3.13,s*1.78,1.25),.39,.58,8)
    for s in sides:
        box('steel',x*.5-4.6,s*2.06,1.86,-x-7.99,.49,1.09,.12,rot=(9,0,0))
        slot(x+1.71,2.37,4.47,s,.51)
        wing('Scale',cap,[(-4.23,4.36),(-3.41,.64),(-.67,.05),(2.51,1.8),(2,4.21)],2.79,s,.32)
        slot(-1.65,3.1,2.57,s,.78,'gun')
        for j in range(4):louver(-2.75+j*1.24,2.94,5.37,s,'black',1.54)
        box('black',11.71,s*3.01,5.68,8.6,.56,1.19,.18)
        box('steel',11.52,s*3.31,5.9,6.73,.095,.14)
        for j in range(6):
            box(cap if j%2 else lamp,9.36+j*.95,s*3.34,5.48,.7,.14,.29,rot=(-15,0,0))
        box(cap,12.08,s*3.13,.08,8.8,.37,.71,.11)
    # Reader recessed into the comb, interrupted by sloped iron sight.
    from LodestarTrim import trim_stock
    trim_stock(i,x,m,cap,lamp)
    x=-3.85
    shoe(x,4.4)
    if i in (0,2):
        # An open ring. Bellvine has an inward-curled gold arc.
        arc('black',(x,0,11),3.01,2.16,1.37,18,a=108 if i==0 else 144,b=432 if i==0 else 396,lip=.14)
        for s in sides:
            a=180 if s<0 else 360
            arc(cap,(x-.70,0,11),2.83,2.54,.16,6,a=a-32,b=a+32)
            arc(lamp,(x-.72,0,11),2.47,2.21,.25,3,a=a-4,b=a+4)
            box(m,x,1.51*s,8.86,2.58,1.08,1.68,.22)
    else:
        for s in sides:
            box(m,x,1.97*s,9.98,2.13,1.34,3.91,.22,rot=(0,0,s*(12 if i==1 else -4)))
            box('black',x-.96,1.94*s,10.61,.56,1.36,2.27,.19)
            box(lamp,x-1.25,1.74*s,11,.14,.81,.25)
            bolt((x-1.25,1.98*s,10.11),(-1,0,0),.31)
    trim('gun',-.56,1.49,5,3.8,6.99)
    for s in sides:
        for j in range(3):
            box(cap,x-3-j*.78,s*1.56,6.83,.32,1.26,.24,rot=(0,15*s,0))
    # Fixed internal sleeve, rear buffer rails.
    box('black',12.04,0,2.66,12.31,4.67,3.72,.29)
    for s in sides:
        tube('steel',(11.96,2.63*s,4.66),.31,11.6)
        tube('gun',(11.92,2.62*s,1.14),.31,11.72)
    station('gun',[(17.44,0,2.46,5.42,6.35,.68),(20.06,0,2.52,6.76,7.33,.83),(22.86,0,2.5,6.73,6.26,.96)],'Transfer')
def slide(i):
    begin(RIGS[i],'action')
    m=COAT[i];c=LAMP[i]
    box('steel',13.36,0,2.6,8.52,6.28,3.11,.37)
    for s in sides:
        y=s*3.2
        panel('Selector','black',(13.65,y,2.55),X,Z,7.48,2.39,.35,.36)
        panel('Carriage',m,(13.51,s*3.4,2.55),X,Z,6.71,1.67,.23)
        slant('silver',11,s*3.53,2.55,i+3,.57,1.28,.23,-23)
        slot(15.61,3.56,2.51,s,.62,c)
    x=14.78
    tube('black',(x,4.09,2.61),.65,2.2,1,10)
    tube(m,(x,5.23,2.61),1,1.83,1,10)
    for j in range(3):tube('gun',(x,4.78+.42*j,2.61),1.1,.18,1,10)
    tube('brass',(x,6.16,2.61),.63,.32,1,8)
def sight(i,x,z):
    m=COAT[i];c=LAMP[i]
    box('gun',x,0,(z+8.41)/2,2.96,3.27,8.41-z,.23)
    box(m,x,0,8.31,3.14,4.63,.83,.23)
    bead(x-.55,8.63,c)
    for s in sides:
        box('black',x,2.14*s,9.48,2.13,.54,2.8,.14,rot=(0,0,s*16))
        box('brass',x-1.08,s*2.22,9.73,.14,.31,.86,rot=(0,0,s*16))
        slot(x,2.34,8.31,s,.3)
def nozzle(i,x,y,r,length,flare=0):
    m=COAT[i];c=LAMP[i]
    p=(x-length*.5,y,2.5)
    arc('black',p,r*.88,r*.53,length,16)
    arc('steel',(x-.3,y,2.5),r,r*.64,.59,16,lip=.09)
    arc(m,(x-.75*length,y,2.5),r*1.05,r*.84,length*.32,12,lip=.12)
    for j in range(6):
        a=60*j+flare
        arc('gun',(x-.39*length,y,2.5),r*.99,r*.85,.46*length,3,a=a-21,b=a+21)
        arc(c,(x-.39*length,y,2.5),r,r*.95,.29*length,2,a=a-5,b=a+5)
def conduit(i,x0,x1,w,h):
    m=COAT[i];l=LAMP[i]
    rows=[(x0,0,2.45,w-.4,h-.4,.87),(x0+2,0,2.51,w,h,.84),(x1-1.83,0,2.51,w-.12,h-.13,.87),(x1,0,2.5,w-1.2,h-1.2,.78)]
    station('gun',rows,'Channel')
    for s in sides:
        wing('Chine',m,[(x0+.05,4.48),(x0+1,1.66),(x1-3,.34),(x1-.24,2.23),(x1-1.86,4.69)],w*.5-.12,s,.32)
        panel('Wick','black',((x0+x1)/2,s*(w*.5+.21),2.98),X,Z,x1-x0-4,1.44,.19,.38)
        beam('Laser',l,(x0+2.67,s*(w*.5+.28),3.26),(x1-2.69,s*(w*.5+.28),3.29),.12,.12,6)
        for j in range(5):
            x=x0+3.03+(x1-x0-5.92)*j/4
            box('steel',x,s*(w*.5+.32),2.63,.56,.09,.42,rot=(15,0,0))
    dl=x1-x0-3.3
    box(m,(x1+x0)*.5,0,2.5+h*.5,dl,4.19,.89,.26)
    trim('black',x0+2.53,1.46,int((dl-.4)/1.46),3.02,3.02+h*.5)


def sundog():
    i=0;chassis(i);handle(i)
    m=COAT[i];c=LAMP[i]
    conduit(i,20,36.2,5.43,5.91)
    station('ivory',[(19.8,0,-.69,5.13,2.41,.51),(25.11,0,-.73,4.74,1.57,.55),(31.12,0,.16,3.94,1.72,.43)],'Wedge')
    sight(i,29,5.73)
    tube('black',(41.2,0,2.5),2.27,13.71,0,20)
    tube('steel',(38.38,0,2.5),3.14,5.13,0,20)
    arc('ivory',(35.14,0,2.5),3.69,2.85,2.06,16,lip=.28)
    for s in sides:
        wing('Kerf','ivory',[(30.2,4.45),(33.81,1.21),(36.18,.74),(36.41,5.14)],2.9,s,.33)
        slot(34.62,3.22,3.26,s,.58,m)
        # Paired return lines run from grip to rotor bearings.
        wire('brass',[(24.05,s*2.34,-.21),(27.74,s*2.49,-1.94),(32.81,s*2.21,-1.59),(35.84,s*1.9,.44)],.24,8)
        box(m,29.43,s*2.38,-1.82,2.27,.79,.91,.14,rot=(4,0,0))
    nozzle(i,57,0,2.23,10)
    arc('brass',(49.49,0,2.5),2.94,1.77,1.38,20,lip=.23)
    begin('sundog','rotor')
    arc('black',(43,0,2.5),4.13,2.09,4.68,24,lip=.41)
    for j in range(8):
        # Helical prism with clear jewel running through the tip.
        a=45*j
        def crown(x,r,d,h,t):return [polar((x,0,2.5),r+u,a+t+v) for u,v in ((-h,-d),(h,-d),(h,d),(-h,d))]
        shape('Facet',m if j%2 else 'ivory',[crown(39.97,4.28,10,.59,-5),crown(42.6,5.17,14,1.49,0),crown(46.41,5.41,11,1.2,11),crown(50.76,5.36,5,.34,18)])
        shape('Shard',c,[crown(41.07,5.51,3,.51,-3),crown(42.68,6.67,4,.32,0),crown(46.41,6.59,3,.27,11),crown(49.7,5.61,1,.15,16)])
        arc('brass',(43.1,0,2.5),5,3.9,1.38,4,a=a+12,b=a+33,lip=.19)
        tube('gun',polar((39.99,0,2.5),4.14,a-5),.52,.47,0,10)
        tube(c,polar((39.73,0,2.5),4.14,a-5),.29,.11,0,8)
    begin('sundog','sleeve')
    arc(m,(38.56,0,2.5),4.21,3.04,3.43,18,lip=.32)
    for j in range(8):
        a=j*45
        arc('black',(38.6,0,2.5),4.39,4.06,1.59,4,a=a-17,b=a+17)
        arc(c,(38.55,0,2.5),4.46,4.34,.72,4,a=a-12,b=a+12)
    slide(i);pack0(i)
def chasm():
    i=1;chassis(i);m=COAT[i];c=LAMP[i]
    station(m,[(20,0,2.51,6.51,5.89,.78),(23.84,0,2.66,9.36,5.9,1.07),(26.22,0,2.71,9.41,5.19,.92)],'Split')
    station('gun',[(21,0,4.74,4.56,2.61,.74),(25,0,5.15,5.65,3.11,.91),(43,0,5.21,4.66,2.47,.61),(57,0,4.81,4.39,1.66,.51)],'Cold spine')
    sight(i,52.28,5.07)
    box('black',33.45,0,6.74,20.71,4.41,.85,.23)
    for j in range(9):
        x=25+j*2.05
        box('tundra',x,0,7.24,1.42,5.35,.68,.16,rot=(8,0,0))
        box(c if j in (0,4,8) else 'black',x,0,7.57,.43,3.11,.21,rot=(8,0,0))
    for s in sides:
        y=2.25*s
        tube('gun',(39.22,y,2.5),1.97,28.73,0,16)
        for x in (26,39.8,50.23):
            arc('steel',(x,y,2.5),2.16,1.88,1.88,16,lip=.17)
        nozzle(i,64,y,2.12,11,30)
        box('black',42.89,4.08*s,2.6,3.8,1.64,4.11,.38)
        tube('steel',(43,4.6*s,2.5),1.18,5.24,2,12)
        bolt((43,4.6*s,5.11),Z,.71)
        box('tundra',32,3.29*s,4.56,13.18,2.41,1.81,.33)
        for j in range(6):louver(27.56+j*1.61,4.51,4.53,s,'brass',1.19)
        slot(24,4.68,2.71,s,.56)
    box('gun',29.1,0,.52,14.2,2.26,1.41,.34)
    for s in sides:
        begin('chasm','vent_l' if s<0 else 'vent_r')
        y=s*5.46
        station(m,[(42.03,s*4.84,2.52,2.4,3.63,.61),(44.37,y,2.51,2.62,5.49,.74),(53.8,y,2.54,2.73,5.62,.55),(59.8,y,2.93,2.37,2.83,.68)],'Heat sink')
        wing('Strake','tundra',[(44.22,.65),(53.47,.5),(58,2.15),(55,4.9),(44.6,4.8)],6.69,s,.34)
        for j in range(6):
            x=46.03+j*1.4
            box('black',x,s*7.01,2.58,.94,.26,3.06,.1,(24,0,0))
            box(c,x,s*7.15,2.58,.44,.13,2.42,rot=(24,0,0))
        slot(55.96,6.99,2.85,s,.56)
        beam('Hoarfrost',c,(44.4,y,5.11),(53.4,y,5.27),.29,.2,8)
        for j in range(4):
            box('gun',45.39+j*2.51,y,5.18,.42,2.67,.71,.09)
    pack1(i);pack3(i);slide(i)
    start('chasm_shard')
    shape('Ice nine','tundra',[[polar((x,0,0),r,j*60+a) for j in range(6)] for x,r,a in [(-10,.25,10),(-4,2.7,10),(-1,3.2,22),(10,.09,31)]])
    for j in range(3):
        a=120*j+22
        beam('Sheen','pulse',polar((-7,0,0),1.31,a-10),polar((-1,0,0),3.03,a),.11,.36,5)
        beam('Sheen','pulse',polar((-1,0,0),3.03,a),polar((8,0,0),.56,a+8),.36,.12,5)


def hinge(a):return add((44,0,2.5),spin((0,0,5),(0,0,a)))
def bellvine():
    i=2;chassis(i);saddle()
    m=COAT[i];c=LAMP[i]
    conduit(i,19.41,41.45,5.37,7.79)
    sight(i,33,6.01)
    arc('brass',(41.23,0,2.5),4.84,2.55,2.81,18,lip=.39)
    arc('black',(43.09,0,2.5),4.91,2.84,1.61,18)
    arc(c,(44.01,0,2.5),4.41,3.51,.46,18)
    for s in sides:
        for j in range(5):
            x=22.68+3.16*j
            wing('Leaf','brass' if j%2 else 'patina',[(x-1,.16),(x+1.06,.47),(x+2.28,2.19),(x+.01,1.73)],2.73,s,.44)
            rivet((x+.61,s*3.17,1.04),mul(Y,s),'black')
        # Crimson lacquer filament accents on the spine.
        wire('brass',[(21,s*1.68,5.63),(23,s*2.14,7.38),(29,s*2.21,7.38),(31,s*1.46,6.51)],.24,7)
        wire('patina',[(35.1,s*1.31,6.17),(38.76,s*2.14,7.62),(41.4,s*1.7,6.68)],.33,7)
    for j,a in enumerate([60,180,300]):
        p=hinge(a);axis=spin(Y,(0,0,a))
        beam('Pivot','steel',add(p,mul(axis,-2.51)),add(p,mul(axis,2.51)),1.41,1.41,12)
        for s in sides:
            bolt(add(p,mul(axis,s*2.51)),mul(axis,s),.78,'brass')
    for j,a in enumerate([60,180,300]):
        p=hinge(a)
        start('bellvine_petal'+str(j),lambda v:add(p,spin(v,(0,0,a))))
        tube('gun',(0,0,0),1.58,3.89,1,12)
        station(m,[(0,0,.11,3.36,1.76,.51),(5,0,.87,6.11,2.74,.64),(9,0,.95,6.63,2.32,.67),(15,0,.57,4.37,1.81,.43),(19,0,-.32,.81,.72,.23)],'Sepal')
        station('brass',[(.48,0,.72,1.18,1.09,.26),(5.3,0,2.23,3.84,1.15,.41),(10,0,2.01,3.07,.96,.28),(17.74,0,.21,.53,.64,.21)],'Petiole')
        station(c,[(2.54,0,1.73,.57,.62,.13),(5.84,0,2.8,1.33,.73,.27),(9.33,0,2.65,1.14,.45,.14),(15.61,0,.93,.49,.59,.16)],'Filament')
        for s in sides:
            for k in range(3):
                x=5.13+2.67*k;y=2.58-.14*k;z=1.62-.073*k
                beam('Vein','patina',(x,s*1.46,z+.49),(x+2,s*y,z),.38,.23,6)
                beam('Thorn','ivory',(x+.22,s*y,z-.13),(x+2.71,s*(y+1.16),z+.57),.59,.06,7)
            wire('brass',[(3,s*1.61,-.01),(7,s*2.83,.14),(11.19,s*2.53,.23),(17.61,s*.78,-.17)],.22,6)
    slide(i);pack0(i)
    for s in sides:
        wire('brass',[(10.08,s*2.15,-4.15),(10.15,s*2.36,-8.8),(11.35,s*2.34,-13.77)],.12,6)
    start('bellvine_seed')
    shape('Anther','patina',[[polar((x,0,0),r,j*45+a) for j in range(8)] for x,r,a in [(-7,.48,0),(-4,4.48,0),(.22,5.41,13),(4,4.11,22),(7.5,.13,27)]])
    for j in range(5):
        a=j*72
        shape('Seed vane','brass',[[polar((x,0,0),r+h,a+d+b) for h,b in ((-.7,-12),(.6,0),(-.7,12))] for x,r,d in [(-6,2,0),(-2,6.16,8),(.81,6.31,14),(5.5,2.67,18)]])
        beam('Pollen','pulse',polar((-5.1,0,0),2.81,a-22),polar((.22,0,0),5.69,a-27),.31,.87,6)
        beam('Pollen','pulse',polar((.22,0,0),5.69,a-27),polar((5.8,0,0),2.08,a-32),.87,.27,6)
def krait():
    i=3;chassis(i);saddle()
    m=COAT[i];c=LAMP[i]
    conduit(i,19.6,47.82,5.61,7.98)
    sight(i,39,6.66)
    tube('black',(56.41,0,2.5),2.68,18.18,0,20)
    nozzle(i,75,0,3.28,11)
    for x in [47.71,64.48]:
        arc('steel',(x,0,2.5),4.12,2.5,3.21,16,lip=.18)
        arc(m,(x,0,2.5),4.32,4.01,1.49,16,lip=.16)
    for s in sides:
        # Canted voltage monitor and floating rails.
        y=s*4.23
        box('gun',22.68,y,3.68,4.49,4.29,6.97,.63)
        dial((19.79,s*4.56,4.61),1.61,c,42 if s==1 else 110)
        box(m,22.8,y,7.01,4.34,4.01,1.22,.28)
        for x in [22.58,37.42]:
            box('steel',x,3.04*s,4.06,2.13,1.48,3.42,.34)
            tube('gun',(x+1.97,s*3.52,4.3),.84,5.37)
            tube('brass',(x+3.84,s*3.52,4.3),.92,1.21)
        wire('black',[(23.71,s*5.21,1.45),(26.1,s*4.56,-1.24),(28.51,s*3.48,-.89),(31.91,s*2.34,.11)],.48,8)
        for j in range(4):
            x=40.1+1.8*j
            box('brass',x,s*2.94,3.57,.54,.93,4.44,rot=(13,0,0))
    begin('krait','rotor')
    arc('black',(56,0,2.5),3.41,2.42,14.21,16,lip=.23)
    for j in range(6):
        a=j*60
        path=[polar((49.8+k*1.48,0,2.5),4.4,a+k*9) for k in range(9)]
        wire('brass',path,.56,7)
        for p in [path[0],path[-1]]:
            tube('steel',p,.88,1.27,0,8)
            tube(c,p,.54,1.49,0,8)
        wire(c,[polar((49.7+k*1.52,0,2.5),3.51,a+30+k*9) for k in range(9)],.34,6)
    for x in (50.37,56.22,61.62):
        arc(m,(x,0,2.5),4.65,3.24,1.21,18,lip=.21)
    for s in sides:
        start('krait_fin_l' if s<0 else 'krait_fin_r',lambda p:add(p,(0,0,1.93)))
        y=s*5.18
        station(m,[(28,y,4.38,2.13,4.68,.43),(30.26,y,4.41,3.51,6.12,.61),(43.24,y,4.65,3.13,6.04,.63),(47.5,y,3.77,2.69,3.04,.39)],'Accumulator')
        for x in (28.7,42.4):
            tube('gun',(x,s*3.69,4.28),1.08,4.02,1,10)
            tube('brass',(x,s*5.37,4.28),1.36,3.57,1,12)
            tube(c,(x,s*7.19,4.28),.89,.28,1,10)
        for j in range(6):
            x=31+j*1.73
            box('black',x,y,6.86,1.27,4.01,2.64,.22,rot=(-17,0,0))
            box('brass',x+.18,y,7.96,.61,4.26,1.91,.19,rot=(-17,0,0))
            box(c,x+.49,y,8.79,.39,3.37,.86,.14,rot=(-17,0,0))
            box('gun',x,s*6.76,4.12,1.38,.63,2.85,.18,rot=(9,0,0))
            box(c,x,s*7.05,4.09,.53,.14,2.21,rot=(9,0,0))
    slide(i);pack2(i)


def build():
    library.clear()
    sundog();chasm();bellvine();krait()
def pivot(k):
    if k=='sundog_rotor':return (43,0,2.5)
    if k=='krait_rotor':return (56,0,2.5)
    if k.startswith('chasm_vent'):return (43,-4.6 if k.endswith('l') else 4.6,2.5)
    if k.startswith('bellvine_petal'):return hinge(60+120*int(k[-1]))
    return A
def around(k,r):
    q=pivot(k)
    return k,sub(q,spin(q,r)),r,1
def flower(a,pitch):
    x,y,z=[spin(spin(spin(e,(0,0,-a)),(pitch,0,0)),(0,0,a)) for e in (X,Y,Z)]
    return tuple(map(math.degrees,(math.asin(x[2]),math.atan2(x[1],x[0]),math.atan2(-y[2],z[2]))))
def locations(i,kick=0,t=0,full=True,pump=0,turn=0,eject=0):
    n=RIGS[i]
    yield n+'_frame',A,A,1
    p,r,show=magazine(t,i)
    yield n+'_mag',p,r,1 if show else 0
    yield n+'_action',(-(4.6,4.9,4.4,5.6)[i]*kick,0,0),A,1
    if i==0:
        yield around('sundog_rotor',(0,0,90*turn))
        yield 'sundog_sleeve',(-3.6*kick,0,0),A,1
    if i==1:
        yield 'chasm_cradle',(-6.4*pump,0,0),A,1
        for s in sides:yield around('chasm_vent_l' if s<0 else 'chasm_vent_r',(0,s*30*pump,0))
    if i==2:
        for j in range(3):yield around('bellvine_petal'+str(j),flower(60+j*120,32*pump))
        yield 'bellvine_seed',(50,0,2.5),A,.51*full
    if i==3:
        yield around('krait_rotor',(0,0,120*turn))
        for s in sides:
            v=kick if s<0 else pump
            yield 'krait_fin_l' if s<0 else 'krait_fin_r',(-4.5*v,s*1.9*v,0),A,1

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

