"""Nightglass • Shiver and Diadem. Coordinates in cm. Local +X follows the shot."""
from pathlib import Path
import sys
ART=Path(__file__).resolve().parent
if (ART/'Kiln.py').is_file():
    sys.path.insert(0,str(ART))
else:
    sys.path.insert(0,str(next(q/'Saved/Kiln/Runtime/Art' for q in ART.parents if (q/'Saved/Kiln/Runtime/Art/Kiln.py').is_file())))
sys.dont_write_bytecode=True
from KilnKit import *
from Kiln import stamp,serialized,plaque
DEST=ART.parent/'Content/Models'
ZERO=(0.,0.,0.)
PALETTE.update({k:tuple(bytes.fromhex(v)) for k,v in dict(
    night='14263e',abyss='0a1323',pearl='cadce2',veil='357899',boreal='44ecfe',
    basalt='272249',plum='773d78',ivory='f7e6be',aureate='d9a64d',ginger='a15932',petal='ff299a',
    coldFire='fffc8c').items()})

def gem(mat,p,r,height,axis=2,n=7,twist=0,elongate=1,label='Facet'):
    def ring(k,h,offset):
        vv=[]
        for i in range(n):
            v=polar(ZERO,r*k,360*i/n+twist+offset,h*height,axis)
            v=tuple(a*elongate if j==(1 if axis==0 else 0) else a for j,a in enumerate(v))
            vv.append(add(p,v))
        return vv
    shape(label,mat,[ring(.056,-.52,0),ring(1,.06,0),ring(.88,.23,0),ring(.42,.48,180/n)])

def crest(mat,base,tip,midwidth,side=Y,thick=1,curve=0,label='Carved leaf'):
    # A beveled, raised spine with a sharp recurved tip. No zero-area caps.
    d=sub(tip,base)
    lateral=unit(cross(d,side))
    normal=unit(cross(lateral,d))
    def rib(t,w,h,q):
        c=add(mix(base,tip,t),mul(lateral,q))
        return [add(c,add(mul(lateral,y*midwidth*w),mul(normal,x*h*thick))) for x,y in
                ((-.26,1),(-1,0),(-.27,-1),(.21,-1),(1,0),(.26,1))]
    shape(label,mat,[rib(0,.28,.48,0),rib(.21,.94,1,.11*curve),rib(.49,1,.81,.63*curve),
        rib(.79,.49,.43,curve),rib(1,.018,.035,0)])

def ruby_collar(p,r,rim,gem_mat,n=8,axis=0):
    arc(rim,p,r,r-.6,.92,24,axis,lip=.14)
    for j in range(n):
        a=360*j/n
        u=polar(p,r,a,0,axis)
        box(gem_mat,*u,.52,.27,.53,rot=(0,0,-a),label='Inlay')

def compass(p,r,tint,accent,count=12):
    # An open-back star dial facing the player's eye.
    x,y,z=p
    tube('black',(x+.38,y,z),r,1.12,0,20)
    tube('abyss',p,r*.92,.52,0,24)
    arc(tint,(x-.22,y,z),r*1.04,r*.88,.35,24,lip=.11)
    arc('steel',(x-.29,y,z),r*.74,r*.69,.19,20)
    for j in range(count):
        a=360*j/count+90
        box(accent if j%3==0 else tint,*polar(p,r*.792,a,-.41),.144,r*.18,.12,rot=(0,0,-a),label='Radial inlay')
    for j in range(4):
        a=90*j
        panel('Star',tint,polar(p,r*.38,a,-.34),sub(polar(ZERO,1,a),ZERO),polar(ZERO,1,a+90),r*.6,.24,.17,.068)
    gem(accent,(x-.53,y,z),r*.32,.62,0,8)

def shiver():
    n='shiver';p='night';q='pearl';l='boreal';m='veil'
    begin(n,'frame')
    spine('steel',l,2.62,True);plaque(2.76,q)
    station(p,[(-12.4,0,3.46,4.72,5.36,.86),(-6,0,3.2,5.95,6.5,.96),(15,0,3.2,5.93,6.48,.99),(25,0,2.35,6.15,5.46,1.22),(44,0,.59,4.2,2.7,.65),(53,0,.58,2.4,1.82,.71)],'Keel')
    # Optical keyhole, with luminous notches far enough out for an unobstructed bore.
    shoe(.6,5.3,6.84)
    arc(p,(0,0,11),4.32,3.39,2.8,8,lip=.23)
    arc('steel',(-1.44,0,11),4.16,3.47,.45,8,lip=.11)
    for j in range(4):
        a=j*90+45
        box(l,*polar((-1.69,0,11),3.65,a),.17,.36,.72,.05,(0,0,-a),'Diamond marks')
    compass((-12.53,0,3.46),2.66,q,l)
    for s in sides:
        # Negative-space shoulder blades and a two-layer set of service covers.
        extrusion(m,[(-4.6,2.61),(-1,4.8),(12.9,4.8),(24,1.38),(22.9,.13),(4.2,.48)],s*2.93,.59,draft=.97)
        extrusion(q,[(2.41,2.34),(4.59,3.78),(12.7,3.9),(22.75,1.21),(9.4,1.44)],3.21*s,.34,draft=.94)
        extrusion('steel',[(12.6,3.49),(15.23,4.51),(27.16,2.98),(31.2,.11),(21.6,.71)],s*3.04,.78,draft=.92)
        slant(p,17.5,s*3.46,2.39,7,1.1,1.95,.54,27)
        wire(l,[(14.9,3.5*s,4.08),(24.6,3.51*s,2.89),(29.8,3.48*s,.74)],.126,5)
        for x,z in [(4.,1.29),(15.12,2.83),(25.34,1.91)]:bolt((x,3.4*s,z),mul(Y,s),.36)
        # Splayed outriggers sweep away from the reload hand.
        wire('graph',[(20.5,s*2.3,.9),(29,s*7,-.7),(41,s*11,.5),(48,s*12,2.5)],1.19,8)
        wire(m,[(21.36,s*2.4,1.42),(30.46,s*7.21,.23),(41.42,s*11.22,1.11),(48.4,s*12,2.94)],.59,8)
        wire(l,[(24,s*4.1,.32),(30.46,s*7.48,-.1),(41.6,s*11.94,.64),(47.91,s*12.6,2.78)],.176,6)
        crest(q,(25,s*4.7,.39),(48.8,s*12.44,3.7),1.74,(0,s,0),.79,-.87,'Sweep')
        crest(p,(37,s*9.41,1.94),(50.8,s*13.65,3.83),.91,(0,s,0),.6,.22,'Sweep inset')
        for j in range(3):
            x=31+j*2.09
            y=7.73+j*.79
            box('steel',x,y*s,.21,1.19,3.35,2.86,.33,(3,21*s,0),'Collars')
            box(p,x+.09,y*s,1.67,.54,2.71,.19,rot=(3,21*s,0))
        tube('graph',(42.3,s*11.6,1.55),2.63,3.78,2,14)
        arc('steel',(42.3,s*11.6,3.53),2.67,1.92,.92,16,2,lip=.12)
        gem(l,(42.3,s*11.6,3.38),1.53,2.21,2,8)
        crest(q,(41.44,s*12.02,2.15),(36.1,s*17.5,6.79),1.92,Z,.63,.43,'Frost vane')
        crest(m,(42.66,s*12.42,2.6),(41.9,s*17.8,5.32),1.54,X,.49,.63,'Frost vane')
        wire('steel',[(25.2,s*2.42,.66),(34.8,s*4,-.49),(42.3,s*11.55,.48)],.48,8)
        wire('black',[(26,s*3.51,.75),(34,s*8.7,1.34),(40,s*11.52,1.11)],.32)
        for j in range(3):
            x=34+4.5*j
            box('silver',x,s*2.51,1.53,3.27,1.36,1.6,.19,(-3,0,0))
    stamp(8.7,3.41,2.69,p,'37')
    trim('steel',5.44,1.63,7,3.88,6.54)
    for j in range(7):
        box(l,5.48+1.63*j,0,6.91,.44,1.17,.18)
    tube('graph',(39,0,2.34),1.49,27.81,0,8)
    arc(q,(52.52,0,2.43),2.25,1.16,2.48,8,lip=.26)
    arc(m,(50.68,0,2.43),2.06,1.11,1.01,8,lip=.15)
    box('steel',-6.24,0,6.07,6.91,2.23,1.23,.26,(5,0,0),'Vented housing')
    for s in sides:
        for j in range(3):
            x=-11.55+j*1.15
            box('steel',x,s*(2.46+j*.081),3.38,.52,.39,3.87,.1,(9,0,0),'Engine grille')
        for j in range(5):
            box(p,-8.42+1.07*j,.59*s,6.63,.55,.57,.74,rot=(5,0,0))
        wire(q,[(-10.6,s*1.81,5.49),(-6.37,s*2.13,6.28),(-1.94,s*1.87,6.37)],.26)
        wire(l,[(-10.18,s*1.42,5.51),(-6.27,s*1.63,6.47),(-2.22,s*1.43,6.62)],.12,5)
        for j in range(3):
            a=90+s*(57+j*12)
            box('silver',*polar((-.33,0,11),4.12,a),1.72,.38,.31,rot=(0,0,-a),label='Sight index')
    begin(n,'action')
    # Sliding tension shuttle. Three mounting windows and a mechanical cord.
    for s in sides:
        extrusion('steel',[(-4,4.83),(-1.64,6.58),(16.26,6.58),(23.4,4.27),(15.71,4.05)],s*2.9,.59,draft=.94)
        slant('graph',3.52,3.22*s,5.51,8,1.32,1.33,.78,-24)
        box(l,6.22,s*3.22,4.86,14.95,.19,.26)
        tube(p,(22.6,s*3.03,4.1),1.67,1.14,1,14)
        arc(m,(22.6,s*3.7,4.1),1.62,.87,.56,14,1,lip=.12)
        gem(l,(22.6,s*3.83,4.1),.71,.94,1)
        wire('steel',[(22.4,s*3.19,4.51),(27.93,s*4.81,3.12),(31.6,s*7.2,2.84)],.36,7)
        wire(l,[(22.16,s*3.33,4.77),(28.42,s*4.68,3.83),(31.61,s*7.13,3.31)],.15,6)
        station(p,[(27,s*5.18,3.27,2.11,1.11,.21),(31.2,s*7.09,3.63,3.27,1.58,.38),(43.17,s*7.39,3.54,2.43,1.31,.29),(46.62,s*7.51,3.41,1.43,1.21,.21)],'Blade rail')
        wire(q,[(29.8,s*7.91,3.77),(31.08,s*8.54,3.93),(44.18,s*8.36,3.62)],.29)
        wire(l,[(30.8,s*8.22,3.95),(32.81,s*8.51,4.17),(43.36,s*8.32,3.82)],.12)
        for j in range(3):
            tube(m,(31.2+j*4.44,s*7.23,3.99),1.04,1.08,2,9)
            tube('silver',(31.2+j*4.44,s*7.23,4.47),.78,.32,2,8)
        wire('graph',[(32,s*1.44,2.1),(32.35,s*4.47,2.63),(32,s*7.11,3.62)],.53,8)
        bolt((32.4,s*4.39,3.01),Z,.46)
    box('steel',21.64,0,4.58,7.22,5.91,2.7,.37)
    for j in range(3):box(l,21.66+j*1.23,0,5.89,.51,4.22,.42,.088)
    begin(n,'mag')
    station('graph',[(5.73,0,-6.99,4.65,13.76,.9),(7.43,0,-7.66,5.01,15.11,.75),(13.23,0,-7.9,5.31,15.32,.67),(14.58,0,-6.37,4.58,12.51,.47)],'Capacitor')
    for s in sides:
        for j in range(3):
            box(m,7.84+j*2.27,2.53*s,-7.63,1.87,.91,11.98,.34,(3,0,0))
            box(l,7.89+j*2.27,2.98*s,-7.67,.52,.24,8.79,.092,(3,0,0))
        box(q,10.24,s*2.88,-13.33,7.97,.57,1.75,.21,(0,0,0))
    box('steel',10.31,0,-14.95,9.32,6.08,1.34,.34)
    begin(n,'blade')
    crest(m,(-14.9,0,0),(15.4,0,0),1.05,Y,1.07,.16,'Black ice')
    for s in sides:
        crest(q,(-12.22,.62*s,.06),(15.26,.045*s,.03),.63,Y,.63,.24,'Ground edge')
        crest(l,(-12.2,1.14*s,.14),(14.78,.15*s,.17),.23,Y,.18,.12,'Luminous core')
        crest(m,(-9.5,.62*s,.36),(-14.4,1.19*s,1.47),.29,Y,.21,.18)
    box(l,-12.1,0,.02,7.39,.57,1.38,.16)
    begin(n,'round')
    crest('night',(-22,0,0),(22,0,0),2.8,Y,1.38,.13,'Ice')
    for s in sides:
        crest('pearl',(-16,0,1.03*s),(21.7,0,.1*s),1.78,Y,1.24,.04)
        crest('coldFire',(-21,s*1.29,0),(20.02,s*.19,0),.61,Y,.36,.09)
        crest('veil',(-9,.25*s,1.78*s),(-20,1.21*s,5.7*s),1.03,Y,.82,.13)
    gem('coldFire',(-17.4,0,0),1.62,5,0,8)


def diadem():
    n='diadem'; p='basalt'; q='ivory'; m='aureate'; l='petal'; v='plum'
    begin(n,'frame')
    spine(p,l,2.63);plaque(2.73,m)
    # A compact catalyst carried like a sidearm. The flared crown encircles a clear axis.
    station(p,[(-9,0,3.28,5.37,4.98,.93),(-4.19,0,2.76,6.27,6.53,1.42),(6.17,0,2.57,6.27,6.17,1.22),(10,0,2.11,5.01,4.64,.85),(19.31,0,1.72,4.61,4.19,.72)],'Core housing')
    compass((-9.34,0,3.27),2.89,m,l,18)
    ruby_collar((-7.77,0,3.27),3.55,m,q)
    ruby_collar((-5.98,0,3.27),3.49,'ginger',m)
    box('graph',-1.4,0,6.13,6.14,5.04,1.51,.38)
    # Raised leaf backs frame the target. The top remains open.
    arc('ginger',(-1.72,0,11),5.18,4.35,2.39,14,0,169,371,.34)
    arc(m,(-3,0,11),5.19,4.51,.43,14,0,171,369,.11)
    for s in sides:
        crest(m,(-2.04,s*4.61,10.23),(-.92,s*5.82,15.61),.86,X,.73,s*.61,'Crown prong')
        gem(l,(-1.05,s*5.7,15.36),.61,1.52,2,6)
        box(q,-3.16,4.85*s,11,.24,.63,.23,.04)
        # Nested leaf scales and enamel insets.
        crest(q,(-5.5,s*2.95,4.27),(13.51,s*2.56,1.79),2.16,Y,.91,-.11,'Leaf plate')
        crest(v,(-3.55,s*3.6,4.33),(11.41,s*2.94,2.12),1.36,Y,.44,-.08,'Enamel')
        crest(m,(-3.38,s*3.86,4.6),(10.44,s*3.12,2.21),.34,Y,.21,.23,'Filigree')
        for j in range(5):
            x=1.41+j*1.22
            crest(m,(x,3.83*s,3.9-j*.21),(x+1.7,s*3.31,2.57-j*.13),.23,Y,.13,-.16,'Branch')
        for x,z in [(-3.8,4.71),(7.91,2.45)]:
            tube('ginger',(x,3.41*s,z),.78,1.17,1,10)
            gem(l,(x,3.97*s,z),.54,.53,1,6)
        wire(m,[(-1.94,s*3.09,5.84),(3.18,s*3.11,5.65),(13.1,s*2.57,2.99),(18.1,s*2.47,3.32)],.24)
        # Side rails carry the open flower, leaving the barrel and center clear.
        wire(p,[(11.1,s*1.64,1.48),(18.6,s*2.71,-.33),(26.54,s*5.15,-.16),(31.39,s*5.42,2.43)],1.22,9)
        wire(m,[(10.6,s*1.64,.45),(19.16,s*2.72,-1.26),(26.77,s*5.06,-1.2),(31.62,s*5.48,1.59)],.44)
        wire(l,[(14.1,s*2.89,1.22),(18.84,s*3.98,-.11),(26.65,s*6.29,-.04),(31.9,s*6.32,2.6)],.15,6)
        crest(q,(16.61,s*2.66,-.13),(35.74,s*7.24,3.78),2.,(0,s,0),.85,-.81,'Main petal')
        crest(m,(20.41,s*4.65,.29),(36.76,s*7.11,3.97),.69,(0,s,0),.47,-.29,'Gilt lip')
        crest(v,(21.73,s*4.28,1.04),(31.68,s*6.71,6.71),1.47,Y,.56,.77)
        crest(m,(21.99,s*4.81,1.12),(31.44,s*6.87,6.51),.65,Y,.21,.77)
        tube('ginger',(28.11,s*6.14,1.81),1.46,1.58,1,16)
        arc(m,(28.11,s*6.94,1.81),1.51,1.04,.67,16,1,lip=.14)
        gem(l,(28.11,s*7.08,1.81),.92,1.45,1)
    # Fixed crown, pierced points and star-shaped emitter.
    tube('graph',(14.42,0,2.5),2.46,14.46,0,16)
    for j in range(5):
        x=13.67+j*1.07
        arc(m if j%2==0 else q,(x,0,2.5),2.91-j*.055,2.26,.57,16,lip=.09)
    arc(p,(19.98,0,2.5),3.46,1.72,3.82,12,lip=.29)
    ruby_collar((20.76,0,2.5),3.62,m,l,12)
    tube(l,(21.9,0,2.5),1.74,.51)
    ruby_collar((31,0,2.5),5.22,m,l,12)
    arc(p,(31.92,0,2.5),5.24,4.43,1.12,16,lip=.23)
    arc(q,(32.58,0,2.5),5.26,4.59,.49,16,lip=.08)
    # The prongs never cross y = 0 at the sight plane.
    for j in range(6):
        a=60*j
        tangent=(0,-sin(radians(a)),cos(radians(a)))
        for clr,h,w,t in [(m,5.,1.35,.57),(q,5.48,.7,.38)]:
            crest(clr,polar((29.4,0,2.5),h,a),polar((38,0,2.5),h+1.45,a),w,tangent,t,-.44,'Sunpoint')
        gem(l,polar((35.51,0,2.5),6.09,a),.46,1.89,0,6)
    begin(n,'action')
    station(v,[(-5,0,5.16,4.94,1.42,.37),(-2.49,0,5.33,4.78,1.79,.48),(5.44,0,5.51,4.48,1.45,.51),(13.02,0,4.51,4.17,1.21,.38)],'Reciprocating lock')
    for s in sides:
        wire(m,[(.31,s*2.4,6.14),(5.96,s*2.17,5.98),(12.46,s*2.01,4.91)],.26,7)
        for j in range(4):crest(q,(3+j*2.15,1.93*s,5.95-j*.23),(5.25+j*2.15,2.43*s,7.18-j*.23),.58,Y,.21,.08)
    for j in range(3):
        tube(m,(3.2+j*2.77,0,6.11),1.19,.54,2,10)
        gem(l,(3.2+j*2.77,0,6.56),.86,1.51,2,8)
    begin(n,'mag')
    box(p,-4.02,0,-12.26,5.29,4.11,2.36,.45,(6,0,0),'Pommel')
    for z,r,c in [(-12.84,2.52,m),(-13.53,2.63,'ginger'),(-14.22,2.32,q)]:tube(c,(-4.57,0,z),r,.77,2,10)
    gem(v,(-4.57,0,-15.04),2.29,3.79,2,8)
    for j in range(6):
        a=60*j
        crest(m,polar((-4.57,0,-13.86),2.19,a,0,2),polar((-4.57,0,-16.95),1.06,a,0,2),.5,polar(ZERO,1,a,0,2),.26,.03)
    gem(l,(-4.57,0,-16.68),.93,1.29)
    begin(n,'orbit')
    # Three distinct moons encircle a tilted cage. Standalone part at weapon origin.
    pivot=(26.11,0,2.5)
    arc(m,pivot,3.79,3.41,.48,24,lip=.087)
    arc(q,(25.76,0,2.5),3.53,3.31,.22,18)
    for j in range(3):
        a=120*j+90
        v0=polar(pivot,3.56,a)
        gem('plum',v0,.86,1.51,0,7)
        gem(l,add(v0,(-.62,0,0)),.61,.91,0,6)
        wire(m,[v0,polar(pivot,1.85,a+17),pivot],.12)
    gem(l,pivot,1.91,5.49,0,7)
    gem(q,pivot,1.41,6.1,0,8)
    begin(n,'mote')
    # One instance per chain step with its own lamp. Faces rearward toward the player.
    arc('aureate',ZERO,1.11,.78,.61,10,lip=.097)
    gem('petal',ZERO,.83,1.51,0,6)
    for s in sides:crest('ivory',(0,.32*s,.49),(0,.83*s,1.68),.22,X,.16,.11)
    begin(n,'round')
    gem('plum',ZERO,9.11,16.51,0,8)
    gem('petal',ZERO,7.12,21.76,0,10)
    for j in range(6):
        a=60*j
        t=(0,-sin(radians(a)),cos(radians(a)))
        crest('aureate',polar((-9,0,0),6.89,a-15),polar((7,0,0),8.35,a+15),1.67,t,1.44,.56)
        gem('petal',polar(ZERO,10.57,a),1.82,4.68,0,5)


def locations(n,kick=0,charge=0,blades=3,spin_degrees=0,streak=3,reload=0.):
    yield n+'_frame', ZERO,ZERO
    yield n+'_mag', (-1.5*reload,0,-34*reload), ZERO
    if n=='shiver':
        yield n+'_action',(-3.6*kick-2.84*charge,0,0),ZERO
        for j in range(blades):
            i=(0,-1,1)[j]
            yield n+'_blade',(40-3.61*charge-3.6*kick-1.1*abs(i),i*(7.04+.34*charge),4.79+.28*abs(i)),(0,i*(2.+4.*charge),i*12.)
    else:
        yield n+'_action',(-2.38*kick,0,0),ZERO
        pivot=(26.11,0,2.5)
        r=(0,0,spin_degrees)
        yield n+'_orbit',sub(pivot,spin(pivot,r)),r
        for j in range(3):
            yield n+'_mote',(-4.51,(j-1)*3.22,7.86-.71*abs(j-1)),ZERO

def build():
    library.clear()
    shiver();diadem()

def export():
    DEST.mkdir(parents=True,exist_ok=True)
    for n,prims in library.items():
        rows=list(serialized((PALETTE[m],a,b,c) for m,a,b,c in triangles(prims)))
        (DEST/(n+'.tri')).write_bytes(''.join(rows).encode('ascii'))
        print(n,len(rows),len(set(m for _,m,*_ in prims)))
    for n in ['shiver','diadem']:
        def combine():
            for key,t,r in locations(n):
                for c,*v in deserialize(data(key,DEST)):
                    yield c,*(add(t,spin(pt,r)) for pt in v)
        rows=list(serialized(combine()))
        (DEST/(n+'_preview.tri')).write_bytes(''.join(rows).encode('ascii'))
        print(n,'assembled',len(rows),'sections',sum(len(set(m for _,m,*_ in library[k])) for k,*_ in locations(n)))
if __name__=='__main__':
    build()
    export()

