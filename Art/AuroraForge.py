"""Aurora / authored sights, mechanical layers and the common Fluxfall grip."""
from pathlib import Path
from collections import Counter,defaultdict
import math,sys
from math import sin,cos,pi,tau,radians,sqrt
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
ROOT=next(q for q in (HERE,*HERE.parents) if (q/'Content'/'Models'/'rifle_mag.tri').exists())
LEGACY=ROOT/'Content'/'Models'
STAGED=ROOT/'Saved'/'Highline'/'Runtime'/'Content'/'Models'
GLOVE=LEGACY if (LEGACY/'rifle_frame.tri').exists() else STAGED
PHOTOS=HERE
SRC=LEGACY
PALETTE=dict(black='171f2a',void='0b111a',steel='a9b7bf',gun='374658',gray='607183',white='e4dfcb',orange='ff6532',gold='ffb739',ice='37faff',red='ff252e',brass='c38140')
PALETTE={name:tuple(bytes.fromhex(code)) for name,code in PALETTE.items()}
PALETTE.update(graph=PALETTE['gun'],silver=PALETTE['steel'])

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
def data(name,folder=SRC):
    path=folder/(name+'.tri')
    if not path.exists():return []
    return path.read_bytes().splitlines()
def deserialize(rows):
    for row in rows:
        v=row.split()
        yield (tuple(map(int,v[:3])),*(tuple(map(float,v[i:i+3])) for i in (3,9,6)))
def key(row):
    t=row.split()
    return tuple(map(int,t[:3]))+tuple(map(float,t[3:]))
def bounds(rows):
    return [(min(values),max(values)) for values in zip(*(v for _,*tri in rows for v in tri))]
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
def extrusion(mat,verts,a,width,axis=1,draft=1,label='Casting'):
    x0,y0=[sum(v)/len(v) for v in zip(*verts)]
    def p(x,y,q,f):
        x=x0+(x-x0)*f;y=y0+(y-y0)*f
        return [(q,x,y),(x,q,y),(x,y,q)][axis]
    shape(label,mat,[[p(x,y,q,f) for x,y in verts] for q,f in [(a-width/2,1),(a+width/2,draft)]])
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
    pts=[polar(p,r,a+(b-a)*i/n,x,axis) for i in range(n+int(not closed)) for x,r in profile]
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
def bolt(p,normal=Y,r=.39,m='steel'):
    # Recessed dark counterbore, hex head and slot.
    beam('Pocket','black',add(p,mul(normal,-.08)),add(p,mul(normal,.071)),r,None,8)
    beam('Bolt',m,add(p,mul(normal,.061)),add(p,mul(normal,.122)),r*.71,None,6)
    u=X if normal[0]==0 else Y
    panel('Drive','black',add(p,mul(normal,.126)),u,cross(normal,u),r*.78,r*.19,.018,0)
def slant(mat,x,y,z,n,stride,rise,w=.41,angle=24):
    for j in range(n):box(mat,x+j*stride,y,z,w,.082,rise,rot=(angle,0,0),label='Hash')
def scale(mat,x,y,z,count,space,axis=0,w=.1):
    for j in range(count):
        k=.53 if j%4==0 else .28
        if axis==0:box(mat,x,y+j*space,z+k/2,.084,w,k,label='Scale')
        elif axis==1:box(mat,x+j*space,y,z+k/2,w,.084,k,label='Scale')
        else:box(mat,x+j*space,y+k/2,z,w,k,.084,label='Scale')
def number(mat,x,y,z,text,h=.71):
    for j,num in enumerate(text):
        cy=y+(j-(len(text)-1)/2)*h*1.27
        bits=[119,36,93,109,46,107,123,37,127,111][int(num)]
        for k,(a,b,flat) in enumerate([(0,1,1),(-.46,.5,0),(.46,.5,0),(0,0,1),(-.46,-.5,0),(.46,-.5,0),(0,-1,1)]):
            if bits&(1<<k):box(mat,x,cy+a*h,z+b*h,.062,h*(.85 if flat else .17),h*(.175 if flat else .79),label='Digits')
def faceplate(x,y,z,width,height,c,code,h=.57):
    box('steel',x+.36,y,z,1,width+.36,height+.34,.14,label='Widget')
    box('black',x-.12,y,z,.3,width,height,.11,label='Glass')
    number(c,x-.279,y,z,code,h)
    for s in sides:
        bolt((x-.27,y+s*(width*.5-.32),z),(-1,0,0),.19)
def dial(p,r,accent,theta):
    x,y,z=p
    tube('graph',(x+.68,y,z),r*1.04,1.64,0,20)
    arc('steel',p,r,r*.82,.65,20,lip=.12)
    tube('black',(x-.17,y,z),r*.83,.28,0,20)
    for j in range(15):
        a=221-j*18.7
        u=polar(p,r*.69,a,-.317)
        box(accent if j>11 else 'silver',*u,.084,r*(.21 if j%3==0 else .106),.091,rot=(0,0,-a),label='Ticks')
    a=polar(p,r*.61,theta,-.4)
    beam('Needle',accent,(x-.4,y,z),a,.14,.052,5)
    tube('steel',(x-.46,y,z),r*.138,.22,0,8)
def triangles(parts):
    for label,material,pts,polys in parts:
        for f in polys:
            for j in range(1,len(f)-1):yield material,pts[f[0]],pts[f[j]],pts[f[j+1]]

def spine(primary,accent,width,vertical=False):
    # The only shared weapon profiles are the standardized grip and safety interface.
    extrusion('graph',[(-5.2,1.21),(1,1),(1,-2.43),(-1.85,-11.84),(-6.7,-11.32),(-4.86,-3.93)],0,4.05,label='Firing grip')
    for s in sides:
        extrusion('black',[(-4.22,-2),(-.55,-2),(-2.71,-10.62),(-5.86,-10.1)],s*2.04,.29)
        for j in range(7):box('graph',-2.66-.32*j,s*2.22,-3.12-1.09*j,2.76,.24,.52,rot=(9,0,0),label='Finger ridges')
        box('graph',-1.51,s*(width-.38),1.3,6.2,1.16,2.86,.34)
        bolt((-3.51,width*s+s*.18,1.23),mul(Y,s),.48)
        tube('black',(-.11,s*(width+.2),1.15),.98,.54,1,12)
        box(primary,.86,s*(width+.53),1.33,2.91,.53,.72,.14,(12,0,0),'Safety')
        box(accent,1.73,s*(width+.812),1.53,.34,.091,.51,rot=(12,0,0))
        for j in range(3):
            box('silver',-1.53+j*.46,s*(width+.25),2.45+j*.045,.21,.11,.36,rot=(24,0,0))
    wire('graph',[(.65,0,-4.96),(4.64,0,-4.93),(5.23,0,-3.93),(5.11,0,.16)],.45)
    # Actuated trigger is a separate piece.
    box('black',-4.23,0,-11.68,5.76,4.34,1.04,.41)
    if vertical:
        station('graph',[(18.55,0,-6,3.28,7,.63),(20,0,-5.75,4.41,8.6,.61),(23.8,0,-5.44,4.33,9.1,.64),(24.21,0,-5.15,3.68,8.1,.62)],'Front grip')
        box('black',21.3,0,-1.83,7.3,5.01,2.08,.47)
        for s in sides:
            box('black',21.56,s*2.14,-6.1,3.63,.31,6.08,.14,label='Pad')
            for j in range(5):
                box(primary if j==1 else 'steel',21.66,s*2.31,-4.42-.88*j,2.65,.09,.34,rot=(8,0,0))
        box(primary,21.46,0,-10.07,5.91,4.55,1.12,.21)
def shoe(x,w,z=7.51):
    box('graph',x,0,z,4.46,w,1.2,.29)
    box('black',x,0,z+.64,3.84,w+.45,.54,.22)
    for s in sides:
        tube('steel',(x,s*(w*.5+.24),z+.34),.72,.57,1,10)
        bolt((x,s*(w*.5+.54),z+.34),mul(Y,s),.53)
def bead(x,z,accent,y=0):
    box('black',x,y,(z+10.78)*.5,1.15,.69,10.78-z,.16,label='Foresight')
    box(accent,x-.52,y,10.29,.25,.29,.69,.07,label='Tritium')
def trim(m,x,start,n,w,z,tilt=0):
    for i in range(n):
        box(m,x+start*i,0,z,1.03,w,.61,.16,(tilt,0,0),'Mounting rail')
def bumper(x,y,z,w,h,accent,n=6):
    box('black',x,y,z,1.88,w,h,.43,label='Recoil pad')
    for j in range(n):
        box(accent if j==n-2 else 'graph',x-.98,y,z+(j-(n-1)/2)*(h-1)/n,.32,w*.76,.55,.13,label='Bumper')
def side_detail(x,xx,y,z,h,primary,accent):
    for s in sides:
        mid=(x+xx)*.5
        box('black',mid,s*y,z,xx-x,.48,h,.18,label='Recess')
        box(primary,mid,s*(y+.25),z,xx-x-1.15,.43,h-.72,.13,label='Fairing')
        for t in [x+.99,xx-.99]:bolt((t,(y+.46)*s,z),mul(Y,s),.37)
        slant(accent,x+2.11,s*(y+.48),z,3,.84,h*.56,.45)
        box('graph',mid+1.62,s*(y+.49),z,xx-x-8,.11,.96,label='Slot')
        scale('silver',x+6.14,s*(y+.58),z-.25,max(1,int((xx-x-8)/.56)),.56,1)

from functools import lru_cache
def rivet(p,n,m='silver',r=.23):
    beam('Brilliant',m,add(p,mul(n,-.08)),add(p,mul(n,.09)),r,r*.76,7)
def sweep(title,m,path,width,axis=Y):
    # Chamfer and roll a convex profile, in the local XZ plane, about its centroid.
    center=tuple(sum(a)/len(path) for a in zip(*path))
    shape(title,m,[[add(add(center,mul(sub(v,center),k)),mul(axis,d)) for v in path] for d,k in width])
def wing(title,m,poly,y,s,w=.33,d=.94):
    sweep(title,m,[(x,s*y,z) for x,z in poly],[(-.18,1),(w*.75,1),(w,d)],mul(Y,s))
def trimline(name,m,p,q,r=.07,n=6):
    beam(name,m,p,q,r,r,n)
def backlogo(x,z,clr,scale):
    # Two elliptical magneto-optic resonators. Gear motif repeated on the backs and flats.
    for s in sides:
        p=(x-.04*s,s*.51*scale,z)
        arc(clr,p,.72*scale,.52*scale,.31,18)
def slot(x,y,z,s,r,primary='brass'):
    tube('void',(x,s*y,z),r,.23,1,12)
    tube(primary,(x,s*(y+.123),z),r*.75,.08,1,8)
    box('black',x,s*(y+.178),z,r*1.01,.061,r*.27,rot=(-32,0,0))
def louver(x,y,z,s,m,span=.7):
    # Oval vent with narrow burnished edges set into the side fairings.
    dpad('Air intake','void',(x,s*y,z),(-.37,0,.92),mul(Y,s),span,.43,.1,.136)
    box(m,x-.18,s*(y+.05),z-.089,.083,.055,span*.75,rot=(21,0,0),label='Chisel')
def bridge(i,clr):
    # Operator badge is a separate mesh. Only the near mounting points actually touch.
    p=abs(PIN[i][1])
    box('black',-6.15,0,2.59,3.1,4.41,4.16,.37,label='Lock')
    panel('Ensign',clr,(-7,-p-1.05,2.79),X,Z,3.58,4.44,.65,.48)
    box('black',-7.06,-p-1.14,3.12,2.44,.89,3.11,.19)
    if i>=0:
        for z in [1.76,4.31]:
            box('gun',-6.27,-3.22,z,2.17,2.35,.81,.21,label='Badge standoff')
            box('brass',-6.63,-3.48,z,1.76,.28,.83,.103,label='Insulator')
    for s in sides:
        box('steel',-5.76,-p-.47,3+.85*s,1.57,1.49,.65,.14)
def armor(i):
    # Split receiver around the breech. Standoff surfaces end at -4.01 and 7.28.
    m=COAT[i];led=LAMP[i];n=RIGS[i]
    begin(n,'frame');spine(m,'brass',2.49);bridge(i,'steel')
    station('gun',[(-8,0,2.32,4.51,4.72,.64),(-4,0,2.57,5.65,5.32,.76),(4,0,2.6,6.11,5.6,.84),(6.86,0,2.61,6.87,5.95,.83)],'Lower')
    tube('gun',(2.65,0,-.03),.64,2.03,1,10)
    box('black',12,0,.08,13.12,6.12,2.16,.47,label='Bed')
    box('steel',12,0,5.24,13.38,5.71,.74,.23,label='Ramp')
    box(m,10.87,0,6.13,16.32,5.67,1.51,.35,label='Riser')
    panel('Prism rail','gun',(11,0,6.96),X,Y,6.7,4.3,.64,.39,.94)
    for s in sides:
        # Integral attachment bosses on left face, spare plate opposite.
        dpad('Coupler pad','gun',(5,3.38*s,2.55),X,mul(Y,s),5.46,4.92,1.26,.48)
        for x in (3.04,6.9):
            for z in (.91,4.18):
                slot(x,4.02,z,s,.38)
        slant('brass',4.03,4.04*s,2.55,4,.64,1.74,.28,31)
        for k in range(4):
            box('steel',8.7+k*1.54,2.42*s,6.76,.72,.95,.56,.14,label='Locator')
        bolt((6.3,s*2.12,6.87),Z,.35)
        bolt((15.83,s*2.12,6.87),Z,.35)
        # Contour of the backstrap and chip-resistant grip ridges
        for j in range(6):
            x,z=-2.66-j*.32,-3.12-1.09*j
            box('black',x,s*2.326,z,1.87,.054,.39,rot=(9,0,0))
            box(m,x-.72,s*2.37,z-.095,.16,.038,.34,rot=(9,0,0))
def saddle(end=45.685):
    box('black',.5*(end+29.355),0,-2.255,end-29.355,5.36,1.87,.53,label='Forearm block')
    for j in range(7 if end>=44.6 else 5):box('gun',31.28+j*2.1,0,-3.23,.93,5.13,.61,.18)
def magazine(t,i=1):
    d=smooth(.16,.4,t)*(1-smooth(.46,.7,t));h=sin(pi*d)
    if i!=4 and '--classic-load' not in sys.argv:
        pistol=i==5
        f=smooth(.13 if pistol else .25,1,d);a=4*f*(1-f)
        q=(-4.4524,0,-12.437) if pistol else (10.6,0,0)
        dpos=((3.17388565*d if pistol else 0)-(6.8 if pistol else 9.8)*f-2.4*a,
              (26*f if pistol else 31.5)*f+(1.4 if t<.43 else -1.2)*a,
              -(18 if pistol else 27)*d-(6 if pistol else 5)*f)
        rot=(-14*f-4*a,(12 if t<.43 else -12)*a,4*f-9*a)
        return add(dpos,sub(q,spin(q,rot))),rot,True
    return (-4*d-4*h,2*d+(3 if t<.43 else -4)*h+14*d**3,-32*d),(-20*d,(16 if t<.43 else -19)*h,5*d-14*h),d<.96

def serialized(tris):
    for c,a,b,d in tris:
        color=' '.join(str(i) for i in c)
        coords=' '.join(f'{v:.4f}'.rstrip('0').rstrip('.') if abs(v)>=.00005 else '0' for v in a+d+b)
        yield color+' '+coords+'\n'
@lru_cache(None)
def read(k):return list(deserialize(data(k,OUT)))
def assembled(i,kick=0,t=0,full=True,**kw):
    for k,p,r,s in locations(i,kick,t,full,**kw):
        if s:
            for c,a,b,d in read(k):
                yield c,*(add(p,spin(mul(v,s),r)) for v in (a,b,d))
def scratch(x,y,z,s,length,tilt=13):
    for j in range(3):
        box(('steel','black','steel')[j],x+j*.31,s*(y+.009*j),z-j*.041,length*(1-.36*j),.106,.048,rot=(tilt,0,0),label='Enamel chip')
def studs(x,y,z,w,d,s):
    for a in sides:
        for b in sides:bolt((x+a*w,s*y,z+b*d),mul(Y,s),.225)
def tab(m,o,x,y,z,s,n,lum):
    panel('Vent bezel',m,(x,s*y,z),X,Z,n*1.08+1.6,2.8,.32,.47)
    panel('Heat well','void',(x,s*(y+.16),z),X,Z,n*1.08+.56,2.24,.21,.35)
    for j in range(n):
        p=x+1.08*(j-(n-1)/2)
        box(o,p,(y+.29)*s,z,.68,.21,1.74,rot=(13,0,0),label='Vent')
        box(lum if j%3==0 else 'brass',p-.11,(y+.397)*s,z+.52,.68,.029,.24,rot=(13,0,0),label='Vent lip')
    for a in sides:slot(x+(n*.54+.72)*a,y+.005,z,s,.27)
def flute(x,x2,y,z,m,n,s):
    for j in range(n):
        p=mix((x,y*s,z),(x2,y*s,z),j/max(1,n-1))
        box(m,*p,.43,.196,1.05,rot=(-31,0,0),label='Rifle teeth')
def action(i):
    m=COAT[i];c=LAMP[i];n=RIGS[i]
    begin(n,'action')
    station('gun',[(7.48,0,2.57,5.9,2.54,.47),(9.19,0,2.57,6.23,3.18,.44),(15.16,0,2.57,6.39,3.24,.47),(16.66,0,2.57,5.8,2.67,.51)],'Shuttle')
    for s in sides:
        panel('Side slab','steel',(11.91,s*3.14,2.71),X,Z,7.78,2.73,.32,.45)
        panel('Chase','black',(11.9,s*3.33,2.68),X,Z,6.83,1.99,.22,.42)
        if i!=4 or s>0:
            box('brass',11.65,s*3.54,2.63,5.91,.48,1.53,.16)
            flute(10,13.82,3.81,2.67,'black',6,s)
            box(c,14.31,s*3.87,2.64,.31,.27,1.37)
        if s>0:
            tube('gun',(9.65,5.4,2.43),.73,3.22,1,10)
            if i==3:
                beam('Lever','steel',(9.65,6.94,2.43),(9.65,8.97,.83),.56,.83)
                tube('black',(9.65,9.32,.61),1.32,1.87,1,10)
                arc(m,(9.65,9.37,.61),1.43,.95,.64,10,1,lip=.12)
            else:
                box(m,9.43,6.78,2.51,3.57,1.17,1.97,.23)
                slot(9.38,7.4,2.45,1,.59)
    begin(n,'trigger')
    tube('brass',(2.5,0,.5),.58,3.94,1)
    beam('Pull','steel',(2.58,0,.57),(2.08,0,-2.21),.38,.33)
    beam('Lever','black',(2.08,0,-2.21),(2.94,0,-3.59),.355,.31)
    for s in sides:box(m,2.48,s*.29,-2.87,.25,.12,1.41,rot=(-32,0,0))
    tube('black',(3.07,.125,-3.32),.475,1.25,1,10,'Break roller')
    for s in sides:tube('steel',(3.07,.125+s*.64,-3.32),.27,.09,1,8)

A=(0,0,0)
RIGS=('fanlight','tapper','stoker','longspur','cicada','tine')
TIPS=[(x,0,2.5) for x in (68,64,61,79,74,32)]
PIN=[(0,-3.15,0)]*6
SUPPORT=[('cradle',(32,-8.415,-4.86))]*5+[('pair',(-5.88,-7.18,-7.93))]
SUPPORT[1]=('cradle',(32,-8.51,-5.495))
ANGLES=[A]*6
LOADS=[('load',(8.42,-5.18,-11.98))]*5+[('load',(-4.8,-5.8,-15.31))]
LOADS[1]=('load',(8.23,-5.23,-11.98))
LOADS[4]=('box',(12,-14.38,-17.56))
LOADS[5]=('load',(-4.8,-5.68,-15.31))
LAMP=('sky','lemon','amber','lime','turquoise','orchid')
COAT=('jade','brick','oxblood','plum','indigo','porcelain')
PALETTE.update({k:tuple(bytes.fromhex(v)) for k,v in dict(
    brass='c48243',steel='8797a5',silver='d2e2e5',glaze='77cebe',ivory='e5dac2',orange='ef692b',
    jade='227566',brick='ad4534',oxblood='792637',plum='472947',indigo='244793',porcelain='d6d5ca',
    sky='61eeff',lemon='ffe07a',amber='ff9350',lime='afff72',turquoise='50ffb6',orchid='e99aff').items()})
RARE={0:'sunspoke',2:'counterflow',4:'lockwing'}
CODES=['47','48','49','50','51','52']
PIVOTS={
    'fanlight_bow_l':(50,-2.95,2.5),'fanlight_bow_r':(50,2.95,2.5),'fanlight_sunspoke':(57.75,0,2.5),
    'tapper_gauge':(-17.24,0,3),'stoker_coil':(46,0,2.5),'stoker_jaw_l':(51.2,-2.35,2.5),'stoker_jaw_r':(51.2,2.35,2.5),
    'stoker_counterflow':(36,0,2.5),'longspur_loop':(6.04,0,-1.6),'longspur_hammer':(-9,0,4.6),
    'cicada_hub':(49,0,2.5),'cicada_fin_l':(36,-3.65,3.4),'cicada_fin_r':(36,3.65,3.4),
    'tine_fork_l':(20,-1.6,2.5),'tine_fork_r':(20,1.6,2.5)}
Z_BACK=[-19,-16,-17,-21,-18,-9.7]
SLIDES=(4.1,4.9,3.5,4.98,4.5,3.1)
def bevelband(m,p,r,w,d,mode=0):
    arc(m,p,r,r-w,d,20,mode,lip=min(w*.3,d*.25))
def hardware(i):
    m,c=COAT[i],LAMP[i]
    station(m,[(-6.3,0,5.31,5.12,3.04,.59),(-1,0,5.28,6.26,3.46,.71),(4.15,0,5.07,6.13,3.42,.61)],'Closure')
    for s in sides:
        box('gun',10.74,s*2.6,4.84,8.69,1.01,.88,.16,label='Slide track')
        box('gun',10.91,s*2.56,.8,8.73,1.01,1.07,.18,label='Bottom rail')
        box('steel',18.12,s*2.23,2.53,2.21,2.1,6.12,.4,label='Neck')
        wing('Lug',m,[(15.38,.37),(16.04,5.65),(19.01,5.65),(20.17,3.39),(19.21,.41)],3.28,s,.4)
        slot(17.61,3.71,2.91,s,1.17)
        arc(c,(17.61,3.892*s,2.91),.98,.83,.16,16,1,a=25,b=242+i*19)
        box('black',-.33,s*3.042,5.32,4.75,.29,1.72,.17,label='Serial')
        scale('steel',-1.9,s*3.214,4.95,9,.39,1,.13)
        scratch(.32,3.187,6.07,s,.98)
    box('black',14,0,2.6,9.91,4.49,3.94,.28,label='Bolt well')
    box('gun',18,0,3.12,3.13,6.24,4.51,.56,label='Feed throat')
    u=Z_BACK[i]
    if i==5:
        box(m,-8.15,0,3.11,3.51,5.37,5.01,.86,label='Rear gate')
        for s in sides:
            wing('Prong','indigo',[(-8.6,3.2),(-7.96,6),(-3.5,6.65),(-2.41,4.52)],2.61,s)
        tube('gun',(-10,0,3.13),2.34,1.04,0,12)
        arc('steel',(-10.59,0,3.13),2.21,1.84,.26)
        faceplate(-10.66,0,3.11,3.35,1.89,c,'02',.59)
        return
    # An empty tension triangle on the bow, narrow spine on the survey rifle,
    # and knuckled cheek pieces on the plasma and drum frames.
    if i in (0,3):
        station('gun',[(u,0,4,4.51,3.52,.52),(-12,0,4.1,4.14,3.61,.64),(-6.12,0,4,4.65,4.16,.44)],'Beam')
        for s in sides:
            line('brass',(u,s*1.4,-1.8),(-6.4,s*1.4,2.3),.56,10)
            line('black',(u,s*1.4,3.5),(u,s*1.4,-2.38),.77,10)
            wing('Cheek',m,[(u-.3,5.7),(u+1,6.61),(-10.73,6.8),(-9.71,3.67),(-15.11,2.52),(u-.18,2.3)],2.14,s,.67)
            for j in range(6):louver(u+1.44+j*1.06,2.84,4.67,s,'steel',1.63)
            slot(u+.58,2.9,3.5,s,.41)
        box('black',u+.12,0,2.09,1.84,4.56,8.97,.6)
    elif i==1:
        station(m,[(u-.35,0,2.84,6.55,7.21,.91),(-12,0,2.78,6.91,7.32,1.02),(-6.46,0,2.74,5.79,5.21,.79)],'Steam box')
        for s in sides:
            panel('Valve','gun',(-13.23,3.32*s,3.12),X,Z,5,4.67,.47,.63)
            tube('brass',(-13.2,s*3.72,3.18),1.87,.58,1,14)
            slot(-13.2,4.02,3.18,s,1.34,'steel')
            wire('brass',[(-15,s*2.52,.6),(-11,s*3,.6),(-10,s*3.36,1.2),(-8,s*3.06,1.2)],.26)
        arc('brass',(-16.62,0,3),3.3,2.6,.84,24,lip=.15)
        tube('void',(-16.73,0,3),2.71,.42,0,20)
        for j in range(19):
            a=207-13*j
            box(c if j>13 else 'silver',*polar((-16.974,0,3),2.12,a),.16,.49 if j%3 else .71,.12,rot=(0,0,-a))
        arc('brick',(-16.95,0,3),1.69,1.4,.14,7,a=326,b=390)
        return
    else:
        station('gun',[(u,0,2.88,6.81,6.86,.84),(-12,0,2.83,7.61,7.28,.86),(-6.4,0,3.01,5.59,5.42,.73)],'Field box')
        for s in sides:
            wing('Mantle',m,[(u,5.6),(u+.38,6.46),(-9.38,6.51),(-8.33,3.77),(-11,.4),(u,1.17)],3.73,s,.65)
            tab('black','brass',u+3.5,4.46,4,s,4,c)
            for x in [u+.51,-10.97]:slot(x,4.33,1.75,s,.44)
            box('black',u+.7,2.94*s,3.08,2.3,1.52,7.63,.4)
            for j in range(5):
                box('steel',u-.47,3.21*s,1+j*.85,.23,.74,.45)
    panel('Backplate','gun',(u-.55,0,2.9),Y,Z,6.07,7.22,1.55,.89)
    panel('Bezel','brass',(u-1.24,0,2.96),Y,Z,5.64,6.69,.56,.72)
    panel('Rear inset','black',(u-1.53,0,2.96),Y,Z,5.08,6.24,.16,.65)
    if i==0:
        for j in range(8):
            a=45*j+22.5
            p=polar((u-1.65,0,3.62),1.65,a)
            box('jade',*p,.42,1.71,.93,.15,rot=(0,0,-a))
            box(c if j%2 else 'brass',p[0]-.23,p[1],p[2],.07,1.42,.33,rot=(0,0,-a))
        tube('brass',(u-1.7,0,3.62),.77,.51,0,8)
        tube('ivory',(u-1.94,0,3.62),.39,.12,0,8)
    elif i==2:
        for j in range(5):
            y=(j-2)*.81
            box('brass',u-1.71,y,3.43,.39,.67,4.12,.11)
            for k in range(5):box(c if k<4 else 'black',u-1.91,y,2.14+.71*k,.14,.39,.52)
    elif i==3:
        arc('steel',(u-1.67,0,3.62),2.18,1.71,.41,24)
        for j in range(12):
            a=30*j
            box('brass',*polar((u-1.89,0,3.62),1.87,a),.09,.48,.08,rot=(0,0,-a))
        for t in [0,90]:
            box(c,u-1.69,0,3.62,.2,.18,2.87,rot=(0,0,t))
    else:
        for s in sides:
            panel('Insect','indigo',(u-1.76,1.19*s,3.8),Y,Z,1.91,3.88,.63,.66)
            for j in range(4):
                box(c if j<3 else 'orange',u-2.1,1.12*s,2.47+j*.82,.15,1.31,.35,rot=(0,0,-22*s))
    faceplate(u-1.95,0,.65,4.01,1.41,c,CODES[i],.47)

def stockmag(i):
    n=RIGS[i];m=COAT[i];c=LAMP[i]
    begin(n,'mag')
    if i!=5:
        station('black',[(7.58,0,-3.18,4.13,4.82,.51),(10.6,0,-3.22,4.54,5.01,.62),(13.41,0,-3.18,4.21,4.95,.55)],'Follower')
        shape('Curve','gun',[[(x,y,z)for x,y in rounded(mx,0,6.04,4.26,.56)]for z,mx in [(-16.78,12.33),(-12,11.22),(-8,10.84),(-3,10.64)]])
        box(m,12.42,0,-17.04,7.69,4.72,1.74,.42,label='Shock pad')
        box('black',12.42,0,-17.99,7.97,4.61,.76,.17)
        for s in sides:
            wing('Counter','black',[(9.74,-4.71),(11.98,-4.72),(13.52,-14.61),(11.22,-14.68)],2.18,s,.27)
            for j in range(7):
                box(c if j<2 else 'brass',10.99+j*.198,s*2.46,-5.68-j*1.31,1.26,.13,.53,rot=(6,0,0))
            for j in range(3):box('steel',12.61-j*.203,2.21*s,-15.7+j*.56,5.28,.31,.21)
            box('ivory',12.36,s*2.41,-17.09,5,.14,.54)
    else:
        station('black',[(-7.38,0,-12.96,4.31,1.9,.32),(-6.46,0,-12.81,4.92,2.3,.44),(-1.14,0,-12.81,4.52,2.24,.47)],'Boot')
        box(m,-4.46,0,-14.33,6.81,4.78,1.88,.41)
        box('gun',-4.44,0,-15.23,6.54,4.46,1.1,.18)
        box('gun',-3.62,0,-8.93,3.37,3.15,7.01,.57,(-14,0,0),'Insert')
        for s in sides:
            slant('black',-6.32,s*2.41,-14.4,4,.83,1.07,.49)
            tube(c,(-7.84,.85*s,-14.29),.34,.31,0,8)

def irons(i):
    c=LAMP[i];m=COAT[i]
    begin(RIGS[i],'iron')
    x=(-4.4,-2.3,-4.1,-5.2,-4.9,-3)[i]
    box('black',x,0,6.76,4.77,4.25,1.15,.23)
    shoe(x,4.51,7.34)
    if i in (0,3):
        count=8 if i==0 else 22
        arc('gun',(x,0,11),3.48,2.55,3.71,count,lip=.26)
        arc(m,(x-1.77,0,11),3.68,2.48,.68,count,lip=.16)
        arc('brass',(x-2.114,0,11),3.41,2.81,.22,count)
        arc('void',(x-2.11,0,11),2.8,2.35,.32,count)
        for j in range(12):
            a=j*30
            box('ivory' if j%3 else c,*polar((x-2.3,0,11),2.56,a),.12,.27 if j%3 else .65,.097,rot=(0,0,-a))
        for s in sides:
            tube('gun',(x,3.59*s,11),1.31,1.12,1,14)
            slot(x,4.15,11,s,.9)
    elif i==4:
        for s in sides:
            panel('Wing',m,(x,2.24*s,10.5),X,(0,.23*s,1),3.44,5.46,.91)
            box('orange',x-1.81,2.19*s,10.53,.31,.85,3.82,.12,rot=(0,0,14*s))
            box(c,x-1.99,2.25*s,10.94,.31,1.13,.29)
            for j in range(4):
                box('orange' if j==2 else 'steel',x,s*(2.47+j*.199),9.73+j*.84,1.74,.24,.36,rot=(0,0,13*s))
        faceplate(x-1.54,0,8.27,4.22,1.33,c,'51',.47)
    else:
        for s in sides:
            w=1.95+i*.09
            dpad('Gate',m,(x,s*w,9.49),Z,mul(X,-1),4.2,2.15,2.23,.28)
            tube('black',(x-1.1,s*w,10.45),.87,.39,0,14)
            for j in range(1+(i==2)):
                box(c,x-1.31,s*w,10.45-.52*j,.26,1,.31 if i==2 else .61,.06)
            bolt((x-1.18,s*w,8.77),(-1,0,0),.31)
            # Channel the bright front and sides into the same upright locks.
            dpad('Gate cassette','gun',(x,s*(w+1.072),9.83),Z,mul(Y,s),2.99,1.55,.18,.27)
            for j in range(4):
                box(c if j==i%4 else 'steel',x,s*(w+1.184),8.97+j*.55,.91,.08,.21,rot=(-14,0,0))
    q=(62.51,53.78,55.81,65.38,61.9,29.78)[i]
    foot=(4.42,5.21,4.51,4.1,4.41,3.93)[i]
    station('gun',[(q-1.34,0,foot*.5+4,2.6,8.42-foot,.29),(q+1.17,0,foot*.5+4,2.57,8.43-foot,.31)])
    box('black',q,0,8.99,1.72,1.48,2.53,.15)
    box(c,q-.92,0,9.84,.41,.65,.81,.12)
    for s in sides:
        box(m,q,s*1.15,8.34,1.6,.56,2.24,.23,rot=(0,0,11*s))
        rivet((q-.83,s*1.16,8.5),(-1,0,0))

def fore(i,end=42):
    # Hand-contact flats and the mounting rail are common to the glove rig.
    m=COAT[i];c=LAMP[i]
    station('gun',[(17.72,0,2.48,6.55,5.44,.48),(21.34,0,2.32,6.39,6.32,.64),
        (26.24,0,2.4,4.86,5.46,.91),(end,0,2.4,4.93,5.43,.88)],'Cradle')
    if i!=1:
        saddle(41.82 if i==2 else 42.85 if i==4 else 45.685)
        box("black",35.52,0,-.77,11.54,4.91,1.81,.19)
        for s in sides:
            panel('Grip sleeve',m,(34.17,s*2.37,1.8),X,Z,14.3,4.05,.34,.59)
            for j in range(6):
                x=29.38+1.85*j
                box('black',x,s*2.58,1.91,.81,.29,3.4,.13,rot=(-19,0,0))
                box('steel' if j%2 else c,x-.36,s*2.677,2.9,.56,.17,.48,rot=(-19,0,0))
    for s in sides:
        wing('Flash coat',m,[(19.18,4.39),(20.4,-.39),(24.02,-.45),(27.12,2.01),(25.31,5.07)],2.86,s,.28)
        slot(22.74,3.1,2.13,s,1.44)
        for j in range(5):
            a=j*33-55
            rivet(polar((22.74,3.218*s,2.13),1.29,a,axis=1),mul(Y,s),r=.14)
        scratch(23.02,3.12,4.39,s,1.14)
    for j in range(3+i):
        box('black',21.18+1.47*j,0,5.47,1.09,4.92,.62,.16,label='Tooth')
    box(m,25.1,0,4.92,13.26,3.68,.81,.24)
def tip(i,start,r,bore=.84):
    x=TIPS[i][0];m=COAT[i];c=LAMP[i]
    arc('black',((x+start)*.5,0,2.5),r-.24,bore,x-start,20)
    arc('steel',(x-.59,0,2.5),r+.18,bore+.11,1.15,20,lip=.18)
    arc('brass',(x-1.24,0,2.5),r+.23,r-.28,.36,20)
    count=[6,4,3,5,7,2][i]
    for j in range(count):
        a=360*j/count
        arc(m,(x-3.28,0,2.5),r+.16,r-.41,3.68,6,0,a+5,a+360/count-5,.14)
        arc(c,(x-4.32,0,2.5),r+.21,r+.09,.23,6,0,a+10,a+360/count-10)
    bevelband('gun',(x-5.71,0,2.5),r+.34,.78,1.42)

def fanlight():
    fore(0,44)
    # The split nock is suspended in twin grooves. Outer limbs work like folding rulers.
    tube('black',(52,0,2.5),1.74,24.4,0,14)
    tip(0,59,2.32,.94)
    # Forward race. Segments underneath the guide rails support the optional rose window.
    for sign in (-1,1):
        arc('gun',(57.75,0,2.5),4.54,1.61,1.33,9,0,270+sign*39-18,270+sign*39+18,.17)
        bolt((57.06,2.29*sign,-.36),(-1,0,0),.47)
    for s in sides:
        box('brass',49.13,s*2.44,2.5,14.48,1.18,2.31,.39)
        tube('gun',(50,s*2.95,2.5),1.93,5.17,2,12)
        arc('jade',(50,s*2.95,5.04),1.96,1.21,.56,16,2)
        bolt((50,s*2.95,5.068),Z,.69)
        line('silver',(30,s*1.11,5.23),(59,s*1.11,5.23),.43,8)
    for s in sides:
        begin('fanlight','bow_l' if s<0 else 'bow_r')
        def limb(mat,z,depth,poly):
            extrusion(mat,[(x,s*y)for x,y in poly],z,depth,2,.971,'Glass limb')
        limb('black',2.5,3.01,[(52,3),(49,2.5),(38,13),(36,18.4),(40,19),(49,11)])
        limb('jade',3.96,.38,[(51,4),(48,4),(38,14),(37,18),(40,17),(49,10)])
        limb('glaze',3.1,1.11,[(37,17),(39,20),(50,23),(52,21),(43,17)])
        limb('brass',4.1,.44,[(50,5),(48,7),(40,14.9),(44,13)])
        wire('brass',[(49,s*5,2.5),(40,s*12.9,2.5),(37.44,s*17.21,2.5),(44,s*21.3,2.5),(51,s*22.12,2.5)],.31,8)
        for j in range(4):
            x=47.2-2.22*j
            box('black',x,s*(7.25+2.52*j),4.18,1.86,1.67,.47,.16,rot=(0,30*s,0))
            box('sky',x,s*(7.25+2.52*j),4.43,1.25,.45,.19,.09,rot=(0,30*s,0))
        for x,y,r in [(38.2,17.69,2.58),(50.8,22.12,2.07)]:
            tube('gun',(x,s*y,2.5),r,4,2,16)
            arc('brass',(x,s*y,4.57),r+.14,r-.45,.32,16,2)
            arc('sky',(x,s*y,4.59),r-.71,r-.98,.36,14,2)
            tube("gun",(x,s*y,4.57),.94,.53,2,10)
            bolt((x,s*y,4.83),Z,.68)
        # Closed-loop glass guide carried with the moving arm.
        line('sky',(38.1,s*17.77,1.07),(51,s*21.98,1.07),.13)
    begin('fanlight','nock')
    box('gun',43.72,0,5.44,4.5,3.33,1.48,.23)
    box('jade',43.72,0,6.13,3.19,3.14,.64,.23)
    tube('sky',(44,0,5.89),.41,20.89,0,8)
    beam('Bodkin','ivory',(53.7,0,5.89),(57.9,0,5.89),.73,.07,6)
    for s in sides:
        box('brass',42.21,s*1.15,6.62,3.72,.42,1.23,.2,rot=(0,31*s,0))
    begin('fanlight','sunspoke')
    # Eight radial celadon shutters around a clear opening in front of the grip.
    # The charged dart passes through the window with clearance at the top.
    arc('brass',(57.75,0,2.5),4.97,4.44,1.21,32)
    for j in range(8):
        a=j*45
        arc('jade',(57.75,0,2.5),5.82,4.74,1.44,5,0,a+3,a+42,.11)
        arc('glaze',(57.,0,2.5),5.62,4.9,.21,4,0,a+8,a+39)
        box('sky',*polar((56.87,0,2.5),5.01,a+13),.21,1.33,.22,rot=(0,0,-a-13))

def tapper():
    fore(1,48)
    tube('black',(52,0,2.5),2.45,16,0,12)
    tip(1,54,3.31,1.83)
    # Two rounded pressure tanks with rear valves and saddle straps.
    for s in sides:
        tube('brick',(47,4.43*s,2.75),2.15,15.84,0,14)
        for x in [40,51.6]:
            arc('gun',(x,s*4.43,2.75),2.41,1.91,1.91,16,lip=.23)
            arc('brass',(x,s*4.43,2.75),2.45,2.31,.71)
        beam('Dome','brick',(54.85,s*4.43,2.75),(56.62,s*4.43,2.75),2.14,1.23,14)
        tube('steel',(39.2,4.43*s,2.75),2.27,.88,0,14)
        tube('black',(38.73,4.43*s,2.75),1.91,.58,0,14)
        arc('lemon',(38.44,4.43*s,2.75),1.67,1.3,.21,16)
        bolt((38.43,4.43*s,2.75),(-1,0,0),.91)
        slant('gun',43.7,s*6.54,2.8,5,1.24,2.11,.54,19)
        for j in range(4):
            a=radians(45+90*j)
            bolt((38.73,s*4.43+1.91*cos(a),2.75+1.91*sin(a)),(-1,0,0),.24)
        wire('brass',[(55,s*4.45,2.84),(58,s*4.45,2.84),(58,s*2.1,1.44)],.34,8)
        box('gun',33,s*2.13,.06,19.82,.91,1.86,.22)
    begin('tapper','pump')
    station('brick',[(28.3,0,-1.64,5.97,3.57,.38),(30.14,0,-1.73,6.17,4.15,.54),
        (39.42,0,-1.74,6.06,4.31,.61),(42.73,0,-1.57,5.86,3.96,.59)],'Slide cradle')
    for j in range(7):
        x=30.17+1.77*j
        box('black',x,0,-3.74,.85,5.37,.74,.13)
        for s in sides:
            box('gun',x,s*3,-1.95,1.0,.51,3.22,.14,rot=(9,0,0))
    box('brass',29.12,0,-2.5,1.51,6.5,2.86,.33)
    begin('tapper','pistons')
    tube("brass",(29.63,0,1.86),.57,6,1,10)
    for s in sides:
        tube('steel',(34,2.99*s,1.86),.64,14.2,0,10)
        for k in range(4):tube('brass',(30+k*1.21,2.99*s,1.86),.84,.66,0,10)
        tube('lemon',(29,2.99*s,1.86),.87,.42,0,10)
    begin('tapper','gauge')
    tube('brass',(-17.26,0,3),.49,.87,0,14)
    box('lemon',-17.26,1.02,3,.28,2.71,.21,.072)
    bolt((-17.65,0,3),(-1,0,0),.34)
def stoker():
    fore(2,42)
    tube('void',(48,0,2.5),1.87,18,0,16)
    tip(2,53,2.38,1.13)
    for s in sides:
        wire('brass',[(21,s*2.13,4.35),(23,s*3.58,5.58),(30,s*3.79,5.79),(37,s*2.89,5.46),(41.18,s*2.32,4.2)],.42,8)
        wire('black',[(20,s*2.43,4.36),(24,s*3.58,4.67),(32,s*3.79,4.76),(41,s*2.79,3.81)],.33,8)
        box('oxblood',30,3.53*s,5.29,1.21,1.56,2.42,.19)
        slot(30,4.31,5.3,s,.4,'steel')
        tube('gun',(51.2,s*2.35,2.5),1.61,5.11,2,12)
        bolt((51.2,s*2.35,5.09),Z,.67)
    # Bell bearing. In the Counterflow edition the stationary outer rim also
    # captures the helical guard, leaving the two moving paths distinct.
    arc('gun',(42.07,0,2.5),4.53,1.81,.91,20,lip=.23)
    arc('brass',(41.77,0,2.5),4.59,4.28,.21,20)
    begin('stoker','coil')
    for x in [42.79,48.19]:
        arc('gun',(x,0,2.5),3.66,2.1,1.34,16,lip=.18)
        arc('amber',(x,0,2.5),3.78,3.41,.3)
    for j in range(4):
        path=[polar((43,0,2.5),3.21,90*j+k*16,k*.48) for k in range(12)]
        wire('brass',path,.53,7)
    for s in sides:
        begin('stoker','jaw_l' if s<0 else 'jaw_r')
        wing('Jaw','oxblood',[(50.4,.14),(51,5.42),(54.3,5.96),(60.7,4.17),(60.87,-.12),(53,-.64)],3.44,s,1.37)
        box('black',51.2,3.19*s,2.51,3.61,2.1,4.41,.49)
        panel('Cutter','brass',(56.91,4.78*s,2.32),X,Z,6.39,4.17,.46,.51)
        for j in range(4):
            box('void',54.83+j*1.37,5*s,2.63,.71,.23,2.75,rot=(-11,0,0))
            box('amber',54.83+j*1.37,5.11*s,2.63,.42,.14,2.2,rot=(-11,0,0))
        tube('brass',(60.38,4.43*s,2.51),1.65,1.21,0,12)
        tube('amber',(60.83,4.43*s,2.51),1.12,.27,0,12)
    begin('stoker','counterflow')
    # Opposite-handed brass helix, kept clear of the hand and the fixed support.
    for j in range(4):
        path=[polar((43.1,0,2.5),4.42,90*j-k*13,k*.45)for k in range(12)]
        wire('oxblood',path,.6,7)
        wire('amber',[polar((43.11,0,2.5),4.9,90*j-k*13,k*.45)for k in range(12)],.19,5)
    for x in [42.93,48.37]:
        arc('brass',(x,0,2.5),4.89,4.12,.84,20,lip=.14)
        for j in range(6):box('amber',*polar((x-.49,0,2.5),4.48,60*j),.25,.43,.97,rot=(0,0,-60*j))
def longspur():
    fore(3)
    tube('black',(56.0,0,2.5),1.69,33,0,8)
    tip(3,70,2.11,.69)
    for s in sides:
        wing('Forearm','plum',[(33.34,2.26),(37.11,4.91),(56.47,4.52),(63.19,2.08),(45.29,-.62),(35.4,.22)],2.67,s,.87)
        wire('brass',[(37.6,3.54*s,3.98),(51,3.54*s,3.84),(58,3.54*s,2.99)],.15)
        for j in range(6):
            x=41+2.71*j
            box('brass',x,3.57*s,2.1,1.11,.13,1.08,rot=(45,0,0))
            box('black',x,3.66*s,2.1,.63,.08,.69,rot=(45,0,0))
        slot(37.55,3.49,2.11,s,.68)
    box('black',47,0,1.38,18.72,5.68,2.77,.36)
    for j in range(3):
        x=57.72+j*5.15
        tube('gun',(x,0,2.5),1.98,1.31,0,10)
        arc('brass',(x,0,2.5),2.14,1.79,.61,16)
    tube('brass',(6.04,0,-1.6),.87,5.36,1,14)
    # Lever pivots ahead of the trigger guard. Asymmetric loop below hand clearance.
    # Upper breech carrier runs in this slotted, asymmetric saddle.
    box('gun',11.81,3.12,5.36,6.31,1.19,1.73,.26,label='Carrier saddle')
    for x in (9.23,14.29):
        tube('brass',(x,3.62,5.65),.36,1.41,1,10)
        bolt((x,4.34,5.65),Y,.25)
    begin('longspur','loop')
    arc('gun',(6.04,0,-1.6),1.21,.65,5.38,16,1)
    for s in sides:
        p=[(6.04,2.01*s,-1.6),(5.71,3.43*s,-5.62),(4.31,3.76*s,-10.44),
            (2.43,3.76*s,-14.03),(-4.51,3.76*s,-15.63),(-7.62,3.76*s,-14.87)]
        wire('brass',p,.43,10)
        line('plum',(1.9,3.76*s,-14.11),(-4.27,3.76*s,-15.53),.61,10)
        slot(6.04,2.8,-1.6,s,.71)
    tube('gun',(-7.62,0,-14.87),.77,7.71,1,10)
    begin('longspur','hammer')
    slot(-9,2.72,4.6,1,.61)
    tube('black',(-9,0,4.6),1.03,5.41,1,12)
    box('brass',-9.83,0,5.79,1.86,1.51,3.15,.18,rot=(32,0,0))
    box('gun',-11.14,0,7,2.51,2.14,.97,.19)
    for j in range(5):box('silver',-12+.41*j,0,7.52,.14,1.93,.21)
    begin('longspur','lifter')
    panel('Elevator','gun',(13,3.95,5.37),X,Y,6.73,1.44,.87,.24)
    for x in (11.2,13.7):
        beam('Cam follower','gun',(x,2.13,4.79),(x,3.76,5.51),.31,.32,10)
    tube('brass',(13,4.19,6.24),.55,5.91,0,12)
    tube('lime',(10.21,4.19,6.24),.59,.51,0,10)

def cicada():
    fore(4)
    tube('black',(56,0,2.5),2.17,26,0,14)
    tip(4,65,2.87,1.12)
    for s in sides:
        box('indigo',30,2.93*s,4.47,20.42,1.68,2.68,.43)
        box('orange',30,3.73*s,4.83,13.69,.28,.81,.12)
        tube('black',(36,3.65*s,3.4),1.43,5.48,2,14)
        bolt((36,3.65*s,6.18),Z,.57)
        line('gun',(40,1.09*s,3.85),(42.61,1.01*s,3.85),.81,10)
        tube('gun',(60,2.7*s,2.5),1.26,13.43,0,12)
        for j in range(4):
            tube('steel',(55.21+j*2.69,2.7*s,2.5),1.37,.71,0,12)
    tube('gun',(42.72,0,2.5),3.16,.99,0,14,'Rotor seat')
    tube('gun',(14,-5.22,2),2.6,5.61,0,14)
    panel('Tape lock','black',(14,-6.63,2),X,Z,6.48,5.48,.83,.56)
    tab('indigo','brass',14,-7.06,2,1,3,'orange')
    # Tall service cassette with a splined take-up reel.
    begin('cicada','mag')
    box('gun',12.5,0,-3,9.43,5.38,5.01,.39)
    station('indigo',[(6.42,0,-9.31,12.03,10.77,.85),(7.34,0,-9.34,13.1,11.35,.97),
        (17.15,0,-9.43,13.15,11.64,.97),(18.13,0,-9.53,12.29,10.07,.86)],'Case')
    for z in [-4.58,-14.69]:box('black',12.34,0,z,12.15,13.51,1.31,.26)
    for s in sides:
        tube('gun',(12.31,s*6.5,-9.76),5.21,.82,1,14)
        arc('steel',(12.31,s*6.94,-9.76),5.1,4.47,.22,14,1)
        for j in range(8):
            a=j*45
            box('orange',*polar((12.31,s*6.945,-9.76),3.15,a,axis=1),2.3,.18,.71,rot=(a,0,0))
        slot(12.31,7.02,-9.76,s,1.71)
    begin('cicada','tape')
    box('black',13.53,-5.86,-2.22,4.17,.64,7.63)
    for j in range(6):
        z=-5.71+j*1.37
        tube('brass',(13.01,-6.06,z),.64,4.36,0,8)
        tube('gun',(11.97,-6.06,z),.71,.66,0,8)
        tube('steel',(14.37,-6.06,z),.69,.36,0,8)
        beam('Slug','orange',(15.16,-6.06,z),(16.24,-6.06,z),.57,.15,8)
    begin('cicada','hub')
    for x in [43.94,52.24]:
        arc('gun',(x,0,2.5),3.94,2.36,1.78,16,lip=.24)
        arc('turquoise',(x-.73,0,2.5),4.06,3.61,.29,16)
    for j in range(8):
        a=j*45
        box('indigo',*polar((48.21,0,2.5),3.41,a),7.92,1.01,1.52,.15,rot=(0,0,-a))
        box('steel',*polar((48.21,0,2.5),3.87,a),5.28,.38,1.04,rot=(0,0,-a))
    for s in sides:
        begin('cicada','fin_l' if s<0 else 'fin_r')
        tube('brass',(36,s*3.65,4.62),1.61,2.14,2,12)
        line("indigo",(36,3.65*s,4.27),(39,7.87*s,4.11),.46,8)
        for j in range(2):
            y=4.11+2.33*j; z=4.77-j*.74
            points=[(36.2,y),(39.2,y+1.01),(47.2-4*j,y+2.25),(56.24-5*j,y+2.51),(50.71-4*j,y+.81)]
            def shell(m,off,depth):
                extrusion(m,[(u,s*v)for u,v in points],z+off,depth,2,.9,'Dragonfly wing')
            shell('brass',0,.48)
            shell('glaze',.26,.18)
            a=[(u,s*v,z+.39)for u,v in points]
            wire('indigo',a+a[:1],.14,6)
            for k in range(4):
                line('turquoise',(40.3+2.21*k,y*s+.93*s,z+.38),(42.21+2.17*k,s*(y+1.43+.18*k),z+.35),.1)
def tine():
    tube('black',(22.39,0,2.5),1.34,9.71,0,12)
    tip(5,24,1.78,.62)
    box('gun',20.26,0,2.55,2.77,5.31,4.84,.49)
    for s in sides:
        tube('brass',(20,s*1.6,2.5),1.41,5.48,2,12)
        bolt((20,s*1.6,5.27),Z,.59)
        tube('steel',(21.2,s*1.63,4.68),.62,6.47,0,10)
    for s in sides:
        begin('tine','fork_l' if s<0 else 'fork_r')
        wing('Fork','porcelain',[(19.66,2.4),(20.71,.31),(29.13,-.46),(31.83,.82),(31.61,4.32),(25.51,5.8),(21.16,5.2)],2.62,s,1.81)
        wire('brass',[(20.22,s*2.94,2.63),(22.44,s*3.61,4.24),(28.51,s*3.61,3.78),(31.33,s*3.14,2.71)],.44,8)
        panel('Tone well','indigo',(25.51,s*4.37,2.68),X,Z,8.02,3.1,.38,.78)
        for j in range(5):
            box('void',22.72+j*1.39,s*4.59,2.71,.93,.31,2.36,rot=(16,0,0))
            box('orchid',22.72+j*1.39,s*4.8,2.71,.49,.16,1.61,rot=(16,0,0))
        tube('brass',(30.91,s*3.33,2.52),1.26,1.5,0,12)
        tube('orchid',(31.54,s*3.33,2.52),.87,.53,0,12)
        slot(20.23,4.41,2.44,s,1.06)
    begin('tine','bridge')
    box('indigo',22.96,0,5.42,6.11,3.16,1.33,.41)
    for j in range(4):box('orchid',21.51+j*1.13,0,6.08,.51,2.71,.3)
    for s in sides:
        slot(23.42,1.59,5.47,s,.54)
        tube('steel',(25.81,s*.84,5.31),.59,4.01,0,10)
def resume(i,suffix):
    global active,transform
    active=library[RIGS[i]+'_'+suffix]
    transform=lambda p:p

def checkering(x,y,z,w,h,n,mat,phi=0):
    # A slanted diamond-key relief pad, readable from the firing shoulder.
    for j in range(n):
        p=x+w*((j+.5)/n-.5)
        box(mat,p,y,z,w/n*.44,h,.09,rot=(0,phi,0),label='Engraved key')
def medal(x,z,r,metal,lamp,offset=0):
    tube('black',(x,0,z),r,.44,2,18,'Recess')
    arc(metal,(x,0,z+.24),r,r*.82,.18,20,2)
    arc('steel',(x,0,z+.249),r*.74,r*.68,.12,18,2)
    for q in range(8):
        a=45*q+offset
        p=polar((x,0,z+.247),r*.438,a,0,2)
        box(lamp if q in (0,4)else metal,*p,r*(.72 if q%2==0 else .51),r*.225,.14,.052,(0,a,0),'Compass petal')
    bolt((x,0,z+.31),Z,r*.31,metal)

def raised(i):
    # The player sees the rear-most 12 cm in hip and reload views. Change both
    # the outline of the upper receiver and the read of the instrument cluster.
    m,c=COAT[i],LAMP[i];u=Z_BACK[i]
    if i==0:
        panel('Celadon saddle','gun',(-14.42,0,6.08),X,Y,9.87,4.14,1.28,.69)
        panel('Brass leaf','brass',(-15.44,0,6.71),X,Y,6.49,3.59,.31,1.22)
        panel('Sage leaf',m,(-15.21,0,6.87),X,Y,6.53,3.11,.21,1.12)
        medal(-16,6.98,1.42,'brass',c,22.5)
        for s in sides:
            wire('glaze',[(-14.55,s*.97,6.99),(-13.82,s*.97,7.01),(-12.77,s*.22,7.04)],.091)
            line('brass',(-18.41,2.25*s,6.38),(-11.41,2.41*s,6.65),.13)
            box('brass',-12.05,2.83*s,6.11,3.35,.14,.28,rot=(4,0,0),label='Gold leaf')
            for j in range(5):box('glaze',-15.81+j*.41,2.83*s,2.97,.24,.14,.53,rot=(42,0,0),label='Fletching')
        checkering(-11.31,0,6.745,1.53,2.84,4,'steel')
    if i==1:
        # Manifold lid and external armored siphons.
        box('gun',-12.32,0,6.51,7.69,4.72,.82,.33,label='Manifold')
        panel('Number plate','brass',(-12.31,0,6.91),X,Y,6.57,3.49,.27,.53)
        panel('Inset','black',(-12.3,0,7.03),X,Y,5.62,2.97,.24,.4)
        for j in range(7):
            x=-14.44+j*.71
            box('brick' if j>4 else 'steel',x,0,7.16,.44,2.22,.21,.08,label='Manometer bars')
            box(c if j>4 else 'brass',x,0,7.27,.43,.62,.07)
        for s in sides:
            for x in (-15.12,-9.43):bolt((x,1.73*s,6.93),Z,.355)
            wire('brass',[(-15.71,s*2.4,5.44),(-15.07,s*3.16,6.63),(-11.02,s*3.14,6.7),(-8.14,s*2.56,4.59)],.31,9)
            tube('black',(-12.42,s*3.14,6.66),.48,2.62,0,10)
            for j in range(5):tube('steel',(-13.31+.46*j,s*3.14,6.66),.53,.16,0,10)
            for a in (15,76):bolt(polar((-17.05,0,3),2.95,a if s>0 else 180-a),(-1,0,0),.229)
            # Relay hazard bars on the pressure tanks.
            scratch(48.21,6.55,2.46,s,2.11)
            for j in range(4):
                box('brass',42.26+j*1.24,s*4.43,4.87,.5,1.33,.17,rot=(0,21*s,0))
        number('silver',-16.965,0,4.12,'02',.295)
    if i==2:
        box('void',-12.36,0,6.35,8.84,4.91,1.26,.3,label='Fuse well')
        for s in sides:
            line('brass',(-16.14,s*1.11,6.97),(-8.61,s*1.11,6.57),.41,9)
            for j in range(6):
                x=-15.48+j*1.11
                tube('oxblood',(x,1.14*s,6.93),.71,.87,0,10)
                arc(c,(x,1.14*s,6.93),.75,.61,.21,12)
            for x in (-16.21,-9.08):
                box('steel',x,1.19*s,6.87,.78,2.02,1.44,.24,label='Ferrule')
                bolt((x,1.19*s,7.57),Z,.28)
            for j in range(4):
                line('steel',(-16.26+j*.46,3.93*s,6.51),(-16.25+j*.46,3.93*s,6.18),.11)
        checkering(-12.72,0,7.01,6.81,.73,14,'steel')
    if i==3:
        station('brass',[(u-.12,0,5.89,4.11,.8,.15),(-18.31,0,6.29,4.12,1.28,.22),
                         (-15.34,0,6.19,4.18,.87,.18),(-14,0,5.95,4.11,.56,.17)],'Crest')
        panel('Target saddle','black',(-17.81,0,6.71),X,Y,5.6,3.79,.68,.85)
        medal(-18.29,7.09,1.56,'brass',c)
        for s in sides:
            bolt((-15.88,s*1.27,7.06),Z,.31,'brass')
            for j in range(4):
                a=-19.21+j*1.04
                arc('brass',(a,2.83*s,6.2),.652,.53,.077,8,1,182,357)
                box(c,a,2.83*s,6.13,.156,.14,.16,rot=(45,0,0))
        for j in range(2):
            x=-14.12+j*.58
            tube('black',(x,0,5.89),.36,3.92,1,10)
    if i==4:
        # Twin ram-air scoops with amber lips and ladder markings.
        box('black',-13.11,0,6.41,9.41,5.62,.95,.3,label='Exhaust nest')
        for s in sides:
            station(m,[(-17.81,1.52*s,6.74,2.48,2.49,.41),(-16.17,1.52*s,6.91,2.51,2.7,.36),
                       (-9.44,1.35*s,6.02,2.44,1.17,.31)],'Ram-air')
            panel('Intake lip','orange',(-17.85,1.52*s,6.72),Y,Z,2.29,2.21,.24,.38)
            panel('Intake well','void',(-18.01,1.52*s,6.73),Y,Z,1.98,1.81,.16,.27)
            for j in range(4):
                box('steel',-18.14,1.52*s,6.12+j*.385,.15,1.56,.19,rot=(11,0,0))
            line('orange',(-16.89,s*2.3,7.95),(-10.86,s*2.34,6.8),.15)
            for j in range(5):
                box(c if j==0 else 'gun',-15.8+j*.98,s*1.43,8.182-j*.229,.54,1.12,.23,rot=(-13,8*s,0))
            scratch(-12.42,4.39,1.31,s,1.48)
    if i==5:
        # Ceramic tuning fork with dual resonators behind the sights.
        panel('Stud pocket','indigo',(-7.69,0,5.59),X,Y,5.26,4.63,1.28,.68)
        panel('Iris mount','brass',(-8.29,0,6.19),X,Y,3.86,4.38,.58,1.08)
        medal(-8.67,6.51,1.62,'indigo',c,45)
        for s in sides:
            tube('indigo',(-8.85,2.56*s,3.86),.57,3.26,0,14)
            arc('brass',(-10.49,2.56*s,3.86),.71,.36,.39,16,lip=.08)
            tube(c,(-10.69,2.56*s,3.86),.364,.17,0,12)
            for j in range(3):
                tube('brass',(-9.58+.52*j,2.56*s,3.86),.68,.16,0,10)
            for j in range(4):
                box('brass',-7.52+j*.81,2.94*s,5.12,.34,.21,1.47,rot=(27,0,0))
            scratch(-6.03,2.97,5.73,s,1.32)
            bolt((-9.68,1.41*s,6.47),Z,.31,'steel')
        for j in range(22):
            a=360*j/22
            a+=(4 if j%2==0 else 1)
            box('brass' if j%2 else 'indigo',*polar((-10.729,0,3.13),2.037,a),.12,.28,.086,rot=(0,0,-a))

def adorn(i):
    m,c=COAT[i],LAMP[i]
    resume(i,'frame')
    raised(i)
    # Keyed lips and etched scale on a common adapter. The underside is shared
    # with the handguard, and the crown stays tangent to the optical shoe.
    for s in sides:
        for j in range(0 if (i==3 and s>0) else 5):
            x=8.81+j*1.09
            box('steel',x,s*2.35,6.88,.43,.87,.5,.085,label='Riser tooth')
        bolt((16.83,s*1.31,6.89),Z,.46)
        bolt((6.44,s*1.31,6.89),Z,.37)
    if i not in (3,5):
        for j in range(8):
            x=18.26+j*.63
            box('steel' if j%3 else 'gun',x,0,5.41,.27,3.17,.57,.093,label='Rib')
    # Extra lugs at the muzzle. Tiny glints alternate with exposed heat wells.
    tx=TIPS[i][0]
    radius=(2.32,3.31,2.38,2.11,2.87,1.78)[i]
    for j in range(8):
        a=j*45+22.5
        p=polar((tx-.0685,0,2.5),radius-.22,a)
        box('black',*p,.137,.286,.47,.047,(0,0,-a),'Vent')
        p=polar((tx-2.1,0,2.5),radius+.141,a)
        box('steel',*p,.61,.17,.45,rot=(0,0,-a),label='Bite')
    if i==0:
        for s in sides:
            resume(i,'bow_l' if s<0 else 'bow_r')
            # Balance vanes form two separated swallows in profile.
            wing('Balance vane','jade',[(39.11,2.46),(45.18,3.18),(51.41,6.5),(50.44,3.39),(42.94,1.46)],20.41,s,.66)
            wire('brass',[(39.4,20.63*s,2.21),(43.28,20.91*s,1.81),(50.64,20.91*s,4.99)],.161)
            line('sky',(44.43,21.07*s,2.53),(49.57,21.07*s,4.81),.131)
            for j in range(6):
                a=60*j
                box('sky' if j==0 else 'brass',*polar((38.2,s*17.69,4.75),2.32,a,axis=2),.48,.17,.191,rot=(0,a,0))
                box('brass',*polar((50.8,s*22.12,4.79),1.81,a,axis=2),.31,.14,.24,rot=(0,a,0))
            # Suspended ribs support the upper face.
            wire('gun',[(38.2,s*17.69,2.14),(38.97,s*21.39,2.5),(45.13,s*22.1,2.11),(50.8,s*22.12,2.16)],.41,9)
        resume(i,'sunspoke')
        for j in range(8):
            a=45*j+23
            box('brass',*polar((57.72,0,2.5),5.84,a),1.56,1.06,.73,.19,(0,0,-a),'Gnomon')
            box('sky',*polar((56.91,0,2.5),5.89,a),.19,.48,.21,rot=(0,0,-a))
    elif i==1:
        # Two long bridged conductors over the steam cylinders.
        for s in sides:
            wire('black',[(25.38,s*2.69,4),(27.88,s*3.57,5.04),(38.11,s*3.71,5.08),(41.33,s*4.31,4.57)],.42,9)
            wire('brass',[(26.53,s*2.81,4.53),(28.85,s*3.81,5.34),(38.1,s*3.9,5.47),(40,s*4.11,4.46)],.184)
            for j in (28.85,34.46,37.38):
                box(m,j,s*3.31,4.93,.82,2.43,1.64,.23)
                bolt((j,3.66*s,5.78),Z,.29)
            for j in range(6):
                tube('gun',(43.89+j,3.63*s,4.64),.229,.93,2,8)
            wing('Discharge shroud',m,[(50.96,-.19),(51.21,.55),(54.11,3.43),(56.9,3.49),(55.23,.03)],3.66,s,.51)
            line(c,(53.64,4.2*s,1.27),(55.13,4.19*s,2.97),.111)
    elif i==2:
        for s in sides:
            resume(i,'jaw_l' if s<0 else 'jaw_r')
            wing('Lateral guard','oxblood',[(52.01,4.34),(53.61,6.91),(59.71,6.73),(60.41,4.53)],3.53,s,1.15)
            for j in range(5):
                box('void',53.91+j*1.21,s*4.76,5.73,.84,.28,1.55,rot=(17,0,0))
                box('amber',53.91+j*1.21,s*4.921,5.41,.48,.21,.74,rot=(17,0,0))
            line('brass',(53.62,s*4.71,6.82),(58.92,s*4.71,6.66),.142)
            arc('brass',(60.72,s*4.43,2.51),1.64,1.24,.34,16)
            for j in range(6):
                a=j*60
                box('void',*polar((60.91,s*4.43,2.51),1.42,a),.13,.267,.33,rot=(0,0,-a))
    elif i==3:
        # Engraved channel and a tri-filar guide.
        for s in sides:
            wing('Guide cheek','plum',[(19.21,2.41),(23.61,3.12),(34.36,4.37),(36.74,5.1),(21.76,5.84)],2.96,s,.5)
            for j in range(7):
                x=22.13+1.46*j
                line('brass',(x-.62,3.51*s,4.71),(x+.17,3.51*s,4.21),.12)
                line('brass',(x+.17,3.51*s,4.21),(x+.91,3.51*s,4.73),.13)
            wire('steel',[(23.73,3.27*s,5.57),(28.89,3.39*s,5.71),(34.21,3.52*s,5.07)],.14)
            for j in range(3):
                bolt((57.72+j*5.15,s*2.17,2.5),mul(Y,s),.41,'brass')
            scratch(46.12,3.54,3.19,s,2.14)
        resume(i,'loop')
        for j in range(8):
            tube('brass',(-7.62,(j-3.5)*.83,-14.87),.87,.27,1,10)
    elif i==4:
        for s in sides:
            line('indigo',(17.33,3.45*s,5.23),(35.86,3.81*s,5.81),.42,8)
            for j in range(5):
                box('steel',23.01+j*2.29,3.49*s,5.61,.83,1.29,1.09,.15,rot=(0,12*s,0))
            for j in range(9):
                x=55.04+j*1.24
                box('orange' if j%3==1 else m,x,3.19*s,3.52,.72,.89,.74,.15)
        resume(i,'mag')
        for s in sides:
            for j in range(8):
                p=polar((12.31,7.08*s,-9.76),4.87,j*45+22.5,axis=1)
                bolt(p,mul(Y,s),.251)
            arc('orange',(12.31,6.974*s,-9.76),2.47,2.33,.21,16,1)
        for s in sides:
            resume(i,'fin_l' if s<0 else 'fin_r')
            line('glaze',(39,8.01*s,4.04),(48,8.7*s,4.61),.26,7)
            for j in range(4):
                a=43.57+j*1.46
                tube('brass',(a,(8.36+j*.11)*s,4.35+j*.094),.346,.58,0,9)
    else:
        # Paired ceramic trusses have their own draw keys and scorched tips.
        for s in sides:
            panel('Veneer','indigo',(12.6,s*2.87,5.81),X,Z,9.97,1.54,.49,.35)
            line('brass',(8.7,3.091*s,5.47),(15.19,3.091*s,5.47),.117)
            for j in range(8):
                box('brass' if j==3 else 'steel',9.42+j*.76,s*3.16,6.04,.29,.17,.49,rot=(31,0,0))
            wing('Extension',m,[(15.99,.42),(16.91,-1.89),(21.74,-2.14),(23.31,-.24),(21.91,.72)],1.9,s,.83)
            slot(19.05,2.72,-.98,s,.68)
        box('gun',16.16,0,-1.33,10.9,4.59,1.51,.36)
        for j in range(5):
            box('indigo',12.21+j*1.34,0,-2.17,.88,4.73,.93,.16)
        for s in sides:
            resume(i,'fork_l' if s<0 else 'fork_r')
            for j in range(5):
                box('brass',22.6+j*1.38,4.58*s,1.36,.48,.23,.28,rot=(16,0,0))
            arc('indigo',(31.64,s*3.33,2.52),1.17,.76,.32,16,lip=.08)
            for j in range(6):
                a=j*60
                box('brass',*polar((31.83,s*3.33,2.52),.97,a),.11,.29,.19,rot=(0,0,-a))
            wing('Crest',m,[(21.93,4.46),(23.6,6.51),(27.81,6.43),(31.54,4.29)],3.27,s,1.19)
            line('indigo',(24.16,s*4.49,5.95),(29.11,s*4.49,5.23),.26,8)
            for j in range(3):
                box('orchid',24.42+j*1.46,s*4.73,5.92-j*.216,.49,.21,.39,rot=(-7,0,0))
            line('indigo',(22.19,s*4.11,.65),(28.71,s*4.09,-.69),.31)
            slot(30.21,4.29,.89,s,.56)
        resume(i,'mag')
        tube('indigo',(-7.18,0,-14.32),.93,4.85,1,10)
        for s in sides:slot(-7.18,2.52,-14.32,s,.68)

def pack(i):
    # Small parts use adjacent swatches from their parent hi-res palette.
    # Keeping one emissive per part permits the runtime to pulse only the lamp.
    for k,parts in library.items():
        if not k.startswith(RIGS[i]+'_'):continue
        suffix=k.split('_',1)[1]
        remap={'graph':'gun'}
        if suffix!='frame':remap.update(void='black',silver='steel',ivory='steel')
        if suffix=='trigger':remap.update(brass='steel');remap[COAT[i]]='black'
        if suffix=='action':remap[COAT[i]]='gun'
        if suffix in ('bow_l','bow_r','iron','loop','tape','hammer'):remap.update(gun='black')
        if suffix in ('bow_l','bow_r','nock','hammer','fin_l','fin_r'):remap.update(steel='brass',ivory='brass')
        if suffix=='bridge':remap.update(steel='brass')
        if suffix=='mag':remap.update(ivory='steel')
        if suffix=='mag' and i==5:remap.update(indigo='gun')
        if suffix in ('sunspoke',):remap.update(glaze='jade')
        if suffix=='frame' and i==0:remap.update(ivory='silver')
        parts[:]=[(t,remap.get(m,m),v,f)for t,m,v,f in parts]

def cassette(i):
    if i not in (0,1,2,3):return
    resume(i,'mag')
    m=COAT[i];c=LAMP[i]
    for s in sides:
        if i==0:
            # Angled jade sabots cradling the light counter.
            wing('Blade',m,[(7.6,-4.16),(8.28,-13.3),(10.86,-16.4),(9.58,-7.33)],2.19,s,.48)
            line('brass',(8.21,2.661*s,-6.46),(9.01,2.661*s,-13.73),.121)
        if i==1:
            tube(m,(8.63,1.38*s,-10.6),1.29,11.81,2,10)
            for z in (-14.43,-6.11):
                tube('steel',(8.63,s*1.38,z),1.39,.71,2,10)
                tube('brass',(8.63,s*1.38,z+.49),1.41,.23,2,10)
        if i==2:
            # The hot cells nest behind the insulated cheek.
            tube(m,(13.71,s*1.37,-10.33),1.17,11.91,2,9)
            for j in range(6):
                x=13.56
                tube('brass',(x,s*1.41,-6.83-j*1.54),1.36,.39,2,9)
                tube(c,(x,s*1.41,-6.42-j*1.54),1.381,.16,2,9)
        if i==3:
            line('brass',(13.1,2.19*s,-5.21),(14.52,2.19*s,-14.91),.16)
            for j in range(4):
                x=9.23+j*.32
                box('brass',x,2.192*s,-6.61-j*1.99,.61,.16,.64,rot=(47,0,0))

def build():
    library.clear()
    for i,mount in enumerate((fanlight,tapper,stoker,longspur,cicada,tine)):
        armor(i);hardware(i);mount();action(i);irons(i)
        if i!=4:stockmag(i)
        adorn(i);cassette(i);pack(i)
def pivot(k):
    return (2.5,0,.5) if k.endswith('_trigger') else PIVOTS.get(k,A)
def around(k,r):
    q=pivot(k)
    return k,sub(q,spin(q,r)),r,1
def locations(i,kick=0,t=0,full=True,pump=0,turn=0,charge=0,heat=0,signal=0,rare=False,iron=True):
    n=RIGS[i]
    yield n+'_frame',A,A,1
    p,r,show=magazine(t,i)
    yield n+'_mag',p,r,int(show)
    yield n+'_action',(-SLIDES[i]*kick,0,0),A,1
    yield around(n+'_trigger',(-12*kick,0,0))
    if iron:yield n+'_iron',A,A,1
    if i==0:
        for s in sides:yield around('fanlight_bow_l' if s<0 else 'fanlight_bow_r',(0,s*(13*charge-7*pump),0))
        yield 'fanlight_nock',(-8*charge+2.9*pump,0,0),A,int(full)
        if rare:yield around('fanlight_sunspoke',(0,0,45*turn+24*signal))
    if i==1:
        yield 'tapper_pump',(-6.4*pump,0,0),A,1
        yield 'tapper_pistons',(-4.2*pump,0,0),A,1
        yield around('tapper_gauge',(0,0,-207+221*charge+13*kick))
    if i==2:
        yield around('stoker_coil',(0,0,turn*90))
        for s in sides:yield around('stoker_jaw_l' if s<0 else 'stoker_jaw_r',(0,s*(12*heat+4*pump),0))
        if rare:yield around('stoker_counterflow',(0,0,-turn*90-18*signal))
    if i==3:
        yield around('longspur_loop',(26*pump,0,0))
        yield around('longspur_hammer',(31*pump,0,0))
        yield 'longspur_lifter',(-1.1*pump,1.3*pump,1.16*pump),A,int(full)
    if i==4:
        yield 'cicada_tape',(0,0,1.37*pump),A,int(show)
        yield around('cicada_hub',(0,0,45*turn))
        if rare:
            for s in sides:yield around('cicada_fin_l' if s<0 else 'cicada_fin_r',(0,s*(26*signal+4*pump),0))
    if i==5:
        for s in sides:yield around('tine_fork_l' if s<0 else 'tine_fork_r',(0,s*(11*pump+5*charge),0))
        yield 'tine_bridge',(-2.4*pump,0,0),A,1
def export():
    OUT.mkdir(parents=True,exist_ok=True);read.cache_clear()
    for name,parts in library.items():
        t=serialized((PALETTE[m],a,b,c) for m,a,b,c in triangles(parts))
        (OUT/(name+'.tri')).write_bytes(''.join(t).encode('ascii'))
    for i,n in enumerate(RIGS):
        for rare in ([False,True] if i in RARE else [False]):
            rows=list(serialized(assembled(i,rare=rare)))
            q=n+'_'+RARE[i] if rare else n
            (OUT/(q+'_preview.tri')).write_bytes(''.join(rows).encode('ascii'))
            print(q,len(rows),'triangles',sum(len(set(m for _,m,*_ in library[k]))for k,*_ in locations(i,rare=rare)),'sections')
if __name__=='__main__':build();export()
