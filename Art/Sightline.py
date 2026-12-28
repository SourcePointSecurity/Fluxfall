"""Sightline. Original modular enemy foundry. Never edits the installed models."""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'

LEGACY=next(p/'Content'/'Models' for p in HERE.parents if (p/'Content/Models/charger_body.tri').exists())
NAMES=('vanguard','lancer','bulwark')
SCALE=(1.,.95,1.22)
BASE=('charger','ranged','tank')
SLOT=('thigh','upper','torso','head','shin','foot','hand')
LABELS=('near','mid','far')
ROLE=(('ff6429','ff2039'),('a85cff','31eeff'),('ffb332','ff390d'))
palette=dict(ink='101720',carbon='2b394b',steel='73889b',ivory='dedbcb',paint=ROLE[0][0],eye=ROLE[0][1])
def tint(i):
    palette['paint'],palette['eye']=ROLE[i]
def asset(i,grade,part):
    return 'sight_'+NAMES[i]+'_'+LABELS[grade]+'_'+part
def add(a,b):return tuple(i+j for i,j in zip(a,b))
def sub(a,b):return tuple(i-j for i,j in zip(a,b))
def mul(a,s):return tuple(i*s for i in a)
def dot(a,b):return sum(i*j for i,j in zip(a,b))
def unit(v):return mul(v,1/sqrt(dot(v,v)))
def cross(a,b):
    x,y,z=a;u,v,w=b
    return y*w-z*v,z*u-x*w,x*v-y*u
def rot(v,axis,t):
    a,b,c=v
    if axis==0:return a,b*cos(t)-c*sin(t),b*sin(t)+c*cos(t)
    if axis==1:return a*cos(t)+c*sin(t),b,c*cos(t)-a*sin(t)
    return a*cos(t)-b*sin(t),a*sin(t)+b*cos(t),c
X,Y,Z=(1,0,0),(0,1,0),(0,0,1)
sides=(-1,1)
models={}
def part(name,pivot=(0,0,0)):
    global current,offset,spin
    current=models[name]=[]
    offset=pivot;spin=0
def solid(label,mat,verts,faces):
    pts=[sub(rot(p,0,spin),offset) for p in verts]
    # Orient each closed primitive by signed volume. Caps and sides use matching edge winding.
    vol=sum(dot(pts[f[0]],cross(pts[f[i]],pts[f[i+1]])) for f in faces for i in range(1,len(f)-1))
    assert abs(vol)>1e-6,(label,mat,vol)
    current.append((label,mat,pts,faces if vol>0 else [f[::-1] for f in faces]))
def loft(label,mat,rings,closed=False):
    n=len(rings[0]);m=len(rings)
    assert all(len(r)==n for r in rings)
    faces=[]
    if not closed:faces=[tuple(reversed(range(n))),tuple(range(n*(m-1),m*n))]
    for k in range(m if closed else m-1):
        a,b=n*k,n*((k+1)%m)
        faces.extend((a+i,a+(i+1)%n,b+(i+1)%n,b+i) for i in range(n))
    solid(label,mat,[v for r in rings for v in r],faces)
def beam(mat,a,b,r,end=None,n=8,label='Strut',twist=0):
    d=unit(sub(b,a));u=unit(cross(d,Z if abs(d[2])<.9 else X));v=cross(d,u)
    def loop(p,r):
        return [add(p,add(mul(u,r*cos(k*tau/n+twist)),mul(v,r*sin(k*tau/n+twist)))) for k in range(n)]
    loft(label,mat,[loop(a,r),loop(b,r if end is None else end)])
def hub(mat,p,r,l,n=12,axis=X,label='Bearing'):
    d=mul(axis,l/2);beam(mat,sub(p,d),add(p,d),r,n=n,label=label)
def rim(mat,p,r,w,depth,n=20,axis=0,arc=(0,tau),label='Race'):
    sealed=arc==(0,tau)
    def v(a,t,rad):
        q=(t,rad*cos(a),rad*sin(a))
        return add(p,q if axis==0 else (q[1],q[0],q[2]))
    loft(label,mat,[[v(arc[0]+(arc[1]-arc[0])*i/n,t,rad) for t,rad in
        [(-depth/2,r-w),(depth/2,r-w),(depth/2,r),(-depth/2,r)]] for i in range(n+int(not sealed))],sealed)
def plate(mat,x,depth,coords,label='Inlay',shrink=1):
    # Convex outlines in the YZ plane, cast with a slight draft towards the front.
    y0,z0=map(lambda a:sum(a)/len(a),zip(*coords))
    loft(label,mat,[[(x+dx,y0+(y-y0)*s,z0+(z-z0)*s) for y,z in coords] for dx,s in [(-depth/2,1),(depth/2,shrink)]])
def tris(prims):
    for label,m,verts,faces in prims:
        for face in faces:
            for j in range(1,len(face)-1):
                yield m,verts[face[0]],verts[face[j+1]],verts[face[j]]
def band(m,y,d,coords,title='Inset',shrink=1):
    x0,z0=map(lambda a:sum(a)/len(a),zip(*coords))
    loft(title,m,[[(x0+(x-x0)*s,k,z0+(z-z0)*s) for x,z in coords] for s,k in [(1,y-d/2),(shrink,y+d/2)]])
def box(m,x,y,z,l,w,h,title='Inset'):
    band(m,y,w,[(x-l/2,z-h/2),(x+l/2,z-h/2),(x+l/2,z+h/2),(x-l/2,z+h/2)],title)

def octo(u,v,w,h,r):
    a=w*.5;b=h*.5
    assert 0<r<min(a,b)
    return [(u+x,v+y) for x,y in [(-a+r,-b),(a-r,-b),(a,-b+r),(a,b-r),(a-r,b),(-a+r,b),(-a,b-r),(-a,-b+r)]]
def side(m,x,y,z,w,d,h,r=0,label='Door casting'):
    if not r:box(m,x,y,z,w,d,h,label)
    else:band(m,y,d,octo(x,z,w,h,r),label)
def face(m,x,y,z,d,w,h,r=0,label='End cap'):
    if not r:box(m,x,y,z,d,w,h,label)
    else:plate(m,x,d,octo(y,z,w,h,r),label)
def crown(m,x,y,z,w,d,h,r,label='Roof insert'):
    loft(label,m,[[(a,b,z+i*h*.5) for a,b in octo(x,y,w,d,r)] for i in sides])
def spine(m,profile,label,y=0):
    # x, half beam, lower Z, upper Z, bottom bevel and roof bevel
    rings=[]
    for x,w,lo,hi,a,b in profile:
        assert a+b<hi-lo and w>max(a,b),label
        rings.append([(x,y+t,z) for t,z in
          [(-w+a,lo),(w-a,lo),(w,lo+a),(w,hi-b),(w-b,hi),(-w+b,hi),(-w,hi-b),(-w,lo+a)]])
    loft(label,m,rings)

A=(0,0,0)
ONE=(1,1,1)
def spin_euler(p,r):
    return rot(rot(rot(p,0,-radians(r[2])),1,-radians(r[0])),2,radians(r[1]))
def posed(parts,location=A,angles=A,scale=ONE):
    def p(v):return add(location,spin_euler(tuple(q*w for q,w in zip(v,scale)),angles))
    return [(k,m,[p(v) for v in vertices],polys) for k,m,vertices,polys in parts]
def stack(m,profile,label='Carapace'):
    loft(label,m,[[(a,b,z) for a,b in octo(x,y,w,d,r)] for z,x,y,w,d,r in profile])
def screw(p,r,axis=X):
    hub('ink',p,r,r*.49,8,axis,'Captive flange')
    hub('steel',add(p,mul(axis,.25*r)),r*.61,r*.34,6,axis,'Hex socket')
def bridge(mat,s,x,d,p,label='Yoke',shrink=.91):
    plate(mat,x,d,[(s*a,b) for a,b in p],label,shrink)
def skew(mat,x,y,z,w,h,d,a,label='Cut'):
    loft(label,mat,[[(x+i*d/2,y+u*cos(a)-v*sin(a),z+v*cos(a)+u*sin(a)) for u,v in
          [(-w/2,-h/2),(w/2,-h/2),(w/2,h/2),(-w/2,h/2)]] for i in sides])
def hinge(y,x,z,r,d,near):
    hub('ink',(x,y,z),r,d,10 if near else 6,Y,'Hinge')
    if near:
        for s in sides:
            hub('steel',(x,y+s*d*.48,z),r*.74,2,8,Y,'Trunnion')
            hub('carbon',(x,y+s*(d*.5+1),z),r*.46,1.5,6,Y,'Key')
def head(t,n):
    # Neck origin local (1,0,67). Optical center at (17,0,79) before poses.
    hub('ink',(0,0,-2),9,15,10 if n==0 else 6,Z,'Gimbal')
    if t==0:
        stack('ink',[(-3,5,0,15,18,4),(8,2,0,27,33,5),(21,-2,0,21,27,5)],'Jackal helmet')
        stack('paint',[(16,-2,0,26,32,5),(22,-4,0,23,30,5),(28,-8,0,11,16,3)],'Crest')
        for s in sides:
            bridge('eye',s,15.83,4.4,[(0,7),(13,11),(14,17),(0,14)],'Swept visor')
            if n==2:continue
            bridge('ink',s,12.7,6,[(0,14),(13,17),(11,21),(0,18)],'Brows')
            bridge('paint',s,10,9,[(6,2),(13,6),(15,11),(6,8)],'Jaw blade')
            band('paint',s*15,4,[(-15,7),(-19,26),(-10,21),(0,9)],'Temple fin')
            if n:continue
            hub('steel',(-1,s*16,11),6,3,9,Y,'Receiver')
            hub('ink',(-1,s*18,11),4,2,8,Y,'Audio pickup')
            box('eye',-1,s*19,11,4,1,4,'Ear slit')
            screw((12,11*s,5),1.45)
            skew('ivory',16.3,s*7.5,17.38,10,1.42,2,.23*s,'Crest trim')
        if n==0:
            plate('carbon',14,6,[(-6,0),(0,-3),(6,0),(4,7),(-4,7)],'Muzzle')
            for j in range(3):box('ink',17.3,0,1+j*2,1,6+j,1,'Respirator')
            box('ivory',-6,0,26,10,5,3,'Crown mark')
    if t==1:
        stack('ink',[(-1,3,0,15,16,4),(9,1,0,27,26,6),(23,-2,0,20,24,4)],'Range finder')
        crown('paint',-3,0,21,21,30,6,4,'Scout cap')
        hub('eye',(16,0,12),9.25,5,12 if n<2 else 8,X,'Lens')
        for s in sides:
            beam('paint',(-6,s*11,13),(-13,s*26,40),5.9,1.6,5,'Relay antler')
            if n==2:continue
            side('paint',-2,s*13,10,16,6,23,4,'Temple guard')
            box('eye',-13,s*26,40,3,3.5,3,'Beacon')
            if n:continue
            screw((-2,s*16,10),4,(0,s,0))
            band('ivory',s*15,3,[(-7,12),(-13,21),(-8,19),(-3,12)],'Temple rake')
            beam('steel',(-4,s*10,21),(-10,s*20,33),1.45,n=5)
        if n<2:
            hub('ink',(11,0,12),11.8,6,12,X,'Scope')
            if n==0:
                rim('steel',(15,0,12),11.6,2.1,4.8,16,label='Swaged bezel')
                hub('ink',(18.7,0,12),3.6,1,10,X,'Iris')
                hub('eye',(19.4,0,12),1.85,1,8,X,'Reflex')
                for k in range(5):
                    a=k*72*pi/180
                    skew('ivory',17.5,10*cos(a),12+10*sin(a),1.94,1.59,1,a,'Dial')
    if t==2:
        stack('ink',[(-4,4,0,21,26,5),(6,2,0,31,36,5),(19,1,0,28,34,6)],'Siege helmet')
        crown('paint',0,0,20,31,35,8,5,'Helm ridge')
        face('eye',17,0,12,4,29,7,0,'Sight slot')
        if n<2:
            face('ink',14,0,12,7,35,14,3,'Optic sunshade')
            for s in sides:
                face('paint',14,s*14,4,6,9,9,2,'Snub')
                face('paint',13,s*19,15,10,6,18,2,'Deflector')
                if n==0:
                    screw((18.16,s*18.7,15),2)
                    hub('carbon',(-2,s*18,10),7.2,4,8,Y,'Receiver')
                    hub('steel',(-2,s*20,10),4.6,3,7,Y,'Speaker')
                    skew('ink',19.1,s*7,12,1.9,7,1.3,.17*s,'Optic divider')
                    box('ivory',2,s*8,24,17,5,1.8,'Helmet stripe')
            if n==0:
                face('steel',17,0,3,4,17,10,3,'Blast filter')
                for j in range(4):box('ink',19.4,-6+j*4,2.8,1.4,1.7,6,'Filter slot')
def torso(t,n):
    w=(48,40,58)[t]
    stack('ink',[(-6,0,0,25,35,5),(3,0,0,32,46,7),(21,-1,0,27,33,7),
        (47,-2,0,34,w+7,7),(61,-2,0,31,w-1,7)],'Spinal cage')
    if n<2:
        crown('steel',0,0,3,31,49,9,6,'Hip carriage')
        face('carbon',14,0,6,9,29,17,4,'Belt buckle')
        face('paint',19,0,7,4,17,9,2,'Spline')
        for j in range(2 if n else 3):
            face('carbon',13+j*.91,0,16+7*j,10,28+4*j,6,2,'Abdominal stave')
        if n==0:
            for s in sides:
                beam('steel',(-3,17*s,5),(-8,24*s,38),3.8,2.7,8,'Waist ram')
                beam('ink',(-3,17*s,5),(-6,20*s,22),5.2,4.6,8,'Piston boot')
                box('ink',12,s*17,3,8,7,8,'Lug')
                screw((16,s*17,4),2)
                for k in range(3):
                    box('ink',18.3+k*.88,s*8,16+k*7,2,6,2,'Bend slot')
    # Rear battery collars and armored bridge shared by the foundry series.
    if n<2:
        face('carbon',-17,0,39,17,41,43,6,'Backpack')
        if n==0:
            face('ink',-25,0,42,5,33,36,7,'Cooling bank')
            for j in range(5):box('steel',-28,0,32+j*5,3,22,2.3,'Exhaust')
            box('eye',-29,0,24,3,19,3,'Rear ID')
    for s in sides:
        if n<2:
            hub('ink',(0,27*s,52),10.5,21,8,Y,'Shoulder axle')
            if n==0:
                beam('steel',(-18,s*17,21),(-20,s*24,57),3.1,4.9,7,'Manifold')
                beam('ivory',(-10,s*18,16),(-4,s*22,34),2.6,n=6)
        if t==0:
            bridge('paint',s,10,23,[(2,43),(6,30),(29,47),(33,61),(11,57)],'Arrow plate')
            if n<2:
                bridge('ink',s,22,4,[(8,37),(25,49),(26,55),(9,46)],'Gorget')
                bridge('ivory',s,24,3,[(10,40),(24,50),(24,53),(10,44)],'V trim')
                band('paint',s*19,9,[(-30,42),(-35,70),(-17,58),(-14,31)],'Runner fin')
                if n==0:
                    screw((20.8,25*s,56),2.23)
                    for j in range(3):skew('ink',22,14*s+j*4.35*s,50+j*2.15,2,5,2.5,.48*s,'Rack')
                    beam('ink',(-29,s*19,34),(-30,s*19,59),4.5,n=8)
                    beam('eye',(-30,s*19,54),(-30,s*19,63),3.15,n=6)
        elif t==1:
            bridge('paint',s,7,21,[(5,44),(15,28),(29,52),(21,60),(6,55)],'High arch')
            band('paint',s*22,8,[(-27,43),(-34,84),(-28,79),(-12,41)],'Scapular aerial')
            if n<2:
                bridge('ivory',s,18,4,[(14,37),(26,54),(22,56),(13,43)],'Breast trim')
                beam('steel',(-23,s*24,42),(-28,s*25,73),3.6,n=6)
                if n==0:
                    beam('eye',(-30,s*22,75),(-33,s*22,84),3,n=7)
                    for j in range(3):
                        box('ink',-28-j*1.5,s*24,55+j*6,11,8,3,'Baffle')
                    screw((17.6,s*15,53),2.27)
        else:
            bridge('paint',s,8,23,[(1,32),(24,29),(34,48),(32,61),(3,63)],'Foundry armor')
            face('ink',-17,s*24,51,24,17,53,4,'Exhaust tower')
            if n<2:
                face('steel',-17,s*24,73,23,19,14,3,'Smokestack')
                face('paint',-17,s*24,66,24.8,20,7,3,'Pipe collar')
                bridge('ink',s,19,6,[(9,33),(21,34),(31,47),(31,54),(10,54)],'Grill')
                for j in range(3):
                    skew('steel',23,s*(13+5*j),43+j*1.5,2.8,15-3*j,3,-.15*s,'Grill bar')
                if n==0:
                    hub('ink',(-17,s*24,81),8.1,4,10,Z,'Flue')
                    hub('eye',(-17,s*24,83),6,1.6,8,Z,'Heat')
                    screw((19.8,26*s,58),2.2)
                    screw((19.8,13*s,58),2.2)
                    skew('ivory',20,s*19,57,20,2.4,2,-.1*s,'Bridge')
    # Lancer's power mouth is centred at local Z43, corresponding to B.At(128).
    if t==1:
        hub('ink',(15,0,43),12,15,8 if n else 14,X,'Plasma bore')
        hub('eye',(23,0,43),5,3,7 if n else 12,X,'Plasma aperture')
        if n<2:rim('steel',(22,0,43),10,2,4,10,label='Lock ring')
        if n==0:
            rim('ivory',(18,0,43),14,3,4,14,label='Friction ring')
            for j in range(6):
                a=j*pi/3
                skew('paint',24,9*cos(a),43+9*sin(a),4,3,3,a,'Capacitor')
    else:
        face('ink',19,0,43,10,19,26,4,'Chest socket')
        if n==0:
            face('steel',24,0,43,4,16,23,4,'Escutcheon')
            face('ink',26,0,43,4,14,21,3,'Negative')
        if n<2:
            if t==0:plate('eye',27,6.5,[(-6,47),(0,38),(6,47)],'Down marker')
            else:
                for j in range(3):box('eye',27,-4+j*4,43,6.5,2,12,'Vent light')
        else:box('eye',24,0,43,6,9,9,'Brand')

def lower(t,n):
    w=(19,17,25)[t]
    part('thigh')
    stack('ink',[(1,0,0,18,w,5),(-30,0,0,16,w-4,4),(-40,0,0,15,w-3,5)],'Femur')
    if n==2:box('paint',8,0,-16,7,w-3,17,'Thigh shield')
    if n<2:
        stack('carbon',[(-6,0,0,22,w+2,4),(-12,1,0,24,w+1,4),(-28,2,0,16,w-1,5)],'Quadriceps')
        face('paint',11,0,-17,6,w-3,18,4,'Thigh shield')
        if n==0:
            for s in sides:
                beam('steel',(-8,s*(w*.5-1),-9),(-4,s*(w*.5-2),-37),2.7,2,7)
                box('ink',10,s*(w*.5-2),-14,5,2,11,'Side rail')
            for j in range(3):box('ink',14.3,0,-21+j*4,1.5,w-8,1.5,'Joint gate')
    part('shin')
    stack('carbon',[(0,0,0,17,w-1,4),(-17,-1,0,21,w+2,4),(-42,0,0,15,w-4,4)],'Tibia')
    stack('paint',[(-7,4,0,18,w,4),(-15,6,0,16,w+1,4),(-34,6,0,10,w-4,4)],'Greave')
    if n<2:
        hinge(0,0,0,9,w+2,n==0)
        face('ink',8,0,-.75,10,w,15,4,'Knee pad')
        face('paint',12,0,-1,5,w-5,10,2,'Knee lock')
        if n==0:
            face('ink',13,0,-20,4,w-8,16,3,'Shin insert')
            for i in range(3):skew('steel',15.25,0,-25+5*i,w-11,2,1.5,.15,'Shin vents')
            for s in sides:
                beam('steel',(-7,s*(w/2-3),-5),(-7,s*(w/2-3),-38),2.5,n=7)
                band('ink',s*(w/2),3.7,[(-9,-15),(-8,-24),(-3,-31),(2,-18)],'Calf wing')
            box('ivory',14.8,0,-1,2,w-9,2,'Patella glint')
            if t==0:band('paint',0,8,[(-9,-25),(-17,-10),(-5,-14)],'Running spur')
            if t==2:
                for j in range(2):box('steel',-4,0,-16-8*j,12,29,4,'Armored collar')
    part('foot')
    length=(35,31,41)[t]
    toe=length-12
    crown('ink',length*.5-12,0,-6,length,w+2,8,4,'Tread')
    if n==2:
        box('paint',toe-3,0,-3,8,w-2,7,'Toe plate')
        return
    spine('carbon',[(-11,w*.42,-6,6,2,2),(4,w*.5,-6,9,2,3),(toe-2,w*.5,-7,.4,2,2)],'Instep')
    face('paint',toe-5,0,-3,12,w-1,8,2,'Toe plate')
    if n==0:
        hinge(0,0,0,6.7,w+1,False)
        for s in sides:
            face('steel',toe-3,s*w*.23,-4,10,w*.4,7,2,'Articulated toe')
            box('ink',toe+2,s*w*.23,-5.5,1.3,w*.33,1.2,'Toe notch')
            box('paint',-8,s*w*.44,0,9,6,9,'Heel block')
            for j in range(4):box('steel',-7+7*j,s*(w*.5+1),-8,3.6,1,3,'Sole lug')
        for j in range(3):box('ink',6+4*j,0,4-j*1.67,2,w-3,4,'Boot fold')
def upper(t,n):
    h=(14,12,18)[t]
    stack('ink',[(6,0,0,18,h+3,5),(-29,0,0,16,h+1,4)],'Upper arm')
    if n<2:
        stack('carbon',[(-5,0,0,22,h+6,6),(-22,0,0,18,h+5,4)],'Bicep housing')
        face('steel',9,0,-16.6,6,h,10,3,'Ram cover')
        if n==0:
            for s in sides:
                beam('steel',(-6,s*h/2,-6),(-6,s*h/2,-25),3,n=7)
                beam('ink',(-6,s*h/2,-13),(-6,s*h/2,-26),3.6,n=7)
            box('ink',12.5,0,-17,2,h-5,2,'Pin seam')
    if t==0:
        stack('paint',[(-9,1,0,26,22,4),(7,-1,0,31,29,7),(19,-8,0,13,18,5)],'Jackal mantle')
        if n<2:
            face('ink',13,0,4,6,23,13,4,'Mantle socket')
            if n==0:
                for j in range(3):skew('ivory',16,j*5-5,4,2.2,7,2.4,-.49,'Velocity rake')
                for s in sides:
                    side('ink',-2,12*s,5,19,5,15,3,'Recess')
                    screw((-2,15*s,5),5,(0,s,0))
    elif t==1:
        stack('paint',[(-11,0,0,22,20,6),(4,0,0,27,27,6),(12,-2,0,16,20,4)],'Lancer mount')
        band('ink',0,13,[(-14,-3),(-28,20),(-19,24),(8,8)],'Range sail')
        if n<2:
            face('ink',11,0,1,5,18,11,3,'Shoulder lock')
            if n==0:
                for s in sides:
                    band('ivory',8*s,4,[(-16,4),(-24,19),(-19,21),(-6,8)],'Sail trim')
                    hub('steel',(0,s*12,1),6.7,5,9,Y,'Pivot')
                    hub('ink',(0,s*14,1),4.3,3,7,Y,'Seat')
                for j in range(3):box('eye',14,0,4-j*3,2,10-j*2,1.2,'Status vane')
    else:
        stack('paint',[(-12,0,0,30,33,6),(12,-3,0,39,38,6),(20,-4,0,32,32,5)],'Pile driver cap')
        if n<2:
            face('ink',15,0,5,6,32,19,3,'Arm bumper')
            for j in range(3):skew('paint',18.5,-9+j*9,5,5,14,3,.34,'Hazard stripe')
            if n==0:
                for s in sides:
                    side('carbon',-3,17*s,5,31,6,22,5,'Pauldron')
                    screw((-3,s*20,5),8,(0,s,0))
                    box('steel',-4,s*9,20,28,4,3,'Reinforcement')
def hand(t,n):
    w=(19,17,27)[t]
    if n<2:hinge(0,0,0,8.8,w+1,n==0)
    stack('ink',[(1,0,0,15,w-2,4),(-27,0,0,17,w-1,4)],'Radius')
    if t==0:
        stack('paint',[(-5,0,0,18,19,5),(-14,2,0,23,22,4),(-30,2,0,19,19,4)],'Vambrace')
        face('ink',1,0,-35,21,20,18,4,'Palm')
        for s in sides:
            # Inverted short hooks protect the outer knuckles.
            band('steel',s*8,5,[(-8,-32),(-3,-52),(12,-44),(13,-36),(0,-30)],'Hook')
            if n<2:
                band('paint',s*8,5.7,[(1,-49),(16,-47),(11,-42),(-4,-42)],'Hook tip')
                if n==0:
                    beam('carbon',(-7,8*s,-8),(-5,8*s,-30),3.6,n=7)
                    screw((1,11*s,-33),3.6,(0,s,0))
        if n<2:
            for j in range(3):
                y=(j-1)*5.8
                face('carbon',10,y,-36,8,5.4,13,1.5,'Knuckle')
                if n==0:box('steel',14,y,-35,2.6,4,5,'Ring')
            if n==0:
                face('ink',12,0,-18,5,16,18,4,'Channel')
                for s in sides:skew('eye',15,3.3*s,-18,2.8,14,1.8,-s*.17,'Strike tell')
                for j in range(3):box('ink',7+j*1.5,0,-28+j*3,4,18,1.5,'Lacing')
    elif t==1:
        # The bore runs along local -Z. Pitch up to 90 degrees points downrange.
        stack('paint',[(-3,0,0,18,19,4),(-11,2,0,23,22,4),(-29,2,0,21,20,4)],'Projector')
        hub('ink',(0,0,-39),9.5,25,8,Z,'Emitter tube')
        hub('paint',(0,0,-50),12,9,8,Z,'Muzzle collar')
        if n<2:
            hub('ink',(0,0,-54),9.6,4,8,Z,'Muzzle ring')
            hub('eye',(0,0,-56),6,3,9,Z,'Plasma lens')
            for s in sides:
                box('carbon',0,s*10,-36,13,5,32,'Slide')
                if n==0:
                    box('steel',0,s*13,-36,5,3,27,'Conductor')
                    box('eye',0,s*14,-37,2,2,21,'Charged rail')
                    for j in range(3):side('ink',-5,s*9,-14-j*5,12,8,4,1.3,'Hand linkage')
            if n==0:
                for j in range(3):hub('steel',(0,0,-31-j*5),10.5,2,10,Z,'Ring fin')
                face('ink',11,0,-16,7,19,20,3,'Capacitor well')
                for j in range(4):box('eye',15,0,-10-4*j,2,11,1.8,'Charge readout')
                hub('ink',(0,0,-57),2.9,3,8,Z,'Lens center')
    else:
        stack('paint',[(-3,0,0,19,21,3),(-14,2,0,31,31,6),(-35,2,0,30,29,5)],'Impact sleeve')
        crown('ink',1,0,-42,35,35,19,6,'Impact head')
        crown('paint',1,0,-51,34,34,8,6,'Shock ring')
        if n<2:
            for j in range(4):
                face('steel',17,-10.8+j*7.2,-41,7,6.6,14,1.8,'Knuckle')
            face('ink',17,0,-23,5,22,19,4,'Fist recess')
            for j in range(3):skew('paint',20,6*j-6,-23,3,12,2,.33,'Impact rake')
            if n==0:
                for s in sides:
                    beam('steel',(-4,s*14,-11),(-4,s*14,-39),3.7,n=8)
                    beam('carbon',(-4,s*14,-18),(-4,s*14,-31),4.8,n=8)
                    box('eye',-4,s*18,-24,3,2,8,'Charge gauge')
                    screw((-4,s*17,-41),4,(0,s,0))
                hub('steel',(0,0,-55),14,3,10,Z,'Striker')
                hub('ink',(0,0,-57),10,3,10,Z,'Bore')
                hub('eye',(0,0,-59),7,3,10,Z,'Power cell')
                hub('ink',(0,0,-60),4,4,8,Z,'Impact pin')

BEND=(31,73,55)
def low_merge(t,n):
    # Bake elbow offsets into the medium and distant rigs. Original pivots
    # remain the hip and shoulder. All motion is then carried by just 5 parts.
    models['torso']+=posed(models.pop('head'),(1,0,67))
    models['upper']+=posed(models.pop('hand'),(0,0,-29),(BEND[t],0,0))
    a=24.47
    knee=spin_euler((0,0,-40),(a,0,0))
    models['thigh']=posed(models['thigh'],A,(a,0,0))+posed(models.pop('shin'),knee,(-23.24,0,0))+posed(models.pop('foot'),(0,0,-75))
    for key in ('torso','upper','thigh'):
        def color(m):
            if n==1:return {'carbon':'ink','ivory':'steel'}.get(m,m)
            if key=='thigh':return 'paint' if m=='paint' else 'carbon'
            if key=='upper':return 'paint' if m in ('paint','eye') else 'ink'
            return m if m in ('paint','eye') else 'ink'
        models[key]=[(k,color(m),v,f) for k,m,v,f in models[key]]
def build():
    models.clear()
    for t in range(3):
        for n in (0,1,2):
            part('torso');torso(t,n)
            part('head');head(t,n)
            lower(t,n)
            part('upper');upper(t,n)
            part('hand');hand(t,n)
            finish(t,n)
            if n:low_merge(t,n)
            for key in SLOT[:3 if n else 7]:models[asset(t,n,key)]=models.pop(key)
def write():
    OUT.mkdir(parents=True,exist_ok=True)
    for t in range(3):
        tint(t)
        for n in (0,1,2):
            total=count=0
            sizes=[]
            for k in SLOT[:3 if n else 7]:
                key=asset(t,n,k)
                lines=[]
                colors=set()
                mult=1 if k in ('torso','head') else 2
                for mat,a,b,c in tris(models[key]):
                    col=' '.join(map(str,bytes.fromhex(palette[mat])))
                    colors.add(col)
                    text=' '.join('0' if abs(q)<.0005 else f'{q:.3f}'.rstrip('0').rstrip('.') for q in a+b+c)
                    lines.append(f'{col} {text}\n')
                (OUT/(key+'.tri')).write_bytes(''.join(lines).encode('ascii'))
                total+=mult*len(lines)
                count+=mult*len(colors)
                sizes.append((k,len(lines),len(colors)))
            print(NAMES[t],LABELS[n],total,count,sizes)


def mount(k):
    global current
    current=models[k]
def finish(t,n):
    mount('head')
    if t==0:
        # Forked silhouette inherited from the old scout, now sloped aft.
        for s in sides:
            bridge('paint',s,-5,11,[(10,18),(14,8),(25,16),(27,27)],'Canard')
            bridge('steel',s,-3,8,[(17,13),(24,15),(31,32),(23,25)],'Ear blade')
            if n<2:
                bridge('ink',s,2,3,[(13,15),(22,18),(24,23),(18,20)],'Ear insert')
                if n==0:
                    screw((3,19*s,18),1.7)
                    bridge('ivory',s,1.3,1.2,[(22,18),(25,19),(30,30),(26,25)],'Biting edge')
                    bridge('ivory',s,15,2,[(5,1),(9,5),(13,5),(12,3)],'Fang')
                    box('ink',14.2,11*s,11,4,3.5,9,'Eye frame')
        if n<2:
            plate('steel',10,4,[(0,18),(5,24),(0,31),(-5,24)],'Crown key')
            if n==0:
                plate('ink',12,1.7,[(0,21),(2.6,24),(0,28),(-2.6,24)],'Rank')
                for j in range(3):skew('steel',18.4,-3+j*3,3.7,1.04,5,1.3,0,'Mask slats')
        if n==0:
            for s in sides:
                beam('ink',(2,s*11,1),(-10,s*12,8),2.3,n=6)
                beam('steel',(-10,s*12,8),(-13,s*8,15),2.2,n=6)
    elif t==1:
        # A single long telemetry whip. Head top remains below old 199.4 cm.
        beam('ink',(-9,0,18),(-12,0,44),1.6,.9,6,'Range whip')
        hub('eye',(-12,0,44),1.9,4,6,Z,'Tip')
        if n==0:
            hub('steel',(-10,0,25),3,7,6,Z,'Whip socket')
            for s in sides:
                beam('steel',(-8,s*14,21),(-10,s*20,29),4,2.7,7,'Telemetry')
                screw((4,s*11,3),2.1)
                hub('eye',(7,s*12,12),1.9,6,7,X,'Spotter')
                beam('ink',(-10,s*9,5),(-16,s*4,17),2.2,n=6)
            for j in range(3):box('steel',-12,0,7+j*4,3,16,2,'Stack')
    else:
        # A hard silhouette across the helm keeps the red optic easy to pick out.
        face('ink',12,0,18,9,39,5,1,'Visor shroud')
        if n<2:
            face('paint',12,0,21,12,42,6,2,'Eyebrow')
            for s in sides:
                skew('steel',18,s*12,20,14,1.4,2,0,'Snap line')
                if n==0:
                    screw((12,20*s,21),1.6,(0,s,0))
                    box('ink',7,s*8,24,12,2,2,'Crown vent')
                    beam('ink',(2,s*13,0),(-8,s*18,5),3,n=7)
                    beam('steel',(-8,s*18,5),(-13,s*16,12),2.5,n=6)
    mount('torso')
    # A flexible overlapping collar under the sight's counter-rotation.
    if n<2:
        hub('carbon',(0,0,60),15,6,9,Z,'Collar')
        for s in sides:
            if t==1:
                bridge('ink',s,9,14,[(4,27),(16,19),(24,25),(21,38),(10,42)],'Cassette')
                for k in range(3):box('paint',17,14*s,26+k*5,4,13,2.2,'Cassette fin')
            elif t==2:
                box('paint',-23,s*22,79,16,24,6,'Stack cap')
                for j in range(2):
                    hub('eye',(-3,s*24,68+j*8),3.1,6,7,X,'Hot rivet')
            if n==0:
                # Layered tie bars and colored accents separate armor from the chassis.
                face('ink',10,18*s,7,9,12,13,3,'Lock')
                face('paint',15,18*s,7,4,8,10,2,'Lock insert')
                screw((17.3,18*s,7),2.15)
                beam('ink',(-22,15*s,19),(-22,23*s,46),4,n=8)
                beam('steel',(-18,s*17,11),(-23,s*15,23),2.2,n=6)
                hub('steel',(-22,15*s,23),5,5,7,Z,'Tube sleeve')
                beam('carbon',(-19,s*16,18),(-19,s*10,4),3.7,n=7)
                for k in range(3):screw((-28,12*s,34+k*7),1.7,(-1,0,0))
                if t==0:
                    bridge('steel',s,13,6,[(5,23),(19,21),(23,35),(11,36)],'Wing plate')
                    skew('ink',16,s*15,28,7,11,2,.37*s,'Bimetal')
                if t==1:
                    beam('steel',(-18,27*s,50),(-28,26*s,68),2.1,n=7)
                    for j in range(3):box('eye',17,12*s,29+j*5,3,7,1.5,'Status')
                if t==2:
                    for j in range(2):
                        rim('ink',(-3,s*24,68+j*8),4,1.2,4,8,label='Hot rivet cup')
                    box('ink',11,21*s,24,13,11,12,'Bumper')
                    screw((18,21*s,24),3.6)
        if n==0:
            for j in range(3):box('paint',18.3+j*.86,0,16+j*7,2.4,7.5,2.8,'Piston code')
            for j in range(4):box('ink',21.2,-5+j*3,7,2,1.4,5.6,'Belt grille')
            hub('steel',(0,0,61.5),13,4.5,12,Z,'Collar lip')
    mount('thigh')
    if n==0:
        for s in sides:
            hub('steel',(0,s*8,-4),5.1,5,8,Y,'Hip hub')
            screw((0,s*10,-4),3.3,(0,s,0))
            side('carbon',0,s*8,-24,16,4,14,3,'Lateral carrier')
            box('paint',-3,s*10,-23,5,2,9,'Retainer')
        side('ink',-10,0,-16,5,11,17,2,'Hamstring')
        for j in range(3):box('steel',-13,0,-11-j*4,2,9,2,'Return rib')
    mount('shin')
    if t==0:
        plate('paint',11,7,[(-9,-14),(0,-39),(9,-14),(0,4)],'Runner blade')
        if n<2:
            plate('ink',15,4,[(-9,-15),(0,-24),(9,-15),(0,0)],'Inlay')
            plate('steel',18,3,[(-7,-14),(0,-22),(7,-14),(0,0)],'Carbide tip')
            for s in sides:skew('paint',19,s*4,-19,10,2.4,2,.69*s,'Point')
            if n==0:
                beam('ink',(16,0,-19),(14,0,-36),2,.33,5,'Runner point')
                screw((19.9,0,-12),2.8)
                for s in sides:
                    beam('steel',(-10,s*7,-7),(-13,s*6,-24),2.1,n=6)
                    band('paint',s*8,5,[(-8,-21),(-18,-18),(-14,-12),(-6,-13)],'Hook')
    elif t==1:
        if n<2:
            box('eye',15.4,0,-1,2.1,10,2.25,'Knee signal')
            for j in range(3):box('carbon',12,0,-16-j*6,7,17,3,'Bellows')
            if n==0:
                for s in sides:
                    beam('steel',(-10,s*6,-11),(-8,s*5,-35),1.85,n=6)
                    beam('ink',(-10,s*6,-12),(-9,s*5,-22),3.2,n=7)
                    band('paint',s*9,3.5,[(-8,-8),(-20,-1),(-15,-22),(-6,-25)],'Brake vane')
                    screw((-11,11*s,-12),2.7,(0,s,0))
                face('ink',14,0,-2,6,14,7,2,'Knee shadow')
                box('eye',17,0,-1,2.4,11,2,'Knee light')
    else:
        crown('carbon',1,0,-21,27,30,27,6,'Ballast')
        if n==2:face('paint',11,0,-4,11,26,15,4,'Heavy shield')
        if n<2:
            face('paint',12,0,-4,8,29,17,5,'Heavy shield')
            face('ink',16,0,-4,4,22,9,3,'Sill')
            box('eye',18,0,-4,2,17,3,'Hazard lamp')
            for k in range(3):face('ink',14,0,-16-7*k,5,26,5,2,'Shock rib')
            if n==0:
                for s in sides:
                    beam('paint',(0,s*14,-11),(0,s*14,-34),2.8,n=6)
                    beam('steel',(-7,s*13,-12),(-7,s*13,-31),2.6,n=6)
                    screw((0,15*s,-4),3.5,(0,s,0))
    mount('foot')
    if n==0:
        for s in sides:
            if t==0:
                beam('steel',(20,5*s,-4),(30,6*s,-8),4.6,.9,6,'Climbing talon')
                beam('ink',(19,5*s,-3),(23,5*s,-5),5,3.8,6)
            if t==1:
                beam('steel',(-6,s*6,3),(-14,s*7,-6),2.9,n=6)
                side('paint',-11,s*8,-4,12,6,8,2,'Heel spur')
            if t==2:
                face('steel',7,s*13,-5,20,5,9,2,'Boot lug')
                for j in range(3):box('ink',j*6,s*15,-5,3,2,6,'Tread')
    mount('hand')
    if t==0:
        for j in range(3):
            y=5.8*(j-1)
            beam('steel',(10,y,-40),(15,1.05*y,-55),3.27,.84,5,'Claw')
            if n==0:
                hub('ink',(11,y,-42),3.3,5,7,Y,'Claw joint')
                hub('steel',(11,y,-42),2,6,6,Y,'Claw pin')
                beam('ivory',(14,y,-47),(15,y,-54),2.2,.7,5,'Edge')
        if n==0:
            for s in sides:
                side('ink',4,10*s,-17,12,4,19,3,'Tensor')
                for j in range(3):screw((4,12*s,-11-6*j),1.7,(0,s,0))
                side('steel',-3,s*8,-31,6,9,14,2,'Thumb spur')
    elif t==1:
        for s in sides:
            beam('steel',(0,9*s,-43),(0,9*s,-65),3.35,2.4,6,'Arc fork')
            if n<2:hub('eye',(0,s*9,-66),2.7,5,6,Z,'Charged tip')
            if n==0:
                beam('ink',(0,s*9,-45),(0,s*9,-56),4,n=7)
                hub('steel',(0,s*9,-60),3.75,3,6,Z,'Fork band')
                for j in range(3):screw((-5,s*13,-14-j*5),1.9,(0,s,0))
                beam('carbon',(-9,s*8,-12),(-12,s*9,-33),2.6,n=6)
        if n==0:
            for j in range(7):
                a=2*pi*j/7
                hub('steel',(7.7*cos(a),7.7*sin(a),-55),1.2,3.6,5,Z,'Ceramic lock')
    else:
        if n<2:
            for j in range(6):
                a=tau*j/6
                x,y=12*cos(a),12*sin(a)
                hub('ink',(x,y,-56),4.9,6,8 if n==0 else 5,Z,'Piston cup')
                hub('eye',(x,y,-59),2.8,3,7 if n==0 else 5,Z,'Impact tell')
                if n==0:hub('steel',(x,y,-57),3.55,4.6,7,Z,'Piston')
            if n==0:
                for j in range(4):
                    face('ink',20,-10.8+j*7.2,-41,3.8,5,10,2,'Finger wrap')
                    box('steel',22,-10.8+j*7.2,-42,2,4.5,3,'Contact ridge')
                for s in sides:box('steel',1,s*16,-49,24,4,5.6,'Band')
if __name__=='__main__':
    build();write()
