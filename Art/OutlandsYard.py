"""The ten working harbours of Outlands' second reach.

Blender 5.3, background mode, factory startup, two threads
  -P Art/OutlandsYard.py -- --build --preview
  -P Art/OutlandsYard.py -- --check

The master is an editable, metre-scale kit of 50 buildings, not a baked
billboard. Every object's origin is the centre of its quay at water level.
The export reads the saved Blender mesh, materials and local transforms.
The view from the district is towards local +Y. Flux expects centimetres,
sRGB bytes, and C cross B normals. No textures or linked libraries required.
"""
from pathlib import Path
from math import cos, sin, pi, tau, radians
import sys
import bpy
from mathutils import Vector, Matrix

sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
import Beacon as kit

MASTER=HERE/'OutlandsYard.blend'
OUTPUT=HERE.parent/'Content'/'Models'
PROOF=HERE.parent/'Saved'/'Release14'/'OutlandsYard'
TOWNS=('Tideglass Conservatory','Brass Sound','Marrow Kilns','Threadwind',
       'Salt Orchard','Moonreef Observatory','Copper Narrows','Kite Market',
       'Storm Coil','Beacon Crown')
PAINT=('1f968c 8df0db','337680 f3b13e','c04c32 ff9744','db7833 ffcc5c',
       '539abb c7f7fb','564989 9eaeff','2c9592 75d7c3','d35455 ffb571',
       '5161a7 ffbc58','cb5750 ffd79d')
NEUTRAL=dict(iron='172a42',slate='39536b',stone='7591a2',lime='f0dfb8',
             brass='e39a40',oak='9c5236',night='102237',lamp='ffe9a0')
ENDS=(-1,1)
Z=kit.Z
box,bar,hub,rim=kit.box,kit.beam,kit.hub,kit.rim
def pillar(m,x,y,z,h,r,top=None,n=8):
    bar(m,(x,y,z),(x,y,z+h),r,top,n,'Lathed column')

def turn(m,x,y,profile,n=10):
    kit.loft('Turned masonry',m,[[(x+r*cos(j*tau/n),y+r*sin(j*tau/n),z)
                for j in range(n)] for z,r in profile])

def hip(m,x,y,z,h,w,d,ridge=.06):
    kit.loft('Ridged roof',m,[[(x+sx*s*w*.5,y+sy*s*d*.5,a)
        for sx,sy in ((-1,-1),(1,-1),(1,1),(-1,1))] for a,s in ((z,1),(z+h,ridge))])

def span(m,p,q,r=.14,n=5):
    bar(m,p,q,r,n=n,label='Stay')

def finial(x,y,z,h=2.35):
    pillar('brass',x,y,z,h,.17,.055,6)
    turn('lamp',x,y,[(z+.32*h,.1),(z+.55*h,.39),(z+.83*h,.08)],6)

def quay(v):
    # Five real substructures establish the silhouette below the machinery.
    if v==0:
        for x in (-6,0,6):
            for y in (-3.3,3.3):
                pillar('slate',x,y,0,7.35,2.28,1.58)
                pillar('stone',x,y,3.9,.52,1.99)
        for x in (-3,3):
            for s in ENDS:
                span('iron',(x+3*s,-3.35,1),(x-3*s,-3.35,6.2),.36)
    elif v==1:
        for x in (-5.6,5.6):
            for i,r in enumerate((3.76,3.48,3.22)):
                pillar(('slate','stone','slate')[i],x,0,2.22*i,2.34,r)
        for s in ENDS:
            span('oak',(0,-4.2,6.45),(5.4*s,-2,2.1),.48)
        box('slate',0,0,6.79,17.9,9.7,.94)
    elif v==2:
        kit.crown('slate',0,0,3.14,16.68,10.19,6.28,2.15,'Breakwater')
        kit.crown('stone',0,0,5.6,17.54,10.42,.58,2.3,'High water line')
        for s in ENDS:
            box('iron',s*5.6,-5.09,3.18,1.05,.66,6.1)
            box('brass',s*5.61,-5.48,5.15,.71,.32,1.3)
        rim('brass',(0,-5.08,3.04),1.59,.32,.38,12,1)
        hub('iron',(0,-5.22,3.04),1.29,.27,12,kit.Y)
    elif v==3:
        for x in (-7.7,0,7.7):
            box('slate',x,0,3.5,2.56,8.58,7)
            for s in ENDS:
                box('stone',x,4.33*s,4.4,1.74,.37,4.3)
        for x in (-3.85,3.85):
            for y in (-3.68,3.68):
                rim('stone',(x,y,2.98),3.63,.91,1.75,9,1,(0,pi),'Flying arch')
    else:
        for x in (-7.8,-4,4,7.8):
            for y in (-3.68,3.68):
                pillar('iron',x,y,0,6.8,1.04,.82)
                pillar('stone',x,y,4,.87,1.08,n=6)
        for s in ENDS:
            span('slate',(s*4,-3.68,1),(-s*4,-3.68,6.45),.42)
        box('slate',0,0,6.22,18.2,9.8,1.16)
    kit.crown('iron',0,0,6.62,18.6,11.44,1.02,1.46,'Quay lip')
    kit.crown('stone',0,0,7.19,18.92,11.66,.33,1.5,'Wave sill')
    box('accent',0,-5.75,6.55,14.46,.21,.55)
    for x in range(-2,3):
        box('lamp' if x<=v-2 else 'slate',x*1.1,-5.91,6.58,.72,.13,.46)
    for x in (-7,7):
        box('oak',x,-5.7,5.35,.88,.62,3.93)
        box('brass',x,-5.73,6.37,.98,.72,.59)

def glass(v):
    def dome(x,h,r,n):
        z=7.32
        pillar('slate',x,0,z,1.66,r*1.09,n=n)
        pillar('brass',x,0,z+1.46,.44,r*1.14,n=n)
        profile=[(z+1.72,r),(h-1,r),(h+r*.32,r*.89),
                 (h+r*.87,r*.52),(h+r*1.08,r*.18)]
        turn('accent',x,0,profile,n)
        pillar('gleam',x,0,h*.5+4.2,.67,r*1.034,n=n)
        pillar('iron',x,0,h-1.3,1.25,r*1.058,n=n)
        pillar('lime',x,0,h-.88,.41,r*1.065,n=n)
        for j in range(n):
            a=tau*j/n
            pts=[(x+cos(a)*rad,sin(a)*rad,b) for b,rad in profile]
            for p,q in zip(pts,pts[1:]):
                span('lime' if p==pts[0] else 'brass',p,q,.17 if n>=8 else .13,4)
        pillar('brass',x,0,h+r*1.02,.77,r*.29,n=n)
        finial(x,0,h+r*1.04+.5)
    small,large=(6,9)
    if v==0:
        dome(-3.13,23.3,5.08,large)
        dome(5.4,15.2,2.72,small)
    elif v==1:
        for x in (-4.08,4.08):dome(x,21.44,3.78,8)
    elif v==2:
        dome(0,24.8,4.64,10)
        for x in (-6.95,6.95):dome(x,15.24,1.82,small)
    elif v==3:
        for i,x in enumerate((-5.88,0,5.88)):dome(x,14.7+4.75*i,2.59,small)
    else:
        dome(3.14,20.9,4.99,10)
        for x,h in ((-7.2,17.88),(-3.84,26.33)):dome(x,h,1.46,small)

def bells(v):
    # Counterweighted peal. Each bell hangs on its own trunnions.
    heights=((19,26),(25,19),(25.8,25.8),(27,23),(22.5,28))[v]
    for k,s in enumerate(ENDS):
        x=s*4.24
        h=heights[k]
        for t in ENDS:
            d=x+t*3.55
            box('slate',d,.1,(h+7.3)*.5,.95,1.38,h-7.17)
            box('accent',d,-.64,(h+7.47)*.5,.42,.18,h-8)
            box('brass',d,0,9.4,1.33,1.59,.68)
            span('oak',(d,0,h-4.5),(x+t,0,h-.6),.39)
        box('iron',x,0,h,8.5,2.14,1.16)
        box('lime',x,0,h+.58,8.5,3.7,.43)
        hip('accent',x,0,h+.78,2.36+v*.27,8.4,4.72,.31)
        finial(x,0,h+3+v*.27)
        pillar('iron',x,0,h-5,5,.46)
        z=h-(8.23 if h>22 else 7.47)
        turn('brass',x,0,[(z,3.09),(z+.7,3),(z+1.45,2.38),(z+4.24,1.92),
                          (z+5.23,1.63),(z+5.87,.66)],11)
        for a,r in ((.57,3.15),(4.2,2.08),(4.9,1.93)):
            pillar('gleam',x,0,z+a,.33,r,n=11)
        turn('oak',x,0,[(z-1.33,.55),(z-.73,.88),(z+.44,.32)],8)
        for y in (-2.16,2.16):
            span('brass',(x,y,8),(x,y,10),.2)
            span('slate',(x-2.85,y,7.32),(x+2.85,y,7.32),.54)
            span('brass',(x-2.9,y,9.76),(x+2.88,y,9.76),.15)

def kilns(v):
    for i,x in enumerate((-5.62,0,5.62)):
        h=((26,22,18),(21,19,28),(22,29,22),(24,27,17),(27,19,27))[v][i]
        turn('accent',x,.25,[(7.34,2.72),(10.1,2.66),(13,2.39),(15.38,1.53),(h,1.02)],10)
        pillar('iron',x,.25,7.33,.91,2.81,n=10)
        for z,r in ((11.93,2.67),(15.21,1.73),(h-.82,1.4)):
            pillar('slate',x,.25,z,.73,r,n=10)
        pillar('lime',x,.25,h-2,.81,1.29,n=10)
        pillar('oak',x,.25,h-.05,.73,1.27,n=10)
        hub('night',(x,.25,h+.68),.87,.16,10,Z)
        box('iron',x,-2.25,9.59,3.2,1.16,2.44)
        rim('brass',(x,-2.66,10.57),1.58,.43,.77,7,1,(0,pi))
        box('gleam',x,-2.93,9.55,2.16,.18,1.54)
        for j in (-.64,0,.64):box('oak',x+j,-3.07,9.55,.29,.18,1.7)
        for delta in ENDS:
            span('brass',(x+delta*2.4,-.9,10),(x+delta*1.5,-.69,15),.22)
    for s in ENDS:
        x=2.79*s
        span('iron',(x,-4,7.33),(x,-4,14.7),.28)
        span('brass',(x,-4,14.42),(x,-1,15.36),.25)
        span('brass',(x-1.52,-1,15.36),(x+1.52,-1,15.36),.31)

def looms(v):
    for k,s in enumerate(ENDS):
        x=s*4.15
        h=((27,20),(20,27),(26,26),(29,24),(23,29))[v][k]
        span('oak',(x,.95,7.28),(x,.95,h),.5,9)
        for b in (8.1,h-2,h-.5):
            pillar('brass',x,.95,b,.39,.76,n=9)
        finial(x,.95,h-.1,2.86)
        for side in ENDS:
            dx=x+side*3.62
            span('lime',(dx,.94,7.33),(x,.94,h-.3),.098)
            span('slate',(dx,1,7.36),(x,1,11.2),.27)
        for b in (10,h-2):
            span('iron',(x-4.05,.58,b),(x+4.05,.58,b),.32,7)
        def cloth(t):
            width=(3.64-1.84*t)*(1-.1*cos(pi*t))
            xx=x+s*.67*t
            yy=.55-(2.25+.36*v)*sin(pi*t)
            return xx,yy,10+(h-12)*t,width
        for j in range(12):
            a,b=cloth(j/12),cloth((j+1)/12)
            kit.loft('Warp',('accent','gleam','lime','accent')[int(j in (1,2,7))+2*int(j in (3,11))],
                     [[(u+sx*w,y+sy*.09,z) for sx,sy in ((-1,-1),(1,-1),(1,1),(-1,1))]
                       for u,y,z,w in (a,b)])
            for side in ENDS:
                span('brass',(a[0]+side*a[3],a[1],a[2]),(b[0]+side*b[3],b[1],b[2]),.135,4)
        for j in range(-2,3):
            xx=x+j*1.22
            span('oak',(xx,.6,10),(xx,.6,8.3),.074,4)
            turn('gleam',xx,.6,[(8.06,.14),(8.41,.29),(8.92,.17)],5)

def salt(v):
    # Cascading brine shelves, drip lips and faceted salt growths.
    stops=((-4,2.6,-2),(4,-3,2.3),(0,0,0),(2,-1.5,-5),(-3.2,.46,4.35))[v]
    last=0
    for i,(x,z,w) in enumerate(zip(stops,(11,16.85,22.5),(7.2,6.84,5.62))):
        if v==2:w-=.6*i
        y=(i-1)*1.16
        for d in ENDS:
            span('iron',(last+d*1.69,y-1.15 if i else y,7.28 if i==0 else z-6),
                 (x+d*1.74,y,z),.55,6)
            span('brass',(last,y-1.17 if i else y,7.33 if i==0 else z-6),
                 (x+d*w*.48,y,z-.5),.31)
        last=x
        if v==2 or i==2:w=min(w,5.9)
        turn('slate',x,y,[(z-1.44,.6*w),(z-.59,w*.72),(z,w*.73)],8)
        rim('lime',(x,y,z),w*.75,.65,.6,8,2)
        pillar('accent',x,y,z-.07,.22,w*.69,n=8)
        for j in range(4 if i<2 else 7):
            a=j*2.31+.6*i
            xx=x+cos(a)*w*.34
            yy=y+sin(a)*w*.34
            r=.41+.11*((j+v)%3)
            h=(1+.43*((j*3+i+v)%5))*(2.27 if i==2 else 1.)
            kit.loft('Salt bloom','gleam' if j%2 else 'lime',
                [[(xx+shift*cos(a)+rad*cos(t*tau/5),yy+shift*sin(a)+rad*sin(t*tau/5),z+dz)
                  for t in range(5)] for dz,rad,shift in ((0,r,0),(.76*h,r,.17*h),(h,.06,.22*h))])
        if i==2:
            turn('gleam',x,y,[(z,1.28),(z+5.43,1.07),(z+8.68,.12)],6)
        for d in ENDS:
            span('accent',(x+w*.62*d,y,z-.14),(x+w*.62*d,y,z-2.67),.18,4)

def observatory(v):
    x,y,z=0,.42,21.54
    turn('accent',x,y,[(7.29,5.14),(9.07,4.81),(13.67,3.03),(15.15,2.57)],10)
    for h,r in ((8.53,5.26),(12.87,3.62),(14.23,4.32)):
        pillar('brass',x,y,h,.5,r,n=10)
    for k in range(8):
        a=k*tau/8
        span('lime',(5.09*cos(a),y+5.09*sin(a),8.75),
             (2.89*cos(a),y+2.89*sin(a),14.5),.12)
    for s in ENDS:
        span('iron',(0,y+s*2.6,14.47),(0,y+s*2.6,z),.73,8)
        hub('brass',(0,y+s*2.67,z),1.43,1.06,10,kit.Y)
        hub('gleam',(0,y+s*3.26,z),.84,.26,10,kit.Y)
    rim('brass',(x,y,z),6.28,.43,.59,20,1)
    rim('gleam',(x,y,z),6.53,.25,.58,20,1,(.45,2.54))
    alpha=radians((31,119,52,144,72)[v])
    u=(cos(alpha),-.21,sin(alpha))
    def at(t):return kit.add((x,y,z),kit.mul(u,t))
    for b,e,r1,r2,m in ((-7.3,-5,.77,.89,'brass'),(-5.4,0,1.14,1.22,'iron'),
                         (-.71,5,1.46,1.73,'accent'),(5,7,1.85,2.27,'iron'),
                         (7,8.84,2.46,2.61,'brass'),(8.79,9.11,2.18,2.14,'gleam')):
        bar(m,at(b),at(e),r1,r2,12,'Lunar telescope')
    for t,r in ((-5.4,1.47),(-4.3,1.41),(.78,1.66),(4.88,1.94),(7.28,2.67),(8.79,2.76)):
        bar('lime',at(t-.13),at(t+.13),r,n=12)
    for a in (pi*.08,pi*.33,pi*.55,pi*.88,pi*1.29,pi*1.66):
        hub('lamp',(5.99*cos(a),y-.42,z+5.99*sin(a)),.34,.34,6,kit.Y)

def wheel(v):
    r=(6.63,7.33,8,7.25,6.71)[v]
    x=(-1.65,-.52,0,.76,1.87)[v]
    h=9.36+r
    for y in (-2.56,2.56):
        for s in ENDS:
            span('oak',(x+4.61*s,y,7.29),(x,y,h),.64)
            span('brass',(x+3.27*s,y,7.37),(x+2.34*s,y,11.35),.24)
        hub('slate',(x,y,h),1.69,1.24,10,kit.Y)
        hub('brass',(x,y*1.28,h),1.12,.47,8,kit.Y)
    hub('brass',(x,0,h),.92,6.44,10,kit.Y)
    spokes=9+v
    for y in (-1.38,1.38):
        rim('accent',(x,y,h),r,.72,.57,spokes*2,1)
        rim('brass',(x,y*1.22,h),r-.07,.24,.17,spokes*2,1)
    for k in range(spokes):
        a=tau*k/spokes+v*.18
        def p(t,y=0,off=0):return (x+t*cos(a)-off*sin(a),y,h+t*sin(a)+off*cos(a))
        span('iron',p(.15),p(r-.31),.45,5)
        span('brass',p(r*.46,0),p(r-.34,-1.36),.21,4)
        span('brass',p(r*.46,0),p(r-.34,1.36),.21,4)
        kit.loft('Scoop','gleam' if k%2 else 'lime',[[p(t,y,b) for y,b in
            ((-1.96,-.24),(1.96,-.24),(1.96,.24),(-1.96,.24))] for t in (r-1.1,r+.76)])
    for side in ENDS:
        u=side*7.35
        tower=h+4.34+side*(v-2)
        box('slate',u,3.92,(tower+7.32)*.5,1.37,1.68,tower-7.32)
        box('brass',u,3.92,tower-.72,1.65,1.96,.72)
        hip('accent',u,3.92,tower,1.48,2.21,2.5)
        span('slate',(u,3.92,tower-1.3),(x,3.91,h+2.66),.53,7)
        span('gleam',(u,3.92,tower-.9),(x,3.91,h+3),.29,6)

def market(v):
    def tent(x,y,z,w,stripes,roof):
        pillar('oak',x,y,7.31,z+roof-7.29,.39,.29,8)
        finial(x,y,z+roof-.08)
        for j in range(stripes):
            a,b=(j+.5)*tau/stripes,(j+1.5)*tau/stripes
            def strip(rad,h):
                return [(x+rad*cos(t),y+rad*sin(t),height) for t,height in
                        ((a,h),(b,h),(b,h+.21),(a,h+.21))]
            colour=('gleam' if v%2 else 'accent') if j%2 else 'lime'
            kit.loft('Canvas',colour,[strip(w,z),strip(.41*w,z+roof*.42),strip(.17,z+roof)])
            if j%2:
                px=x+(w-.19)*cos(a)
                py=y+(w-.19)*sin(a)
                span('oak',(x,y,z-2.8),(px,py,z+.05),.14,4)
                length=2.1+.35*((j+v)%4)
                span('brass',(px,py,z),(px,py,z-length),.058,4)
                turn('oak',px,py,[(z-length-.56,.29),(z-length,.66),(z-length+.3,.46)],6)
                pillar('brass',px,py,z-length-.09,.21,.69,n=6)
                pillar('gleam',px,py,z-length+.24,.34,.4,.23,5)
    for k in range(3):
        x=((0,-5.48,5.48),(-3.75,4.57,0),(.01,5.17,-5.17),
           (3.7,-4.44,-2.43),(-.4,5.6,-5.71))[v][k]
        y=((1.13,-1.68,-1.68),(1,1,-3.1),(1.65,-2.37,-2.37),
           (.86,1.3,-2.74),(-1.07,1.14,1.14))[v][k]
        h=((23.4,14,17.6),(21,24,13.2),(24.9,15.2,15.2),
           (23.7,20,13.4),(23,18.9,15.4))[v][k]
        tent(x,y,h,(5.03,3.53,3.39)[k],10 if k==0 else 8,4.22 if k==0 else 2.91)
        pillar('accent',x,y,7.33,1.7,(2.62,2.24,2.14)[k])
        pillar('lime',x,y,9,.37,(2.81,2.42,2.28)[k])

def storm(v):
    # Amber ceramic stacks with an open air gap at each fork.
    for j,x in enumerate((-5.34,0,5.34)):
        h=((28.7,19,15.23),(24.44,20,27),(19.12,29.32,19.12),
           (27,21.5,27),(17.43,20.64,29.6))[v][j]
        pillar('slate',x,0,7.33,2.73,2.61,1.93)
        pillar('iron',x,0,9.93,h-9.8,1.14,.49)
        for i in range(3+j):
            pillar('accent',x,0,10.48+i*.88,.57,1.84-i*.16,n=8)
        pillar('brass',x,0,h-6.03,6.33,1.11,.86)
        for i in range(5):
            pillar('gleam',x,0,h-5.56+.89*i,.55,2.04,1.53,8)
        turn('iron',x,0,[(h-.8,.86),(h,1.87),(h+.5,.83)],8)
        for s in ENDS:
            bar('brass',(x+.43*s,0,h+.16),(x+1.47*s,0,h+2.92),.39,.085,6)
        pillar('lamp',x,0,h+.13,3.87,.34,.081,6)
        for y in ENDS:
            span('oak',(x,1.88*y,8.87),(x,1.88*y,h-6.42),.33)
            span('brass',(x,1.88*y,h-6.42),(x,0,h-5.6),.31)
    for y in ENDS:
        span('brass',(-6.21,1.86*y,10.35),(6.21,1.86*y,10.35),.22,6)

def crown(v):
    def spire(x,h,r):
        y=0
        turn('lime',x,y,[(7.31,r*1.18),(9,r*1.08),(h-4,.71*r),(h-.66,.74*r)],10)
        for lo in (.24,.57):
            pillar('accent',x,y,8+(h-8)*lo,(h-8)*.155,r*(1.18-.42*lo),r*(1.07-.42*lo),10)
        pillar('slate',x,y,h-1.35,1.21,r*.83,r*1.14,10)
        pillar('brass',x,y,h-.39,.43,r*1.23,n=10)
        pillar('lamp',x,y,h,3.61,.69*r,n=8)
        for i in range(8):
            a=tau*i/8
            px,py=x+cos(a)*r*.82,y+sin(a)*r*.82
            pillar('iron',px,py,h-.19,4,.155,n=5)
        rim('brass',(x,y,h+1.17),r*.91,.17,.21,8,2)
        pillar('iron',x,y,h+3.5,.69,r*1.1,n=10)
        pillar('accent',x,y,h+4.13,2.81,r*1.21,.34,10)
        finial(x,y,h+6.79)
    if v==0:
        spire(-2.44,23,4.33)
        spire(5.28,13,1.9)
    elif v==1:
        for s in ENDS:spire(4.3*s,19.7+s*2.1,3.13)
    elif v==2:
        spire(0,24.42,3.83)
        for s in ENDS:spire(s*6.43,13.47,1.31)
    elif v==3:
        for i,x in enumerate((-5.78,0,5.78)):spire(x,13.12+4.52*i,2.09)
    else:
        spire(0,21.26,4.66)
        for s in ENDS:
            bar('slate',(s*2.14,0,14.3),(s*7.44,0,22.6),.71,.44,7)
            pillar('lamp',s*7.44,0,22.35,2.22,1.26)
            pillar('accent',s*7.44,0,24.55,1.78,1.59,.26)

MAKERS=(glass,bells,kilns,looms,salt,observatory,wheel,market,storm,crown)
def pigmentation(row,v):
    accent,gleam=PAINT[row].split()
    def tone(code,shift):
        return ''.join(f'{min(255,max(0,c+d)):02x}' for c,d in zip(bytes.fromhex(code),shift))
    shift=((-19,-4,16),(14,-21,-18),(0,0,0),(4,18,-21),(-15,7,24))[v]
    return dict(**NEUTRAL,accent=tone(accent,shift),gleam=tone(gleam,shift))

def colour(key,hexcode):
    name=key.title()+' '+hexcode
    mat=bpy.data.materials.get(name)
    if mat:return mat
    mat=bpy.data.materials.new(name)
    def linear(c):
        c/=255
        return c/12.92 if c<=.04045 else ((c+.055)/1.055)**2.4
    values=tuple(linear(c) for c in bytes.fromhex(hexcode))+(1.,)
    mat.diffuse_color=values
    mat.metallic=.42 if key in ('brass','iron') else .08
    mat.roughness=.35 if key in ('brass','gleam','lamp') else .67
    mat.use_nodes=True
    shader=mat.node_tree.nodes.get('Principled BSDF')
    shader.inputs['Base Color'].default_value=values
    shader.inputs['Metallic'].default_value=mat.metallic
    shader.inputs['Roughness'].default_value=mat.roughness
    if key=='lamp':
        shader.inputs['Emission Color'].default_value=values
        shader.inputs['Emission Strength'].default_value=.86
    return mat

def make_mesh(parent,label,parts,palette):
    vertices,faces,keys,indices=[],[],[],[]
    for _,key,verts,poly in parts:
        base=len(vertices)
        vertices.extend(verts)
        faces.extend(tuple(base+i for i in corners) for corners in poly)
        if key not in keys:keys.append(key)
        indices.extend([keys.index(key)]*len(poly))
    mesh=bpy.data.meshes.new(label)
    mesh.from_pydata(vertices,[],faces)
    assert not mesh.validate(),label
    for key in keys:mesh.materials.append(colour(key,palette[key]))
    mesh.polygons.foreach_set('material_index',indices)
    mesh.update()
    layer=mesh.uv_layers.new(name='Quay tiles')
    for face in mesh.polygons:
        # Planar mapping per hard edge. Vertical timber follows the grain.
        axis=max(range(3),key=lambda i:abs(face.normal[i]))
        for i in face.loop_indices:
            co=mesh.vertices[mesh.loops[i].vertex_index].co
            layer.uv[i].vector=(co[1 if axis==0 else 0]*.5,co[1 if axis==2 else 2]*.5)
    o=bpy.data.objects.new(label,mesh)
    parent.users_collection[0].objects.link(o)
    o.parent=parent
    return o

def lighting(scene):
    sky=scene.world=bpy.data.worlds.new('North Sea')
    sky.use_nodes=True
    node=sky.node_tree.nodes.get('Background')
    node.inputs[0].default_value=(.25,.35,.51,1.)
    node.inputs[1].default_value=.79
    def obj(label,data):
        item=bpy.data.objects.new(label,data)
        scene.collection.objects.link(item)
        return item
    for tag,energy,direction in (('Afternoon',3.6,(.63,1.,-1.32)),('Rim',1.97,(-.84,-1.,-.75))):
        light=bpy.data.lights.new(tag,'SUN')
        light.energy=energy
        light.angle=.24
        sun=obj(tag,light)
        sun.location=(0,-24,35)
        sun.rotation_euler=Vector(direction).to_track_quat('-Z','Y').to_euler()
    camera=scene.camera=obj('Quay camera',bpy.data.cameras.new('Yard proof'))
    camera.data.type='ORTHO'
    camera.data.ortho_scale=257.
    camera.data.clip_end=1000
    camera.location=(108,-264,209)
    camera.rotation_euler=(Vector((0,0,9))-camera.location).to_track_quat('-Z','Y').to_euler()
    scene.render.filepath='//'
    scene.render.engine='CYCLES'
    scene.cycles.device='CPU'
    scene.cycles.samples=6
    scene.cycles.use_denoising=False
    scene.render.resolution_x=1200
    scene.render.resolution_y=900
    scene.render.resolution_percentage=100
    scene.render.threads_mode='FIXED'
    scene.render.threads=2
    scene.view_settings.view_transform='AgX'
    scene.view_settings.look='AgX - Medium High Contrast'
    scene.render.image_settings.file_format='PNG'

def master():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    scene=bpy.context.scene
    scene.name='Outlands · Fifty quays'
    scene.unit_settings.system='METRIC'
    kit.models.clear()
    for row,name in enumerate(TOWNS):
        district=bpy.data.collections.new(f'{row+1:02d}   {name}')
        scene.collection.children.link(district)
        for v in range(5):
            idx=row*5+v
            slug=f'outlands_yard_{idx:02d}'
            group=bpy.data.objects.new(slug,None)
            group.empty_display_size=.5
            group['District']=name
            group['Berth']=v+1
            group.location=((v-2)*25,(4.5-row)*23,0)
            district.objects.link(group)
            kit.part(slug)
            quay(v)
            foot=len(kit.models[slug])
            MAKERS[row](v)
            pieces=kit.models[slug]
            palette=pigmentation(row,v)
            make_mesh(group,f'{idx:02d} Quay',pieces[:foot],palette)
            make_mesh(group,f'{idx:02d} {name}',pieces[foot:],palette)
    lighting(scene)
    for area in bpy.context.screen.areas:
        if area.type!='VIEW_3D':continue
        view=area.spaces.active
        view.shading.color_type='MATERIAL'
        view.clip_end=1500
        view.overlay.show_floor=False
        view.overlay.show_extras=False
        view.region_3d.view_distance=190
        view.region_3d.view_location=(0,0,13)
    bpy.context.view_layer.update()
    bpy.ops.wm.save_as_mainfile(filepath=str(MASTER),compress=True)

def serialized(group):
    def byte(c):
        return max(0,min(255,round(255*(12.92*c if c<=.0031308 else 1.055*c**(1/2.4)-.055))))
    def cm(f):
        value=round(f*100,3)
        return f'{value:.3f}'.rstrip('0').rstrip('.') if value else '0'
    for obj in sorted(group.children,key=lambda item:item.name):
        mesh=obj.data
        transform=group.matrix_world.inverted() @ obj.matrix_world
        assert transform.determinant()>0,obj.name
        mesh.calc_loop_triangles()
        colours=[' '.join(str(byte(c)) for c in material.diffuse_color[:3]) for material in mesh.materials]
        coords=[' '.join(cm(f) for f in transform @ vertex.co) for vertex in mesh.vertices]
        for face in mesh.loop_triangles:
            i,j,k=face.vertices
            yield ' '.join((colours[face.material_index],coords[i],coords[k],coords[j]))+'\n'

def inspect_master(build):
    bpy.ops.wm.open_mainfile(filepath=str(MASTER),load_ui=False,use_scripts=False)
    assert not bpy.data.libraries
    assert len(bpy.data.meshes)==100
    rows=[]
    for idx in range(50):
        key=f'outlands_yard_{idx:02d}'
        group=bpy.data.objects[key]
        assert len(group.children)==2
        assert group['District']==TOWNS[idx//5]
        raw=''.join(serialized(group)).encode('ascii')
        path=OUTPUT/(key+'.tri')
        if build:path.write_bytes(raw)
        assert raw==path.read_bytes(),key
        rows.append(raw.count(b'\n'))
    print(f'OutlandsYard 50/50 readbacks, {sum(rows)} faces, {min(rows)}..{max(rows)} per district')

def proof(variant):
    # Temporary arrangement for an orthographic proof. Never saved in the master.
    scene=bpy.context.scene
    for idx in range(50):
        group=bpy.data.objects[f'outlands_yard_{idx:02d}']
        for mesh in group.children:mesh.hide_render=idx%5!=variant
        row=idx//5
        group.location=((row%5-2)*23,0,36 if row<5 else 0)
        group.rotation_euler.z=.265
    camera=scene.camera
    camera.location=(0,-209,53)
    camera.rotation_euler=(Vector((0,0,34))-camera.location).to_track_quat('-Z','Y').to_euler()
    camera.data.ortho_scale=118
    scene.render.resolution_x=1160
    scene.render.resolution_y=730
    PROOF.mkdir(exist_ok=True,parents=True)
    scene.render.filepath=str(PROOF/f'quays{variant}.png')
    bpy.ops.render.render(write_still=True)

if __name__=='__main__':
    opts=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
    if '--build' in opts:master()
    if '--build' in opts or '--check' in opts or '--preview' in opts:
        inspect_master('--build' in opts)
        if '--preview' in opts:
            for v in range(5) if '--all' in opts else (2,):
                proof(v)
    else:
        raise SystemExit('Choose --build or --check. Add --preview [--all] for CPU proof sheets.')
