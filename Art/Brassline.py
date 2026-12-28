from BrassParts import *
import BrassParts as bp
from functools import lru_cache
A=(0,0,0)
RIGS=('bobbin','ratchet','accord','shrike')
TIPS=[(x,0,2.5)for x in [73,66,76,34]]
PIN=[(0,-3.15,0)]*4
SUPPORT=[('cradle',(32,-8.415,-4.86)),('cradle',(32,-8.51,-5.495)),('cradle',(32,-8.415,-4.86)),('pair',(-5.88,-7.18,-7.93))]
ANGLES=[A,A,A,A]
LOADS=[('load',(8.42,-5.18,-11.98)),('box',(12,-14.38,-17.05)),('box',(12,-14.38,-17.05)),('load',(-4.8,-5.8,-15.31))]
LAMP=('violet','fire','mint','coral')
COAT=('iris','umber','tidal','saffron')
PALETTE.update({k:tuple(bytes.fromhex(v)) for k,v in dict(brass='c38140',steel='89949c',silver='cedee7',violet='db9bff',fire='ffad49',mint='51f5b2',coral='ff705c',pulse='ff2951',iris='5d457d',umber='ae4526',tidal='146464',saffron='e7a52e',ivory='e6d9c5',grape='593d78',patina='368d91',tundra='5985b7').items()})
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
        # Contour of the backstrap and chip-resistant grip ridges
        for j in range(6):
            x,z=-2.66-j*.32,-3.12-1.09*j
            box('black',x,s*2.326,z,1.87,.054,.39,rot=(9,0,0))
            box(m,x-.72,s*2.37,z-.095,.16,.038,.34,rot=(9,0,0))
def saddle():
    box('black',37.52,0,-2.255,16.33,5.36,1.87,.53,label='Forearm block')
    for j in range(7):box('gun',31.28+j*2.1,0,-3.23,.93,5.13,.61,.18)
def magazine(t,i=1):
    d=smooth(.16,.4,t)*(1-smooth(.46,.7,t));h=sin(pi*d)
    return (-4*d-4*h,2*d+(3 if t<.43 else -4)*h+14*d**3,-32*d),(-20*d,(16 if t<.43 else -19)*h,5*d-14*h),d<.96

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

# Heirloom ceramics and line-specific fittings.
def scratch(x,y,z,s,length,tilt=13):
    for j in range(3):
        box(('steel','black','steel')[j],x+j*.31,s*(y+.009*j),z-j*.041,length*(1-.36*j),.106,.048,rot=(tilt,0,0),label='Enamel chip')
def studs(x,y,z,w,d,s):
    for a in sides:
        for b in sides:bolt((x+a*w,s*y,z+b*d),mul(Y,s),.225)
def tab(m,o,x,y,z,s,n,lum):
    panel('Vent bezel',m,(x,s*y,z),X,Z,n*1.08+1.6,2.8,.32,.47)
    panel('Heat well','void',(x,s*(y+.16),z),X,Z,n*1.08+.56,2.24,.21,.35)
    for j in range(n):
        p=x+1.08*(j-(n-1)/2)
        box(o,p,(y+.29)*s,z,.68,.21,1.74,rot=(13,0,0),label='Vent')
        box(lum if j%3==0 else 'brass',p-.11,(y+.397)*s,z+.52,.68,.029,.24,rot=(13,0,0),label='Vent lip')
    for a in sides:slot(x+(n*.54+.72)*a,y+.005,z,s,.27)
def flute(x,x2,y,z,m,n,s):
    for j in range(n):
        p=mix((x,y*s,z),(x2,y*s,z),j/max(1,n-1))
        box(m,*p,.43,.196,1.05,rot=(-31,0,0),label='Rifle teeth')
def emblem(i,x,y,z,r,s):
    m=LAMP[i]
    tube('black',(x,y*s,z),r,.25,1,12,'Medallion')
    arc('brass',(x,(y+.13)*s,z),r*.99,r*.82,.19,16,axis=1)
    # guild marks at the receiver
    motifs=(
        [[(-.52,.58),(.52,.58),(0,.06)],[(0,-.06),(-.52,-.58),(.52,-.58)]],
        [[(-.52,.39),(.49,.4),(.44,.02),(-.23,-.17),(-.52,-.07)],[(-.22,-.57),(-.16,-.24),(.15,-.15),(.48,-.57)]],
        [[(-.66,-.22),(-.46,.44),(-.13,.33),(-.28,-.22)],[(-.28,-.34),(.03,.26),(.3,.36),(.07,-.42)],[(.12,-.4),(.38,.42),(.63,.25),(.54,-.33)]],
        [[(-.58,.42),(.43,.11),(.57,-.45),(.08,-.16)],[(-.52,-.06),(-.06,-.27),(.11,-.58)]])
    for poly in motifs[i]:
        extrusion(m,[(x+r*a,z+r*b) for a,b in poly],(y+.171)*s,.19,1,.96,'Trade stamp')
def stock(i):
    m=COAT[i];light=LAMP[i];n=RIGS[i]
    x=(-22,-17.5,-21,-9.65)[i]
    for s in sides:
        wing('Yoke',m,[(-4.53,4.45),(-3.77,.43),(-.83,.24),(2.18,1.36),(1.94,4.45)],2.82,s,.28)
        slant('brass',-.88,3.111*s,3.45,4,.52,.81,.25,-17)
    # structural members differ between stock families
    if i==0:
        station('gun',[(x,0,2.1,5.3,8.34,.68),(-19.4,0,2.04,5.2,8,.74),(-16.1,0,4.41,5.21,3.71,.38),(-4.51,0,4.49,5.37,3.89,.55)],'Split comb')
        for s in sides:
            beam('Chevron','brass',(x,s*2.05,-1.71),(-5.1,s*1.84,2.2),.54,.73,9)
            wing('Spine','iris',[(x,6.7),(x+1,3.1),(-9,3.14),(-6.21,6.4),(-13,7)],2.56,s)
            flute(-18.81,-14.5,2.9,4.31,'black',7,s)
            box('ivory',-14,2.88*s,5.61,11.2,.14,.67,rot=(-1,0,0),label='Bone inlay')
            scratch(-13,2.953,5.6,s,1.28)
            for j in range(3):box('gun',-17+j*3,s*1.83,.56+j*.64,.69,.82,4,.12,rot=(-25,0,0),label='Brace')
    elif i==1:
        # Bottom beam, two telescoping sprung rails and a high cheek riser
        for s in sides:
            for z in (1.33,4.58):
                beam('Sleeve','gun',(x+1,s*1.8,z-1),(-6,s*1.8,z),.81,.79,10)
                for j in range(5):
                    tube('brass' if j==0 else 'steel',(-15.5+j*.96,1.8*s,z-.93+j*.1),.98,.37,0,10)
            beam('Low bracing',m,(x,1.5*s,-1.63),(-6.8,s*1.5,1.23),.74,.91,7)
        station(m,[(x,0,5.1,6,2.9,.53),(-14.6,0,5.2,5.92,2.94,.53),(-10.41,0,5.96,4.97,1.41,.28),(-5,0,6,5.2,1.76,.39)],'Bakelite')
        box('gun',x+.51,0,2.03,2.29,5.72,8.49,.56)
    elif i==2:
        station('gun',[(x,0,2.3,6.5,8.8,.69),(-19,0,2.25,6.91,8.65,.72),(-14,0,2.84,6.63,7.54,.75),(-8.1,0,2.14,4.43,5.35,.57),(-4.61,0,3.34,4.62,4.48,.53)],'Reservoir')
        for s in sides:
            wing('Pad',m,[(-21.5,5.8),(-20,-1.89),(-17.6,-1.22),(-13.1,1.2),(-12.5,5.4),(-13.5,6.17)],3.21,s,.41)
            emblem(2,-17.02,3.64,2.61,2.33,s)
            slant('ivory',-21,3.616*s,4.09,3,.68,2,.36,-14)
            slot(-13.75,3.62,4.45,s,.48)
        box('black',-17,0,6.63,8.63,6.21,1.56,.43,label='Shoulder pad')
        for j in range(4):box('gun',-19.7+1.5*j,0,7.29,.76,5.93,.51,.13)
    else:
        station(m,[(-10.14,0,3.88,6.12,5.34,.95),(-9.2,0,3.62,6.48,6.49,1.04),(-5.41,0,3.58,6.41,6.66,.92),(-3.52,0,4.52,5.87,4.58,.68)],'Pistol aft')
        for s in sides:
            for j in range(3):
                box('gun',-9.67+j*.69,s*3.08,4.93,.48,.7,3.39,.13,(14,0,0),'Slide grip')
    if i!=3:
        bumper(x-.73,0,1.45,5.83,9.42,('ivory','gun','steel')[i])
        for s in sides:
            slot(x-.08,2.88,2.77,s,.42)
            scratch(x-.71,2.924,1,s,.79)
        box('gun',-6.18,0,5.05,6.29,5.17,3.11,.36)
    # Back plate instruments have blanked recesses, raised jewels and worn corner edges
    if i in (0,2):
        dial((x-1.9,0,3.55),2.22,light,141 if i==0 else 50)
        faceplate(x-1.8,0,-.12,4.1,1.91,light,('02','07','60','01')[i],.54)
    elif i==1:
        faceplate(x-1.9,0,3.42,4.73,2.9,light,'12',.82)
        for s in sides:box('brass',x-1.97,.98*s,.57,.23,1.4,.79,.12)
    else:
        tube('gun',(x-.77,0,3.99),2.68,.99,0,16)
        arc('brass',(x-1.18,0,3.99),2.51,2.13,.33,16,lip=.09)
        tube('black',(x-1.24,0,3.99),1.91,.46,0,12)
        for j in range(3):
            arc(light,(x-1.44,0,3.99),1.72,1.42,.16,5,a=120*j+18,b=120*j+102)
        number('silver',x-1.464,0,3.97,'1',.95)
    # Common rear housing. Central shutter is free to slide inside guide sleeves
    station(m,[(-6.3,0,5.31,5.12,3.04,.59),(-1,0,5.28,6.26,3.46,.71),(4.15,0,5.07,6.13,3.42,.61)],'Closure')
    for s in sides:
        box('gun',10.74,s*2.6,4.84,8.69,1.01,.88,.16,label='Slide track')
        box('gun',10.91,s*2.56,.8,8.73,1.01,1.07,.18,label='Bottom rail')
        box('steel',18.12,s*2.23,2.53,2.21,2.1,6.12,.4,label='Neck')
        if not (i==2 and s<0):
            wing('Lug',m,[(15.38,.37),(16.04,5.65),(19.01,5.65),(20.17,3.39),(19.21,.41)],3.28,s,.4)
            emblem(i,17.7,3.7,3.07,1.37,s)
        box('black',-.33,s*3.042,5.32,4.75,.29,1.72,.17,label='Serial')
        scale('steel',-1.9,s*3.214,4.95,9,.39,1,.13)
        scratch(.32,3.187,6.07,s,.98)
    box('black',14,0,2.6,9.91,4.49,3.94,.28,label='Bolt well')
    box('gun',18,0,3.12,3.13,6.24,4.51,.56,label='Feed throat')


def sights(i):
    n=RIGS[i];m=COAT[i];c=LAMP[i]
    x=(-4.24,-2.38,-5.25,-3.11)[i];z=11
    # Continuous slots above the receiver with a clear axial ray.
    box('black',x,0,6.73,6.76,4.46,1.23,.25,label='Dovetail')
    shoe(x,5.06)
    if i==0:
        # Etched range tunnel with falloff along the upper half
        arc('gun',(x,0,z),3.18,2.52,5.48,24,lip=.24)
        for k in (-2.72,2.72):
            arc('brass',(x+k,0,z),3.21,2.43,.51,24,lip=.12)
            arc('black',(x+k*1.09,0,z),3.01,2.21,.36,24)
        for j in range(24):
            a=15*j
            box('ivory' if j%3 else c,*polar((x-3.17,0,z),2.63,a),.12,.46 if not j%3 else .27,.104,rot=(0,0,-a),label='Diopter')
        for s in sides:
            tube('black',(x,s*3.34,z),1.71,1.13,1,16)
            arc('steel',(x,s*3.88,z),1.62,.85,.41,16,1,lip=.09)
            slot(x,4.02,z,s,.73)
            for j in range(12):
                p=polar((x,s*3.38,z),1.71,j*30,axis=1)
                box('gun',*p,.22,.67,.26,rot=(j*30,0,0),label='Knurl')
        box('gun',x,0,8.39,5.23,5.41,1.07,.23,label='Axis saddle')
    elif i==1:
        for s in sides:
            sweep('Hook',m,[(x,y*s,z0)for y,z0 in [(1.74,8),(3,8),(3.6,12.57),(3.22,13.08),(2.2,12.63),(1.51,10)]],[(-1.86,.88),(-1.66,1),(1.78,1)],X)
            panel('Dark blade','void',(x-1.89,2.29*s,10.26),Y,Z,1.1,3.44,.13,.22)
            for j in range(2):
                box(c,x-1.973,(2.34+j*.2)*s,10.38+j*.82,.14,.79,.24,label='Buckhorn')
            bolt((x-1.93,2.33*s,9.12),(-1,0,0),.32)
        faceplate(x-2.21,0,8.24,3.95,1.51,c,'44',.53)
        for s in sides:
            box('gun',x-2.09,1.76*s,8.18,.66,1.1,1.64,.16,label='Bezel')
            box('ivory',x-2.42,1.76*s,8.21,.084,.62,.31,label='Ticks')
    elif i==2:
        # Paired inward braces, top crown and on-axis contrast marks
        for s in sides:
            p=(x,s*3.27,8.26);q=(x,s*1.06,13.51)
            beam('Tripod',m,p,q,.81,.63,8)
            beam('Frost','ivory',add(p,(-.68,0,0)),add(q,(-.52,0,0)),.18,.11)
            box('black',x,3.1*s,8.46,2.21,1.26,1.93,.27)
            box('brass',x-1.07,s*3.14,8.39,.26,1,1.24,.09)
            box(c,x-.72,s*1.91,11,.31,.78,.22)
        dpad('Canopy rack','gun',(x,0,13.35),Y,Z,3.22,3.07,1.06,.3)
        box(c,x-1.59,0,13.11,.18,.26,.77)
        scale('brass',x-2.23,-1.8,7.32,13,.3,0,.12)
    else:
        # Low split prongs. Pistol crown contrasts acid-salmon lamp with black notch
        for s in sides:
            box(m,x,2.03*s,9.38,2.64,2.35,3.84,.42,rot=(0,0,-11*s),label='Folded blade')
            box('black',x-1.32,2.19*s,10.29,.31,1.84,1.57,.086,label='Peep')
            tube(c,(x-1.51,2.19*s,10.46),.47,.22,0,10)
            box('steel',x-1.32,1.83*s,8.81,.15,1.53,.14)
    q=(62,55,65,29)[i]
    foot=(4.62,5.23,5.1,5.84)[i]
    station('black',[(q-1.41,0,foot+1,2.55,3.32,.35),(q+1.23,0,foot+1,2.44,3.47,.35)],'Front saddle')
    station('gun',[(q-.83,0,8.26,1.88,3.75,.31),(q+.67,0,8.16,1.34,3.53,.29)],'Tower')
    box('void',q-.22,0,9.48,1.68,1.13,1.78,.13)
    box(c,q-.99,0,10.16,.37,.62,.79,.075,label='Aim blade')
    for s in sides:
        box(m,q,1.2*s,7.18,2.14,.54,2.29,.14,rot=(0,0,-17*s))
        rivet((q-1.09,1.36*s,7.28),(-1,0,0))
def action(i):
    m=COAT[i];c=LAMP[i];n=RIGS[i]
    begin(n,'action')
    station('gun',[(7.48,0,2.57,5.9,2.54,.47),(9.19,0,2.57,6.23,3.18,.44),(15.16,0,2.57,6.39,3.24,.47),(16.66,0,2.57,5.8,2.67,.51)],'Shuttle')
    for s in sides:
        panel('Side slab','steel',(11.91,s*3.14,2.71),X,Z,7.78,2.73,.32,.45)
        panel('Chase','black',(11.9,s*3.33,2.68),X,Z,6.83,1.99,.22,.42)
        if i!=2 or s>0:
            box('brass',11.65,s*3.54,2.63,5.91,.48,1.53,.16)
            flute(10,13.82,3.81,2.67,'black',6,s)
            box(c,14.31,s*3.87,2.64,.31,.27,1.37)
        if s>0:
            tube('gun',(9.65,5.4,2.43),.73,3.22,1,10)
            if i==0:
                beam('Lever','steel',(9.65,6.94,2.43),(9.65,8.97,.83),.56,.83)
                tube('black',(9.65,9.32,.61),1.32,1.87,1,10)
                arc(m,(9.65,9.37,.61),1.43,.95,.64,10,1,lip=.12)
            else:
                box(m,9.43,6.78,2.51,3.57,1.17,1.97,.23)
                slot(9.38,7.4,2.45,1,.59)
    begin(n,'trigger')
    tube('brass',(2.5,0,.5),.58,3.94,1)
    beam('Pull','steel',(2.58,0,.57),(2.08,0,-2.21),.38,.33)
    beam('Lever','black',(2.08,0,-2.21),(2.94,0,-3.59),.355,.31)
    for s in sides:box(m,2.48,s*.29,-2.87,.25,.12,1.41,rot=(-32,0,0))
def muzzle(i,r,bore,x0):
    x=TIPS[i][0];c=LAMP[i];m=COAT[i]
    arc('black',((x+x0)*.5,0,2.5),r-.31,bore,x-x0,20)
    arc('steel',(x-.41,0,2.5),r+.07,bore+.14,.795,20,lip=.16)
    arc('gun',(x-5.3,0,2.5),r-.05,r-.58,2.61,16,lip=.13)
    for j in range((3,5,4,6)[i]):
        n=(3,5,4,6)[i];a=360*j/n
        arc(m,(x-2.74,0,2.5),r+.22,r-.46,3.76,6,a=a+4,b=a+360/n-4,lip=.15)
        arc('void',(x-2.78,0,2.5),r+.24,r+.1,2.68,3,a=a+9,b=a+360/n-9)
        arc(c,(x-3.55,0,2.5),r+.26,r+.09,.46,3,a=a+11,b=a+360/n-11)
    arc('brass',(x-6.6,0,2.5),r+.15,r-.56,.74,20)


def stockmag(i):
    n=RIGS[i];m=COAT[i];c=LAMP[i]
    if i==2:start(n+'_mag',lambda p:add(p,(0,0,.41)))
    else:begin(n,'mag')
    if i==0:
        station('black',[(7.58,0,-3.18,4.13,4.82,.51),(10.6,0,-3.22,4.54,5.01,.62),(13.41,0,-3.18,4.21,4.95,.55)],'Follower')
        shape('Curve','gun',[[(x,y,z)for x,y in rounded(mx,0,6.04,4.26,.56)]for z,mx in [(-16.78,12.33),(-12,11.22),(-8,10.84),(-3,10.64)]])
        box(m,12.42,0,-17.04,7.69,4.72,1.74,.42,label='Shock pad')
        box('black',12.42,0,-17.99,7.97,4.61,.76,.17)
        for s in sides:
            wing('Counter','black',[(9.74,-4.71),(11.98,-4.72),(13.52,-14.61),(11.22,-14.68)],2.18,s,.27)
            for j in range(7):
                box(c if j<2 else 'brass',10.99+j*.198,s*2.46,-5.68-j*1.31,1.26,.13,.53,rot=(6,0,0))
            for j in range(3):box('steel',12.61-j*.203,2.21*s,-15.7+j*.56,5.28,.31,.21)
            box('ivory',12.36,s*2.41,-17.09,5,.14,.54)
    elif i==1:
        # Barrel-shaped magazine with opposed handles. Keep the maintenance pads on the flanks.
        box('gun',12.5,0,-3.71,10.64,5.31,5.66,.48)
        tube('black',(12.22,0,-9.23),5.91,12.53,1,20)
        for j in range(18):
            a=j*20
            box('gun',*polar((12.22,0,-9.23),5.92,a,axis=1),.52,10.72,1.48,.12,(a,0,0),'Fluted drum')
        for s in sides:
            tube(m,(12.22,5.84*s,-9.23),6.25,1.24,1,20)
            arc('steel',(12.22,6.46*s,-9.23),5.98,5.38,.4,20,1,lip=.09)
            tube('gun',(12.22,6.45*s,-9.23),4.81,.26,1,20)
            for j in range(8):
                a=45*j
                arc('black',(12.22,s*6.63,-9.23),4.69,3.07,.19,3,1,a-19,a+19)
                tube(c if j==0 else 'brass',polar((12.22,s*6.76,-9.23),3.74,a,axis=1),.54,.25,1,8)
                rivet(polar((12.22,s*6.53,-9.23),5.14,a,axis=1),mul(Y,s))
            emblem(i,12.22,6.675,-9.23,2.66,s)
    elif i==2:
        box('gun',12.55,0,-3,9.43,5.38,4.61,.39)
        station('gun',[(6.39,0,-9.72,12.04,10.22,.78),(7.24,0,-9.53,13.38,11.41,.96),(16.88,0,-9.43,13.27,11.61,.84),(18.36,0,-9.63,12.33,10.07,.76)],'Feed pack')
        box('black',12.34,0,-4.71,12.26,13.13,1.3,.33,label='Seal')
        box('black',12.31,0,-14.84,11.56,13.11,.87,.32,label='Shoe')
        for s in sides:
            panel('Ceramic',m,(12.24,s*6.63,-9.92),X,Z,10.89,8.17,.36,.82)
            panel('Canvas','black',(12.24,s*6.8,-9.82),X,Z,7.19,6.14,.31,.82)
            for x in [8.04,16.52]:
                box('steel',x,s*6.59,-9.36,.87,1.04,10.41,.27,label='Tensioner')
                slot(x,7.12,-6.41,s,.35)
            emblem(i,12.28,7.02,-9.83,2.56,s)
            if s==1:
                for j in range(4):box('gun',6.45,2.51*j-3.87,-9.32,.71,1.64,7,.21,label='Slab')
    else:
        station('black',[(-7.38,0,-12.96,4.31,1.9,.32),(-6.46,0,-12.81,4.92,2.3,.44),(-1.14,0,-12.81,4.52,2.24,.47)],'Boot')
        box(m,-4.46,0,-14.33,6.81,4.78,1.88,.41)
        box('gun',-4.44,0,-15.23,6.54,4.46,1.1,.18)
        box('gun',-3.62,0,-8.93,3.37,3.15,7.01,.57,(-14,0,0),'Insert')
        for s in sides:
            slant('black',-6.32,s*2.41,-14.4,4,.83,1.07,.49)
            tube(c,(-7.84,.85*s,-14.29),.34,.31,0,8)
def bobbin():
    station('gun',[(17.48,0,2.48,6.41,5.29,.59),(22.54,0,2.28,6.33,6.14,.89),(26.24,0,2.4,4.86,5.46,.91),(39.76,0,2.4,4.93,5.43,.88)],'Glass strand')
    saddle()
    tube('black',(50.7,0,2.5),1.93,31.31,0,16)
    for s in sides:
        wing('Wing','iris',[(20.3,4.96),(21.14,.07),(27.06,-.39),(35.82,.29),(40.36,4.13),(33.53,5.16)],2.68,s,.28)
        tab('brass','gun',25.12,3.11,2.36,s,6,'violet')
        scratch(28,2.924,4.42,s,1.41)
        # Two loose guide strings connect the fabricator to the flange
        for j in range(2):
            wire('brass' if j else 'silver',[(19.1,2.24*s,4.2),(23.8,1.53*s,5.83+j*.39),(30.31,1.21*s,5.91+j*.39),(36.51,1.32*s,4.4+j*.51)],.18)
    station('iris',[(21.3,0,5.42,5.19,1.53,.31),(25.5,0,5.63,4.71,1.91,.45),(29.51,0,5.63,3.31,1.51,.41)],'Cap')
    arc('gun',(40,0,2.5),4.19,1.52,3.46,14,lip=.18)
    arc('brass',(57.5,0,2.5),3.17,1.67,1.56,16,lip=.16)
    for j in range(6):
        a=60*j
        beam('Braid','gun',polar((56,0,2.5),2.44,a),polar((67,0,2.5),2.34,a),.35,.43)
        arc('ivory',(62,0,2.5),2.91,1.6,1.8,3,a=a-28,b=a+28)
    muzzle(0,2.34,1.31,64.6)
    begin('bobbin','spindle')
    arc('gun',(49.3,0,2.5),2.71,1.89,15.01,18)
    for x in (42.76,55.52):
        arc('iris',(x,0,2.5),4.17,2.38,1.6,20,lip=.21)
        arc('brass',(x+.51,0,2.5),4.24,3.13,.28,20)
    for k in range(4):
        a=k*90
        # Braided helix built as a swept cross section so the light wire actually wraps
        for j in range(3):
            rr=(3.5,3.32,3.19)[j];w=(.65,.36,.78)[j];o=(0,15,34)[j]
            shape('Winding',('brass','violet','iris')[j],[[polar((43+x*.874,0,2.5),rr+r,a+o+x*6.6+v,h) for r,v,h in [(-w,-4,0),(-w,4,0),(w,4,0),(w,-4,0)]] for x in range(15)])
        for x in (42.76,55.52):arc('violet',(x-.22,0,2.5),4.21,3.82,.6,4,a=a-16,b=a+16)
    begin('bobbin','shuttle')
    box('iris',36.42,0,6.01,9.67,5.41,2.12,.46,label='Thread guide')
    for s in sides:
        box('steel',36.62,1.88*s,6.96,8.02,.86,.57,.11)
        slant('black',33.41,2.69*s,6.03,6,1.01,1.13,.42,-28)
    faceplate(31.54,0,6.27,3.19,1.91,'violet','2')


def ratchet():
    station('black',[(16.66,0,2.44,6.12,5.07,.75),(18.72,0,2.67,7.14,6.79,.96),(23.25,0,2.47,6.24,6.51,.88),(26.66,0,2.5,6.07,5.53,.71)],'Throat')
    tube('gun',(36,0,2.5),2.42,24,0,16)
    tube('steel',(31,0,-.84),1.26,24.47,0,12)
    for s in sides:
        box('umber',21.41,s*3.25,2.89,6.36,1.28,5,.28)
        slot(20.42,3.89,4.12,s,.67)
        slant('black',21.2,3.9*s,2.76,3,1.04,3.09,.62,-21)
    for j in range(8):
        x=26.47+j*2.07
        arc('umber' if j%3==0 else 'black',(x,0,2.5),2.77,2.12,1.03,9,a=13,b=167,lip=.13)
    arc('gun',(44.14,0,2.5),3.19,1.79,1.96,16,lip=.24)
    arc('black',(52,0,2.5),2.37,1.92,17.91,16)
    arc('steel',(54.31,0,2.5),3.31,2.12,1.69,16,lip=.17)
    arc('gun',(57,0,2.5),3.27,2.02,3.68,16,lip=.17)
    muzzle(1,3.04,1.88,58.61)
    begin('ratchet','pump')
    station('black',[(29.86,0,-1.48,4.86,4.17,.83),(31.24,0,-1.45,5.59,4.81,.84),(41.6,0,-1.38,5.49,4.52,.82),(43.46,0,-1.39,5.72,4.89,.71)],'Racking cradle')
    for j in range(10):
        x=31.22+1.25*j
        arc('umber' if j in (0,9) else 'gun',(x,0,-1.48),2.94,2.43,.87,12,a=148,b=392,lip=.12)
    for s in sides:
        box('umber',36.91,s*2.43,-.65,14.67,1.04,1.89,.29)
        box('black',36.54,s*2.96,-.72,11.79,.19,.95,.084)
        box('brass',36.59,s*3.06,-.61,6.96,.12,.34)
        for j in range(3):box('fire' if j==0 else 'steel',31.97+j*.49,s*3.06,-.68,.23,.17,.61,rot=(-19,0,0))
        slot(42.33,3.03,-.66,s,.41)
        tube('steel',(28.13,s*2.23,-.11),.43,9.81,0,10)
    begin('ratchet','cam')
    arc('black',(49,0,2.5),3.54,2.311,8.76,16,lip=.24)
    for j in range(2):
        a=j*180
        arc('umber' if j==0 else 'brass',(49,0,2.5),4.24,3.31,6.86,9,a=a-88,b=a+88,lip=.18)
        for t in range(5):
            q=a+t*33-66
            arc('black',(49.2,0,2.5),4.38,4.05,4.32,4,a=q-8,b=q+8)
            arc('fire' if t==2 else 'steel',(49.19,0,2.5),4.43,4.26,3.61 if not j else 1.77,3,a=q-4,b=q+4)
        for t in range(1+2*j):
            tube('fire',(46.14,(-1 if j else 1)*4.28,(2.5+(t-j)*.74)),.27,.39,1,8)
    for x in [45.45,52.41]:
        arc('steel',(x,0,2.5),3.81,3.31,.71,16)
def accord():
    station('gun',[(18,0,2.51,6.12,6.16,.64),(23.41,0,2.71,7.58,6.36,.72),(26,0,2.71,7.48,6.51,.61),(30.8,0,2.18,5.11,5.67,.78),(44.11,0,2.49,5.52,5.38,.72)],'Machine bed')
    saddle()
    box('gun',36.7,0,-.98,12.61,4.83,1.36,.35,label='Runner')
    for s in sides:
        wing('Heatsink','tidal',[(19.32,1.25),(27.51,-.41),(30,1.54),(27.41,5.37),(20.11,5.94)],3.6,s,.47)
        tab('black','steel',24.06,4.15,3.14,s,5,'mint')
        scratch(24,4.027,.99,s,1.11)
        wire('steel',[(20.74,s*2.46,4.71),(24.47,s*2.49,7.44),(39.2,s*2.29,7.44),(44.13,s*2.15,4.26)],.49,8)
    box('black',31.55,0,7.45,15.34,5.41,1.78,.32,label='Carry handle')
    for j in range(8):box('gun',25.3+1.77*j,0,7.58,.94,5.84,1.81,.21)
    bp.transform=lambda p:add(p,(2.25,0,0))
    # Fold-over ammunition housing. Loader faces the player during the exchange.
    box('gun',12.02,-3.1,-.44,8.47,3.51,3.19,.33,label='Belt shoulder')
    box('black',12.56,-4.17,.87,8.21,2.33,6.69,.43)
    tube('gun',(18,-4.11,5),1.1,5.32,1,10)
    box('tidal',13,-5.5,-3.17,8.91,4.32,2.74,.35)
    tube('steel',(11.55,-5,1),1.08,8.13,0,12)
    for j in range(2):
        tube('gun',(8.87+j*6,-5.61,4.06),.67,2.52,1)
    bp.transform=lambda p:p
    tube('gun',(53,0,2.5),1.95,30,0,16)
    arc('gun',(64.27,0,2.5),2.14,1.44,11.77,14)
    for j,x in enumerate([43,46,49,52,55,58,61,64]):
        arc('tidal' if j in (0,3,6) else 'black',(x,0,2.5),3.46 if j in (0,6) else 3.21,1.82,1.32,12,lip=.16)
    for s in sides:
        wing('Heat guard','tidal',[(42,4.12),(43,.44),(60,.18),(62,1.73),(62,3.42),(59,4.16)],2.94,s,.31)
        tab('black','gun',51.94,3.31,2.21,s,13,'mint')
        for x in (43.44,60.23):slot(x,3.26,2.38,s,.49)
        tube('steel',(55,s*1.15,-.56),.48,24,0,9)
        wire('brass',[(42,s*2.3,4.51),(44,s*1.68,5.32),(59,s*1.58,5.38),(62,s*1.67,4.91)],.17)
    muzzle(2,2.76,1.47,67.78)
    begin('accord','belt')
    # Each linked round has a base, brass shoulder, dark link and flattened tip
    box('black',13,-7.56,-.86,2.4,.46,7.74,.13,label='Track')
    for j in range(4):
        z=-4.21+j*2.2
        tube('brass',(12.33,-7.78,z),.82,4.12,0,10)
        tube('steel',(10.21,-7.78,z),.87,.34,0,10)
        beam('Tracer','gun',(14.38,-7.78,z),(16.41,-7.78,z),.789,.26,10)
        tube('mint',(15.47,-7.78,z),.59,.37,0,10)
        box('gun',12.24,-7.83,z,1.47,2.21,1.94,.32,label='Link')
        box('steel',12.27,-8.95,z,.83,.13,1.38)
    begin('accord','roller')
    arc('black',(12.25,-5,1),1.66,.94,4.04,12)
    for j in range(6):
        arc('steel' if j%2 else 'brass',(12.25,-5,1),1.91,1.49,3.46,4,a=j*60-21,b=j*60+21)
    start('accord_cover',lambda p:add(p,(2.25,0,0)))
    box('tidal',13.12,-5.79,5.26,10.71,5.16,1.84,.32,label='Belt access')
    tube('black',(18,-6.15,5),1.17,5.17,1)
    slot(18,8.77,5, -1,.75)
    panel('Strip','black',(12.36,-5.82,6.14),X,Y,7.92,3.61,.41,.52)
    for j in range(4):box('brass',10+j*1.31,-5.78,6.35,.83,2.44,.21,rot=(0,24,0))
    box('mint',15.38,-5.82,6.34,.51,2.42,.17)
    box('gun',8.68,-7.65,4.13,2.13,1.76,3.29,.36)
    tube('steel',(8.62,-7.72,3.46),.59,2.31,1,8)


def shrike():
    # The cartridge's nose lives in the hollow muzzle. Two contracted flight planes stay on the gun.
    arc('black',(18.11,0,2.5),3.04,2.63,4.06,14)
    arc('gun',(22,0,2.5),3.49,2.56,4.47,16,lip=.26)
    arc('saffron',(24.86,0,2.5),3.63,2.55,2.78,16,lip=.21)
    for s in sides:
        tube('brass',(18,s*3,2.5),.86,5.73,2,10)
        box('black',19.48,s*3.38,2.61,3.07,1.27,4.37,.29)
        for j in range(2):tube('steel',(18,s*3,5.17-j*5.32),1.06,.53,2,9)
        box('saffron',12.08,s*2.73,6.04,9.16,1.29,1.36,.33)
        box('black',12.36,3.39*s,6.01,8.21,.09,.81)
        flute(9.77,15.25,3.45,6.01,'brass',6,s)
        for j in range(4):
            arc('silver' if j==0 else 'gun',(21.05+j*.98,0,2.5),3.83,3.24,.43,6,a=90*s-34,b=90*s+34)
    muzzle(3,3.41,2.58,25.33)
    for s in sides:
        begin('shrike','fin_l' if s<0 else 'fin_r')
        tube('gun',(18,s*3,2.5),1.12,3.31,2,10)
        wing('Swept flight rail','saffron',[(17.53,3.94),(18.19,.88),(23.43,-.05),(28.53,.64),(26.62,4.27),(23,5.03)],3.93,s,.69)
        wing('Carbon cheek','black',[(19,3.73),(19.81,1.03),(26.52,.91),(25.18,3.96)],4.61,s,.12)
        for j in range(4):
            box('coral' if j<2 else 'steel',20.46+j*1.39,4.73*s,2.36,.72,.28,2.32,.07,(24,0,0),'Vents')
        slot(18.41,4.56,2.58,s,.55)
        slot(26.68,4.55,1.41,s,.42)
    begin('shrike','rocket')
    beam('Heat jacket','gun',(-9.81,0,0),(5.71,0,0),1.33,1.87,10)
    beam('Nose','brass',(5.58,0,0),(9.62,0,0),1.96,1.61,10)
    beam('Tip','saffron',(9.54,0,0),(12,0,0),1.63,.26,10)
    tube('pulse',(6.16,0,0),2.02,.65,0,10)
    tube('black',(-9.71,0,0),1.81,2.16,0,10)
    tube('pulse',(-10.86,0,0),1.41,.28,0,10)
    for j in range(3):
        box('saffron',-6.79,*polar(A,1.7,120*j)[1:],6.29,1.51,.32,rot=(0,0,-120*j),label='Stabilizer')
def crown(i):
    m=COAT[i];c=LAMP[i]
    x=(-4.24,-2.38,-5.25,-3.11)[i]
    # Three hard anodized rails, slide catch and indexed crown are visible in the player's lower third.
    for s in sides:
        box('steel',x-1.15,s*2.3,7.11,3.91,.41,.28,.081,label='Elastic keeper')
        for j in range(3):
            bolt((x-.11+j*.87,2.58*s,7.23),mul(Y,s),.24)
        box('black',1.53,2.62*s,6.78,3.61,.42,.32,.075)
        for j in range(4):
            box('brass',.34+j*.68,2.63*s,6.94,.326,.36,.16,label='Latch grip')
        rivet((3.04,2.63*s,6.89),Z)
        # Three colored alignment strips angling into the breech
        wire('black',[(-4.48,s*2.86,5.59),(-2.92,s*3.2,6.26),(-.7,s*3.16,6.32),(1.63,s*3.02,6.16)],.17)
        wire('brass',[(-4.48,s*2.92,5.68),(-2.92,s*3.29,6.33),(-.7,s*3.24,6.4),(1.37,s*3.07,6.23)],.073)
    if i==0:
        # Split rear shroud with diamond zero stops and knurled elevation crown.
        for s in sides:
            wing('Tunnel brace','iris',[(-6.51,7.82),(-5.77,8.76),(-2.63,9.34),(-1.83,8.03),(-2.27,7.32)],2.47,s,.33)
            slot(-3.91,2.82,8.13,s,.36)
            arc('black',(x-.74,0,11),3.46,3.1,1.73,8,a=90*s-49,b=90*s+49,lip=.11)
            for j in range(4):
                a=90*s+(j-1.5)*17
                arc('steel',(x+.55,0,11),3.34,3.09,.73,2,a=a-5,b=a+5)
        tube('gun',(x-.49,0,14.71),1.07,1.29,2,12)
        tube('brass',(x-.49,0,15.26),1.21,.33,2,12)
        for j in range(12):
            box('black',*polar((x-.49,0,14.9),1.044,j*30,axis=2),.29,.31,.53,rot=(0,j*30,0),label='Knurl')
        # Long inlaid comb with winding count window
        station('black',[(-21.87,0,6.02,4.62,1.03,.34),(-19.23,0,6.32,4.87,1.31,.33),(-8.35,0,6.62,5.12,1.3,.33),(-6.19,0,6.71,4.87,1.23,.31)],'Bridle')
        for s in sides:
            box('brass',-13.89,1.86*s,7.12,12.35,.29,.27,.064,rot=(1.42,0,0),label='Inlay')
            for j in range(6):box('steel',-18+j*1.76,1.4*s,6.996+j*.039,.11,.45,.31,rot=(0,38*s,0))
        panel('Scale','gun',(-13.41,0,7.17),X,Y,11.23,2.26,.42,.46)
        panel('Visor','void',(-13.71,0,7.41),X,Y,9.16,1.67,.22,.46)
        for j in range(8):box(c if j<2 else 'iris',-16.92+.94*j,0,7.52,.59,1.16,.091,rot=(0,18,0),label='Round window')
        for q in [-19.8,-7.9]:bolt((q,0,7.12 if q>-10 else 6.91),Z,.38)
        faceplate(-7.45,0,7.91,3.64,1.47,'ivory','43',.45)
        # Diagonal pins provide a real frame attachment to the earlier thigh saddle
        for s in sides:beam('Stile','gun',(34,s*1.6,-2.18),(33,s*1.6,.66),.42,.54)
    elif i==1:
        # Stacked red enamel cheek brake, exposed screws and setting selector
        panel('Gasket','black',(-11.51,0,6.73),X,Y,12.05,4.57,.57,.49)
        for j in range(6):
            box('gun',-15.6+j*1.68,0,7.05,1.28,4.57,.54,.15,label='Cheek tread')
            box('brass' if j in (1,2) else 'black',-15.59+j*1.68,0,7.29,.71,3.18,.19,.05,label='Tick')
        for s in sides:
            panel('Striker','black',(-11.26,s*1.21,7.33),X,Y,7.34,1.05,.21,.14)
            for j in range(8):
                box('ivory' if j<6 else c,-13.48+j*.73,s*1.23,7.47,.38,.74,.12,rot=(0,34*s,0),label='Herringbone')
            tube('black',(x,s*2.92,9.19),1.07,1.71,1,10)
            arc('brass',(x,s*3.71,9.19),1.07,.49,.51,12,1,lip=.089)
            slot(x,3.84,9.19,s,.44)
            box('brass',x-1.74,2.89*s,12.06,.58,.75,.47,.08,label='Wear shoe')
            arc('black',(-6.9,s*2.28,5.4),1.08,.57,1.55,9,axis=1)
            tube('brass',(-6.9,s*2.97,5.4),.87,.42,1,12)
            slot(-6.9,3.24,5.4,s,.57)
            box('ivory',23.31,2.4*s,5.07,4.71,1.18,.77,.14)
            for j in range(3):box('black',22.45+j*.87,2.41*s,5.37,.43,1.21,.16,rot=(0,12,0))
    elif i==2:
        # Chevrons distinguish the feed direction even with alternate enamel.
        for s in sides:
            panel('Apron','steel',(-17.33,s*1.76,7.393),X,Y,5.99,.66,.22,.17)
            for j in range(4):
                box('brass' if j==0 else 'gun',-19.31+j*1.25,s*1.74,7.495,.61,.51,.138,rot=(0,25*s,0))
            wire('brass',[(-20.22,s*2.37,7.03),(-20.43,s*1.66,7.39),(-19.53,s*1.66,7.39)],.09)
        panel('Spine','black',(-17.15,0,7.417),X,Y,6.52,1.85,.22,.23)
        for j in range(3):
            for a in sides:
                box(c if j==2 else 'silver',-18.84+1.64*j,a*.43,7.543,.43,.99,.098,rot=(0,a*28,0),label='Feed arrow')
        # Stowed range ladder and exposed charging ribbon down the top of the box
        panel('Keeper','gun',(-10.56,0,6.4),X,Y,6.91,5.42,.92,.43)
        box('black',-10.58,0,6.87,6.49,4.12,.37,.074,label='Inlay')
        for j in range(6):
            box('brass' if j%3==1 else 'steel',-13.04+j*.91,0,7.05,.66,3.51,.27,.081,label='Band')
            box('black',-13.03+j*.91,.7,7.19,.59,.37,.086)
            box(c if j%2 else 'gun',-13.03+j*.92,-.74,7.19,.53,.57,.074)
        for s in sides:
            box('black',x-.54,s*3.31,8.17,2.01,1.44,1.88,.21,label='Ladder catch')
            slot(x,4.03,8.18,s,.64)
            wing('Fin','tidal',[(x-.8,7.8),(x+1.99,7.9),(x+.99,9.1),(x-.23,9.37)],3.21,s,.32)
            wire('steel',[(-7.23,s*2.31,7.24),(-6.97,s*3.51,9.08),(-5.22,s*3.33,9.08)],.17)
            flute(31.24,37.86,2.603,2.63,'steel',9,s)
        faceplate(-7.61,0,7.71,3.87,1.64,c,'45',.54)
        for s in sides:
            panel('Serial badge','black',(-9.18,s*2.13,6.91),X,Y,2.61,.79,.17,.11)
            for j in range(4):box('silver',-10+j*.52,s*2.16,7.04,.31,.62,.13,rot=(0,21,0))
            plateX=-14.17
            wire('brass',[(plateX,2.4*s,6.73),(-12.8,2.54*s,7.01),(-11.12,2.47*s,6.51)],.16)
            bolt((-13.11,s*2.29,6.94),Z,.23)
    else:
        # Folded ceramic shield visor, matching folded projectile scales
        panel('Screws','gun',(-7.53,0,6.41),X,Y,5.27,4.63,.69,.48)
        panel('Stamp','black',(-7.79,0,6.83),X,Y,3.87,3.49,.25,.34)
        for s in sides:
            bolt((-9.3,s*1.57,6.82),Z,.27)
            beam('Lock','steel',(-9.36,s*1.98,5.66),(-5.54,s*1.92,6.98),.26,.31,8)
            slot(-3.64,3.113,8.92,s,.44)
            wing('Radiator','gun',[(20.12,5.14),(20.24,6.03),(23.12,6.72),(26.17,5.36),(26,4.71)],1.96,s,.47)
            for j in range(4):
                box('brass',21.15+j*1.05,s*2.21,5.63,.42,.84,1.07,.094,(-18,0,0))
            tube('black',(-5.3,s*1.45,7.31),.56,.72,0,8)
            tube('steel',(-5.63,s*1.45,7.31),.39,.34,0,8)
        for j in range(3):
            q=-8.83+j*.97
            for s in sides:
                box('silver' if j!=1 else c,q,.54*s,6.97,.26,1.23,.21,rot=(0,19*s,0),label='Feather')
        for j in range(6):
            a=60*j+30
            tube('black',polar((-11.02,0,3.99),2.32,a),.31,.32,0,8)
            tube('silver',polar((-11.19,0,3.99),2.32,a),.19,.13,0,6)


def build():
    library.clear()
    for i,mount in enumerate((bobbin,ratchet,accord,shrike)):
        armor(i);stock(i);sights(i);crown(i);mount();action(i);stockmag(i)
def pivot(k):
    if k.endswith('_trigger'):return (2.5,0,.5)
    if k=='bobbin_spindle':return 48,0,2.5
    if k=='ratchet_cam':return 49,0,2.5
    if k=='accord_cover':return 20.25,0,5
    if k=='accord_roller':return 12.25,-5,1
    if k.startswith('shrike_fin'):return (18,-3 if k.endswith('l')else 3,2.5)
    return A
def around(k,r):
    q=pivot(k)
    return k,sub(q,spin(q,r)),r,1
def locations(i,kick=0,t=0,full=True,pump=0,turn=0,eject=0):
    n=RIGS[i]
    yield n+'_frame',A,A,1
    p,r,show=magazine(t,i)
    yield n+'_mag',p,r,int(show)
    yield n+'_action',(-(5.8,4.9,6.1,3.7)[i]*kick,0,0),A,1
    yield around(n+'_trigger',(-12*kick,0,0))
    if i==0:
        yield around('bobbin_spindle',(0,0,90*turn))
        yield 'bobbin_shuttle',(-4.8*pump,0,0),A,1
    if i==1:
        yield 'ratchet_pump',(-6.4*pump,0,0),A,1
        yield around('ratchet_cam',(0,0,180*turn))
    if i==2:
        dip=smooth(0,.2,t)*(1-smooth(.7,1,t))
        yield around('accord_cover',(-50*dip,0,0))
        yield around('accord_roller',(0,0,60*turn))
        yield 'accord_belt',(0,0,2.2*pump),A,int(show)
    if i==3:
        for s in sides:yield around('shrike_fin_l' if s<0 else 'shrike_fin_r',(0,s*34*pump,0))
        yield 'shrike_rocket',(21,0,2.5),A,int(full)
if __name__=='__main__':build();export()

