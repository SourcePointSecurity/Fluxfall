"""Fabrication primitives and optical assemblies shared by the partner studio."""
from PartnerLayout import *
from PartnerPigments import DYE
from math import pi,tau,sin,cos,radians,sqrt,copysign
if not (ART/'DenFigures.py').exists():
    sys.path.append(str(BASE.parents[2]/'Art'))
import DenFigures as d
from DenFigures import (X,Y,Z,add,sub,mul,unit,dot,cross,rot,beam,hub,rim,pipe,
                        loft,band,plate,sculpt,scallop,oculus,side,face,crown,
                        cable,wrap,jewel,shine,lod,fit_after,sides)

# Deepest enamel, mid-tone, key colour, edge, ceramic, small service markings.
ENAMEL={
 6:'182c52 345885 709ec4 a2d0df f3f7f2 53f2fa 60a6fc 293b62',
 7:'47172b 932832 d94b26 fd9039 fce5b5 feca53 f37620 442038',
 8:'10334f 145275 097c90 34c8ba c3f5eb 73f7dd 56c6f4 132247',
 9:'213735 346056 56856c 99be87 eee7bd e4c16d 9be1b0 483326',
10:'35204f 693474 9a5195 deb1f9 fff0db fac984 f783a7 322147'
}
def colors(a):
    keys='root shade main peak snow sun accent night'.split()
    palette=dict(zip(keys,ENAMEL[a].split()))
    palette.update(dict(zip('pupil ink joint black steel edge ore brass gold ivory'.split(),
                            '07111d 122034 223547 0c1221 5d788a b7d3db 82442c b56e3d eeca79 f8e4bc'.split())))
    # Keep red 255 exclusive to the runtime constant/dynamic lamp masks.
    return {**{k:('fe'+v[2:]) if v.startswith('ff') else v for k,v in palette.items()},**DYE,**CONSTANT}

def pebble(m,p,r,g=.88,n=12,k=5,label='Ceramic'):
    d.bead(m,p,r,g,lod(n,6),lod(k,2),label)

def strut(m,a,b,r,q=None,n=10,label='Actuator'):
    beam(m,a,b,r,r if q is None else q,lod(n,5),label)

def track(m,points,r=.4,label='Lead',n=7):
    pipe(m,points,r,lod(n,4),label)

def screw(m,p,axis,r,thick=.52,label='Bolt'):
    hub(m,p,r,thick,lod(8,5),axis,label)

def medallion(x,y,z,r,s,center='trim',shroud='ink',accent='gold'):
    # Bearing centres stay visible as each mechanical leg swings.
    axis=mul(Y,s)
    hub(shroud,(x,s*y,z),r,r*.49,lod(14,6),axis,'Outer bearing')
    hub(center,(x,s*(y+.22*r),z),r*.83,r*.39,lod(14,6),axis,'Outer race')
    if d.low:return
    hub('joint',(x,s*(y+.41*r),z),r*.62,r*.21,14,axis,'Ceramic bush')
    hub(accent,(x,s*(y+.5*r),z),r*.38,r*.18,8,axis,'Keeper')
    hub('ink',(x,s*(y+.58*r),z),r*.15,r*.081,6,axis,'Hex')

def eye(actor,sign=1):
    a,b={6:(3.69,4.19),7:(3.64,3.73),8:(3.33,2.89),9:(3.03,3.62),10:(4.48,5.18)}[actor]
    scallop('ink',[(-3.5,0,0,a+.44,b+.67,.9),(.91,0,0,a+.62,b+.59,.86),
                 (1.56,0,0,a+.13,b+.18,.94)],'Optical rubber',lod(18,8))
    scallop('cue',[(1.3,0,0,a,b,.93),(2.18,0,0,a*.94,b*.94,.94),
                 (2.69,0,0,a*.57,b*.72,1)],'Photodiode',lod(18,8))
    if actor==6:
        plate('pupil',2.82,.71,[(-.88,-1.31),(0,-3.12),(.86,-1.33),(.94,2.16),(0,3.23),(-.9,2.11)],'Lynx iris',.82)
    elif actor==7:
        face('pupil',2.72,0,.2,.78,4.55,2.94,1.27,'Horizon shutter')
    elif actor==8:
        pebble('pupil',(2.62,0,.1),(.67,1.95,1.64),.8,10,4,'Polarizer')
    elif actor==9:
        face('pupil',2.72,0,.2,.8,3.1,4.62,1.31,'Range finder')
    else:
        pebble('pupil',(2.43,0,.17),(1.02,3.44,3.69),.96,14,5,'Compound retina')
    hub('lamp',(3.19,-.26*a,.35*b),.24*a,.85,lod(10,5),X,'Key reflection')
    if d.low:return
    hub('snow',(3.43,.16*a,-.27*b),.091*a,.42,8,X,'Lower catchlight')
    track('gold' if actor in (7,9) else 'edge',
          [(.87,-.87*a,.56*b),(1.33,-.38*a,.98*b),(1.5,.41*a,.96*b),(.87,.91*a,.56*b)],.29,'Upper eyelid')
    track('peak',[(1.44,-.65*a,-.77*b),(1.87,-.24*a,-.94*b),(1.9,.47*a,-.88*b)],.17,'Lens flare')
    if actor==10:
        for a0 in (-.9,-.54,-.18,.18,.54,.9):
            hub('sun',(3.02,sign*2.64*cos(a0),2.88*sin(a0)),.21,.48,6,X,'Facet')

def longneck(a):
    L={6:14,7:11,9:11}[a]
    r={6:7.2,7:5.44,9:5.81}[a]
    strut('joint',(-1,0,0),(L+2,0,0),r,r*.81,12,'Flexible airway')
    hub('trim',(L*.32,0,0),r*1.09,L*.35,lod(12,5),X,'Neck collar')
    hub('root',(L*.69,0,0),r*.99,L*.31,lod(12,5),X,'Neck guard')
    if d.low:return
    for t in (.39,.48,.57,.67):
        hub('edge',(L*t,0,0),r*(1.1-.12*t),.44,14,X,'Gaiter')
    for s in sides:
        cable('ore',s,[(-1,r*.79,1),(L*.64,r*.97,0),(L+1,r*.62,-2)],.72,7,'Harness')

def leg(a,index):
    front=index<14
    upper=(index-8)%3==0
    L={6:(18,20),7:(10.7,11.2),9:(14.7,16)}[a][int(not front)]
    r=({6:5.82,7:3.56,9:4.75}[a])*(1 if front else 1.18)
    if not upper:r*=.71
    socket=r*(.76 if upper else .83)
    strut('joint',(-.6,0,0),(L,0,0),r*.78,r*.54,10,'Core actuator')
    hub('black',(0,0,0),socket,r*1.78,lod(10,5),Y,'Free axis')
    if upper:
        coat={6:'snow',7:'main',9:'shade'}[a]
        scallop(coat,[(-.49*r,0,0,.59*r,.71*r,.85),(0,0,0,.99*r,r,.84),
            (L*.38,0,.11*r,r,1.09*r,.84),(L*.75,0,-.04*r,.68*r,.76*r,.78),
            (L*.92,0,0,.55*r,.6*r,.86)],'Haunch' if not front else 'Shoulder',lod(11,5))
        if not d.low:
            for s in sides:
                medallion(.14*L,r*.88,.08*r,r*.64,s,'trim','root','accent')
                band('shade' if a==6 else 'peak',s*.75*r,.28*r,
                   [(.27*L,.63*r),(.71*L,.35*r),(.65*L,-.16*r),(.38*L,-.39*r)],'Inlaid tendon')
            strut('trim',(L*.62,0,0),(L*.69,0,0),.85*r,.84*r,11,'Hinge stop')
            if a==6:
                for k in range(3):
                    hub('shade',(L*(.42+.09*k),0,r*(.92-.12*k)),r*(.32-.055*k),1.61*r,7,Y,'Spotted fur')
            if a==9:
                for k in range(2):
                    x=L*(.12+.24*k)
                    scallop('main' if k else 'peak',[(x-r*.47,0,r*.68,.71*r,.28*r,.8),
                       (x,0,r*.91,.76*r,.36*r,.8),(x+r*.88,0,r*.99,.09*r,.06*r,.81)],'Scute',7)
    else:
        strut('steel',(0,0,0),(L*.96,0,0),r*.78,r*.67,10,'Piston')
        scallop('root' if a==6 else 'shade',[(L*.28,0,0,.91*r,.96*r,.79),
           (.54*L,0,0,r,r,.74),(.89*L,0,0,.77*r,.84*r,.79)],'Socket stock',lod(10,5))
        hub('trim',(L*.76,0,0),.95*r,.10*L,lod(10,5),X,'Ankle band')
        if not d.low:
            for s in sides:
                screw('gold',(0,s*r*.91,0),Y,.57*r,.29*r,'Knee outer')
                screw('ink',(0,s*r*1.04,0),Y,.3*r,.12*r,'Knee clevis')
                strut('accent',(.36*L,s*.91*r,0),(.63*L,s*.84*r,0),.44,.35,6,'Pressure indicator')
            strut('edge',(.07*L,0,r*.77),(.38*L,0,r*.92),.71,.82,7,'Slip rod')
    if upper:
        hub('joint',(L,0,0),r*.54,r*1.24,lod(9,5),Y,'Central bearing')

def paw(a,front):
    h={6:5.1 if front else 5.4,7:2.9,9:4.5}[a]
    w={6:5.82,7:4.32,9:5.22}[a]*(1 if front else .97)
    reach={6:7.4,7:5.1,9:5.9}[a]*(1 if front else 1.08)
    # A real flat sole, not a hidden pivot. Local -h coincides with the
    # terrain sample used by Weatherline on every planted frame.
    sole=[(-w*.74,-w*.56),(-w*.31,-w*.85),(reach*.62,-w*.84),
          (reach*.97,-w*.53),(reach*.97,w*.53),(reach*.62,w*.84),(-w*.31,w*.85),(-w*.74,w*.56)]
    loft('Tread','black',[[(x,y,z) for x,y in sole] for z in (-h,-h+.83)])
    scallop('snow' if a==6 else 'main',[(-w*.77,0,-.41*h,.48*w,.43*h,.8),
      (-.08*w,0,-.19*h,.88*w,.775*h,.84),(.39*reach,0,-.21*h,w,.754*h,.8),
      (.87*reach,0,-.52*h,.84*w,.33*h,.79)],'Instep',lod(10,5))
    if a==7:
        for i in (-1.5,-.5,.5,1.5):
            tip=(reach+3.64-.89*abs(i),i*w*.89,-h+.83)
            strut('shade',(.39*reach,i*w*.37,-h*.47),tip,.95,.66,6,'Webbed digit')
            if not d.low:pebble('sun',tip,(1.25,1.09,.64),.75,7,2,'Suction cup')
    else:
        for i in (-1,0,1):
            x=reach-.46*abs(i);y=i*.59*w
            if not d.low:
                pebble('peak' if a==6 else 'root',(x-.86,y,-.52*h),(2.45,1.84,h*.395),.78,7,3,'Digit armour')
            claw=1.82 if a==6 else 4.73 if front else 2.45
            strut('edge' if a==6 else 'ivory',(x-.34,y,-.48*h),
                (x+claw,1.08*y,-h+.5),1.11,.19,7,'Ice cleat' if a==6 else 'Digging claw')
    if not d.low:
        for s in sides:screw('trim',(0,s*.82*w,.16),Y,.29*w,.84,'Heel pin')
        hub('ink',(0,0,.55*h),.48*w,.91,9,Z,'Top strap')
        hub('accent',(0,0,.61*h+.11),.35*w,.78,7,Z,'Top screw')

def rolled(m,rows,label='Cast profile',n=14):
    # Superellipse cross sections joined along the casting axis.
    scallop(m,[(*row,.85) if len(row)==5 else row for row in rows],label,lod(n,7))

def nozzle(x,z,r,hot='lamp'):
    oculus('ink',(x,0,z),[(-2.5,.89*r),(-.6,1.17*r),(0,r)],lod(14,6),'Outlet')
    hub(hot,(x-.08,0,z),r*.76,.37,lod(10,6),X,'Bore')
    if d.low:return
    rim('trim',(x-.29,0,z),r*1.09,r*.21,.73,16,0,label='Liner')
    for i in range(4):
        angle=i*pi/2+pi/4
        hub('edge',(x,.96*r*cos(angle),z+.96*r*sin(angle)),r*.082,.29,6,X,'Bolt')

def dorsal(m,rows,label='Glaze',n=16):
    # X loft with tessellated ceramic exterior. Keep a complete closed
    # contour at either end, including under the narrowest castings.
    rolled(m,rows,label,n)

def arcplate(m,x,y,z,r1,r2,depth,angle,width,name):
    # x-facing, deltoid spur built round a curved radial section.
    q=[]
    for i in range(lod(7,3)):
        t=i/(lod(7,3)-1)
        a=angle+width*(t-.5)
        rad=r1+(r2-r1)*sin(pi*t)
        q.append([(x+dx,y+r*cos(a),z+r*sin(a))
            for dx,r in ((-.5*depth,r1-.25),(-.5*depth,rad+.22),(.5*depth,rad+.18),(.5*depth,r1-.21))])
    loft(name,m,q)
