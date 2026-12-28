"""Skyline / Parallax. Original profile, hull, rigging and landscape casts.
Local axes +X inward, +Y to port side on screen, Z up. One local unit is 10 cm.
"""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'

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
def diagonal(f,pts):
    if len(f)==3:return [f]
    sides=[cross(pts[a],pts[b]) for a,b in zip(f,f[1:]+f[:1])]
    n=unit(tuple(map(sum,zip(*sides))))
    def quality(g):
        return min(dot(n,cross(sub(pts[g[i]],pts[g[0]]),sub(pts[g[i+1]],pts[g[0]]))) for i in range(1,len(g)-1))
    if quality(f)>.0001:return [f]
    opts=[f[i:]+f[:i]for i in range(len(f))]
    best=max(opts,key=quality)
    if quality(best)>.0001:return [best]
    for g in opts:
        if quality(g[:3])>.0001:
            h=g[:1]+g[2:]
            if len(h)==3 and quality(h)>.0001:return [g[:3],h]
            if len(h)>3:
                try:return [g[:3]]+diagonal(h,pts)
                except AssertionError:pass
    raise AssertionError((f,[pts[i]for i in f]))

def solid(label,mat,verts,faces):
    pts=[sub(rot(p,0,spin),offset) for p in verts]
    # Orient each closed primitive by signed volume. Caps and sides use matching edge winding.
    vol=sum(dot(pts[f[0]],cross(pts[f[i]],pts[f[i+1]])) for f in faces for i in range(1,len(f)-1))
    assert abs(vol)>1e-6,(label,mat,vol)
    faces=faces if vol>0 else [f[::-1] for f in faces]
    current.append((label,mat,pts,[g for f in faces for g in diagonal(f,pts)]))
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

def pipe(m,r,seq,n=6,label='Service line'):
    for a,b in zip(seq,seq[1:]):beam(m,a,b,r,n=n,label=label)
def angular(m,x,y,z,d,w,h,b,label):
    p=octo(y,z,w,h,b)
    loft(label,m,[[(x+dx,y+(u-y)*k,z+(v-z)*k) for u,v in p] for dx,k in
         [(-.5*d,.938),(-.24*d,1),(.31*d,1),(.5*d,.885)]])
def emblem(m,x,y,z,d,w,h,label):
    plate(m,x,d,[(y-w,z),(y,z+h),(y+w,z),(y,z-h)],label,.79)
CLIMATES=('Tidewing','Rookery','Lifeline','Bellgarden')
ROLES=('hull','port','starboard','cradle','flight')
def key(c,i):return 'skyline_'+CLIMATES[c].lower()+'_'+ROLES[i]
SWATCH=('ink','iron','mid','cream','trim','accent','glass','hot','lamp')
def palette(c):
    return dict(zip(SWATCH,[
      '101931 214456 2B858E FAE6B3 E79243 B84023 54DED8 FDC66A FFF0FF',
      '1E192A 44475B 32757C EFD4A4 BF693A EFB039 5CB7AB FC7731 FFF0FF',
      '101E34 22375B 407289 F4EDDB B3291B FA5626 44D4E7 F6B954 FFF0FF',
      '1A1130 342452 327F8A F1D7CA D19057 C24384 4CE4E5 FD86BB FFF0FF'][c].split()))
LAMP=((1.,.715,.284),(1.,.472,.117),(.34,.896,1.),(.28,.951,.845))
def fixture(xyz,r=1.):
    x,y,z=xyz
    for a,b,w,l in [('ink',-2,6,7),('trim',2,5.1,4),('lamp',4.4,3.9,2)]:
        hub(a,(x+b*r,y,z),w*r,l*r,8)
def shell(m,stations,label='Fuselage',x=0):
    # Individual longitudinal stations specify keel centre, beam, depth and corner radius.
    loft(label,m,[[(u,y,v) for u,v in octo(x,z,w,h,b)] for y,z,w,h,b in stations])
def blade(m,x,thick,y,z,angle,points,label='Wing'):
    p=[(y+cos(angle)*u-sin(angle)*v,z+sin(angle)*u+cos(angle)*v)for u,v in points]
    plate(m,x,thick,p,label)
def vents(m,x,y,z,count,dy,span=4.5,h=8,rise=0,title='Stateroom'):
    for i in range(count):
        j=i-(count-1)*.5
        box(m,x,y+j*dy,z+j*rise,3.05,span,h,title)
def mast(y,z,h,x=0):
    beam('iron',(x,y,z),(x,y,z+h),2.5,1.23,6,'Antenna')
    hub('hot',(x,y,z+h-3),2.96,5.18,6,Z,'Light post')
    hub('lamp',(x,y,z+h+1),2.24,3.61,6,Z,'Masthead')
def swept(x,y,z,w,h,dy,tail):
    plate('iron',x,6,[(y,z),(y+dy,z+h),(y+dy+tail,z+h),(y+w,z)],'Fin')
    plate('accent',x,7,[(y+dy*.48,z+h*.48),(y+dy+tail*.16,z+h+1),(y+dy+tail+1,z+h+1),(y+(w+dy+tail)*.5,z+h*.48)],'Painted tip')
def flight(c):
    # Paired courier craft form a stable chevron in a nearer layer.
    for j,(x,y,z) in enumerate([(12,-44,14),(-30,32,-9)]):
        p=len(current)
        shell('accent' if c==2 else 'cream',[(-33,3,6,7,2),(-16,2,15,14,3),(14,1,15,12,3),(29,6,7,6,1)],'Escort')
        if c==3:
            hub('trim',(0,0,4),15,9,8,Z)
            hub('lamp',(0,0,-4),9,6,8,Z)
            hub('ink',(0,0,11),11,5,8,Z)
            hub('hot',(0,0,15),6,6,8,Z)
            beam('hot',(0,0,-3),(0,0,-22),2,1,5,'Tassel')
            for s in sides:
                plate('accent',0,7,[(9*s,2),(32*s,14),(36*s,12),(19*s,-3)],'Fluke')
        else:
            shell('ink',[(-27,-1,8,5,1),(-15,-5,17,9,3),(19,-4,12,11,3)],'Pod')
            box('glass',0,-9,9,10,18,5)
            box('lamp',8.5,3,-3,2.3,22,3.7)
            swept(0,9,3,14,21,14,5)
            for s in sides:
                beam('ink',(0,1,0),(23*s,12,-4),3.6,n=5,label='Wing')
                beam('hot',(23*s,3,-4),(23*s,20,-4),4.3,n=6,label='Thrust')
            if c==0:
                plate('mid',0,4,[(-13,7),(-8,32),(17,40),(4,7)],'Lug')
                plate('cream',0,5,[(-8,32),(16,39),(10,29)],'Flash')
        sc=(1. if j==0 else .73)
        current[p:]=posed(current[p:],(x,y,z),(0,6,-6 if j==0 else 8),(sc,sc,sc))
def rescue():
    part(key(2,0))
    # Search-and-rescue lift bridge built around two independent duct bearings.
    # The centre hoist drops between the twin boat keels.
    shell('iron',[(-193,13,18,15,3),(-110,15,52,30,7),(0,9,56,38,10),(110,15,52,30,7),(193,13,18,15,3)],'Cross spar')
    shell('accent',[(-121,20,34,14,4),(-63,23,56,25,8),(63,23,56,25,8),(121,20,34,14,4)],'Lift deck')
    stack('ink',[(-47,2,0,40,56,9),(-23,7,0,91,114,14),(12,13,0,97,124,26),(46,0,0,58,73,13)],'Pilot house')
    stack('accent',[(-36,31,0,47,59,7),(-18,43,0,56,94,12),(15,41,0,53,102,13),(32,25,0,46,96,9)],'Pressure cabin')
    stack('cream',[(13,41,0,57,102,13),(25,34,0,48,108,9),(48,11,0,51,67,9)],'Canopy')
    bridgepane=[(-32,16),(32,16),(23,29),(-23,29)]
    plate('ink',63,12,bridgepane,'Upper cockpit')
    for s in sides:
        bridge('glass',s,68.93,2.46,[(3,18),(29,18),(21,27),(3,27)],'Search glass')
        bridge('cream',s,70.19,3.21,[(0,2),(21,10),(21,4),(0,-5)],'V navigation mark')
        bridge('hot',s,70.25,2.8,[(0,-8),(20,0),(19,-7),(0,-15)],'V navigation mark')
        fixture((62,33*s,-11),1.03)
        # Red and white twin rescue floats under the rotor yokes.
        shell('trim',[(s*y,z,w,h,b)for y,z,w,h,b in [(65,-18,24,19,4),(109,-27,55,30,9),(214,-24,54,36,11),(305,-4,22,11,4)]],'Pendant hull',-2)
        shell('accent',[(s*y,z,w,h,b)for y,z,w,h,b in [(74,-14,23,16,4),(128,-20,62,29,8),(215,-16,58,29,11),(304,-1,22,11,4)]],'Pontoon')
        p=[(91*s,-19),(231*s,-18),(279*s,-7),(220*s,-11),(100*s,-14)]
        plate('cream',25,5,p,'Rescue line')
        for j in range(3):
            skew('ink',31.53,s*(125+13*j),-23,8,17,3.35,.38*s,'Side cowl')
        vents('lamp',30,196*s,-15,5,9,5,4)
        beam('iron',(-14,s*101,-9),(-15,s*116,25),6,n=7)
        beam('iron',(-14,s*232,-11),(-16,s*187,33),6,n=7)
        beam('cream',(-9,s*119,24),(-9,s*170,-7),5,n=7)
        swept(0,236*s,-7,32*s,67,39*s,18*s)
        plate('cream',0,8,[(265*s,24),(279*s,44),(294*s,44),(285*s,24)],'Safety sash')
        box('ink',0,264*s,-1,35,26,11)
        box('lamp',18,264*s,0,4,20,5)
        beam('iron',(4,237*s,1),(11,300*s,42),4.11,2.14,6,'Spar')
        fixture((11,300*s,42),.76)
        ctr=(54,s*174,36)
        beam('ink',(17,s*174,19),ctr,10,12,8,'Drivetrain')
        hub('trim',(49,s*174,36),24,30,12,X,'Powerplant')
        hub('iron',(65,s*174,36),12,22,12,X,'Axle')
        rim('ink',ctr,63,12,28,22,label='Rescue duct')
        rim('accent',(69,s*174,36),63,9.3,4.6,24,label='Edge')
        rim('cream',(72.6,s*174,36),56,3,3.5,24,label='Clearance stripe')
        for j in range(6):
            a=(j+.5)*tau/6
            blade('iron',39,7,s*174,36,a,[(12,-6),(51,-4),(55,6),(19,3)],'Spoke')
            rim('cream',(71,s*174,36),63.68,6.42,5,3,arc=(a-.16,a+.16),label='Checker')
        for j in range(2):
            beam('ink',(-7,66*s,9+j*6),(6,165*s,38+j*6),6,n=7,label='Pylon')
        # Physical outer shoulder links hold the ducts.
        beam('accent',(9,118*s,15),(45,116*s,22),7,n=6,label='Tie')
        beam('accent',(1,233*s,6),(44,226*s,4),6.6,n=6,label='Tie')
        beam('hot',(9,107*s,13),(17,79*s,-19),2.5,n=5,label='Coupler')
        # Guide cables go deep inside the receiver at either end of travel.
        beam('iron',(20,s*18,-35),(20,s*18,-92),1.22,n=5,label='Elevator rail')
    box('cream',-11,0,48,35,59,9)
    mast(-15,48,28,-10);mast(15,48,15,-9)
    fixture((15,0,48),1.13)
    for s in sides:
        beam('cream',(1,s*53,17),(-5,s*110,52),8,5,7,'Aerial')
        plate('accent',-4,6,[(66*s,22),(111*s,45),(107*s,52),(76*s,49)],'Rescue flag')
    for i in (1,2):
        part(key(2,i))
        for j in range(7):
            a=tau*j/7
            blade('iron',0,7,0,0,a,[(6,-3),(47,-1),(49,11),(24,9),(7,4)],'Fan')
            blade('cream',4,2,0,0,a,[(33,0),(47,1),(48,9),(34,8)],'Fan edge')
        hub('ink',(4,0,0),19,16,14)
        hub('hot',(13,0,0),14,7,12)
        hub('lamp',(17,0,0),8,5,10)
        hub('ink',(20,0,0),4.2,2,8)
    part(key(2,3))
    stack('ink',[(-14,0,0,19,44,6),(-4,0,0,36,65,8),(10,0,0,35,62,9),(17,0,0,19,42,5)],'Rescue cabin')
    box('cream',17,0,0,4.19,52,17)
    box('iron',19,0,2,3.2,48,10)
    vents('lamp',21,0,2,5,9,5,5)
    for s in sides:
        hub('accent',(0,s*18,3.5),6.5,36,7,Z,'Runner')
        box('hot',0,s*26,1,29,8,15)
        beam('iron',(2,s*15,-8),(2,s*15,-18),2.8,n=6)
    box('accent',2,0,-19,13,47,5)
    part(key(2,4));flight(2)

def curvet(x,level,width,height,m,inset=True):
    # A taut ruled surface between battens, with a bowed belly.
    rows=[]
    w=width;h=height
    for j in range(7):
        t=j/6;a=sin(pi*t)
        y=-.82*w*(1-t)+.49*w*t-.13*w*a
        b=.14*w*(1-t)+.61*w*t+.31*w*a
        v=[]
        for f in (0.,.27,.56,.82,1.):
            v.append((x+(sin(f*pi)*.18+.46)*a*w,y+(b-y)*f,level+h*t-h*.091*f*(1-t)))
        rows.append(v)
    for j in range(6):
        for i in range(4):
            p=rows[j][i:i+2]+rows[j+1][i:i+2][::-1]
            col=m
            if j==1:col='accent'
            elif i==3 and j<4:col='trim'
            elif j==4 and i==1:col='hot'
            # Two sealed triangular prism panels with matching edges accommodate twist.
            for tri in (p[:3],[p[0],p[2],p[3]]):
                loft('Spinnaker',col,[tri,[add(q,(-2,0,0))for q in tri]])
    pipe('iron',2.6,[v[0] for v in rows],5,'Luff')
    pipe('iron',2.3,[v[-1] for v in rows],5,'Leech')
    for j in [0,2,4,6]:
        pipe('trim',1.65,rows[j],5,'Batten')
    if inset:
        for j in range(4):
            for k in [0,1]:
                p=rows[1+j]
                beam('lamp',p[k],p[k+1],1.12,n=5,label='Strip')
def tidal():
    part(key(0,0))
    # A crescent, ocean-going cutter. Ornamental gilded beak, draped cable,
    # curved companion hull and an open deck bridge around a slow paddle.
    stations=[(-325,28,6,9,2),(-243,-5,39,34,9),(-146,-29,88,66,14),(23,-36,108,64,17),
              (151,-31,87,47,13),(238,-18,70,42,11),(270,-3,48,38,8)]
    shell('iron',stations,'Deep keel')
    shell('mid',[(y,z+9,w+4,h*.76,b*.71)for y,z,w,h,b in stations],'Clinker')
    shell('trim',[(y,z+h*.41,w+6,7,1.8)for y,z,w,h,b in stations],'Gilt gunwale')
    for i in range(len(stations)-1):
        y,z,w,h,b=stations[i];yy,zz,ww,hh,bb=stations[i+1]
        for s in sides:
            beam('cream',(.49*w*s,y,z+2),(.49*ww*s,yy,zz+2),3.7,n=6,label='Boot stripe')
            beam('iron',(.34*w*s,y,z-.37*h),(.34*ww*s,yy,zz-.37*hh),4.9,n=5,label='Boot stripe')
        for k in range(1,6):
            d=k/6
            box('lamp',((1-d)*w+d*ww)*.5+1,(1-d)*y+d*yy,(1-d)*z+d*zz+10,6.3,6.9,4)
    for s in sides:
        shell('ink',[(-234,-25,7,8,2),(-144,-58,19,21,6),(8,-66,24,29,6),(148,-49,17,17,4),(210,-24,9,11,3)],'Catamaran float',x=s*49)
        for i,y in enumerate([-172,-106,80,174]):
            beam('iron',(34*s,y,-29),(48*s,y,-56),5.9,n=7)
        for y in [-157,145]:
            box('accent',46*s,y,-53,23,52,11)
            box('lamp',57*s,y,-52,2.7,37,4)
    stack('cream',[(-15,0,194,41,74,10),(9,0,196,62,89,12),(34,0,192,46,67,10),(41,0,192,32,44,9)],'Pilot station')
    box('ink',27,194,17,8,67,17)
    vents('glass',31.4,194,17,6,10,7,11)
    box('trim',0,193,37,56,75,7)
    mast(204,39,44,0)
    plate('accent',0,4,[(203,81),(252,91),(244,76),(203,69)],'Thread pennant')
    plate('trim',0,3,[(248,85),(316,88),(301,82),(242,79)],'Cruise pennant')
    for j in range(4):box('glass',27,171+j*14,-1,8,8,6)
    # Rising forecastle fins and a pendant lantern hung under the curved bow.
    plate('mid',0,13,[(-320,24),(-367,64),(-308,47),(-240,-11)],'Wave cutter')
    plate('hot',0,15,[(-362,63),(-332,61),(-282,22),(-307,39)],'Polished beak')
    hub('ink',(0,-301,27),13,30,10)
    fixture((14,-301,27),1.94)
    pipe('trim',1.64,[(0,-308,24),(0,-304,-10),(0,-257,-47),(0,-228,-47),(0,-209,-30)],6,'Chain')
    beam('trim',(0,-273,-30),(0,-273,-56),2.1,n=5)
    hub('lamp',(0,-273,-62),7,14,6,Z)
    hub('iron',(0,-273,-53),9,5,6,Z)
    # Two separate sail yokes and the forward whisker rig.
    for x,y,z in [(8,-76,1),(10,102,-4)]:
        hub('trim',(x,y,z-4),15,24,10,Z,'Mast collar')
        beam('iron',(x-25,y,z-6),(x-25,y,z+84),4.8,2.6,n=7)
    for x in [-10,10]:
        beam('cream',(x,-234,4),(x,-203,41),4,2,5,'Crest')
    plate('mid',0,4,[(-250,19),(-148,71),(-174,24),(-204,17)],'Stay')
    plate('trim',0,5,[(-249,21),(-153,70),(-156,59),(-229,22)],'Stay edge')
    for k in range(3):
        p=-230+k*11
        beam('iron',(4,p,1),(4,p+6,24),2.6,n=6)
    hub('ink',(51,6,-25),31,45,14,X)
    hub('trim',(67,6,-25),23,29,12,X)
    for sign in sides:
        beam('iron',(52,6+54*sign,-41),(81,6,-25),6,n=7)
    for i in (1,2):
        part(key(0,i))
        w,h=((141,130)if i==1 else(103,99))
        curvet(1,43,w,h,'cream' if i==1 else 'mid',False)
        beam('ink',(0,0,-3),(1,w*.5,43+h),3.16,1.76,6,'Yard')
        beam('trim',(0,0,2),(1,-.82*w,43),4,n=6,label='Foot')
        hub('iron',(0,0,0),9.9,17.1,8)
        plate('trim',0,3,[(w*.49,43+h),(w*.59,51+h),(w*.99,53+h),(w*.76,43+h)],'Pennant')
    part(key(0,3))
    rim('trim',(0,0,0),58,7,9,24)
    rim('mid',(0,0,0),49,4,10,24)
    hub('ink',(0,0,0),19,14,14)
    hub('lamp',(7,0,0),12,11,12)
    for i in range(9):
        a=tau*i/9
        blade('cream',0,9,0,0,a,[(12,-3),(54,-7),(56,5),(19,5)],'Spoke')
        blade('accent',0,17,0,0,a,[(55,-9),(66,-7),(65,11),(54,8)],'Paddle')
    part(key(0,4));flight(0)

def furnace():
    part(key(1,0))
    # The forge hangs between its twin turbo mills. A lit ladle shuttles
    # below the hearth. A fork of antique wear plates surrounds each float.
    box('ink',-15,0,-4,75,410,51,'Foundry beam')
    box('mid',15,0,0,31,431,62,'Oxidized shell')
    box('trim',23,0,18,32,427,8,'Copper beam')
    box('iron',18,0,-26,57,440,19)
    box('ink',42,0,-18,13,404,12)
    for s in sides:
        stack('iron',[(-84,-4,s*211,41,55,10),(-42,-4,s*216,81,89,15),(-10,-9,s*214,79,101,13),(37,-11,s*221,62,71,17)],'Hangar knuckle')
        stack('mid',[(-69,5,s*217,60,65,15),(-36,4,s*223,89,89,19),(6,0,s*223,83,87,13)],'Forged shoulder')
        for j in range(2):
            y=s*(184+j*56)
            x=13-j*19
            beam('ink',(x,y,-17),(x+3,y+19*s,-111+j*27),20,11,8,'Lift jack')
            hub('trim',(x,y+14*s,-65+j*11),19,32,8,Z,'Clutch')
            hub('hot',(x,y+16*s,-83+j*18),16,7,8,Z,'Heat')
            hub('iron',(x+3,y+19*s,-105+j*26),19,25,8,Z,'Bell')
            hub('lamp',(x+3,y+19*s,-117+j*26),15,5,8,Z,'Lift')
        box('ink',46,s*222,-20,13,63,26)
        vents('accent',53,s*222,-20,5,10,6,21)
        box('lamp',49,s*214,-44,6,33,4)
        for j in range(4):
            skew('ink',43,s*(190+11*j),2,7,14,12,.46*s,'Industrial chevron')
        # Oxidized outboard pressure vessels.
        for j in range(3):
            y=s*(237+j*31)
            h=107-j*23
            x=-21+j*4
            beam('iron',(x,y,-15),(x,y,h),17,12,8,'Stack')
            hub('mid',(x,y,h*.54),17,19,8,Z,'Casing')
            hub('trim',(x,y,h-14),15,18,8,Z,'Collar')
            hub('ink',(x,y,h),16,12,8,Z,'Stack cap')
            hub('lamp',(x,y,h-7),17,4,8,Z,'Inspection ring')
        beam('ink',(0,222*s,-36),(-8,297*s,1),13,n=6,label='Smoke trunk')
        beam('trim',(0,221*s,19),(-8,290*s,29),4,n=6,label='Safety')
        box('mid',-1,262*s,22,48,101,11)
        mast(234*s,88,48,-20)
        for j in range(3):
            box('cream',29,(-j*31+174)*s,-7,13,17,16)
            box('iron',35,(-j*31+173)*s,-7,8,12,11)
        if s==-1:
            # The wheel sits forward of the shoulder. The axle runs from
            # the iron yoke through the forward hub, never the lifting cages.
            y=-141
            beam('iron',(-28,y,-17),(-28,y,65),20,12,n=8,label='Monopole')
            hub('ink',(0,y,65),27,81,12)
            hub('trim',(48,y,65),16,62,12)
            rim('iron',(12,y,65),97,11,20,24,label='Governor rim')
            rim('trim',(23,y,65),96,5,5,24)
            for j in range(3):
                a=j*tau/3+pi/2
                blade('iron',-6,11,y,65,a,[(16,-6),(87,-7),(90,11),(11,7)],'Truss')
        else:
            for x in (-9,22):
                for a in sides:
                    beam('iron',(x,137+a*41,4),(x,137+a*14,139),7.,4.3,6,'Crane tower')
            for i in range(4):
                w=31-i*4.62;z=38+i*22
                beam('trim',(23,137-w,z),(23,137+w-5,z+21),3.21,n=6,label='Lattice')
                beam('trim',(23,137+w,z),(23,137-w+5,z+21),3.21,n=6,label='Lattice')
                box('mid',8,137,z,43,2*w+9,6)
            hub('ink',(6,137,131),31,15,10,Z)
            hub('accent',(6,137,139),24,9,10,Z)
            box('iron',-14,59,76,24,21,128)
            box('trim',-13,119,108,18,164,13)
        # Tall reactor staves embrace the open-fire crucible.
        beam('iron',(0,s*16,25),(0,s*51,132),14,9,7,'Stave')
        beam('trim',(14,s*16,25),(14,s*51,132),4,n=6)
        hub('iron',(0,s*51,129),14,15,7,Z)
        hub('accent',(0,s*51,136),12,7,7,Z)
        fixture((24,s*35,61),1.3)
        box('mid',44,108*s,-11,11,107,29)
        vents('glass',51,108*s,-12,8,12,8,7)
        # Embossed wing brackets under the kiln.
        beam('iron',(15,s*231,-34),(34,s*141,-74),8,n=6)
        hub('trim',(31,179*s,-37),15,18,10)
    # Central silhouette is an open throat with suspended hot ingot.
    stack('ink',[(11,0,0,81,86,15),(46,0,0,64,48,11),(71,0,0,49,43,10),(95,0,0,44,68,12)],'Refractory')
    hub('hot',(2,0,70),27,62,8,Z)
    hub('lamp',(2,0,87),19,73,8,Z)
    for j in range(3):
        hub('ink',(5,0,55+j*21),31+j*3,11,8,Z,'Hearth band')
    plate('ink',47,19,[(-55,-21),(-41,31),(0,55),(41,31),(55,-21),(0,-47)],'Keystone')
    hub('trim',(57,0,4),40,14,8)
    hub('ink',(64,0,4),32,11,8)
    for j in range(3):
        plate('hot' if j!=1 else 'lamp',71,7,[(i+j*14-14,v)for i,v in [(-5,-6),(-5,15),(0,23),(5,15),(5,-6),(0,-13)]],'Iron tongues')
    for z in (-47,-62):
        box('ink',37,0,z,16,340,11)
        box('accent',47,0,z,5,333,5)
    for i in range(4):box('iron',31,(-1.5+i)*82,-38,11,13,42)
    part(key(1,1))
    hub('ink',(0,0,0),24,20,14)
    hub('mid',(11,0,0),18,14,12)
    hub('lamp',(19,0,0),9,6,10)
    rim('trim',(0,0,0),89,8,18,28,label='Wheel track')
    for k in range(8):
        a=tau*k/8
        blade('iron',0,12,0,0,a,[(13,-5),(77,-6),(80,6),(11,7)],'Torque core')
        blade('mid',6,8,0,0,a,[(55,-17),(94,-19),(96,14),(53,12)],'Ore cage')
        blade('accent',11,6,0,0,a,[(80,-16),(93,-18),(93,12),(82,11)],'High-visibility strip')
        blade('ink',11,4,0,0,a,[(64,-13),(78,-14),(78,9),(66,8)],'Recess')
        blade('lamp',14,4,0,0,a,[(67,-9),(72,-9),(73,7),(68,7)],'Window')
    part(key(1,2))
    hub('iron',(0,0,7),23,21,10,Z,'Swivel')
    box('mid',0,72,16,31,295,11)
    box('iron',1,78,28,19,291,7)
    for j in range(11):
        y=-61+j*25
        beam('trim',(10,y,16),(10,y+18,28),3.28,n=5,label='Bridge')
        box('accent',16,y,17,3,9,8)
    for a in sides:
        beam('iron',(0,35*a,24),(0,0,65),4.6,n=5,label='King post')
        pipe('ink',2.39,[(0,193,27),(0,0,63),(0,-66,25)],5,'Rig')
        beam('iron',(0,209+a*8,19),(0,209+a*7,-85),1.71,n=5,label='Hoist')
    box('iron',0,-52,15,36,42,27)
    box('accent',18,-52,16,4,38,17)
    vents('ink',20,-52,17,3,9,5,14)
    hub('hot',(0,211,19),13,36,10,X)
    hub('ink',(21,211,19),9,10,9,X)
    stack('iron',[(-94,0,209,18,31,6),(-75,0,209,28,41,9),(-68,0,209,23,33,6)],'Steel bucket')
    box('hot',13,209,-78,6,31,13)
    vents('lamp',16,209,-78,3,9,5,9)
    part(key(1,3))
    box('iron',-19,0,17,45,47,18,'Shuttle rail')
    stack('ink',[(-45,0,0,24,32,6),(-16,0,0,38,57,8),(12,0,0,20,32,5)],'Ladle')
    box('mid',19,0,-16,8,48,19)
    box('accent',24,0,-15,7,44,10)
    vents('lamp',28,0,-16,4,10,6,6)
    for s in sides:
        hub('trim',(7,17*s,9),10,26,9)
        hub('iron',(22,17*s,9),6,11,8)
    part(key(1,4));flight(1)

def roof(x,z,w,h):
    # Flared ridge ends and scalloped eaves around an open gallery.
    loft('Upturned roof','ink',[[ (x+u,y,z+e) for u,y in octo(0,0,.79*d,d,d*.12)]
          for d,e in [(w*1.72,0),(w*2,h*.34),(w*1.16,h*.68),(w*.58,h)]])
    loft('Copper roof','accent',[[ (x+u,y,z+e) for u,y in octo(0,0,.79*d,d,d*.12)]
          for d,e in [(w*1.91,h*.24),(w*2.04,h*.38),(w*2.04,h*.48),(w*1.18,h*.72)]])
    for s in sides:
        plate('trim',x,17,[(.65*w*s,z+h*.41),(.98*w*s,z+h*.53),(1.24*w*s,z+h*1.04),
                             (1.15*w*s,z+h*.34),(.72*w*s,z+.07*h)],'Finial')
        hub('lamp',(x,w*s,z-6),4.11,13,6,Z,'Lamp')
    box('lamp',x+w*.79,0,z+h*.34,w*.029,w*1.43,h*.128,'Lantern edging')
def cloud(p,w,h,m):
    x,y,z=p
    loft('Sakura canopy',m,[[(x+.74*k*cos(tau*i/9),y+k*sin(tau*i/9),z+u)for i in range(9)]
        for k,u in [(w*.53,-h*.44),(w,0),(w*.84,.32*h),(w*.38,.73*h)]])
def tree(x,y,z,size,side):
    def P(u,v,w):return (x+size*u,y+side*size*v,z+size*w)
    branches=[[(0,0,0,6),(1,9,29,4),(0,-2,48,3),(1,-14,66,1.9)],
              [(1,7,25,4),(7,25,31,3),(8,34,53,1.9)],[(0,0,41,4),(-7,-26,47,2),(-8,-32,62,1.5)],
              [(1,2,43,3),(5,17,53,2),(1,25,74,1.4)]]
    for path in branches:
        for p,q in zip(path,path[1:]):
            beam('trim',P(*p[:3]),P(*q[:3]),p[3]*size,q[3]*size,6,'Branch')
    for a,b,d,r,m in [(4,35,49,25,'accent'),(-2,6,77,22,'hot'),(-7,-33,63,23,'accent'),(5,-8,63,33,'accent'),
                       (3,23,69,26,'hot'),(4,-36,68,15,'hot'),(12,29,55,17,'hot'),(11,-5,72,18,'hot')]:
        cloud(P(a,b,d),r*size,r*.68*size,m)
def pavilion():
    part(key(3,0))
    # Bellgarden. An inverted bronze bell under a ceremonial gate, capped by
    # a hanging crown. Each island beyond the gate carries one vivid grove.
    stack('ink',[(-136,0,0,19,17,4),(-88,0,0,48,53,9),(-51,0,0,103,137,15),(-20,0,0,122,177,18)],'Foundation')
    for z,r,m in [(-116,17,'trim'),(-99,25,'glass'),(-76,41,'mid'),(-49,74,'trim'),(-29,94,'mid'),(-18,96,'ink')]:
        hub(m,(0,0,z),r,9,12,Z)
    hub('lamp',(0,0,-36),83,8,12,Z)
    hub('lamp',(0,0,-128),12,13,10,Z)
    beam('trim',(0,0,-126),(0,0,-155),6.14,1,6,'Bell clapper')
    shell('mid',[(-152,1,17,9,2),(-90,-10,78,21,6),(0,-14,171,31,12),(90,-10,78,21,6),(152,1,17,9,2)],'Island arc')
    for s in sides:
        for j in range(4):
            y=(66+j*16)*s
            box('iron',1,y,-32+5*j,26,15,58-10*j,'Root')
            box('lamp',7,y,-60+10*j,13,10,6)
        pipe('trim',2.62,[(14,37*s,-70),(18,61*s,-65),(17,101*s,-21),(24,101*s,4)],5,'Garland')
        for j in range(2):
            beam('lamp',(26,(33+j*12)*s,-52),(21,(30+j*8)*s,-117+j*17),1.72,1.11,5,'Wisp')
            hub('glass',(21,(30+j*8)*s,-119+j*17),3.71,8.17,5,Z)
        for x in (-31,31):
            hub('iron',(x,55*s,28),10,73,7,Z,'Arcade')
            hub('trim',(x,55*s,44),14,10,7,Z,'Capital')
            hub('lamp',(x,55*s,29),6,26,7,Z,'Illuminated post')
        tree(0,107*s,1,.72,s)
        plate('trim',71,9,[(15*s,-13),(48*s,-16),(90*s,21),(93*s,7),(69*s,-21)],'Gilt petal')
        plate('accent',76,7,[(24*s,-18),(42*s,-13),(74*s,6),(64*s,-10),(51*s,-19)],'Edge')
    hub('iron',(0,0,42),30,54,8,Z)
    roof(0,45,89,26)
    hub('trim',(0,0,73),23,12,8,Z)
    hub('ink',(0,0,78),19,13,8,Z)
    rim('trim',(43,0,22),32,7,6,20,label='Bell gate')
    rim('lamp',(47,0,22),24,3,4,20,label='Gate light')
    hub('ink',(43,0,22),12,26,10,X,'Gate spindle')
    plate('hot',56,16,[(-9,22),(0,41),(9,22),(0,3)],'Spirit')
    for i in (1,2):
        part(key(3,i))
        stack('iron',[(-47,0,0,16,16,4),(-31,0,0,37,45,5),(-8,0,0,59,76,6),(0,0,0,70,82,9)],'Gravity root')
        for z,r,m in [(-32,26,'trim'),(-20,31,'mid'),(-13,36,'lamp'),(-1,45,'trim')]:
            hub(m,(0,0,z),r,6,8,Z)
        hub('mid',(0,0,2),41,11,10,Z)
        beam('trim',(0,0,-44),(0,0,-65),4.68,1.27,6,'Aerial')
        hub('lamp',(0,0,-52),5,8,8,Z)
        tree(0,0,4,1.06 if i==1 else .87,1 if i==1 else -1)
        for j in range(3):
            hub('iron',((j-1)*14,-23,-28),4.37,27+8*j,6,Z,'Root')
    part(key(3,3))
    hub('trim',(0,0,13),13,37,10,Z)
    hub('ink',(0,0,45),9,49,8,Z)
    cloud((0,0,40),22,43,'hot')
    hub('lamp',(0,0,37),23,8,9,Z)
    hub('trim',(0,0,79),5,24,7,Z)
    for i in range(6):
        p=len(current)
        plate('trim',0,8,[(4,4),(41,12),(81,56),(61,17),(23,0)],'Tine')
        plate('accent',0,9,[(22,8),(44,19),(82,53),(68,19),(45,6)],'Tine vane')
        beam('lamp',(0,65,38),(0,81,57),3.57,2.66,6,'Dusk tip')
        current[p:]=posed(current[p:],A,(0,i*60,0))
    part(key(3,4));flight(3)

def build():
    models.clear()
    for fn in (tidal,furnace,rescue,pavilion):fn()
def write():
    OUT.mkdir(exist_ok=True,parents=True)
    inc=['// Exact part identities generated by Art/ParallaxFleet.py.', 'namespace SkylineFleet {',
        'struct FEntry { const TCHAR* Name; int32 Triangles; };',
        'inline constexpr FEntry List[4][5]={']
    for c in range(4):
        inc.append('  {')
        faces=[]
        for i in range(5):
            name=key(c,i);lines=[]
            colors=palette(c)
            for m,a,b,d in tris(models[name]):
                color=' '.join(map(str,bytes.fromhex(colors[m])))
                text=' '.join('0' if abs(q)<.0005 else f'{q:.3f}'.rstrip('0').rstrip('.') for q in a+b+d)
                lines.append(f'{color} {text}\n')
                assert max(map(abs,a+b+d))<=1024
            payload=''.join(lines).encode('ascii')
            assert len(lines)<=9300 and len(payload)<1024*1024
            (OUT/(name+'.tri')).write_bytes(payload)
            inc.append('    {TEXT("'+name+'"),'+str(len(lines))+'},')
            faces.append(len(lines))
        inc.append('  },')
        print(CLIMATES[c],faces,sum(faces))
    inc+=['};','inline bool Match(const FString& Name)','{',
           '    for(const auto& Climate:List)for(const auto& Part:Climate)',
           '        if(Name.Equals(Part.Name,ESearchCase::CaseSensitive))return true;',
           '    return false;','}','}']
    (HERE.parent/'Source/Flux/SkylineFleet.h').write_bytes(('#pragma once\n#include "CoreMinimal.h"\n'+'\n'.join(inc)+'\n').encode())
if __name__=='__main__':build();write()
