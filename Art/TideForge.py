"""Tide Garden, original hydroponic world machines. +X faces the player."""
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians
import sys
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content/Models'
CAST=('Tiller','Nectarion','Thundersilk')
PREFIX=('terrace_t_','terrace_n_','terrace_s_')
SHARED='hull heart eye eye lid_l lid_r rim rim phase '
LAYOUT=[
    SHARED+'haunch shin toe '*6+'fore fore claw_l claw_r paddle',
    SHARED+'cane graft stem roots hood '+'lip '*6+'hose bent hose bent '+'bee wing wing '*2,
    SHARED+'cord trail drop '*6+'bridle bridle spindle skirt storm']
KEYS=[[PREFIX[k]+s for s in layout.split()]for k,layout in enumerate(LAYOUT)]
assert [len(s)for s in KEYS]==[32,30,32]
swatches=['ink','dark','main','edge','silk','gold','metal','light','lamp','pulse']
pigments=[
    '0d1834 173640 087769 29c7a4 e3505f e8b447 946040 f4e7bb',
    '210e29 431432 991937 ef4817 f58a34 e7ae48 247769 f7e6a1',
    '0b132c 272258 393bab 746eef e73485 f4c474 a95c54 e1dffa']
PALETTE=[dict(zip(swatches,(p+' fff0ff ff355c').split()))for p in pigments]
TRIM=[(.15,.96,.82),(1,.44,.09),(.55,.31,1)]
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
def shared(k):
    # Central pupil. A refractive-looking stack of opaque caustic strips
    # prevents obscuration from alpha sorting on the moving iris.
    p=PREFIX[k]
    side_count=(8,6,5)[k]
    part(p+'heart')
    oculus('dark',O,[(-45,24),(-17,50),(-7,51),(17,46),(23,39)],16,'Cambium seat')
    rim('gold',(21,0,0),45,6,9,16)
    rim('metal',(28,0,0),40,6,7,16)
    rim('light',(31,0,0),35,3,4,16)
    lens('pulse',(31,0,0),33,25,16,'Vascular heart')
    for j in range(side_count):
        a=tau*(j+.5)/side_count
        radial('gold',27.5,39,a,0,13,9,5,'Iris spur')
    if k==0:
        plate('ink',44,4,[(-6,-11),(0,-18),(6,-11),(6,11),(0,18),(-6,11)],'Slit')
        lens('light',(46,7,10),5,4,8)
    elif k==1:
        rim('ink',(43,0,0),17,4,5,6)
        hub('gold',(44,0,0),6,6,6)
    else:
        for a in (0,pi):rim('main',(43,0,0),19,6,5,8,arc=(a+.22,a+2.92))
        lens('pulse',(45,0,0),8,7,10)
    part(p+'eye')
    # One glowing cell and a white pointer recessed in a dark brake drum.
    oculus('ink',O,[(-44,16),(-21,37),(-11,41),(10,39),(20,33)],14,'Infusion brake')
    rim('metal',(-12,0,0),41,7,8,14)
    rim('gold',(16.8,0,0),36,4,8,18)
    rim('edge',(22,0,0),33,4,8,18)
    rim('light',(26,0,0),31,3.5,5,18)
    lens('pulse',(23,0,0),29,27,16,'Germ')
    if k==0:
        plate('ink',36,5,[(-19,0),(0,-6),(19,0),(0,6)],'Guidance')
    elif k==1:
        for j in range(3):hub('ink',point(12,j*tau/3,36),5,3,6)
    else:
        plate('ink',36,5,[(-10,-6),(-4,-9),(10,6),(4,9)],'Corona')
    for j in range(side_count):
        a=tau*j/side_count
        radial('main',6,36,a,0,25,7,8,'Leaf cap')
        hub('gold',point(36,a,19),3,5,6)
    part(p+'rim')
    rim('dark',O,48,5,17,20)
    rim('gold',(10,0,0),47,4.9,4,20)
    for j in range(side_count):
        a=tau*j/side_count
        radial('gold',0,43.5,a,0,11,14,5,'Tab')
        rim('pulse',(14,0,0),49,6,6,4,arc=(a+.093,a+tau/side_count-.093))
        if k==1:
            radial('silk',3,51,a,0,8,10,10)
    for s,f in zip(sides,('_l','_r')):
        part(p+'lid'+f)
        face('dark',-6,0,0,33,31,86,12,'Collar')
        # Partial shutters. A soft sawtooth edge follows each biological species.
        for j in range(3):
            z=(j-1)*29
            a=(j-1)*.58
            o=(9,-2*s,z)
            tip=(36,-s*(27-6*abs(j-1)),z+sin(a)*17)
            leaf(('metal','main','silk')[k]if j!=1 else 'edge',o,tip,(5,1,3*sin(a)),18,5,
                 (0,0,-s),'gold'if j==1 else 'dark',turn=s*a/3,title='Corneal plate')
        coat('metal',(9,s*6,0),12,11,4)
    part(p+'phase')
    if k==0:
        hub('ink',O,61,48,18)
        rim('metal',(20.4,0,0),62,11,10,18)
        rim('light',(27,0,0),57,3,8,18)
        rim('pulse',(27,0,0),49,7,7,18)
        hub('main',(29,0,0),43,12,12)
        for j in range(3):
            a=j*tau/3
            radial('gold',37,23,a,0,9,33,16)
            hub('pulse',point(31,a,42),4.5,3.6,8)
        coat('edge',(38,0,0),18,14,6)
    else:
        r=81 if k==1 else 53
        rim('ink',O,r,15,18,20,2)
        rim('gold',(0,0,7.2),r+2,9,6,20,2)
        for j in range(6):
            sector(j*tau/6)
            hub('gold',(r,0,1),7,11,8)
            rim('pulse',(0,0,0),r+3,5,9,4,2,(.12,.93))
            if k==2:
                leaf('metal',(r-9,0,1),(r+29,-11,38),(-4,3,7),13,4,Y,None)
        sector()

def tiller():
    p=PREFIX[0]
    shared(0)
    part(p+'hull')
    # Underbody of the pump sits on a revolving hydraulic root. The walker
    # lifts its outer braces to turn while the intake remains planted.
    column('ink',[(-122,33),(-88,46),(-70,62),(-48,78),(-17,83),(16,93),(49,77)],16,tag='Sump')
    column('main',[(-29,93,0,0,1.2),(-11,105,0,0,1.23),(16,100,0,0,1.25),(50,84,0,0,1.23),(67,51,0,0,1.23)],20,tag='Turquoise carapace')
    for z,r,d,h,m in [(-117,51,10,12,'gold'),(-98,52,11,8,'metal'),(-67,71,10,12,'gold'),(-46,83,10,6,'lamp')]:
        rim(m,(0,0,z),r,d,h,16,2)
    for s in sides:
        # Side scutes with hammered dots and inset demarcations.
        for j in range(4):
            x=83-j*39
            y=(52+17*sin(j*.89))*s
            start=(x,14*s,48-abs(x-24)*.11)
            end=(x-29,y+s*71,25+14*j)
            leaf('edge' if j%2==0 else 'main',start,end,(8,0,13),29,17,mul(X,-s),'gold',None,.42*s,'Hydroplate')
            orb('light',(x-14,y+s*38,55+8*j),(6,5,6),7,4)
        for j in range(3):
            gland(80,59*s,25-j*18,7,'gold')
        for z in (-18,-5,8):
            pipe('dark',[(61,75*s,z),(74,77*s,z-3),(87,65*s,z+4),(96,38*s,z+4)],4,6,'Intake grille')
        # A pair of periscopic organic feelers, spotted at their tips.
        pipe('metal',[(42,57*s,31),(41,62*s,77),(23,84*s,108),(22,95*s,122)],[11,8,5,3])
        leaf('silk',(25,82*s,104),(7,121*s,166),(17,6*s,2),15,9,(0,-s,1),'light')
        orb('lamp',(26,100*s,135),(5,5,6),7,4)
        plate('dark',82,18,[(43*s,-50),(68*s,-41),(58*s,-30),(36*s,-24)],'Drain',.86)
    # Ribbed protective hoses on back of shell.
    for x in (-38,-8,22):
        pipe('metal',[(x,-72,36),(x,-39,69),(x,0,80),(x,39,69),(x,72,36)],5,7)
    part(p+'paddle')
    rim('ink',O,148,16,27,28)
    for x in (-14,14):
        rim('gold',(x,0,0),151,8,6,28)
    rim('dark',O,78,13,19,20)
    for j in range(12):
        a=j*tau/12
        beam('metal',point(40,a+.32),point(141,a),7,10,6,'Bucket spoke')
        beam('edge',point(68,a+.25,6),point(131,a+.03,6),4,5,6,'Jade spine')
        radial('metal',0,148,a,0,33,11,30,'Boot')
        radial('edge',0,160,a,0,28,24,26,'Basket')
        radial('silk',0,169,a,0,35,9,31,'Catch scarlet')
        hub('light',point(154,a,17),5,5,8)
        if j%2:rim('lamp',(16,0,0),144,4,4,3,0,(a+.15,a+.4))
    part(p+'haunch')
    beam('dark',(-5,0,0),(101,0,0),15,11,8)
    spine('main',[(7,14,-11,12,4,4),(20,21,-19,19,7,7),(70,24,-15,28,6,7),(90,12,-10,16,3,3)],'Hip spur')
    for s in sides:
        band('edge',20*s,6,[(15,-4),(28,14),(64,26),(76,20),(61,6),(24,-11)],'Seam',.93)
    hub('gold',(94,0,0),14,13,8)
    hub('ink',(100,0,0),20,28,10,Y)
    for s in sides:coat('gold',(100,14*s,0),11,7,3,mul(Y,s))
    part(p+'shin')
    beam('metal',O,(93,0,0),13,8,9)
    spine('main',[(8,7,-7,13,3,2),(25,17,-12,23,4,4),(74,10,-5,13,4,4),(82,8,-3,10,2,3)],'Braced greave')
    leaf('edge',(19,0,14),(77,0,18),(0,0,7),12,6,Y,'light')
    ribbed('gold',(68,0,0),(111,0,0),11,2)
    part(p+'toe')
    spine('ink',[(-19,17,-16,3,4,5),(0,23,-16,10,6,7),(34,17,-16,-1,4,5),(42,9,-16,-8,2,2)],'Plant')
    for s in sides:
        beam('gold',(8,10*s,-3),(43,11*s,-11),8,3,7,'Spade')
    hub('metal',(0,0,2),17,29,10,Y)
    part(p+'fore')
    beam('metal',O,(107,0,0),25,21,10,'Pincer stern')
    for s in sides:pipe('dark',[(0,14*s,0),(36,27*s,-8),(75,30*s,0),(92,11*s,0)],7,7)
    ribbed('gold',O,(100,0,0),27,4)
    for s,f in zip(sides,('l','r')):
        part(p+'claw_'+f)
        # A large curled mandible; its open side leaves a clear sightline at the gold disk.
        for k in sides:
            pipe('dark',[(0,0,0),(-11,s*35,k*43),(-3,s*55,k*54),(24,78*s,k*41),(47,90*s,k*11)],[20,22,19,11,4],8,'Crab claw')
            leaf('silk',(-5,21*s,k*28),(51,94*s,k*11),(0,8*s,46*k),21,14,X,'gold',None,.21,'Pincer')
            leaf('edge',(7,19*s,k*27),(50,95*s,k*13),(0,11*s,35*k),11,7,X,None)
            for j in range(3):
                y=(50+13*j)*s
                beam('light',(5+13*j,y,k*(44-7*j)),(16+12*j,y,k*(22-7*j)),7,1.5,6,'Tooth')
        coat('metal',(0,40*s,0),15,24,6)

def nectarion():
    p=PREFIX[1]
    shared(1)
    part(p+'hull')
    # Oblique-faceted pitcher with a black well sunk inside the fluted rim.
    column('dark',[(-101,31),(-81,56),(-14,81),(13,81),(34,62),(54,65),(77,79),(81,78)],16,pi/16,'Vessel')
    rim('silk',(0,0,78),93,15,13,16,2)
    rim('gold',(0,0,69),87,8,8,16,2)
    rim('lamp',(0,0,82),71,6,7,18,2)
    hub('ink',(0,0,82),66,6,16,Z)
    for j in range(12):
        sector(j*tau/12)
        # Pressed copper and a flared outer rib.
        leaf('main'if j%2 else 'edge',(28,0,-96),(61,0,59),(42,0,2),29,14,Y,'gold' if j%2 else 'silk',None,.21,'Flute')
        if j in (0,1,11):continue
        hub('dark',(90,0,-14),21,6,6)
        hub('gold',(94,0,-14),18,4,6)
        hub('metal',(97,0,-14),13,4,6)
        hub('light',(99,0,-14),8,3,6)
        pipe('gold',[(65,0,46),(72,0,22),(89,0,7)],3)
    sector()
    for j in range(6):
        sector(j*tau/6)
        pipe('gold',[(38,0,80),(33,1,97),(24,3,103),(29,3,122)],4,6)
        orb('silk',(29,3,121),(11,9,14),8,4,'Anther')
        hub('lamp',(31,3,122),5,17,7)
    sector()
    part(p+'cane')
    beam('metal',(-7,0,0),(107,0,0),49,36,12)
    ribbed('gold',O,(100,0,0),47,4)
    part(p+'stem')
    beam('ink',(-18,0,0),(112,0,0),29,31,12)
    for j in range(7):
        a=tau*j/7
        pipe('metal',[point(25,a+.55),point(31,a+.31,45),point(29,a,101)],10,7)
    hub('gold',(5,0,0),42,22,12)
    part(p+'graft')
    beam('metal',(-9,0,0),(111,0,0),32,38,12)
    for j in range(6):
        a=j*tau/6
        pipe('gold',[point(30,a+.81,-11),point(37,a+.39,40),point(34,a,112)],6,6)
    hub('dark',(8,0,0),47,30,12)
    rim('silk',(0,0,0),48,4,11,12)
    part(p+'roots')
    column('dark',[(0,111),(9,126),(20,116),(29,87),(47,56),(51,39)],16,pi/16,'Planted well')
    rim('metal',(0,0,11),127,8,13,16,2)
    for j in range(9):
        sector(j*tau/9)
        leaf('metal',(35,0,19),(185,34,7),(0,-23,43),37,11,Y,'gold',None,.22,'Root leaf')
        leaf('main',(56,3,24),(120,48,105),(10,-24,6),35,12,Y,'silk',None,-.34,'Rosette')
        pipe('ink',[(47,0,20),(89,23,58),(141,52,37),(148,58,17)],[16,11,8,14],7,'Water root')
        orb('gold',(148,58,14),(17,15,14),8,4)
    sector()
    part(p+'hood')
    # Highly visible calyx cap with enamel rays and a scalloped fringe.
    spine('main',[(-17,22,2,31,6,5),(8,48,0,34,10,11),(81,102,-1,29,11,12),(154,82,-2,20,8,8),(179,33,1,18,6,5)],'Raised pitcher hood')
    for s in sides:
        for j in range(3):
            x=31+j*51
            leaf('edge',(x-27,1,23),(x+32,s*(85-9*abs(j-1)),22),(4,4*s,11),20,8,X,'silk',None,s*.26,'Nectar lid')
        pipe('gold',[(-6,25*s,7),(32,54*s,9),(86,96*s,7),(155,77*s,6),(177,28*s,3)],5,8,'Rolled lip')
    hub('ink',O,21,87,10,Y)
    for s in sides:coat('metal',(0,44*s,0),19,11,7,mul(Y,s))
    for j in range(3):
        x=61+j*41
        for k in range(-1,2):
            y=k*42
            hub('silk',(x,y,1),22,10,6,Z)
            hub('gold',(x,y,-5),18,6,6,Z)
            hub('dark',(x,y,-9),13,5,6,Z)
            hub('lamp'if k==0 else 'light',(x,y,-12),8,4,6,Z)
    part(p+'lip')
    leaf('main',O,(104,1,5),(0,6,14),39,11,Y,'gold',None,.22,'Lip')
    leaf('edge',(12,1,-5),(97,4,-1),(1,-7,-11),28,9,Y,'silk')
    hub('metal',O,13,33,9,Y)
    orb('silk',(97,1,4),(10,9,10),8,4)
    part(p+'hose')
    pipe('ink',[(0,0,0),(32,0,-21),(71,-7,-29),(105,0,0)],[26,19,16,20],9)
    pipe('metal',[(0,0,0),(32,0,-13),(71,-7,-25),(105,0,0)],[25,19,17,20],8)
    hub('gold',(100,0,0),24,37,9,Y)
    part(p+'bent')
    pipe('dark',[(0,0,0),(39,0,-10),(76,1,7),(100,0,0)],[18,17,13,20],9)
    for s in sides:
        pipe('metal',[(0,12*s,0),(39,16*s,-10),(76,15*s,7),(100,12*s,0)],6,6)
    for x in (19,29,39):hub('gold',(x,0,-8),21,4,9)
    leaf('edge',(36,0,0),(70,0,34),(9,6,2),19,7,Y,'gold')
    leaf('silk',(41,0,-19),(84,0,-48),(2,0,-6),18,7,Y,'gold')
    part(p+'bee')
    orb('dark',O,(22,11,10),9,5,'Hover body')
    for x in (-8,2):hub('gold',(x,0,0),11,4,9)
    hub('lamp',(18,0,0),8,11,8)
    for s in sides:pipe('ink',[(11,0,3),(16,5*s,15),(23,7*s,18)],1.6,5)
    part(p+'wing')
    leaf('light',O,(33,4,0),(3,3,5),10,2.9,Y,'gold',None,.42,'Wing')

def silk():
    p=PREFIX[2]
    shared(2)
    part(p+'hull')
    # Open-ribbed violet bell and a flared umbrella of stretched kite leaves.
    column('dark',[(-75,50),(-59,64),(-40,91),(2,104),(45,119),(76,106),(107,63),(127,35)],20,pi/20,'Violet bell')
    column('main',[(24,142),(30,148),(49,135),(83,104),(116,59),(121,27)],20,0,'Storm cloud')
    for j in range(10):
        sector(j*tau/10)
        leaf('edge'if j%2 else 'main',(24,0,116),(160,24,20),(23,8,23),40,14,Y,'metal',None,-.45,'Canopy')
        # A suspended water drop at the end of every other conductive spar.
        if j%2:
            pipe('gold',[(123,4,50),(143,14,29),(160,23,18),(164,27,-3)],3)
            orb('lamp',(164,27,-6),(7,7,10),8,4)
        else:
            hub('gold',(115,0,88),9,10,9)
        if j not in (0,1,9):
            pipe('metal',[(43,0,-62),(72,0,-52),(98,0,-18),(107,0,24)],[4,7,8,9],6)
            leaf('silk',(55,2,-48),(136,7,0),(4,2,-15),20,8,Y,None)
    sector()
    for z,r,m in [(-66,63,'gold'),(-41,96,'metal'),(-33,97,'gold')]:
        rim(m,(0,0,z),r,8,8,20,2)
    part(p+'spindle')
    column('ink',[(-72,18),(-51,30),(-35,49),(0,53),(33,31)],12,0,'Hydrofoil')
    for x in (-37,-19,-4):rim('metal',(0,0,x),57,10,9,16,2)
    for j in range(6):
        sector(j*tau/6)
        leaf('silk',(45,0,-4),(21,-17,-77),(12,-6,-5),13,8,Y,'gold',None,.5,'Spinner')
    sector()
    orb('lamp',(0,0,-66),(20,20,24),10,6)
    part(p+'cord')
    beam('main',(-9,0,0),(107,0,0),18,11,8)
    for s in sides:pipe('metal',[(1,0,0),(28,16*s,-3),(74,10*s,2),(102,2*s,0)],6)
    hub('gold',(100,0,0),16,21,8)
    part(p+'trail')
    pipe('edge',[(-10,0,0),(20,8,0),(55,5,0),(103,0,0)],[12,11,9,7],8,'Trailing hose')
    leaf('main',(11,0,0),(90,-6,-9),(6,-1,-9),17,6,Y,'silk',None,.62,'Trailer')
    hub('metal',(97,0,0),11,19,9)
    rim('gold',(99,0,0),12,4,6,10)
    part(p+'drop')
    pipe('metal',[(-7,0,0),(36,-3,-2),(76,2,1),(106,1,0)],[7,5,12,2],8,'Tail harp')
    for s in sides:
        leaf('edge',(22,0,0),(93,1,1),(9,17*s,0),9,5,Z,'gold',None,.23,'Kite')
    orb('lamp',(74,1,0),(14,11,11),8,5)
    part(p+'bridle')
    pipe('ink',[(-6,0,0),(20,0,-19),(61,0,-26),(104,0,0)],[21,17,13,16],8)
    for s in sides:
        pipe('gold',[(0,9*s,0),(20,13*s,-19),(61,12*s,-26),(104,10*s,0)],4)
        leaf('edge',(7,3*s,-3),(58,3*s,-40),(0,21*s,-23),15,7,Y,'metal',None,.6,'Gill')
    hub('metal',(96,0,0),22,13,12)
    hub('light',(89,0,0),18,5,10)
    part(p+'skirt')
    rim('ink',O,154,37,14,24,2)
    rim('gold',(0,0,1),157,9,8,24,2)
    for j in range(12):
        sector(j*tau/12)
        leaf('metal',(143,0,3),(185,38,15),(8,4,9),21,6,Y,'gold',None,.21,'Conducting rim')
        rim('lamp',(0,0,-8),153,8,5,3,2,(.05,.37))
    sector()
    part(p+'storm')
    for j in range(5):
        sector(j*tau/5)
        leaf('metal',(12,3,0),(19,4,85),(26,7,1),13,6,Y,'gold',None,.7,'Lantern cage')
        orb('edge',(20,4,86),(8,8,10),7,4)
    sector()
    column('dark',[(-44,22),(-4,27),(0,24),(7,14)],12)
    rim('gold',O,35,14,12,14,2)
    orb('lamp',(0,0,45),(23,23,33),11,6)
    hub('metal',(0,0,44),7,90,10,Z)

def enhance(i,name):
    global current,offset,spin,basis
    current=models[PREFIX[i]+name]
    offset=O;spin=basis=0

def decorative():
    global spin
    # Three shutters have different seam profiles when closed. Cream witness
    # marks separate the plate from the orange counter masks and cyan tissue.
    for i in range(3):
        for s,sfx in zip(sides,['l','r']):
            enhance(i,'lid_'+sfx)
            cover=(('edge','main'),('edge','silk'),('main','metal'))[i]
            # Tapered hinge ram and spring leaves carry the lid, not a decal.
            beam('metal',(8,s*4,0),(45,s*1,0),9,8,8,'Iris strut')
            rim('gold',(42,s*1,0),10,3,7,9)
            path=[(-1,-29),(-18,-38),(-35,-28),(-44,0),(-35,28),(-18,38),(-1,29),(6,0)]
            plate('ink',43+s,10,[(y*s,z)for y,z in path],'Aperture door',.86)
            path=[(-2,-24),(-18,-33),(-32,-24),(-41,0),(-32,24),(-18,33),(-2,24),(3,0)]
            plate(cover[0],49+s,6,[(y*s,z)for y,z in path],'Enamel face',.83)
            if s==-1:
                # Overlapping latch on the left shutter, stepped in front of
                # its opposite number to keep the plates out of one another.
                plate('dark',61,9,[(27,-20),(42,-25),(55,-12),(55,12),(42,25),(27,20)],'Shutter clasp')
                face('gold',57,29,0,16,10,26,4)
                hub('gold',(66,42,0),11,5,8)
                hub('ink',(69,42,0),7,4,6)
                hub('metal',(72,42,0),3.3,4,6)
            if i==0:
                plate('dark',53+s,4,[(s*y,z)for y,z in [(-11,0),(-26,-21),(-35,0),(-26,21)]],'Oar')
                beam('gold',(54+s,-27*s,-11),(54+s,-27*s,11),2,n=5)
            elif i==1:
                hub('ink',(53+s,-21*s,0),14,4,6)
                hub('gold',(56+s,-21*s,0),11,3,6)
                hub('main',(58+s,-21*s,0),7,2,6)
            else:
                for j in (-1,0,1):
                    leaf('edge',(51+s,-7*s,j*15),(54+s,-30*s,j*11+4),(6,0,0),6,2,Z,'light')
            for j in sides:
                hub('gold',(52+s,-11*s,18*j),4,4,7)
                hub('ink',(55+s,-11*s,18*j),2,3,6)
        enhance(i,'rim')
        for j in range((4,6,5)[i]):
            a=j*tau/(4,6,5)[i]
            if i==0:
                radial('metal',-4,49,a,0,18,14,16,'Top catch')
                radial('light',5.1,50,a,0,9,11,11)
                radial('dark',9,49,a,0,5,7,7)
            elif i==1:
                spin=a
                leaf('edge',(0,43,0),(-1,68,11),(9,2,-4),16,6,Z,'gold',title='Saffron tooth')
                spin=0
            else:
                spin=a
                plate('metal',-4,11,[(37,-10),(73,11),(49,9),(39,6)],'Sail')
                plate('silk',3.8,5,[(42,-5),(66,8),(45,5)],'Eye streamer')
                spin=0
        enhance(i,'heart')
        for j in range(8):
            a=(j+.5)*tau/8
            hub('dark',point(39,a,28),3.5,10.6,7)
            hub('light',point(39,a,33.7),2,4,6)
    enhance(0,'hull')
    # The wash grille forms one continuous amber band around the open sump.
    for j in range(10):
        sector(j*tau/10)
        pipe('main',[(29,0,-119),(51,0,-116),(58,0,-77),(75,0,-52)],8,7)
        hub('metal',(52,0,-106),6.5,15,8)
        hub('light',(59,0,-106),3.5,7,8)
        pipe('metal',[(39,9,-99),(46,15,-85),(70,22,-52)],4)
    sector()
    for s in sides:
        face('main',67,47*s,-27,19,47,42,12)
        for j in range(3):
            face('ink',78,50*s,-32+j*9,8,36-j*4,7,2)
            face('gold',83,52*s,-32+j*9,4,31-j*6,2)
        for j in range(4):
            x=-58+29*j
            beam('metal',(x,77*s,17),(x,108*s,27+7*(3-j)),7,9,6,'Shoulder brace')
            orb('dark',(x,108*s,27+7*(3-j)),(11,12,10),7,4)
            orb('gold',(x,114*s,27+7*(3-j)),(8,11,8),7,4)
    enhance(0,'paddle')
    for j in range(12):
        a=j*tau/12
        hub('ink',point(154,a,18),3,8,6)
        radial('gold',18,169,a,0,6,4,26,'Crimper')
        if j%2==0:
            spin=a
            leaf('silk',(7,72,0),(8,137,7),(4,-3,11),9,5,Z,'light',title='Rotor vane')
            spin=0
    enhance(0,'toe')
    for s in sides:
        hub('metal',(0,15*s,2),11,9,8,Y)
        hub('light',(0,19*s,2),5,7,7,Y)
    enhance(0,'fore')
    for s in sides:
        beam('light',(7,s*18,-13),(91,s*21,-15),6,5,6)
    for s,sfx in zip(sides,['l','r']):
        enhance(0,'claw_'+sfx)
        for j in sides:
            leaf('main',(-9,s*31,29*j),(12,84*s,74*j),(-11,3*s,12*j),16,10,X,'silk')
            for k in range(3):
                x=-2+k*9
                y=s*(37+k*13)
                z=j*(53-2*k)
                hub('gold',(x+16,y,z),5,18,7)
                hub('dark',(x+23,y,z),2.8,8,6)
    # Nectarion secretes amber through a blood-orange fringe with a dry
    # honeycomb underside. The inflorescence retains green underleaves.
    enhance(1,'hull')
    for j in range(8):
        sector(j*tau/8)
        path=[(68,1,-54),(96,0,-75),(113,4,-86),(121,6,-120)]
        leaf('metal',path[0],path[-1],(19,0,14),30,11,Y,'light',title='Skirt')
        leaf('silk',(54,3,-58),(119,6,-105),(21,0,13),14,8,Y,'main')
        k=9 if j%2 else 19
        pipe('gold',[(75,0,69),(87,0,62),(96,3,51),(95,3,41-k)],3,6,'Nectar channel')
        orb('silk',(95,3,42-k),(7,7,10),7,4)
    sector()
    enhance(1,'roots')
    for j in range(6):
        sector(j*tau/6)
        leaf('dark',(42,0,24),(142,11,14),(56,21,25),23,7,Y,'gold',title='Hard root')
        hub('metal',(120,0,12),12,16,8)
        hub('light',(130,0,12),6,6,8)
    sector()
    enhance(1,'hood')
    for s in sides:
        pipe('light',[(46,s*63,3),(91,s*93,1),(132,s*84,4)],3.6,7)
        for j in range(3):
            x=36+j*48
            y=(66+13*(1-abs(j-1)))*s
            leaf('main',(x,y,7),(x+34,y+s*17,-8),(1,3*s,-2),9,5,X,'gold',title='Lid scale')
    enhance(1,'bent')
    pipe('gold',[(13,0,0),(20,0,21),(40,0,19),(74,0,11),(90,0,1)],5,7,'Infusion')
    for j in range(3):
        x=40+13*j
        hub('main',(x,0,-14),18-j*2,36-2*j,6,Y)
        hub('silk',(x,0,-14),13-j*2,41-2*j,6,Y)
    # A miniature canopy of suspended coral-shaped kite vanes surrounds
    # the lamp. The cage and canopy turn in opposite directions.
    enhance(2,'storm')
    for j in range(5):
        sector(j*tau/5)
        leaf('silk',(29,0,41),(67,-22,83),(3,1,10),15,7,Y,'light',title='Conductive plume')
    sector()
    enhance(2,'hull')
    for j in range(10):
        sector(j*tau/10)
        pipe('metal',[(23,0,108),(74,8,114),(133,16,67),(163,21,21)],[6,7,6,4],7)
        leaf('silk',(41,0,116),(136,15,65),(15,4,19),10,5,Y,None,title='Cap seam')
        hub('gold',(128,14,74),9,14,9)
        hub('dark',(134,14,74),6,5,7)
        hub('light',(137,14,74),4,5,7)
    sector()
    enhance(2,'bridle')
    for s in sides:
        leaf('silk',(11,3*s,-5),(46,17*s,-69),(0,13*s,-11),19,7,Y,'gold',title='Stinging barbel')
        pipe('gold',[(6,9*s,-2),(20,16*s,-28),(42,18*s,-51),(52,17*s,-63)],[6,4,4,2],6)
        hub('lamp',(48,17*s,-61),5,11,8)
    enhance(2,'cord')
    for s in sides:
        beam('metal',(25,12*s,0),(57,12*s,0),7,4,7)
        leaf('edge',(11,4*s,-3),(74,21*s,-37),(-4,16*s,2),15,7,X,None,title='Rib')
    enhance(2,'skirt')
    for j in range(6):
        sector(j*tau/6)
        leaf('main',(132,0,0),(212,21,45),(11,24,6),24,9,Z,'light',title='Kitewing')
    sector()

def build():
    models.clear()
    tiller();nectarion();silk();decorative()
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
            assert any(m=='pulse' for _,m,*_ in models[key])==(q in (1,2,3,6,7,8))
        print(CAST[i],len(costs),'files',len(keys),'bodies',sum(costs[n] for n in keys),'triangles')
    # Also legal to rerun from a source-only checkout without rewriting code.
    if '--generate-header' in sys.argv:
        f=HERE.parent/'Source/Flux/TideParts.h'
        f.parent.mkdir(parents=True,exist_ok=True)
        names=['        {'+', '.join('TEXT("'+s+'")' for s in keys)+'}' for keys in KEYS]
        t="""#pragma once
#include "CoreMinimal.h"
#include "TideMotion.h"

// Generated by Art/TideForge.py --generate-header
namespace TideParts
{
inline const TCHAR* Key(int Kind,int N)
{
    static const TCHAR* const Table[3][SummitAct::Capacity]={
"""+',\n'.join(names)+"""
    };
    return Table[Kind-SummitAct::Nacre][N];
}
inline bool Has(const FString& Candidate)
{
    for(int K=SummitAct::Nacre;K<=SummitAct::Weaver;++K)
        for(int J=0;J<TideGarden::Count(K);++J)
            if(Candidate.Equals(Key(K,J),ESearchCase::CaseSensitive))return true;
    return false;
}
}
"""
        f.write_bytes(t.encode())
if __name__=='__main__':
    build();files()
