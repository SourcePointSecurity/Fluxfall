"""Afterstorm exhaust machinery. Wall plane X=0, Y lateral, Z vertical, cm.
The rotor is stored about its own local axis and turns behind a fixed safety grille.
Primitive builders are shared with our miniature Tally workshop.
"""
from math import pi,tau,sin,cos,sqrt,radians
import sys,math
from pathlib import Path
sys.dont_write_bytecode=True
ART=Path(__file__).resolve().parent
OUT=ART.parent/'Content'/'Models'
SRC=ART.parent/'Source'/'Flux'
low=False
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
    global current,offset,spin,basis
    current=models[name]=[]
    offset=pivot;spin=0;basis=0
def solid(label,mat,verts,faces):
    pts=[sub(rot(rot(p,0,spin),2,basis),offset) for p in verts]
    # Orient each closed primitive by signed volume. Caps and sides use matching edge winding.
    vol=sum(dot(pts[f[0]],cross(pts[f[i]],pts[f[i+1]])) for f in faces for i in range(1,len(f)-1))
    assert abs(vol)>1e-6,(label,mat,vol)
    # Pick a consistent fan for cast outlines including shallow notches.
    def fan(f):
        if len(f)<=4:return f
        for a in range(len(f)):
            g=f[a:]+f[:a]
            n=[cross(sub(pts[g[k]],pts[g[0]]),sub(pts[g[k+1]],pts[g[0]]))for k in range(1,len(g)-1)]
            if min(dot(b,n[0])for b in n)>0:return g
        raise ValueError((label,f))
    current.append((label,mat,pts,[fan(f if vol>0 else f[::-1])for f in faces]))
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
        return add(p,q if axis==0 else (q[1],q[0],q[2]) if axis==1 else (q[1],q[2],q[0]))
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
def octo(u,v,w,h,r):
    a=w*.5;b=h*.5
    assert 0<r<min(a,b)
    return [(u+x,v+y) for x,y in [(-a+r,-b),(a-r,-b),(a,-b+r),(a,b-r),(a-r,b),(-a+r,b),(-a,b-r),(-a,-b+r)]]

families=('smelter','dynamo','brine')
# Exposed pigment edges, deep cavities and a cool metal rim pick up the local
# light. Only the narrow milk glass and the filament use the emitter mask.
void='111b25'; rubber='1c2933'; black='2c3842'; grey='405568'; steel='728695'
tin='9faeaf'; nickel='c7cac1'; bone='e2dac1'; iron='4b3430'; brass='b47a43'; foil='eabf74'
lacquers=(
 ('92352a','db5a2b','f99c43','714033','36586a','ffc439','ffedd7'),
 ('165064','267c86','50b1ac','274353','eaa52f','ffb847','fff8b5'),
 ('243b67','3f6392','8cb3d3','3b5164','cd6540','fffafe','ffe9ae'))
def style(i):
    global shade,enamel,edge,recess,accent,bulb,glass
    shade,enamel,edge,recess,accent,bulb,glass=lacquers[i]
def swatch(c,i):
    if c=='fffafe':return '74e5ff'
    if c=='ffe9ae':return 'd7f8ff'
    if c=='ffb847':return '8ff7c1'
    return c
def paint(m):return tuple(bytes.fromhex(m))
def polar(cy,cz,r,a):
    return cy+r*cos(a),cz+r*sin(a)
def flat(m,x,y,z,d,w,h,r=0,label='Inset',angle=0,draft=1):
    pairs=octo(0,0,w,h,r)if r else [(-w/2,-h/2),(w/2,-h/2),(w/2,h/2),(-w/2,h/2)]
    plate(m,x,d,[(y+a*cos(angle)-b*sin(angle),z+a*sin(angle)+b*cos(angle))for a,b in pairs],label,draft)
def arc(m,x,r,w,h,steps,start=0,end=tau,y=-66,z=0,label='Band'):
    rim(m,(x,y,z),r,w,h,steps,arc=(start,end),label=label)
def tag(m,x,y,z,w,h,t=0,name='Stripe'):flat(m,x,y,z,.29,w,h,label=name,angle=t)
def bolt(x,y,z,r=1.9,m=tin):
    # Captive hex dome. Offset from paired faces so it cannot flicker.
    hub(m,(x,y,z),r,1.54,6,label='Hex head')
def boot(m,x,y,z,w,h,d=3):
    flat(m,x,y,z,d,w,h,min(w,h)*.18,'Boot',draft=.94)
def line(m,x,p,q,w,d=1,label='Trace'):
    u,v=q[0]-p[0],q[1]-p[1]
    flat(m,x,(q[0]+p[0])/2,(q[1]+p[1])/2,d,sqrt(u*u+v*v),w,label=label,angle=math.atan2(v,u))
def duct(m,path,r,n=7,label='Hose'):
    # Parallel cross-sections miter through each bend.
    rings=[]
    for k,(x,y,z)in enumerate(path):
        lo=path[max(k-1,0)];hi=path[min(k+1,len(path)-1)]
        normal=unit((0,hi[2]-lo[2],lo[1]-hi[1]))
        rings.append([add((x,y,z),add(mul(X,r*cos(a*tau/n)),mul(normal,r*sin(a*tau/n))))for a in range(n)])
    loft(label,m,rings)
def vane(i):
    part(families[i]+'_rotor')
    n=(7,5,9)[i]
    # Each scoop has a twisted leading lip, a contrasting wear strip and a
    # dropped trailing edge. The center drum rotates under a stationary cap.
    pitch=tau/n
    for j in range(n):
        phase=j*pitch
        bank=[]
        for u in (0,.47,1):
            r=9.4+u*47.6
            a=phase+(.31*u*u+.28*u)*pitch
            w=(.87-u*.32)*pitch
            bank.append([(x,*polar(0,0,r,a+w*t))for x,t in
                         ((-.8,-.47),(.05,-.47),(1.68,.44),(-.1,.5),(-1.46,-.18))])
        loft('Twisted blade',steel if i!=1 else tin,bank)
        # Front cap slants with the pressure blade.
        a=phase+.55*pitch
        plate(edge if j else accent,1.62,.29,[polar(0,0,r,a+pitch*k)for r,k in [(48,.005),(55,.098),(55,.235),(48,.178)]],'Tip paint')
    hub(black,(.2,0,0),14.8,3.8,16,label='Spinner')
    hub(enamel,(1.67,0,0),11.9,1.67,12,label='Rotor badge')
    for j in range(3):
        a=j*tau/3
        tag(foil,2.58,*polar(0,0,8.25,a),4,1.65,a)
    hub(nickel,(2.5,0,0),4.9,1.4,6,label='Axle cap')
def safety(i):
    # Y=-66. Rear screen ends at 2.52, spinning envelope occupies 3.2..8.1,
    # mesh starts at 9.0, pressed guard is supported on the annular casing.
    y=-66
    hub(void,(1.22,y,0),63,2.32,24,label='Intake throat')
    arc(recess,4.64,66,7.3,8.89,28,label='Intake wall')
    arc(steel,8.74,64,5.5,2.14,28,label='Turned lip')
    arc(black,10.18,63.1,3.0,1.21,28,label='Grille seat')
    arc(enamel,8.28,71.4,6.25,3.7,28,label='Enamel rim')
    # Two woven ranks of real steel strips, following the livery's clocking.
    turn=(.0,pi*.24,pi/6)[i]
    for axis in range(2):
        t=turn+axis*pi/2
        for k in range(-4,5):
            v=13.4*k;w=2*sqrt(60.7**2-v*v)
            flat(black if axis else grey,9.33+.46*axis,y-v*sin(t),v*cos(t),.55,w,1.28,label='Safety screen',angle=t)
    arms=(4,3,6)[i]
    for j in range(arms):
        a=tau*j/arms+(pi/4,pi/6,pi/6)[i]
        # Spanning spokes meet at a central fixed bearing.
        flat(enamel if i==1 else grey,11.18,*polar(y,0,39,a),2.56,54,4.8,label='Guard arm',angle=a)
        boot(recess,11.2,*polar(y,0,67.4,a),10,11,4.2)
        bolt(13.57,*polar(y,0,67.4,a),2.28,nickel)
        da=.28*tau/arms
        arc(edge,10.32,70.72,2.85,.62,5,a+.12,a+da+.12,label='Index band')
        arc(brass if i!=2 else nickel,10.43,70,3.12,.81,3,a-.32,a-.115,label='Buckle')
    arc(steel,11.02,15.82,3.1,2.8,14,label='Bearing collar')
    arc(tin,12.45,15.23,1.6,.32,14,label='Stamped lip')
def frame(i):
    part(families[i])
    # Behind the moving blades the backplane is a single dark disk.
    arc(black,2.5,79.8,15,5,16,label='Flywheel cradle')
    for s in sides:
        for t in sides:
            y,z=-66+s*61,61*t
            flat(recess,2.3,y,z,4.6,37,41,7,'Foot')
            flat(enamel,5.06,y,z,3.5,34,38,6,'Shoe',draft=.91)
            bolt(7.2,y+s*6,z+t*6,2.58)
            flat(tin,6.98,y+s*4,z+t*12,.35,8,1.5)
    for j in range(4):
        a=pi/2*j
        flat(shade,4.63,*polar(-66,0,76.8,a),4.16,15,90,3,'Casing rib',a,.96)
        flat(enamel,7.37,*polar(-66,0,77.5,a),2.9,10,67,2,'Pressed brace',a,.965)
        if j==2:
            for k in range(-2,3):
                tag(black,8.91,-144,k*9,6,4.9,-.4)
        else:
            tag(edge,8.96,*polar(-66,0,79.6,a),1.4,51,a)
    # The attached machine is held on a second, higher step of the bracket.
    flat(black,1.08,80,1,2.16,149,146,13,'Bed')
    flat(shade,2.92,78,2,1.67,140,140,9,'Cavity')
    for s in sides:
        flat(grey,4.69,65,s*61,3,172,21,6,'Joiner')
        flat(steel,6.61,65,s*61,1.98,171.4,10,3,'Drain rail')
        bolt(7.95,143,s*61,2.11)
        tag(black,7.71,131,s*61,10,4)
        bolt(7.95,4,s*61,2.11)
    safety(i)
    finish_frame(i)

def finish_frame(i):
    # Uncovered primer along the convex side of the clamped screen. Leave
    # almost all the coat untouched at optical distance. The heel of each
    # fastening has its own narrow witness mark.
    for k, (y,z,hand) in enumerate([(-127.,61.,1),(-127.,-61.,-1),(-5.,-61.,-1)]):
        Y=y-9.7 if y<-60. else y+9.7
        Z=z+hand*(11.4 if y<-60. else 8.5)
        plate(steel,7.03,.39,[(Y+u,Z+v)for u,v in [(-3.8,-.35),(3,-.15),(3.6,.29),(-2.95,.5)]],'Scoured heel')
        plate(tin,7.04,.48,[(Y+u,Z+v)for u,v in [(-4.7,-2.3),(1.2,-1.22),(2,-.43)]],'Primer nick')
    # The three clockings are used even when the station lights are out.
    # Lamination of a metal tag with stamped inset bars, code 1, 2 or 3.
    flat(black,9.08,-66,-75.78,.78,32,3.58,1.16,'Number plate')
    for j in range(i+1):
        tag(tin,9.6,-66+(j-i/2)*6,-75.78,3.,2.43,-.24,'Inspector stamp')
    # Two witness slots connect lower pinions into a recessed machine tear.
    for s in sides:
        y=-66+s*32.
        plate(tin,9.,.42,[(y-1.8,77.2),(y+1.6,77.4),(y+.48,78.58),(y-.82,78.56)],'Glaze scar')
        tag(steel,8.94,y-2.*s,75.67,3.1,.9,.21,'Scuff')
def manometer(y,z,r,angle,i):
    hub(black,(6.5,y,z),r+4.6,5.8,18,label='Pressure housing')
    hub(bone if i==0 else void,(9.58,y,z),r+.4,2.07,22,label='Scale')
    arc(brass if i!=2 else steel,9.68,r+3.48,3.88,5.06,22,y=y,z=z,label='Instrument rim')
    arc(foil if i!=2 else tin,12.28,r+2.76,1.5,.48,22,y=y,z=z,label='Glint')
    arc(shade if i==0 else bulb,10.93,r*.89,r*.14,.66,6,.05,.98,y,z,'Redline')
    for n in range(11):
        a=radians(208-24*n)
        L=(.25 if n%2==0 else .15)*r
        tag(black if i==0 else bone,10.715,*polar(y,z,.85*r-L*.5,a),L,1.28,a,'Calibrations')
    flat(shade if i==0 else edge,11.84,*polar(y,z,r*.25,angle),1.36,r*1.20,2.65,label='Needle',angle=angle)
    hub(iron,(11.85,y,z),3.55,2.84,7,label="Pivot stud")
    tag(black if i==0 else nickel,10.71,y,z-r*.61,r*.59,1.9)
def dial(y,z,w,angle,i):
    manometer(y,z,w,angle,i)
    flat(steel,4.64,y,z,1.93,2*w+10,2*w+10,5,'Diagnostic mount')
def tooth(x,y,z,h,width,m):
    plate(m,x,.46,[(y-width/2-1.4,z-h/2),(y+width/2-1.4,z-h/2),(y+width/2+1.4,z+h/2),(y-width/2+1.4,z+h/2)],'Stencil')
def lantern(x,y,z,w,h):
    flat(rubber,x,y,z,2.7,w+6,h+6,1.4,'Lamp bezel')
    flat(glass,x+1.49,y,z,.94,w,h,.91,'Strip lamp')
def radiator(x,y,z,w,h,n,horiz):
    flat(black,x,y,z,3.8,w+6,h+6,4,'Rear louver')
    flat(void,x+2.12,y,z,.64,w,h,3,'Shadow')
    for j in range(n):
        l=((j+.5)/n-.5)
        a=y if horiz else y+l*w
        b=z+l*h if horiz else z
        flat(steel if j%3 else tin,x+3.57,a,b,2.6,w-5 if horiz else w*.52/n,h*.46/n if horiz else h-5,label='Metal fin',draft=.88)
def smelter():
    style(0);frame(0)
    # Oval pressure pot on a solid two-step saddle.
    flat(iron,5.15,79,3,3,121,105,14,'Oxide wrap')
    flat(enamel,7.,79,3,1.75,117,101,14,'Firebox',draft=.98)
    flat(recess,8.62,110,7.5,1.9,48,75,6,'Sight door')
    flat(black,9.71,109,13,1.15,38,49,4,'Ceramic')
    for j in range(4):
        z=j*10-2
        flat(bulb if j!=1 else glass,10.46,109,z,.87,29,6,2,'Ignition slit')
        flat(steel,11.32,109,z+3,3.66,35,2,label='Safety louver',draft=.86)
    flat(shade,10.,111,-22,1.41,36,9)
    for j in range(5):tooth(10.83,97+j*6.8,-22,6,3.4,bone)
    # The gauge is stood proud on a turn-lock plate.
    flat(recess,8.04,53,14,1.76,61,65,8,'Fire gauge')
    manometer(53,14,23.4,1.02,0)
    for k in sides:bolt(9.61,53+k*22,41,1.99,foil)
    flat(shade,8.61,51,-30,2.33,46,14,2,'Valve cover')
    lantern(10,51,-30,30,5)
    # The braided umbilical leaves the copper manifold and plunges back
    # into a support at the lower rim.
    duct(brass,[(9,22,-15),(9.4,22,-43),(10,27,-55),(10,45,-65),(10,64,-74),(10,90,-80),(10,106,-79),(10,117,-74),(10,121,-61),(10,121,-43)],3.64,8,'Steam pipe')
    duct(rubber,[(12.5,33,-45),(12.5,40,-52),(12.5,67,-61),(12.5,81,-62),(12.5,91,-57),(12.5,92,-42)],1.88,6,'Signal line')
    for k in (22,92,121):
        flat(rubber,10.38,k,-43,7.88,12.4,14,2,'Cable seal')
        tag(brass,14.416,k,-42,11,4)
    # Pressure strip above.
    flat(black,7.34,56,63,4.12,78,18,3,'Heat header')
    tag(edge,9.51,55,61,56,2)
    for j in range(6):tag(steel,9.48,30+j*9,66,5,3)
    vane(0)
def dynamo():
    style(1);frame(1)
    flat(shade,4.48,86,0,1.7,127,145,13,'Condenser shroud')
    for s in sides:
        y=55+s*19
        flat(black,6.35,y,-1,3,34,99,5,'Cell inset')
        flat(brass,8.9,y,0,3.3,17,83,4,'Bus bar')
        flat(bulb,10.6,y,0,.73,7,78,2,'Arc chamber')
        for j in range(5):
            flat(bone if j!=3 else edge,10.45,y,j*14-28,5.8,24,7,label='Ceramic discs',draft=.8)
        for t in sides:
            boot(steel,10.37,y,t*42,28,12,6.7)
            bolt(14.1,y,t*42,3.22,foil)
    flat(recess,6.93,118,4,3.39,54,93,7,'Pulse register')
    manometer(118,18,17.8,2.28,1)
    for n in range(6):
        flat(bulb if n<4 else grey,9.22,103+6*n,-21,2.8,3.84,14,label='Peak meter')
    tag(edge,8.72,118,-33,35,1.6)
    flat(grey,7.1,56,-61.5,4.32,72,17,3,'Cell arrestor')
    lantern(10.16,56,-61.5,46,6)
    # Tall ceramic yoke and a distinct bridge loop.
    for s in sides:
        y=55+s*19
        boot(accent,9.33,y,55,14,19,7.66)
    duct(foil,[(9,36,61),(9,36,69),(9,42,77),(9,49,80.5),(9,61,80.5),(9,69,77),(9,74,69),(9,74,61)],3.42,8,'Bridge')
    duct(edge,[(9,108,45),(9,107,62),(9,111,75),(9,120,80),(9,132,78),(9,141,72),(9,145,55),(9,145,43)],2.92,7,'Pilot return')
    for y in (108,145):
        boot(steel,8.58,y,45,13,17,7)
        bolt(12.42,y,45,2.26)
    flat(accent,7.1,118,-54,3.86,50,16,2,'Warning tab')
    for j in range(5):tooth(9.23,102+j*8,-54,9,5,black)
    vane(1)
def brine():
    style(2);frame(2)
    # Two scalloped radiator cassettes and a common cryogenic thermometer.
    for x in (46,115):
        flat(enamel,5.8,x,3,5.3,57,108,9,'Cooler')
        radiator(9.02,x,11,40,69,8,True)
        flat(recess,8.53,x,-36,1.1,43,16,3,'Isolator')
        lantern(9.9,x,-36,29,5)
        for s in sides:bolt(9.08,x+s*15,51,2.27)
    flat(shade,5.96,80,3,5.4,20,119,2,'Frost spine')
    flat(steel,9.05,80,3,1.65,15,115,2,'Sleeve')
    tag(black,10.02,80,9,7.81,79)
    flat(bulb,10.4,80,-7,1.35,3.01,43,label='Refrigerant')
    for k in range(6):tag(tin,10.21,81.8,k*13-21,3.71,1.35)
    hub(rubber,(10.23,80,-36),11,4.33,12,label='Thermal breaker')
    hub(bulb,(12.18,80,-36),7.1,2.18,10,label='Charge dial')
    flat(edge,7.77,79,61,4.47,98,15,3,'Air filter')
    for j in range(5):
        tag(recess,10.092,51+j*14,61,11,6)
    for y in (46,115):
        boot(steel,9.68,y,-52,16,17,8)
        bolt(14.03,y,-50)
    duct(edge,[(10.2,46,-58),(10.2,46,-65),(10.2,53,-74),(10.2,65,-78),(10.2,91,-78),(10.2,107,-74),(10.2,115,-65),(10.2,115,-58)],4.12,8,'Cooling return')
    duct(steel,[(9.51,61,-50),(9.51,61,-59),(9.51,69,-66),(9.51,91,-66),(9.51,99,-59),(9.51,99,-50)],2.28,6,'Sensor return')
    vane(2)

def feed(i):
    # Extra run to a shuttered plenum, only on the wide uninterrupted walls.
    style(i);part(families[i]+'_trunk')
    flat(black,1.01,352,8,2.02,126,108,9,'Air box')
    flat(shade,3.44,352,8,3.35,122,105,8,'Backpan')
    flat(enamel,5.58,352,8,3.26,119,102,9,'Apron',draft=.94)
    radiator(7.76,352,10,95,48,8 if i!=0 else 5,i==0)
    for s in sides:
        boot(recess,7.86,352,8+s*36,102,11)
        bolt(9.67,310,8+s*36)
        bolt(9.67,394,8+s*36)
    lantern(10.44,352,-28,39,4)
    for k in range(5):tooth(9.54,335+k*8,44,6,3.5,edge)
    # Trunk section. The middle splice kicks up into the fan's top ports.
    flat(grey,1.06,223,36,2.12,148,46,5,'Trough')
    flat(shade,3.7,224,36,4.47,150,38,5,'Crossover',draft=.97)
    for s in sides:flat(steel,6.06,224,36+s*13,2.35,149,4,label='Roll bead')
    for y in (166,232,283):
        flat(black,4.29,y,35,8.58,10,53,3,'Batten')
        bolt(9.14,y,35,3.03,nickel)
    for j,y in enumerate([176,240]):
        tag(edge,6.07,y+14,36,30,3.61)
        tag(tin,6.07,y+5,30,12,1.86)
    for y in (198,264):
        tag(tin,6.06,y+3.6,31,7,.86,-.15,'Primer nick')
        tag(black,6.08,y,41,11,1.3,.07,'Scuff')
    # Heavy external trunking leaves two different sockets, with a thin
    # braided conductor running separately in the slack.
    flat(grey,4.3,226,-12,8.6,12,62,2,'Saddle')
    for j,mat in enumerate((brass if not i else steel,edge,rubber)):
        z=-4-15*j
        duct(mat,[(8.4,151,z),(8.4,182,z),(8.4,193,z-6),(8.4,205,z-12),(8.4,232,z-12),(8.4,245,z-7),(8.4,267,z+2.5),(8.4,300,z+3)],(4.3,3.5,2.55)[j],6,'Transfer line')
    flat(steel,12.7,226,-30,2.66,13,58,2,'Keeper')
    bolt(14.22,226,-6)
    bolt(14.22,226,-54)
    for y in (151,296):
        flat(steel,6.92,y,-17,10.93,9,52,2,'Port')
        tag(iron,12.51,y,-17,4,40)
def build():
    models.clear()
    smelter();dynamo();brine()
    for i in range(3):feed(i)
    return models
def faces(parts):
    # Rear cap normals facing directly into the supporting wall cannot
    # be seen in play. Sloped rims and all edge-on faces stay in place.
    for m,a,b,c in tris(parts):
        n=cross(sub(c,a),sub(b,a))
        if n[0]<0 and n[0]**2>.999999*dot(n,n):continue
        yield m,a,b,c
def export(root=OUT):
    build()
    root.mkdir(exist_ok=True,parents=True)
    for name,parts in models.items():
        lines=[];points=[]
        for m,a,b,c in faces(parts):
            q=[tuple(round(x,3)for x in p)for p in [a,b,c]]
            n=cross(sub(q[1],q[0]),sub(q[2],q[0]))
            assert dot(n,n)>1.e-6,(name,m,q,n)
            points.extend(q)
            lines.append(' '.join(map(str,paint(m)+sum(q,())))+'\n')
        low=tuple(map(min,zip(*points)));high=tuple(map(max,zip(*points)))
        print(name,len(parts),len(lines),len(set(m for m,*_ in faces(parts))),low,high)
        (root/('airworks_'+name+'.tri')).write_bytes(''.join(lines).encode())
if __name__=='__main__':export()
