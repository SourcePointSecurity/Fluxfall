"""Longreach studio. Meters expressed as centimeters. +X outward, +Y right, +Z up."""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians,hypot
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
names=('canopy','driver','summit')
titles=('Jade Stair','Arrowhead','Evening Star')
theme=(
    '11242f 1d464e 12816f 39bbb0 976344 daa65a eae5c8 fffaff ffb84a',
    '151b28 303e50 954323 ec812a 566577 9ba5ac fee4a5 fffaff ffb84a',
    '211829 453546 86243d bf4345 9a5d39 e19f4a f8e2bf fffaff ffb84a')
glows=('68f5ef','ffd17a','ffc454')
tags=('ink','deep','paint','edge','clay','metal','glint','lit','key')
def colors(i,preview=False):
    c=dict(zip(tags,theme[i].split()))
    if preview:c['lit']=glows[i]
    return c
def themeof(name):return names.index(name.split('_')[1])
def filename(i,asset,low=False):return 'long_'+names[i]+'_'+asset+('_lo' if low else '')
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
def anchor(i,trace=False):
    # Common turntable spacing, family-specific material. Static face stops below the race.
    axle('deep',453,96,25,20,'Race')
    axle('metal',463,88,13,20,'Race')
    if not low:
        iris('ink',447,99,18,9,20)
        for j in range(12):
            sector(tau*j/12)
            box('lit' if j%3==0 else 'glint',96,0,456,3,18,9,'Fiducial')
        sector()
def wheel():
    axle('deep',482,88,20,20,'Race')
    if not low:iris('metal',487,95,24,12,20)
def canopy():
    i=0;stage(i,'base')
    # A tiered collection pond and four ribbed water lifts.
    tiers('deep',[(0,286),(51,276),(80,210)],20,'Basin')
    tiers('paint',[(58,195),(118,163),(254,104),(404,124),(440,93)],16,'Lift')
    axle('edge',71,255,12,20)
    if not low:
        iris('metal',23,288,22,9)
        iris('paint',55,276,31,27)
        iris('glint',67,277,28,7)
        iris('clay',96,194,50,28)
        iris('metal',110,187,21,10)
        iris('ink',157,163,23,13)
        iris('metal',277,134,38,19)
        for j in range(16):
            sector(tau*(j+.5)/16)
            box('metal',273,0,42,13,21,21,'Spout')
            box('lit',259,0,71,31,6,9,'Ripple')
            box('edge',117,0,328,14,12,111,'Flow')
        sector()
    # Water vanishes into trays beneath the mouths, a broad white silhouette.
    for j in range(4):
        sector(j*pi/2)
        side('paint',201,0,101,117,79,89,16,'Valve seat')
        beam('glint',(237,0,114),(124,0,335),31,22,lod(8,4),'Rib')
        if not low:
            for s in sides:
                beam('metal',(242,34*s,128),(145,s*24,328),8,7,6,'Hose')
                leaf('paint',(246,s*26,116),(223,221),(191,298),(182,345),21)
            rim('metal',(259,0,101),40,9,20,12)
            lens('lit',(266,0,101),23,19,8,'Pearl')
        # Suspended bronze spillways and falling ribbons.
        beam('paint',(101,0,359),(238,0,397),42,28,lod(8,4),'Gutter')
        beam('edge',(246,0,383),(201,0,123),14,20,lod(7,4),'Jet')
        if not low:
            for s in sides:
                pipe('metal',[(112,41*s,363),(208,33*s,383),(251,22*s,367)],8,6,'Gutter')
                pipe('lit',[(251,12*s,382),(246,12*s,326),(219,14*s,204),(213,15*s,128)],3,4,'Surface')
            hub('clay',(242,0,374),33,33,10,Z)
            hub('metal',(242,0,363),34,13,10,Z)
        sector(j*pi/2+pi/4)
        if low:
            beam('paint',(163,0,68),(312,0,232),53,9,5,'Palm')
            beam('edge',(230,0,110),(315,0,226),42,7,4,'Palm')
        else:
            leaf('paint',(172,0,68),(232,111),(278,173),(309,235),64)
            leaf('edge',(186,0,81),(245,119),(291,182),(314,233),38)
            pipe('glint',[(185,0,68),(253,0,105),(295,0,179),(315,0,230)],5,6,'Vein')
    sector()
    tiers('paint',[(349,96),(409,209),(426,211)],16,'Catchment')
    axle('glint',429,211,11,16)
    axle('deep',438,146,13,16)
    anchor(i)
    stage(i,'rotor')
    wheel()
    tiers('metal',[(484,39),(532,49),(809,21),(866,34)],12,'Shaft')
    # Two folded spiral buckets share a brass spindle. The downward edge stays bright at range.
    turns=1.05
    for j in range(2):
        samples=lod(30,13)
        rings=[];trace=[];drop=[]
        for k in range(samples+1):
            t=k/samples;a=j*pi+tau*turns*t
            r=172+71*sin(pi*t);z=498+286*t
            rings.append([polar(19,a,z),polar(r-17,a,z+12),polar(r,a,z+46),
                         polar(r,a,z+58),polar(r-33,a,z+38),polar(19,a,z+21)])
            trace.append(polar(r-5,a,z+46))
            drop.append(polar(r-19,a,z+17))
        loft('Scroll','paint',rings)
        if not low:
            pipe('glint',trace,11,7,'Ridge')
            pipe('edge',drop,12,6,'Channel')
            for k in range(3,30,6):
                a=j*pi+tau*turns*k/samples
                beam('metal',polar(11,a,469+286*k/samples+74),trace[k],11,6,6,'Tie')
        else:
            loft('Ridge','glint',[[add(p,(p[0]*k,p[1]*k,z)) for k,z in [(-.07,-7),(.034,-7),(.034,13),(-.07,13)]] for p in [rot(q,2,.005) for q in trace]])
    axle('clay',828,69,36,14)
    for j in range(5):
        sector(tau*j/5)
        if low:beam('edge',(35,0,818),(140,0,910),36,7,5)
        else:
            leaf('edge',(28,0,821),(73,845),(112,879),(140,911),38)
            pipe('metal',[(34,0,814),(82,0,842),(121,0,876),(139,0,906)],5,5)
    sector()
    tiers('lit',[(842,31),(867,43),(912,5)],12,'Drop')


def driver():
    stage(1,'base')
    # Stacked ballast tower with amber warning panels, exposed spring packs and opposing lifts.
    crown('ink',0,0,38,475,456,76,61,'Raft') if not low else axle('deep',36,289,72,16)
    crown('deep',0,0,221,293,249,347,41,'Magazine')
    crown('paint',0,0,397,299,255,51,35,'Mount')
    axle('deep',428,124,35,16)
    for j in range(4):
        sector(j*pi/2+pi/4)
        beam('clay',(262,0,53),(133,0,369),46,25,lod(8,5),'Compression strut')
        side('edge',245,0,96,100,121,151,21,'Shoe')
        beam('deep',(224,0,106),(167,0,415),28,19,lod(8,4),'Strut')
        if low:
            beam('edge',(232,0,172),(207,0,242),48,48,5,'Spring')
        if not low:
            for k in range(4):
                z=176+k*26
                beam('glint' if k==3 else 'paint',(262-(z-53)*.408,0,z),(257-(z-53)*.408,0,z+13),49,49,8,'Spring')
            for s in sides:
                pipe('metal',[(241,s*46,129),(195,s*43,178),(144,s*39,371)],9,6,'Hose')
            box('ink',294,0,91,15,79,53)
            for k in range(4):tag('lit' if k==0 else 'metal',302,k*17-30,91,4,18,11)
            for s in sides:gland(293,s*36,134,8)
        sector(j*pi/2)
        # Cable lift pivots.
        hub('deep',(138,0,232),101,90,lod(16,8))
        hub('paint',(188,0,232),91,33,lod(16,8))
        hub('edge',(213,0,232),46,31,lod(12,6))
        if low:hub('lit',(233,0,232),17,17,6)
        if not low:
            rim('ink',(204,0,232),84,23,17,16)
            rim('metal',(207,0,232),74,9,22,16)
            hub('ink',(226,0,232),28,17,10)
            hub('lit',(236,0,232),16,11,8)
            for k in range(8):
                radial('glint',213,74,k*tau/8,232,18,22,7,'Wheel lock')
            for s in sides:
                pipe('ink',[(154,s*91,221),(159,s*91,366),(136,s*78,394)],9,6,'Cable')
            box('deep',139,0,363,53,182,65)
            box('clay',166,0,367,16,136,41)
            for k in range(7):box('ink',176,16*(k-3),367,12,9,33,'Louver')
            box('lit',151,0,399,36,123,15)
            face('clay',158,0,102,46,159,58,12,'Bumper')
            face('deep',181,0,102,14,137,46,9,'Caution')
            for k in range(5):tag('edge' if k!=2 else 'glint',188,k*23-53,102,6,16,15)
    sector();anchor(1)
    stage(1,'rotor')
    wheel()
    # Cantilevered capture hook. Cut slashes, cable stays and notched counterweight.
    crown('ink',0,0,532,243,246,87,27,'Carriage')
    for s in sides:
        y=s*98
        hub('paint',(0,y,567),93,72,lod(16,8),Y)
        hub('edge',(0,y+s*45,567),57,38,lod(14,7),Y)
        if not low:
            hub('ink',(0,y+s*61,567),39,22,10,Y)
            hub('metal',(0,y+s*70,567),26,19,8,Y)
            for k in range(8):
                a=tau*k/8
                hub('metal',(74*cos(a),y+s*36,567+74*sin(a)),7,13,6,Y)
        band('paint',s*61,42,[(-225,520),(-211,487),(-96,491),(145,728),(119,793),(-42,676)],'Lift fork')
        beam('metal',(-184,s*61,546),(213,s*61,827),16,14,lod(8,4),'Rail')
        beam('clay',(-169,s*61,577),(146,s*61,810),22,20,lod(10,5),'Gear')
        band('edge',s*55,51,[(64,746),(152,767),(246,895),(137,835)],'Talon')
        beam('glint',(77,s*55,759),(221,s*55,879),8,4,lod(6,4),'Blade')
        if not low:
            beam('ink',(-165,s*81,603),(142,s*81,811),7,7,6,'Rope')
            for j in range(5):
                x=-76+34*j;z=608+24*j
                band('ink',s*85,11,[(x-17,z+8),(x-10,z-17),(x+14,z-1),(x+11,z+26)],'Heat sink')
                beam('lit' if j==4 else 'glint',(x-7,s*92,z-6),(x+4,s*92,z+3),3,3,5)
            for j in range(3):
                x=84+j*23;z=750+j*19
                hub('ink',(x,79*s,z),9,14,7,Y)
            band('ink',s*83,22,[(109,796),(172,836),(203,873),(163,851)],'Cut')
    side('paint',-195,0,556,123,187,98,18,'Ballast')
    face('deep',-255,0,556,61,206,121,24,'Counterweight')
    beam('ink',(-221,0,528),(176,0,837),36,27,lod(12,6),'Tendon')
    band('metal',0,97,[(133,781),(241,802),(277,897),(266,911),(168,846)],'Cleat')
    band('edge',0,74,[(252,829),(294,840),(329,917),(270,894)],'Point')
    if not low:
        face('clay',118,0,527,27,193,72,13,'Apron')
        face('deep',133,0,527,18,163,52,11,'Apron')
        for s in sides:
            for k in range(3):
                tag('edge' if k<2 else 'lit',142,s*(63-17*k),527,5,17,-11*s)
        hub('metal',(143,0,527),17,12,8)
        hub('ink',(151,0,527),11,11,8)
    # Belly of the hook is clear, creating a recognizable breach at distance.
    band('edge',0,82,[(96,700),(230,685),(301,727),(163,756)],'Heel')
    band('paint',0,69,[(224,690),(259,687),(302,777),(289,797)],'Tooth')
    if low:
        for s in sides:
            beam('clay',(-204,s*81,591),(-192,s*82,639),13,13,4)
            beam('clay',(-195,s*82,635),(118,s*68,806),12,8,4)
            hub('lit',(231,49*s,716),13,21,6,Y)
        box('lit',-287,0,581,12,116,11)
    if not low:
        side('metal',-210,0,609,72,174,24,7)
        for s in sides:
            beam('clay',(-197,s*82,635),(-42,s*82,712),13,13,7)
            beam('ink',(-53,s*82,705),(108,s*68,802),7,7,6)
            beam('metal',(-206,s*82,609),(-191,s*82,641),19,18,8)
            box('deep',-193,s*92,551,67,13,64)
            for j in range(3):
                x=-218+18*j
                band('glint' if j==1 else 'edge',s*101,7,[(x,523),(x+15,523),(x+26,576),(x+11,576)],'Caution')
            hub('deep',(231,42*s,716),26,21,12,Y)
            hub('lit',(231,55*s,716),13,14,10,Y)
            band('clay',s*43,13,[(183,712),(205,712),(310,900),(280,890)],'Stay')
            hub('ink',(254,51*s,864),27,11,8,Y)
            hub('metal',(254,56*s,864),15,13,6,Y)
            hub('lit',(254,65*s,864),6,8,6,Y)
        face('ink',-285,0,550,17,158,74,13)
        for j in range(6):
            box('paint',-294,j*25-62.5,546,13,13,43)
        box('lit',-293,0,581,11,116,11)
        for j in range(4):hub('lit',(262,0,829+j*15),6,128,6,Y)


def summit():
    stage(2,'base')
    # Alternating fluted piers and recessed prayer lanterns. A stepped copper roof
    # turns up at the tips. Suspended carved bells do not obstruct the moving race.
    tiers('deep',[(0,287),(68,271),(83,185)],16,'Step')
    axle('metal',66,275,13,16)
    tiers('paint',[(75,194),(98,189),(287,153),(389,148)],12,'Nave')
    if not low:
        iris('clay',27,286,26,14,16)
        iris('glint',114,199,31,16,16)
        axle('clay',307,186,23,16)
    for j in range(6):
        sector(j*tau/6)
        beam('glint',(228,0,73),(184,0,346),18,15,lod(8,4),'Column')
        if not low:
            hub('metal',(218,0,115),28,34,8,Z,'Foot')
            hub('clay',(225,0,87),37,21,8,Z,'Foot')
            hub('metal',(188,0,315),26,42,8,Z,'Capital')
            hub('deep',(188,0,341),36,21,8,Z,'Capital')
            for s in sides:
                beam('clay',(228,14*s,87),(182,15*s,319),6,6,5)
                beam('metal',(192,0,237),(195,s*72,334),9,7,6)
        sector((j+.5)*tau/6)
        if low:box('lit',168,0,214,26,61,127)
        else:
            plate('deep',170,32,[(-60,119),(60,119),(60,251),(0,314),(-60,251)],'Arch')
            plate('metal',185,24,[(-46,133),(46,133),(46,243),(0,288),(-46,243)],'Frame')
            plate('lit',195,14,[(-34,143),(34,143),(34,235),(0,270),(-34,235)],'Stained glass')
            for s in sides:box('deep',201,15*s,208,11,8,147)
            box('deep',205,0,225,13,74,9)
            box('deep',206,0,164,11,74,9)
    sector()
    tiers('paint',[(322,214),(351,302),(374,267),(433,121)],16,'Copper roof')
    iris('metal',351,306,43,12,16)
    axle('deep',431,127,29,16)
    for j in range(4):
        sector(j*tau/4+pi/4)
        beam('metal',(127,0,419),(301,0,358),10,12,lod(7,4),'Hip')
        beam('paint',(288,0,346),(338,0,423),22,4,lod(7,4),'Eave')
        if low:
            beam('metal',(292,0,343),(298,0,267),6,7,4,'String')
            beam('metal',(298,0,277),(298,0,228),11,23,5,'Bell')
        if not low:
            beam('metal',(292,0,343),(298,0,277),5,5,5,'String')
            column('metal',[(244,22,298,0,1),(257,16,298,0,1),(283,10,298,0,1)],8,tag='Bell')
            hub('glint',(298,0,243),22,9,8,Z)
            hub('lit',(298,0,231),9,21,8,Z)
    if not low:
        for j in range(12):
            sector(j*tau/12)
            beam('clay',(129,0,418),(280,0,363),9,12,6,'Rib')
            box('lit',301,0,354,17,32,8)
    sector();anchor(2)
    stage(2,'rotor')
    wheel()
    # The open sextant, split arcuate scales, a sighting tube, crosshair and moon.
    center=(0,0,653)
    axle('metal',541,46,111,12)
    rim('paint',center,238,46,69,lod(36,15),0,(radians(-23),radians(222)),'Quadrant')
    rim('metal',center,179,12,29,lod(28,11),0,(radians(-23),radians(222)),'Scale')
    for j,a in enumerate([-23,22,91,163,222]):
        t=radians(a)
        beam('metal',center,(0,214*cos(t),653+214*sin(t)),11,19,lod(7,4),'Spoke')
        if not low:
            p=(0,214*cos(t),653+214*sin(t))
            hub('clay',p,23,83,10)
            hub('glint',p,14,92,8)
    # Feet form a tripod to keep the sight open as the climber orbits.
    for s in sides:
        beam('deep',(0,s*48,503),(0,s*154,646),14,14,lod(8,5),'Yoke')
        beam('paint',(s*56,0,507),(s*97,0,656),26,17,lod(8,5),'Yoke')
        hub('paint',(s*73,0,653),76,52,lod(18,8))
        hub('metal',(s*97,0,653),58,29,lod(16,8))
        hub('lit',(s*118,0,653),31,27,lod(14,7))
        if not low:
            rim('deep',(s*111,0,653),54,14,21,16)
            for j in range(8):
                a=j*tau/8
                hub('glint',(s*123,46*cos(a),653+46*sin(a)),4,11,6)
    hub('deep',center,56,161,lod(12,6))
    # Offset telescope, through two real brass yokes.
    beam('paint',(-181,71,667),(248,71,825),24,33,lod(14,7),'Telescope')
    beam('metal',(207,71,810),(293,71,841),41,48,lod(15,8),'Lens')
    beam('deep',(288,71,839),(305,71,846),39,38,lod(15,8),'Lens')
    beam('lit',(304,71,846),(312,71,849),31,31,lod(14,7),'Lens')
    beam('clay',(-212,71,656),(-136,71,684),38,34,lod(12,6),'Eyepiece')
    if not low:
        for j in range(4):
            a=j*86-98
            beam('metal',(a,71,733+a*.368),(a+13,71,738+a*.368),38,38,10,'Index')
        for s in sides:
            beam('metal',(s*91,0,673),(s*91,71,735+s*34),10,11,8,'Collar')
            for j in range(32):
                a=radians(-19+j*7.62)
                radial('lit' if j%4==0 else 'metal',s*35.13,215,a,653,9,35 if j%4==0 else 17,6,'Engraving')
        for j in range(9):
            a=radians(16+j*19)
            radial('glint',0,238,a,653,79,21,14,'Index')
    # The opposed brass pointer gives a clear reading in silhouette.
    beam('metal',(0,-13,528),(0,-251,741),17,7,lod(8,4),'Pointer')
    hub('glint',(0,-248,738),34,39,lod(12,6))
    hub('paint',(0,-248,738),24,51,lod(10,5))
    hub('lit',(0,-248,738),13,62,lod(8,4))
def heroes():
    global low
    for low in (False,True):
        for fn in (canopy,driver,summit):fn()
    low=False

def twotone(x,y,z,w,h,mat='paint',lip=8,dk=16):
    face('deep',x,y,z,dk,w,h,lip)
    face(mat,x+dk*.44,y,z,dk*.59,w-8,h-8,lip*.73)
def valve(x,y,z,r,m='lit',n=12):
    hub('deep',(x,y,z),r,15,n)
    rim('metal',(x+7,y,z),r*.93,r*.2,9,n)
    lens(m,(x+11,y,z),r*.59,11,n)
def portal(i):
    stage(i,'portal')
    face('deep',18,0,355,36,658,77,11,'Header')
    for s in sides:
        y=s*290
        face('deep',18,y,190,36,81,380,12,'Backing')
        if i==0:
            # Fluted intake, hanging ram and ivory vine return at the crown.
            side('paint',34,y,182,42,69,330,12,'Guide')
            hub('edge',(54,y,143),18,201,10,Z)
            for z in [37,248,274]:
                hub('metal',(54,y,z),24,17,10,Z)
            for a in sides:
                beam('glint',(59,y+a*25,41),(59,y+a*25,287),6,5,6,'Stile')
            face('paint',33,y,34,64,80,66,11,'Foot')
            face('metal',59,y,28,27,64,13)
            valve(54,y,301,32,'lit',10)
            plate('paint',43,32,[(s*126,321),(s*273,319),(s*302,347),(s*211,389),(s*173,376)],'Cornice')
            pipe('glint',[(57,s*310,268),(53,s*289,343),(53,s*210,389),(53,s*65,383),(47,0,345)],8,6,'Fillet')
            pipe('lit',[(62,s*237,345),(62,s*182,365),(62,s*128,355),(62,s*48,355)],5,6,'Wave')
        elif i==1:
            # Deep roller track and swept corner castings around the opening.
            face('paint',39,y,141,48,76,281,18,'Drum')
            face('deep',63,y,133,18,48,222,12)
            for k in range(8):
                z=49+k*25
                tag('metal' if k<5 else 'edge',74,y-6*s,z,10,9,s*14)
            for z in [29,251]:box('glint',65,y,z,17,60,12,'Liner')
            plate('edge',44,44,[(s*251,277),(s*257,254),(s*326,251),(s*328,377),(s*251,378)],'Gantry leg')
            valve(62,y,309,29,'paint',8)
            plate('paint',51,41,[(s*146,321),(s*249,321),(s*296,369),(s*278,397),(s*201,397)],'Lift')
            for j in range(4):tag('deep',72,s*(187+j*14),364,4,19,s*18)
            for j in range(3):
                face('edge',44,j*s*46+s*59,348,31,38,41,6)
                face('lit',62,j*s*46+s*59,348,18,23,20,3)
            box('metal',45,s*111,385,21,146,12)
        else:
            # Suspended bell lanterns and stepped red brackets.
            hub('glint',(35,y,172),23,292,12,Z)
            for z in [36,254,289]:
                hub('metal',(36,y,z),32,22,10,Z)
            face('paint',33,y,27,65,77,50,9,'Pier')
            face('paint',38,y,302,68,76,81,16,'Beacon')
            for a in sides:beam('metal',(58,y+a*22,57),(58,y+a*22,248),5,n=6)
            plate('lit',74,11,[(y-17,271),(y+17,271),(y+17,313),(y,331),(y-17,313)],'Lancet')
            plate('paint',45,40,[(s*116,322),(s*283,322),(s*317,359),(s*273,377),(s*156,389)],'Timber')
            beam('metal',(59,303*s,336),(59,142*s,387),7,n=7)
            beam('glint',(65,237*s,331),(65,55*s,372),8,n=6)
            box('paint',35,89*s,384,53,141,23)
            box('metal',61,89*s,393,21,139,9)
            for j in range(4):box('lit',38,s*(63+25*j),335,18,12,19)
    if i==0:
        plate('metal',52,31,[(0,317),(41,347),(0,402),(-41,347)],'Pendant')
        valve(68,0,353,26)
    elif i==1:
        face('metal',46,0,364,38,82,82,14)
        valve(65,0,364,34,'lit',10)
        for s in sides:box('edge',66,s*29,395,15,18,18)
    else:
        valve(59,0,362,42)
        for s in sides:hub('metal',(63,s*55,366),9,24,7)
def facade(i):
    stage(i,'facade')
    # Structural reveals are real depth, with highlighted cuts and recessed openings.
    box('deep',9,0,282,18,636,562,'Exterior')
    if i==0:
        for s in sides:
            y=s*168
            # Turbine house shutters and spill tube in two stacked storeys.
            face('paint',24,y,216,37,234,363,39,'Intake')
            face('deep',45,y,219,26,196,326,33,'Seal')
            rim('metal',(55,y,271),88,11,19,14)
            hub('edge',(57,y,271),67,16,12)
            for j in range(4):
                a=j*pi/2+.3
                beam('paint',(74,y,271),(67,y+76*cos(a),271+76*sin(a)),9,16,6,'Pump')
            hub('glint',(79,y,271),34,23,12)
            hub('lit',(92,y,271),19,12,10)
            for j in range(4):box('edge',62,y,88+23*j,21,148,10)
            pipe('metal',[(54,y,366),(44,y,492),(52,s*70,531)],16,7)
            for j in range(3):
                face('lit',31,y-79+j*82,471,31,61,67,11)
                box('deep',47,y-79+j*82,471,13,9,64)
            box('glint',36,s*296,276,62,42,503)
            box('paint',59,s*298,224,39,21,381)
        box('paint',48,0,413,68,620,34)
        box('glint',63,0,433,46,609,11)
        pipe('edge',[(75,0,41),(51,0,252),(64,0,539)],19,8,'Flow')
        for z in [77,388,492]:hub('metal',(64,0,z),29,24,8,Z)
        box('paint',43,0,543,83,632,52)
        box('metal',82,0,527,22,606,13)
    elif i==1:
        # Saw-tooth truss with alternately closed and open cargo bays.
        for j in range(3):
            y=(j-1)*191
            face('paint',24,y,157,37,182,260,24)
            face('deep',42,y,166,21,147,222,15)
            for k in range(5):box('metal',53,y,103+34*k,19,131,21)
            for k in range(4):tag('edge',55,y-46+24*k,72,7,12,12)
            box('edge',42,y,305,41,171,41)
            box('lit',65,y,304,18,120,14)
            for k in range(3):box('metal',24,y+53*k-53,416,31,43,126)
            for s in sides:
                beam('paint',(47,y,357),(47,y+s*95,488),14,14,5,'Truss')
        for s in sides:
            face('deep',44,s*293,280,76,51,558,9)
            box('edge',81,s*293,203,18,34,337)
            for z in [73,352,493]:hub('glint',(90,s*293,z),15,19,7)
        box('paint',49,0,512,92,631,47)
        for j in range(7):
            y=78*(j-3)
            face('metal',84,y,532,38,56,65,9)
            box('deep',98,y,531,13,28,28)
        box('glint',40,0,32,63,573,17)
        box('paint',52,0,335,88,590,18)
    else:
        # Clustered pointed openings, open tracery and a public balcony.
        for j in range(5):
            y=115*(j-2)
            plate('metal',26,24,[(y-48,135),(y+48,135),(y+48,366),(y,456),(y-48,366)],'Niche')
            plate('deep',39,18,[(y-38,145),(y+38,145),(y+38,359),(y,426),(y-38,359)],'Reveal')
            plate('lit' if j%2==0 else 'paint',48,13,[(y-30,155),(y+30,155),(y+30,358),(y,407),(y-30,358)],'Lancet')
            box('deep',56,y,268,16,9,251)
            for z in [198,333]:box('deep',58,y,z,13,66,11)
            hub('glint',(55,y,374),15,23,8)
            box('paint',33,y,81,48,97,91)
            box('metal',54,y,85,31,55,56)
        for s in sides:
            box('paint',37,s*291,261,69,53,517)
            hub('glint',(74,s*291,311),21,354,8,Z)
            for z in [153,444]:hub('metal',(76,s*291,z),26,26,8,Z)
            pipe('metal',[(76,s*309,495),(71,s*261,465),(61,s*124,526),(59,0,554)],9,6)
        box('paint',44,0,490,76,630,46)
        box('glint',73,0,466,26,617,14)
        box('paint',36,0,125,61,624,35)
        for j in range(12):box('paint',82,48*(j-5.5),178,18,13,119)
        box('metal',83,0,233,27,572,13)
        box('metal',69,0,132,61,584,17)
def console(i):
    stage(i,'console')
    column('deep',[(0,44),(11,42),(23,31),(65,22),(82,24)],12)
    axle('metal',12,43,7,12)
    axle('paint',28,37,14,12)
    axle('edge',70,26,8,12)
    for j in range(4):
        sector(j*pi/2)
        box('paint',27,0,49,13,19,48)
        box('metal',34,0,48,5,11,36)
        box('deep',37,0,48,3,5,27)
    sector()
    # Recessed activation lens and double arrow always share a common target plane.
    hub('deep',(2,0,108),33,44,18)
    rim('paint',(19,0,108),35,9,18,16)
    rim('metal',(27,0,108),29,6,11,16)
    hub('key',(29,0,110),21,8,14)
    for side_ in sides:
        k=side_
        for z in [104,114]:
            beam('deep',(34,k*11,z-3),(34,0,z+4),2.21,2.21,5,'Arrows')
    if i==0:
        for s in sides:
            pipe('edge',[(-3,s*16,49),(-15,s*36,78),(-15,s*37,111),(-10,s*19,137)],6,6,'Vane')
            hub('metal',(-9,s*33,90),9,17,8)
        hub('paint',(-19,0,108),31,17,12)
        hub('key',(-27,0,108),17,7,10)
    elif i==1:
        for s in sides:
            side('edge',0,s*34,101,47,14,46,6,'Stabilizer')
            for j in range(3):box('deep',22,s*34,90+11*j,9,9,4)
        face('paint',-20,0,106,23,62,65,16)
        hub('key',(-31,0,108),16,9,8)
    else:
        hub('metal',(-18,0,105),32,24,10)
        hub('key',(-31,0,108),17,8,10)
        for s in sides:
            beam('paint',(-17,20*s,77),(-13,36*s,128),8,4,7)
            beam('edge',(-13,36*s,128),(-12,8*s,138),6,5,6)
            hub('metal',(2,34*s,107),8,23,8,Y)
def trimkit(i):
    global current
    current=models[filename(i,'console')]
    # Face divisions stop short of the large activation arrows.
    for j in range(15):
        a=radians(204-j*16)
        radial('deep' if j%7 else 'edge',32.9,25.2,a,108,3,3 if j%7 else 6,2,'Scale')
    for j in range(4):
        sector((j+.5)*pi/2)
        beam('metal',(30,0,22),(19,0,71),3,3,5,'Return')
        hub('deep',(34,0,24),4,8,6)
    sector()
    current=models[filename(i,'portal')]
    for s in sides:
        y=290*s
        if i==0:
            for z in [64,224]:
                hub('glint',(54,y,z),20,11,10,Z,'Socket')
                hub('metal',(54,y,z+6),22,5,10,Z)
            for a in sides:beam('paint',(72,y+a*7,71),(72,y+a*7,217),3,3,5,'Fillet')
            pipe('metal',[(29,298*s,375),(65,s*225,353),(51,143*s,329)],4,5)
        elif i==1:
            for z in [32,245]:hub('deep',(76,y,z),8,9,6)
            for k in range(3):
                z=90+56*k
                for a in sides:box('metal',69,y+a*29,z,9,11,27,'Clamp')
            hub('deep',(79,y,309),13,9,8)
            hub('glint',(85,y,309),8,5,6)
            pipe('metal',[(63,s*156,340),(59,114*s,393),(65,s*39,383)],4,6)
        else:
            for z in [23,228,284]:
                hub('paint',(61,y,z),11,23,6)
                hub('metal',(75,y,z),6,15,6)
            box('paint',67,y,23,18,56,33)
            box('metal',69,y,68,26,61,17)
            for a in sides:
                beam('paint',(58,y+a*15,72),(58,y+a*15,223),3,n=6)
            for j in range(3):
                k=98+55*j
                plate('metal',73,11,[(s*(k-13),362),(s*k,341),(s*(k+13),362),(s*k,385)],'Cymbal')
                hub('deep',(80,s*k,361),7,7,6)
    current=models[filename(i,'facade')]
    for s in sides:
        if i==0:
            y=168*s
            for j in range(8):
                a=j*pi/4
                hub('metal',(69,y+80*cos(a),271+80*sin(a)),5,13,6)
            for z in [96,331]:
                hub('metal',(74,296*s,z),14,27,6)
            for j in range(6):
                box('deep',82,s*(34+42*j),552,11,24,11,'Drain')
        elif i==1:
            for z in [143,189,402]:
                box('deep',85,s*293,z,17,37,14)
                box('glint',91,s*293,z,17,12,7)
            pipe('edge',[(68,s*283,475),(68,s*237,422),(55,s*163,412),(55,s*124,449)],6,6)
            for z in [73,352,493]:hub('deep',(102,s*293,z),8,7,6)
        else:
            box('paint',39,s*161,541,49,270,41)
            beam('glint',(72,282*s,500),(72,s*181,536),4,n=6)
            for j in range(4):
                y=s*(38+j*66)
                beam('metal',(78,y,125),(32,y,78),9,9,6)
                box('glint',57,y,491,57,31,24)
    if i==1:
        for j in range(3):
            y=191*(j-1)
            for s in sides:
                for k in range(2):box('metal',56,y+s*81,106+98*k,27,19,32)
    elif i==2:
        for j in range(5):
            y=115*(j-2)
            plate('deep',72,12,[(y-22,83),(y,59),(y+22,83),(y,107)],'Key')
            hub('glint',(80,y,83),10,14,6)
def architecture():
    for i in range(3):
        portal(i);facade(i);console(i);trimkit(i)
def build():
    models.clear();heroes();architecture();stories()

def storybase(i,j):
    stage(i,'story'+str(j))
    if i==0:
        face('deep',8,0,150,16,447,294,53,'Aquifer')
        for s in sides:
            pipe('paint',[(15,171*s,13),(13,213*s,54),(13,213*s,243),(15,168*s,287),(14,0,286)],10,7)
            pipe('metal',[(18,197*s,91),(22,197*s,234),(21,153*s,274)],6,6)
            box('metal',25,96*s,28,33,181,21)
    elif i==1:
        face('deep',8,0,150,16,456,287,21,'Maintenance panel')
        for s in sides:
            box('paint',22,s*198,152,31,40,265)
            for z in [47,257]:hub('metal',(37,s*198,z),14,13,6)
            for a in range(4):tag('edge',38,s*198-11,85+18*a,9,6,20)
            box('metal',18,0,150+s*124,19,354,16)
    else:
        plate('deep',9,18,[(-224,6),(224,6),(224,240),(112,288),(-112,288),(-224,240)],'Reredos')
        for s in sides:
            beam('paint',(24,215*s,11),(24,215*s,241),13,n=8)
            beam('metal',(23,215*s,228),(23,89*s,284),7,n=6)
            box('paint',23,96*s,22,36,221,19)
            for z in [53,223]:hub('metal',(26,214*s,z),15,16,8,Z)
    # A different number of small square seals on each, even when colors are indistinguishable.
    face('paint',34,0,24,42,126,32,8,'Legend')
    for k in range(j+1):box('glint',57,(k-.5*j)*23,24,9,13,17,'Index')
def story_canopy(j):
    storybase(0,j)
    if j==0:
        # The stepped system draws water from the central tower, through two gated locks.
        for n in range(3):
            y=106*(n-1);z=211-46*n
            face('paint',33,y,z,46,112,42,13)
            face('metal',53,y,z,19,106,11,4)
            for k in range(3):
                box('edge',37,y+24*(k-1),z/2+13,12,20,z-60,'Cascade')
                box('lit',42,y+24*(k-1)-6,z/2+21,7,5,z-80)
            for s in sides:beam('glint',(52,y+38*s,z-13),(53,y-38*s,51),5,n=5)
            hub('metal',(57,y,z),22,13,10)
            hub('deep',(66,y,z),14,11,8)
            hub('lit',(72,y,z),7,7,6)
            pipe('paint',[(34,y-39,z+20),(31,y-26,z+49),(35,y+48,z+48)],8,5)
        pipe('metal',[(41,-157,43),(47,-54,57),(45,43,49),(45,137,51),(38,169,65)],7,6)
    elif j==1:
        # Orchid cloche and calibration weights.
        for s in sides:
            pipe('metal',[(29,141*s,54),(29,161*s,162),(29,137*s,218),(29,73*s,254),(29,0,261)],7,7)
            for k in range(3):hub('lit' if k==0 else 'paint',(41,151*s,102+26*k),8,22,7)
        for k in range(7):
            a=tau*k/7+.17
            path=[]
            for r,w,x in [(8,6,47),(52,24,44),(83,27,48),(111,5,65)]:
                q=r*cos(a);z=154+r*sin(a)
                path.append([(x-11,q-sin(a)*w,z+cos(a)*w),(x,q-sin(a)*w,z+cos(a)*w),
                             (x+9,q,z),(x,q+sin(a)*w,z-cos(a)*w),(x-11,q+sin(a)*w,z-cos(a)*w)])
            loft('Petal','glint' if k%3==0 else 'edge',path)
            pipe('metal',[(59,19*cos(a),154+19*sin(a)),(55,65*cos(a),154+65*sin(a)),(73,110*cos(a),154+110*sin(a))],3,5)
        valve(63,0,154,35)
        box('paint',36,0,54,50,291,28,'Vessel')
        box('metal',58,0,61,20,242,11)
    elif j==2:
        for k in range(9):
            y=(k-4)*39;z=126+31*sin(k*pi/2)+.4*k
            pipe('metal',[(27,y,238),(39,y,212),(39,y,83),(32,y,62)],12,6)
            hub('paint',(39,y,z),16,66,8,Z)
            for q in sides:hub('glint',(39,y,z+q*29),17,9,8,Z)
            hub('lit' if k%2 else 'edge',(59,y,z),12,19,7)
        for z in [49,238]:
            hub('paint',(23,0,z),17,366,8,Y)
            box('metal',39,0,z,12,362,11)
    else:
        for s in sides:
            box('metal',26,133*s,143,36,86,189)
            for k in range(4):
                z=77+k*42
                face('deep',44,133*s,z,17,76,32,6)
                box('edge',55,133*s,z,13,29,8)
        # Open library leaves with lines of lost text.
        for s in sides:
            poly=[(0,52),(84*s,77),(84*s,233),(0,207)]
            plate('glint',42,41,poly,'Leaf')
            for k in range(7):
                y1=(67 if k not in (0,6) else 54)*s
                beam('paint',(64,15*s,83+k*17),(64,y1,79+k*17+abs(y1)*.29),3,n=4)
            for y,z in [(121,242),(87,255),(151,228)]:hub('lit',(32,y*s,z),6,38,7)
        hub('metal',(61,0,129),9,172,7,Z)
        pipe('edge',[(56,-168,64),(75,-81,103),(72,-11,85),(75,58,103),(56,164,85)],7,6)
def story_driver(j):
    storybase(1,j)
    if j==0:
        # A scaffold in miniature, with counterweighted gantry and winch block.
        for s in sides:
            y=-54+s*66
            box('edge',28,y,143,24,14,211,'Stanchion')
            for k in range(3):
                beam('metal',(37,y,52+k*62),(37,-54-s*66,114+k*62),5,n=5)
            box('paint',32,-54,82+s*28,31,162,13)
        box('edge',33,0,245,31,331,32)
        box('metal',53,91,227,24,72,26)
        for s in sides:box('metal',48,92+20*s,183,8,6,98)
        hub('paint',(53,93,154),26,31,12)
        hub('lit',(69,93,154),14,13,8)
        face('edge',47,93,96,36,108,72,11)
        for q in range(5):tag('deep',66,46+q*18,94,6,24,19)
        for k in range(9):box('deep',50,34*k-137,246,9,18,13)
    if j==1:
        # Differential ballast and two sets of square lifting weights.
        beam('metal',(38,-159,235),(38,151,174),12,n=6)
        box('paint',30,0,145,41,38,211)
        for s in sides:
            y=s*101;h=204-20*s
            for d in sides:
                beam('metal',(41,y,h),(41,y+54*d,h-117),5,n=5)
            for k in range(2+(1 if s>0 else 0)):
                face('edge' if k==0 else 'paint',51+.47*k,y,h-105+k*22,41,87-k*17,23,5)
                box('glint',72,y,h-103+k*22,9,31,8)
            box('metal',42,y,h-116,33,122,11)
            hub('edge',(51,y,h),19,24,8)
        valve(58,0,203,37)
        for k in range(6):box('glint',51,0,59+k*15,14,17 if k%3 else 32,5)
    if j==2:
        for rr in [98,122]:
            rim('paint',(25,0,147),rr,12,36,28,0,(radians(-30),radians(219)))
        for k in range(17):
            a=radians(-28+k*15.3)
            radial('glint' if k%4 else 'lit',46,109,a,147,16,27 if k%4 else 46,7)
        beam('metal',(53,-93,53),(53,127,248),17,3,7,'Needle')
        beam('edge',(65,0,147),(65,134,253),8,3,5)
        valve(58,0,147,35)
        for k in range(6):
            face('paint',28,66+17*k,63,36,15,59-k*7,4)
    if j==3:
        # Launch carriage and cinder plume.
        for s in sides:
            beam('metal',(33,-103+s*57,42),(33,118+39*s,238-26*s),11,n=6)
            for k in range(6):hub('paint',(37,-104+34*k+s*57,48+31*k),9,47,6)
        plate('edge',51,31,[(-28,121),(27,84),(100,153),(126,223),(54,204)],'Rocket')
        plate('glint',67,18,[(72,185),(96,160),(125,218)],'Nose')
        valve(63,56,158,21)
        for k in range(3):
            y=-9+19*k;z=108-13*k
            beam('paint',(52,y,z),(53,y-19,z-22),11,17,7)
            beam('lit',(52,y-17,z-21),(48,y-83+22*k,z-64+15*k),11,2,6)
        for y,z in [(-91,181),(-114,156),(-136,126),(110,64),(131,89)]:
            hub('glint',(24,y,z),6,25,5)
def story_summit(j):
    storybase(2,j)
    if j==0:
        for k in range(3):
            y=118*(k-1);z=99 if k!=1 else 68
            beam('metal',(23,y,239),(23,y,z+91),8,n=6)
            column('paint',[(z,35,36,y,1.24),(z+27,29,36,y,1.08),(z+106,21,36,y,1.13),(z+119,12,36,y,1.03)],10,tag='Bell')
            for a,r in [(7,35),(83,25)]:
                column('metal',[(z+a,r,36,y,1.31),(z+a+9,r,36,y,1.31)],10)
            hub('lit',(37,y,z-6),16,21,8,Z)
            hub('glint',(57,y,z+59),13,11,7)
        beam('metal',(29,-175,240),(29,175,240),12,n=8)
    if j==1:
        for k in range(11):
            y=32*(k-5);top=250-abs(k-5)*22
            hub('metal',(28,y,(54+top)*.5),14,top-54,8,Z)
            hub('paint',(28,y,top-17),17,16,8,Z)
            face('deep',42,y,top-48,6,16,32,3)
            box('lit',45,y,top-52,6,6,21)
            box('glint',57,y,68,28,23,38)
        box('paint',33,0,55,53,391,23)
        for k in range(7):box('deep',67,40*k-119,78,19,16,21)
    if j==2:
        # Cut-glass rose with twelve amber tracery lobes.
        rim('metal',(29,0,154),123,17,31,24)
        for j in range(12):
            a=j*tau/12
            y,z=77*cos(a),154+77*sin(a)
            hub('paint' if j%2 else 'lit',(25+(j%2),y,z),20,41,8)
            rim('glint',(45,y,z),24,5,12,8)
            beam('metal',(29,0,154),(48,y,z),4,n=5)
        hub('paint',(33,0,154),36,44,8)
        valve(53,0,154,47)
        for s in sides:
            for z in [79,211]:
                plate('paint',23,26,[(159*s,z-33),(186*s,z),(159*s,z+33),(132*s,z)])
                hub('lit',(39,159*s,z),9,13,6)
    if j==3:
        for k in range(3):
            y=(k-1)*23;r=67+27*k
            loft('Orbit','metal',[[ (x,y+(r+w)*cos(a),150+(r+w)*sin(a)*.63+sin(a*2)*12) for x,w in [(11,-4),(32,-4),(32,4),(11,4)] ] for a in [j*tau/26 for j in range(26)]],True)
        for a,b,s in [(-92,169,19),(90,103,14),(43,217,13),(-33,97,8),(-109,108,12),(132,165,18)]:
            lens('glint',(32,a,b),s,43,8,'Moon')
        valve(56,0,150,48)
        for k in range(9):
            a=tau*k/9
            radial('lit',51,54,a,150,19,24,6)
def stories():
    for fn in [story_canopy,story_driver,story_summit]:
        for j in range(4):fn(j)
if __name__=='__main__':build();write()
