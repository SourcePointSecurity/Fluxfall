"""Whitecap studio. Meters expressed as centimeters. +X outward, +Y right, +Z up."""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians,hypot
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
names=('floe','aurora','rift','kites')
titles=('Iceharrow','Quiet Array','Cinderhead','Wind Herald')
theme=(
    '101e31 25435c 047e9e 55cee6 9b5c2f e59e50 def5fa fffaff ffb84a',
    '0d162a 1d3050 364f98 6987cc 786d9a 9ab8d6 e6f4f5 fffaff ffb84a',
    '171422 373241 994332 e06228 6f4848 c67e46 ded1b5 fffaff ffb84a',
    '171c30 273954 be2436 ef4e45 6e4347 d99f41 f6e9c6 fffaff ffb84a')
glows=('48e8ff','75ffce','ff8743','ffcb58')
tags=('ink','deep','paint','edge','clay','metal','glint','lit','key')
def colors(i,preview=False):
    c=dict(zip(tags,theme[i].split()))
    if preview:c['lit']=glows[i]
    return c
def themeof(name):return 1 if name=="white_rib" else names.index(name.split('_')[1])
def filename(i,asset,low=False):return 'white_'+names[i]+'_'+asset+('_lo' if low else '')
def stage(i,asset):
    part(filename(i,asset,low),(0,0,470 if asset=='rotor' else 0))

# Shared polygon and winding conventions inherited from the Undertow export library.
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
def write():
    OUT.mkdir(exist_ok=True,parents=True)
    for key,prims in models.items():
        palette=colors(themeof(key))
        lines=[]
        for mat,a,b,c in tris(prims):
            color=' '.join(str(v) for v in bytes.fromhex(palette[mat]))
            coords=' '.join(f'{v:.3f}'.rstrip('0').rstrip('.') if abs(v)>=.0005 else '0' for v in a+b+c)
            lines.append(f'{color} {coords}\n')
        (OUT/(key+'.tri')).write_bytes(''.join(lines).encode('ascii'))
        print(key,len(lines),len(set(m for _,m,*_ in prims)))

def band(m,y,d,coords,title='Inset',shrink=1):
    x0,z0=map(lambda a:sum(a)/len(a),zip(*coords))
    loft(title,m,[[(x0+(x-x0)*s,k,z0+(z-z0)*s) for x,z in coords] for s,k in [(1,y-d/2),(shrink,y+d/2)]])
def box(m,x,y,z,l,w,h,title='Inset'):
    band(m,y,w,[(x-l/2,z-h/2),(x+l/2,z-h/2),(x+l/2,z+h/2),(x-l/2,z+h/2)],title)

def octo(u,v,w,h,r):
    a=w*.5;b=h*.5
    assert 0<r<min(a,b)
    return [(u+x,v+y) for x,y in [(-a+r,-b),(a-r,-b),(a,-b+r),(a,b-r),(a-r,b),(-a+r,b),(-a,b-r),(-a,-b+r)]]
def side(m,x,y,z,w,d,h,r=0,label='Casting'):
    if not r or low:box(m,x,y,z,w,d,h,label)
    else:band(m,y,d,octo(x,z,w,h,r),label)
def face(m,x,y,z,d,w,h,r=0,label='Cap'):
    if not r or low:box(m,x,y,z,d,w,h,label)
    else:plate(m,x,d,octo(y,z,w,h,r),label)
def crown(m,x,y,z,w,d,h,r,label='Insert'):
    if low:return box(m,x,y,z,w,d,h,label)
    loft(label,m,[[(a,b,z+i*h*.5) for a,b in octo(x,y,w,d,r)] for i in sides])
def spine(m,profile,label,y=0):
    # x, half beam, lower Z, upper Z, bottom bevel and roof bevel
    rings=[]
    for x,w,lo,hi,a,b in profile:
        assert a+b<hi-lo and w>max(a,b),label
        rings.append([(x,y+t,z) for t,z in
          [(-w+a,lo),(w-a,lo),(w,lo+a),(w,hi-b),(w-b,hi),(-w+b,hi),(-w,hi-b),(-w,lo+a)]])
    loft(label,m,rings)

def sector(a=0):
    global basis
    basis=a
def lod(a,b):return b if low else a
def polar(r,a,z):return (r*cos(a),r*sin(a),z)
def column(m,rows,n=16,twist=0,tag='Tower'):
    rings=[]
    for row in rows:
        z,r,*shift=row
        x,y,w=(shift or (0,0,1))
        rings.append([(x+r*cos(tau*k/n+twist),y+w*r*sin(tau*k/n+twist),z) for k in range(n)])
    loft(tag,m,rings)
def oculus(m,p,rows,n,label='Window'):
    loft(label,m,[[(p[0]+dx,p[1]+r*cos(j*tau/n),p[2]+r*sin(j*tau/n)) for j in range(n)] for dx,r in rows])
def lens(m,p,r,depth,n,label='Gem'):
    oculus(m,p,[(-depth*.5,r*.9),(0,r),(.36*depth,r*.77),(.5*depth,r*.4)],n,label)
def radial(m,x,r,a,z,d,w,h,title='Inlay'):
    global spin
    spin=a
    # Work in a rolled plane around the center of a vertical housing.
    box(m,x,r+z*sin(a),z*cos(a),d,w,h,title)
    spin=0
def pipe(m,path,r,n=6,label='Line'):
    # Continuous mitered path using parallel-transport frames. No detached tube ends.
    rings=[];u=None
    for j,p in enumerate(path):
        first=p if j==0 else path[j-1]
        last=p if j==len(path)-1 else path[j+1]
        d=unit(sub(last,first))
        if u is None:u=unit(cross(d,X if abs(d[0])<.8 else Z))
        v=unit(cross(d,u));u=cross(v,d)
        k=r[j] if isinstance(r,(tuple,list)) else r
        rings.append([add(p,add(mul(u,k*cos(i*tau/n)),mul(v,k*sin(i*tau/n)))) for i in range(n)])
    loft(label,m,rings)
def strap(m,crosses,depth,label='Vane'):
    # Paired front and back surfaces of a swept fin, joined by a narrow thickness.
    loft(label,m,[[sub(a,depth),sub(b,depth),add(b,depth),add(a,depth)] for a,b in crosses])
def gland(x,y,z,r=6,outer='metal'):
    hub(outer,(x,y,z),r,4.7,6)
    hub('ink',(x+2.42,y,z),r*.47,1.5,6)

def axle(m,z,r,h,n=20,label='Collar'):
    hub(m,(0,0,z),r,h,lod(n,max(8,n//2)),Z,label)
def tiers(m,rows,n=20,label='Bell'):
    column(m,rows,lod(n,max(8,n//2)),tag=label)
def iris(m,z,r,w,h,n=20):
    rim(m,(0,0,z),r,w,h,lod(n,max(8,n//2)),2)
def glass(m,x,y,z,w,h,d,c=0,label='Tablet'):
    face(m,x,y,z,d,w,h,c,label)
def chain(m,p,r,count,size,angle=0):
    for j in range(count):
        a=angle+tau*j/count;gland(p[0],p[1]+r*cos(a),p[2]+r*sin(a),size,m)
def tag(m,x,y,z,w,h,skew=0):
    plate(m,x,5,[(y-w,z-h),(y-w+skew,z+h),(y+w+skew,z+h),(y+w,z-h)],'Hash')
def leaf(m,p,q,u,v,w,label='Petal'):
    # Dorsal ridge, cast shoulder and oblique root. Pointed shield in the radial XZ plane.
    x,y,z=p
    loft(label,m,[[(x1-b,y-a,z1),(x1+.63*b,y-a,z1),(x1+b,y,z1),(x1+.63*b,y+a,z1),(x1-b,y+a,z1)]
        for x1,z1,a,b in [(x,z,w*.36,9),(q[0],q[1],w,14),(u[0],u[1],w*.76,11),(v[0],v[1],w*.081,3)]])
def twotone(x,y,z,w,h,mat='paint',lip=8,dk=16):
    face('deep',x,y,z,dk,w,h,lip)
    face(mat,x+dk*.44,y,z,dk*.59,w-8,h-8,lip*.73)
def valve(x,y,z,r,m='lit',n=12):
    hub('deep',(x,y,z),r,15,n)
    rim('metal',(x+7,y,z),r*.93,r*.2,9,n)
    lens(m,(x+11,y,z),r*.59,11,n)

def ice(x,y,z,r,h,lean,m='edge'):
    # Broken oblique ice columns with asymmetric crystal crowns.
    rows=[(0,1,0),(.68,.82,.43),(.99,.29,1)] if not low else [(0,1,0),(.99,.46,1)]
    loft('Pressure ice',m,[[(x+lean*l+r*u*cos(k*tau/5),y+r*u*.76*sin(k*tau/5),z+h*t) for k in range(5)] for t,u,l in rows])
    if not low:
        beam('glint',(x+r*.61,y,z+h*.41),(x+lean+r*.08,y,z+h*.99),r*.29,r*.1,5,'Frost edge')
def foundation(i):
    stage(i,'base')
    tiers('deep',[(0,273),(33,282),(78,222)],20,'Foot')
    if not low:
        iris('metal',26,286,31,16,24)
        for j in range(12):
            sector(j*tau/12)
            crown('paint',239,0,47,61,76,43,12,'Anchor')
            box('lit' if j%3==0 else 'glint',268,0,51,9,49,12,'Register')
            hub('metal',(250,0,69),13,9,6,Z)
        sector()
    for j in range(5):
        sector(tau*j/5+.22)
        ice(242,19,21,62,109+17*(j%3),41,'ink' if i==2 else 'edge')
        if not low:ice(237,-32,37,45,100+16*(j%2),14,'paint' if i==2 else 'glint')
    sector()
    axle('deep',438,105,46,16)
    axle('metal',458,98,22,18)
    if not low:
        iris('ink',444,114,28,16)
        for j in range(10):
            sector(j*tau/10)
            box('lit',96,0,458,11,32,8,'Turning mark')
        sector()
def bearing(i):
    stage(i,'rotor')
    axle('deep',488,97,32,16)
    if not low:
        iris('metal',495,104,29,17)
        for j in range(8):
            sector(tau*j/8)
            box('lit',97,0,485,9,29,11)
        sector()
def winch(y,z,r,x=0):
    hub('ink',(x,y,z),r,86,lod(16,8),Y,'Winch')
    for s in sides:
        hub('metal',(x,y+39*s,z),r*1.14,12,lod(14,7),Y)
        if not low:
            hub('paint',(x,y+45*s,z),r*.84,11,14,Y)
            hub('lit',(x,y+51*s,z),r*.47,7,8,Y)
    if not low:
        for j in range(6):hub('glint',(x,y-31+j*12,z),r*1.04,7,14,Y,'Cable')
def floe():
    foundation(0)
    # An icebreaker bow crowns a set of open waterline shutters.
    spine('paint',[(-218,142,47,205,14,16),(-124,169,51,224,18,20),(116,154,47,244,14,21),(225,91,111,264,13,17),(289,19,171,275,7,8)],'Icebreaker')
    spine('glint',[(-201,136,193,227,8,7),(110,150,230,269,9,8),(235,91,247,290,8,8),(294,14,266,298,5,6)],'Frozen gunwale')
    side('deep',-26,0,293,304,230,128,23,'Bridge')
    side('paint',-34,0,374,268,198,115,23,'Pilot house')
    side('glint',-32,0,419,293,216,26,8,'Rime')
    for s in sides:
        beam('metal',(-121,s*126,210),(-173,s*126,381),21,18,lod(10,5),'Stacks')
        hub('ink',(-172,s*126,387),27,38,lod(10,6),Z)
        pipe('lit',[(278,s*23,245),(216,s*91,218),(105,s*155,196),(-113,s*167,184),(-210,s*140,174)],9,lod(7,4))
        box('ink',-39,s*98,369,224,16,49)
        box('lit',-39,s*107,374,192,6,27)
        if low:continue
        for j in range(6):
            x=-158+j*51
            hub('deep',(x,s*(163 if j<4 else 157),133),25,24,12,Y,'Port')
            rim('metal',(x,s*(174 if j<4 else 168),133),23,6,7,12,1)
            hub('edge',(x,s*(176 if j<4 else 170),133),16,6,10,Y)
        for j in range(5):box('metal',-132+j*49,s*111,374,9,12,44)
        pipe('metal',[(-188,s*125,241),(-139,s*125,273),(105,s*125,296),(201,s*85,301),(278,s*13,309)],6)
        for j in range(7):
            x=-146+j*41
            beam('metal',(x,s*124,205),(x,s*124,284+.095*x),5,None,5)
        beam('metal',(-119,s*118,209),(-119,s*118,355),8,None,6)
        hub('metal',(-173,s*126,402),30,9,10,Z)
    face('ink',96,0,372,22,179,55,9)
    face('lit',107,0,372,6,156,32,6)
    if not low:
        for j in range(4):box('paint',110,-62+42*j,371,8,9,45)
        beam('metal',(288,0,179),(296,0,280),9,13,7)
        for j in range(3):box('metal',-218,-88+88*j,154,24,44,98)
        for j in range(6):box('glint',-175,-78+j*32,297,18,17,78)
    bearing(0)
    side('paint',-31,0,565,182,152,135,19,'Gantry')
    side('metal',-93,0,632,94,144,61,13)
    side('deep',-145,0,556,118,160,113,20,'Counterweight')
    for s in sides:
        # Open truss lifts a suspended chunk. Cable stays within slewing circle.
        beam('paint',(-81,s*49,588),(171,s*49,857),31,23,lod(8,5),'Derrick')
        beam('glint',(0,s*55,503),(201,s*55,839),23,15,lod(8,5))
        beam('metal',(-192,s*51,584),(171,s*49,863),7,None,lod(6,4))
        beam('ink',(208,s*26,854),(208,s*26,667),6,None,lod(6,4))
        band('metal',s*29,31,[(184,686),(235,678),(281,608),(252,535),(238,591)],'Tongs')
        if low:continue
        for j in range(5):
            x=-49+j*44
            beam('metal',(x,s*49,628+j*46),(42+j*31,s*53,573+j*52),9,None,6)
            beam('edge',(x,s*60,630+j*46),(x+41,s*60,675+j*46),12,None,6)
        for j in range(4):box('ink',-182+21*j,80*s,557,12,16,86)
        band('deep',s*79,15,[(-83,578),(-15,578),(9,621),(-71,621)],'Window')
        band('lit',s*87,8,[(-74,586),(-23,586),(-12,613),(-69,613)],'Glass')
    winch(0,851,46,185)
    hub('deep',(208,0,672),31,105,lod(12,6),Y)
    ice(204,0,513,73,138,16)
    if not low:
        for s in sides:
            pipe('metal',[(212,s*24,671),(163,s*31,610),(158,s*31,560),(183,s*21,536)],9)
            hub('lit',(206,s*53,672),16,8,10,Y)
        ice(181,-21,546,41,118,7,'glint')
        ice(217,31,537,37,95,12,'paint')
        for j in range(5):box('glint',-198,-52+j*26,559,17,12,84)
        for j in range(3):box('lit',-205,-52+j*52,568,9,13,35)
def aurora():
    foundation(1)
    tiers('deep',[(49,175),(104,216),(155,164),(310,119),(363,154),(417,103)],16)
    axle('paint',196,171,143,16)
    axle('metal',365,163,42,18)
    for j in range(4):
        sector(j*pi/2)
        side('paint',185,0,170,91,116,235,22,'Radome strut')
        strap('glint',[((197,-44,164),(197,44,164)),((185,-48,266),(185,48,266)),((97,-29,412),(97,29,412))],(17,0,0))
        face('deep',224,0,192,24,84,142,13)
        face('lit',236,0,188,8,28,102,6)
        if not low:
            for s in sides:
                beam('metal',(196,s*56,97),(158,s*53,316),11,None,7)
                for z in (141,231):gland(237,s*26,z,7)
            sector(j*pi/2+pi/4)
            hub('metal',(138,0,215),34,194,10,Z)
            for z in (151,227,300):hub('deep',(138,0,z),39,15,10,Z)
            pipe('lit',[(141,-16,147),(171,-16,188),(171,-16,271),(128,-16,330)],7)
    sector()
    if not low:
        for z,r in [(104,220),(140,183),(261,177),(326,151),(390,149)]:iris('edge',z,r,35,14)
    bearing(1)
    axle('paint',531,109,72,16)
    for s in sides:
        beam('deep',(0,s*73,513),(-60,s*116,665),31,26,lod(10,5),'Gimbal')
        hub('metal',(-56,s*116,658),56,46,lod(14,7),Y)
        if not low:
            hub('edge',(-56,s*144,658),38,19,14,Y)
            hub('lit',(-56,s*155,658),19,6,12,Y)
            beam('glint',(-37,s*116,527),(-59,s*127,646),11,None,8)
    # Paraboloid in local X with off-axis struts and a suspended feed horn.
    first=len(current)
    hub('deep',(-91,0,0),109,108,lod(20,9),X)
    rim('paint',(76,0,0),283,32,28,lod(36,16))
    rim('lit',(90,0,0),279,9,8,lod(36,16))
    for j in range(12):
        sector()
        a=j*pi/6
        def q(r,off):return (r*r*.00194-62,r*cos(a+off),r*sin(a+off))
        pairs=[(q(r,-.252),q(r,.252)) for r in ([39,137,211,267] if not low else [39,163,267])]
        strap('glint' if j%3 else 'edge',pairs,(7,0,0),'Reflector')
        if j%3==0:
            beam('metal',q(255,0),(252,0,0),8,6,lod(6,4),'Spider')
        if not low:
            pipe('deep',[add(q(r,.26),(-9,0,0)) for r in (35,135,211,267)],11,7)
            beam('paint',(-123,0,0),q(228,0),14,6,7)
            beam('lit',q(147,0),q(213,0),6,None,6)
    hub('metal',(245,0,0),37,69,lod(16,8),X)
    hub('lit',(280,0,0),25,24,lod(14,7),X)
    if not low:
        rim('deep',(238,0,0),54,22,14,16)
        rim('metal',(-56,0,0),138,25,22,28)
        for j in range(12):
            hub('deep',(80,270*cos(j*pi/6),270*sin(j*pi/6)),13,43,8)
    for h in range(first,len(current)):
        tag,m,pts,fs=current[h]
        current[h]=(tag,m,[sub(add(rot(add(v,offset),1,-radians(60)),(-50,0,654)),offset) for v in pts],fs)


def rift():
    foundation(2)
    tiers('ink',[(56,153),(93,201),(309,184),(376,107),(439,83)],16)
    axle('lit',223,193,141,16)
    axle('metal',309,206,37,16)
    axle('paint',138,206,48,16)
    for j in range(6):
        sector(j*pi/3)
        side('deep',198,0,203,64,105,261,26,'Furnace shell')
        strap('paint',[((153,-42,48),(153,42,48)),((243,-39,124),(243,39,124)),((212,-28,280),(212,28,280)),((76,-17,399),(76,17,399))],(18,0,0))
        box('metal',219,0,188,51,101,42)
        if low:continue
        for s in sides:
            pipe('metal',[(212,s*31,90),(255,s*29,148),(223,s*27,279),(84,s*16,391)],7)
            gland(244,s*27,188,11)
        sector(j*pi/3+pi/6)
        ice(189,-12,42,41,216,66,'ink')
        pipe('lit',[(197,3,103),(208,15,170),(201,31,243),(189,22,314)],8)
    sector()
    if not low:
        for z in (344,373,401):iris('edge',z,162-(z-344)*.81,39,17)
    bearing(2)
    # Three cutters orbit an incandescent steam chamber.
    tiers('deep',[(495,107),(544,174),(660,133),(763,111),(822,77)],16)
    axle('lit',683,144,181,16)
    axle('metal',781,164,31,16)
    axle('ink',826,91,97,14)
    axle('lit',877,67,26,16)
    axle('paint',895,88,19,14)
    for j in range(3):
        sector(tau*j/3)
        beam('paint',(78,0,506),(223,0,673),43,52,lod(10,6))
        beam('metal',(94,0,776),(222,0,655),24,None,lod(8,5))
        hub('ink',(218,0,669),56,118,lod(12,6),Y)
        for s in sides:
            hub('paint',(218,s*57,669),86,48,lod(16,8),Y)
            hub('metal',(218,s*76,669),53,15,lod(12,6),Y)
            hub('lit',(218,s*84,669),26,8,lod(9,5),Y)
            if low:continue
            for k in range(9):
                a=k*tau/9
                beam('glint',(218+74*cos(a),s*58,669+74*sin(a)),(218+103*cos(a+.21),s*59,669+103*sin(a+.21)),17,8,5,'Bit')
        sector(tau*j/3+pi/3)
        pipe('deep',[(74,0,519),(144,0,577),(148,0,746),(83,0,865)],24,lod(8,4))
        if not low:
            hub('paint',(149,0,655),38,168,10,Z)
            for z in (583,615,680,720):hub('metal',(149,0,z),41,12,10,Z)
            pipe('glint',[(133,0,552),(182,0,604),(185,0,707),(114,0,835)],8)
            pipe('lit',[(105,41,526),(154,41,555),(154,41,709),(70,41,842)],9)
    sector()
def kites():
    foundation(3)
    tiers('paint',[(57,161),(106,189),(226,154),(277,107),(421,86)],16)
    axle('deep',211,165,114,16)
    axle('lit',224,171,52,16)
    axle('glint',270,195,41,16)
    for j in range(4):
        sector(j*pi/2)
        # Outrigger sled skids and cable car housings.
        band('deep',0,103,[(98,48),(262,51),(286,173),(227,231),(137,209)],'Gondola')
        band('paint',0,91,[(165,175),(258,153),(257,232),(197,273),(154,229)],'Cab')
        face('lit',256,0,201,17,73,32,7)
        beam('metal',(222,0,235),(83,0,435),14,None,lod(7,4))
        box('glint',191,0,79,177,125,27)
        if low:continue
        for s in sides:
            pipe('metal',[(219,s*48,158),(239,s*44,235),(111,s*29,324),(86,s*7,417)],7)
            hub('metal',(209,s*52,146),31,14,10,Y)
            hub('deep',(209,s*59,146),22,11,10,Y)
            hub('glint',(209,s*65,146),13,7,8,Y)
        face('ink',279,0,132,19,73,62,6)
        for k in range(4):box('metal',289,0,112+k*13,8,69,6)
        sector(j*pi/2+pi*.25)
        face('metal',169,0,203,18,23,124,6)
        pipe('deep',[(159,-34,199),(127,-38,323),(92,0,413)],13)
        pipe('glint',[(131,32,276),(119,-35,315),(96,-12,376)],11)
    sector()
    if not low:
        for z,r in [(127,186),(314,112),(371,104)]:iris('metal',z,r,25,19)
    bearing(3)
    axle('metal',654,31,324)
    axle('paint',802,65,67,12)
    axle('lit',839,36,24,12)
    axle('glint',875,12,72,12)
    axle('metal',561,78,115,14)
    # Three fabric sails with swept tips, four light-catching facets and gilded rails.
    for j in range(3):
        sector(j*tau/3)
        rows=[(49,-29,527,722),(147,24,534,822),(248,57,598,864),(302,28,745,895)]
        strap('paint',[((x,y,b),(x,y,t)) for x,y,b,t in rows],(0,9,0),'Kite')
        strap('glint',[(((x-174)*.991+174,y+6,b+(t-b)*.52),((x-174)*.991+174,y+6,b+(t-b)*.69)) for x,y,b,t in rows],(0,5,0),'Stripe')
        for k in (2,3):
            pipe('metal',[(x,y,row[k]) for row in rows for x,y,*_ in [row]],11,lod(7,4))
        beam('deep',(0,0,785),(297,25,884),8,None,lod(6,4))
        beam('metal',(0,0,612),(243,61,740),8,None,lod(6,4))
        if low:continue
        strap('glint',[(((x-174)*.988+174,y-6,b+(t-b)*.52),((x-174)*.988+174,y-6,b+(t-b)*.69)) for x,y,b,t in rows],(0,5,0),'Stripe')
        for x,y,b,t in rows:
            beam('deep',(x,y,b),(x,y,t),11,None,8,'Spar')
            beam('lit',(x,y-11,b+2),(x,y-11,t-1),5,None,6)
            for z in (b,t):hub('glint',(x,y,z),18,34,8,Z)
        for frac in (.25,.88):pipe('edge',[(x,y+8,b+(t-b)*frac) for x,y,b,t in rows],5)
        beam('deep',(0,0,507),(255,42,599),8,None,6)
        pipe('glint',[(0,0,542),(75,-72,527),(185,-31,603),(295,24,765)],6)
    sector()
def heroes():
    global low
    for low in (False,True):
        for fn in (floe,aurora,rift,kites):fn()
    low=False



def rib():
    part('white_rib')
    for s in sides:
        face('deep',0,s*280,173,23,58,346,11)
        face('paint',0,s*279,129,31,49,252,8)
        face('metal',0,s*280,34,34,54,66,7)
        face('metal',0,s*281,305,33,55,71,7)
        for t in sides:
            x=t*14
            face('lit',x,s*279,165,6,12,141,4)
            for j in range(3):
                box('glint',t*15,s*279,48+j*17,6,32,6)
            beam('glint',(x,s*290,292),(x,s*243,339),4,None,6)
            box('lit',x,s*184,333,6,112,11)
    face('deep',0,0,329,27,594,61,11)
    face('paint',0,0,328,31,206,55,8)
    for t in sides:
        for i in range(-2,3):
            tag('glint',15*t,i*31,328,8,16,12)
def portal(i):
    stage(i,'portal')
    face('deep',15,0,356,30,643,76,9,'Keystone')
    for s in sides:
        y=s*290
        face('deep',19,y,182,38,84,364,13,'Stile')
        face('metal',33,y,35,62,81,68,14,'Shoe')
        face('paint',62,y,37,14,64,46,7)
        for j in range(3):box('glint',70,y,25+j*12,6,42,5)
        if i==0:
            # Weather-stripped bulwarks and an open, backlit capstan lock.
            face('paint',37,y,196,51,72,249,17)
            for t in sides:hub('metal',(57,y+t*27,190),10,228,8,Z)
            face('deep',64,y,174,16,44,185,9)
            face('lit',73,y,171,8,13,162,5)
            for z in (101,127,222,246):box('glint',78,y,z,7,29,8)
            valve(58,y,297,37,'lit',14)
            plate('glint',40,32,[(s*304,368),(s*241,403),(s*62,398),(s*32,358),(s*242,331)],'Fairlead')
            pipe('paint',[(58,s*302,316),(59,s*245,364),(59,s*83,378),(56,s*43,355)],14)
            pipe('lit',[(73,s*276,337),(71,s*234,358),(71,s*87,369),(69,s*65,358)],6)
        if i==1:
            # A tuning fork with graduated signal bars.
            for t in sides:
                x=54+t*7
                hub('metal',(x,y+t*22,186),13,238,10,Z)
                for z in (82,231):hub('glint',(x,y+t*22,z),17,19,8,Z)
            face('paint',33,y,155,51,62,191,11)
            face('lit',64,y,175,14,13,205,5)
            face('paint',35,y,317,67,76,128,14)
            valve(65,y,293,25,'lit',10)
            plate('paint',29,44,[(s*58,333),(s*266,327),(s*306,395),(s*69,383)],'Horns')
            for j in range(8):
                v=s*(75+j*25)
                h=21+j*4
                face('glint' if j%3 else 'lit',60,v,350+j*2,28,17,h,4)
            beam('metal',(53,s*251,382),(41,s*55,389),9,None,7)
        if i==2:
            # Thermal sluice shutters and angled cast steel reinforcing ribs.
            side('paint',43,y,167,54,73,212,21)
            face('ink',64,y,171,21,52,184,8)
            box('lit',74,y,171,9,43,166)
            for j in range(6):
                side('metal',72,y,100+28*j,27,69,14,4,'Louver')
            hub('paint',(45,y,302),36,65,10,Z)
            for z in (278,322):hub('metal',(45,y,z),38,13,10,Z)
            pipe('paint',[(45,y,315),(45,y,368),(45,s*208,384),(47,s*43,374)],22,8)
            pipe('lit',[(66,y,336),(66,s*230,366),(69,s*62,366)],7)
            for j in range(4):
                v=s*(90+j*49)
                tag('glint',40,v,341,18,16,10)
                box('metal',48,v,379,55,16,56)
        if i==3:
            # Sailcloth pennants over twin cap rails.
            face('paint',39,y,196,43,77,246,8)
            for t in sides:
                pipe('metal',[(55,y+26*t,61),(61,y+26*t,304),(53,s*242,357),(40,s*68,361)],9)
            face('glint',68,y,197,19,33,223,6)
            for j in range(5):
                tag('paint',77,y-6,124+j*28,10,8,11)
            plate('paint',43,46,[(s*292,318),(s*305,396),(s*198,403),(s*47,347),(s*83,325)],'Awning')
            plate('glint',68,9,[(s*283,324),(s*286,373),(s*220,385),(s*125,350)],'Pennant')
            plate('paint',74,8,[(s*265,342),(s*246,367),(s*167,353)],'Kite')
            pipe('lit',[(72,y,84),(76,y,112)],8)
            pipe('lit',[(69,s*216,329),(60,s*79,338),(39,s*46,360)],8)
    face('metal',34,0,363,47,113,85,16,'Compass')
    face('deep',55,0,363,21,101,73,16)
    for s in sides:
        beam('lit',(68,0,342),(68,s*34,373),8,None,7)
        beam('glint',(68,0,362),(68,s*23,383),5,None,6)
    if i in (2,3):
        for s in sides:
            for z in (95,183,264):
                for t in sides:gland(54,s*290+t*31,z,5)
            if i==3:
                pipe('metal',[(51,s*287,319),(58,s*243,389),(55,s*176,394),(40,s*58,374)],9)
                for j in range(4):tag('glint',67,s*(244-j*32),381-j*8,6,9,-7)
                lens('lit',(70,s*290,291),16,18,10,'Lantern')
def facade(i):
    stage(i,'facade')
    face('deep',12,0,278,24,626,556,15,'Weather seal')
    face('paint',27,0,291,36,582,490,24,'Face')
    # Deep sill and slab with drift-cut corners.
    for z in (49,510):
        face('metal',41,0,z,66,615,59,13)
        face('glint',71,0,z+14,22,613,25,7)
    if i==0:
        face('ink',51,0,281,39,553,396,38)
        for j in range(3):
            y=(j-1)*175
            face('paint',68,y,289,37,153,351,24)
            x=80
            hub('deep',(x,y,343),73,21,16)
            rim('metal',(88,y,343),69,19,23,18)
            lens('ink',(94,y,343),49,12,12)
            rim('lit',(99,y,343),43,7,10,12,0,(.3,2.79))
            for k in range(5):
                face('deep',87,y,149+22*k,16,124,13,4)
            face('glint',86,y,443,15,126,14,4)
        for s in sides:
            pipe('metal',[(58,s*278,55),(61,s*278,449),(58,s*208,505)],13)
            box('lit',89,s*176,254,12,83,13)
    elif i==1:
        face('ink',54,0,282,28,526,399,41)
        for j in range(6):
            y=-212+j*84
            face('deep',62,y,270,42,74,329+13*(j%3),14)
            face('lit',82,y,320,8,33,181+23*(j%3),7)
            for k in range(6):box('metal',90,y,179+k*39,17,61,10)
            hub('glint',(86,y,131),23,15,8)
        for s in sides:
            pipe('metal',[(56,278*s,109),(78,278*s,405),(78,244*s,475),(69,s*61,492)],16,7)
        # Geometric transit motif
        rim('glint',(99,0,272),105,11,12,24)
        beam('glint',(99,-134,222),(99,134,321),9,None,7)
        hub('lit',(97,0,271),29,19,8)
    elif i==2:
        for j in range(5):
            y=(j-2)*102
            r=39 if j%2 else 47
            hub('deep',(49,y,266),r,365,12,Z)
            for z in (105,371,439):hub('metal',(53,y,z),r+7,21,10,Z)
            face('ink',85,y,253,14,35,200,6)
            face('lit',93,y,254,9,19,157,4)
            for k in range(4):box('glint',98,y,227+k*31,11,32,9)
        for s in sides:
            beam('paint',(75,s*259,130),(75,s*113,449),23,None,9)
            pipe('metal',[(39,s*282,70),(50,s*282,471),(51,s*147,497)],17)
    else:
        for j in range(3):
            y=(j-1)*179
            face('deep',45,y,278,48,157,387,22)
            face('glint',65,y,275,26,129,335,11)
            face('ink',81,y,293,18,109,258,13)
            for z in (198,292,385):
                face('lit',92,y,z,9,98,62,7)
                for t in sides:box('metal',97,y+t*27,z,7,11,67)
            plate('paint',84,15,[(y-77,453),(y,473),(y+78,453),(y+53,406),(y-53,406)])
            for t in sides:beam('glint',(91,y+t*75,107),(91,y,162),8,None,7)
        for s in sides:
            box('metal',48,s*282,277,63,21,447)
            for k in range(7):tag('glint',80,s*282-6,175+k*33,8,9,12)
    if i in (1,2,3):
        for s in sides:
            for j in range(3):
                y=s*(272-104*j)
                face('deep',79,y,58,21,56,42,7)
                hub('metal',(92,y,59),14,14,7)
                box('glint',100,y,59,5,16,4)
            for z in (164,234,304,374):
                box('glint',45,s*302,z,46,19,35)
            if i==3:
                pipe('metal',[(65,s*243,489),(88,s*123,511),(85,s*36,519)],6)
                for j in range(4):box('glint',66,s*270,314+j*23,36,25,8)
def console(i):
    stage(i,'console')
    hub('deep',(0,0,8),42,16,12,Z)
    hub('metal',(0,0,17),38,11,12,Z)
    column('paint',[(21,32),(34,30),(81,18),(106,19)],10)
    for z,r in ((32,32),(68,26),(86,26)):hub('deep',(0,0,z),r,8,10,Z)
    side('deep',1,0,110,52,57,57,9)
    hub('metal',(24,0,110),27,16,14,X)
    rim('paint',(32,0,110),25,6,9,14)
    lens('key',(33,0,110),19,13,16)
    for s in sides:
        box('lit',22,s*23,110,8,7,27)
        beam('metal',(0,s*32,24),(0,s*22,85),4,None,6)
        if i==0:
            pipe('metal',[(-12,s*22,85),(-12,s*38,121),(1,s*25,136)],6)
        elif i==1:
            beam('glint',(0,s*15,85),(0,s*34,139),4,2,7)
            for k in range(3):hub('metal',(0,s*(26+3*k),109+9*k),7,5,6,Z)
        elif i==2:
            hub('metal',(-5,s*29,98),10,61,8,Z)
            for z in (82,123):hub('paint',(-5,s*29,z),13,10,8,Z)
        else:
            plate('glint',3,9,[(s*20,86),(s*44,141),(s*11,120)],'Lug')
        for j in range(3):box('glint',26,s*8,43+j*8,6,11,4)
    hub('paint',(0,0,139),21,8,10,Z)
    face('deep',24,0,53,16,23,31,6)
    face('lit',34,0,53,6,12,21,3)
    for s in sides:
        for a in sides:
            hub('glint',(s*18,18*a,20),5,12,6,Z)
        for j in range(3):
            hub('glint',(21,s*25,101+j*10),3,11,6,X)
        if i==0:
            for z in (81,128):hub('metal',(2,s*24,z),10,7,8,Z)
            plate('paint',8,8,[(s*21,112),(s*39,132),(s*19,141)])
        elif i==1:
            beam('glint',(4,s*31,78),(7,s*38,110),6,2,6)
        elif i==3:
            beam('metal',(-8,s*18,66),(-5,s*32,128),6,None,8)
    if i==2:
        for j in (-1,0,1):hub('metal',(-23,15*j,125),7,29,8,Z)



def panel(i,j):
    stage(i,'story'+str(j))
    face('deep',9,0,144,18,452,286,18,'Backing')
    face('paint',19,0,145,15,421,251,12,'Tray')
    face('ink',26,0,145,12,396,224,18,'Inset')
    for s in sides:
        face('metal',22,s*211,146,32,26,206,7)
        for z in (77,213):hub('glint',(39,s*211,z),9,9,8)
    face('glint',27,0,272,33,414,19,6)
    face('metal',32,0,25,44,411,21,6)
    for k in range(j+1):box('lit',56,(k-j*.5)*37,25,7,26,11)
def lenscap(y,z,r):
    hub('paint',(37,y,z),r,31,14)
    rim('metal',(56,y,z),r+1,r*.19,21,14)
    hub('deep',(59,y,z),r*.8,18,14)
    lens('lit',(68,y,z),r*.55,17,12)
def flstory(j):
    if j==0:
        # Dockworker's brass wheel on the original split chain rack.
        lenscap(0,145,42)
        rim('metal',(55,0,145),94,18,18,24)
        rim('glint',(65,0,145),88,6,9,24)
        for k in range(8):
            a=(k+.5)*pi/4
            beam('paint',(56,0,145),(56,114*cos(a),145+114*sin(a)),8,10,7)
            hub('metal',(57,107*cos(a),145+107*sin(a)),13,19,8)
        for s in sides:
            for k in range(6):tag('glint',33,s*154-8,73+k*26,22,8,17)
    elif j==1:
        # Gimballed storm lanterns on swinging brackets.
        for k in range(-1,2):
            y=k*118;z=154-k*k*31
            box('metal',38,y,219,27,11,75)
            hub('deep',(43,y,z),37,121,10,Z)
            hub('lit',(49,y,z),35,87,9,Z)
            for s in sides:
                hub('metal',(43,y,z+s*56),41,22,10,Z)
                beam('paint',(66,y+s*22,z-57),(66,y+s*22,z+57),6,None,6)
            pipe('glint',[(43,y-33,z+55),(43,y-18,z+84),(43,y+18,z+84),(43,y+33,z+55)],6)
    elif j==2:
        # Relief portrait of a narwhal cutting through the ice.
        plate('paint',43,34,[(-127,158),(-76,107),(74,104),(119,143),(88,192),(2,208),(-65,192)])
        plate('glint',61,10,[(-93,134),(-73,117),(74,112),(97,131),(64,141),(-27,155)])
        for s in sides:
            plate('metal',47,24,[(-91,157),(-162,146+s*62),(-184,148+s*66),(-152,152+s*13),(-120,148)])
            pipe('lit',[(49,-165,77+s*9),(54,-91,83+s*9),(50,8,72+s*9),(44,94,81+s*9),(30,170,70+s*9)],4)
        plate('deep',67,14,[(-22,152),(36,146),(-36,85),(-51,106)])
        beam('glint',(54,91,162),(54,185,225),12,1,8)
        lenscap(66,165,15)
        for k in range(4):hub('glint',(61,40-26*k,180+k*3),5,8,7)
    else:
        # A split hull section under crossed salvage grapnels.
        for s in sides:
            plate('paint',45,30,[(0,104),(s*101,107),(s*171,183),(s*160,204),(0,196)])
            plate('glint',61,9,[(s*9,120),(s*112,131),(s*124,148),(s*9,146)])
            for k in (36,77,118):hub('lit',(65,s*k,173),10,16,8)
            beam('metal',(68,-s*104,74),(68,s*99,222),9,None,8)
            pipe('metal',[(68,-s*158,88),(68,-s*103,71),(68,-s*79,97)],8)
        lenscap(0,155,31)
        face('deep',34,0,54,13,339,18,6)
        face('lit',40,0,54,8,285,7,2)
def aurstory(j):
    if j==0:
        # Projected triangulation map and parallax reference beacons.
        loc=[(-154,100),(-109,177),(-25,214),(68,184),(154,138),(85,78),(-25,113)]
        for k,(y,z) in enumerate(loc):
            beam('glint',(35,*loc[k-1]),(35,y,z),4,None,5)
            hub('metal',(42,y,z),19,27,7)
            hub('lit',(59,y,z),11,12,7)
        for k in (1,2,3,4):
            beam('paint',(39,*loc[k]),(39,*loc[6]),4,None,6)
        rim('metal',(39,0,144),109,6,16,24)
    elif j==1:
        # Optical tube in side profile, its adjustable cheekrest and tripod.
        for s in sides:
            beam('metal',(49,0,153),(37,s*77,44),10,7,7)
            beam('paint',(40,0,151),(40,s*184,151),8,None,6)
        def tube(m,a,b,r):
            beam(m,(41,a,150+a*.39),(41,b,150+b*.39),r,None,12)
        tube('glint',-159,156,24)
        tube('paint',-61,113,36)
        for y in (-103,-58,31,81,135):tube('metal',y,y+12,39)
        tube('lit',148,162,31)
        lenscap(0,151,33)
        pipe('metal',[(31,-178,72),(41,-153,92),(39,-97,119)],9)
        for k in range(9):tag('glint',34,79+k*12,87,3,17 if k%3==0 else 10)
    elif j==2:
        # Archive drums and slide-in recording modules.
        for s in sides:
            y=95*s
            rim('metal',(47,y,175),66,18,21,16)
            hub('deep',(43,y,175),57,26,16)
            for k in range(5):
                a=k*tau/5
                hub('glint',(57,y+34*cos(a),175+34*sin(a)),13,15,8)
            hub('lit',(61,y,175),14,11,10)
        pipe('paint',[(66,-145,197),(69,-108,116),(71,106,116),(66,153,184)],8)
        for k in range(6):
            y=-144+58*k
            face('metal',37,y,66,33,45,43,6)
            box('lit',53,y,74,9,21,5)
    else:
        # Echo Transit signal waterfall with distributed optical sinks.
        for k in range(13):
            y=(k-6)*26
            h=41+121*(.5+.5*sin(1.12*k))
            hub('metal',(39,y,142),11,h+24,7,Z)
            box('lit',52,y,142,13,9,h)
            box('glint',48,y,154+h/2,13,19,9)
        for s in sides:face('paint',38,0,143+s*101,21,357,14,6)
        pipe('glint',[(29,-162,145),(66,-91,113),(68,-43,164),(64,0,134),(69,51,190),(68,149,117)],5)
def rifstory(j):
    if j==0:
        # Folded mineral seam below a bright geotherm.
        for k in range(9):
            y=-160+40*k
            z=72+9*((k*7)%12)
            plate('deep' if k%2 else 'paint',43+k%2,28,[(y-23,42+k%2),(y+22,42+k%2),(y+18,z),(y-11,z+67),(y-19,z+16)])
            beam('metal',(57,y,48),(57,y-10,z+50),6,None,5)
        pts=[(58,-161,165),(65,-125,111),(61,-62,134),(63,-30,82),(57,49,175),(62,86,159),(57,166,203)]
        pipe('lit',pts,9)
        for x,y,z in pts:hub('glint',(x+9,y,z),13,11,8)
    elif j==1:
        # Ceramic castings hanging below a bank of induction forks.
        for j in range(4):
            y=-137+j*91
            beam('metal',(46,y,123),(46,y,244),14,None,8)
            hub('glint',(43,y,203),22,31,8,Z)
            plate('paint',42,35,[(y-32,64),(y+42,71),(y+25,143),(y-29,137)])
            face('deep',58,y,93,21,47,39,8)
            face('lit',68,y,96,13,20,27,6)
            pipe('metal',[(57,y-23,106),(66,y-26,165),(67,y+26,165),(57,y+23,106)],6)
    elif j==2:
        # Two counter-rotating cutters and feed indicator.
        for s in sides:
            y=88*s
            hub('paint',(45,y,153),76,35,12)
            for k in range(9):
                a=k*tau/9
                beam('glint',(53,y+58*cos(a),153+58*sin(a)),(53,y+91*cos(a+.3*s),153+91*sin(a+.3*s)),17,5,6)
            lenscap(y,153,50)
        for k in range(9):box('metal',33,k*35-140,46,11,15,10)
    else:
        for k in range(-3,4):
            y=49*k;top=231-abs(k)*25
            hub('metal',(44,y,top/2+25),19,top-50,8,Z)
            hub('paint',(44,y,top),23,18,8,Z)
            face('lit',61,y,top-45,12,14,51,4)
            box('glint',63,y,top-82,11,24,7)
        for s in sides:
            pipe('glint',[(32,s*178,127),(52,s*139,188),(49,s*62,225),(30,0,242)],6)
def kitestory(j):
    if j==0:
        # Meteorological wind sock stretched across the board.
        beam('metal',(44,-133,43),(44,-133,247),8,None,6)
        for s in sides:beam('glint',(46,-133,204),(49,-66,182+s*53),6,None,6)
        for k in range(5):
            y=-69+46*k;h=53-7*k
            plate('glint' if k%2 else 'paint',46+k%2,29,[(y,182-h-6*k),(y,182+h-6*k),(y+48,168+h-6*k),(y+48,182-h-6*k)])
        for j in range(3):
            y=27+j*51
            beam('lit',(34,y,90),(34,y+36,75),5,None,6)
            beam('lit',(34,y+36,75),(34,y,60),5,None,6)
        rim('metal',(47,-133,194),33,11,24,14)
    elif j==1:
        for k in range(-1,2):
            y=111*k;z=165-19*abs(k)
            plate('paint',41,29,[(y,z-66),(y-47,z+15),(y,z+72),(y+47,z+15)])
            for s in sides:
                plate('glint',57,13,[(y,z-44),(y+s*32,z+15),(y,z+54)])
            beam('metal',(64,y-47,z+14),(64,y+47,z+14),6,None,6)
            beam('metal',(64,y,z-66),(64,y,z+72),5,None,6)
            hub('lit',(71,y,z+14),11,12,8)
            pipe('lit',[(50,y,z-55),(50,y+16,z-76),(50,y-11,z-86),(29,y+8,z-105)],5)
    elif j==2:
        # Old competition sled in a mounting rack.
        for s in sides:
            y=s*94
            beam('metal',(47,y,97),(47,y,183),9,None,6)
            hub('metal',(56,y,105),22,24,8)
            hub('lit',(70,y,105),13,11,8)
        pipe('glint',[(24,-179,94),(55,-117,71),(55,123,71),(55,168,106),(55,145,129)],11,8)
        plate('paint',46,42,[(-151,151),(-107,124),(93,125),(167,181),(137,190),(-83,198)])
        face('deep',65,-16,162,13,138,47,12)
        slats=[-63,-33,-3,27]
        for y in slats:tag('glint',73,y,162,9,15,11)
        face('metal',44,-62,213,37,124,41,12)
        pipe('lit',[(61,55,184),(61,100,208),(58,147,196)],7)
    else:
        # Cross vane and a radial chart mark the final district.
        rim('metal',(48,0,151),98,11,34,20)
        for k in range(8):
            a=tau*k/8
            beam('glint',(47,0,151),(47,110*cos(a),151+110*sin(a)),11,4,6)
        lenscap(0,151,42)
        plate('lit',70,11,[(-38,128),(54,172),(13,143)])
        for s in sides:
            box('metal',38,155*s,154,27,17,146)
            plate('paint',52,21,[(s*111,151),(s*155,221),(s*180,151),(s*155,95)])
            beam('glint',(65,155*s,119),(65,155*s,195),6,None,5)
def build():
    models.clear();heroes()
    for i,f in enumerate((flstory,aurstory,rifstory,kitestory)):
        portal(i);facade(i);console(i)
        for j in range(4):panel(i,j);f(j)
    rib()
if __name__=='__main__':build();write()

