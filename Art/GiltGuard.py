"""Original celestial guild machinery in cm. +X forward, +Z up."""
from pathlib import Path
from math import sin,cos,pi,tau,radians,sqrt
import sys
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/"Content/Models"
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
sides=(-1,1)
def begin(name,suffix):start(name+'_'+suffix)
def station(mat,rows,label='Extrusion'):
    shape(label,mat,[[(x,y,z) for y,z in rounded(y0,z0,dy,dz,ch)] for x,y0,z0,dy,dz,ch in rows])
def box(mat,x,y,z,w,h,d,b=0,rot=(0,0,0),label='Block'):
    def point(v):return add((x,y,z),spin(v,rot))
    if b==0:
        shape(label,mat,[[point((p,t,u)) for t,u in [(-h/2,-d/2),(h/2,-d/2),(h/2,d/2),(-h/2,d/2)]] for p in [-w/2,w/2]])
    else:
        b=min(w*.39,h*.39,d*.39,b)
        shape(label,mat,[[point((p,t,u)) for t,u in rounded(0,0,h-k,d-k,b*.75)] for p,k in [(-w/2,b),(-w/2+b,0),(w/2-b,0),(w/2,b)]])
def cap(poly):
    # Concave profiles must not use naive fan triangles on the nose casting.
    def determinant(a,b,c):
        x,y=poly[a];u,v=poly[b];g,h=poly[c]
        return (u-x)*(h-y)-(v-y)*(g-x)
    ring=list(range(len(poly)))
    sign=1 if sum(determinant(0,i-1,i)for i in ring[2:])>0 else -1
    def side(a,b,c):return sign*determinant(a,b,c)
    if all(side(i-2,i-1,i)>1e-6 for i in ring):return None
    result=[]
    while len(ring)>3:
        for j,c in enumerate(ring):
            a,b=ring[j-2],ring[j-1]
            if side(a,b,c)<1.e-6:continue
            if any(min(side(a,b,q),side(b,c,q),side(c,a,q))>=-1.e-6 for q in ring if q not in (a,b,c)):continue
            result.append((a,b,c));ring.remove(b);break
        else:raise ValueError(poly)
    assert side(*ring)>1.e-6
    return result+[tuple(ring)]
def extrusion(mat,verts,a,width,axis=1,draft=1,label='Casting'):
    x0,y0=[sum(v)/len(v) for v in zip(*verts)]
    def p(x,y,q,f):
        x=x0+(x-x0)*f;y=y0+(y-y0)*f
        return [(q,x,y),(x,q,y),(x,y,q)][axis]
    shape(label,mat,[[p(x,y,q,f) for x,y in verts] for q,f in [(a-width/2,1),(a+width/2,draft)]])
    fan=cap(verts)
    if fan:
        faces=active[-1][3]
        n=len(verts)
        triangles=[]
        for f,offset in zip(faces[:2],(0,n)):
            for q in fan:
                triangles.append(tuple(i+offset for i in (q if f[0]<f[1]else q[::-1])))
        faces[:2]=triangles
def tube(mat,p,r,len_,axis=0,n=12,label='Sleeve'):
    v=mul((X,Y,Z)[axis],len_*.5)
    beam(label,mat,sub(p,v),add(p,v),r,None,n)
def wire(mat,path,r=.14,n=6):
    for a,b in zip(path,path[1:]):beam('Conduit',mat,a,b,r,None,n)
def polar(p,r,t,depth=0,axis=0):
    s,c=sin(radians(t)),cos(radians(t))
    return add(p,((depth,r*c,r*s),(r*c,depth,r*s),(r*c,r*s,depth))[axis])
def arc(mat,p,outer,inside,length,n=16,axis=0,a=0,b=360,lip=0,label='Bearing'):
    # True openings. Only close the two ends on incomplete arcs.
    assert 0<inside<outer and lip<length/2
    closed=b-a==360
    lo,hi=-length/2,length/2
    profile=[(lo,inside),(lo,outer),(hi,outer),(hi,inside)]
    if lip:profile=[(lo,inside),(lo,outer-lip),(lo+lip,outer),(hi-lip,outer),(hi,outer-lip),(hi,inside)]
    m=len(profile)
    pts=[transform(polar(p,r,a+(b-a)*i/n,x,axis)) for i in range(n+int(not closed)) for x,r in profile]
    faces=[]
    for i in range(n):
        j=(i+1)%n if closed else i+1
        for k in range(m):
            t=(k+1)%m
            faces.append((i*m+k,j*m+k,j*m+t,i*m+t))
    if not closed:faces.extend([tuple(range(m)),tuple(reversed(range(n*m,(n+1)*m)))])
    vol=sum(dot(pts[f[0]],cross(pts[f[j]],pts[f[j+1]])) for f in faces for j in range(1,len(f)-1))
    assert abs(vol)>1e-7
    active.append((label,mat,pts,[f if vol>0 else f[::-1] for f in faces]))
def triangles(parts):
    for label,material,pts,polys in parts:
        for f in polys:
            for j in range(1,len(f)-1):yield material,pts[f[0]],pts[f[j]],pts[f[j+1]]



NAMES=('vesper','piledriver','harrier')
TITLE=('Vesper','Piledriver','Harrier')
COLOR=('41f4de','ffb034','ce8bff')
# Carbon, forged base, brushed edge, ceramic, etched brass, primary enamel,
# alternate enamel, hot copper, cable, baked accent, pulse.
PAINT=[
'13192a 283642 758e9a f6e6c7 e5b369 197074 bd3b36 c7774d 442a36 fff0ff ff355c',
'181522 34303a 757984 e2cfaa d6ad62 b53922 ed901e d07742 4c2728 fff0ff ff355c',
'121529 292f53 7285bc e4e6f7 d8a260 6542aa c42f66 b06c4d 392940 fff0ff ff355c']
SWATCH=[dict(zip('pbsiyaurcgl',x.split())) for x in PAINT]
JOINT='belt hull hood iris port thigh thigh calf calf toe toe shoulder shoulder arm arm tool tool fan_l fan_r tab tab'.split()
LOW=(1,2,5,6,7,8,9,10,11,12,13,14,15,16,17,18)
def asset(rank,part,low=False):
    return 'aegisguard_'+NAMES[rank]+'_'+JOINT[part]+('_lo' if low else '')
def hull(m,rows,n=8,title='Tapered chassis'):
    shape(title,m,[[(x+rx*cos((i+.5)*tau/n),y+ry*sin((i+.5)*tau/n),z)for i in range(n)]for z,x,y,rx,ry in rows])
def axle(m,p,r,w,n=10,label='Wheel'):
    tube(m,p,r,w,0,n,label)
def yz(m,t,x=0,w=2,shrink=.86,title='Cheek'):
    extrusion(m,t,x,w,0,shrink,title)
def xz(m,t,y=0,w=2,shrink=.88,title='Vane'):
    extrusion(m,t,y,w,1,shrink,title)
def rivet(x,y,z,r=1):
    axle('p',(x,y,z),r,1,7)
    axle('s',(x+.52,y,z),r*.54,.42,6)
def hashmarks(p,n,spacing,r=0,mat='s',w=3):
    for i in range(n):
        box(mat,p[0],p[1]+i*spacing,p[2],.9,w,6,rot=(0,0,r),label='Serial')
def pulley(p,r,w,n=10):
    tube('p',p,r,w,1,n)
    for q in sides:
        tube('s',add(p,(0,q*w*.46,0)),r*.77,w*.18,1,n)
        tube('y',add(p,(0,q*w*.56,0)),r*.43,w*.11,1,6)
def cable(points,r=.8,mat='c'):
    wire(mat,points,r,6)
    for p in points[1:-1]:tube('s',p,r*1.32,r*1.45,2,6)
def slash(x,y,z,w,h,sign=1,m='i'):
    box(m,x,y,z,1.1,w,h,rot=(0,0,sign*27),label='Warning')
def taper(r,x,y,z,r2,length,n=10,m='a'):
    beam('Knuckle',m,(x,y,z),(x,y,z-length),r,r2,n,pi/n)
def hip(r):
    hull('p',[(-11,0,0,14,18),(-1,0,0,19,27),(11,0,0,16,21)])
    hull('a',[(1,0,0,19,27),(7,0,0,20,28),(9,0,0,17,24)])
    for s in sides:
        box('b',5,s*20,0,22,10,17,2,(0,-s*12,s*8))
        box('p',-6,s*25,-1,13,9,14,1.5)
        for j in range(3):box('s',-10+j*4,s*29,0,1.4,2.7,10)
        box('s',16,s*20,0,4,10,10,1)
        slash(18.4,s*20,0,3,7,s,'y')
        tube('r',(0,s*24,1),4.8,6,1,8)
    box('y',19,0,3,3,17,10,1)
    box('p',20.5,0,3,2,12,7)
    box('g',22,0,3,1,7,2)
    if r==0:
        for s in sides:
            xz('u',[(-20,6),(-10,5),(5,-20),(-19,-39),(-26,-12)],s*23,3)
            xz('y',[(-22,-23),(-7,-14),(2,-16),(-20,-31)],s*24,3)
def chassis(r,lo):
    a,b,c=(r==i for i in range(3))
    W=[29,36,26][r]
    hull('b',[(-35 if lo else -24,0,0,15,21),(-4,2,0,22,W-1),(15,0,0,24,W+2),(26,0,0,17,W-8)],6 if lo else 10)
    box('p',0,0,30,23,24,18)
    if lo:
        for s in sides:
            yz('a' if b else 'i',[(s*5,16),(s*W,20),(s*(W-7),-10),(s*8,-19)],16,15)
        axle('p',(24,0,11),12,12,7)
        axle('l',(31,0,11),7,5,7)
        if b:box('u',0,0,-23,33,52,10)
        return
    # Reaction bus carried down the back. Individual sockets lead to the arms.
    box('p',-16,0,4,20,39,42,3)
    box('a',-25,0,4,12,32,39,3)
    for z in range(-10,18,6):
        box('s',-31,0,z,5,23,2,rot=(-14,0,0),label='Exhaust')
    for s in sides:
        box('y',-24,s*15,3,11,3,27)
        beam('Collar','s',(0,s*(W-15),14),(-2,s*38,17),10.6,8,10)
        cable([(-17,s*23,18),(-30,s*21,7),(-28,s*19,-17),(-11,s*12,-24)],2,'r')
        box('r',-17,s*23,-1,10,8,24,2,(-17,0,s*12))
        axle('g',(-31,s*15,18),2,2,7)
        for k in range(3):
            z=-19+k*6
            yz('s'if k==2 else'p',[(4*s,z),(s*(17+3*k),z+6),(s*(19+3*k),z+11),(4*s,z+6)],18+k,5)
            box('y',21+k,s*13,z+6,1,7,1.4,rot=(0,0,-s*16))
        if a:
            yz('i',[(5*s,18),(s*29,26),(s*34,19),(s*26,8),(s*11,-8),(s*5,-5)],17,15)
            yz('a',[(s*9,6),(s*33,19),(s*26,3),(s*12,-10)],24.8,3)
            yz('y',[(s*11,2),(s*30,15),(s*26,7),(s*11,-4)],26.4,1.8)
            yz('u',[(s*7,15),(s*27,25),(s*31,20),(s*8,10)],24.2,2.1)
            rivet(26.4,s*25,20,1.72)
            box('b',0,s*29,16,27,7,17,2,(0,0,s*25))
        elif b:
            box('a',14,s*23,7,23,27,40,4,(-6,0,s*5))
            box('u',26,s*23,15,8,24,16,1.7)
            box('p',26,s*24,0,6,18,12,1)
            for k in range(3):
                box('s',30,s*24,k*3.7-3,2,16,1.3)
                slash(30,s*(18+5*k),15,2.8,9,s,'p')
            for z in (-9,25):rivet(25,s*28,z,2.45)
            box('y',8,s*27,-15,22,18,7,1)
            axle('s',(13,s*12,-19),5,14,9)
            axle('p',(21,s*12,-19),3.6,3,9)
        else:
            yz('i',[(s*7,8),(s*29,25),(s*34,16),(s*19,-10),(s*11,-13)],16,15)
            yz('a',[(s*8,3),(s*30,18),(s*23,1),(s*13,-12)],23,4)
            yz('g',[(s*13,1),(s*27,13),(s*24,7),(s*12,-4)],25.3,1.3)
            yz('y',[(s*20,-8),(s*33,14),(s*32,4),(s*20,-12)],21,3)
            rivet(24,s*27,20,1.75)
            for z in range(-5,10,5):
                box('p',5,s*26,z,14,4,2,rot=(23,0,0))
        line('s',(0,s*8,21),(1,s*12,42),3,7)
    axle('p',(22,0,11),12.6,13,14)
    axle('y',(28,0,11),11.5,5,12)
    axle('p',(31,0,11),9.7,3,12)
    box('b',16,0,-16,14,12,17,2)
    for t in range(-1,2):box('r',23,3*t,-15,2,1.6,9)
def mask(r,lo):
    if r==0:
        hull('a',[(-18,0,0,10,11),(-7,0,0,17,19),(9,0,0,19,21),(21,-2,0,15,17),(27,-9,0,10,6)],6 if lo else 11)
        for s in sides:
            yz('i',[(s*6,-7),(s*21,6),(s*25,28),(s*17,22),(s*9,13)],8,14)
            if lo:continue
            yz('u',[(s*11,11),(s*22,25),(s*16,27),(s*6,16)],15,3)
            yz('y',[(s*15,6),(s*22,22),(s*21,12),(s*13,0)],15,3)
            yz('i',[(s*6,-6),(s*18,-3),(s*18,-11),(s*10,-20)],9,14)
            for k in range(3):
                box('p',16,s*13,-8-2.34*k,1.8,6,1.15,rot=(0,0,-s*18))
            beam('Tether','r',(-8,s*15,9),(-21,s*19,22),3,1.2,7)
            xz('u',[(-19,24),(-22,18),(-36,9),(-49,11),(-38,16)],s*19,4)
            rivet(16,s*17,14,1.51)
        if not lo:
            box('r',-5,0,21,20,6,6,1)
            yz('y',[(-13,12),(0,26),(13,12),(0,16)],16,4)
            axle('g',(19,0,20),2.52,3,4)
    elif r==1:
        hull('p',[(-19,0,0,13,19),(-14,0,0,20,24),(13,0,0,22,25),(22,-3,0,17,19)],8 if lo else 12)
        box('u',-1,0,16,37,48,13,0 if lo else 3)
        box('a',15,0,12,15,46,8,0 if lo else 2)
        if not lo:
            box('y',5,0,23,26,12,4,1)
            box('s',22,0,13,5,36,4,1)
            hashmarks((24,-13,13),6,5.1,22,'p',2.2)
            for s in sides:
                box('a',5,s*21,-3,25,11,28,2)
                tube('s',(0,s*26,-3),9,7,1,10)
                tube('r',(0,s*30,-3),6,3,1,8)
                box('i',17,s*19,-4,6,7,20,1)
                for z in (-10,4):rivet(21,s*19,z,1.65)
            box('s',9,0,-15,15,27,11,2)
            for k in range(5):box('p',17,k*4.2-8.4,-15,2,2.3,7)
    else:
        hull('a',[(-18,5,0,10,9),(-4,2,0,21,17),(9,-2,0,22,21),(20,-6,0,16,12)],6 if lo else 10)
        xz('i',[(15,15),(-2,28),(-34,32),(-18,15)],0,10)
        for s in sides:
            yz('i',[(0,14),(s*22,24),(s*18,7),(s*10,5)],12,12)
            if lo:continue
            yz('y',[(s*14,10),(s*20,20),(s*19,11),(s*12,5)],18,2)
            xz('b',[(3,12),(-17,12),(-28,22),(-9,21)],s*13,7)
            xz('u',[(6,13),(-14,18),(-35,29),(-34,19),(-8,11)],s*14,4)
            box('s',6,s*15,-6,15,4,14,1,rot=(14,0,s*15))
            slash(14,s*13,-8,3,10,s,'g')
        if not lo:
            yz('i',[(-9,-4),(0,-19),(9,-4)],16,11)
            yz('p',[(-5,-6),(0,-15),(5,-6)],21,3)
            xz('a',[(-12,24),(-32,29),(-26,24)],0,12)
    axle('p',(15,0,0),16,10,9 if lo else 14)

def iris(r):
    axle('p',(0,0,0),15.4,5,16)
    if r==0:
        yz('y',[(0,16),(14,0),(0,-15),(-14,0)],3,5)
        yz('b',[(0,14),(11,0),(0,-13),(-11,0)],6,3)
        yz('l',[(0,12.8),(8.9,0),(0,-12.2),(-8.9,0)],8,3)
        axle('i',(10,0,0),3.22,1.8,5)
        for s in sides:
            yz('l',[(s*10,-3),(s*14,3),(s*12,6)],6,2)
            box('y',5,s*11,-6,3,3,4,rot=(0,0,-s*34))
    elif r==1:
        arc('s',(3,0,0),14,10,6,16,lip=1)
        for t in range(0,360,45):
            box('y',*polar((0,0,0),12,t,6),3.3,4,3,rot=(0,0,-t))
        axle('p',(4,0,0),10.1,6,12)
        axle('l',(8,0,0),8.92,5,12)
        axle('i',(10,0,0),5.36,3.26,8)
        axle('l',(11.6,0,0),3.43,1.95,8)
    else:
        yz('s',[(-17,7),(0,-13),(17,7),(0,10)],2,6)
        yz('p',[(-16,7),(0,-10),(16,7),(0,8)],5,3)
        yz('l',[(-15.5,6.6),(0,-9.8),(15.5,6.6),(0,4.4)],7,3)
        for s in sides:
            box('l',6,s*7,9,4,9,2.13,rot=(0,0,s*9))
        axle('i',(9,0,0),2.96,2.45,4)
def port(r):
    arc('y',(0,0,0),9.8,7.5,6,12,lip=.9)
    axle('p',(1,0,0),7.7,6,12)
    axle('l',(4,0,0),5,3.1,9)
    axle('b',(5.6,0,0),2.36,2,7)
    n=(5,8,3)[r]
    for i in range(n):
        t=360*i/n
        box('l',*polar((0,0,0),6.68,t,4.4),2.35,1.96,2.45,rot=(0,0,-t))
def tab(r):
    box('p',0,0,0,7,7,20,1.43)
    box('y' if r==0 else 'a',4,0,0,4,7.65,15,1.14)
    box('g',6,0,0,2,1.64,9.71)
def link(r,k,lo):
    b=(r==1)
    a=(r==0)
    leg=k in (5,7)
    bottom=k in (7,13)
    j=([10.5,12,15,11],[14,14.5,18,14],[9,10,13.5,10])[r][(5,7,11,13).index(k)]
    if lo:
        hull('b'if leg else'a',[(-33,0,0,j*.65,j*.62),(-9,0,0,j,j),(4,0,0,j*.88,j*.9)],5)
        if k in (11,7):box('i'if not b else'u',j*.74,0,-9,j*.65,1.67*j,14)
        return
    end=-24 if k==13 and b else -32
    taper(j*.82,0,0,1,j*.61,-end+1,8,'p')
    pulley((0,0,0),j*.69,j*1.81,10)
    if not bottom:
        beam('Spar','s',(-j*.53,0,-10),(-j*.59,0,-32),3.4,2.54,7)
        tube('r',(-j*.57,0,-18),4,12,2,8)
    for s in sides:
        beam('Slide','s',(0,s*j*.63,-7),(0,s*j*.52,end),1.65,1.44,7)
        beam('Sheath','r',(0,s*j*.63,-9),(0,s*j*.6,-21),2.15,2.11,7)
    if k==11:
        if b:
            box('a',0,0,-3,32,33,32,3)
            box('u',0,0,10,34,34,11,2.36)
            box('s',15,0,-4,8,32,16,2)
            hashmarks((19,-11,-3),5,5.41,21,'p',2.8)
            box('p',13,0,9,12,22,5)
            for s in sides:tube('b',(1,16*s,-3),9,5,1,9)
        else:
            hull('a',[(-20,1,0,10,j*.65),(-4,0,0,j,j),(10,-2,0,j*.9,j*.86)])
            if a:
                yz('i',[(-15,2),(-12,8),(0,14),(12,8),(15,2),(9,-12),(-9,-12)],9,13)
                yz('u',[(-9,5),(0,10),(9,5),(9,0),(0,4),(-9,0)],16,3)
                axle('y',(17,0,-4),4.25,3,5)
            else:
                xz('i',[(13,6),(0,13),(-18,10),(-8,-9),(10,-14)],0,23)
                box('a',11,0,-4,8,21,13,1.84,(12,0,0))
                hashmarks((15,-5,-4),3,5.2,-24,'g',2.82)
    elif k==5:
        box('b',3,0,-15,1.44*j,1.81*j,22,2.25)
        box('a',j*.92,0,-15,5,1.57*j,18,1.25)
        box('y',j+2,0,-11,3,j,2.1)
        for s in sides:rivet(j+3,s*j*.49,-18)
    else:
        hull('a'if a or b else'i',[(-25,1,0,j*.75,j*.71),(-13,2,0,j*1.04,j),(0,2,0,j,j*.83)],9)
        yz('s'if b else 'i' if a else 'a',[(-j*.83,0),(0,5),(j*.83,0),(j*.7,-14),(0,-25),(-j*.7,-14)],j*.91,7)
        yz('b',[(-j*.65,-6),(0,-2),(j*.65,-6),(0,-16)],j+3,3)
        yz('g'if k==13 else 'y',[(-j*.46,-7),(j*.46,-7),(0,-12)],j+4.5,1.7)
        for s in sides:rivet(j+3,s*j*.57,-1.22,1.35)
        tube('p',(0,0,-24),j*.83,5,2,9)
        tube('y',(0,0,-26),j*.76,1.98,2,9)
        if k==13 and b:
            for s in sides:
                tube('s',(0,s*8,-34),3.65,25,2,8)
                tube('r',(0,s*8,-29),4.13,7,2,8)
            box('p',0,0,-34,9,10,24)
def toe(r):
    w=[20,25,18][r]
    if r==2:
        # Twin retracting talons, side row of violet contact pads.
        box('p',-3,0,-3,20,16,14,1.6)
        for s in sides:
            xz('s',[(-5,-5),(1,4),(9,3),(21,-5),(17,-9),(0,-9)],s*6,7)
            xz('i',[(4,3),(12,0),(22,-8),(18,-10),(12,-6)],s*6,6)
            box('a',7,s*6,2,12,7,5,1.2,(-12,0,0))
            box('g',11,s*6,.96,3,6,1.94,rot=(-22,0,0))
            tube('y',(0,s*9,0),4.2,3,1,7)
        box('b',-10,0,0,12,18,12,2)
        return
    if r==1:
        for s in sides:
            box('u',0,s*12,-2,23,5,11,1)
            for t in range(-1,2):
                box('b',t*6,s*14,-1,2,3,7,rot=(21,0,0))
        box('r',-12,0,-2,11,26,11,1.6)
    if r==0:
        box('a',4,0,3,13,19,7,1.6)
        box('y',5,0,6,8,8,3,rot=(0,45,0))
    box('p',4,0,-7,34,w,6,1.6)
    box('b',0,0,-1,27,w*.98,12,2.1)
    box('s',-9,0,-3,8,w*1.05,7,1.53)
    for s in sides:
        box('u'if r==1 else'i',13,s*w*.23,-1,17,w*.43,10,1.76,(-8,0,0))
        box('r',20,s*w*.23,-1,3,w*.30,3)
        tube('y',(0,s*w*.49,0),4,2,1,7)
def tool(r):
    tube('p',(0,0,-3),10,15,2,10)
    if r==0:
        tube('y',(0,0,-6),11.5,5,2,10)
        tube('l',(0,0,-11),8,6,2,10)
        for s in sides:
            xz('s',[(s*8,-4),(s*14,-3),(s*12,-21),(s*5,-30),(s*5,-18)],0,9)
            xz('u',[(s*9,-6),(s*14,-5),(s*11,-17),(s*8,-18)],0,10)
            box('l',s*8,0,-20,3.2,8.48,13,rot=(s*19,0,0))
        beam('Needle','l',(0,0,-12),(0,0,-28),2.2,1.31,6)
    elif r==1:
        box('b',0,0,-6,28,30,21,3)
        box('a',0,0,-1,32,31,13,2)
        box('u',0,0,-12,33,33,11,2.2)
        box('p',0,0,-18,29,29,7,1.34)
        for s in sides:
            box('l',s*15,0,-13,4,20,4)
            for k in range(-1,2):box('s',k*8.5,s*14,-7,5,6,19,1.21)
        tube('l',(0,0,-21),11,4,2,8)
        tube('p',(0,0,-23),6,2,2,8)
    else:
        tube('s',(0,0,-6),10.47,8,2,8)
        tube('l',(0,0,-12),8.31,6,2,9)
        for t in range(0,360,120):
            a=polar((0,0,-7),9,t,0,2)
            b=polar((0,0,-18),12,t,0,2)
            c=polar((0,0,-26),5,t,0,2)
            beam('Talon','a',a,b,5,3.71,6)
            beam('Hook','i',b,c,4.2,1.32,6)
            beam('Hook light','l',mix(a,b,.4),mix(a,b,.72),4.91,4.56,6)
        beam('Spike','y',(0,0,-9),(0,0,-22),3.4,1.36,6)
def fan(r,lo):
    if r==0:
        # Layered vane and trailing silken guard, inspired by a shuttle loom.
        yz('a',[(-16,8),(0,-12),(8,-6),(9,26),(-9,41)],-3,11)
        yz('u',[(-6,13),(8,23),(10,66),(-2,54)],-2,8)
        yz('i',[(5,15),(16,30),(16,57),(8,49)],-4,7)
        xz('u',[(-3,7),(4,-2),(-4,-48),(-25,-84),(-24,-39)],1,9)
        if not lo:
            yz('y',[(-7,27),(9,53),(10,65),(5,61)],2.48,2.2)
            yz('i',[(-2,25),(3,30),(6,48),(0,41)],2,3)
            yz('u',[(8,28),(20,41),(22,23),(13,11)],-4,6)
            yz('y',[(9,21),(18,35),(18,31),(10,18)],0,2)
            xz('y',[(-16,-42),(-7,-30),(-12,-60),(-25,-83)],7,4)
            axle('p',(0,0,17),12,16)
            axle('y',(8,0,17),9,4,9)
            axle('g',(11,0,17),5,4,5)
            cable([(-5,1,-2),(-23,8,0),(-28,8,17),(-12,2,25)],2)
            for t in range(0,360,60):beam('Bolt','b',polar((9,0,17),7,t),polar((11,0,17),7,t),1,None,6)
    elif r==1:
        box('b',-4,0,1,25,32,34,0 if lo else 3)
        for k in range(2):
            top=53-k*14
            y=k*18-8
            tube('r',(0,y,top*.5),8.96,top,2,7 if lo else 11)
            tube('s',(0,y,top),10.6,11,2,7 if lo else 11)
            if lo:continue
            tube('g',(0,y,top+6),7.88,2,2,10)
            tube('p',(0,y,top+7),6.76,2.4,2,10)
            tube('a',(0,y,top-10),9.92,6,2,10)
            for x in (-4,0,4):
                box('p',9,y+x,top-1,3,2.71,6)
                box('g',10,y+x,top,2,1.17,3.51)
            cable([(-4,y,top-14),(-22,y,top-14),(-22,y,0),(-11,y,0)],2.96,'s')
        if not lo:
            box('a',0,0,14,23,36,13,2.25)
            box('y',11,0,14,5,30,4)
            for z in (-9,-4,1,6):box('s',-16,0,z,5,22,2.81)
    else:
        yz('a',[(-16,-6),(-10,14),(11,31),(27,38),(23,8),(5,-9)],-7,16)
        yz('i',[(1,18),(21,46),(32,55),(21,21),(12,8)],-5,8)
        yz('u',[(10,17),(31,36),(35,35),(17,4)],-7,8)
        yz('s',[(6,6),(33,24),(32,12),(16,-4),(9,-12)],-10,6)
        if not lo:
            yz('a',[(9,25),(26,48),(25,39),(12,17)],0,4)
            yz('y',[(10,17),(28,46),(22,23),(17,17)],3.4,3)
            yz('g',[(14,15),(29,29),(16,11)],0,2)
            yz('u',[(0,3),(26,-9),(13,-12),(5,-8)],-7,9)
            yz('i',[(12,-4),(26,8),(29,7),(14,-9)],-4,4)
            xz('a',[(-16,22),(-49,29),(-67,39),(-37,43),(-12,33)],13,8)
            box('b',-2,0,9,21,17,33,2)
            for t in [0,2,4]:
                box('s',9,0,t*2+10,4,14,2.41)
            for x,rad,y in [(-8,11,0),(-20,6.5,14)]:
                tube('p',(x,y,-8),rad,27,2,11)
                tube('s',(x,y,-19),rad+1.45,8,2,11)
                tube('g',(x,y,-23),rad*.82,3.14,2,11)
                tube('b',(x,y,-24),rad*.5,3.61,2,8)

def distant(r,k):
    # Preserve wing and face cutouts, active tool reach, a planted sole and
    # broad tint separations at the hysteresis threshold.
    if k==1:
        hull('p',[(-38,0,0,17,22),(-23,0,0,16,23),(-12,0,0,23,27)],6)
        box('s',16,0,-24,7,37,6)
        box('y',19,0,-24,5,11,7)
        box('a',-17,0,0,21,35,39)
        for s in sides:
            if r==0:
                yz('a',[(s*8,3),(s*31,14),(s*28,4),(s*11,-9)],24.4,2.4)
                yz('u',[(s*8,16),(s*28,24),(s*29,19),(s*8,11)],24,4)
            if r==1:
                box('u',23,s*23,14,12,23,15)
                box('s',24,s*24,-3,9,22,9)
                hashmarks((29,s*23-5,14),3,5,22,'p',2.71)
            if r==2:
                yz('a',[(s*8,3),(s*30,18),(s*23,1),(s*13,-12)],23,4)
                yz('g',[(s*13,1),(s*27,13),(s*24,7),(s*12,-4)],25.3,1.3)
    elif k==2:
        tube('b',(0,0,-23),12,33,2,7)
        for h in range(2):tube('s',(0,0,-20-h*7),13,3,2,7)
        if r==0:
            yz('y',[(0,16),(14,0),(0,-15),(-14,0)],22,5)
            yz('l',[(0,13),(8,0),(0,-12),(-8,0)],25,4)
            for s in sides:yz('u',[(s*5,11),(s*21,25),(s*16,27)],16,4)
        if r==1:
            axle('s',(20,0,0),14,7,8)
            axle('l',(25,0,0),9.78,5,10)
            box('p',24,0,13,5,32,4)
        if r==2:
            yz('s',[(-17,7),(0,-13),(17,7)],21,5)
            yz('l',[(-15.5,6.6),(0,-9.8),(15.5,6.6),(0,4.4)],24,4)
            for s in sides:xz('u',[(6,13),(-14,18),(-35,29),(-34,19),(-8,11)],s*14,4)
    elif k==9:
        box('p',4,0,-6,33,24 if r==1 else 20,8)
        box('u' if r==1 else 'i',13,0,-1,17,22 if r==1 else 18,9)
        box('b',-2,0,0,15,17,11)
        box('r',21.4,0,0,2,12,2.7)
    elif k==15:
        if r==0:
            tube('y',(0,0,-5),11,8,2,7)
            for s in sides:box('i',s*8,0,-15,6,8,28,rot=(s*10,0,0))
            beam('Needle','l',(0,0,-8),(0,0,-27),6,2.51,6)
        if r==1:
            box('b',0,0,-8,28,28,28)
            box('a',0,0,-1,33,32,12)
            box('u',0,0,-11,33,33,9)
            tube('l',(0,0,-21),11,4,2,7)
            tube('p',(0,0,-23),6,2,2,7)
        if r==2:
            tube('s',(0,0,-6),10,12,2,6)
            tube('l',(0,0,-12),9,6,2,7)
            for t in range(0,360,120):
                beam('Claw','i',polar((0,0,-6),11,t,0,2),polar((0,0,-25),6,t,0,2),5,2,5)
    elif k in (17,18):
        if r==0:
            axle('y',(4,0,17),11,10,7)
            yz('y',[(-7,27),(9,53),(10,65),(5,61)],2.48,3)
        if r==1:
            for j in range(2):
                box('g',9.8,j*18-8,53-j*14,3,12,3)
                box('a',0,j*18-8,43-j*14,21,21,6)
        if r==2:
            xz('a',[(-16,22),(-49,29),(-67,39),(-37,43),(-12,33)],13,8)
            yz('a',[(9,25),(26,48),(25,39),(12,17)],0,5)
            tube('b',(-8,0,-9),11,27,2,6)
    else:
        if k in (7,13):
            yz('b',[(-8,-6),(0,-2),(8,-6),(0,-16)],14,4)
            yz('y',[(-6,-7),(6,-7),(0,-12)],16.6,1.7)
        if k==7:box('s',0,0,-1,17,21,13)
        if k==5:box('a',9,0,-15,9,16,17)
        if k==11 and r==1:box('u',0,0,10,34,34,11)
        if k==13 and r==1:box('s',0,0,-35,19,18,23)
def detail(r,k):
    a,b,c=(r==i for i in range(3))
    if k==1:
        for s in sides:
            # Plated abdominal bellows and raised dorsal service plates.
            cable([(6,s*18,-20),(-4,s*23,-18),(-18,s*24,1)],1.22)
            for z in (-12,-6,0):
                box('p',-31,s*11,z,5,5,4,1)
                axle('g',(-34,s*11,z),1.3,2,6)
            rivet(27,s*19,12,1.32)
            if a:
                beam('Braid','y',(1,s*20,22),(16,s*11,25),2,1.65,7)
                yz('b',[(s*13,24),(s*31,20),(s*20,28)],10,10)
            if c:
                yz('a',[(s*12,24),(s*27,31),(s*28,25),(s*14,20)],1,12)
                box('u',12,s*24,23,8,10,4,1)
            # Inscribed collar.
            box('s',0,s*16,23,21,6,8,1.2)
            box('p',4,s*16,27,8,4,2)
    if k==2:
        tube('p',(0,0,-28),10.6,31,2,11)
        for i in range(3):
            tube('s'if i!=1 else 'y',(0,0,-20-i*5),12.65,2.58,2,10)
        for s in sides:
            beam('Neck strut','r',(-3,s*13,-9),(-5,s*15,-32),1.94,1.35,6)
            if a:
                xz('y',[(3,18),(-11,21),(-17,16),(0,13)],s*13,3)
                axle('s',(-13,s*10,0),6.8,12,10)
                axle('p',(-20,s*10,0),4.58,3,7)
                yz('u',[(s*6,-8),(s*12,-16),(s*8,-19)],17,2)
                tube('y',(0,s*19,5),6,6,1,9)
            if b:
                tube('p',(0,s*30,-3),3.14,5,1,7)
                box('b',-4,s*16,22,24,13,4,1)
                for h in range(-6,8,6):box('r',h,s*16,24,2,12,2)
            if c:
                yz('p',[(s*13,11),(s*20,18),(s*13,15)],20,2)
                box('y',-3,s*17,7,16,3,4,1,(20,0,0))
                tube('p',(-4,s*17,3),6,5,1,9)
                tube('s',(-4,s*19,3),4,4,1,9)
                tube('u',(-4,s*21,3),2.5,3,1,6)
        if c:
            box('g',0,0,24,11,4,2,rot=(-17,0,0))
            box('y',-24,0,13,11,16,4,1)
    if k==2:
        # Separate ocular shroud perimeter pins, no geometry over the active aperture.
        for t in (43,69,111,137,225,315):
            pt=polar((17.5,0,0),15.6,t)
            axle('p',pt,1.6,4,6)
            axle('y',add(pt,(2,0,0)),.9,1.35,6)
        if a:
            for s in sides:
                yz('y',[(s*14,3),(s*21,5),(s*20,-4)],18,3)
                box('s',-10,s*14,4,10,8,13,1.5)
                line('r',(-17,s*9,-3),(-15,s*12,-16),1.66)
    if k==3:
        for t in (-42,-24,24,42):
            box('s'if t<0 else'y',*polar((0,0,0),14,90+t,3),3.7,3,2.1,rot=(0,0,-90-t))
    if k in (5,7,11,13):
        if k==7:
            box('b',-7,0,-14,11,17,21,2)
            for h in (-8,-13,-18):box('s',-13,0,h,3,15,2,rot=(-18,0,0))
            if c:
                for s in sides:xz('a',[(-3,-23),(-21,4),(-23,-9),(-12,-26)],s*7,5)
        elif k==13:
            for s in sides:
                box('p',-2,s*10,-13,11,4,16,1)
                for h in range(-17,-6,4):box('s',-1,s*12,h,7,3,1.36,rot=(18,0,0))
        elif k==11:
            if not b:
                for s in sides:
                    tube('s',(-3,s*12,-3),7.64,5,1,9)
                    tube('a',(-3,s*15,-3),5.82,3,1,8)
                    tube('g',(-3,s*17,-3),2.71,2,1,7)
        elif a:
            for s in sides:box('s',3,s*10,-14,10,2.4,12)
    if k==15 and not b:
        for t in range(0,360,90):
            box('b',*polar((0,0,-5),9.66,t,0,2),3.22,7,5,.84,(0,t,0))
            box('y',*polar((0,0,-5),11.36,t,0,2),1.7,3.85,3.41,rot=(0,t,0))
    if k in (17,18) and a:
        for i in range(3):
            xz('b',[(-9-i,-12-i*9),(-3-i,-7-i*9),(-4-i,-10-i*9),(-11-i,-16-i*9)],6.1,3)
            box('g',-9-i,7,-12-i*9,2.1,1.7,2.1,rot=(45,0,0))
        xz('b',[(-18,7),(-21,-7),(-11,-7),(-4,12)],-4,5)
    if k in (17,18) and b:
        tube('p',(-16,0,-5),11,11,0,11)
        axle('r',(-23,0,-5),9,7,10)
        axle('b',(-26,0,-5),7.37,4,10)
        for t in range(0,360,60):
            box('u',*polar((-27,0,-5),4,t),4,2.77,4,rot=(0,0,-t-18))
    if k in (17,18) and c:
        yz('i',[(5,8),(27,-4),(39,4),(32,-9),(13,-14)],-13,7)
        yz('u',[(5,3),(31,-4),(18,-9)],-8,4)
        for t in range(3):
            box('s',-14,13-t*3,24+t*2,4,5,7,1)
def make():
    for r in range(3):
        for lo in (False,True):
            for k in (LOW if lo else range(21)):
                n=asset(r,k,lo)
                if n in library:continue
                start(n,lambda p:(p[0],-p[1],p[2]) if k==17 else p)
                if k==0:hip(r)
                elif k==1:chassis(r,lo)
                elif k==2:mask(r,lo)
                elif k==3:iris(r)
                elif k==4:port(r)
                elif k in (5,7,11,13):link(r,k,lo)
                elif k==9:
                    if not lo:toe(r)
                elif k==15:
                    if not lo:tool(r)
                elif k in (17,18):fan(r,lo)
                elif k==19:tab(r)
                else:raise AssertionError(k)
                if lo:distant(r,k)
                else:detail(r,k)
def write():
    make()
    OUT.mkdir(parents=True,exist_ok=True)
    text=['// Generated by GiltGuard.py. Body space, two resident tiers.','static constexpr FEntry GiltManifest[]={']
    layout=[];ids={};counts={}
    for r in range(3):
        layout.append('    {')
        for lo in (False,True):
            row=[]
            for k in range(21):
                if lo and k not in LOW:row.append(-1);continue
                n=asset(r,k,lo)
                if n not in ids:
                    ids[n]=len(ids)
                    data=[]
                    for m,a,b,c in triangles(library[n]):
                        assert max(abs(q)for q in a+b+c)<99.99,n
                        color=bytes.fromhex(SWATCH[r][m])
                        data.append(' '.join(map(str,color))+' '+' '.join(format(v,'.3f')for v in a+c+b))
                    (OUT/(n+'.tri')).write_bytes(('\n'.join(data)+'\n').encode())
                    counts[n]=len(data)
                    text.append('    {TEXT("'+n+'"),'+str(len(data))+'},')
                row.append(ids[n])
            print(TITLE[r],lo,sum(counts[asset(r,k,lo)]for k in range(21)if row[k]>=0))
            layout.append('        {'+','.join(map(str,row))+'},')
        layout.append('    },')
    text+=['};','static constexpr int32 GiltRows[3][2][21]={']+layout+['};']
    (HERE.parent/'Source/Flux/AetherParts.inl').write_bytes(('\n'.join(text)+'\n').encode())
if __name__=='__main__':write()
