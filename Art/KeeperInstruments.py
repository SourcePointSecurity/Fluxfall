"""The Last Signal | model source in centimeters. Run with Python 3.10+."""
from pathlib import Path
from math import cos, sin, radians, pi
import sys
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
GAME=next(p for p in HERE.parents if (p/'Content/Models/rifle_mag.tri').exists())
SRC=next(p for p in (HERE,GAME/'Art') if (p/'AuroraForge.py').is_file())
sys.path.insert(0,str(SRC))
import AuroraForge as g
from AuroraForge import box,tube,arc,beam,panel,wire,bolt,add,spin,extrusion,polar,X,Y,Z,A
OUT=HERE.parent/'Content/Models'
FAMILIES={1:('tapper','breaksong',415,'lemon'),3:('longspur','northglass',431,'lime'),5:('tine','twinflash',447,'orchid')}
COMPASS=(53.,-10.55,5.45)
TILT=(-13,47,0)
PARTS={}
def transform(p=A,r=A):
    g.transform=lambda v:add(p,spin(v,r))
def arc(*args,**kwargs):
    # Aurora arcs store final-space vertices, unlike its shapes and panels.
    g.arc(*args,**kwargs)
    tag,mat,v,f=g.active[-1]
    g.active[-1]=tag,mat,[g.transform(p) for p in v],f
def new(i,part,clone=None):
    n,j,_,_=FAMILIES[i]
    name=n+'_'+j+'_'+part
    g.start(name)
    if clone:
        dye={1:{'brick':'oxblood'},3:{'plum':'jade'},5:{'porcelain':'indigo'}}[i]
        g.active.extend((label,dye.get(m,m),v,t)for label,m,v,t in g.library[n+'_'+clone])
    PARTS[name]=len(g.active)
def bellows():
    # Two ranked voices. A sliding reed tray rises from a flexible, folded wind-chest.
    new(1,'frame','frame')
    for s in [-1,1]:
        y=8.28*s
        for x in [43.1,53.75]:
            box('black',x,6.85*s,3.05,1.86,4.48,2.42,.37,label='Tank saddle')
            box('brass',x,8.67*s,3.0,1.45,1.46,3.05,.21)
        box('oxblood',48.41,y,3.1,13.74,2.72,2.33,.42,label='Wind chest')
        box('brass',48.41,y,4.18,13.98,3.02,.41,.14,label='Rack bed')
        panel('Pleated leather','black',(48.41,y,5.63),X,Y,13.09,2.04,3,.49)
        for j in range(6):
            panel('Accordion','brick' if j%2==0 else 'oxblood',(48.41,y,4.64+j*.48),X,Y,13.41,2.55,.32,.38,.88)
        for j in range(5):
            x=43.21+2.6*j
            box('void',x,9.65*s,3.16,1.88,.3,1.34,.08)
            for a in range(2):
                box('lemon',x-.39+.78*a,9.82*s,3.18,.4,.12,.91,rot=(13,0,0))
        for x in [42.09,54.73]:
            bolt((x,9.45*s,3.1),(0,s,0),.38)
            tube('brass',(x,y,6.6),.19,4.78,2,7)
        # Triplet of rods and feeding line along the tank flank
        wire('brass',[(42.15,y,2.28),(41.31,y,1.21),(41.31,6.48*s,1.21),(41,5.33*s,2.04)],.22)
    new(1,'choir')
    for s in [-1,1]:
        y=8.28*s
        box('black',48.41,y,6.02,12.66,1.94,2.17,.28,label='Telescoping leather seal')
        box('brass',48.41,y,6.38,12.78,2.01,.23,.07,label='Seal cuff')
        box('brick',48.41,y,7.2,14,3.07,.75,.19,label='Reed carriage')
        box('brass',48.41,y,7.63,14.21,3.21,.24,.08)
        for x in [42.09,54.73]:
            tube('brass',(x,y,8.1),.37,1.4,2,8)
        for j in range(4):
            x=43.99+2.96*j
            top=10.94+j*1.78
            tube('brass',(x,y,(7.65+top)/2),.92,top-7.65,2,12,'Resonator')
            tube('oxblood',(x,y,8.14),1.12,.88,2,12)
            tube('lemon',(x,y,8.68),1.005,.22,2,12,'Stop')
            tube('black',(x,y,top-.77),1.015,.39,2,12)
            beam('Flare','brass',(x,y,top-.59),(x,y,top+.39),.95,1.34,12)
            tube('void',(x,y,top+.4),1.16,.09,2,12)
            arc('brass',(x,y,top+.49),1.39,1.15,.25,12,2,lip=.064)
            tube('lemon',(x,y,top+.45),.68,.072,2,10)
            for axis in [-1,1]:
                if axis>0 and j>0:continue
                # player-facing reed window plus side engraving
                angle=0 if axis>0 else 90*s
                transform((x,y,top-.86), (0,angle,0))
                l=top-9.98
                box('black',-.917,0,-l*.5,.1,.61,l)
                box('lemon',-.982,0,-l*.5,.05,.27,l*.76)
                transform()
            box('ivory',x,9.88*s,7.08,1.81,.48,.61,.1,label='Ivory stop')
            if j%2==0:box('black',x,10.14*s,7.1,.53,.12,.5)
        for j in range(2):
            box('brass',41.42,y,7.12+.21*j,.12,1.91,.11)
def needle():
    # Axis is local X, face on the minus side looking back towards the eye.
    new(3,'frame','frame')
    for x,z in [(45.6,3.14),(57.24,2.26)]:
        beam('Harp support','black',(x,-2,z),(54.8,-9.05,5.2),.94,1.09,8)
        beam('Copper return','brass',(x,-3.25,z+.83),(54.6,-8.45,5.99),.21,.36,7)
        bolt((x,-3.74,z),(0,-1,0),.58)
    transform(COMPASS,TILT)
    tube('jade',(1.62,0,0),6.72,1.38,0,28,'Bearing pan')
    beam('Hemispheric back','brass',(2.32,0,0),(3.13,0,0),5.98,3.4,24)
    tube('black',(.85,0,0),6.37,.28,0,32)
    arc('brass',(.51,0,0),6.95,5.54,1.28,32,lip=.17)
    arc('glaze',(.08,0,0),7.32,6.85,.62,32,lip=.13)
    arc('jade',(-.22,0,0),6.85,5.83,.31,32)
    arc('brass',(-.42,0,0),5.88,5.51,.33,32,lip=.08)
    for j in range(48):
        a=j*7.5
        if j%12==0:
            pos=polar(A,7.36,a)
            box('brass',*pos,1.03,1.26,1.74,.19,rot=(0,0,-a),label='Cardinal shoe')
            bolt(add(pos,(-.55,0,0)),(-1,0,0),.45)
        size=.89 if j%3==0 else .38
        box('lime' if j%6==0 else 'ivory',*polar(A,6.74-size*.5,a,-.41),.082,size,.24 if j%3==0 else .123,rot=(0,0,-a),label='Engraved bearing')
    for j in range(4):
        a=j*90
        arc('lime',(-.31,0,0),7.28,7.06,.22,8,0,a+12,a+78)
        arc('brass',(.66,0,0),4.49,4.31,.17,8,0,a+7,a+83)
    tube('brass',(.31,0,0),.92,1.09,0,16)
    new(3,'rose')
    arc('brass',A,3.85,3.44,.31,28,lip=.064)
    arc('glaze',(-.13,0,0),3.67,3.52,.23,28)
    for j in range(8):
        a=90+45*j
        span=5.21 if j%2==0 else 3.27
        thick=.92 if j%2==0 else .71
        transform(A,(0,0,-a))
        extrusion('brass',[(.1,0),(1.87,thick),(span,0),(1.87,-thick)],-.33,.42,0,.91,'Star point')
        extrusion('lime' if j==0 else 'glaze' if j==4 else 'jade',[(1.3,.0),(1.97,thick*.78),(span-.21,0),(1.97,-thick*.78)],-.567,.078,0,1,'Inlaid rhombus')
        extrusion('ivory' if j!=0 else 'lime',[(1.5,0),(1.98,thick*.57),(span-.57,0)],-.621,.045,0,1)
    transform()
    tube('black',(-.18,0,0),1.48,1.16,0,16)
    arc('brass',(-.79,0,0),1.38,.91,.26,16,lip=.08)
    beam('Fire opal','lime',(-.78,0,0),(-1.35,0,0),.87,.39,9)
def mirror():
    new(5,'frame','frame')
    # Angle stops, beam combiner beneath the barrel
    box('brass',21.51,0,-.14,3.18,3.51,1.42,.28,label='Relay combiner')
    box('indigo',24.35,0,-.6,7.91,3.32,1.45,.28)
    for j in range(5):
        x=21.7+j*1.37
        box('black',x,0,-1.39,.87,2.74,.29,.085)
    for s in [-1,1]:
        tube('brass',(22.68,.92*s,-.61),.31,6.51,0,9)
    for s,side in [(-1,'l'),(1,'r')]:
        new(5,'mirror_'+side,'fork_'+side)
        # A double bell-crank in each cheek supports a tapered kite of silvered glass.
        for x,z in [(24.55,4.17),(29.21,3.78)]:
            beam('Stirrup','brass',(x,3*s,z),(27.62,6.44*s,5.35),.37,.65,8)
        tube('indigo',(27.77,6.58*s,5.35),1.42,2.1,1,12)
        bolt((27.77,7.64*s,5.35),(0,s,0),.68)
        # Each mirror sits outboard of the optic, on its own fork.
        transform((26.54,s*7.88,7.1),(-10,-39*s,0))
        shape=[(-1.65,-3.11),(.92,-3.51),(2.66,-1.31),(2.1,3.17),(.94,5.84),(-.76,5.84),(-2.32,3.12),(-2.66,-1.74)]
        shape=[(y*s,z) for y,z in shape]
        for x,depth,scale,mat in [(0,1.42,1,'indigo'),(-.72,.32,.96,'brass'),(-.896,.17,.86,'black'),(-.987,.094,.79,'silver')]:
            extrusion(mat,[(y*scale,z*scale)for y,z in shape],x,depth,0,.99,'Silvered heliograph')
        for j in range(3):
            z=-1.03+j*1.53
            box('black',-1.063,0,z,.082,3.13-j*.28,.62,rot=(0,0,-19*s))
            box('orchid',-1.119,0,z,.072,2.87-j*.28,.31,rot=(0,0,-19*s),label='Pulse band')
        for z in [-2.81,5.03]:
            bolt((-.93,0,z),(-1,0,0),.36)
        for i in [1,3,5,7]:
            a,b=shape[i],shape[(i+1)%8]
            wire('brass',[(0,*a),(.08,*b)],.18)
        for y in [-.78,.78]:
            box('brass',.718,y,.5,.25,.39,5.44,.084)
        box('orchid',.74,0,1.51,.12,.46,4.21)
        transform()
    new(5,'key')
    box('black',28.12,0,-.52,4.16,2.99,1.84,.23,label='Telegraph shutter')
    for j in range(3):
        x=27.91+j*.8
        box('brass',x,0,-.52,.32,3.23,2.01,.09)
    tube('indigo',(30.17,0,-.52),1.25,1.72,0,10)
    tube('orchid',(31.1,0,-.52),.92,.35,0,10)
    for s in [-1,1]:
        box('orchid',29.42,1.64*s,-.51,1.36,.16,.63)
def signature(i):
    # Engraved rear stops read at actual first-person scale. The back of the
    # receiver is visible in both iron and magnified stances, behind attachments.
    n,style,_,lamp=FAMILIES[i]
    g.resume(i,style+'_frame')
    for s in [-1,1]:
        if i==1:
            panel('Stop tablet','brass',(-15.99,s*3.72,4.74),Y,Z,2.13,3.69,1.14,.49)
            panel('Stop enamel','oxblood',(-16.58,s*3.72,4.74),Y,Z,1.74,3.24,.21,.32)
            for j in range(4):
                z=3.77+j*.64
                box('ivory',-16.71,3.84*s,z, .21,1.21,.49,.06,label='Piano key')
                if j!=2:box('black',-16.88,4.11*s,z+.31,.24,.71,.31,.051)
            box(lamp,-16.9,3.42*s,5.69,.1,.22,.33)
            wire('brass',[(-15.56,s*4.19,5.89),(-14.77,s*4.19,6.41),(-11.41,s*3.71,5.01)],.15)
        elif i==3:
            panel('Meridian','jade',(-21.16,3.19*s,4.05),Y,Z,2.02,5.19,2.26,.56)
            x=-22.34
            wire('brass',[(x,2.49*s,5.82),(x,3.29*s,6.36),(x,3.96*s,5.82),(x,3.96*s,2.21),(x,3.27*s,1.78),(x,2.52*s,2.22)],.11)
            for depth,w,h,c in [(x,.71,1.88,'brass'),(x-.18,.48,1.32,'black'),(x-.28,.29,.98,lamp)]:
                extrusion(c,[(3.22*s,4-h),(3.22*s+w,4),(3.22*s,4+h),(3.22*s-w,4)],depth,.21,0,.92,'Cross bearing')
            for j in range(4):
                box('brass',-19+j*1.06,2.81*s,5.3,.27,.23,2.04,rot=(13,0,0))
        else:
            panel('Relay ear','indigo',(-9.51,2.75*s,5.51),Y,Z,2.13,2.87,2.13,.51)
            for layer,h,c in [(0,.99,'brass'),(1,.84,'void'),(2,.63,'silver')]:
                y=2.91*s
                extrusion(c,[(y-.81*h,5.51),(y,5.51+h),(y+.81*h,5.51),(y,5.51-h)],-10.6-layer*.11,.17,0,.94,'Splitter')
            for z in [5.37,5.65]:
                box(lamp,-10.945,2.91*s,z,.1,.62,.12,rot=(0,0,-20*s))
            for j in range(3):
                box('brass',-9.8+j*.68,3.73*s,5.5,.27,.19,1.52,rot=(15,0,0))
def build():
    PARTS.clear()
    g.build()
    bellows();needle();mirror()
    for i in FAMILIES:signature(i)
def station(i,n,p,r):
    gun,label,_,_=FAMILIES[i]
    prefix=gun+'_'+label
    if n==gun+'_frame':return prefix+'_frame',p,r
    if n.startswith('tine_fork_'):return prefix+'_mirror_'+n[-1],p,r
    return n,p,r
def assembly(i,stock=False):
    gun,label,_,_=FAMILIES[i]
    for n,p,r,v in g.locations(i):
        assert v==1
        yield (n,p,r) if stock else station(i,n,p,r)
    if stock:return
    yield {1:('tapper_breaksong_choir',A,A),3:('longspur_northglass_rose',COMPASS,TILT),5:('tine_twinflash_key',A,A)}[i]
def baked(parts):
    for n,p,r in parts:
        for c,*tri in g.deserialize(g.data(n,OUT if n in PARTS else SRC.parent/'Content/Models')):
            yield c,*(add(p,spin(v,r))for v in tri)
def encode(parts):
    return ''.join(g.serialized((g.PALETTE[m],a,b,c)for m,a,b,c in g.triangles(parts))).encode('ascii')
def export():
    build()
    OUT.mkdir(exist_ok=True,parents=True)
    for n,length in PARTS.items():
        part=encode(g.library[n])
        (OUT/(n+'.tri')).write_bytes(part)
        print(n,len(part.splitlines()),'extra',len(encode(g.library[n][length:]).splitlines()))
    for i,(gun,style,_,_) in FAMILIES.items():
        for n,_,_ in assembly(i,True):
            assert encode(g.library[n]).splitlines()==(SRC.parent/'Content/Models'/(n+'.tri')).read_bytes().splitlines(),n
        name=gun+'_'+style+'_preview'
        buf=''.join(g.serialized(baked(assembly(i)))).encode('ascii')
        (OUT/(name+'.tri')).write_bytes(buf)
        print(name,len(buf.splitlines()))
if __name__=='__main__':export()

def movie():
    frames={i:[] for i in FAMILIES}
    for line in (HERE/'KeeperTrace.txt').read_text().splitlines():
        gid,f,t,stroke,*raw=map(float,line.split())
        i=next(i for i,v in FAMILIES.items() if v[2]==gid)
        assert int(f)==len(frames[i]) and len(raw)==45
        slots=[]
        for j in range(5):
            v=raw[j*9:j*9+9]
            q,r=tuple(v[:3]),tuple(v[6:])
            slots.append((add(tuple(v[3:6]),g.sub(q,spin(q,r))),r,True))
        parts=list(assembly(i))
        assert len(parts)==9
        state={}
        for index,(n,p,r) in enumerate(parts):
            show=True
            if index==1:p,r,show=g.magazine(t,i)
            elif index==2:p=(stroke,0,0)
            elif index==3:p,r,show=slots[3]
            elif index>=5:p,r,show=slots[index-5 if index<8 else 4]
            state[n]=(p,r,show)
        frames[i].append((t,state))
    return frames
