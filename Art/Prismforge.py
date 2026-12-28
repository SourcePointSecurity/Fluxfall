"""Prismforge - profile tools derived from the project's Glassworks studio."""
from pathlib import Path
from collections import Counter,defaultdict
import math,sys
from math import sin,cos,pi,tau,radians,sqrt
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
ICONS=HERE.parent/'Content'/'Portraits'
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
def triangles(parts):
    for label,material,pts,polys in parts:
        for f in polys:
            for j in range(1,len(f)-1):yield material,pts[f[0]],pts[f[j]],pts[f[j+1]]


A=(0,0,0)
NAMES=['Anchor','Drift','Blink','Still','Lockstep','Tandem','Loom','Pendulum']
LAMPS=['31e5de','ffb444','bb83ff','a8dcff','ff6b69','9ceb74','ff71d9','ff8c43']
BASE=['147b83','db7924','7752b1','3d74b4','b63e4c','538749','a9397b','c85826']
TONE=dict(black='10161d',ink='19222e',steel='63768a',trim='b7a074',white='cbdfde',light='ff2945')
def colors(i,preview=False,gold=False):
    pal=dict(TONE,coat=BASE[i-1])
    if preview:
        pal['light']=LAMPS[i-1]
        if gold:pal['trim']='ffcf67'
    return pal
def asset(i):return 'prism'+str(i)
def drive(p,axis=1,r=.24):
    d=mul((X,Y,Z)[axis],-1)
    beam('Socket','black',sub(p,mul(d,.08)),add(p,mul(d,.04)),r,None,8)
    beam('Nut','trim',add(p,mul(d,.02)),add(p,mul(d,.09)),r*.73,None,6,pi/6)
    box('black',*add(p,mul(d,.093)),.024 if axis==0 else r*.91,.024 if axis==1 else r*.91,.14*r)
def glass(m,p,w,h,t,b=.15,label='Pane'):
    dpad(label,m,p,Y,(-1,0,0),w,h,t,b)
def tile(m,p,w,h,t,b=.15,label='Panel'):
    dpad(label,m,p,X,(0,-1,0),w,h,t,b)
def shoe(i):
    start(asset(i))
    # Datum plane z = -2.90 and two dovetail cheeks.
    box('ink',0,0,-2.764,3.68,3.22,.272,label='Optical foot')
    station('steel',[(-1.85,0,-2.422,3.22,.52,.11),(-1.49,0,-2.375,3.49,.61,.11),
        (1.49,0,-2.375,3.49,.61,.11),(1.85,0,-2.422,3.22,.52,.11)],'Rail')
    box('black',0,0,-2.074,2.52,2.93,.54,.143,label='Lock')
    for s in sides:
        tube('ink',(0,s*1.74,-2.402),.401,.63,1,10)
        tube('trim',(0,s*2.04,-2.402),.28,.21,1,8)
        tube('black',(0,s*2.126,-2.402),.149,.12,1,6)
        box('trim',-.87,s*1.76,-2.413,.60,.139,.159)
        box('coat',.86,s*1.74,-2.411,.54,.18,.21)
    glass('black',(-1.811,0,-2.46),2.72,.47,.19,.08,'Scale')
    for j in range(i):
        box('light',-1.924,(j-(i-1)/2)*.41,-2.467,.069,.22,.21,rot=(0,0,14),label='Pulse code')
def anchor():
    # Nested focusing tube with open optical channel and floating vernier sleeves.
    shoe(1)
    arc('ink',A,2.13,1.72,7.47,20)
    arc('coat',(-1.62,0,0),2.39,2.01,2.29,20,lip=.17)
    arc('steel',(1.5,0,0),2.24,1.93,2.18,16,lip=.19)
    for s in sides:
        arc('black',(3.4*s,0,0),2.49,1.79,1.18,20,lip=.13)
        arc('trim',(3.65*s,0,0),2.526,2.29,.23,20)
        arc('light',(3.917*s,0,0),1.916,1.703,.164,20)
        for j in range(12):
            a=30*j
            box('steel',*polar((s*3.176,0,0),2.458,a),.57,.19,.34,rot=(0,0,-a),label='Knurl')
    for j in range(12):
        a=30*j+15
        box('light' if j%3==1 else 'steel',*polar((-.991,0,0),2.38,a),1.05,.12,.29,rot=(0,0,-a))
        box('black',*polar((1.72,0,0),2.24,a),1.44,.143,.44,rot=(0,0,-a))
    arc('trim',(0,0,0),2.28,1.95,.216,16)
    for j in range(4):
        a=90*j
        box('light',*polar((-3.961,0,0),2.112,a),.078,.39,.14,rot=(0,0,-a),label='Zero')
def drift():
    shoe(2)
    # Split action, reverse-tapering gills. Orange trailing tabs show the direction of travel.
    for s in sides:
        box('steel',.1,s*1.801,-1.809,4.68,.625,.84,.18)
        for j in range(2):
            x=-3.33+j*2.05
            q=(x+1.35,s*(2.13-.11*j),1.88-.68*j)
            extrusion('coat' if not j else 'steel',
                [(x+.93,-1.91),(x+2.41,-1.91),(x+2.94,.97-.44*j),(x+1.29,2.33-.64*j),(x+.54,.88-.64*j)],
                s*(2.14-.105*j),.68,draft=.96,label='Fin')
            # A light seam runs up the back. No straight segment enters the central channel.
            wire('trim',[(x+.95,s*2.42,-1.79),(x+.52,s*2.42,.88-.64*j),(x+1.31,s*2.42,2.29-.64*j)],.121,6)
            beam('Signal','light',(x+.79,s*2.07,-1.38),(x+.46,s*2.07,.84-.6*j),.137,.14,8)
            beam('Fin','black',(x+1.36,s*2.399,1.98-.63*j),(x+2.51,s*2.399,.958-.5*j),.107,.107,5)
            for k in range(3):
                box('ink',x+1.18+.28*k,s*2.489,.38-.22*k,.19,.141,.976,rot=(27,0,0))
        beam('Wingtip','ink',(-3.15,s*1.76,-1.48),(-1.33,s*1.76,-1.85),.361,.39,8)
        glass('light',(-3.174,s*1.76,-1.46),.42,.31,.122,.07)
        beam('Trailing arm','trim',(.45,1.88*s,-1.68),(3.14,s*1.96,-1.21),.238,.14,7)
        tube('ink',(.92,2.12*s,-1.51),.42,.64,1,10)
        tube('light',(.92,2.47*s,-1.51),.2,.23,1,8)
def blink():
    shoe(3)
    # Open horseshoe, two raised sapphire brackets, dual elevation screws.
    arc('ink',(-.36,0,0),2.52,1.786,1.33,24,0,140,400,.17)
    arc('coat',(-.67,0,0),2.574,2.18,.96,24,0,139,401,.11)
    arc('light',(-1.102,0,0),2.141,1.917,.211,24,0,141,399)
    arc('trim',(.309,0,0),2.29,1.762,.33,20,0,138,402,.077)
    for s in sides:
        extrusion('steel',[(-1.47,1.49),(.07,.28),(1.41,1.97),(.87,2.39),(-.99,2.18)],s*2.12,.733,label='Hood')
        beam('Inlay','trim',(-1.477,2.334*s,1.47),(-.90,2.335*s,2.19),.153,.176,6)
        glass('light',(-1.416,s*1.936,1.546),.44,.339,.219,.1)
        box('coat',.85,s*1.801,-1.61,1.43,.69,.862,.19)
        tube('black',(.81,s*2.139,-1.45),.49,.495,1,12)
        tube('steel',(.81,s*2.374,-1.45),.35,.231,1,10)
        drive((.81,-2.49,-1.45),1,.257) if s<0 else tube('trim',(.81,s*2.517,-1.45),.234,.105,1,9)
    for a in (180,216,252,288,324,360):
        box('trim',*polar((-1.178,0,0),2.33,a),.148,.22,.09,rot=(0,0,-a),label='Index')
def still():
    shoe(4)
    # Clipped triangle. The crown flares at the corners to retain a generous clear shaft.
    for s in sides:
        for x in [-1.57,1.41]:
            wire('ink',[(x,1.27*s,-1.92),(x,2.29*s,-1.41),(x,2.29*s,.345),(x,.87*s,2.173),(x,0,2.18)],.289,6)
            if x<0:
                wire('light',[(x-.212,2.291*s,-.712),(x-.212,s*2.29,.347),(x-.212,s*.86,2.173),(x-.212,0,2.178)],.125,6)
        beam('Height','trim',(-1.59,s*1.87,-1.61),(1.69,s*1.87,-1.61),.288,.249,8)
        beam('Beam','steel',(-1.46,s*2.24,.321),(1.41,s*2.24,.321),.291,.25,8)
        extrusion('coat',[(-1.44,-1.55),(1.55,-1.55),(.81,.414),(-.77,.414)],2.188*s,.52,label='Cheek')
        tube('black',(0,2.43*s,-.55),.59,.20,1,12)
        tube('trim',(0,2.554*s,-.55),.395,.14,1,8)
        tube('ink',(0,2.614*s,-.55),.18,.06,1,6)
    box('coat',0,0,2.107,3.37,1.85,.571,.15)
    box('trim',0,0,2.396,1.51,1.93,.333,.126)
    for j in range(4):box('black',.26*j-.421,0,2.543,.124,1.23,.062)
    extrusion('light',[(-.35,2.36),(.35,2.36),(0,1.819)],-1.75,.218,0,label='Triangle')
    arc('black',(0,0,0),2.408,1.898,2.86,9,0,214,326,.17)


def saddle(i):
    start(asset(i))
    # Receiver-side datum y=0. Full-height mask skirts the high shoulder of a rail.
    tile('ink',(0,-.179,0),5.89,3.68,.358,.39,'Receiver foot')
    tile('steel',(0,-.481,0),6.45,3.91,.626,.46,'Skirt')
    tile('black',(0,-.77,0),6.23,3.61,.251,.4)
    for s in sides:
        box('trim',0,-.871,1.79*s,4.37,.243,.183)
        for k in sides:drive((2.7*s,-.898,1.28*k),1,.221)
def lockstep():
    saddle(5)
    # Telescoping clutch inside a flanged impact housing.
    tube('ink',(0,-1.584,0),1.28,7.91,0,16)
    tube('coat',(1.78,-1.584,0),1.45,3.67,0,16)
    p=(-3.922,-1.584,0)
    arc('steel',p,1.402,1.168,.334,16,lip=.074)
    tube('black',p,1.202,.215,0,14)
    arc('light',(-4.021,-1.584,0),.921,.713,.117,16)
    tube('trim',(-4.037,-1.584,0),.482,.115,0,8)
    for k in range(6):
        tube('steel' if k!=3 else 'light',(-3.54+k*.541,-1.584,0),1.37,.289,0,12)
    for x in [.02,3.536]:
        tube('black',(x,-1.584,0),1.53,.362,0,16)
        tube('trim',(x,-1.584,0),1.566,.123,0,16)
    for s in sides:
        tube('steel',(.239,-1.206,s*1.677),.268,6.74,0,9)
        box('coat',1.79,-1.273,s*1.739,2.931,.939,.659,.142)
        box('ink',1.75,-1.737,s*1.69,2.374,.123,.394)
        for j in range(5):
            box('light' if j==2 else 'trim',1.03+j*.396,-1.816,1.69*s,.194,.138,.269,rot=(20,0,0))
    tile('ink',(1.827,-2.954,0),2.82,1.32,.298,.22)
    for j in range(4):
        box('light',1.07+j*.467,-3.105,0,.236,.086,.858,rot=(17,0,0))
def tandem():
    saddle(6)
    for s in sides:
        x=2.02*s
        p=x,-1.542,0
        tube('coat',p,2.001,1.928,1,16)
        arc('steel',(x,-2.396,0),2.03,1.68,.48,16,1,lip=.119)
        arc('light',(x,-2.52,0),1.748,1.502,.33,16,1)
        tube('black',(x,-2.445,0),1.608,.231,1,16)
        for j in range(8):
            path=[]
            for r,t in [(.41,12),(.53,34),(1.536,23),(1.432,4)]:
                a=radians(s*(j*45+t));path.append((x+r*cos(a),r*sin(a)))
            extrusion('steel' if j%2 else 'coat',path,-2.663,.323,1,draft=.94,label='Impeller')
        tube('trim',(x,-2.746,0),.642,.52,1,12)
        tube('ink',(x,-2.94,0),.447,.302,1,8)
        tube('light',(x,-3.043,0),.25,.19,1,8)
        for k in sides:
            box('ink',x,-1.489,k*1.91,1.41,.982,.41,.122)
            box('trim',x,-1.54,k*2.092,.71,.821,.209)
    for s in sides:
        beam('Brace','trim',(-2,-1.58,2.02*s),(2,-1.58,2.02*s),.128,.128,6)
        box('coat',0,-1.38,1.14*s,1.19,.966,1.805,.155)
def loom():
    saddle(7)
    # A shielded light crystal confined between elliptic return paths.
    p=(0,-1.878,0)
    tube('ink',(0,-1.049,0),1.884,1.11,1,16)
    for j in range(2):
        t=(-.34,.34)[j]
        rings=[]
        for k in range(28):
            a=tau*k/28;x,z=3.762*cos(a),1.62*sin(a)
            q=spin((x,-1.57+(.51 if j else -.51)*cos(a),z),(math.degrees(t),0,0))
            rings.append([add(q,spin((cos(a)*r,y,sin(a)*r),(math.degrees(t),0,0))) for r,y in [(-.144,-.171),(.144,-.171),(.144,.171),(-.144,.171)]])
        # Continuous racetrack with beveled stone end caps.
        vs=sum(rings,[]);faces=[]
        for k in range(28):
            for a in range(4):
                v=k*4+a;w=k*4+(a+1)%4
                faces.append((v,w,(w+4)%112,(v+4)%112))
        if sum(dot(vs[f[0]],cross(vs[f[1]],vs[f[2]])) for f in faces)<0:faces=[f[::-1] for f in faces]
        active.append(('Orbit','trim' if j else 'coat',vs,faces))
    for s in sides:
        for t in sides:
            tube('steel',(2.959*s,-1.486,1.18*t),.411,1.837,1,8)
            tube('light',(2.959*s,-2.403,1.18*t),.247,.202,1,6)
        extrusion('coat',[(s*3.94,0),(s*3.06,1.2),(s*2.73,0),(s*3.06,-1.2)],-1.38,.71)
        beam('Brace','trim',(s*1.68,-1.81,.06),(s*2.95,-2.19,.02),.196,.097,7)
    arc('steel',(0,-1.85,0),1.936,1.51,.851,16,1,lip=.132)
    arc('light',(0,-2.258,0),1.727,1.536,.194,16,1)
    shape('Dioptase','coat',[[polar(p,r,j*45.+a,x,1) for j in range(8)] for x,r,a in [(.458,1.321,0),(-.363,1.507,0),(-1.046,.69,22)]])
    shape('Lattice','light',[[polar(p,r,j*90,x,1) for j in range(4)] for x,r in [(-.97,.644),(-1.238,.34)]])
def pendulum():
    saddle(8)
    # Skeletonized balance wheel and comb, offset ruby pallet and pinned escapement.
    x=-1.15
    p=(x,-1.402,0)
    tube('coat',p,2.363,1.619,1,20)
    arc('trim',(x,-2.12,0),2.438,2.14,.673,20,1,lip=.123)
    tube('black',(x,-2.175,0),2.189,.344,1,20)
    arc('steel',(x,-2.473,0),1.863,1.49,.346,16,1)
    for k in range(14):
        a=k*360/14.
        box('light' if k%7==0 else 'steel',*polar((x,-2.463,0),1.912,a,0,1),.412,.344,.33,rot=(a,0,0),label='Crown')
    for j in range(5):
        a=72*j
        beam('Spoke','trim',polar((x,-2.528,0),.27,a,0,1),polar((x,-2.528,0),1.644,a+26,0,1),.171,.112,5)
    tube('coat',(x,-2.569,0),.641,.515,1,12)
    tube('light',(x,-2.896,0),.382,.362,1,10)
    box('coat',2.681,-1.367,0,2.553,1.844,2.61,.357)
    for j in range(5):
        box('steel',1.878+j*.421,-2.294,.082,.26,.375,2.29,rot=(-9,0,0))
        box('light',1.789+j*.421,-2.491,.651,.172,.119,.511,rot=(-9,0,0))
    beam('Lever','trim',(-.271,-2.81,-1.337),(2.589,-2.61,1.389),.199,.176,6)
    tube('black',(2.53,-2.433,1.39),.521,.772,1,10)
    tube('light',(2.53,-2.887,1.39),.284,.405,1,9)
    tube('light',(-.271,-2.843,-1.337),.279,.411,1,8)
def build():
    library.clear()
    for f in (anchor,drift,blink,still,lockstep,tandem,loom,pendulum):f()
def serialized(i):
    palette=colors(i)
    for m,a,b,c in triangles(library[asset(i)]):
        color=' '.join(str(j) for j in bytes.fromhex(palette[m]))
        xyz=' '.join(f'{v:.5f}'.rstrip('0').rstrip('.') if abs(v)>=.000005 else '0' for v in a+c+b)
        yield color+' '+xyz+'\n'
def export():
    OUT.mkdir(exist_ok=True,parents=True)
    for i in range(1,9):
        rows=list(serialized(i));name=asset(i)
        p=[v for _,m,vs,fs in library[name] for v in vs]
        print(name,NAMES[i-1],len(rows),len(set(m for _,m,*_ in library[name])),*(round(f(a),4) for a in zip(*p) for f in (min,max)))
        (OUT/(name+'.tri')).write_bytes(''.join(rows).encode('ascii'))
if __name__=='__main__':build();export()
