"""Kestrel and Courier first-person mechanical upgrade. No original game asset is overwritten."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import ReceiverKit as kit
from ReceiverKit import *
MODELS=('kestrel','courier')
SLIDES=(3.8,3.16)
AXIS=(61,24)

def firing_grip(name):
    # Carry over the physical grip, guard and trigger shapes without moving a corner.
    original='rifle' if name=='kestrel' else 'pistol'
    for part in split(original+'_frame'):
        (lo,hi),y,(z,u)=bb(part)
        if lo>-8 and hi<7 and z<-2:kit.active.append(part)
        if name=='kestrel' and lo>=19 and hi<25 and z<-8:kit.active.append(part)
    for s in sides:
        for j in range(4):
            box('gun',-2.19-j*.38,s*2.018,-3.975-j*1.35,2.03,.072,.164,rot=(10,0,0),label='Grip siping')
        bolt((-4.73,s*2.19,-11.64),(0,s,0),.38)
        panel('Guard taper','gun',(4.63,s*.68,-4.5),X,Z,2.7,.48,.19,.16)
        for j in range(3):box('void',3.8+j*.65,s*.8,-4.51,.21,.09,.33)
def pinwheel(p,axis,outer,n,side=1):
    x,y,z=p
    for i in range(n):
        theta=i*360/n
        pin=polar(p,outer,theta,axis=axis)
        rot=(-theta,0,0) if axis==1 else (0,0,-theta)
        d=(.11,.46,.146) if axis==1 else (.46,.11,.13)
        box('black',*pin,*d,rot=rot,label='Radial knurl')
def arrow(mat,x,y,z,w,h,sign=1,axis=1):
    for k in sides:
        pts=[(x+sign*w*.5,z+k*.02),(x-sign*w*.4,z+k*h/2),(x-sign*w*.51,z+k*h*.27),(x+sign*w*.022,z+k*.02)]
        extrusion(mat,pts,y,.068,axis=axis,label='Flight glyph')
def glyph(m,x,y,z,text,size=.55,front=False):
    # Fictional receiver stamp, made of narrow enamel strokes. Coordinates are
    # a five-by-three segment alphabet and remain readable without UV decals.
    chars={'K':'0004 0230 0234','S':'4000 0002 0242 4244 4404',
        'T':'0040 2024','R':'0004 0040 4042 0242 1244','L':'0004 0444',
        'P':'0004 0040 4042 0242','9':'0040 4044 0002 0242 0444',
        '0':'0040 4044 4404 0400','1':'1020 2024 1434','7':'0040 4004',
        '4':'0002 0242 4044','A':'0040 0004 4044 0242','-':'0232'}
    for j,c in enumerate(text):
        for pair in chars[c].split():
            def point(a,b):
                u=(j*5.6+int(a)*.86)*size/4
                v=(2-int(b))*size/4
                if front:return (x,y+u,z+v)
                return (x+((5.6*(len(text)-1)+3.44)*size/4-u if y<0 else u),y,z+v)
            a,b=point(*pair[:2]),point(*pair[2:])
            if a!=b:beam('Stamped '+c,m,a,b,size*.078,None,4)
def retainer(p,r,normal,metal='gray'):
    bolt(p,normal,r,metal)
def heel():
    # Adjustable buttstock and return guide. Keep the original pitch silhouette.
    tube('black',(-11.8,0,2.4),1.74,11.6,0,12,'Buffer tube')
    for j in range(6):tube('gun',(-8.41-j*.72,0,2.4),1.82,.23,0,12,'Compression collar')
    station('gun',[(-29,0,-.13,4.56,8.2,.75),(-26,0,.13,4.89,8.29,.71),(-21,0,.94,4.52,6.52,.6),
                   (-15,0,1.91,4.37,4.62,.46),(-11.8,0,2.58,3.96,3.73,.46)],'Shoulder beam')
    station('void',[(-30,0,-.54,4.66,9.5,1.),(-29.76,0,-.54,5.39,10,1.12),(-28.43,0,-.54,5.49,9.8,.84)],'Rubber pad')
    box('black',-19.3,0,3.89,14.54,4.89,1.53,.44,label='Cheek pad')
    box('gun',-19.7,0,4.61,12.6,4.27,.47,.15,label='Comb')
    for i in range(7):
        box('black',-24.48+i*1.51,0,4.866,.61,3.8,.12,rot=(0,5,0),label='Comb groove')
    for s in sides:
        box('steel',-19.78,s*2.09,4.68,11.32,.1,.16,label='Polished rail')
        box('orange',-14.1,s*1.66,4.857,1.11,.51,.104,label='Dock tab')
        for j in range(3):box('gray',-13.81+j*.69,s*1.22,4.58,.32,.31,.21,label='Adjuster')
    for s in sides:
        extrusion('black',[(-27.7,-3.56),(-27.7,2.43),(-14.8,2.41),(-16.4,.72)],s*2.38,.31,label='Stock recess')
        extrusion('white',[(-27.52,1.8),(-20.06,1.87),(-17.81,.87),(-26.32,-2.43)],s*2.56,.18,label='Counter panel')
        extrusion('gray',[(-26.93,-3.33),(-16.08,.16),(-16.96,-.68),(-26.21,-4.2)],s*2.64,.16,label='Lower scuff rail')
        for j in range(3):
            box('black',-27.7,s*2.57,-2.3+1.9*j,1.13,.54,.61,.12,label='Heel rib')
        bolt((-24.38,2.61*s,-.14),(0,s,0),.78)
        tube('black',(-17,2.33*s,1.23),.72,.67,1,10,'Index wheel')
        bolt((-17,s*2.67,1.23),(0,s,0),.49)
    box('black',-14.09,0,.54,3.86,3.67,1.1,.26,label='Adjuster')
    box('gray',-13.71,0,-.09,4.33,3.37,.47,.11)
def kestrel_receiver():
    # One ceramic break above the magazine and a deep sprung action pocket.
    station('black',[(-7.02,0,2.4,4.21,4.15,.51),(-6.53,0,2.12,5.42,6.48,.66),
        (3.4,0,2.04,5.41,6.72,.66),(7,0,1.4,5.41,8.04,.66),(16.47,0,1.48,5.41,8.03,.66),
        (17.14,0,1.99,4.62,6.62,.64)],'Monocoque')
    station('white',[(-6.92,0,4.31,4.93,2.46,.45),(-5.91,0,4.39,5.72,2.87,.38),
        (14.51,0,4.4,5.7,2.84,.45),(16.89,0,4.39,5.32,2.41,.44)],'Ivory upper')
    station('gun',[(-7.07,0,3.19,4.34,3,.47),(-6.84,0,3.16,4.81,3.4,.44),(-6.18,0,3.2,4.91,3.42,.45)],'Dust cap')
    box('black',-7.11,0,4.17,.25,4.35,1.11,.09)
    for j in range(3):box('ice',-7.254,-.71+j*.71,4.36,.089,.39,.18,label='Battery check')
    for s in sides:
        bolt((-7.27,1.77*s,4.15),(-1,0,0),.235,'steel')
    for s in sides:
        extrusion('white',[(5.73,.34),(8.25,-2.7),(15.8,-2.71),(17.21,.97),(14.26,2.42),(6.49,2.36)],s*2.64,.49,label='Magazine well')
        extrusion('gun',[(.84,.23),(6.49,-.43),(7.17,1.73),(6.48,2.28),(-.17,2.13)],s*2.7,.4,label='Trigger plate')
        box('void',11.97,s*2.905,.01,6.84,.18,2.51,.19,label='Identification block')
        box('black',11.96,s*3.004,.12,6.21,.15,1.98,.07,label='Stencilled panel')
        for j in range(6):
            box('black',8.75+j*1.19,s*2.831,-2.03,.61,.19,.49,rot=(-21,0,0),label='Well vent')
        if s<0:
            glyph('white',9.98,-3.11,.34,'K-07',.79)
            box('orange',11.55,-3.117,-.47,3.69,.083,.17)
        else:
            for j in range(5):box('gold',10.21+j*.73,3.1,.22,.32,.065,1.02,rot=(17,0,0))
        for x in (9.32,14.61):bolt((x,s*3.064,.13),(0,s,0),.25)
        extrusion('gray',[(-6.46,1.06),(-5.62,4.96),(-3.37,4.97),(-2.8,1.37),(-4.88,.28)],s*2.827,.44,label='Back stay')
        for j in range(4):
            box('void',-5.53+j*.56,s*3.07,3.48,.27,.13,2.08,rot=(13,0,0),label='Bevel relief')
        bolt((-4.62,s*3.05,1.28),(0,s,0),.49)
        bolt((15.15,s*2.87,4.02),(0,s,0),.56)
        box('void',6,s*2.862,3.78,15.96,.28,2.35,.14,label='Charging slot')
        for z in (2.61,4.948):
            box('gun',6,s*3.014,z,16.14,.51,.24,.077,label='Wear strip')
            box('steel',5.9,s*3.27,z+.06,14.84,.064,.097,label='Exposed edge')
        tube('void',(-1.16,s*2.96,1.19),1.01,.64,1,14,'Safety socket')
        tube('gray',(-1.16,s*3.33,1.19),.69,.19,1,12)
        box('black',-.71,3.47*s,.96,1.66,.32,.58,.09,(-23,0,0),'Selector')
        tube('red',(-2.42,s*3.1,1.67),.19,.31,1,7)
        box('silver',3.14,s*2.928,1,3.64,.18,1.03,.086)
        slant('gun',1.77,3.035*s,1,5,.59,.77,.27,15)
        # Rear hood above the slot, anterior catch and energised contact.
        box('gun',-1.85,3.15*s,3.82,1.18,.55,2.18,.12)
        box('orange',-1.8,3.442*s,3.83,.33,.17,1.52)
        box('graph',13.61,s*3.1,3.8,.87,.53,2.11,.14)
        slant('black',8.21,s*2.94,5.38,8,.63,.35,.21,13)
    box('black',-5.66,0,5.53,2.83,6.12,.89,.19,label='Rear lock')
    box('gun',-6.66,0,5.98,.74,5.78,.36,.094,label='Cross latch')
    box('void',-6.94,0,6.04,.28,3.78,.35,.067,label='Witness channel')
    for j in range(7):
        box('orange' if j==3 else 'gray',-7.101,(j-3)*.432,6.05,.081,.168,.241 if j==3 else .146,label='Scale notch')
    for s in sides:
        box('gray',-5.36,s*3.39,5.51,2.14,1.64,.69,.16,label='Ambidextrous stop')
        for i in range(4):box('void',-6.48,s*(2.93+.32*i),5.5,.17,.16,.48,label='Release serration')
def charging():
    for s in sides:
        # A fully separate sled with positive travel stops. It always remains
        # between X -1.22 and 13.17 even at full throw.
        box('steel',7.83,s*3.172,3.79,10.42,.30,1.68,.15,label='Bolt carriage')
        box('gun',7.61,s*3.336,3.82,8.89,.18,1.3,.054,label='Fluted gate')
        for x in [4.59,5.25,5.91]:
            box('black',x,3.45*s,3.83,.29,.11,.95,rot=(22,0,0),label='Sled relief')
        for j in range(3):box('ice' if j==0 else 'gray',7.34+j*.79,s*3.44,3.88,.43,.089,.48,label='Lock witness')
        bolt((11.26,s*3.421,3.86),(0,s,0),.43)
    tube('gun',(3.67,-3.81,3.77),.69,1.34,1,12,'Pawl')
    tube('brass',(3.67,-4.41,3.77),.83,.34,1,12,'Pawl seat')
    box('void',3.85,-4.97,3.78,2.19,1.03,1.78,.27,label='Left thumb spur')
    box('gray',3.77,-5.47,3.75,1.92,.31,1.19,.081,label='Thumb spur serrations')
    slant('void',3.13,-5.677,3.75,4,.44,.89,.19,16)
    box('orange',2.72,-4.94,3.84,.14,.77,.71,.03,label='Latch face')


def optics():
    # An open chamfered optic. The center is hollow all the way along +X.
    p=(4.42,0,11)
    for m,x,outer,inner,length in [('graph',6.16,3.87,3.41,4.97),('black',3.96,4.08,3.14,.87),('gray',3.46,3.84,3.23,.25),
        ('void',3.23,3.69,3.09,.34),('gun',8.57,3.91,3.18,.51)]:
        arc(m,(x,0,11),outer,inner,length,12,lip=.079,label='Chamfered sight hood')
    for s in sides:
        for j in range(4):
            a=(12+14*j) if s>0 else (168-14*j)
            arc('steel' if j!=1 else 'orange',(3.018,0,11),3.55,3.26,.087,2,a=a-2.05,b=a+2.05,label='Quadrant scale')
        t=0 if s>0 else 180
        arc('ice',(3.004,0,11),3.34,3.05,.1,3,a=t-3.4,b=t+3.4,label='Alignment bead')
        extrusion('black',[(2.54,6.66),(9.76,6.66),(8.44,9.72),(4.06,10.1),(2.5,8.34)],s*2.75,.98,label='Sight fork')
        extrusion('gray',[(3.05,6.9),(9.49,6.9),(8.37,8.02),(4.07,8.06)],s*3.28,.28,label='Shoe')
        for x in (4.31,8.27):bolt((x,3.4*s,7.5),(0,s,0),.37)
    box('void',5.8,0,7.47,8.81,5.87,1.75,.28,label='Zero base')
    box('white',5.82,0,7.08,9.16,5.98,.58,.12)
    tube('black',(6.4,-3.89,10.61),1.55,1.34,1,18,'Windage')
    arc('gray',(6.4,-4.55,10.61),1.49,1.03,.61,18,1,lip=.09)
    pinwheel((6.4,-4.54,10.61),1,1.49,17)
    tube('gun',(6.4,-4.83,10.61),1.02,.22,1,16)
    bolt((6.4,-4.92,10.61),(0,-1,0),.69,'steel')
    tube('void',(6.4,3.8,10.61),1.02,.94,1,12)
    bolt((6.4,4.22,10.61),(0,1,0),.73)
    box('black',6.2,0,14.83,4.4,2.93,.57,.14,label='Trim cap')
    for j in range(3):box('gun',5.17+1.02*j,0,15.1,.51,2.42,.17,label='Elevation key')
    # Wide rear joint is a prominent first-person surface even at 720p.
    box('void',-2.33,0,6.99,4.81,6.26,1.81,.26,label='Rear sight base')
    box('gun',-4.71,0,7.14,.66,5.86,1.86,.17,label='Rear scale housing')
    box('black',-5.03,0,7.13,.37,4.56,1.39,.14)
    box('void',-5.28,0,7.12,.2,3.26,1.25,.06,label='Black glass')
    glyph('steel',-5.406,-1.09,7.13,'K07',.61,True)
    for j in range(5):
        box('gold' if j==2 else 'gray',-5.271,-1.12+j*.56,8.03,.18,.18,.24 if j==2 else .16,label='Notch')
    for s in sides:
        extrusion('black',[(-4.35,7.43),(-.7,7.43),(-.85,8.91),(-2.91,9.61),(-4.32,9.61)],2.39*s,1.54,label='Diopter wing')
        box('gun',-4.39,2.49*s,8.55,.44,1.31,2.3,.12,label='Wing face')
        box('void',-4.64,2.51*s,8.83,.18,1.04,1.18,.06)
        tube('ice',(-4.77,2.51*s,8.93),.235,.17,0,8,'Tritium bead')
        bolt((-5.11,2.44*s,7.04),(-1,0,0),.31)
        for j in range(3):box('gray',-3.4+j*.72,s*3.21,8.49,.32,.14,1.48,rot=(22,0,0),label='Slider groove')
    # Recessed parallax drum with alternating knurl and calibrated witness tick.
    p=(-3.88,-3.91,7.84)
    tube('black',(-2.24,-3.35,7.82),1.06,2.63,0,14)
    tube('void',(-3.39,-3.91,7.84),1.16,1.08,0,16)
    arc('gray',p,1.22,.92,.52,18,lip=.095,label='Focus dial')
    pinwheel(p,0,1.22,16)
    tube('void',(-4.17,-3.91,7.84),.94,.26,0,18)
    for j in range(11):
        a=224-j*26
        q=polar(p,.76,a,-.45)
        box('steel' if j!=5 else 'orange',*q,.089,.29 if j%2==0 else .16,.097,rot=(0,0,-a),label='Windage index')
    bolt((-4.3,-3.91,7.84),(-1,0,0),.43)
    # Forward index post. Aim axis remains empty apart from the HUD.
    box('void',44,0,6.38,2.43,1.95,4.31,.22)
    box('gun',44,0,8.87,1.32,.65,1.34,.12)
    box('ice',43.59,0,9.49,.51,.38,.49,.064,label='Front emitter')
    for s in sides:
        extrusion('black',[(0,7.1),(.91*s,6.7),(1.82*s,9.4),(1.52*s,9.49)],44,.76,axis=0,label='Front ear')
def fore_end():
    station('black',[(16.01,0,2.24,4.71,6.77,.61),(17.58,0,2.04,5.76,7.04,.75),
          (42.06,0,2.04,5.64,6.74,.73),(44,0,2.27,4.86,5.45,.69)],'Floating fore end')
    box('gun',18.45,0,5.54,48.08,4.08,1,.14,label='Bedding')
    for j in range(25):
        x=-5.5+1.98*j
        extrusion('black',[(x-.74,5.85),(x-.71,6.42),(x-.54,6.67),(x+.59,6.67),(x+.73,6.19),(x+.73,5.85)],0,3.65,label='Top rail')
        box('gun',x,0,6.669,.94,3.18,.061,label='Honed land')
    for s in sides:
        extrusion('white',[(16.82,-.58),(17.1,4.27),(19.12,5.39),(39.47,5.39),(43.55,3.25),(42.48,-.63),(41.17,-1.39),(18.84,-1.31)],s*2.67,.64,label='Thermal cover')
        extrusion('void',[(17.9,3.42),(19.33,4.97),(39.73,4.89),(41.19,3.68),(39.14,2.03),(18.63,2.16)],s*3,.32,label='Heat vent')
        for j in range(7):
            x=19.78+2.89*j
            extrusion('gun',[(x-1.1,2.46),(x+.19,2.46),(x+1.41,4.67),(x+.36,4.67)],s*3.21,.2,label='Flare vent')
            box('gray',x+.36,s*3.33,3.41,.16,.08,1.58,rot=(26,0,0),label='Baffle')
        for j in range(6):
            x=18.9+j*3.8
            extrusion('gun',[(x-1.05,-.77),(x+.57,-.77),(x+1.31,1.49),(x-.31,1.49)],3*s,.24,label='Heat trap')
            for k in range(3):
                box('black',x-.63+k*.48,3.14*s,.39,.21,.071,1.63,rot=(18,0,0))
        for x in (17.53,42.22):bolt((x,s*3.07,2.08),(0,s,0),.55)
    box('graph',22,0,-1.69,6.47,4.96,1.03,.16,label='Support collar')
    for s in sides:
        for j in range(6):
            box('gun',21.61+j*.196,2.237*s,-3.1-j*1.01,2.17,.06,.15,label='Finger pad')
    box('void',33.13,-3.67,3.12,10.35,2.52,4.07,.45,label='Kestrel ranging module')
    box('gun',33.29,-4.98,3.16,8.86,.57,3.46,.22,label='Telemetry')
    box('white',33.08,-5.315,3.31,8.16,.37,2.72,.145)
    for j in range(5):
        box('void',30.01+j*.91,-5.53,3.34,.51,.19,1.85,rot=(-23,0,0))
    arrow('orange',35.83,-5.54,3.34,2.17,1.72)
    for x in (29.43,36.56):bolt((x,-5.54,2.45),(0,-1,0),.24)
    for x,r,m in [(38.16,1.94,'gray'),(39.05,1.71,'black'),(39.86,1.39,'gray'),(40.18,1.13,'void')]:
        tube(m,(x,-3.65,3.1),r,1.16,0,12)
    tube('ice',(40.84,-3.65,3.1),.76,.21,0,12)
    wire('void',[(29,-4.24,3.61),(27,-5.16,3.98),(24.7,-5.22,5.19),(22.61,-4.67,5.71),(20.33,-2.09,5.72)],.31,8)
    wire('orange',[(29,-4.36,3.26),(27,-5.25,3.61),(24.63,-5.33,4.94),(22.47,-4.74,5.49),(20.33,-2.09,5.49)],.111,6)
    for x,y,z in [(28.39,-4.61,3.61),(25.42,-5.21,4.67),(23.41,-4.94,5.43)]:
        tube('steel',(x,y,z),.46,.35,0,9)
    for x,r,l,m in [(44,2.45,3,'black'),(46,2.02,1.1,'gray'),(50.65,1.18,10.29,'void'),(47.85,1.49,1.12,'gun'),(54.24,1.58,2.4,'gun')]:
        tube(m,(x,0,2.5),r,l,0,14)
    for j in range(6):tube('gun',(48.6+.73*j,0,2.5),1.42,.32,0,12)
    for x,r,l,m in [(55,2.03,1.31,'white'),(57.73,1.9,4.64,'gun'),(60.21,2.06,1.58,'black')]:
        arc(m,(x,0,2.5),r,1.18,l,14,lip=.083,label='Muzzle')
    tube('void',(55.28,0,2.5),1.26,.55)
    for j in range(8):
        a=j*45.
        for x in (56.72,58.42):
            box('void',*polar((x,0,2.5),1.86,a),1.05,.15,.63,rot=(0,0,-a),label='Muzzle relief')
def magazine_unit():
    start('kestrel_mag')
    kit.active.extend(split('rifle_mag',LEGACY))
    for s in sides:
        for j in range(3):
            x=11+j*.65
            for k in sides:
                box('gray',x+k*.91,2.277*s,-3-j*4.4,.37,.19,3.08,rot=(-5-4*j,0,0),label='Pressing')
            for k in range(4):
                box('void',x+.12,2.37*s,-3.78-j*4.4+k*.49,.76,.061,.13,rot=(-4-4*j,0,0),label='Count tick')
        box('gun',13.28,s*2.31,-14,5.56,.19,.84,rot=(-13,0,0),label='Floor plate')
        for j in range(4):box('orange',12+.81*j,2.42*s,-13.67-j*.19,.29,.067,.52)
def kestrel():
    start('kestrel_frame')
    firing_grip('kestrel')
    heel()
    kestrel_receiver()
    optics()
    fore_end()
    start('kestrel_action')
    charging()
    magazine_unit()
def save(name):
    rows=[]
    for k in ('frame','action','mag'):
        parts=library.get(name+'_'+k)
        if not parts:continue
        lines=[]
        for mat,a,b,c in triangles(parts):
            values=' '.join(str(x) for x in PALETTE[mat])
            coords=' '.join('0' if abs(q)<.0005 else f'{q:.3f}'.rstrip('0').rstrip('.') for q in a+c+b)
            lines.append(f'{values} {coords}\n')
        (OUT/(name+'_'+k+'.tri')).write_bytes(''.join(lines).encode('ascii'))
        print(name,k,len(lines),len(set(PALETTE[m] for n,m,*_ in parts)))
        rows+=lines
    (OUT/(name+'_preview.tri')).write_bytes(''.join(rows).encode('ascii'))
    print(name,'total',len(rows))
if __name__=='__main__':
    OUT.mkdir(parents=True,exist_ok=True)
    kestrel();save('kestrel')

def courier_lower():
    station('black',[(-6.85,0,1.83,4.44,4.68,.6),(-5.3,0,1.84,5.18,6.24,.63),
        (5.55,0,1.84,5.18,6.24,.63),(6.3,0,1.76,5.06,6.36,.58),
        (16.6,0,1.76,5.06,6.36,.58),(18,0,2.06,4.85,5.18,.49)],'Lower casting')
    station('orange',[(-6.92,0,2.88,4.45,3.82,.58),(-6.2,0,2.81,5.38,4.6,.57),
        (9.36,0,2.81,5.38,4.6,.57),(11.14,0,3.23,5.21,3.76,.46),(17.7,0,3.23,5.21,3.76,.46)],'Enamel undercut')
    box('void',5.72,0,5.16,25.3,4.36,.29,.064,label='Slide bed')
    for s in sides:
        side=(0,s,0)
        box('steel',5.65,1.96*s,5.29,24,.21,.153,label='Guide track')
        panel('Safety surround','gun',(-2.06,2.705*s,2.92),X,Z,6.88,2.82,.21,.44)
        panel('Safety recess','void',(-2.34,2.845*s,2.91),X,Z,5.41,2.31,.12,.33)
        panel('Toggle','steel',(-2.72,2.93*s,3.09),X,Z,3.95,.54,.156,.2)
        for j in range(6):box('gun',-4.24+.32*j,3.026*s,3.08,.1,.08,.42)
        for m,y,r in [('black',2.96,1.06),('gray',3.02,.82),('gun',3.12,.615)]:
            tube(m,(-1.57,s*y,2.86),r,.17,1,16,'Safety spindle')
        bolt((-1.57,s*3.19,2.86),side,.4)
        box('white',-1.55,s*3.213,3.46,.13,.08,.46)
        box('red',-.78,s*3.069,3.53,.27,.081,.18)
        panel('Slide index','black',(5.54,s*2.695,3.4),X,Z,8.96,2.22,.239,.31)
        panel('Slide flange','gray',(5.56,s*2.81,3.31),X,Z,8.44,1.87,.16,.26)
        panel('Commission','void',(5.52,s*2.91,3.35),X,Z,6.2,1.5,.071,.12)
        for j in (1.97,9.07):bolt((j,s*2.917,3.34),side,.33)
        if s<0:glyph('white',3.21,-2.973,3.35,'P9-17',.72)
        else:slant('gold',3.13,s*2.967,3.35,7,.74,1.09,.28,-24)
        for j in (0,1,2):arrow('white',11.58+j*1.23,s*2.628,3.3,.85,2)
        panel('Release','black',(15.95,s*2.639,3.26),X,Z,2.74,2.26,.21,.61)
        tube('brass',(15.94,s*2.79,3.22),.97,.18,1,16)
        pinwheel((15.94,s*2.893,3.22),1,.79,10)
        bolt((15.94,s*2.92,3.22),side,.494)
        panel('Deck','gun',(10.52,s*2.543,.19),X,Z,10.78,1.77,.18,.39)
        for j in range(6):panel('Dust vents','void',(7.98+j*1.19,2.654*s,.235),X,Z,.9,.65,.11,.14)
        for x in (5.98,15.13):bolt((x,s*2.67,.29),side,.37)
        bolt((3.65,s*2.576,-.26),side,.49)
    # Asymmetric, recessed rear striker well beside the operator badge.
    panel('Breech','gun',(-6.99,.35,2.85),Y,Z,3.34,3.82,.26,.41)
    for mat,x,rad in [('void',-7.12,1.37),('steel',-7.21,1.15),('black',-7.32,.9)]:
        tube(mat,(x,.44,2.87),rad,.2,0,20)
    arc('brass',(-7.43,.44,2.87),.733,.564,.08,17,a=35,b=326)
    bolt((-7.46,.44,2.87),(-1,0,0),.42)
    for s in sides:
        bolt((-7.17,1.55,2.86+s*1.39),(-1,0,0),.245)
    station('gun',[(8,0,-1.45,3.11,1.65,.4),(9.4,0,-1.84,3.94,2.45,.62),(15.9,0,-1.84,3.94,2.45,.62),(16.49,0,-1.74,3.59,2.19,.48)],'Lumen module')
    for s in sides:
        bolt((9.86,s*1.991,-2.02),(0,s,0),.35)
        box('black',13.16,s*1.957,-2,4.67,.15,.73,.039)
        slant('gray',11.45,s*2.06,-2,8,.484,.49,.19,-23)
    arc('steel',(16.81,0,-1.855),1.22,.957,1.13,16,lip=.12)
    tube('black',(17.13,0,-1.855),.996,.22)
    tube('ice',(17.23,0,-1.855),.632,.09)
    arc('gun',(20.57,0,2.5),1.74,.855,6.81,20,lip=.19,label='Exposed barrel')
    for i in range(3):
        x=18.55+1.93*i
        arc('black',(x,0,2.5),2.16,1.66,1.43,20,lip=.195)
        arc('gray',(x+.47,0,2.5),2.19,2.01,.23,20)
        for s in sides:box('brass',x-.12,2.135*s,2.5,.484,.09,.33)
    arc('steel',(23.73,0,2.5),1.94,1.29,.54,24,lip=.096)
    arc('void',(23.46,0,2.5),1.47,.772,.69,24)
def courier_top():
    station('gun',[(-6.47,0,6.64,4.82,2.38,.28),(-5.9,0,6.68,5.54,2.64,.43),
          (13.69,0,6.68,5.54,2.64,.43),(16.62,0,6.48,4.53,2.21,.43),
          (20.81,0,6.48,4.53,2.21,.43),(21.36,0,6.39,4.05,1.85,.32)],'Reciprocating slide')
    for s in sides:
        panel('Rail','black',(4.11,2.72*s,6.64),X,Z,19.86,1.87,.16,.38)
        for j in range(8):
            x=-5+j*.628
            panel('Rake','gray',(x,2.84*s,6.61),(.32,0,.95),(-.95,0,.32),1.77,.336,.19,.081)
            box('steel',x-.066,s*2.958,6.57,.072,.071,1.31,rot=(-18,0,0),label='Worn facet')
        panel('Chamber edge','steel',(4.575,s*2.828,6.62),X,Z,8.05,1.44,.167,.28)
        panel('Darkwell','void',(4.53,s*2.929,6.62),X,Z,7.56,1.15,.12,.19)
        for j in range(3):
            panel('Lock','brass' if j==0 else 'gun',(2+j*2.34,s*2.996,6.62),X,Z,1.95,.79,.136,.15)
            box('white' if j==0 else 'gray',1.78+j*2.34,s*3.086,6.625,.84,.071,.147)
        slant('orange',9.41,s*2.824,6.625,7,.58,1.42,.31,-18)
        panel('Muzzle cage','black',(18.29,s*2.283,6.48),X,Z,4.49,1.22,.13,.244)
        for j in range(4):box('steel',17.03+.72*j,s*2.38,6.48,.232,.098,.81,rot=(-18,0,0))
        box('orange',4.68,s*1.958,8.01,17.54,.401,.126,label='Chamfer strip')
    panel('Rear lock','black',(-6.56,0,6.65),Y,Z,4.73,2.14,.34,.36)
    panel('Maker','gray',(-6.736,0,6.69),Y,Z,2.88,1.63,.1,.218)
    panel('Maker recess','void',(-6.799,0,6.69),Y,Z,2.63,1.47,.07,.168)
    glyph('white',-6.869,-1.062,6.69,'P9',.935,True)
    for s in sides:
        bolt((-6.764,s*1.87,6.685),(-1,0,0),.36)
        for j in range(4):box('steel',-5.09+.42*j,s*1.67,8.11,.18,.75,.2)
    panel('Roof inlay','black',(5.35,0,8.045),X,Y,14.36,3.3,.153,.31)
    panel('Barrel reveal','brass',(5.37,0,8.135),X,Y,8.91,1.8,.096,.28)
    for j in range(8):
        box('void',2.07+j*.935,0,8.224,.57,1.26,.145,.048,label='Cooling slot')
    for x in (-.455,11.1):bolt((x,0,8.188),Z,.534)
    box('black',-3.85,0,8.328,3.39,5.4,.654,.11,label='Dovetail')
    for s in sides:
        station('black',[(-5.74,1.78*s,9.06,1.46,1.49,.22),(-4.81,1.81*s,9,1.52,1.61,.189),(-2.24,1.98*s,8.71,.87,.83,.137)],'Rear sight')
        panel('Sight face','gun',(-5.75,s*1.777,9.083),Y,Z,1.19,1.2,.091,.149)
        arc('steel',(-5.831,1.777*s,9.115),.435,.3,.11,14)
        tube('ice',(-5.835,1.777*s,9.115),.279,.094,0,14)
        for j in range(5):box('gray',-5.38+j*.397,s*2.53,9.01,.151,.114,.72,rot=(15,0,0))
    panel('Front shoe','black',(17.67,0,7.745),X,Y,4.28,2.42,.384,.33)
    station('black',[(16.49,0,8.734,1.251,2,.126),(17.81,0,8.734,1.251,2,.126),(19.5,0,8.11,.88,.65,.115)],'Front blade')
    box('white',16.42,0,9.05,.18,.74,1.164)
    box('red',16.305,0,9.05,.123,.481,.96)
def courier():
    start('courier_frame')
    firing_grip('courier')
    courier_lower()
    start('courier_action')
    courier_top()
if __name__=='__main__':
    courier();save('courier')
