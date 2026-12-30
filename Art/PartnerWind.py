"""Fin and Lux. Local, right-handed fabrication of the two flying escorts."""
from PartnerWorks import *

def airfoil(m,s,rows,title,n=22):
    # Closed lenticular section with dense vertices over the leading edge.
    n=lod(n,8)
    shells=[]
    for y,back,front,z,h in rows:
        shell=[]
        for i in range(n):
            theta=i*tau/n
            x=(back+front)*.5+(front-back)*.5*cos(theta)
            v=copysign(abs(sin(theta))**.78,sin(theta))
            shell.append((x,s*y,z+h*v))
        shells.append(shell)
    loft(title,m,shells)

def finskin(s,rows,role,trim,feather):
    # Each spar covers a flexure joint and overlaps the adjoining wing by
    # about a centimetre. Both positive and negative angles retain an edge.
    airfoil(role,s,rows,'Hydrofoil',30)
    lead=[(high-.36,y*s,z) for y,low,high,z,h in rows]
    back=[(low+.41,y*s,z) for y,low,high,z,h in rows]
    track(trim,lead,[max(.41,h*.41) for y,b,f,z,h in rows],'Leading edge',8)
    track('night',back,[max(.37,h*.41) for y,b,f,z,h in rows],'Trailing edge',7)
    if d.low:return
    for q in (.21,.64):
        p=[]
        for y,b,f,z,h in rows:
            p.append((b+(f-b)*q,y*s,z+h*(.9 if q<.5 else .99)+.09))
        track('shade' if q<.5 else 'gold',p,.32,'Copper trace',6)
    for i,(y,b,f,z,h) in enumerate(rows[1:-1]):
        if i>0 and not i%2:continue
        x=.61*b+.39*f
        hub('night',(x,y*s,z+h),1.37,.37,11,Z,'Spot seat')
        hub('snow' if i%2 else 'sun',(x,y*s,z+h+.23),.83,.31,9,Z,'Pearl')
    for y,b,f,z,h in rows[1:-1]:
        if not feather:break
        strut('peak',(b+.7,y*s,z-.12),(b-3.85,(y+1.8)*s,z-.46),.8,.13,7,'Spray finger')

def fin_disc():
    airfoil('snow',1,[(-12,-12,9,-2.54,2.8),(-7,-15,13,-2.1,4.6),
        (0,-17,15,-2.3,5.41),(7,-15,13,-2.1,4.6),(12,-12,9,-2.54,2.8)],'White underside',20)
    dorsal('hide',[(-17,0,.1,6.31,4.15),(-14,0,.6,10.1,5.98),(-11,0,.75,12.37,6.98),
        (-7,0,1,13.67,7.65),(-3,0,1,14.36,8.12),(0,0,1,14.65,8.21),
        (4,0,1,14.34,8.08),(8,0,.8,13.82,7.51),(12,0,.6,13.64,6.77),(16,0,0,9.34,5.6)],'Reef glass',28)
    for s in sides:
        medallion(2,12.7,.3,5.4,s,'trim','night','cue')
        # Under-wing ducts are also readable to the player looking up.
        hub('night',(-1,8.61*s,-5.49),4.03,2.51,lod(16,6),Z,'Thruster')
        hub('cue',(-1,8.61*s,-6.79),2.69,.68,lod(14,6),Z,'Thruster lamp')
        if d.low:continue
        rim('trim',(-1,8.61*s,-6.56),3.69,.57,1.4,18,2,label='Nozzle ring')
        for k in range(5):
            t=k*tau/5
            strut('joint',(-1+1.72*cos(t),8.61*s+1.72*sin(t),-7.14),
                (-1+3.64*cos(t+.42),8.61*s+3.64*sin(t+.42),-7.01),.31,.38,6,'Stator')
        cable('ink',s,[(-14,4.3,5.67),(-7,7.1,7.33),(.2,7.6,8.26),(6.9,7.86,7.21),(11.11,8.1,6.42)],.53,7,'Current line')
        cable('cue',s,[(-13,4.6,5.99),(-7,7.42,7.67),(.2,7.91,8.62),(6.9,8.1,7.59),(10.91,8.24,6.69)],.23,6,'Signal wire')
        for i in range(4):
            x=-10.3+i*3.1
            cable('root',s,[(x,1.89,-6.81),(x+.84,5.16,-6.73),(x+.22,8.44,-5.9)],.44,6,'Gill slit')
    hub('root',(-1.4,0,8.27),4.71,2.62,lod(16,7),Z,'Capacitor dome')
    hub('cue',(-1.4,0,9.66),3.16,1.04,lod(15,7),Z,'Arc reactor')
    if not d.low:
        rim('trim',(-1.4,0,9.11),4.54,.73,1.59,18,2,label='Generator rim')
        for k in range(6):
            a=k*tau/6
            screw('edge',(-1.4+3.85*cos(a),3.85*sin(a),9.89),Z,.41,.48,'Pin')
        band('shade',0,2.08,[(-7,6.56),(-9,9.13),(-15.41,13.53),(-13.84,5.33)],'Dorsal')
        track('sun',[(-7,0,6.94),(-9.1,0,9.11),(-15.14,0,13.54)],(.54,.58,.24),'Fin rim')

def fin_head():
    rolled('night',[(-9,0,-.36,8.84,5.41),(-4,0,.01,12.77,6.77),(1,0,0,14.68,6.88),
        (5,0,-.41,13.56,6.23),(9.1,0,-.44,10.72,4.48),(11.24,0,-.41,6.38,3.11)],'Ray visor',22)
    sculpt('mask',[(-.2,-.31,0,10.51,14.96,.84),(2.3,-.36,0,10.81,14.56,.77),
        (4.23,-1.42,0,10.48,13.96,.86),(6.68,-1.9,0,8.93,12.25,.87),
        (7.71,-2.47,0,6.11,8.34,.92)],lod(22,8),'Tidal glaze')
    for s in sides:
        pebble('shade',(5.84,9.7*s,2.62),(4.84,5.28,4.74),.85,14,6,'Cowl')
        pebble('ink',(6.47,9.7*s,2.34),(4.26,4.71,3.93),.84,13,6,'Eye socket')
        cable('snow',s,[(9.52,.6,-1.41),(9.46,5.67,-1.25),(9.11,9.73,-1.48),
              (7.15,13.02,-.83),(1.17,14.6,-.62)],1.06,lod(8,5),'Gasket')
        if d.low:continue
        cable('trim',s,[(10.82,3.38,2.11),(9.04,6.11,5.19),(6.86,9.12,6.71),
                 (4.1,12.72,5.43),(.3,14.62,2.51)],.46,7,'Canopy lip')
        medallion(-.44,13.37,1.87,2.83,s,'trim','ink','accent')
        for j in range(4):
            x=1.32-j*2.24
            screw('peak',(x,s*3.81,7.65),Z,.58,.73,'Locator stud')
    nozzle(11.5,-1.24,1.68)
    if not d.low:
        jewel('trim',(10.77,0,2.18),2.11,2.14,1.09,5,'Arc lens')
        jewel('sun',(11.13,0,2.16),1.28,1.41,1.21,5,'Arc cap')

def fin_detail(j,name,s):
    if name=='jaw':
        rolled('snow',[(-3,0,-.49,7.91,2.04),(.1,0,-1.14,9.31,1.82),(4.01,0,-1.19,7.06,1.95),
            (5.61,0,-.87,3.69,1.22)],'Mobile intake')
        face('ink',5.24,0,-1.01,1.21,10.11,2.38,.99,'Water intake')
        face('cue',5.87,0,-1.01,.77,8.57,1.21,.53,'Arc channel')
        if not d.low:
            for i in (-3,-1,1,3):face('trim',6.29,i,-1.04,.51,.39,1.53,.16,'Slat')
    elif name.startswith('horn'):
        p=[(-1,0,0),(2.7,2.01*s,-.1),(6.3,4.27*s,-.32),(9.6,5.31*s,.08),
           (12.41,5.96*s,1.32),(13.79,5.29*s,3.61)]
        track('shade',p,[2.81,2.85,2.49,1.87,1.22,.19],'Cephalic horn',12)
        track('sun',[(x,y-.87*s,z+.46)for x,y,z in p],[1.04,1.14,1.12,.92,.66,.16],'Horn trim',7)
        if not d.low:
            for k in (1,2,3):
                hub('trim',p[k],2.86-(k-1)*.48,.65,12,X,'Horn collar')
            track('peak',[(x,y+1.33*s,z-.33)for x,y,z in p[:4]],[1.21,1.74,1.51,.36],'Horn vane',8)
    elif name.startswith('shoulder'):
        finskin(s,[(-2,-15.6,13.1,0,3.17),(0,-17.32,14.3,.2,3.36),
          (3,-18.54,14.27,.66,3.57),(6,-18.76,13.29,.91,3.18),
          (9,-18.3,12.42,.85,2.94),(11.71,-17.24,11.36,.61,2.74),
          (14.4,-16.48,9.88,.14,2.33),(15.9,-15.73,9.11,0,1.61)],'wing','accent',False)
        hub('trim',(-2,.21*s,.61),3.33,7.93,lod(11,6),X,'Wing axle')
        if not d.low:
            for k in (5,8,11):
                track('snow',[(-11.4,s*k,-2.43),(-7.14,s*(k+.6),-2.83),(-3.34,s*(k+.7),-2.63)],.44,'Gill louver')
    elif name.startswith('elbow'):
        finskin(s,[(-1.41,-15.22,9.81,.03,1.87),(0,-15.54,10.56,.01,2.23),
           (2.54,-14.57,9.27,.12,2.38),(5,-13.49,7.74,.21,2.09),
           (8,-13.11,5.96,.42,1.93),(11,-13.23,3.71,.24,1.71),
           (13.33,-13.04,2.57,.11,1.07)],'wing','gold',True)
        hub('trim',(-1,.09*s,0),2.37,15.38,lod(11,5),X,'Elbow axle')
    elif name.startswith('tip'):
        finskin(s,[(-1.16,-10.8,4.72,.06,1.61),(0,-11.13,5.01,.14,1.78),
            (2.22,-11.64,3.74,.53,1.82),(5,-12.76,.99,.78,1.51),
            (7.61,-14.31,-2.54,1.33,1.21),(9.74,-15.83,-6.73,2.16,.87),
            (11.04,-17.29,-10.47,3.17,.67),(12.9,-20.14,-18.24,5.09,.37)],'wing','cue',False)
        hub('trim',(-3.29,.14*s,0),1.91,9.23,lod(10,5),X,'Tip bearing')
    else:
        k=j-13
        r=(4.29,3.11,2.12,1.77)[k]
        rolled('tail' if k<2 else 'night',[(-10.91,0,0,.63*r,.59*r),(-7.08,0,.1,.78*r,.76*r),
            (-1.04,0,0,r,.91*r),(.91,0,0,.81*r,.76*r)],'Barb link',12)
        hub('trim',(-1.54,0,0),r*1.03,1.01,lod(11,5),X,'Tail ring')
        if k==3:
            for i in sides:
                cable('cue',i,[(-3,1,0),(-6,1.91,.44),(-10,1.37,.83),(-15.1,0,1.96)],
                      (.91,1.27,.78,.16),lod(7,4),'Barb glass')
            track('peak',[(-3.3,0,.5),(-8.77,0,1.97),(-15.43,0,4.77)],(1.58,1.41,.18),'Stinger')
        elif not d.low:
            for i in sides:
                track('accent',[(-1.23,r*.91*i,.16),(-4.77,r*.84*i,.42),(-9.89,.67*r*i,.31)],.4,'Trace')
                screw('gold',(-3.31,r*.88*i,.32),Y,.67,.79,'Pivot')

def lux_body():
    rolled('root',[(-12,0,0,3.83,4.18),(-8,0,.31,7.26,7.27),(-2,0,.21,8.11,8.76),
           (4,0,.52,8.44,8.42),(9,0,1.81,6.32,7.31),(12,0,2.24,4.44,4.44)],'Thorax',18)
    dorsal('hide',[(-10,0,4,4.06,4.09),(-8,0,4.61,6.78,5.17),(-4,0,5.11,7.08,5.44),
           (1,0,5.12,7.74,5.47),(6,0,4.76,6.41,5.22),(9,0,3.21,5.7,4.86)],'Violet dorsal glass',24)
    for s in sides:
        medallion(.32,7.38,1.28,3.68,s,'trim','ink','cue')
        for j in range(lod(4,2)):
            x=-6.2+3.52*j
            cable('snow' if j%2 else 'peak',s,[(x+1.7,5.71,-2.56),(x,7.16,-4.87),
               (x-2.9,6.42,-7.11)],(1.68,1.77,.24),lod(8,5),'Pollen ruff')
        if not d.low:
            track('gold',[(-8.7,3.1*s,8.91),(-4.22,5.3*s,9.21),(1.74,5.88*s,9.01),
                   (6.61,4*s,8.42)],.48,'Spline')
    hub('trim',(-1.11,0,10.18),3.01,1.41,lod(15,6),Z,'Beacon cap')
    hub('cue',(-1.11,0,11.19),2.09,1.15,lod(13,6),Z,'Violet beacon')
    if not d.low:
        for j in range(6):
            t=j*tau/6
            screw('sun',(-1.11+2.57*cos(t),2.57*sin(t),10.96),Z,.31,.47,'Clasp')
        for i in range(4):
            hub('gold',(-6.91+3.46*i,0,-7.79),.91,.93,7,Z,'Girdle stud')

def lux_head():
    rolled('shade',[(-10,0,0,4.9,5.78),(-6.51,0,0,9.36,8.45),(-2,0,.67,11.74,9.89),
       (3,0,.2,12.33,9.32),(7.42,0,-.27,9.69,7.42),(9.47,0,-1.03,4.19,4.91)],'Head casing',20)
    sculpt('mask',[(1,-1,0,9.22,12.28,.83),(3.4,-1.36,0,9.68,12.11,.84),
      (6.42,-2.21,0,8.98,10.79,.86),(8.83,-2.54,0,6.82,8.12,.88),
      (10.59,-2.77,0,3.5,4.14,.91)],lod(24,8),'Lunar crown')
    for s in sides:
        pebble('ink',(4.82,s*7.52,1.42),(5.12,6.03,6.39),.96,14,7,'Optical pod')
        pebble('snow',(4.74,s*5.63,-4.62),(4.73,6.12,3.87),.78,12,5,'Felt cushion')
        cable('peak',s,[(6.84,1.73,5.12),(5.47,3.52,7.69),(3.38,7.04,8.14),
                        (1.02,10.45,5.81),(-.83,11.84,2.96)],1.16,lod(9,5),'Orbit hood')
        if d.low:continue
        medallion(-2.74,11.07,.29,3.48,s,'trim','night','accent')
        cable('brass',s,[(7.24,1.51,5.66),(6.33,3.5,7.8),(4.21,7.42,8.46),
                      (1.65,10.22,6.73),(.62,11.74,4.56)],.47,7,'Diadem edge')
        for k in range(4):
            x=1.69-k*1.87
            cable('snow' if k%2 else 'peak',s,[(x,7.32,-4.51),(x-1.6,10,-4.93),
                    (x-4.01,13.81,-6.31-k*.57)],(1.61,1.93,.16),7,'Fur tendril')
    jewel('gold',(8.41,0,4.31),2.31,3.37,2.79,4,'Forehead setting')
    jewel('accent',(9.35,0,4.47),1.62,2.64,1.74,4,'Rose opal')
    nozzle(10.3,-1.79,1.56)

def luxe_wing(s,fore):
    if fore:
        rows=[(-1.42,-4.17,6.56,.42,1.67),(.1,-5.43,7.7,.5,2.12),
          (3.84,-7.23,10.73,.93,2.37),(8.72,-8.78,14.31,1.62,2.41),
          (14.28,-8.42,17.76,2.18,2.17),(21.48,-7.88,19.71,2.29,1.97),
          (25.77,-7.19,19.07,2.24,1.76),(29.73,-6.4,17.64,1.93,1.51),
          (33.89,-5.29,16.57,1.41,1.32),(36.6,-2.12,15.02,1.03,1.08),
          (39.72,3.56,12.09,.53,.76),(41.97,8.21,10.04,.31,.41)]
        airfoil('wing',s,rows,'Lunar ocellus',36)
    else:
        rows=[(-1.4,-6.2,4.46,.01,1.57),(0,-7.23,5.61,.31,1.63),
          (4.12,-13.72,5.4,-.12,1.94),(8.4,-17.11,4.91,-.62,2.15),
          (13.29,-19.28,4.02,-.9,2.19),(16.81,-19.11,3.23,-.76,1.77),
          (21.92,-16.66,1.62,-.21,1.47),(26.76,-13.22,-.12,.61,1.34),
          (30.53,-10.13,-2.1,1.01,1.01),(32.94,-6.61,-5.34,1.12,.38)]
        airfoil('wing',s,rows,'Hindwing',28)
    leading=[(f-.24,s*y,z) for y,b,f,z,h in rows]
    trailing=[(b+.26,s*y,z) for y,b,f,z,h in rows]
    track('gold' if fore else 'accent',leading,[max(.39,h*.58) for y,b,f,z,h in rows],'Wing rib',8)
    track('root',trailing,[max(.52,h*.67) for y,b,f,z,h in rows],'Selvedge',9)
    hub('trim',(.06,.1*s,.17),2.62 if fore else 2.03,7.94,lod(14,7),X,'Wing axle')
    if fore:
        # A glass star tracks the painted false eye on the articulated wing.
        for sign in sides:
            hub('cue',(4.47,28.74*s,1.99+1.41*sign),1.11,.61,lod(10,5),Z,'Light pupil')
    else:
        for sign in sides:
            x=-10.21;y=17.1*s;z=-.77+sign*1.75
            hub('root',(x,y,z),5.71,1.04,lod(16,7),Z,'Peacock ring')
            hub('sun',(x,y,z+.41*sign),4.89,.69,lod(16,7),Z,'Gold ring')
            hub('shade',(x,y,z+.67*sign),3.79,.62,lod(16,7),Z,'Purple ring')
            hub('accent',(x,y,z+.92*sign),2.82,.46,lod(14,6),Z,'Rose ring')
            hub('snow',(x+.67,y+.53*s,z+1.18*sign),1.36,.36,lod(10,5),Z,'Silk center')
    if d.low:return
    for sign in sides:
        for q in (.07,.92):
            line=[(b+q*(f-b),y*s,z+sign*h*.64) for y,b,f,z,h in rows]
            track('sun' if q<.5 else 'peak',line,.31,'Filigree',6)
        for k,(y,b,f,z,h) in enumerate(rows[2:-2]):
            x=b+.16*(f-b)
            screw('cue' if fore and k%2==0 else 'ivory',(x,y*s,z+sign*h*.86),Z,.71,.66,'Wax bead')
        if fore:
            track('trim',[(0,0,1.52*sign),(3,9.4*s,1.62+2.31*sign),(7.7,16.1*s,2.19+2.18*sign),
                (15.42,24.7*s,2.33+1.42*sign),(13.37,35.1*s,1+1.01*sign)],.28,'Spar vein')
        else:
            for k in range(4):
                y=7.11+2.51*k
                track('peak',[(-3.1,s*1.23,1.27*sign),(-5.43,s*y,-.54+1.92*sign),
                   (-12.32,s*(y+2.44),-.54+1.43*sign)],.27,'Wing vein',5)

def lux_detail(j,name,s):
    if name=='siphon':
        def spiral(u):
            r=5.71*(1-u*.86);theta=2.21-u*7.72
            return (2.39+r*cos(theta),0,-3.25+r*sin(theta))
        p=[spiral(i/lod(21,9)) for i in range(lod(22,10))]
        track('gold',p,[.9-.37*i/(len(p)-1) for i in range(len(p))],'Coiled siphon')
        pebble('cue',p[-1],(1.37,1.37,1.37),1,9,4,'Pollen lantern')
        if not d.low:
            for i in (4,11,15):
                hub('trim',p[i],1.27,1.72,9,Y,'Swivel')
    elif name.startswith('fan'):
        def stalk(t):return (1.12+5.41*t-4.97*t*t,s*(.44+9.58*t+3.42*t*t),.22+24*t-8.7*t*t)
        n=lod(12,5)
        track('gold',[stalk(i/n) for i in range(n+1)],[1.11-.66*i/n for i in range(n+1)],'Antenna stem',8)
        pebble('sun',stalk(1),(1.11,1.44,1.36),.92,10,4,'Antenna cap')
        hub('trim',stalk(0),1.97,2.34,lod(12,6),Z,'Antenna base')
        for i in range(lod(10,5)):
            t=(i+1)/(lod(10,5)+1)
            x,y,z=stalk(t)
            size=.37+.63*sin(t*pi)
            for side in sides:
                start=(x,y,z)
                end=(x+1.14,y+s*(2.31+side*3.54*size),z+1.73-side*2.92*size)
                strut('accent' if i%3 else 'snow',start,end,.75,.12,6,'Antenna comb')
    elif name.startswith(('fore','hind')):luxe_wing(s,name.startswith('fore'))
    elif name.startswith('silk'):
        p=[(0,0,0),(-5.26,2.41*s,-1.02),(-10.41,4.84*s,-3.34),
           (-13.51,5.02*s,-6.06),(-17.16,2.73*s,-7.69)]
        track('shade',p,(1.64,2.35,1.71,1.19,.24),'Tail streamer')
        track('sun',[(x,y+.66*s,z+.51)for x,y,z in p],(.73,.82,.76,.58,.23),'Streamer rim')
        if not d.low:
            for i in (1,2):
                hub('trim',p[i],2.34-.11*i,.97,10,X,'Ribbon clasp')
            pebble('accent',p[3],(2.84,2.74,1.83),.9,8,4,'Teardrop')
    elif name=='abdomen':
        rolled('tail',[(-15,0,.14,1.61,1.18),(-12,0,.53,4.22,3.19),(-9,0,.23,5.57,4.71),
               (-6,0,.11,6.57,5.92),(-3,0,.04,6.84,6.48),(.97,0,0,5.91,5.79)],'Abdomen',18)
        for x,r in ((-3.63,6.88),(-7.76,5.97),(-11.78,4.37)):
            hub('trim',(x,0,0),r,1.1,lod(12,6),X,'Abdominal band')
        pebble('cue',(-14.42,0,.39),(4.51,3.96,3.93),.92,14,6,'Moon lantern')
        if not d.low:
            for i in range(4):
                t=tau*i/4
                track('root',[(-11,4.57*cos(t),4.57*sin(t)),(-15,4.13*cos(t),4.13*sin(t)),(-19,.42*cos(t),.42*sin(t))],
                       (.73,.65,.21),'Lantern rib')
    elif name.startswith(('hand','leg')):
        front=name.startswith('hand')
        paths=[[(0,0,0),(3.24,s*2.89,-3.49),(5.12,s*3.12,-7.18),(8.61,s*1.87,-7.71)]] if front else [
            [(0,0,0),(-.9,s*3.21,-4.46),(-2.34,s*4.23,-7.17),(-4.61,s*3.84,-10.37)],
            [(0,0,0),(-5.74,s*3.46,-1.48),(-8.36,s*5.1,-5.73),(-10.12,s*4.33,-8.74)]]
        for p in paths:
            track('joint',p,[1.76,1.58,1.07,.48],'Tarsus')
            hub('trim',p[1],1.76,2.51,lod(11,5),Y,'Coxa')
            pebble('sun',p[-1],(1.44,1.19,1.08),.96,9,4,'Pollen pad')
            if not d.low:beam('accent',p[1],p[2],1.43,1.16,9,'Brace')
    else:raise KeyError(name)

def component(a,j,name,s):
    if j in (3,4):eye(a,s)
    elif a==8:
        if j==0:fin_disc()
        elif j==1:fin_head()
        else:fin_detail(j,name,s)
    elif a==10:
        if j==0:lux_body()
        elif j==1:lux_head()
        else:lux_detail(j,name,s)
    else:raise KeyError((a,j))
