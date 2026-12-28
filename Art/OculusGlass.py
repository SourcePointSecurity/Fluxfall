"""Oculus • Fluxfall orthogonal head-up sights and saddle.

Centimeters. X points towards the barrel, +Y is the right and Z is up.
Bores are empty. The player sees the actual level between the rails.
"""
import sys,math
from pathlib import Path
from math import sin,cos,radians,pi
sys.dont_write_bytecode=True
home=Path(__file__).resolve().parent
target=home.parent/'Content/Models'
labels=('quay','beacon','zenith','shoe')
# Light colored registration cuts stay outside the sight picture.
palette=('101923','1d2a35','344957','647c8c','adc1ca','dddcca','765134','d69e54',
         'ae4335','e37e42','1c6e77','557ab6','acb6d5','648e97','ffa954','55e7fe','85f5be')
gasket,black,hard,steel,alloy,bone,bronze,brass,red,redlite,teal,blue,pearl,cool,amber,cyan,jade=range(len(palette))
signals=(amber,cyan,jade)
tools={}
X=(1,0,0);Y=(0,1,0);Z=(0,0,1)
signs=(-1,1)
def add(a,b):return tuple(x+y for x,y in zip(a,b))
def sub(a,b):return tuple(x-y for x,y in zip(a,b))
def mul(a,b):return tuple(x*b for x in a)
def dot(a,b):return sum(x*y for x,y in zip(a,b))
def cross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def axes(o=(0,0,0),x=X,y=Y,z=Z):
    global A,B,C,D
    A=x;B=y;C=z;D=o
    assert dot(cross(A,B),C)>.999
def start(slot):
    global objects
    objects=tools[labels[slot]]=[]
    axes()
def pose(q):
    x,y,z=q
    return add(D,add(mul(A,x),add(mul(B,y),mul(C,z))))
def poly(m,v):
    q=[tuple(round(c,5) for c in pose(p)) for p in v]
    assert 0<=m<len(palette)
    n=cross(sub(q[1],q[0]),sub(q[2],q[0]))
    assert dot(n,n)>1.e-14,(q,m)
    objects.append((m,q))
def circle(n,offset=0):
    return [(cos((k+offset)*2*pi/n),sin((k+offset)*2*pi/n))for k in range(n)]
def corners(a,b,c):
    return [(a,b-c),(a-c,b),(-a+c,b),(-a,b-c),(-a,-b+c),(-a+c,-b),(a-c,-b),(a,-b+c)]if c else [(a,b),(-a,b),(-a,-b),(a,-b)]
def strip(a,b,col):
    assert len(a)==len(b)
    for i in range(len(a)):poly(col,[a[i-1],a[i],b[i],b[i-1]])
def prism(col,lo,hi,section,lip=0,edge=None,face=None):
    def loop(x,r):return [(x,r*y,r*z)for y,z in section]
    edge=col if edge==None else edge
    if lip:
        assert min(hi-lo,min(math.hypot(y,z)for y,z in section))>2*lip
        y=max(abs(y)for y,z in section)
        z=max(abs(z)for y,z in section)
        left=[(lo,a*(1-lip/y),b*(1-lip/z))for a,b in section]
        right=[(hi,a*(1-lip/y),b*(1-lip/z))for a,b in section]
        inside=loop(lo+lip,1);outside=loop(hi-lip,1)
        strip(left,inside,edge);strip(outside,right,edge)
    else:left=inside=loop(lo,1);right=outside=loop(hi,1)
    strip(inside,outside,col)
    poly(col if face==None else face,left[::-1])
    poly(col,right)
def box(m,p,size,cut=0,b=0,edge=None,face=None):
    global D
    before=D
    D=pose(p)
    w,h,l=mul(size,.5)
    assert cut<min(h,l)
    prism(m,-w,w,corners(h,l,cut),b,edge,face)
    D=before
def stamp(m,x,y,z,w,h,cut=0):
    poly(m,[(x,y+u,z+v)for u,v in reversed(corners(w*.5,h*.5,cut))])
def stud(m,x,y,z,r,thick=.08,n=8,bevel=0,edge=None):
    global D
    before=D;D=pose((x,y,z))
    prism(m,-thick,0,circle(n,.5),0) if r==1 and not bevel else prism(m,-thick,0,[mul(q,r)for q in circle(n,.5)],bevel,edge)
    D=before
def screw(x,y,z,r=.125,m=alloy):
    stud(m,x,y,z,r,.055,8,.012,steel)
    poly(gasket,[(x-.062,y+u*r*.62,z+v*r*.62)for u,v in reversed(circle(6))])
def shell(prof,n=36):
    # Walk clockwise around a section in the axial / radial plane.
    for i,(x,r,m)in enumerate(prof):
        u,v,_=prof[(i+1)%len(prof)]
        strip([(x,r*y,r*z)for y,z in circle(n)],[(u,v*y,v*z)for y,z in circle(n)],m)
def band(x,length,inside,out,m,n=32,lip=.035,edge=steel):
    a=x-length*.5;b=x+length*.5
    if lip:
        assert length>2*lip and out-inside>lip
        shell([(a,out-lip,edge),(a+lip,out,m),(b-lip,out,edge),(b,out-lip,m),(b,inside,m),(a,inside,m)],n)
    else:shell([(a,out,m),(b,out,m),(b,inside,m),(a,inside,m)],n)
def sash(m,x,r0,r1,degrees,width):
    a=radians(degrees)
    e=(cos(a),sin(a));f=(-sin(a),cos(a))
    poly(m,[(x,r*e[0]+t*f[0],r*e[1]+t*f[1])for r,t in [(r0,-width*.5),(r0,width*.5),(r1,width*.5),(r1,-width*.5)]])
def radial(theta,r,axial=0):
    a=radians(theta);v=(0,cos(a),sin(a));t=(0,-sin(a),cos(a))
    axes(add((axial,0,0),mul(v,r)),X,v,t)
def selector(x,y,z,r,m,side,detail=10):
    # Side windage barrel. Negative local X is the visible engraved end.
    axes((x,y,z),mul(Y,-side),mul(X,side),Z)
    stud(black,.24,0,0,r,.54,14,.052,steel)
    stud(m,-.284,0,0,r*.84,.124,12,.025,alloy)
    stud(hard,-.39,0,0,r*.50,.078,12,.018,black)
    stamp(alloy,-.48,0,0,r*.68,r*.14)
    for j in range(detail):sash(black,-.416,r*.56,r*(.8 if j%3==0 else .74),j*360/detail,.061)
    axes()
def squareframe(prof):
    for i,(x,y,z,c,m)in enumerate(prof):
        ox,oy,oz,oc,_=prof[(i+1)%len(prof)]
        strip([(x,u,v)for u,v in corners(y,z,c)],[(ox,u,v)for u,v in corners(oy,oz,oc)],m)
def quay():
    # Quay 2. Broad open reflex window with two interlocking guards.
    start(0)
    squareframe([(-1.31,2.79,2.52,.67,alloy),(-1.20,2.91,2.64,.71,hard),
      (.92,2.9,2.64,.71,steel),(1.11,2.72,2.47,.63,black),(1.11,2.4,2.17,.56,hard),
      (.96,2.31,2.09,.52,gasket),(-1.18,2.29,2.07,.52,bronze),(-1.31,2.41,2.19,.55,black)])
    squareframe([(-1.329,2.56,2.34,.56,redlite),(-1.308,2.56,2.34,.56,redlite),(-1.308,2.49,2.27,.56,redlite),(-1.329,2.49,2.27,.56,redlite)])
    squareframe([(.47,3.01,2.74,.76,red),(.82,3.01,2.74,.76,bronze),(.82,2.82,2.59,.65,red),(.47,2.82,2.59,.65,red)])
    box(hard,(-.05,0,-2.71),(3.22,5.62,.96),.25,.093,steel)
    box(black,(0,0,-3.15),(2.37,2.64,.36),.09,.046,steel)
    box(black,(-1.729,0,-2.82),(.22,3.96,.50),.11,.045,steel)
    for s in signs:
        box(red,(-.12,s*2.862,-1.22),(2.51,.84,3.16),.28,.14,redlite)
        box(black,(-1.37,s*2.87,-1.01),(.28,.61,2.35),.16,.061,steel)
        screw(-1.5,2.86*s,-1.85,.182)
        screw(-1.5,2.86*s,-.14,.166)
        for j in range(5):stamp(steel,-1.521,2.87*s,-.58-.193*j,.31,.074)
        for j in range(4):
            box(black,(-.98+.48*j,s*3.26,-1.53),(.22,.123,.97),.046)
        stamp(amber,-1.35,s*2.68,.81,.116,.35)
        stamp(bone,-1.36,s*2.68,1.19,.13,.13)
        stamp(black,-1.334,s*1.06,2.42,.55,.19)
        stamp(redlite,-1.347,s*1.06,2.42,.38,.082)
        screw(-1.656,2.32*s,-2.71,.159)
        for j in range(4):stamp(bone,-1.851,s*(.9+.25*j),-2.83,.124,.18)
    selector(.10,3.34,-.83,.64,brass,1)
    box(black,(0,-3.17,-.95),(1.39,.64,1.65),.19,.047,hard)
    stamp(amber,-1.853,0,-2.835,.56,.122)
    for j in range(5):stamp(bone,-1.343,(j-2)*.17,2.41,.071,.105)
    for s in signs:box(black,(-.23,s*1.16,2.63),(1.53,.32,.19),.054)

def cradle():
    # Bridge beneath the lens. It ends at exactly Z -3.33.
    box(hard,(0,0,-2.71),(3.63,3.66,.83),.27,.071,steel)
    box(black,(0,0,-3.12),(2.83,2.62,.42),.084,.041,steel)
    for s in signs:
        box(black,(0,s*1.67,-2.14),(2.88,.51,1.73),.12,.06,steel)
        screw(-1.44,s*1.68,-2.26,.155)
        for j in range(3):stamp(alloy,-1.469,s*1.68,-2.54-.09*j,.20,.041)
    box(black,(-1.87,0,-2.87),(.26,1.9,.39),.072,.038,steel)
def beacon():
    # Beacon 4. Impact shroud, index marks and external battery access.
    start(1)
    shell([(-3.18,2.65,steel),(-2.93,2.86,hard),(-1.68,2.86,steel),(-1.36,2.64,black),
           (1.76,2.64,steel),(1.92,2.77,hard),(2.86,2.77,steel),(3.24,2.58,black),
           (3.24,2.20,steel),(3.11,2.09,gasket),(-2.82,2.06,black),(-3.18,2.35,gasket)],32)
    band(-2.24,.66,2.79,2.976,teal,32,.063,cool)
    band(2.44,.49,2.64,2.846,black,32,.047,alloy)
    band(-1.08,.34,2.53,2.76,brass,28,.041,bronze)
    band(.82,.25,2.53,2.731,steel,28,.036,hard)
    band(-3.183,.069,2.36,2.45,cool,32,0)
    for j in range(32):
        a=j*360/32
        sash((cyan if j%8==0 else alloy)if j%2==0 else steel,-3.204,2.476,2.61 if j%4==0 else 2.56,a,.112 if j%4==0 else .063)
    for j in (1,3,5,7):
        a=pi*.25*j
        screw(-3.164,2.54*cos(a),2.54*sin(a),.082,black)
    for j in range(12):
        radial(j*30+15,2.962,-2.235)
        box(black,(0,0,0),(.499,.169,.71),.04)
        box(steel,(0,.102,0),(.26,.084,.44))
    axes()
    cradle()
    for s in signs:
        box(black,(.18,s*2.54,0),(2.50,.94,1.89),.29,.103,steel)
        box(teal,(-.74,s*2.913,.03),(1.422,.57,1.45),.17,.062,cool)
        stamp(hard,-1.468,s*2.98,.04,.245,.86)
        for j in range(3):stamp(alloy,-1.478,s*3.,.29-j*.246,.174,.094)
    selector(.027,3.176,0,.936,brass,1,16)
    axes((0,0,2.79),mul(Z,-1),Y,X)
    stud(black,.32,0,0,1.162,.582,18,.055,steel)
    stud(teal,-.16,0,0,.952,.203,14,.027,cool)
    stamp(bone,-.374,0,.05,.18,1.15)
    axes()
    for k in range(5):stamp(cyan if k<3 else steel,-2.013,-.557+.26*k,-2.925,.14,.13)
def zenith():
    # Zenith 9. Flared objective bell, knurled eyepiece and a locked elevation dial.
    start(2)
    shell([(-5.38,2.75,alloy),(-5.256,2.88,hard),(-3.01,2.88,steel),(-2.48,2.64,black),
           (1.1,2.64,steel),(1.49,2.72,black),(3.18,2.72,blue),(4.23,3.12,hard),
           (5.237,3.12,steel),(5.48,2.91,black),(5.48,2.37,cool),(5.31,2.25,black),
           (-4.601,2.1,gasket),(-4.738,2.203,steel),(-4.868,2.23,black),(-5.38,2.399,gasket)],40)
    band(4.75,.41,3.05,3.207,brass,36,.04,bronze)
    band(2.82,.34,2.67,2.86,steel,32,.055,alloy)
    band(-3.612,.65,2.81,2.98,black,40,.062,steel)
    band(-4.76,.75,2.736,3.034,bronze,40,.062,brass)
    band(-5.388,.059,2.439,2.511,brass,40,0)
    for j in range(40):
        a=9*j+.11
        if j%10:
            sash(steel if j%2 else pearl,-5.397,2.554,2.644 if j%2 else 2.69,a,.043 if j%2 else .079)
        else:
            sash(jade,-5.398,2.53,2.73,a,.19)
            for s in signs:sash(pearl,-5.396,2.55,2.687,a+s*4.58,.054)
    for j in range(24):
        radial(j*15+7.5,3.035,-4.714)
        box(black,(0,0,0),(.55,.126,.472))
        box(steel,(-.02,.077,0),(.43,.043,.105))
    for j in range(10):
        radial(j*36+18,2.761,2.082)
        box(blue,(0,0,0),(.866,.141,.59),.049)
    axes()
    cradle()
    for s in signs:
        box(hard,(.117,s*2.63,.167),(2.6,.951,2.117),.199,.061,steel)
        box(blue,(-.98,s*2.638,.16),(.945,.665,1.59),.097,.063,cool)
        for j in range(2):screw(-1.439,s*2.639,-.31+j*.94,.111)
    selector(.06,3.239,.128,1.06,hard,1,16)
    selector(.058,-3.199,.128,1.05,brass,-1,16)
    axes((-.097,0,2.785),mul(Z,-1),Y,X)
    stud(hard,.365,0,0,1.28,.63,20,.046,steel)
    stud(black,-.24,0,0,1.059,.54,20,.022,brass)
    stud(blue,-.710,0,0,1.223,.406,20,.064,steel)
    stud(black,-1.102,0,0,.914,.074,18,.016,alloy)
    stamp(bone,-1.189,0,.11,.169,1.16)
    axes()
    for j in range(-8,9):
        a=j*19.
        v=math.cos(radians(a));u=math.sin(radians(a))
        axes((-.097-v*1.052,u*1.052,3.29),(v,-u,0),(u,v,0),Z)
        box(brass if not j%3 else alloy,(0,0,0),(.047,.1,.32 if not j%3 else .197))
    axes()
    stamp(amber,-2.009,0,-2.87,.32,.083)
def shoe():
    # Four-laminate skeletal riser, authored around Z0..1 and stretched in Z.
    # X/Y fit the known 2.70 x 2.06 cm bridge before receiver-specific scaling.
    start(3)
    box(hard,(0,0,.061),(2.66,2,.122),.033,.02,steel)
    box(black,(0,0,.937),(2.674,2,.126),.028,.018,steel)
    for s in signs:
        box(black,(s*1.026,0,.50),(.562,1.771,.824),.108,.031,hard)
        box(steel,(0,s*.77,.488),(1.837,.348,.32),.051,.029,hard)
        box(black,(0,s*.929,.489),(1.057,.131,.187),.044)
        box(brass,(0,s*.966,.494),(.624,.101,.064),.02)
        box(steel,(s*1.26,s*.724,.5),(.15,.236,.852),.052,.015,alloy)
        box(hard,(s*1.278,-s*.724,.5),(.149,.236,.853),.052,.015,steel)
    stamp(hard,-1.324,0,.547,.864,.47,.056)
    for j in range(3):stamp(steel,-1.339,0,.435+.103*j,.553,.042)
    for s in signs:stamp(brass,-1.327,s*.523,.55,.084,.507)
def build():
    tools.clear()
    for design in (quay,beacon,zenith,shoe):design()
    return tools
def faces(p):
    for m,q in p:
        for j in range(1,len(q)-1):
            yield m,(q[0],q[j+1],q[j])
def export():
    target.mkdir(parents=True,exist_ok=True)
    for key,obj in build().items():
        lines=[]
        for m,t in faces(obj):
            xyz=tuple(v for p in t for v in p)
            lines.append(('%d %d %d '+' '.join(['%.5f']*9))%(tuple(bytes.fromhex(palette[m]))+xyz))
        (target/('optic_'+key+'.tri')).write_bytes(('\n'.join(lines)+'\n').encode('ascii'))
        print('optic_'+key,len(obj),'panels',len(lines),'triangles')
if __name__=='__main__':export()

