"""Summit wardens. Local +X points forward. Units are centimetres in all native assets."""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
CAST=('Nacre','Anvil','Weaver')
PREFIX=('summit_n_','summit_a_','summit_w_')
SHARED='hull heart eye eye guard_l guard_r rim rim phase '
LAYOUT=[
    SHARED+'thigh shin foot thigh shin foot arm lower mantle arm lower mantle fan_l fan_r banner_l banner_r crest_l crest_r',
    SHARED+'wheel wheel wheel wheel vent vent ram ram lever lever stack stack drive drive shock shock',
    SHARED+'high_l mid_l low_l high_r mid_r low_r tape tape tassel tape tape tassel elbow elbow cloak_l cloak_r barb_l barb_r orbit orbit']
KEYS=[[PREFIX[k]+s for s in layout.split()] for k,layout in enumerate(LAYOUT)]
assert list(map(len,KEYS))==[27,25,29]
# Eight authored finishes per boss plus two signal masks.
swatches=['ink','dark','main','edge','silk','gold','metal','light','lamp','pulse']
pigments=[
    '0b0c23 24233c 62275c b34d79 f29aa0 f5bb58 398d96 f6e6da',
    '090f1b 232539 853333 e45019 e58c69 eab03d 518484 efe5c9',
    '0e0d27 28204a 563fb0 9970e9 b32752 f1b756 2e97a9 faecd4']
PALETTE=[dict(zip(swatches,(s+' fff0ff ff355c').split())) for s in pigments]
TRIM=[(.25,.96,1),(1,.34,.07),(.58,.38,1)]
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
def nutwheel(x,y,z,r,count,size=6,outer='metal'):
    for j in range(count):
        a=(j+.5)*tau/count
        gland(x,y+r*cos(a),z+r*sin(a),size,outer)
def fit_after(index,mapper):
    for i in range(index,len(current)):
        title,m,vs,fs=current[i]
        current[i]=title,m,[mapper(*v) for v in vs],fs
def sculpt(mat,rows,n=24,label='Contour'):
    # Superellipse loft. Rows are height, depth center, width center, radii and curvature.
    rings=[]
    for z,x,y,a,b,g in rows:
        def curve(q):return abs(q)**g*(-1 if q<0 else 1)
        rings.append([(x+a*curve(cos(j*tau/n)),y+b*curve(sin(j*tau/n)),z) for j in range(n)])
    loft(label,mat,rings)
def wrap(m,x,d,s,points,label='Panel',taper=.91,slant=.21):
    def apply(a,b,c):return (a-abs(b)*slant,b,c)
    k=len(current)
    plate(m,x,d,[(s*y,z) for y,z in points],label,taper)
    fit_after(k,apply)
def fitting(m,x,y,z,w,h,depth,s=1,label='Facing',r=1):
    face(m,x,s*y,z,depth,w,h,r,label)
def cable(m,s,path,r=1,n=7,label='Cord'):
    pipe(m,[(x,s*y,z) for x,y,z in path],r,n,label)
def fastener(p,s=1,r=.95,metal='silver',axis=0):
    x,y,z=p
    v=X if axis==0 else mul(Y,s) if axis==1 else Z
    q=(x,s*y,z)
    hub('ink',q,r,.62,8,v,'Seat')
    hub(metal,add(q,mul(v,.31)),.61*r,.48,6,v,'Hex')
def jewel(m,p,w,h,d,n=4,label='Gem'):
    x,y,z=p
    loft(label,m,[[(x+t,y+r*w*cos(j*tau/n),z+r*h*sin(j*tau/n)) for j in range(n)] for t,r in ((-d*.5,.79),(.08*d,1),(.5*d,.34))])

def mirrored(source,target):
    models[target]=[(t,m,[(x,-y,z) for x,y,z in pts],[f[::-1] for f in faces])
        for t,m,pts,faces in models[source]]
def rolled(a=0):
    global spin
    spin=a
def arc(m,p,r,w,d,b,e,n=9,title='Crescent'):
    rim(m,p,r,w,d,n,arc=(radians(b),radians(e)),label=title)
def crest(m,x,y,z,w,h,d,turn=0):
    # Cut lozenge in an enamel channel.
    rolled(turn)
    plate(m,x,d,[(y,z+h),(y+w,z),(y,z-h),(y-w,z)],'Facet',.82)
    rolled()
def put(i,s):part(PREFIX[i]+s)
def pair(i,s):mirrored(PREFIX[i]+s+'_r',PREFIX[i]+s+'_l')
def pin(x,y,z,r=2):
    hub('dark',(x,y,z),r,1.4,6)
    hub('gold',(x+.78,y,z),r*.51,1,6)
def lantern(i):
    # Optical heart behind the armored shutter, matched to the actual shot socket.
    put(i,'heart')
    n=[24,12,20][i]
    oculus('ink',(0,0,0),[(-40,24),(-22,42),(2,43),(11,38)],n)
    rim('gold',(7,0,0),42,5,6,n)
    rim('metal',(13,0,0),38,4.8,8,n)
    rim('dark',(16,0,0),34,3,6,n)
    if i==0:
        oculus('pulse',(0,0,0),[(10,31),(18,31),(25,25),(30,17),(32,10)],28,'Great pearl')
        crest('light',31,0,0,2.7,13,3)
        crest('light',31.4,0,0,12,2,2)
    elif i==1:
        hub('pulse',(18,0,0),31,15,12)
        for j in range(-2,3):
            box('ink',26,j*10,0,1.2,1.7,44-3*j*j)
        rim('gold',(25,0,0),32,2.7,5,12)
    else:
        jewel('pulse',(18,0,0),33,33,23,10,'North star')
        rim('pulse',(17,0,0),32,3.6,5,20)
        for j in range(5):crest('light',25,21,0,8,.91,3,tau*j/5)
    for j in range(8):
        rolled(tau*j/8)
        pin(15,37,0,2.8)
        box('gold',17,34,0,6,4,6)
        rolled()
    put(i,'eye')
    n=[20,12,16][i]
    oculus('dark',(0,0,0),[(-41,12),(-27,25),(-12,32),(9,32),(17,27)],n)
    rim('gold',(12,0,0),32.6,5.5,8,n)
    rim('ink',(17,0,0),28,4.2,5,n)
    if i==0:
        lens('pulse',(16,0,0),24.7,25,20,'Silver tide')
        crest('ink',28,0,0,4,17,2.5)
        crest('light',29,0,6,2,4,1)
    elif i==1:
        oculus('pulse',(0,0,0),[(9,25),(20,25),(25,20)],12,'Flare')
        for j in range(3):
            rolled(tau*j/3+pi/2)
            plate('ink',25,3,[(12,-4),(24,-2),(24,2),(12,4)],'Shutter')
        rolled()
        hub('light',(26,0,0),7,2.5,6)
    else:
        lens('pulse',(15,0,0),25,24,8,'Violet seed')
        for j in range(4):crest('dark',26.4,15,0,9,2,2,tau*j/4+pi/4)
        jewel('light',(26,0,0),4,4,3)
    put(i,'rim')
    rim('main',(5,0,0),40,7,12,24)
    rim('gold',(11,0,0),41,2,4,24)
    rim('pulse',(11,0,0),37.5,2.5,3,24)
    count=[6,8,4][i]
    for j in range(count):
        a=tau*j/count
        rolled(a)
        if i==0:
            plate('metal',4,12,[(37,-10),(53,-4),(59,7),(39,7)],'Tidal vane',.81)
            plate('light',10,4,[(39,-6),(54,3),(41,4)],'Shell tip',.8)
        elif i==1:
            face('dark',5,43,0,18,12,12,2)
            face('edge',14,44,0,3,9,9,1.6)
        else:
            plate('gold',5,9,[(37,-11),(48,-8),(63,0),(47,7),(37,7)],'Coronet',.9)
            plate('silk',10,4,[(40,-6),(57,0),(41,6)],'Compass',.8)
        pin(14,39,0,2.4)
        rolled()

def piston(unit,r,caps='gold',base='dark',bellows=3):
    # Pivot origin and distal joint coincide with the endpoints of the solver span.
    oculus(base,(0,0,0),[(-.43*r,.73*r),(0,r),(.42*unit,r),(.52*unit,.84*r),(.64*unit,.82*r)],10)
    hub('metal',(.76*unit,0,0),r*.61,.51*unit,10)
    for k in range(bellows):hub(caps,(unit*(.20+k*.109),0,0),1.048*r,.048*unit,10)
    hub('ink',(.61*unit,0,0),.88*r,.11*unit,10)
    hub(caps,(unit*.91,0,0),.84*r,unit*.19,10)
    hub('dark',(unit,0,0),r*.86,r*1.89,10,Y)
    for s in sides:
        hub(caps,(unit,s*r*.97,0),r*.61,r*.24,10,Y)
        hub('ink',(unit,s*r*1.11,0),r*.33,r*.17,6,Y)
        pipe('ink',[(0,s*r*.62,.31*r),(unit*.23,s*r*.96,.66*r),
            (unit*.74,s*r*.85,.61*r),(unit,s*r*.55,.45*r)],.126*r,6)

def nacre():
    lantern(0)
    put(0,'hull')
    # Plum cuirass wrapped around an offset double valve. The rose port is a
    # separate mechanism from the counters, framed between the shoulder pins.
    sculpt('dark',[(-96,-11,0,29,47,.68),(-72,-3,0,45,69,.69),
        (-45,0,0,47,61,.63),(7,-2,0,62,72,.79),(49,-1,0,55,88,.64),
        (72,-6,0,46,69,.87),(97,-12,0,33,45,.85)],24,'Inner mantle')
    sculpt('main',[(-84,-10,0,42,61,.62),(-66,-3,0,51,74,.73),(-55,0,0,53,68,.8)],16,'Girdle')
    sculpt('gold',[(-63,-3,0,52,74,.68),(-58,0,0,54,71,.71)],16,'Girdle edge')
    for s in sides:
        wrap('main',58,24,s,[(6,42),(43,70),(73,68),(88,43),(49,-33),(21,-52)],'Cupped breastplate',.93,.18)
        wrap('edge',69,7,s,[(23,37),(58,65),(75,60),(47,-20),(33,-32)],'Mother of pearl',.9,.16)
        wrap('gold',71,6,s,[(33,-27),(74,57),(76,49),(43,-23)],'Catch',.84,.16)
        wrap('dark',50,17,s,[(4,-53),(44,-33),(72,-49),(62,-82),(17,-76)],'Hip apron')
        wrap('silk',59,6,s,[(14,-53),(45,-38),(64,-50),(51,-68),(18,-70)],'Etched apron')
        for k in range(3):
            cable('gold',s,[(19,39+k*7,-73),(27,45+k*7,-32),(31,54+k*7,-27),(9,63+k*7,32)],2.3,7)
            plate('main',-46-4*k,22,[(s*7,75-36*k),(s*67,41-36*k),(s*55,24-36*k),
                (s*26,13-36*k),(s*7,12-36*k)],'Dorsal scale')
        cable('metal',s,[(-36,34,-38),(-74,49,-13),(-82,60,31),(-64,48,64)],7)
        for k in range(4):
            pin(43, s*(27+9*k),-63+3*k,3.4)
            plate('gold',-76,3,[(s*(18+k*7),27),(s*(21+k*7),33),(s*(23+k*7),15)],'Flute')
    oculus('ink',(0,0,20),[(26,58),(63,61),(74,52)],24)
    rim('gold',(67,0,20),57,7,11,28)
    rim('lamp',(73,0,20),54,3,5,28)
    for j in range(12):
        angle=360*j/12
        arc('metal',(76,0,20),58,4,7,angle-10,angle+10,4)
    crest('gold',54,0,-61,15,20,9)
    crest('lamp',59,0,-61,8,14,4)
    # The two shields open on trailing hinges with an inlaid split tide symbol.
    put(0,'guard_r')
    plate('ink',0,12,[(-25.78,-55),(5,-55),(25,-27),(25,23),(9,53),(-25.78,56)],'Underlip')
    plate('gold',6,9,[(-25.7,-52),(4,-52),(26,-27),(26,20),(7,52),(-25.7,55)],'Brass shell',.959)
    plate('main',11,4,[(-23,-48),(1,-48),(23,-23),(23,18),(4,48),(-23,51)],'Champleve',.94)
    for j in range(5):
        y=j*9-21
        k=j*j*1.5
        strap('edge' if j%2 else 'silk',[
            ((14,-20+4*j,-44),(14,-16+4*j,-43)),
            ((17,y,-6),(17,y+7,-6)),((14,y,42-k),(14,y+6,42-k))],(.85,0,0),'Fluted shell')
    arc('dark',(18,-25.8,0),24,20,5,-88,88,10)
    arc('gold',(21,-25.8,0),23,3.4,4,-86,86,12)
    plate('metal',22,3,[(-25,-16),(-12,0),(-25,16)],'Split tide')
    for z in [-35,35]:pin(18,-14,z,3)
    pair(0,'guard')
    box('dark',-7.3,-26.5,0,1.6,4,98,'Return flange')
    put(0,'phase')
    oculus('main',(0,0,0),[(-26,18),(-9,38),(16,40),(31,32)],18)
    rim('gold',(31,0,0),35,6,6,20)
    for i in range(8):
        a=i*tau/8
        rolled(a)
        plate('edge',18,11,[(31,-12),(46,4),(37,11),(27,9)],'Coral shoulder')
        pin(35,32,0)
    rolled()
    hub('dark',(33,0,0),27,6,18)
    rim('pulse',(37,0,0),24,3.5,5,20)
    for j in range(3):
        rolled(tau*j/3)
        plate('gold',39,4,[(4,-10),(16,-4),(18,6),(7,4)],'Oscillator')
    rolled()
    lens('pulse',(40,0,0),8,7,12)
    put(0,'thigh')
    piston(60,21,'gold','main')
    put(0,'shin')
    piston(60,18,'metal')
    for s in sides:
        band('main',s*13,11,[(2,7),(4,-13),(44,-21),(58,-18),(45,-2)],'Shin guard',.87)
        band('silk',s*18.5,3,[(6,2),(12,-9),(44,-17),(38,-8)],'Ridge')
    put(0,'foot')
    spine('ink',[(-32,20,-23,-11,3,4),(19,29,-23,-8,3,5),(51,17,-23,-14,2,3)],'Sole')
    spine('main',[(-30,18,-12,10,5,6),(-4,25,-14,18,6,8),(30,24,-15,4,4,6),(47,15,-15,-6,2,4)],'Sabaton')
    for y in [-15,0,15]:
        side('silk',39-(4 if y else 0),y,-9,28,12,16,5,'Toe')
        side('gold',48.8-(4 if y else 0),y,-11,15,10,13,4,'Spur')
    for s in sides:
        hub('metal',(-4,s*23,1),12,6,12,Y)
        hub('gold',(-4,s*27,1),7,3,8,Y)
    put(0,'arm')
    piston(92,19,'gold','metal')
    put(0,'lower')
    piston(101,17,'edge')
    for s in sides:
        pipe('gold',[(3,s*14,1),(16,s*23,4),(54,s*24,8),(89,s*17,1)],2.8,7)
    put(0,'mantle')
    sculpt('main',[(-27,0,0,23,27,.65),(-5,0,0,40,40,.8),(19,-3,0,37,33,.87),(36,-7,0,22,24,.71)],14,'Pauldron')
    for j in range(3):
        z=-16+11*j
        plate('edge',32-j,10,[(-28,z+4),(-27,z+13),(0,z+2),(27,z+13),(28,z+4),(0,z-8)],'Lamella')
    hub('metal',(30,0,6),21,27,16)
    rim('gold',(42,0,6),21,4,7,20)
    jewel('silk',(48,0,6),13,16,12,8)
    put(0,'fan_r')
    # Fan ribs are individually swept so the shell turns silver as it opens.
    hub('main',(0,19,26),37,24,16)
    arc('gold',(0,0,0),92,8,13,4,91,22)
    arc('dark',(-3,0,0),138,5,7,9,86,24)
    for j in range(8):
        a=radians(11+10.2*j)
        r=142+55*sin(radians(j*12.4))
        rolled(a)
        def fan(m,x,w,t):
            strap(m,[((x,27+.14*x,-3),(x,27+.14*x,3)),((x-8,97,-10*w),(x-8,97,10*w)),
                ((x-3,r-19,-16*w),(x-3,r-19,16*w)),((x+4,r-3,-12*w),(x+4,r-3,12*w)),
                ((x+6,r+5-.14*x,-4*w),(x+6,r+5-.14*x,4*w))],(t,0,0),'Valve flute')
        fan('main',-3,1.07,5)
        fan('edge' if j%2 else 'silk',3,.87,2)
        pipe('gold',[(7,26,0),(-1,97,0),(4,r-19,0),(11,r+3,0)],[2,3,2.1,3.2],7)
        plate('light',10,5,[(r-35,-2),(r-8,-10),(r+5,-5),(r+6,5),(r-11,10)],'Pearl tip',.92)
        jewel('metal',(14,r-8,0),7,5,5,6)
    rolled()
    pair(0,'fan')
    put(0,'banner_r')
    for i in range(3):
        y=i*12
        t=14+i*5
        strap('main' if i%2 else 'edge',[
            ((-7,y,12),(0,y+t,12)),((-19,y+8,-31),(-12,y+t+12,-32)),
            ((-33,y+14,-79+11*i),(-31,y+23,-78+11*i))],(2,0,0),'Petal')
        pipe('gold',[(0,y+4,10),(-13,y+12,-30),(-29,y+19,-76+11*i)],1.9)
    pair(0,'banner')
    put(0,'crest_r')
    hub('gold',(0,0,0),14,31,12)
    plate('metal',7,18,[(-10,-9),(20,2),(24,38),(11,67),(-6,15)],'Mantle spur',.91)
    plate('light',16,7,[(-4,6),(17,17),(11,60)],'Tip')
    pin(18,0,0,6)
    pair(0,'crest')

def anvil():
    lantern(1)
    put(1,'hull')
    # Two axle furnace on a trussed carriage. Exposed underbody and service deck.
    spine('dark',[(-150,50,-61,7,17,20),(-111,51,-87,41,11,16),(75,53,-83,45,14,14),
        (138,54,-62,8,9,20)],'Forged keel')
    for x in [-85,85]:
        hub('ink',(x,0,-69),27,185,12,Y,'Live axle')
        for s in sides:
            hub('metal',(x,s*53,-69),33,9,12,Y)
            band('gold',s*54,6,[(x-43,-42),(x-36,-55),(x+41,-65),(x+36,-46)],'Suspension')
    crown('ink',-6,0,16,297,219,11,21,'Deck')
    crown('gold',-6,0,23,286,216,5,20,'Hazard trim')
    spine('main',[(-125,63,11,80,11,20),(-73,88,14,114,8,19),
        (58,84,14,111,11,18),(116,65,7,78,10,14)],'Kiln')
    crown('metal',-35,0,101,157,172,19,14)
    for s in sides:
        side('dark',-49,s*90,61,109,31,96,15,'Cooling manifold')
        for j in range(7):
            x=-93+j*14
            side('main',x,s*106,60,9,17,77,3,'Flange')
            side('gold',x,s*112,40,8,6,10,2)
        cable('ink',s,[(-102,68,56),(-96,97,92),(-28,91,98),(23,69,64)],8.5)
        cable('gold',s,[(-109,77,48),(-102,91,83),(-28,85,87),(23,63,63)],3.5)
        wrap('ink',145,27,s,[(4,-55),(51,-61),(83,-28),(83,-8),(18,16),(3,11)],'Push bar',.93,.06)
        wrap('edge',159,8,s,[(7,-48),(47,-54),(78,-26),(77,-10),(16,7),(8,5)],'Guard',.92,.07)
        for j in range(4):
            y=19+j*10
            wrap('dark',163,3,s,[(y,-40),(y+6,-42),(y+18,-15),(y+12,-13)],'Safety stripe',.98,.07)
        pin(156,s*67,-22,4)
        face('dark',-147,s*42,7,17,43,47,8)
        for j in range(4):box('metal',-157,s*42,-7+j*9,8,35,4)
        hub('dark',(35,s*83,77),32,48,12,Y)
        hub('gold',(35,s*106,77),25,6,12,Y)
        hub('ink',(35,s*111,77),16,8,8,Y)
    # Paired radiator lines arc around the brightly marked battery.
    face('dark',87,0,50,46,149,110,15)
    rim('ink',(111,0,55),59,19,32,16)
    rim('gold',(127,0,55),55,6,6,16)
    for s in sides:
        face('main',114,s*63,55,35,31,87,9)
        for j in range(6):
            face('dark',134,s*65,23+j*13,9,22,8,1.9)
            face('lamp' if j%2 else 'edge',139,s*65,23+j*13,2,19,3)
        cable('gold',s,[(77,59,85),(89,73,111),(109,61,129),(104,15,121),(88,11,91)],5,9)
    face('dark',69,0,106,57,121,31,9)
    for j in range(9):face('metal',97,-48+j*12,106,6,6,23,1)
    face('gold',99,0,111,5,50,23,4)
    for j in range(-2,3):face('ink',102,j*8,111,6,3,14)
    for v,c in [(1,'r'),(-1,'l')]:
        put(1,'guard_'+c)
        plate('dark',-2,15,[(-59,-v*16),(-58,v*18),(-44,v*25),(43,v*25),(60,v*15),
            (60,-v*14),(52,-v*24.72),(-51,-v*24.72)],'Locker',.97)
        face('edge',6,0,v*3,8,109,41,7)
        face('ink',11,0,v*6,7,96,23,5)
        for j in range(8):
            y=-44+j*11
            plate('gold' if j%2 else 'metal',15,5,[(y,-4*v),(y+6,-4*v),(y+11,15*v),(y+5,15*v)],'Teeth')
        box('light',11,0,-v*17,6,93,5)
        for s in sides:pin(13,51*s,0,4)
    put(1,'phase')
    column('dark',[(-16,36),(5,49),(42,49),(61,36)],16)
    for z in [5,43]:rim('gold',(0,0,z),53,11,9,16,2)
    for j in range(12):
        sector(tau*j/12)
        face('main',49,0,23,10,20,30,3)
        face('pulse',55,0,23,5,8,22,2)
        face('edge',43,0,58,15,16,24,4)
    sector()
    hub('pulse',(0,0,61),31,12,16,Z)
    rim('metal',(0,0,66),39,8,12,16,2)
    hub('ink',(0,0,67),16,16,12,Z)
    put(1,'wheel')
    # Wide metal shoes, separate raised traction blades and a recessed wheel well.
    hub('ink',(0,0,0),59,51,28,Y)
    for j in range(18):
        a=tau*j/18
        # Roll tools in XY first, then rotate the wheel into XZ about X.
        k=len(current)
        sector(a)
        face('dark',60,0,0,6,17,56,3)
        box('metal',63,0,0,1.3,6,45)
        sector()
        fit_after(k,lambda x,y,z:(x,-z,y))
    for s in sides:
        rim('main',(0,26*s,0),55,12,7,24,1)
        rim('gold',(0,29*s,0),54,3,4,24,1)
        hub('metal',(0,25*s,0),39,6,16,Y)
        hub('dark',(0,30*s,0),27,14,12,Y)
        hub('edge',(0,38*s,0),17,6,8,Y)
        for j in range(8):
            a=tau*j/8
            hub('ink',(32*cos(a),s*29,32*sin(a)),5.5,7,6,Y)
            hub('gold',(20*cos(a),s*37,20*sin(a)),3,4,6,Y)
    put(1,'vent')
    side('dark',-5,0,26,36,26,83,6,'Fin')
    side('edge',0,0,60,33,32,32,5)
    for j in range(4):
        z=14+j*11
        face('ink',17,0,z,8,31,9,2)
        box('lamp',21,0,z,2,19,3)
    face('gold',15,0,69,6,29,8,1)
    put(1,'ram')
    column('ink',[(-106,21),(-96,29),(-60,29),(-54,23),(18,23),(29,30),(58,26)],12)
    for z in [-64,-47,-35,-23,35,46]:hub('gold',(0,0,z),29.65,6,12,Z)
    side('dark',0,0,0,85,77,61,13,'Ram jacket')
    crown('main',0,0,-86,77,76,39,13,'Forging hammer')
    crown('edge',0,0,-91,80,80,12,14)
    crown('gold',0,0,-105,78,78,7,11)
    side('edge',0,0,47,67,53,31,7)
    for s in sides:
        band('edge',s*38,8,[(-31,-22),(-26,24),(34,22),(26,-19)],'Safety')
        for j in range(5):
            x=-27+j*10
            band('dark',s*43,4,[(x,-16),(x+5,-16),(x+11,16),(x+6,16)],'Bars')
        hub('metal',(0,33*s,-85),16,21,12,Y)
        hub('ink',(0,44*s,-85),9,8,6,Y)
        beam('metal',(19,s*26,-74),(19,s*26,-26),5.6)
        hub('gold',(19,s*26,-42),8,12,10,Z)
    for j in range(4):box('ink',40,-22+j*14,-83.5,4,7,25)
    fit_after(0,lambda x,y,z:(x,.709*y,z))
    put(1,'lever')
    piston(146,17,'gold','main',4)
    put(1,'drive')
    piston(103,13,'metal','dark',3)
    put(1,'stack')
    side('main',-1,0,40,44,44,117,8,'Chimney')
    hub('ink',(0,0,108),19,91,12,Z)
    rim('gold',(0,0,150),22,6,13,16,2)
    hub('lamp',(0,0,146),14,4,12,Z)
    for k in range(5):
        rim('edge',(0,0,79+k*10),24,7,6,12,2)
        box('dark',21,0,k*10+3,5,31,6)
    put(1,'shock')
    column('dark',[(-25,20),(2,24),(11,17),(37,17),(43,23),(65,19)],10)
    for k in range(4):hub('gold',(0,0,13+k*9),19,4,12,Z)
    face('main',16,0,51,14,32,20,5)
    box('lamp',23,0,51,3,21,5)
    hub('edge',(0,0,66),15,9,8,Z)

def weaver():
    lantern(2)
    put(2,'hull')
    sculpt('dark',[(-101,-8,0,16,21,.49),(-52,-5,0,42,49,.66),(-21,0,0,41,55,.83),
        (36,7,0,48,72,.78),(59,0,0,36,68,.62),(86,-6,0,29,32,.76)],18,'Silk shuttle')
    # Raised central visor and gold feathers, offset by a low crimson train.
    for s in sides:
        wrap('main',63,21,s,[(1,64),(19,99),(57,80),(74,39),(49,-23),(19,-60),(8,-47)],'Mantle',.91,.34)
        wrap('silk',67,9,s,[(22,33),(45,65),(93,72),(56,26),(44,2)],'Flame',.86,.33)
        wrap('gold',71,8,s,[(31,34),(88,70),(91,72),(50,60)],'Deltoid',.84,.33)
        wrap('edge',44,17,s,[(6,-29),(51,-19),(44,-51),(14,-96),(9,-83)],'Fold',.91,.22)
        wrap('gold',54,4,s,[(13,-45),(44,-30),(16,-85)],'Chevron',.83,.24)
        for j in range(3):
            pipe('metal',[(-30,s*26,50),(-45,s*(53+j*9),29),(-37,s*(51+j*7),-31),(-7,s*28,-62)],2.4)
        plate('main',-48,17,[(s*3,-73),(s*39,-28),(s*53,57),(s*6,70)],'Rear keel')
        plate('gold',-58,5,[(s*13,-39),(s*34,11),(s*23,38)],'Rear blade')
    oculus('ink',(0,0,11),[(22,50),(47,61),(60,58),(70,44)],16)
    rim('gold',(64,0,11),57,6,11,20)
    rim('lamp',(67,0,11),52,3,7,20)
    for j in range(8):
        a=tau*j/8
        rolled(a)
        plate('edge',58,11,[(49+11*sin(a),-7+11*cos(a)),(70+11*sin(a),11*cos(a)),
            (49+11*sin(a),7+11*cos(a))],'Aster')
    rolled()
    crest('gold',39,0,-89,14,41,14)
    jewel('lamp',(47,0,-87),9,20,9,6)
    crest('gold',34,0,101,18,48,12)
    crest('silk',42,0,105,10,30,8)
    crest('lamp',47,0,107,4,16,4)
    put(2,'guard_r')
    plate('ink',-1,13,[(-24.98,-59),(-7,-52),(26,-10),(26,16),(0,50),(-24.98,56)],'Half eclipse')
    plate('gold',6,8,[(-24.9,-58),(-7,-51),(27,-9),(27,14),(-2,49),(-24.9,55)],'Sun edge',.91)
    plate('main',10,6,[(-21,-48),(22,-9),(22,13),(-21,48)],'Twilight',.92)
    arc('silk',(13,-25,0),42,13,6,-80,80,12)
    for j in range(3):
        a=(j-1)*.97
        y=35*cos(a)-25;z=35*sin(a)
        jewel('light',(17,y,z),4,6,4)
    plate('gold',17,4,[(-25,-32),(0,0),(-25,32)],'Folding star',.93)
    plate('ink',19,5,[(-24,-25),(-9,0),(-24,25)],'Dark side',.93)
    pair(2,'guard')
    box('dark',-8.6,-26,0,1.8,4,97,'Return flange')
    put(2,'phase')
    # A brass planisphere, open void between two calibrated races.
    rim('gold',(0,0,0),138,7,9,56)
    rim('metal',(0,0,0),117,4,7,48)
    rim('pulse',(5,0,0),137,2.7,3.2,56)
    for j in range(24):
        a=tau*j/24
        rolled(a)
        face('gold',0,126,0,6,23,4)
        if j%3==0:
            plate('dark',0,18,[(112,-13),(132,-10),(157,0),(132,10),(112,13)],'Cardinal')
            plate('gold',10,5,[(115,-10),(151,0),(115,10)],'Sun spear')
            jewel('pulse',(13,129,0),14,4,3)
            beam('metal',(0,52,0),(0,115,0),3)
        else:
            face('pulse',6,133,0,5,9,2)
        rolled()
    # Broad secondary hem, crescent primary and narrow upward lance.
    for k,name in enumerate(['high','mid','low']):
        put(2,name+'_r')
        length=[160,176,136][k]
        stations=[0,.22,.53,.82,1]
        center=[[0,15,31,29,-2],[0,-32,-26,10,51],[0,9,17,-11,-50]][k]
        size=[[4,11,15,12,1.8],[4,12,24,17,1.2],[4,10,15,10,1.3]][k]
        def edge(j,off,offset):
            return (-5-j*j*.8+offset,stations[j]*length+offset*(.2 if j==0 else -.2 if j==4 else 0),center[j]+size[j]*off)
        def feather(m,l,r,x,d):
            strap(m,[(edge(j,l,x),edge(j,r,x)) for j in range(5)],(d,0,0),'Sail')
        feather('dark',-1,1,0,5)
        feather('main' if k!=1 else 'silk',-.91,.92,5,2)
        feather('edge' if k!=1 else 'gold',.49,.82,7.5,1.3)
        feather('gold',-.89,-.76,7.5,1.4)
        pipe('gold',[edge(j,.97,0) for j in range(5)],[6,4,3.5,2,1.5],8)
        pipe('metal',[edge(j,-.97,0) for j in range(5)],[5,4,4,2,1.2],7)
        for j in range(1,4):
            a=edge(j,-.77,9);b=edge(j,.38,9)
            beam('gold',a,b,1.2,n=6)
            x,y,z=edge(j,-.18,8)
            plate('dark',x,6,[(y-12,z),(y,z-size[j]*.49),(y+16,z),(y,z+size[j]*.49)],'Scale')
            jewel('lamp' if j==2 else 'light',(x+4,y,z),11,size[j]*.29,3.2)
        pair(2,name)
    for end in [False,True]:
        put(2,'tassel' if end else 'tape')
        # Cloth spans blend through a ring hinge. Two visible sides.
        w=18 if end else 13
        strap('silk',[((-3,-12,0),(-3,12,0)),((22,-w,0),(22,w,0)),
            ((49,-(1 if end else 12),0),(49,1 if end else 12,0))],(0,0,2),'Ribbon')
        for s in sides:
            pipe('gold',[(-3,s*12,0),(22,s*w,0),(49,s*(1 if end else 12),0)],1.45)
            beam('gold',(3,0,s*2),(41,0,s*2),1.5)
        hub('metal',(0,0,0),6,28,10,Y)
        hub('light',(0,0,0),4,33,8,Y)
        hub('gold',(23,0,0),7,6,4,Z)
        hub('lamp',(23,0,0),4,8,4,Z)
    put(2,'elbow')
    piston(122,14,'gold','main',4)
    put(2,'cloak_r')
    strap('silk',[((-2,0,-20),(1,0,16)),((-38,45,-29),(-24,61,14)),((-58,106,-21),(-56,99,-8)),
        ((-62,129,13),(-62,120,14))],(3.1,0,0),'Train')
    pipe('gold',[(-2,0,-20),(-36,45,-29),(-55,106,-21),(-59,129,13)],2)
    pipe('gold',[(1,0,16),(-22,61,14),(-53,99,-8),(-59,120,14)],2)
    for j in range(3):
        x,y,z=-21-j*11,46+j*17,-5-j*2
        jewel('gold',(x,y,z),6,11-2*j,6)
    pair(2,'cloak')
    put(2,'barb_r')
    strap('silk',[((6,0,-11),(5,-12,1)),((-4,37,41),(-5,10,42)),
        ((-14,42,80),(-14,22,84)),((-19,19,105),(-19,16,105))],(5,0,0),'Wick')
    for j in [0,1]:
        pipe('gold',[(8,j*(-12),0),(-1,37-27*j,41),(-11,42-20*j,80),(-15,18-2*j,105)],3)
    pipe('lamp',[(11,0,0),(4,23,42),(-7,32,81),(-13,17,103)],2)
    hub('dark',(0,0,0),18,21,10)
    pin(11,0,0,7)
    pair(2,'barb')
    put(2,'orbit')
    jewel('metal',(0,0,0),13,20,22,6)
    rim('gold',(0,0,0),19,3,5,16)
    for s in sides:hub('lamp',(8*s,0,0),6,11,8)


def reprise(i,name):
    global current,offset
    current=models[PREFIX[i]+name]
    offset=(0,0,0);sector();rolled()
def inlay():
    # Blossom pin. An actual inset ceramic with a quatrefoil cut stone.
    reprise(0,'hull')
    for s in sides:
        y=s*36
        hub('main',(53,y,-54),11,8,12)
        rim('gold',(58,y,-54),11.4,2,4,12)
        for j in range(4):
            a=(j+.5)*tau/4
            jewel('light',(60,y+4.8*cos(a),-54+4.8*sin(a)),2.4,3.4,3,5)
        jewel('metal',(62,y,-54),4,4,5)
        cable('metal',s,[(26,61,-61),(36,51,-74),(49,36,-79),(42,17,-77)],2)
        cable('gold',s,[(26,61,-58),(37,50,-70),(49,36,-75),(43,18,-74)],1)
        for j in range(4):
            a=(j-1.5)*.32
            pin(81,s*(54*cos(a)),20+54*sin(a),2.4)
    reprise(0,'fan_r')
    for j in range(8):
        r=142+55*sin(radians(j*12.4))
        rolled(radians(11+10.2*j))
        for sign in sides:
            pipe('gold',[(-1,78,sign*4),(-2,101,sign*7),(2,r-30,sign*11),(10,r-10,sign*7)],1.1,5,'Branch')
        plate('metal',4,6,[(86,0),(103,-5),(124,0),(103,5)],'Mother of pearl')
        jewel('light',(8,103,0),13,2.6,5)
        hub('gold',(12,r-8,0),6,3,10)
        pin(15,r-8,0,1.4)
    rolled();pair(0,'fan')
    reprise(0,'shin')
    # The long side faces along local +Z in the neutral knee.
    crown('dark',22,0,18,53,40,13,11,'Knee cup')
    crown('gold',21,0,25,48,37,4,12)
    crown('main',20,0,27,44.3,34,6,10)
    crown('silk',24,0,30,27,23,4,8)
    hub('metal',(20,0,33),10,4,8,Z)
    hub('gold',(20,0,35),6,4,6,Z)
    hub('lamp',(20,0,37),3,3,6,Z)
    for s in sides:
        beam('light',(7,s*10,33),(23,s*14,32),1.55,n=6)
        beam('light',(23,s*14,32),(38,s*9,31),1.55,n=6)
    reprise(0,'foot')
    for s in sides:
        pipe('gold',[(-15,15*s,13),(4,19*s,15),(31,18*s,3),(38,14*s,-5)],2.3,6)
    side('metal',19,0,9,19,13,11,3)
    hub('light',(21,0,14),4,5,6,Z)
    reprise(0,'lower')
    for j in range(3):
        a=j*tau/3+.2
        rolled(a)
        band('metal',15,9,[(4,-17),(9,16),(54,11),(68,2),(51,-9)],'Elbow fin',.88)
        band('silk',20.2,2.7,[(7,-8),(16,13),(50,8),(41,-2)],'Chevron',.84)
        for x in [14,29]:hub('gold',(x,22,0),3.3,3.7,6,Y)
    rolled()
    reprise(0,'guard_r')
    # Proud shoulder scales on the shutter remain visible when it folds back.
    for j in range(5):
        z=j*8-16
        face('gold',4,25,z,9,5,6,1.7)
        face('metal',4,28,z,7,3,4,1.3)
    pair(0,'guard')
    # Re-create the one-sided lip on the other guard after mirroring trim.
    # The source's return flange is only needed on the right leaf.
    models['summit_n_guard_l']=[q for q in models['summit_n_guard_l'] if q[0]!='Return flange']

    reprise(1,'hull')
    # Front shaft, brake accumulator, louver and U-bolts.
    face('dark',122,0,-76,42,104,43,11)
    face('metal',143,0,-77,11,91,31,9)
    face('ink',149,0,-77,6,80,24,5)
    for j in range(7):
        y=(j-3)*10.7
        plate('metal',152,5,[(y-6,-85),(y-1,-85),(y+5,-69),(y,-69)],'Intake')
    for s in sides:
        cable('gold',s,[(128,49,-58),(148,45,-58),(156,44,-68),(153,44,-86),(130,32,-99)],3.1,7)
        face('main',140,s*44,-64,21,14,18,4)
        pin(152,s*44,-64,4)
        hub('main',(120,s*39,-100),12,20,12,Y)
        hub('gold',(120,s*50,-100),10,5,8,Y)
        hub('ink',(120,s*53,-100),5.5,3,6,Y)
        for k in range(3):
            y=s*(13+k*12)
            hub('dark',(156,y,1),4,7,8)
            pin(161,y,1,3)
            cable('main',s,[(-101,38+k*7,82),(-119,42+k*7,83),(-134,44+k*7,60),(-131,50+k*6,30)],3)
    # Repeated ribs on the lower axle read from low player eye level.
    for x in [-85,85]:
        hub('main',(x,0,-83),22,43,12,Y)
        for s in sides:
            for k in range(3):hub('metal',(x,s*(26+9*k),-69),30,5,12,Y)
    for v,c in [(1,'r'),(-1,'l')]:
        reprise(1,'guard_'+c)
        for s in sides:
            face('metal',1,57*s,v*4,17,12,24,4)
            pin(11,57*s,v*5,3.4)
        for j in range(9):
            y=-36+9*j
            box('dark',14,y,-17*v,2.6,3,5.8)
    reprise(1,'stack')
    for j in range(6):
        sector(tau*j/6)
        box('gold',19,0,132,4,5,28)
        box('edge',22,0,133,4,4,12)
    sector()
    reprise(1,'ram')
    for s in sides:
        face('metal',35,s*14,46,7,22,21,4)
        face('dark',39,s*14,46,4,15,16,3)
        hub('gold',(43,s*14,46),5,6,8)
        for k in range(3):
            z=-88+5*k
            box('metal',40,s*17,z,8,6,2.5)
        beam('dark',(24,s*20,-62),(37,s*20,-33),3.5)
    face('gold',40,0,-90,3.4,44,5,1)
    # Radial cartography. The brass planisphere carries four service quadrants.
    reprise(2,'phase')
    for j in range(8):
        angle=j*45
        arc('gold',(1,0,0),107,3,8,angle+4,angle+41,7)
        arc('silk',(5,0,0),111,2,3,angle+7,angle+38,7)
        for k in range(5):
            rolled(radians(angle+8+7*k))
            face('metal',7,108,0,8,8+k%2*5,3)
        rolled(radians(angle))
        hub('dark',(10,104,0),7.4,12,8)
        hub('gold',(17,104,0),5.8,7,6)
        hub('light',(22,104,0),3.2,4,6)
        rolled()
    reprise(2,'hull')
    for s in sides:
        wrap('gold',67,6,s,[(0,69),(14,95),(32,85),(13,60)],'Gate',.9,.35)
        wrap('main',71,3,s,[(5,70),(15,92),(28,84),(14,64)],'Enamel',.94,.35)
        wrap('light',74,3,s,[(8,71),(14,88),(20,85),(13,69)],'Spear',.95,.35)
        for j in range(3):
            x,y,z=50-j*3,30+j*7,-38+j*3
            cable('dark',s,[(12,y,-38),(18,y+13,-64),(11,y+16,-81)],2.2)
            cable('gold',s,[(17,y,-36),(20,y+13,-64),(12,y+16,-81)],1.35)
            jewel('edge',(13,s*(y+16),-81),4,6,7)
    reprise(2,'orbit')
    rim('gold',(0,0,0),18,3,4,14,1)
    hub('silk',(0,0,0),7,43,8,Z)
    for s in sides:hub('light',(0,0,s*22),5,4,6,Z)
    reprise(2,'cloak_r')
    for k in range(3):
        t=k*15
        pipe('gold',[(0,5,-12+.4*t),(-18,53,-21+.5*t),(-49,98,-16+.2*t)],1.3)
    pair(2,'cloak')
    reprise(2,'elbow')
    for j in range(4):
        rolled(tau*j/4)
        strap('edge',[((11,14,-6),(11,14,6)),((25,23,-10),(25,23,10)),
            ((97,13,-1),(97,13,1))],(0,2,0),'Bow')
        beam('gold',(24,26,0),(86,17,0),1.75,.7,6)
    rolled()
    for q in ['high','mid','low']:
        reprise(2,q+'_r')
        # Dark root sockets and an articulated spindle inside the fabric.
        hub('dark',(0,0,0),16,19,12)
        rim('gold',(10,0,0),15,4,4,16)
        hub('metal',(12,0,0),10,7,10)
        pin(16,0,0,5)
        pair(2,q)

def build():
    models.clear()
    nacre();anvil();weaver();inlay()
    assert set(models)=={n for k in KEYS for n in k}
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
        f=HERE.parent/'Source/Flux/SummitParts.h'
        f.parent.mkdir(parents=True,exist_ok=True)
        names=['        {'+', '.join('TEXT("'+s+'")' for s in keys)+'}' for keys in KEYS]
        t="""#pragma once
#include "CoreMinimal.h"
#include "SummitAct.h"

// Generated by Art/SummitForge.py --generate-header
namespace SummitParts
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
        for(int J=0;J<SummitAct::Parts(K);++J)
            if(Candidate.Equals(Key(K,J),ESearchCase::CaseSensitive))return true;
    return false;
}
}
"""
        f.write_bytes(t.encode())
if __name__=='__main__':
    build();files()
