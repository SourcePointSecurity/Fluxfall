"""Argent, built on the Lens contact skeleton. Glove construction. Centimeters, positive local X points toward fingertips."""
from pathlib import Path
from collections import Counter
from functools import lru_cache
import sys,math
from math import sin,cos,sqrt,radians,tau,pi
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
ROOT=next(t for t in HERE.parents if (t/'Content'/'Models'/'hand_right.tri').exists())
SRC=ROOT/'Content'/'Models'
SUITS=('g','m','a')
STYLES=('Gunner','Medic','Arcanist')
POSES=('right','vertical','cradle','pair','box','load','cast','cup','point','ready')
SPELL=('cast','point','cup','ready')
def swatch(i):
    c=dict(rubber='121624',stitch='b1916e',steel='8799a3',weave=('3c434d','295574','462853')[i],plate=('777d82','e6edda','71498e')[i],
        edge=('dad1b1','76becf','eab85f')[i],detail=('dc5d1b','2866ac','bca1fa')[i],crew='30b29b',light='5ae2ff')
    return {k:tuple(bytes.fromhex(v)) for k,v in c.items()}
A=(0,0,0)
SIDES=(-1,1)
METER=(-16,0,6.82)
DIAL=1.0
def key(i,n):return 'argent_'+SUITS[i]+'_'+n
RIGHT=(-6.,4.,-9.)
TRIGGER=(7.,-.55,3.2)
X,Y,Z=(1,0,0),(0,1,0),(0,0,1)
def add(a,b):return tuple(x+y for x,y in zip(a,b))
def sub(a,b):return tuple(x-y for x,y in zip(a,b))
def mul(a,t):return tuple(t*x for x in a)
def dot(a,b):return sum(x*y for x,y in zip(a,b))
def cross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def unit(a):return mul(a,1/sqrt(dot(a,a)))
def mix(a,b,t):return add(a,mul(sub(b,a),t))
def spin(p,r):
    x,y,z=p
    pitch,yaw,roll=r
    for j,q in enumerate((-roll,-pitch,yaw)):
        if not q:continue
        s,c=sin(radians(q)),cos(radians(q))
        if j==0:y,z=y*c-z*s,y*s+z*c
        elif j==1:z,x=z*c-x*s,z*s+x*c
        else:x,y=x*c-y*s,x*s+y*c
    return x,y,z
def smooth(a,b,t):
    t=max(0,min(1,(t-a)/(b-a)))
    return t*t*(3-2*t)
def start(name,mapper=lambda p:p):
    global active,transform
    active=library[name]=[]
    transform=mapper
def shape(title,material,rings):
    n,m=len(rings[0]),len(rings)
    assert all(len(q)==n for q in rings)
    faces=[tuple(range(n-1,-1,-1)),tuple(range(n*(m-1),n*m))]
    for j in range(m-1):
        for i in range(n):
            a,b=j*n+i,j*n+(i+1)%n
            faces.append((a,b,b+n,a+n))
    pts=[transform(v) for ring in rings for v in ring]
    vol=sum(dot(pts[f[0]],cross(pts[f[k]],pts[f[k+1]])) for f in faces for k in range(1,len(f)-1))
    assert abs(vol)>1e-7,title
    active.append((title,material,pts,[f if vol>0 else f[::-1] for f in faces]))
def rounded(y,z,w,h,b):
    w*=.5;h*=.5
    return [(y+u,z+v) for u,v in [(-w+b,-h),(w-b,-h),(w,-h+b),(w,h-b),(w-b,h),(-w+b,h),(-w,h-b),(-w,-h+b)]]
def panel(name,mat,p,u,v,w,h,thick,bevel=.18,draft=.9):
    u=unit(u);n=unit(cross(u,v));v=cross(n,u)
    ring=rounded(0,0,w,h,min(bevel,min(w,h)*.45)) if bevel else [(-w/2,-h/2),(w/2,-h/2),(w/2,h/2),(-w/2,h/2)]
    shape(name,mat,[[add(add(p,mul(n,t)),add(mul(u,i*s),mul(v,j*s))) for i,j in ring] for t,s in [(-thick/2,1),(thick/2,draft)]])
def beam(name,mat,a,b,ra,rb=None,n=7,twist=0):
    d=unit(sub(b,a));u=unit(cross(d,Z if abs(d[2])<.87 else X));v=cross(d,u)
    shape(name,mat,[[add(p,add(mul(u,r*cos(i*tau/n+twist)),mul(v,r*sin(i*tau/n+twist)))) for i in range(n)] for p,r in [(a,ra),(b,rb or ra)]])
def line(mat,a,b,r,n=5):beam('Piping',mat,a,b,r,None,n)
def dpad(name,mat,p,axis,normal,w,h,d,bevel=.14):
    panel(name,mat,p,axis,cross(normal,axis),w,h,d,bevel)
library={}
def finger(j,pose):
    # Left canonical palm faces +Y. The four fingers curl at distinct angles.
    z=3.2-j*1.98
    a=(7-.19*max(0,j-1),.55,z)
    r=(1.02,1.03,.99,.894)[j]
    if pose=='right' and j==0:
        points=[a,(9.26,.95,5.53),(10.02,3.09,5.94),(8.25,4.39,5.84)]
    elif pose in ('vertical','pair','right','load'):
        f=[0,.12,0,-.46][j]
        if pose=='vertical':
            points=[a,(9.94+f,2.11,z-.23),(9.79+f,5.23,z-.28),(8.00+f,8.21,z-.37)]
        elif pose=='load':
            points=[a,(9.85+f,1.23,z),(10.22+f,4.06,z-.14),(9.96+f,6.18,z-.24)]
        elif pose=='pair':
            points=[a,(9.25+f,2.44,z-.13),(9.31+f,5.49,z-.2),(8.89+f,7.53,z-.25)]
        else:
            points=[a,(7.13+f+.18*j,2.65,z+.1),(7.04+f+.2*j,5.57,z+.18),(5.46+f+.27*j,7.45,z+.15)]
    elif pose in ('cradle','box'):
        if pose=='box':points=[a,(10.11,.98,z+.06),(12.71,1.28,z+.09),(14.26,1.96,z+.14)]
        else:points=[a,(10.,.68,z+.06),(12.24,1.68,z+.09),(12.72,3.87,z+.14)]
    else:
        spread={'cast':.58,'point':.28,'cup':.43,'ready':.19}[pose]
        bend={'cast':(.21,.5,.8),'cup':(.43,1.,1.43),'point':(.66,1.64,2.51),'ready':(.39,.8,1.51)}[pose]
        if pose=='point' and j==0:bend=(.02,.05,.18)
        points=[a]
        for k,l in enumerate([3.14,2.60,2.07]):
            t=bend[k]+[.0,-.02,.06,.13][j]
            shift=(1.43-j)*spread*(.93 if k else 1)
            points.append(add(points[-1],(l*cos(t)*r,l*sin(t)*r,shift)))
    normals=[cross(sub(b,a),Z) for a,b in zip(points,points[1:])]
    digit(j,points,normals,r)
def thumb(pose):
    if pose=='right':pts=[(2.33,.61,2.9),(-1.04,3.3,4.15),(-.21,6.51,4.15),(3.17,7.75,4.83)]
    elif pose=='vertical':pts=[(2.06,1.06,2.99),(3.61,1.66,4.32),(6.29,1.84,4.52),(8.48,1.51,4.32)]
    elif pose=='pair':pts=[(2,.57,3.26),(4.44,1.72,4.97),(7.39,1.98,5.47),(9.83,1.77,5.8)]
    elif pose=='load':pts=[(1.83,.92,3.01),(1.88,1.68,5.39),(4.7,1.71,5.77),(7.04,1.68,5.61)]
    elif pose in ('cradle','box'):pts=[(1.91,.84,3.26),(2.78,3.08,4.37),(2.85,5.51,4.72),(3.59,7.28,4.47)]
    elif pose=='cast':pts=[(2.29,.42,3.37),(3.33,1.55,5.98),(5.42,2.52,7.92),(7.47,3.04,8.75)]
    else:pts=[(2.29,.42,3.37),(3.89,2.36,5.79),(6.38,4.14,6.09),(8.39,5.35,5.49)]
    digit(4,pts,[(0,-.4,1),(-.4,-.21,1),(0,-.31,1)],1.22)
def triangles(parts):
    for label,material,pts,polys in parts:
        for f in polys:
            for j in range(1,len(f)-1):yield material,pts[f[0]],pts[f[j]],pts[f[j+1]]

def disk(tag,m,p,n,r,h,count=12):
    beam(tag,m,add(p,mul(n,-.5*h)),add(p,mul(n,.5*h)),r,r,count)
def xy(p,u,v,n,x,y,z):
    return add(add(p,mul(u,x)),add(mul(v,y),mul(n,z)))
def dial(title,m,p,u,v,n,inner,outer,d,count=14,span=(0,360)):
    # Closed beveled segments for rotary gauges, with a genuinely open center.
    full=span==(0,360)
    rings=[]
    for j in range(count+(0 if full else 1)):
        a=radians(span[0]+(span[1]-span[0])*j/count)
        rings.append([xy(p,u,v,n,cos(a)*r,sin(a)*r,h) for r,h in ((inner,-.5*d),(outer,-.5*d),(outer,.21*d),(outer-.16*d,.5*d),(inner,.5*d))])
    if not full:return shape(title,m,rings)
    shape(title,m,rings+[rings[0]])
    tag,m,pts,f=active.pop()
    count=len(pts)-5
    active.append((tag,m,pts[:-5],[tuple(q%count for q in face) for face in f[2:]]))
def facets(tag,m,p,u,v,n,pts,h,d=.9):
    shape(tag,m,[[xy(p,u,v,n,x*k,y*k,t) for x,y in pts] for t,k in ((-h/2,1),(h/2,d))])
def fillet(m,pts,r,n=5):
    # Sweep a cable with shared miter cross sections.
    rows=[];u=None
    for j,p in enumerate(pts):
        t=unit(sub(pts[min(j+1,len(pts)-1)],pts[max(0,j-1)]))
        if u is None:u=cross(t,Z if abs(t[2])<.8 else X)
        v=unit(cross(t,u));u=cross(v,t)
        rows.append([add(p,add(mul(u,r*cos(tau*a/n)),mul(v,r*sin(tau*a/n)))) for a in range(n)])
    shape('Cable',m,rows)
def digit(j,points,norms,radius=1):
    title=('Index','Middle','Ring','Little','Thumb')[j]
    # Match the contact-side fabric dimensions while sculpting each dorsal shell.
    for k,(a,b,n) in enumerate(zip(points,points[1:],norms)):
        t=unit(sub(b,a));l=math.dist(a,b)
        up=unit(cross(t,cross(n,t)));right=cross(up,t)
        ra=radius*[1,.94,.844][k]
        rb=ra*(.74 if k==2 else .93)
        p=add(a,mul(t,-ra*.37))
        q=add(b,mul(t,.30*ra if k<2 else .06*ra))
        if j==0 and posture=='right' and k==2:
            start(key(style,'distal'),lambda p:sub((p[0],-p[1],p[2]),(10.02,-3.09,5.94)))
        # Double-knit body and softer contact surfaces.
        # Anatomical squeeze behind a narrow, flexible joint band.
        sections=[(0,.89),(.124,1.),(.47,1.006),(.81,1.),(1,.875)]
        shape(title+' | bellows','weave',[[xy(mix(p,q,w),t,right,up,0,
            (ra+(rb-ra)*w)*sc*cos(theta), (ra+(rb-ra)*w)*sc*sin(theta)) for theta in [pi/10+tau*f/10 for f in range(10)]]
            for w,sc in sections])
        if k:
            beam(title+' | piping','rubber',add(a,mul(t,-.14)),add(a,mul(t,.26)),ra*1.07,ra*1.09,8)
            beam(title+' | lock','edge' if k==1 else 'crew',add(a,mul(t,.12)),add(a,mul(t,.21)),ra*1.098,ra*1.104,8)
        mid=mix(a,b,.48)
        face=add(mid,mul(up,ra*.815))
        dpad(title+' | guard','plate' if k==0 else 'rubber',face,t,up,l*.78,ra*1.51,.31,.17)
        def at(x,y,z):return xy(face,t,right,up,x,y,z)
        if style==0:
            dpad('Ablative plate','rubber' if k==0 else 'plate',at(0,0,.164),t,up,l*.64,ra*1.29,.145,.2)
            for i in (-1,0,1):
                dpad('Brake rib','detail' if i==0 and not k else 'crew' if k==2 and i==1 else 'edge',
                    at(i*.166*l,0,.246),t,up,.136*l,ra*(.89 if i else 1.03),.083,0)
        elif style==1:
            dpad('Ceramic tab','plate',at(0,0,.179),t,up,l*.63,ra*1.34,.153,.25)
            dpad('Fluid groove','detail',at(0,0,.273),t,up,l*.51,ra*.47,.087,.14)
            dpad('Triage stripe','crew' if k!=2 else 'light',at(.07*l,0,.318),t,up,l*.26,ra*.21,.049,.042)
            if k==0:dpad('Triage stripe','detail',at(-.129*l,0,.319),t,up,l*.1,ra*.87,.063,0)
        else:
            facets('Chased scales','edge',at(0,0,.188),t,right,up,
                [(-l*.33,0),(-l*.14,-.63*ra),(l*.21,-.51*ra),(l*.37,0),(l*.21,.51*ra),(-l*.14,.63*ra)],.16)
            facets('Cloisonne','rubber' if not k else 'plate',at(.04*l,0,.28),t,right,up,
                [(-l*.28,0),(-l*.05,-.43*ra),(l*.25,0),(-l*.05,.43*ra)],.12)
            facets('Crystal','crew' if k!=2 else 'light',at(0,0,.336),t,right,up,
                [(-l*.13,0),(0,-.19*ra),(l*.13,0),(0,.19*ra)],.084)
        for side in SIDES:
            # Split titanium rails frame flexible piping on the flexor side.
            def track(x,y,z):return at(x*l,side*y*ra,z*ra)
            line('rubber',track(-.32,.55,-.07),track(.27,.52,-.065),.148,6)
            line('stitch',track(-.31,.56,.04),track(.23,.52,.046),.07,5)
            if posture not in SPELL:continue
            disk('Axle','steel',track(-.25,.65,-.13),mul(right,side),.179,.145,7)
            disk('Spline','rubber',track(-.25,.71,-.13),mul(right,side),.084,.09,5)
        if posture in SPELL or posture=='load':
            center=add(mid,mul(up,-ra*.85))
            dpad('Fingerpad','rubber',center,t,mul(up,-1),l*.72,ra*1.19,.169,.24)
            for g in [-1,0,1]:
                dpad('Chevron','weave',xy(center,t,right,up,g*l*.191,0,-.081),t,mul(up,-1),.102,ra*.86,.05,0)
        if not k:
            for s in SIDES:
                disk('Side hinge','edge',at(-.18*l,s*ra*.686,.01),mul(right,s),.156,.17,6)
        if k==2:
            beam(title+' | toe','rubber',mix(a,b,.79),add(b,mul(t,.35)),ra*.86,ra*.64,7)
            for idx in range(3):
                center=add(mix(a,b,.28+idx*.18),mul(up,-ra*.83))
                line('rubber',add(center,mul(right,-.36)),add(center,mul(right,.36)),.096,4)
def palm():
    shape('Glove liner','weave',[[(x,y,z) for y,z in rounded(yy,zz,w,h,b)] for x,yy,zz,w,h,b in [
        (-1.9,-.05,0,5.2,5.9,1.48),(.65,-.1,.32,5.56,6.35,1.49),(3.7,.02,.59,4.48,8.35,1.24),(6.18,.26,.45,3.4,8.67,.92),(7.31,.31,.56,2.9,7.6,.78)]])
    u=unit((1,.18,0));n=unit((.18,-1,0));v=cross(n,u)
    p=(3.11,-2.61,.38)
    def at(x,y,z):return xy(p,u,v,n,x,y,z)
    def pad(m,x,y,z,w,h,d,b=.19):
        dpad('Gauntlet',m,at(x,y,z),u,n,w,h,d,b)
    pad('rubber',0,0,-.27,5.51,6.22,.81,.97)
    pad('plate',0,0,.138,5.09,5.75,.41,.82)
    if style==0:
        # Separate machined impact tiles, screws and protected warning lamps.
        for j in (-1,0,1):
            y=j*1.56
            pad('rubber',0,y,.37,4.61,1.46,.28,.31)
            pad('plate',-.27,y,.51,3.52,1.22,.21,.19)
            pad('detail',-.88,y,.627,1.73,.68,.11,.17)
            pad('crew',.53,y,.623,.92,.69,.12,.1)
            for x in [-1.41,-.86,-.31]:pad('rubber',x,y,.701,.18,.52,.068,0)
            disk('Screw','edge',at(1.78,y,.533),n,.379,.19,8)
            pad('rubber',1.78,y,.63,.42,.11,.07,0)
    elif style==1:
        disk('Inlay','detail',at(0,0,.392),n,2.29,.36,16)
        disk('Ceramic','plate',at(0,0,.57),n,1.93,.27,16)
        for i in range(4):
            dial('Halo','crew',at(0,0,.632),u,v,n,1.83,2.19,.18,5,(6+90*i,84+90*i))
        pad('detail',0,0,.699,2.86,.92,.18,.12)
        pad('detail',0,0,.724,.86,2.87,.17,.12)
        pad('light',0,0,.823,.44,1.98,.095,.1)
        pad('light',0,0,.843,1.94,.47,.089,.1)
    else:
        facets('Star setting','edge',at(0,0,.4),u,v,n,[(-2.52,0),(0,-2.9),(2.52,0),(0,2.9)],.32)
        facets('Shadow','rubber',at(0,0,.562),u,v,n,[(-2.22,0),(0,-2.58),(2.22,0),(0,2.58)],.166)
        for k in range(4):
            a=radians(k*90);uu=add(mul(u,cos(a)),mul(v,sin(a)));vv=cross(n,uu)
            facets('Petal','detail',at(0,0,.673),uu,vv,n,[(.39,0),(.98,-.56),(2.07,0),(.98,.56)],.2)
            line('edge',xy(at(0,0,.77),uu,vv,n,.54,0,0),xy(at(0,0,.77),uu,vv,n,1.76,0,0),.075,5)
        disk('Moon','crew',at(0,0,.79),n,.74,.31,8)
        disk('Spark','light',at(0,0,.96),n,.42,.14,8)
    for s in SIDES:
        for x in (-1.57,1.57):
            disk('Rivet','edge',at(x,2.31*s,.39),n,.22,.17,6)
            disk('Socket','rubber',at(x,2.31*s,.49),n,.12,.07,6)
    for j in range(4):
        z=3.51-j*2.02
        dpad('Knuckle','rubber',(6.39,-1.44,z),(1,.14,0),n,1.67,1.67,.54,.32)

    for j in range(3):
        dpad('Grip patch','rubber',(1.41+1.76*j,2.52-.261*j,.39),X,Y,1.27,4.5,.29,.29)
    armor(p,u,v,n)
    # Identical contact envelope on the grip, projected core on spell hands only.
    disk('Conductor','rubber',(4,2.21,.58),Y,1.69,.5,8)
    disk('Palm','crew',(4,2.49,.58),Y,1.39,.11,8)
    disk('Well','rubber',(4,2.56,.58),Y,1.02,.068,8)
    if posture in SPELL:
        dial('Collimator','edge',(4,2.61,.58),X,Z,Y,1.54,1.81,.24,16)
        disk('Vortex','light',(4,2.65,.58),Y,.75,.27,10)
        for s in SIDES:
            for j in (-1,0,1):
                x=4+j*1.17
                fillet('crew',[(x,2.68,.58+s*1.13),(x+.11*j,2.54,.58+s*2.01),(x+.41*j,1.71,.58+s*3.38)],.127)
        if style==1:
            panel('Cross','plate',(4,2.79,.58),X,Z,.42,2,.14,.05)
            panel('Cross','plate',(4,2.77,.58),X,Z,2,.42,.14,.05)
        elif style==2:
            disk('Diamond','detail',(4,2.82,.58),Y,.63,.19,4)
            disk('Spark','light',(4,2.92,.58),Y,.36,.18,4)
    for s in SIDES:
        line('crew',(1.35,-2.14,.26+s*2.75),(5.56,-1.84,.34+s*2.64),.142)
        for j in range(4):
            x=2.01+j*.86;z=.27+s*2.74
            line('edge',(x,-2.84+.18*(x-3),z),(x+.38,-2.3+.18*(x-3),z+.08*s),.076,4)
    # Articulated metacarpal braces and a stitched saddle across the wrist.
    for s in SIDES:
        path=[(-1.16,-1.77,.21+s*1.8),(.71,-2.18,.32+s*2.25),(2.78,-1.72,.41+s*2.66),(5.61,-1.18,.46+s*2.87)]
        fillet('rubber',path,.28,7)
        fillet('edge' if style!=1 else 'crew',[add(v,(0,-.23,0)) for v in path],.068,5)
        for j in range(4):
            x=-.86+.42*j;y=-2.96-.02*j
            beam('Stitch','crew' if j==2 else 'edge',(x,y,.4+s*1.01),(x,y+.47,.4+s*1.66),.075,None,4)
    # Secondary palm detail only on the casting poses.
    if posture in SPELL:
        for j in range(3):
            for side in SIDES:
                dpad('Insulated pad','plate' if j!=1 else 'detail',(2.55+1.51*j,2.21-.1*j,.48+side*2.45),X,Y,1.19,1.14,.39,.27)
                dpad('Groove','rubber',(2.55+1.51*j,2.41-.1*j,.48+side*2.45),X,Y,.77,.26,.11,.07)
    beam('Wrist gasket','rubber',(-2.82,0,0),(-.74,0,0),3.69,3.55,12)
    # Short bellows with biased volume away from the load-bearing face.
    def cuff(tag,m,profile):
        def bend(x,y,z):
            if posture in ('right','vertical','load') and y>0:
                # Keep the wrist web clear of the magazine release.
                y*=.44 if posture!='right' else .32
            return x,y,z
        shape(tag,m,[[bend(x,-.43+ry*cos(a),.19+rz*sin(a)) for a in [tau*j/16 for j in range(16)]] for x,ry,rz in profile])
    cuff('Bellows','weave',[(-1.8,3.41,3.47),(-1.14,3.56,3.93),(.13,3.45,4.11),(1.46,3.01,3.89),(2.22,2.69,3.38)])
    for j in range(4):
        x=-1.18+.68*j
        ry=3.64-.126*j;rz=3.95+.14*sin(j)
        cuff('Bellows','rubber',[(x-.35,ry-.21,rz-.18),(x-.13,ry+.05,rz+.19),(x+.13,ry+.05,rz+.19),(x+.31,ry-.21,rz-.18)])
    cuff('Bellows','crew',[(-1.42,3.72,4.14),(-1.24,3.79,4.22),(-1.06,3.67,4.12)])
    for side in SIDES:
        points=[(-1.58,-3.16,side*2.8+.17),(-.34,-3.49,side*2.68+.19),(1.48,-3.18,side*2.6+.21),(2.68,-2.82,side*2.49+.31)]
        for a,b in zip(points,points[1:]):
            beam('Flex cable','rubber',a,b,.277,n=8)
            beam('Flex cable','edge',add(a,(0,-.209,.05)),add(b,(0,-.209,.05)),.097,n=6)
        dpad('Ferrule','steel',(1.12,-3.45,side*2.61+.27),X,unit((0,-1,.49*side)),.52,.69,.49,.1)

INDEX=(7,.55,3.2)
def glove(pose):
    global posture
    posture=pose
    def mapping(p):
        x,y,z=p
        if pose in ('box','cradle'):return z,x,y
        if pose=='right':return x,-y+.81*max(0,min(1,(x+2)/2.5))*max(0,min(1,(6-y)/3))*max(0,min(1,(7-x)/1.34)),z
        return p
    start(key(style,'hand_'+pose),mapping)
    palm()
    thumb(pose)
    split=pose in ('cast','point','cup')
    for j in range(4):
        if split and j in (1,2):continue
        if j or pose!='right' and not split:finger(j,pose)
    if pose=='right':
        start(key(style,'hand_trigger'),lambda p:sub(mapping(p),TRIGGER))
        finger(0,pose)
    if split:
        start(key(style,pose+'_flex'),lambda p:sub(p,(7,.55,.23)))
        finger(1,pose);finger(2,pose)
        start(key(style,'hand_'+pose+'_index'),lambda p:sub(p,INDEX))
        finger(0,pose)


def sleeve(left):
    name='sleeve_left' if left else 'sleeve_right'
    start(key(style,name),lambda p:p if left else (p[0],-p[1],p[2]))
    def wrap(name,mat,profile,n=12):
        shape(name,mat,[[(x,r*cos(tau*i/n+pi/n),r*sin(tau*i/n+pi/n)*.945) for i in range(n)] for x,r in profile])
    wrap('Soft sleeve','weave',[(-32,6.48),(-28,6.82),(-22,6.24),(-13,5.56),(-4,4.53),(0,3.56)],16)
    for x,r in [(-31,6.72),(-28,6.89),(-25,6.66),(-10,5.68),(-8,5.32),(-6,5.22),(-3.5,4.63)]:
        wrap('Accordion','rubber',[(x-.62,r-.08),(x-.24,r+.24),(x+.45,r-.04)])
    wrap('Wrist lock','plate',[(-5.5,4.98),(-4.8,5.22),(-2.24,5.12),(-1.75,4.37)],16)
    wrap('Seal','crew',[(-4.1,5.32),(-3.3,5.3)],16)
    wrap('Cable ring','rubber',[(-2.19,4.61),(-1.31,4.4),(.33,3.72)])
    wrap('Bicep strap','rubber',[(-25.72,6.77),(-22.03,6.87)])
    wrap('Piping','crew',[(-23.48,6.96),(-22.53,6.98)])
    for j in range(8):
        a=tau*(j+.5)/8
        n=(0,cos(a),sin(a))
        panel('Cuff ratchet','rubber',add((-3.74,0,0),mul(n,5.08)),X,cross(n,X),1.36,1.34,.48,.16)
        beam('Rivet','edge',add((-3.73,0,0),mul(n,5.22)),add((-3.73,0,0),mul(n,5.42)),.32,None,6)
        beam('Index','detail',add((-3.73,0,0),mul(n,5.39)),add((-3.73,0,0),mul(n,5.48)),.17,None,6)
    for j,a in enumerate((-1.26,-.33,.53,2.51,3.33)):
        n=(0,cos(a),sin(a))
        u=unit(sub(X,mul(n,.095)));v=unit(cross(n,u))
        p=add((-16.32,0,0),mul(n,5.59))
        def pad(m,x,y,z,w,h,d,b=.23):dpad('Bracer',m,xy(p,u,v,n,x,y,z),u,n,w,h,d,b)
        pad('rubber',0,0,0,12.21,4.03,1.28,.81)
        if style==0:
            pad('plate',0,0,.49,11.73,3.46,.81,.55)
            pad('rubber',0,0,.92,9.93,2.63,.33,.41)
            for k in range(6):
                x=-4.+1.57*k
                pad('crew' if k in (0,5) else 'plate',x,0,1.1,1.31,2.49,.36,.26)
                if j in (2,3):
                    pad('edge',x-.38,0,1.32,.24,1.91,.17,.05)
                    pad('detail',x+.18,0,1.3,.39,1.6,.14,0)
        if style==1:
            pad('plate',0,0,.54,11.72,3.44,.79,.81)
            pad('detail',0,0,.94,10.42,2.68,.27,.44)
            pad('rubber',0,0,1.07,8.69,1.72,.21,.45)
            a=xy(p,u,v,n,-3.65,0,1.12);b=xy(p,u,v,n,3.65,0,1.12)
            beam('Ampoule','crew',a,b,.49,None,8)
            for s in SIDES:
                disk('Crimp','edge',xy(p,u,v,n,s*3.47,0,1.14),u,.76,.69,10)
            if j in (2,3):
                for k in range(6):
                    pad('light' if k==4 else 'plate',-2.4+k,.32,1.53,.14,.52 if k%2 else .68,.13,.014)
        if style==2:
            pad('plate',0,0,.58,11.66,3.37,.74,.59)
            for k in (-1,0,1):
                x=k*3.17
                facets('Lamella','edge',xy(p,u,v,n,x,0,.99),u,v,n,[(-2.08,0),(-.41,-1.59),(2.09,0),(-.41,1.59)],.36)
                facets('Lamella','weave',xy(p,u,v,n,x,0,1.17),u,v,n,[(-1.7,0),(-.4,-1.22),(1.72,0),(-.4,1.22)],.29)
                facets('Lacquer','crew',xy(p,u,v,n,x,0,1.31),u,v,n,[(-1.16,0),(-.21,-.69),(1.19,0),(-.21,.69)],.27)
            if j in (2,3):
                for s in SIDES:
                    for k in (-1,0,1):disk('Dot','detail',xy(p,u,v,n,k*3.24,s*.96,1.16),n,.22,.41,6)
    # Lateral seam bars, color-coded status strips and heat vents surround the buckle.
    for j in range(10):
        a=(j+.5)*tau/10
        n=(0,cos(a),sin(a));v=cross(n,X)
        p=add((-26.04,0,0),mul(n,6.65))
        dpad('Elbow shingle','plate',p,X,n,4.15,2.45,.67,.41)
        dpad('Grip tape','rubber',add(p,mul(n,.39)),X,n,3.55,1.76,.23,.28)
        for z in SIDES:
            dpad('Spacer','crew' if j%2 else 'edge',add(add(p,mul(n,.54)),mul(X,z*.52)),X,n,.32,1.31,.14,0)
    for a in (1.02,1.38,1.74,2.1):
        n=(0,cos(a),sin(a));p=add((-3.01,0,0),mul(n,4.92))
        dpad('Actuator','rubber',p,X,n,1.55,1.67,.62,.24)
        dpad('Actuator','detail',add(p,mul(n,.31)),X,n,1.24,1.39,.23,.21)
        dpad('Signal','light' if left else 'edge',add(p,mul(n,.46)),X,n,.49,.98,.14,.08)
    # Focus socket retains its original sleeve-local orientation and base height.
    n=(0,.30,.954);u=(1,-.03,-.09);v=unit(cross(n,u))
    p=(-9.4,1.77,5.45)
    def pad(m,x,y,z,w,h,d,b=.32):dpad('Focus mount',m,xy(p,u,v,n,x,y,z),u,n,w,h,d,b)
    pad('rubber',0,0,0,8.36,7.41,1.87,.91)
    pad('plate',0,0,.99,7.72,6.96,.72,.84)
    pad('rubber',0,0,1.4,6.77,5.82,.33,.61)
    for s in SIDES:
        pad('crew',1.91,s*3.43,1.1,1.3,.81,.72,.12)
        for j in range(5):pad('edge',-1.71+j*.83,s*2.58,1.59,.27,.26,.14,0)
        pad('light' if left else 'detail',s*2.96,0,1.62,.24,3.81,.15,0)
    if style==0:
        for j in range(3):
            for s in SIDES:
                a=xy(p,u,v,n,-1.36+j*1.17,s*1.57,1.62);b=xy(p,u,v,n,-.41+j*1.17,0,1.62)
                line('crew' if j!=2 else 'light',a,b,.21,6)
    elif style==1:
        pad('detail',0,0,1.62,4.24,4.24,.21,.83)
        pad('plate',0,0,1.72,3.44,1.11,.17,.2)
        pad('plate',0,0,1.74,1.1,3.43,.18,.2)
        for s in SIDES:pad('crew',s*2.19,0,1.64,.26,1.92,.21,0)
    else:
        for i in range(8):
            a=tau*i/8
            line('edge',xy(p,u,v,n,cos(a)*2.23,sin(a)*2.23,1.61),xy(p,u,v,n,cos(a+3*tau/8)*2.23,sin(a+3*tau/8)*2.23,1.62),.109)
        disk('Star','light',xy(p,u,v,n,0,0,1.63),n,.72,.23,6)
    # Frame over the forearm carries the meter, in a separate plane from the charm.
    dpad('Saddle','plate',(-16,0,5.36),X,Z,7.25,7.24,1.64,1.41)
    dpad('Shadow','rubber',(-16,0,6.09),X,Z,6.86,6.91,.84,1.21)
    if left:
        count=(12,24,8)[style]
        dial('Bezel','edge',(-16,0,6.61),X,Y,Z,2.71,3.28,.55,count)
        disk('Dial','weave',(-16,0,6.48),Z,2.84,.31,count)
        for j in range(13):
            a=radians(-60+j*10)
            d=(cos(a),sin(a),0)
            loc=add((-16,0,6.67),mul(d,2.27 if j%3==0 else 2.4))
            dpad('Graduation','light' if j%3==0 else 'crew',loc,d,Z,.71 if j%3==0 else .39,.17,.12,0)
        for j in range(3):
            dial('Progress',('detail','crew','light')[j],(-16,0,6.89),X,Y,Z,2.79,3.14,.17,5,(-59+j*40,-23+j*40))
        for j in range(3):
            dpad('Charge','crew' if j!=2 else 'light',(-17.56+.24*j,0,6.67),X,Z,.144,2.43-j*.49,.13,.04)
        disk('Pinion','edge',(-16,0,6.75),Z,.52,.42,12)
        for s in SIDES:
            for t in SIDES:disk('Knob','detail',(-16+s*2.55,2.37*t,6.48),Z,.28,.43,8)
    else:
        dpad('Reserve','plate',(-16,0,6.51),X,Z,5.79,5.48,.58,.69)
        dpad('Reserve','detail',(-16,0,6.79),X,Z,4.55,3.92,.24,.41)
        for j in range(5):
            dpad('Grid','crew' if j==0 else 'rubber',(-17.63+j*.81,0,6.97),X,Z,.52,3.1,.27,.14)
    for s in SIDES:
        fillet('crew',[(-22.31,2.84*s,5.81),(-20.78,2.84*s,6.18),(-19.33,2.19*s,6.23),(-18.53,1.4*s,5.79)],.21)
        fillet('edge',[(-22.3,3.24*s,5.61),(-20.76,3.29*s,5.94),(-19.21,2.7*s,6.07),(-18.62,1.98*s,5.74)],.14)
    bracer(left)
def armor(p,u,v,n):
    # Protected wiring between the wrist and a fan of four impact shells.
    for j in range(4):
        z=3.51-j*2.02
        q=(6.28,-1.93,z)
        r=unit((1,.14,0))
        def cap(m,x,y,d,w,h,t,b=.13):
            dpad('Turtle shell',m,xy(q,r,v,n,x,y,d),r,n,w,h,t,b)
        cap('rubber',.04,0,.03,1.52,1.54,.28,.31)
        cap('weave',.08,0,.183,1.28,1.28,.18,.31)
        cap('plate' if style!=2 else 'rubber',.07,0,.312,1.05,1.01,.142,.31)
        cap('detail' if style==2 else 'rubber',.04,0,.411,.79,.43,.093)
        if j<2:cap('light',.051,0,.464,.49,.22,.06,.055)
        for side in SIDES:
            c=xy(q,r,v,n,-.11,.64*side,.181)
            disk('Knuckle lock','rubber',c,n,.105,.156,6)
        for k in range(3):
            x=5.36+k*.16
            dpad('Pleat','rubber' if k!=1 else 'weave',(x,-1.98+.08*k,z*.89),r,n,.23,1.07,.38,.06)
    for sign in SIDES:
        # Three overlapping thumb-saddle scutes, bounded on the palm side.
        for j in range(3):
            center=(1.21+1.73*j,-1.19,.51+sign*(3.14+.22*j))
            normal=unit((-.06,-.45,sign*.895));h=cross(normal,X)
            dpad('Saddle','rubber',center,X,normal,2.14,1.53,.83,.32)
            if posture=='vertical' and j>0:continue
            dpad('Saddle armor','plate',add(center,mul(normal,.36)),X,normal,1.81,1.27,.36,.34)
            dpad('Keyline','crew',add(center,mul(normal,.54)),X,normal,1.21,.23,.09,.055)
            for c in SIDES:
                disk('Star screw','edge',xy(center,X,h,normal,.36*c,.35,.531),normal,.123,.1,6)
        path=[(-1.92,-2.43,sign*2.13),(.95,-2.75,sign*2.79+.3),(4.46,-2.21,sign*3.08+.46),(5.46,-1.96,sign*2.98+.5)]
        fillet('rubber',path,.236)
        fillet('detail',[add(q,(0,-.13,.074*sign))for q in path],.125)
        for j in range(7):
            a=mix(path[1],path[2],(j+.25)/7)
            line('stitch',add(a,(0,-.16,-.19*sign)),add(a,(.13,-.18,.22*sign)),.061,5)
        # Trim housing faces the camera on the left hand at rest.
        c=add(p,mul(v,sign*2.55))
        dpad('Rim','steel',add(c,mul(n,.24)),u,n,3.16,.51,.31,.12)
        for j in range(5):
            dpad('Stipple','light' if j==0 else 'rubber',xy(c,u,v,n,-1.12+j*.56,0,.418),u,n,.34,.27,.079,.055)

def bracer(left):
    # Asymmetric shroud over the wrist, at the very edge visible from behind the weapon.
    for j,a in enumerate((.71,1.08,1.45,1.82,2.19,2.56,2.93)):
        n=(0,cos(a),sin(a));u=unit(add(X,mul(n,-.17)));v=cross(n,u)
        p=add((-2.5,0,0),mul(n,4.99))
        def at(x,y,z):return xy(p,u,v,n,x,y,z)
        # Feathered clearance at positive X, so the sleeve remains outside the bending wrist.
        if j<1 or j>5:
            dpad('Shoulder bolt','rubber',at(0,0,.04),u,n,1.09,1.58,.54,.18)
            disk('Thumbwheel','steel',at(0,0,.27),n,.44,.21,8)
            disk('Socket','rubber',at(0,0,.4),n,.22,.11,6)
        else:
            dpad('Gorget','rubber',at(.09,0,.124),u,n,1.55,1.76,.47,.21)
            facets('Gorget','steel',at(.19,0,.369),u,v,n,[(-.67,-.77),(.38,-.71),(.84,0),(.38,.71),(-.67,.77)],.25)
            facets('Crest','plate' if style==1 else 'rubber',at(.21,0,.51),u,v,n,[(-.43,-.58),(.38,0),(-.43,.58)],.11)
            if j%2:
                dpad('Reflector','light' if j==3 and left else 'detail',at(.12,0,.58),u,n,.21,.63,.09,.06)
    if left:
        for j in range(11):
            a=radians(79+20*j)
            c=(-16+2.984*cos(a),2.984*sin(a),6.87)
            u=(cos(a),sin(a),0)
            dpad('Edge notch','rubber',c,u,Z,.37,.21,.2,.034)
            if j%2:
                dpad('Scale','edge',add(c,(0,0,.105)),u,Z,.27,.126,.084,0)
    # Moving charge shuttle on a low asymmetric track behind the meter.
    for s in SIDES:
        p=(-21.16,1.52*s,6.16)
        dpad('Track','rubber',p,X,Z,3.69,.88,1.17,.23)
        dpad('Track','steel',add(p,(0,0,.589)),X,Z,3.61,.52,.16,.15)
        for j in range(5):
            dpad('Hash','crew' if j<3 else 'edge',add(p,(-1.22+j*.58,0,.69)),X,Z,.23,.37,.08,0)
    dpad('Undercut','rubber',(-21.22,0,6.02),X,Z,3.76,3.16,.77,.29)
    for j in range(4):dpad('Plate','steel',(-22.31+.74*j,0,6.41),X,Z,.45,2.81,.19,.09)
    # Cloth gussets and riveted straps over the barrel of the forearm.
    for j,theta in enumerate([-.08,.35,2.75,3.17,3.59,4.03,4.48,4.94,5.39,5.84]):
        normal=(0,cos(theta),sin(theta));v=cross(normal,X)
        q=add((-19.15,0,0),mul(normal,5.87))
        t=unit(add(X,mul(normal,-.086)))
        dpad('Cable braid','weave',q,t,normal,6.43,1.85,.88,.46)
        for side in SIDES:
            a=xy(q,t,v,normal,-2.69,.74*side,.29);b=add(a,mul(t,5.24))
            line('rubber',a,b,.192,6)
            line('stitch',add(a,mul(normal,.15)),add(b,mul(normal,.15)),.073)
        for k in range(3):
            dpad('Hem','detail' if k==0 else 'crew',xy(q,t,v,normal,-2.43+k*.39,0,.46),t,normal,.19,1.33,.127,.03)
    for s in SIDES:
        for j in range(3 if s>0 else 0):
            y=1.38*(j-1)
            a=(-4.97,y,4.96)
            dpad('Clamp','rubber',a,X,Z,1.92,1.27,.72,.22)
            dpad('Clamp','steel',add(a,(0,0,.38)),X,Z,1.62,1.03,.19,.22)
            dpad('Inset','detail',add(a,(0,0,.48)),X,Z,.93,.59,.1,.11)
        dpad('Dial cheek','steel',(-15.93,3.52*s,5.43),X,Z,4.13,.62,1.53,.21)
        for j in range(4):
            dpad('Bezel','edge',(-17.34+j*.93,3.48*s,6.26),X,Z,.48,.63,.32,.12)
    if left:
        start(key(style,'shuttle'))
        dpad('Slider','plate',A,X,Z,.94,2.69,.38,.26)
        dpad('Slide rail','rubber',(0,0,.184),X,Z,.72,2.43,.23,.19)
        dpad('Bar','light',(0,0,.31),X,Z,.38,1.81,.11,.09)
        for s in SIDES:disk('Guide','edge',(0,1.32*s,0),Z,.32,.52,9)
def needle():
    start(key(style,'meter'),lambda p:mul(p,DIAL))
    disk('Bearing','rubber',(0,0,.151),Z,.47,.31,10)
    disk('Pin','crew',(0,0,.31),Z,.34,.16,8)
    disk('Pin','light',(0,0,.42),Z,.17,.135,8)
    if style==0:
        facets('Needle','edge',(0,0,.14),X,Y,Z,[(-.41,-.21),(1.92,-.18),(2.53,0),(1.92,.18),(-.41,.21)],.21)
        dpad('Needle','light',(1.31,0,.26),X,Z,1.61,.133,.078,.024)
    if style==1:
        dpad('Needle','plate',(1.12,0,.143),X,Z,2.41,.41,.18,.11)
        dpad('Needle','light',(1.44,0,.242),X,Z,1.86,.174,.112,.05)
        dpad('Needle','light',(1.95,0,.245),X,Z,.18,.87,.121,.05)
    if style==2:
        facets('Needle','edge',(0,0,.15),X,Y,Z,[(0,0),(1.62,-.42),(2.54,0),(1.62,.42)],.22)
        facets('Needle','light',(0,0,.274),X,Y,Z,[(.57,0),(1.6,-.21),(2.1,0),(1.6,.21)],.095)
def build():
    global style
    library.clear()
    for style in range(3):
        for pose in POSES:glove(pose)
        sleeve(True);sleeve(False);needle()
def write():
    OUT.mkdir(exist_ok=True,parents=True)
    for name,parts in library.items():
        palette=swatch(SUITS.index(name.split('_')[1]))
        lines=[]
        for m,a,b,c in triangles(parts):
            rgb=' '.join(map(str,palette[m]))
            verts=' '.join(f'{v:.4f}'.rstrip('0').rstrip('.') if abs(v)>=.00005 else '0' for v in a+c+b)
            lines.append(f'{rgb} {verts}\n')
        (OUT/(name+'.tri')).write_bytes(''.join(lines).encode('ascii'))
        if '_g_' in name:print(name,len(lines),len(set(m for _,m,*_ in parts)))
if __name__=='__main__':build();write()
