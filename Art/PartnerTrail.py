"""Rime, Brim and Mica. Original ceramic field machines, in local centimetres."""
from PartnerWorks import *

def rime_body():
    rolled('root',[(-22,0,1,5,7,.86),(-17,0,0,10.7,10.7,.89),
        (-2,0,0,12,10.3,.9),(12,0,-.6,14.4,13.3,.82),
        (18,0,.5,12,11,.9),(22,0,0,8,7,.9)],'Vacuum jacket')
    rolled('snow',[(-18,0,-3,5.6,6.8,.82),(2,0,-4,10.4,8.7,.85),
        (12,0,-4.1,10.8,10.5,.74),(22,0,-1,8,8.1,.82)],'Chest bib')
    dorsal('hide',[(-23.2,0,4,4.9,6,.92),(-19,0,5,10,8.5,.9),(-14,0,5,12,9.1,.86),
      (-9,0,4,12.4,9.15,.79),(-4,0,4,12.4,9.4,.76),(1,0,4,12.8,10,.77),
      (6,0,4,13.8,10.55,.8),(11,0,4.6,14.45,11.25,.83),(16,0,4.1,13,11,.91),
      (20,0,4.6,10.8,9.45,.94),(22,0,4,8.1,7.3,.9)],'Snow rosettes',26)
    for s in sides:
        medallion(1.5,12.8,2.7,5.72,s,'trim','night','cue')
        hub('cue',(1.5,s*16.05,2.7),2.18,1.1,lod(11,5),Y,'Frost cell')
        cable('night',s,[(-18,9.3,8.4),(-12,11.8,8.7),(-3,12.7,7.3),(3,14.2,5.3),(9.8,14.1,3.9)],
             lod(.77,.52),lod(8,4),'Shoulder seam')
        band('peak',s*11.8,1.89,[(-19,5),(-8,7),(-10,-.52),(-16,-1)],'Flank vane')
        if d.low:continue
        for k in range(3):
            x=-16.7+2.86*k
            band('root',s*12.86,.79,[(x,5.2),(x+1.56,5.24),(x+.16,.92),(x-1.44,1.08)],'Cooling slit')
        for k in range(6):
            angle=k*pi/3
            screw('edge',(1.5+4.04*cos(angle),15.8*s,2.7+4.04*sin(angle)),Y,.37,.46,'Reactor cap')
        cable('accent',s,[(18,10.4,7),(13.1,12.65,9.2),(6.3,13.1,8.6),(2.4,13.3,6.7)],.36,7,'Cold return')
        for x,y,z,r in ((-18,9.2,10.6,1.4),(-11.6,9.1,11.15,1.54),
                         (-8,6.97,11.96,1.27),(7.36,10.7,11.88,1.87),(11.7,8.6,13.74,1.4)):
            pebble('shade',(x,y*s,z),(r*1.27,r,.62),.9,8,3,'Rosette')
    if not d.low:
        for x in (-9,-4,1,6):
            z=13.48+(x+9)*.11
            crown('joint',x,0,z,3.48,5.3,1.42,.67,'Spine hinge')
            crown('edge',x+.23,0,z+.67,2.5,4.18,.65,.58,'Spine ridge')
        track('trim',[(-14,0,13.5),(-8,0,13.17),(4,0,14.64),(11,0,15.77)],.74,'Backbone')

def rime_head():
    rolled('root',[(-12,0,-.37,6.3,6.34,.9),(-8.46,0,.17,11.44,10.94,.79),
       (-2,0,.47,14.63,11.41,.81),(5.3,0,.21,14.9,10.29,.77),
       (12.42,0,.11,11.7,7.78,.79),(13.53,0,-.7,7.82,6.64,.91)],'Lynx visor',20)
    sculpt('mask',[(-1,-4,0,7.31,13.92,.79),(3.9,-2,0,10.6,15.28,.85),
       (7.23,-1.23,0,12.55,14.88,.85),(9.21,-1.74,0,12.21,13.8,.84),
       (11.74,-2.2,0,10.13,11.7,.94),(13.22,-3.1,0,6.1,7.54,.9),
       (13.62,-3.32,0,3.45,4.33,.9)],lod(24,9),'Crown enamel')
    for s in sides:
        pebble('black',(9.53,8.1*s,1.73),(4.94,5.75,5.58),.85,14,6,'Eye socket')
        pebble('snow',(10.82,5.31*s,-4.26),(5.12,5.64,3.64),.8,13,5,'Muzzle cushion')
        wrap('snow',14.78,2.42,s,[(2.98,6.12),(6.77,9.34),(13.48,8.89),
            (14.03,6.72),(5.73,5.38)],'Ice brow',.83,.24)
        wrap('peak',14.4,1.64,s,[(9.54,-5.83),(12.05,-2.91),(15.31,-2.2),(17.23,-6.8),(12.54,-6.47)],
             'Cheek shield',.87,.31)
        if d.low:continue
        cable('night',s,[(12,1.8,5.31),(12.5,5.72,8.15),(8.97,10.36,9.63),
                         (3.63,13.62,7.43),(-4.8,14.64,4.93)],.58,7,'Frown line')
        cable('trim',s,[(13.77,3.54,6.28),(13.15,6.88,7.49),(11.1,11.51,7.1)],.45,7,'Forehead braid')
        for i in range(3):
            a=3.56+1.61*i
            hub('root',(15.43,s*a,-4.06+.7*(i%2)),.36,.69,7,X,'Whisker root')
            cable('edge',s,[(13.8,7.4,-3.19-i*.63),(14.3,12,-3.1-i*1.27),
                (12.7,17.3+i,-2.4-i*1.96),(9.87,21.4-i,-1.64-i*2.82)],(.28,.23,.15,.075),5,'Whisker')
        medallion(-5.3,13.88,1.84,3.91,s,'trim','ink','accent')
    # The dark nose and paired bright fangs sit above the emitter.
    plate('night',16.38,2.11,[(-3.01,-1.71),(-2.63,-.11),(2.63,-.11),(3.01,-1.71),(0,-3.65)],'Nose',.73)
    nozzle(17.55,-3.78,1.12)
    for s in sides:strut('ivory',(13.3,s*6.13,-5.85),(14.05,s*5.37,-9.58),1.26,.21,9,'Fang')
    wrap('snow',13.52,2.28,1,[(-2.66,9.3),(0,11.8),(2.66,9.3),(1.44,3.74),(0,1.43),(-1.44,3.74)],
        'Bridge',.82,.16)
    if not d.low:
        jewel('shade',(14.39,0,7.98),2.59,3.91,1.84,4,'Diadem')
        jewel('trim',(15.05,0,8.1),1.95,2.83,1.22,4,'Gold setting')
        jewel('accent',(15.81,0,8.28),1.16,1.79,.83,4,'Glacier seal')

def rime_ear(s):
    sculpt('night',[(-2,0,0,3.95,5.1,.86),(1,0,.57*s,5.3,6.2,.85),(6,-.1,2.4*s,3.89,4.94,.92),
      (11,-1.12,4.2*s,2.41,2.9,.92),(15,-2.3,5.33*s,.71,.82,.98)],lod(12,6),'Lynx ear')
    k=len(d.current)
    plate('snow',3.63,1.71,[(s*y,z)for y,z in [(-4.8,.87),(-3.14,4.91),(5.51,14.96),(6.1,3),(4.13,.44)]],'Ivory rim',.91)
    plate('shade',4.24,1.53,[(s*y,z)for y,z in [(-2.41,2.07),(4.57,12),(4.4,2.77),(2.67,1.04)]],'Deep ear',.86)
    plate('cue',4.91,1.28,[(s*y,z)for y,z in [(-.73,2.26),(3.8,8.98),(3.29,2.31)]],'Frost sensor',.8)
    fit_after(k,lambda x,y,z:(x-z*.1-z*z*.016,y,z))
    for t in (-1,0,1):
        if d.low and t:continue
        track('night' if t!=1 else 'shade',[(-1.89,s*(5.4+t*.53),13.5),(-2.65,s*(5.28+.87*t),16.7),
            (-3.9+t*1.43,s*(5.88+1.22*t),21.8-2.81*abs(t))],[.87,.56,.11],'Ear tuft',6)
    if not d.low:
        hub('trim',(-2.42,5.27*s,15.47),1.39,1.56,10,Z,'Tuft clasp')
        for j in range(2):
            edge_y=6.15-.18*j
            screw('gold',(3.21,s*edge_y,2.21+j*1.55),X,.38,.67,'Radar pin')

def rime_detail(name,s):
    if name.startswith('ear'):rime_ear(s);return
    if name.startswith('ruff'):
        for j in range(lod(4,2)):
            z=2.17-2.18*j
            cable(('snow','peak','snow','shade')[j],s,
                [(0,-.93,z),(-2.1,2.09,z-.5),(-5.66,4.13,z-1.93),
                 (-11.1+1.22*j,6.62-.84*j,z-4.24-.63*j)],
                 (2.08,2.58,1.97,.19),lod(8,5),'Cheek comb')
        if not d.low:medallion(-1.6,3.1,.33,2.18,s,'trim','ink','accent')
    elif name=='bob':
        rolled('shade',[(-11,0,0,3.72,3.88,.92),(-5.4,0,0,5.85,5.85,.83),
           (-2.2,0,.3,6.21,6.2,.86),(2.7,0,0,4.36,4.2,.83)],'Bobtail motor')
        hub('trim',(-6.8,0,0),5.89,1.38,lod(14,6),X,'Tail bearing')
        if not d.low:
            for s in sides:screw('accent',(-2.6,s*5.98,-.2),Y,1.27,.56,'Tail servo')
    elif name=='plume':
        rolled('tail',[(-11,0,.71,1,1,.9),(-8,0,.93,4.44,5.17,.94),(-4,0,0,5.36,6.12,.91),
            (-1,0,.12,4.51,5.47,.82),(1.6,0,0,4.01,4.72,.81)],'Spotted plume')
        pebble('night',(-9.22,0,.31),(3.25,4.33,4.84),.9,11,5,'Dark tip')
        if not d.low:
            for s in sides:track('snow',[(-1,3.61*s,2),(-6.21,4.15*s,3.5),(-9.99,3.13*s,3.6)],(1.28,1.49,.17),'Tail feather')
    elif name=='jaw':
        rolled('snow',[(-2,0,-.54,5.2,1.39,.79),(3,0,-1.14,8.15,2.49,.84),
           (8.82,0,-1.18,6.98,1.86,.75),(11.5,0,-1.11,3.54,1.58,.94)],'Lower muzzle')
        face('ink',10.32,0,-.65,1.86,9.01,2.22,.81,'Voice grille')
        face('cue',11.37,0,-.54,1.23,6.58,.82,.37,'Cold breath')
        if not d.low:
            for x in (-2.16,0,2.16):face('root',12.02,x,-.64,.24,.47,1.21,.21,'Louver')
    else:raise KeyError(name)

def brim_body():
    rolled('night',[(-22,0,1,4,4),(-16,0,.8,8.2,7.45),
        (-3,0,0,11.4,8.77),(10,0,0,10.67,8.33),(17,0,0,8.1,7.02),
        (21,0,0,5.5,5.73)],'Fire chamber')
    for x in (-12.3,-6.8,-1.3,4.2,9.7):
        r=1-abs(x)*.012
        if d.low and abs(x)>9:continue
        scallop('ivory',[(x-3.42,0,-4,8.13*r,3.96*r,.71),(x,0,-4.6,8.92*r,4.42*r,.65),
            (x+2.9,0,-4.19,7.62*r,3.91*r,.74)],'Belly hinge',lod(10,5))
    dorsal('hide',[(-21.4,0,2,4.43,4.74,.95),(-18,0,2.32,7.76,6.62,.89),
        (-14,0,2.8,9.14,7.29,.89),(-9,0,2.7,10.49,7.89,.96),
        (-5,0,2.29,11.64,8.48,.92),(0,0,2.1,11.95,8.89,.87),(6,0,2.1,11.61,8.58,.87),
        (11,0,2.34,10.94,7.92,.92),(17,0,2.71,9.1,6.39,.95),(21,0,2,4.98,4.77,.95)],
        'Volcanic enamel',28)
    for s in sides:
        cable('root',s,[(-19,6.5,2.5),(-13,9.91,.32),(-6,11.32,.1),
             (0,12,.35),(7.16,11.54,.48),(14,9.92,1.04),(18,7.61,2.34)],.81,lod(8,4),'Body seam')
        medallion(-5.3,11.5,2.46,4.33,s,'trim','night','cue')
        hub('cue',(-5.3,14*s,2.46),1.42,1.05,lod(10,5),Y,'Fire core')
        for j in range(lod(4,2)):
            x=1.03+2.26*j
            band('night',s*11.46,1.33,[(x-1.1,1.76),(x+.25,1.69),(x+2,5.96),(x+.33,6.25)],'Side vent')
            if not d.low:
                band('cue',s*12.03,.51,[(x-.81,2.22),(x-.13,2.15),(x+1.05,5.12),(x+.39,5.3)],'Kiln slit')
        if d.low:continue
        for x,y,z,r in ((-16.32,6.24,6.08,1.8),(-11,8.22,6.88,1.38),(-9.46,6.99,8.06,1.12),
                          (4.7,8.24,7.85,1.43),(11.13,7.26,7.67,1.84),(14,6.32,7.34,1.07)):
            pebble('night',(x,y*s,z),(r,r,.82*r),.96,9,4,'Salamander spot')
            screw('sun',(x,(y+.52*r)*s,z+.48*r),Y,r*.48,.67*r,'Glazed spot')
        for i in range(3):
            cable('ore',s,[(-14+5*i,8+1.3*i,-4.35),(-11+5*i,9+1.33*i,-6.04),(-8+5*i,8.55+1.2*i,-5.41)],.52,6,'Cooling loop')
    # Split dorsal chimney. Slender exhaust pipes pass the tail hinge.
    for j in range(lod(5,3)):
        x=-14+j*5.21
        h=10.1+(2.82 if j in (1,2) else 1.14)
        band('shade',0,2.91,[(x+1,7.4),(x+3.14,8.48),(x+.44,h),(x-3.91,h+2.41),(x-2.42,9.1)],'Chimney fin')
        if not d.low:
            strut('cue',(x+.22,0,h-.12),(x-3.79,0,h+2.53),.74,.41,7,'Coal rail')

def brim_head():
    rolled('shade',[(-10,0,.69,5.88,5.92,.83),(-6.4,0,.88,11.73,6.96,.81),
        (-1.41,0,.79,14.61,7.41,.81),(5.3,0,.65,14.74,6.77,.9),
        (11.7,0,.12,11.7,5.23,.87),(15.5,0,-.24,6.91,3.27,.84)],'Wide skull',19)
    sculpt('mask',[(-1,-1,0,12.34,14.69,.83),(1.04,.36,0,13.85,14.48,.73),
        (3.7,.72,0,13.62,13.92,.76),(5.91,-.62,0,11.77,13.19,.92),
        (7.51,-1.6,0,9.14,10.89,.97),(8.77,-2.47,0,5.64,6.07,.91),
        (8.89,-2.74,0,3.1,3.91,.95)],lod(24,8),'Ember crown')
    pebble('peak',(10.15,0,.56),(5.94,7.86,3.49),.74,16,6,'Nasal bridge')
    for s in sides:
        pebble('night',(7.94,s*9.78,3.89),(5.28,5.98,5.64),.93,16,6,'Ceramic orbit')
        pebble('main',(6.12,s*9.57,5.73),(5.7,6.24,5.07),.9,16,6,'Brow dome')
        pebble('root',(14.82,3.33*s,1.77),(1.42,1.17,1.31),.88,9,4,'Nostril')
        medallion(-3.03,13.39,1.74,3.14,s,'trim','ink','accent')
        cable('night',s,[(15.27,0,-1.83),(14.84,6.1,-1.6),(12.63,10.39,-1.22),(9.8,12.7,-.89),(6.11,14.12,-.44)],
              .66,lod(8,4),'Upper smile')
        if d.low:continue
        cable('gold',s,[(11.8,8.54,7.18),(9.2,11.04,9.21),(5.2,13.73,8.14),(1.99,14.23,5.04)],.51,7,'Orbit collar')
        for i in range(4):
            x=-6.06+i*2.81
            pebble('sun',(x,s*(9.45-.86*i),6.17+.52*i),(.94,.98,.56),.8,8,3,'Pollen dot')
        for x,y,z in ((2.6,14.31,2.62),(.59,14.38,1.57),(-1.32,14.36,3.32)):
            screw('peak',(x,y*s,z),Y,.59,.74,'Heat spot')
    nozzle(16.4,-2.34,1.13)
    if not d.low:
        for i in range(3):
            x=2.11+2.81*i
            hub('night',(x,0,8.47-.52*i),1.57-.23*i,.6,8,Z,'Forehead circle')
            hub('sun',(x,0,8.78-.53*i),.92-.19*i,.42,8,Z,'Glazed inset')

def brim_detail(name,s):
    if name.startswith(('gill','frill')):
        top=name.startswith('gill')
        size=1 if top else .81
        hub('trim',(0,0,0),2.41,2.83,lod(10,5),X,'Gill pivot')
        for i in range(lod(3,2)):
            z=(i-.68)*3.4*size
            p=[(0,0,0),(-2.6,3.84*s,.57*z),((-7-1.46*i)*size,(7.16+.83*i)*s,z),
               ((-11-2.97*i)*size,(7.48+2.09*i)*s,z*1.43)]
            track('main' if i!=1 else 'shade',p,[1.71,2.24*size,1.94*size,.27],'Gill vane',8)
            if not d.low or (top and i==1):
                track('cue' if top else 'sun',[(x+.6,y+.47*s,t+.26)for x,y,t in p],
                    [.79,.63,.61,.23],'Ember edge',6)
            if not d.low:
                for k in range(3):
                    x,y,zz=add(p[1],mul(sub(p[2],p[1]),k*.36))
                    strut('peak',(x,y,zz),(x+.81,y+1.91*s,zz+.53),.56,.27,6,'Gill comb')
    elif name=='jaw':
        rolled('ivory',[(-3,0,0,9,1.93,.72),(.4,0,-.98,12.7,2.66,.74),(4.4,0,-1.01,12.31,2.51,.78),
             (8,0,-1.08,9.44,2.08,.79),(11.6,0,-.41,5.97,1.38,.79)],'Smile',16)
        pebble('root',(4.13,0,.62),(7.62,11.26,.82),.78,14,4,'Gasket')
        for s in sides:
            if not d.low:
                cable('trim',s,[(-.4,11.11,-1.54),(3.1,12.2,-1.22),(7.82,9.6,-1.45),
                 (10.94,5.45,-1.06)],.36,7,'Lip guard')
                for i in range(3):screw('root',(8.86-i*1.6,s*(7.84+i*1.06),-1.9),X,.34,.81,'Whistle')
    else:
        i=('keel','rudder','vane','ember').index(name)
        r=[6.37,5.08,3.88,2.95][i]
        rolled('tail' if i!=3 else 'root',[(-10.38,0,0,r*.74,r*.8,.91),(-8.1,0,.13,r*.88,r*.95,.88),
            (-3.75,0,.13,r,r,.87),(.33,0,.12,.94*r,r,.84),(1.34,0,.05,.62*r,.69*r,.91)],'Tail ring',14)
        hub('trim',(-1.22,0,0),r*1.06,1.17,lod(12,6),X,'Seal')
        if i==3:
            pebble('cue',(-7.41,0,1.42),(6.96,3.6,3.53),.96,13,5,'Coal tip')
            for sign in sides:
                cable('main',sign,[(0,2,0),(-4,3.41,2.33),(-8.41,3.51,3.1),(-14.42,1.62,6.71)],
                   (1.12,1.85,1.22,.26),lod(8,4),'Flame guard')
            track('sun',[(-5,0,2.22),(-9,0,4.18),(-13.4,0,7.1),(-17.74,0,8.21)],
                  (1.63,2.67,1.52,.21),'Ceramic plume')
        elif not d.low:
            for sign in sides:
                screw('night',(-4.2,r*.99*sign,.43),Y,.27*r,.93,'Spot')
                screw('sun',(-4.2,(r+.41)*sign,.43),Y,.14*r,.87,'Inset')
            band('peak',0,1.37,[(-1,.67*r),(-2,r+.45),(-9.45,r+2.86),(-7.69,.62*r)],'Sail')

def scaleplate(m,x,y,z,length,width,depth,cant=0,cap=True):
    # Each shingle curls down around its own hinge line, with a lip of
    # unpainted bronze showing at the pointed end of the preceding scale.
    i=len(d.current)
    rows=[(-.69,.09,.14,.18),(-.46,.67,.71,.4),(-.18,.96,1,.56),
          (.09,1,.91,.42),(.34,.69,.46,.29),(.41,.31,.27,.12)]
    if d.low:rows=rows[::2]
    scallop(m,[(u*length,0,t*depth,r*width,h*depth,.79) for u,r,h,t in rows],
            'Overlapping scute',lod(8,4))
    if cap and not d.low:
        for s in sides:
            track('brass',[(-.64*length,0,.35*depth),(-.44*length,.56*width*s,.88*depth),
                  (-.21*length,.9*width*s,.93*depth)],.34,'Scale rim',5)
        track('peak' if m!='peak' else 'ivory',
             [(-.51*length,0,.99*depth),(-.2*length,0,1.59*depth),(.18*length,0,1.21*depth)],
             [.17,.47,.17],'Dorsal ridge',5)
    fit_after(i,lambda a,b,c:add((x,y,z),rot((a,b,c),0,cant)))

def mica_body():
    rolled('night',[(-22,0,2.38,4.96,6.24),(-16,0,1.26,11.7,11.2),(-9,0,.19,13.79,13.52),
        (0,0,.06,14.73,14.28),(9,0,.36,13.52,13.74),(17,0,-.21,11.31,10.54),(21,0,.41,7.1,7.76)],
        'Ball housing',20)
    for j in range(5):
        x=-15.2+7.63*j
        f=1-abs(x)*.0145
        if not d.low or 0<j<4:
            rolled('ivory',[ (x-3.8,0,-6.22,9.58*f,6.83*f),(x,0,-6.44,11.37*f,8.13*f),
                (x+3.41,0,-6.72,9.67*f,6.53*f)],'Ventral hinge',10)
    for s in sides:
        medallion(-.26,14.41,-1.24,6.14,s,'trim','ink','cue')
        hub('cue',(-.26,17.77*s,-1.24),2.23,1.14,lod(10,5),Y,'Roll driver')
        for j in range(lod(6,3)):
            x=-17.3+j*lod(6.72,13.42)
            z=12.68-.014*x*x
            scaleplate('hide',x,6.75*s,z,lod(10,14),5.12,2.2,-.45*s,j%2==1)
        if d.low:continue
        for k in range(8):
            t=k*pi/4
            screw('peak',(-.26+4.1*cos(t),17.4*s,-1.24+4.1*sin(t)),Y,.39,.65,'Ratchet pin')
        cable('gold',s,[(-17.6,9.77,-5.66),(-8.21,12.64,-6.48),(.24,13.54,-6.79),
                        (9.34,12.98,-6.74),(17.1,9.37,-5.72)],.53,7,'Belly seam')
        for k in range(3):
            x=-10.13+k*8.39
            band('brass',s*12.6,1.11,[(x,-9.1),(x+3,-10.34),(x+5,-6.13),(x+1.52,-4.1)],'Latch')
    if not d.low:
        for x in (-16,17):scaleplate('peak',x,0,10.81,10.73,6.2,1.94)

def mica_head():
    rolled('scale',[(-10,0,.31,5.73,6.23),(-7,0,.25,9.7,9.57),(-2.11,0,.24,11.68,10.67),
         (3,0,.56,11.41,10.14),(8,0,-.63,9.01,7.22),(12.32,0,-1.4,6.83,5.17),
         (17.11,0,-2.14,3.94,3.18)],'Tapered helmet',22)
    rolled('snow',[(-4,0,-4.73,7.76,4.83),(3,0,-4.13,10.7,5.11),(8,0,-4.23,9.27,4.14),
        (13,0,-3.65,6.15,3.13),(18,0,-2.78,2.94,1.82)],'Bore guard',15)
    rolled('shade',[(4,0,3.37,4.56,5.53),(9.42,0,2.32,4,4.02),(13.22,0,-.02,3.69,3.23),
        (17,0,-1.52,2.7,1.74)],'Bridge',12)
    for s in sides:
        pebble('ink',(8.12,s*7.07,1.99),(5.08,4.97,4.69),.82,14,6,'Range finder shroud')
        pebble('main',(-2.75,s*9.78,5.49),(3.81,3.14,5.96),.86,12,5,'Ear')
        medallion(-2.44,11.93,5.84,3.29,s,'trim','ink','accent')
        cable('brass',s,[(2.8,2.24,9.86),(6.47,5.2,7.67),(7.41,8.34,6.21),(4.22,10.1,3.15)],
             .83,lod(8,4),'Brow guard')
        if not d.low:
            cable('joint',s,[(18,1.34,-3.76),(15.76,4.04,-4.6),(12.37,6.33,-4.82),
                (10.17,8.31,-4.44),(8.6,9.32,-3.48)],.4,6,'Mouth seam')
            for j in range(3):
                x=15.2-j*1.52
                screw('brass',(x,s*(3.44+.74*j),-1.48),Y,.44,.92,'Nose vent')
            for k in range(2):
                scaleplate('peak' if k else 'main',1.1+k*3.2,6.01*s,8.81-1.23*k,6.37,3.27,1.33,-.48*s)
    for x,k in ((-4,'main'),(.1,'peak'),(4.7,'main')):
        scaleplate(k,x,0,10.64-x*.31,8.11,4.62,1.27)
    nozzle(19.45,-2.78,2.31)
    if not d.low:
        for i in range(4):
            x=10.03+2.11*i
            hub('trim' if i==0 else 'peak',(x,0,4.42-i*1.42),1.61-.23*i,.76,7,Z,'Range scale')

def mica_detail(name,s):
    if name.startswith(('mantle','hip')):
        front=name.startswith('mantle')
        rolled('root',[(-9,4*s,-.7,1.7,1.73),(-5,3*s,.1,4.73,4.92),
              (4,3*s,0,4.51,5.11),(8,2*s,-.61,1.69,2.11)],'Shoulder',12)
        for j in range(lod(3,2)):
            x=-6.88+6.11*j;z=1.11 if j==1 else .06
            scaleplate('mantle',x,5.46*s,z,10.94,4.9,2.36,-1.02*s,True)
        hub('trim',(0,7.16*s,-1.14),2.68,1.43,lod(11,5),Y,'Hinge')
        if front:hub('cue',(0,8.21*s,-1.14),1.47,1.11,lod(10,5),Y,'Ready lens')
        if not d.low:
            for k in range(2):
                scaleplate('peak' if front else 'main',-3.4+k*6.16,2.92*s,4.48,
                    8.53,4.07,1.71,-.44*s)
    elif name=='crown':
        rolled('ore',[(-14,0,0,2.5,1.74),(-8,0,1,5.6,2.61),(7,0,1,5.46,2.54),(14,0,0,2.31,1.58)],'Spine guard',10)
        for j in range(lod(5,3)):
            x=-13+lod(6.42,12.81)*j;z=3.62-.017*x*x
            scaleplate('hide',x,0,z,10.82,6.31,2.53)
            if not d.low:
                for sign in sides:screw('cue',(x,3.77*sign,z+2.31),Z,.83,.65,'Heat light')
        hub('trim',(1,0,7.69),2.97,1.62,lod(10,5),Z,'Dorsal wheel')
        hub('cue',(1,0,8.61),1.91,.79,lod(10,5),Z,'Dorsal lamp')
    else:
        k=('scute','link','spur','spade').index(name)
        r=(8.15,6.67,5.16,3.94)[k]
        L=(11,10,8,8)[k]
        rolled('tail',[(-L-.7,0,0,.58*r,.54*r),(-L*.71,0,0,r*.91,r*.78),
            (-L*.33,0,0,r,r*.91),(.6,0,0,.91*r,r*.69),(1.44,0,0,.57*r,.58*r)],'Tail plate',12)
        hub('trim',(-.72,0,0),r*.81,1.36,lod(11,5),X,'Tail ring')
        scaleplate('main',-L*.5,0,r*.78,1.34*L,.75*r,.24*r)
        if not d.low:
            for sign in sides:
                scaleplate('shade',-L*.39,sign*r*.74,.36*r,L*1.33,.52*r,.23*r,-sign*.68)
                screw('gold',(-L*.56,r*.94*sign,.17),Y,.22*r,.78,'Tail pin')
        if k==3:
            strut('gold',(-6,0,.26),(-13.82,0,.56),2.73,.41,7,'Burrowing spur')
