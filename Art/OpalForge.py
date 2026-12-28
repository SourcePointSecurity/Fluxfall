"""Opaline. Rigid pearlescent masks over a living reef. +X faces the player."""
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians
import sys
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content/Models'
CAST=('Choirmother','Coralline','Bellfin')
PREFIX=('opal_c_','opal_r_','opal_b_')
LAYOUT=[
    'breast pearl tip tip lid_l lid_r key key comb '+'arm wand prong '*2+
    'sail_l veil_l frill_l sail_r veil_r frill_r mask antenna_l antenna_r '+'scale '*6+'fluke flute',
    'coat claw '+'hip shin '*4+'pincer_l pincer_r',
    'hood pearl '+'cord lash '*4+'oar_l oar_r']
KEYS=[[PREFIX[k]+s for s in layout.split()]for k,layout in enumerate(LAYOUT)]
assert [len(s)for s in KEYS]==[32,12,12]
swatches=['ink','dark','main','edge','silk','gold','metal','light','lamp','pulse']
pigments=[
    '0b0e22 17283c 076170 61d9bd d21858 f1b956 8d4b4f f7e9d1',
    '1a0b23 4b1838 b1283e f46939 24b398 fbb957 894448 f6e5ae',
    '101033 252863 4641a0 9889ef 0cbdb7 f1aa54 7e4056 fdebcf']
TRIM=[(.38,.97,.91),(1,.27,.11),(.28,.93,1.)]
PALETTE=[dict(zip(swatches,(p+' fff0ff ff355c').split()))for p in pigments]
O=(0,0,0)
low=False
# Core hard-surface primitive library from SummitForge.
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

def orb(m,p,r,n=10,k=5,title='Amber'):
    a,b,c=r
    loft(title,m,[[add(p,(a*sin(t)*cos(v*tau/n),b*sin(t)*sin(v*tau/n),c*cos(t)))for v in range(n)] for t in (.18+(pi-.36)*j/(k-1)for j in range(k))])
def coat(m,p,r,a,b,axis=X):
    hub('ink',p,r,a,10,axis)
    hub(m,add(p,mul(axis,a*.48)),r*.88,b,10,axis)
    hub('gold',add(p,mul(axis,a*.48+.42*b)),r*.46,b*.72,8,axis)
def point(r,a,x=0):return x,r*cos(a),r*sin(a)
def leaf(m,start,end,bow,w,d,ax=Y,vein='gold',mark=None,turn=0,title='Foil'):
    # A double skin meeting at a pointed spine. The curled asymmetric tip,
    # hollow of the leaf and metal vein all use one quadratic centreline.
    path=[];veins=[];rings=[]
    along=unit(sub(end,start))
    h=unit(cross(along,ax))
    wide=unit(cross(h,along))
    for t,s in zip((0,.24,.53,.78,1),(.21,.86,1,.64,.044)):
        center=add(add(mul(start,1-t),mul(end,t)),mul(bow,t*(1-t)*4))
        a=t*turn
        z=add(mul(h,cos(a)),mul(wide,sin(a)))
        y=add(mul(wide,cos(a)),mul(h,-sin(a)))
        def at(u,v):return add(center,add(mul(z,d*v*(.12+.88*s)),mul(y,w*s*u)))
        rings.append([at(u,v)for u,v in ((-1,.16),(-.68,.52),(0,1),(.78,.38),(1,.03),(.25,-.48),(-.4,-.39))])
        path.append(center);veins.append(at(0,.91))
    loft(title,m,rings)
    if vein:pipe(vein,veins,[.8*d,.48*d,.35*d,.21*d,.09*d],5,'Midrib')
    if mark:
        orb(mark,veins[2],(d*.68,d*.75,d*.73),7,4,'Freckle')
def ribbed(m,a,b,r,n=3):
    for j in range(n):
        t=.23+.54*(j/max(n-1,1))
        p=add(a,mul(sub(b,a),t))
        hub(m,p,r,.36*r,8,unit(sub(b,a)),'Spline')

# Shell study. The nacre surface is a corrugated loft. The pink inner folds
# are visible between inked ribs and alternate long/short serrations.
def scallop(s,k):
    title=('Aria','Vibrato','Coda')[k]
    L=(304,286,223)[k]
    count=(6,5,4)[k]
    half=(.302,.277,.255)[k]
    def shell(v,t,bias=0):
        a=half*v
        fold=(v+1)*.5*count
        fl=cos(fold*tau)
        rim=L-28*abs(v)**3-10*fl
        r=26+t*(rim-26)
        return (bias+16*cos(t*pi*1.34)+14*t**3-13*abs(v)**2+7*(1-t)*v-6*t*fl,
                s*(r*cos(a)-21),r*sin(a)+t*t*(41-k*13))
    def strip(v,t0,t1,bias):
        a,b=v
        return [(shell(a,t,bias),shell(b,t,bias))for t in (t0,(t0+t1)*.5,t1)]
    for j in range(count):
        a=-1+j*2/count;b=a+2/count;v=(a+b)/2
        for m,n in [(a,v),(v,b)]:
            strap('edge' if m==a else 'main',[(shell(m,t),shell(n,t))for t in (0,.26,.58,.88,1)],(5.5,0,0),title+' enamel')
            strap('light',strip((m,n),.79,.998,6.1),(2.,0,0),title+' lace')
            strap('silk',strip((m,n),.57,.64,6.25),(1.8,0,0),'Flush')
        for z in ([a,b]if j==count-1 else[a]):
            pipe('gold',[shell(z,t,5)for t in (0,.25,.56,.81,1)],[7,5,3.5,3,3],5,'Gilded septum')
        pipe('ink',[shell(v,t,4)for t in (.11,.41,.73)],[7,5,2.4],5,'Throat')
        pipe('lamp',[shell(v,t,8)for t in (.35,.55,.74)],[3,3.3,1.2],4,'Chord')
        x,y,z=shell(v,.88,8)
        hub('gold',(x,y,z),6,6,6)
        hub('dark',(x+4,y,z),3.5,4,6)
        tip=shell(a,1,0)
        beam('gold',tip,add(tip,(4,21*s,2)),4.7,.44,6,'Spur')
    leaf('silk',(-5,0,0),(-17,s*148,-16),(-10,0,9),23,10,Z,'gold',title='Split tongue')
    orb('metal',O,(29,29,23),8,5)
    rim('gold',(16,0,0),25,6,11,12)
def cantatrice():
    p=PREFIX[0]
    part(p+'breast')
    column('ink',[(-99,23),(-82,55),(-33,91),(24,98),(79,75),(91,39)],20,tag='Air vessel')
    for j in range(12):
        sector(j*tau/12)
        leaf(('main','dark','edge')[j%3],(19,0,-97),(69,0,68),(38,4,-1),30,17,Y,'gold',title='Shell stave')
        leaf('metal',(20,0,-86),(89,0,-38),(15,0,-4),18,8,Y,None)
    sector()
    for s in sides:
        for i in range(4):
            x=47-i*24
            leaf('light',(x,s*50,42),(x-27,s*(113+6*i),-58+i*8),(19,s*13,6),24,11,X,'gold',title='Serrated gill')
            pipe('gold',[(x,s*47,36),(x-15,s*95,2),(x-29,s*121,-44+i*8)],[9,5,1],6)
    rim('gold',(75,0,0),71,9,25,28)
    rim('dark',(81,0,0),64,10,21,26)
    part(p+'pearl')
    oculus('metal',O,[(-41,25),(-26,48),(-9,53),(16,47),(21,39)],24)
    rim('gold',(18,0,0),48,8,12,24)
    orb('pulse',(18,0,0),(25,40,40),24,10,'Voice')
    for s in sides:
        pipe('light',[(30,s*24,-26),(40,s*14,-9),(43,s*11,2),(38,s*16,16),(31,s*21,27)],3.4,5)
    lens('pulse',(42,0,0),9,11,8)
    part(p+'tip')
    oculus('dark',O,[(-45,13),(-34,31),(-12,40),(7,39),(18,34)],16)
    rim('gold',(11,0,0),40,8,12,18)
    lens('pulse',(19,0,0),32,31,20)
    for j in range(8):
        a=tau*j/8
        x,y,z=point(25,a,25)
        beam('light',(14,y*1.33,z*1.33),(33,y*.74,z*.74),5,1.25,5)
        pipe('main',[(-35,y*.55,z*.55),(-22,y*1.49,z*1.49),(5,y*1.59,z*1.59)],[10,8,5],6)
    part(p+'key')
    rim('metal',O,52,6,8,24)
    for j in range(3):
        a=tau*j/3
        rim('pulse',(4,0,0),51,4.8,6,6,arc=(a+.15,a+1.69))
        q=point(52,a)
        beam('gold',q,point(69,a,3),7,1.1,5)
        hub('gold',q,9,16,6)
        hub('light',add(q,(8,0,0)),5,5,6)
    for s,tag in zip(sides,'lr'):
        part(p+'lid_'+tag)
        plate('dark',17,42,[(-45*s,0),(-44*s,50),(-25*s,64),(10*s,54),(32*s,21),(21*s,-43),(-17*s,-65),(-45*s,-51)],'Shield',.97)
        for k in range(4):
            a=-43+k*14
            leaf('light'if k%2==0 else 'main',(37,s*a,-48+4*k),(37,s*a,49-6*k),(6,s*7,0),14,6,Y,'gold',title='Vocal fold')
        pipe('gold',[(43,-44*s,-50),(49,-42*s,0),(43,-44*s,50)],4,6)
        pipe('silk',[(40,-35*s,-21),(53,-15*s,0),(40,-35*s,21)],[3.4,6,3.4],6)
        part(p+'antenna_'+tag)
        pipe('metal',[(0,0,0),(-7,s*53,38),(-2,s*76,101),(11,s*54,151),(13,s*24,149),(11,s*29,127)],[15,11,8,5,4,4],8,'Whisker')
        orb('lamp',(11,s*29,127),(9,9,9),8,5)
        for j in range(3):
            leaf('silk',(-7,s*(34+13*j),23+j*20),(-11,s*(104+13*j),65+j*26),(0,s*16,4),17,7,Z,'gold',title='Plume')
        for k,n in enumerate(('sail_','veil_','frill_')):
            part(p+n+tag);scallop(s,k)

    part(p+'mask')
    column('dark',[(-41,31),(-6,63),(41,73),(81,57),(117,30),(132,7)],16,tag='Singer')
    for s in sides:
        leaf('light',(35,3*s,-27),(1,s*78,110),(32,s*12,-8),39,19,Y,'gold',title='Mother of pearl')
        leaf('main',(-4,s*34,-27),(-42,s*84,92),(0,s*23,4),42,23,X,'gold')
        for j in range(3):
            leaf('silk',(-13,s*39,j*18),(5,s*(114-j*5),-24+j*16),(23,17*s,17),22,11,Z,'gold',title='Gorget')
        lens('gold',(61,s*27,29),20,21,12)
        lens('ink',(68,s*27,29),17,23,12)
        plate('lamp',81,7,[(s*10,23),(s*26,38),(s*43,39),(s*30,22)],'Eyelight')
        leaf('gold',(68,s*5,32),(48,s*80,76),(5,6*s,-7),7,9,Z,None,title='Arch')
    leaf('light',(48,0,-4),(4,0,182),(42,0,0),22,17,Y,'gold',title='Crest')
    lens('silk',(79,0,76),16,18,8)
    rim('gold',(83,0,76),17,3.8,8,8)
    for j in range(5):radial('light',63,9,pi*.35+j*.24,-1,14,6,13)
    part(p+'comb')
    rim('dark',O,115,10,13,36)
    rim('gold',(7,0,0),113,7,8,36)
    for j in range(18):
        a=j*tau/18
        radial('gold',1,123,a,0,13,31,8)
        radial('pulse',9,123,a,0,10,21,5)
        if j%2==0:
            radial('light',0,144,a,0,16,28,6)
    for s in sides:beam('metal',(0,0,0),(0,110*s,0),8,n=8)
    part(p+'arm')
    orb('dark',O,(26,26,26),12,6)
    oculus('main',O,[(3,23),(24,32),(48,25),(88,15),(100,19)],10)
    for j in range(6):
        a=j*tau/6
        pipe('gold',[point(20,a,5),point(33,a,24),point(25,a,49),point(15,a,85)],[3.5,3.4,2.6,2],6)
    rim('light',(84,0,0),21,8,12,12)
    part(p+'wand')
    orb('gold',O,(24,24,24),10,6)
    beam('dark',O,(100,0,0),16,24,10)
    for s in sides:
        leaf('light',(14,14*s,0),(95,22*s,0),(4,7*s,8),21,9,Z,'gold')
        leaf('silk',(33,0,11*s),(82,2,28*s),(1,3,9*s),17,6,Y,None)
    ribbed('gold',(0,0,0),(33,0,0),21,2)
    part(p+'prong')
    beam('gold',O,(0,0,132),8,1.4,9)
    hub('silk',(0,0,74),9,13,8,Z)
    orb('lamp',(0,0,127),(5,5,12),7,5)
    for s in sides:
        pipe('light',[(0,0,17),(0,s*17,40),(0,s*14,62),(0,0,75)],[5,3,2.5,2],6)
    part(p+'scale')
    oculus('main',O,[(-19,28),(0,43),(17,46),(47,39),(81,33),(103,28)],10)
    for j in range(5):
        a=j*tau/5
        u,v=point(36,a,1),point(41,a,76)
        leaf('light'if j%2==0 else 'edge',u,v,point(7,a),27,10,point(1,a+pi*.5),'gold',title='Nacre train')
    rim('metal',(84,0,0),36,7,12,12)
    part(p+'fluke')
    orb('main',O,(26,26,26),10,5)
    for s in sides:
        leaf('silk',O,(53,63*s,0),(27,9*s,0),21,8,Y,'gold')
    part(p+'flute')
    for j in range(9):
        y=(j-4)*18
        h=91+54*cos(j*.8)
        beam('metal',(-4,y,0),(-19,y,h),10,7,8)
        hub('gold',(-19,y,h),10,9,8,Z)
        hub('ink',(-19,y,h+4),7,4,8,Z)
        leaf('silk',(0,y,0),(0,y,h-5),(4,0,0),7,4,Y,None)
    beam('gold',(0,-74,7),(0,74,7),13,n=8)
def scuttle():
    p=PREFIX[1]
    part(p+'coat')
    column('dark',[(-43,11),(-30,26),(1,36),(33,26),(62,19)],10)
    for j in range(6):
        sector(j*tau/6)
        leaf('main',(9,0,-40),(22,0,48),(17,0,0),19,8,Y,'metal',title='Breast scute')
    sector()
    for s in sides:
        for j in range(2):
            leaf('edge',(-16,s*17,16+j*14),(-25,s*(38+13*j),51+j*13),(4,s*7,12),15,7,X,None)
        leaf('light',(13,s*4,-25),(18,s*27,26),(10,s*10,0),10,6,X,'gold')
    rim('gold',(31,0,6),15,4,11,12)
    lens('ink',(36,0,6),12,9,12)
    for s in sides:
        if s==1:pipe('light',[(38,11*s,7),(43,0,-2),(38,-11*s,7)],2,5)
        beam('metal',(-15,s*22,28),(-31,s*38,75),5,3,6)
        beam('light',(-31,s*38,75),(-25,s*34,84),3,.8,6)
        for j in range(3):
            leaf('gold' if j==2 else 'edge',(24,s*12,-17+j*10),(11,s*29,-8+j*10),(4,s*4,0),4,3,Z,None)
    part(p+'claw')
    orb('ink',(-11,0,0),(23,24,19),10,5)
    lens('pulse',(5,0,0),16,12,12)
    for s in sides:
        leaf('light',(-6,s*4,7),(-18,s*24,39),(11,s*5,4),11,6,Y,'gold')
        plate('gold',8,6,[(0,10),(19*s,16),(25*s,7),(12*s,4)])
    part(p+'hip')
    beam('dark',O,(100,0,0),10,7,7)
    orb('gold',O,(17,12,12),7,4)
    leaf('edge',O,(103,0,3),(0,0,10),10,6,Y,None)
    part(p+'shin')
    beam('ink',O,(100,0,0),10,2,7)
    leaf('light',(1,0,0),(80,0,2),(0,0,8),12,5,Y,'metal')
    orb('dark',(98,0,0),(9,6,6),6,4)
    rim('gold',(13,0,0),11,5,9,8)
    for s,tag in zip(sides,'lr'):
        part(p+'pincer_'+tag)
        orb('dark',O,(15,15,14),8,4)
        leaf('main',(0,0,0),(58,s*3,-7),(2,s*8,4),16,11,Z,'gold')
        leaf('edge',(28,s*6,-8),(74,-16*s,-39),(17,s*7,-3),15,8,Y,'light',title='Claw')
        leaf('light',(4,0,0),(60,-22*s,8),(11,-10*s,12),11,5,Z,None)
        lens('lamp',(37,s*9,11),5,9,6)
        for j in range(3):
            leaf('edge',(8+j*8,s*8,4),(20+j*9,s*(26-j*2),12),(6,0,1),8,6,X,'metal')
        pipe('gold',[(8,s*6,-6),(25,s*12,-12),(52,s*6,-21),(68,-10*s,-32)],3,5)
def drift():
    p=PREFIX[2]
    part(p+'hood')
    column('dark',[(-52,14),(-38,21),(-15,23),(-5,40),(19,37),(40,26),(53,9)],10)
    for j in range(8):
        sector(j*tau/8)
        leaf('main'if j%2==0 else 'edge',(9,0,50),(47,0,-11),(13,5,3),19,9,Y,'gold',title='Corolla')
    sector()
    rim('silk',(0,0,-8),43,6,9,16,2)
    rim('lamp',(0,0,-12),42,4,7,16,2)
    for s in sides:
        pipe('gold',[(26,11*s,-9),(31,25*s,7),(25,23*s,29),(18,17*s,40)],3,5)
        pipe('silk',[(5,s*13,-7),(13,s*26,-15),(16,s*21,-21)],4,5)
        for j in range(3):
            x,y,z=22-6*j,s*(31+3*j),6
            plate('lamp',x,7,[(y,z),(y+3*s,z+6),(y+6*s,z),(y+3*s,z-5)])
    column('silk',[(-70,5),(-52,16),(-28,22)],10)
    rim('gold',(0,0,-35),24,6,9,12,2)
    part(p+'pearl')
    lens('ink',(-6,0,0),22,30,10)
    lens('pulse',(4,0,0),17,24,10)
    for s in sides:
        pipe('gold',[(2,18*s,-2),(10,s*13,15),(2,s*4,21)],3,5)
    part(p+'cord')
    beam('main',O,(100,0,0),9,6,6)
    leaf('light',(2,0,0),(76,0,0),(0,0,6),10,6,Y,None)
    part(p+'lash')
    pipe('silk',[O,(42,0,5),(88,0,-5),(100,0,0)],[6,5,3,1],6)
    orb('gold',(1,0,0),(15,8,8),6,4)
    for s,tag in zip(sides,'lr'):
        part(p+'oar_'+tag)
        leaf('light',O,(-21,s*41,36),(-11,3*s,1),21,6,X,'gold')
        leaf('silk',O,(-22,s*36,-19),(3,s*11,0),16,6,X,None)
        leaf('main',O,(5,s*36,7),(7,s*4,4),15,8,X,'gold')
        pipe('gold',[(6,s*1,0),(12,s*12,11),(16,s*20,17),(4,s*30,23)],3,6)
        orb('lamp',(14,s*17,14),(5,5,6),7,4)
def build():
    models.clear()
    cantatrice();scuttle();drift()
    assert set(models)==set(k for row in KEYS for k in row)
    return models
def files():
    OUT.mkdir(exist_ok=True,parents=True)
    def val(v):return format(v,'.3f').rstrip('0').rstrip('.') if abs(v)>=.0005 else '0'
    for i,keys in enumerate(KEYS):
        costs={}
        for key in sorted(set(keys)):
            palette=PALETTE[i]
            lines=[]
            for mat,a,b,c in tris(models[key]):
                color=' '.join(str(v) for v in bytes.fromhex(palette[mat]))
                coords=' '.join(val(v) for v in a+b+c)
                lines.append(f'{color} {coords}\n')
            data=''.join(lines).encode('ascii')
            assert 0<len(lines)<=9300 and len(data)<=1024*1024
            (OUT/(key+'.tri')).write_bytes(data)
            costs[key]=len(lines)
        for q,key in enumerate(keys):
            assert any(m=='pulse' for _,m,*_ in models[key])==((q==1) if i else (q in (1,2,3,6,7,8)))
        print(CAST[i],len(costs),'files',len(keys),'bodies',sum(costs[n] for n in keys),'triangles')
    # Also legal to rerun from a source-only checkout without rewriting code.
    if '--generate-header' in sys.argv:
        f=HERE.parent/'Source/Flux/OpalParts.h'
        f.parent.mkdir(parents=True,exist_ok=True)
        names=['        {'+', '.join('TEXT("'+s+'")' for s in keys)+'}' for keys in KEYS]
        t="""#pragma once
#include "CoreMinimal.h"
#include "OpalMotion.h"

// Generated by Art/OpalForge.py --generate-header
namespace OpalParts
{
inline const TCHAR* Key(int Kind,int N)
{
    static const TCHAR* const Table[3][SummitAct::Capacity]={
"""+',\n'.join(names)+"""
    };
    return Table[Kind][N];
}
inline bool Has(const FString& Candidate)
{
    for(int K=0;K<3;++K)
        for(int J=0;J<OpalAct::Count(K);++J)
            if(Candidate.Equals(Key(K,J),ESearchCase::CaseSensitive))return true;
    return false;
}
}
"""
        f.write_bytes(t.encode())
if __name__=='__main__':
    build();files()
