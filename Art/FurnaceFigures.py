"""Furnace / racing and siege operator rigs. +X forward +Y right +Z up in cm."""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
POR=OUT.parent/'Portraits'
roster=('Juno','Cairn')
joints=('body','head','upper_l','lower_l','hand_l','upper_r','lower_r','hand_r','panel_l','panel_r','device','waist','thigh_l','shin_l','boot_l','thigh_r','shin_r','boot_r')
def key(i,j):
    n=roster[i].lower()
    return 'deck_'+n if j==0 else n+'_'+joints[j]
def themeof(name):return int('cairn' in name or (name.startswith('furnace_') and name!='furnace_disc'))
shared=dict(ink='08111d',dark='172238',shell='304052',steel='667583',silver='bfcfd8',gold='f3b453',
            glass='0a2234',porcelain='f0ede6',pulse='ff355c')
def colors(i):
    # Safety lacquer with racing blue, oxidized stoneware with celadon.
    return dict(shared,main='2556ce',edge='4a8bfd',lamp='ffd470',metal='f69232',warm='ed512b',silk='173762',light='f8eed8',
        glass='142441',steel='516685',sky='7bd2ed') if i==0 else dict(shared,main='64b9a3',edge='a1dec6',lamp='96ffe0',
        metal='c89761',warm='f29845',silk='1c584f',light='f6eacf',shell='344052',glass='0b373b',sky='67b4b0')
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
            coords=' '.join(format(v,'.3f' if key.startswith('furnace_') else '.4f').rstrip('0').rstrip('.') if abs(v)>=.00005 else '0' for v in a+b+c)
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
def shine(m,x,y,z,r,points=4,phase=0,d=.6):
    # Individual rays of a convex-faceted compass rose.
    for j in range(points):
        a=tau*j/points+phase
        def v(b,u):return y+cos(b+a)*r*u,z+sin(b+a)*r*u
        plate(m,x,d,[v(0,.1),v(-pi/points,.38),v(0,1),v(pi/points,.38)],'Compass',.78)
def arc(m,p,r,w,d,n=24,a=0,b=360,axis=0,label='Ring'):
    rim(m,p,r,w,d,n,axis,(radians(a),radians(b)),label)

def ribs(p,axis,r,colors,n=12):
    for j,m in enumerate(colors):
        hub(m,add(p,mul(axis,j*1.47)),r-(j%2)*.61,1.69,n,axis,'Ribbed connector')

# A five-cutter reclaim wheel. Its contrasting edge blades and short
# counterweights reveal rotation against quiet backdrops and weapon fire.
def reclaim():
    part('furnace_disc')
    rim('ink',(0,0,0),23,7.1,5.9,30,2,label='Clutch')
    rim('metal',(0,0,0),22.1,2.4,7.1,30,2,label='Outer disc')
    rim('pulse',(0,0,0),17.8,1.4,7.3,30,2,label='Flux race')
    column('shell',[(-6.52,7.9),(-4,11.),(4,11.),(6.52,7.9)],15,tag='Spindle')
    hub('pulse',(0,0,0),6.3,13.4,15,Z)
    hub('ink',(0,0,0),3.6,13.85,10,Z)
    for j in range(5):
        sector(j*tau/5)
        beam('main',(9,-2.6,0),(17,2,0),4.9,4.,6,'Spoke')
        # Loft a wedge that runs radially outward then sweeps along the tangent.
        loft('Pitched vane','steel',[
            [(18,-8,-1.5),(22,7,-1.65),(22,7,1.65),(18,-8,1.5)],
            [(24,-7.6,-1.88),(27,8,-1.45),(27,8,1.45),(24,-7.6,1.88)],
            [(30,6,-1.21),(31,13,-.89),(31,13,.89),(30,6,1.21)],
            [(31,12,-.33),(30,17.96,-.21),(30,17.96,.21),(31,12,.33)]])
        loft('Ceramic tooth','silver',[
            [(23,-7,-1.3),(25,-7,-1.56),(25,-7,1.56),(23,-7,1.3)],
            [(28.75,4,-1.27),(31.45,4,-.54),(31.45,4,.54),(28.75,4,1.27)],
            [(30,14,-.44),(30.04,17.92,-.25),(30.04,17.92,.25),(30,14,.44)]])
        hub('ink',(22,-2,0),5.42,5.2,8,Z)
        hub('main',(22,-2,0),4.81,6.1,8,Z)
        hub('metal',(22,-2,0),3.1,6.8,8,Z)
        hub('pulse',(22,-2,0),1.64,7.2,7,Z)
        for s in sides:
            beam('pulse',(25,1,s*1.7),(29,8,s*1.04),.88,.51,6,'Sweep index')
        arc('pulse',(0,0,0),23.67,1.9,7.24,5,16,38,2,'Return light')
    sector()

def crawler():
    part('furnace_cart')
    # Forward face has two daylight strips and a low recovery eye.
    spine('shell',[(-48,22,14,31,4,5),(-39,28,11,42,6,4),(27,28,11,44,6,4),(51,23,19,33,6,5)],'Keel')
    spine('main',[(26,24,25,40,2,3),(45,26,21,39,5,4),(55,17,22,35,4,3)],'Prow')
    face('ink',54,-.01,28,4,25,10,2,'Head lamp frame')
    face('pulse',56.3,0,28,1.9,19,4,1.25,'Daylight')
    rim('metal',(53.45,0,18),5.43,2.5,4.9,10,1,label='Recovery eye')
    hub('ink',(0,0,42),30.6,9,20,Z)
    hub('metal',(0,0,47),27,4.45,20,Z)
    hub('silk',(0,0,50),26,4,20,Z)
    rim('pulse',(0,0,50),26.91,2,2,20,2)
    for s in sides:
        for j in range(3):
            x=-35+35*j
            y=s*33
            hub('ink',(x,y,15),13.6,20,12,Y,'Cushion tire')
            hub('steel',(x,y+s*8,15),10.53,5,12,Y,'Wheel')
            hub('main',(x,y+s*10,15),7.53,3.5,10,Y)
            hub('metal',(x,y+s*10.89,15),4.62,2.1,8,Y)
            hub('ink',(x,y+s*11.46,15),2.13,1.0,6,Y)
        for j in range(9):
            x=-36+j*9
            side('steel'if j%2 else 'shell',x,s*33,2.,8.73,21,4,1.26,'Track pad')
            side('shell',x,s*33,29.,8.73,21,4,1.11,'Tread')
        for e in sides:
            for k in range(5):
                t=(k-2)*pi/5
                a=(e*35+e*13*cos(t-.305),s*33,15.5+13*sin(t-.305))
                b=(e*35+e*13*cos(t+.305),s*33,15.5+13*sin(t+.305))
                band('steel' if k%2 else 'shell',s*33,21,[(x+v*e*2*cos(t),z+v*2*sin(t)) for x,y,z,v in [(*a,1),(*b,1),(*b,-1),(*a,-1)]],'Track shoe')
        side('silk',1,s*32,34,100,20,11,3,'Bogey shroud')
        side('main',3,s*33,36,93,20,9,3,'Track fender')
        side('metal',-24,s*42,36,24,4,7,1.43,'Exhaust trim')
        for k in range(3):box('ink',-31+6*k,s*43.5,36,3,2.5,5.2,'Exhaust')
        side('light',20,s*42.3,36,33,2,3,1)
        side('pulse',37,s*43,36,9,2,4,.92)
        face('pulse',49,s*31,34,2,13,3.8,1.21)
        for j in range(3):
            side('dark',-42+j*6,s*19.7,40,5,11,8,2)
    for k in range(5):face('steel',-48,k*8-16,24,3,5,9,1)

def turret():
    part('furnace_turret')
    hub('shell',(0,0,1.36),25.2,7.52,18,Z,'Traverse')
    rim('metal',(0,0,1.9),26,3,3,18,2)
    # Allow the rear of the inclined tube to travel down its recoil rail.
    hub('main',(0,0,4.69),23,2.37,18,Z)
    side('ink',-31,0,17,24,39,29,6,'Counterweight')
    side('main',-35,0,21,19,46,27,4,'Cassette')
    face('shell',-44,0,21,3.5,40,20,4,'Breech grille')
    for k in range(5):face('pulse' if k==1 else 'metal',-45.9,0,13+3.8*k,2.2,32,1.8,.56)
    for s in sides:
        side('shell',1,s*21,21,49,13,38,6,'Yoke')
        side('main',3,s*25,25,50,13,34,7,'Sledge')
        side('light',3,s*29,34,37,7,9,3,'Inlay')
        hub('silk',(2,s*31,24),12.,7,14,Y)
        hub('metal',(2,s*34,24),9.,4,14,Y)
        hub('ink',(2,s*35.5,24),6.,2,12,Y)
        hub('pulse',(2,s*36.23,24),3.48,1.46,12,Y)
        hub('steel',(2,s*13,26),6.,6.18,12,Y,'Pivot')
        face('ink',27,24*s,25,4,12,20,2.51,'Rangefinder')
        lens('pulse',(29.1,24*s,29),3.98,3.41,10)
        face('metal',29.3,24*s,21,1.29,8.21,3.14,.86)
        for k in range(3):
            side('metal',-18+k*4,31.75*s,21,2.46,2.24,10,.72)
            hub('dark',(-37,k*6*s+7*s,32),3,10,8,Z,'Capacitor')
            hub('warm',(-37,k*6*s+7*s,36.61),2.6,2.1,8,Z,'Cap')

def tube():
    part('furnace_barrel')
    oculus('shell',(0,0,0),[(-9,9),(-5,12.75),(14,12.75),(18,10.4),(46,9.61),(50,7.79),(60,7.79)],14,'Barrel')
    for x,r in ((-3,12.96),(8,12.95),(17,11.84),(25,10.84),(47,10.41)):
        hub('metal',(x,0,0),r,2.49,14)
    for j in range(6):
        global spin
        spin=tau*j/6
        side('main',33,9.6,0,25,3,6,1.84,'Cooling stave')
        box('ink',34,11.12,0,14,1,3,'Flute')
        box('pulse',35,11.61,0,11,.61,1.17,'Charge')
    spin=0
    hub('ink',(59.7,0,0),8.35,2.86,16)
    rim('pulse',(60,0,0),7.12,1.66,3.86,16)
    rim('main',(61.25,0,0),12.73,5.2,12,16)
    rim('gold',(66,0,0),12.94,2.21,2.26,16)
    rim('shell',(67.65,0,0),11.57,3.98,6.66,16)
    rim('metal',(70,0,0),11.88,2.38,2.,16)

def gear():
    reclaim();crawler();turret();tube()

def chevron(m,x,y,z,size,hand=1,tag='Route slash'):
    for s in sides:
        plate(m,x,.068*size,[(y+hand*a*size,z+b*s*size)for a,b in ((.71,.02),(0,.71),(-.42,.71),(.28,.02))],tag,.93)
def mark(i,p,r):
    x,y,z=p
    if not i:
        arc('lamp',p,r,r*.21,.16*r,14,35,277,label='Reclaimer spiral')
        plate('metal',x+.06*r,.15*r,[(y+r*a,z+r*b)for a,b in [(.13,.32),(.82,.63),(.57,-.71),(.16,-.39)]],'Airfoil')
        chevron('light',x+.076*r,y-.17*r,z,.55*r)
    else:
        for k in range(3):
            w=1.71-.44*k
            face('lamp'if k==2 else 'gold',x,y,z+(-.61+.61*k)*r,.16*r,w*r,.43*r,.112*r,'Cairn stone')

def serial(x,y,z,digit):
    # Recessed strip on the shoulder. Raised numerals are made of short
    # hard-edged segments, so the mask is readable without any font asset.
    face('ink',x,y,z,.62,10.4,7.7,.76,'Operator tab')
    face('main',x+.32,y,z,.31,9.7,7.12,.68,'Enamel')
    for char,center in [('1',y-1.94),(digit,y+1.94)]:
        for code in {'1':'bc','6':'acdefg','7':'abc'}[char]:
            dx,dy,w,h=dict(a=(0,2.51,2.33,.62),g=(0,0,2.33,.62),d=(0,-2.51,2.33,.62),
                b=(1.26,1.27,.65,2.21),c=(1.26,-1.27,.65,2.21),e=(-1.26,-1.27,.65,2.21),f=(-1.26,1.27,.65,2.21))[code]
            box('light',x+.53,center+dx,z+dy,.26,w,h,'Serial')
    for k in range(2):box('metal',x+.54,y-3.43,z+(.61 if k else -.61),.28,1.57,.61,'Rib')

def screen(mat,rows,start,end,n,thick,title):
    """A wrapped face window. X/Y center and radii per course, z step at the temples."""
    rings=[]
    for j in range(n+1):
        a=radians(start+(end-start)*j/n)
        p=[(cx+cos(a)*rx,ry*sin(a),z+(1.-cos(a))*bow)for z,cx,rx,ry,bow in rows]
        q=[add(v,(-cos(a)*thick,-sin(a)*thick,0))for v in p]
        loft_pts=q[::-1]+p
        rings.append(loft_pts)
    loft(title,mat,rings)

def juno_head():
    part(key(0,1))
    sculpt('ink',[(.67,0,0,8.27,9,.79),(4,2,0,12,12,.69),(13,1,0,15,14,.82),
        (20,-2,0,16.8,14.22,.84),(29,-3,0,13.55,11.94,.89),(32,-4,0,8,7,.89)],22,'Shock liner')
    sculpt('main',[(11,-5,0,11.14,14.31,.73),(20,-5,0,15.88,16.04,.87),
        (28,-5.7,0,17.3,15.74,.88),(33,-7,0,13.67,12.2,.97),(35.41,-7.61,0,8.17,6.55,.87)],22,'Sculpted hard shell')
    # A downhill wraparound visor. Distinct tapered sunband above a smoked faceted shield.
    screen('ink',[(10,0,16.6,16.,7.3),(21,.72,18.86,17.49,1.),(24,.4,16.76,17.5,.26)],-83,83,22,3.92,'Seal')
    screen('glass',[(10.9,.75,16.91,16.66,7.33),(19,1.08,19.18,17.9,2.38),(23.65,1,17.8,17.6,-.22)],-74,74,24,2.89,'Mirror')
    screen('silk',[(18.03,1.32,19.38,17.97,3.05),(23.41,1.21,18.,17.9,-.63)],-66,66,21,.78,'Polarized upper band')
    screen('metal',[(13.1,1.9,17.91,17.83,7.36),(16.8,1.69,19.15,18.24,5.11)],-72,72,23,.84,'Amber pulse')
    screen('lamp',[(14.11,2.32,18.21,18.01,6.78),(15.65,1.96,19.01,18.47,5.86)],-69,69,23,.73,'Iris light')
    screen('sky',[(19.67,1.99,19.43,18.43,1.21),(20.14,2.03,19.23,18.78,1.16)],-54,-14,9,.42,'Reflected horizon')
    screen('edge',[(22.47,1.5,18.92,18.7,.24),(24.61,1.43,18.18,18.53,.3),(27.61,-.02,15.89,17.49,-.43)],-80,80,20,3.51,'Brow')
    screen('metal',[(23.62,2.02,19.53,19.21,.75),(24.72,1.78,19.54,19.43,.66)],-76,76,24,1.19,'Leading edge')
    # Race helmet crest and a deliberately asymmetric ceramic cap.
    spine('main',[(-25,4.7,26,31,.7,1.9),(-13,11.91,25,35.38,1.46,3.1),(0,12.11,24,34.83,2.,4.21),
         (12,9.42,24,31,1.11,2.41),(18,5,24.3,27.89,.9,.88)],'Crown')
    for a,delta in [(-3.08,1.25),(.87,2.78)]:
        spine('light' if a<0 else 'metal',[(-21,delta,29,32.66,.42,.43),(-9,delta,31.2,35.94,.48,.51),
              (2,delta,31,35.19,.5,.41),(13,delta,27,31.21,.41,.56),(19,delta,24.67,27.75,.31,.21)],'Long stripe',a)
    for s in sides:
        # Twin return channels and the reel-bearing headset.
        band('main',s*13.49,5.16,[(-24,19),(-17,27),(-2,27),(5,20),(5,12),(-9,7),(-20,14)],'Occipital guard')
        band('metal',s*15.2,3.4,[(-24,22),(-15,25),(-8,23),(-2,16),(-5,15),(-19,18)],'Air scoop')
        for k in range(3):
            side('ink',-16+3*k,s*16.81,20.64-k*.75,1.7,.77,3.91,.61,'Inlet')
        hub('ink',(-3,s*15.,16.3),8.2,6.55,16,Y,'Reel')
        hub('edge',(-3,s*18.2,16.3),7.08,2.94,16,Y)
        hub('silk',(-3,s*19.68,16.3),5.84,1.32,16,Y)
        arc('metal',(-3,s*20.61,16.3),4.91,1.36,1.43,16,24,320,1)
        hub('lamp',(-3,s*20.29,16.3),2.33,1.21,10,Y)
        beam('metal',(-2,s*15.4,11.9),(11,s*12.74,6.2),2.42,1.8,9,'Jaw hinge')
        wrap('main',18.81,7.22,s,[(.51,1),(15,6),(15.36,13.89),(9.71,12.46),(.51,7.91)],'Cheek guard',.88,.36)
        wrap('light',22.1,1.51,s,[(2.1,3.18),(12.86,7.16),(12.26,9.67),(3.29,7.12)],'Enamel',.88,.4)
        for k in range(3):
            y=8.82+k*2.19
            wrap('ink',22.6,.8,s,[(y,7.04+k*.31),(y+1,7.4+k*.33),(y+1.14,10.32+k*.65),(y,10.+k*.49)],'Vent',.91,.39)
        cable('gold',s,[(-8.01,12.72,11.2),(-5,13.4,8.2),(3.8,12.51,3.11),(9,10.32,5.2)],1.03)
        fastener((16.92,13.14,11.77),s,1.11)
    face('ink',18.91,0,5.6,5.3,9.9,8.6,1.83,'Chin')
    face('metal',21.58,0,5.81,.81,8.71,7.32,1.61)
    face('dark',22.01,0,5.86,.74,6.66,5.31,1.1)
    chevron('lamp',22.52,0,6,2.9)
    for k in range(2):
        x=-9-4*k
        beam('shell',(x,14.55,23),(x-7,15.4,35-6*k),1.4,.73,7,'Telemetry')
        beam('lamp',(x-5.2,15.21,31.91-4.42*k),(x-7.4,15.52,35.43-6*k),.8,.59,6,'Telemetry')
    hub('ink',(15.39,-9.47,26.51),2.78,2.67,9)
    hub('light',(16.81,-9.47,26.51),1.61,.94,8)
    for s in sides:
        # Staggered reflective course marks under both temples.
        for k in range(3):
            a=24+8*k
            screen('sky'if k==1 else 'edge',[(12.31,2.21,17.78,17.65,6.97),
                (12.94,2.36,18.11,17.82,7.11)],a*s,(a+5.11)*s,3,.57,'Road marks')
        for k in range(3):
            x=3-2.1*k
            hub('metal',(x,s*19.5,19.31+1.45*k),.91,1.39,8,Y,'Communication stud')
def cairn_head():
    part(key(1,1))
    # Strongly separated brow, wedge jaw and a raised periscope offset to the right.
    sculpt('ink',[(-1,0,0,10.7,12.1,.72),(6,1,0,14.7,16,.64),(20,0,0,16.61,17.21,.61),
        (27,-3,0,13.8,15.12,.63),(30,-3,0,10.55,12.01,.61)],20,'Filter hood')
    spine('silk',[(-18.3,10.1,7.01,28.2,3.4,3.8),(-11,17,4.47,32.41,5.2,5.68),(4,17.3,3.37,31.,4.4,5.12),
         (11,15.52,7.1,26.,4.32,2.31)],'Helmet shell')
    face('shell',9.31,0,15.94,12.48,33.7,24.74,4.4,'Face frame')
    face('ink',15.01,0,17.65,6.21,32.14,14.36,3.61,'Isolation gasket')
    face('glass',18.36,0,18.6,1.77,29.71,11.77,2.01,'Sight glass')
    # Main observation port has a coaxial focus lamp and louvered outer ring.
    oculus('steel',(19.11,-5.24,18.39),[(-1.72,8.77),(1.66,8.91),(2.7,7.82)],16,'Eye port')
    hub('ink',(22.06,-5.24,18.39),7.61,1.79,18)
    arc('metal',(22.91,-5.24,18.39),7.28,1.21,1.28,20,31,338)
    hub('silk',(23.34,-5.24,18.39),5.29,1.32,16)
    lens('lamp',(24.05,-5.24,18.39),4.31,2.12,16)
    lens('glass',(25.02,-5.24,18.39),2.36,1.13,12)
    shine('light',25.7,-6.23,19.51,1.33,4,.21,.39)
    for j in range(3):
        y=5.12+3.83*j
        face('metal',19.27,y,18.51,2.46,3.35,9.2-j,1.06)
        face('ink',20.71,y,18.49,.89,2.57,8-j,.61)
        face('lamp',21.22,y,18.81+.3*j,.83,1.33,5.+j*.41,.52)
    spine('main',[(-17,12,22,30,1.23,3.4),(-11,18.62,22.31,34.23,2.,4.18),
        (9,18.85,23.21,34.51,1.61,3.12),(17,18,23.62,31.91,1.28,1.21),(23,16,24.5,27.36,.51,.93)],'Impact visor')
    face('edge',22.82,0,26.54,2.22,31.4,4.71,1.3,'Sun visor')
    face('metal',23.29,0,24.94,2.51,29.9,1.38,.53)
    for j in range(4):
        x=1.51-5*j
        crown('shell',x,0,33.63,4.,22-j*.81,3.91,1.11,'Top fluting')
    crown('metal',10,0,34.23,8.2,17.11,3.2,2,'Crown clamp')
    side('silk',9,0,35.91,7.06,12.32,2.2,.9)
    for s in sides:
        for k in range(3):
            y=6.1+3.51*k
            wrap('ink',19.48,.8,s,[(y,28.6),(y+1.47,28.6),(y+2.14,30.8),(y+.61,30.8)],'Brow marks',.86,.013)
        side('shell',-1,s*16,16.33,23.66,8.31,21.4,3.46,'Filter block')
        side('main',-1,s*19,16.41,20.21,5.31,17.4,3.19)
        side('dark',-1,s*21.67,17.41,16.44,1.8,10.1,2.21)
        for k in range(4):
            side('metal',-6+3.32*k,s*22.48,17.41,1.91,1.49,7.27,.58,'Heat sink')
        hub('shell',(14,s*12,6.49),6.74,8.87,10,X,'Respirator')
        hub('metal',(18.31,s*12,6.49),5.96,3.27,12)
        hub('ink',(20.02,s*12,6.49),4.68,1.3,12)
        for k in range(4):face('steel',20.81,s*12,3.82+k*1.81,1.12,7.82-(1.63 if k in (0,3)else 0),1.06,.36)
        cable('shell',s,[(-5,13.1,12),(1,17,4),(7,17.1,3.3),(11,14.51,6.4)],2.63,9,'Intake')
        cable('metal',s,[(-5,13.41,14.3),(1,17.94,6),(7,18.37,5.8),(11,16.01,7.11)],1.03)
        face('metal',16.72,s*16.27,19.44,5.37,3.28,11.51,1.11)
        fastener((19.69,16.27,21.44),s,.94)
    face('shell',15.02,0,5.39,8,14.42,14.21,3.11,'Chin splint')
    face('main',19.21,0,4.72,4.18,12.62,11.47,2.21)
    face('ink',21.62,0,5.1,1.21,10,9.2,1.71)
    mark(1,(22.39,0,5),4.47)
    # Periscope with its own sighting axis and locking pin.
    side('metal',-5,13.8,36.83,6.36,5.32,15,1.57)
    side('silk',-3,13.8,42.22,11,10,8.51,1.48)
    face('light',2.31,13.8,42.42,2.72,10.64,8.13,2)
    face('ink',3.81,13.8,42.42,1.52,8.88,6.21,1.21)
    face('lamp',4.74,13.8,42.58,.91,6.94,2.86,.9)
    hub('shell',(-5,18.74,42.32),3.01,3.14,8,Y)
    hub('gold',(-5,20.21,42.32),1.61,1.43,6,Y)
    for k in range(10):
        t=(k+1)*tau/12
        if k in (2,8):continue
        radial('light'if k in (0,4,9)else 'steel',23.62,6.71,t,18.39,.34,.93,1.31,'Inspection tick')
        fit_after(len(current)-1,lambda x,y,z:(x,y-5.24,z))
    for j in range(3):face('steel',24.01,8.5+j*2.1,26.56,.43,1.32,3.58,.37,'Sighting notch')
    for k in range(2):fastener((24.06,12.23-2.31*k,26.58),-1,.74)
    for s in sides:
        fastener((18.41,15.64,11.7),s,1.02)
        fastener((20.07,16.27,16.73),s,.94)

def stand(i):
    part(roster[i].lower()+'_stand')
    for c,a,b,r in [('shell',-59.48,-56.35,30.91),('metal',-56.42,-55.12,30.1),('main',-55.24,-52.65,28.96),('ink',-52.76,-49.69,24.61)]:
        sculpt(c,[(a,0,0,r-.71,r+1.,.91),(a+.51,0,0,r,r+1.7,.91),(b,0,0,r-.71,r+1,.91)],32,'Plinth')
    for j in range(16):
        sector(j*tau/16)
        face('lamp' if j%4 else 'edge',30.9+1.69*abs(sin(j*tau/16)),0,-58.01,1.07,4.21,1.33,.4)
    sector()
def chest(i):
    part(key(i,0))
    width=24+4.8*i
    sculpt('ink',[(-55,0,0,13,16,.72),(-48,0,0,15,18,.77),(-39,1,0,14.,16.2,.63),
        (-24,0,0,18,width-.51,.66),(-13,0,0,15.8,width,.68),(-6,-1,0,11.57,16,.84)],18,'Flight fabric')
    for k in range(3):
        z=-50.63+4.47*k
        sculpt('shell'if k!=1 else 'silk',[(z,0,0,15.8,18+k,.83),(z+2,0,0,16.72,19+k,.78),
            (z+4.95,0,0,16.3,18.5+k,.71)],16,'Elastic lamellae')
        face('steel',16.34,0,z+2.12,2.65,12+2*k,2.86,.78)
    hub('dark',(0,0,-1.22),11.1,23.1,16,Z,'Neck')
    ribs((0,0,-8.74),Z,13.96,['shell','metal','ink','lamp'],16)
    side('shell',-15.31,0,-24,11.27,28,34,4.14,'Harness frame')
    face('main',-21.27,0,-24,6,23.44,39,4.13)
    face('dark',-24.82,0,-24,3,17.26,34,2.32)
    for j in range(7):
        face('lamp'if j==1 else 'steel',-26.47,0,-12-j*3.86,1.52,13,2,.72)
    for s in sides:
        hub('steel',(0,s*(23+i*3),-13),9.76,16.88,14,Y,'Shoulder hub')
        hub('shell',(0,s*(26+i*3),-13),11.3,4.82,14,Y,'Bearing')
        beam('steel',(-15,s*8,-10),(-18,s*15,-5),4,4.81,10)
        cable('shell',s,[(-20,8,-39),(-20,15,-33),(-18,19,-16),(-9,18,-7),(-1,16,-8)],2.11,8)
        if not i:
            wrap('main',19.13,9,s,[(0,-40),(0,-10),(12,-5),(24,-11),(22,-27),(14,-37)],'Racing shell')
            wrap('edge',23.55,4.54,s,[(0,-22),(9,-7),(21,-9),(20,-16),(6,-24)],'Protective bib')
            wrap('light',25.97,1.41,s,[(6,-21),(15,-11),(19,-11),(9,-22)],'Rank twill')
            wrap('metal',26.14,1.21,s,[(9.51,-21),(19.52,-12),(22,-12),(12,-21)],'Flash')
            for t in range(3):
                wrap('silk',21.4-1.1*t,3.,s,[(8,-29-3*t),(20,-22-3*t),(19,-25-3*t),(8,-31-3*t)],'Draft deflector')
            cable('metal',s,[(-13,13,-12),(-4,14,-2),(8,14,-5),(16,13,-9),(19,13,-13)],3.23,9,'Padded collar')
            cable('warm',s,[(-13,16,-12),(-4,16,-3),(8,16,-5.96),(16,16,-9.5),(19,15,-13.2)],2.07,8,'Piping')
            wrap('ink',23.56,4.73,s,[(10,-43),(11,-35),(20,-15),(24,-12),(24,-18),(15,-44)],'Cross strap',.92,.32)
            for k in range(3):
                y=14.8+1.78*k
                z=-36+4.42*k
                face('steel',24.95-.32*y,s*y,z,3.17,6.76,3.41,.76,'Webbing')
                face('lamp' if k==1 else 'dark',26.54-.32*y,s*y,z,.81,4.33,1.35,.47)
            for k in range(4):fastener((20,18.82,-14.1-k*2.41),s,.86)
        else:
            wrap('shell',18.7,12.46,s,[(0,-40),(0,-6),(15,-3),(29,-11),(25,-34),(16,-42)],'Shock plate',.87,.19)
            wrap('main',23.56,8.86,s,[(1,-34),(1,-13),(11,-6),(21,-9),(25,-25),(17,-35)],'Pressure front',.91,.23)
            wrap('edge',27.7,3.52,s,[(2,-21),(5,-9),(16,-8),(21,-13),(13,-20)],'Ceramic',.89,.25)
            for k in range(4):
                wrap('silk',30.26,1.82,s,[(3.63+3*k,-18),(5.85+3*k,-14),(8.04+3*k,-14),(5.36+3*k,-18)],'Intake',.99,.25)
            cable('dark',s,[(-18,9,-14),(-7,17,-6),(7,18,-3.71),(15,15,-7),(22,15,-15)],3.33,9)
            for k in range(4):
                y=14.51+2.71*k
                hub('metal',(12,y*s,-7.51-.4*k),3.43,4.46,8,Y,'Collar')
                hub('ink',(14.91,y*s,-7.51-.4*k),1.26,1.72,7)
            side('silk',14,22*s,-27,12.66,11,27,2.78,'Flank canister')
            side('metal',16,22*s,-29.94,12.86,10,14,2.11)
            face('ink',22.37,22*s,-29.94,2.31,7.86,11.4,1.76)
            for k in range(3):face('lamp' if k==0 else 'metal',23.76,s*22,-26.9-3.14*k,1.37,5.36,1.69,.57)
            side('light',14.01,22*s,-17,13.4,11.38,5.21,1.02)
            fastener((20.92,22,-17.2),s,1.23)
            cable('warm',s,[(23,12,-24),(25,14,-32),(21,17,-39),(9,20,-43),(-1,18,-43)],1.68)
            cable('metal',s,[(22,12,-23),(25,15,-30),(22,18,-38),(9,21,-41),(-1,19,-41)],1.69)
    if i:
        face('metal',27.6,0,-28,4.96,21.12,18.14,4.64,'Insignia frame')
        face('ink',30.01,0,-28,2.73,18.41,15.42,3.51)
        mark(i,(31.52,0,-28),6.13)
        for s in sides:fastener((31.19,7.48,-26.98),s,.73)
    else:
        hub('ink',(22.35,0,-24.23),9.44,8.9,20)
        arc('metal',(26.21,0,-24.23),8.61,1.86,2.62,24)
        hub('silk',(27.27,0,-24.23),6.94,1.48,18)
        mark(i,(28.41,0,-24.23),5.78)
    stand(i)

def pack(i,s):
    part(key(i,8 if s<0 else 9))
    hub('shell',(0,0,0),5.78,8.51,10)
    beam('steel',(0,0,0),(-8,s*11.4,4.3),3.,3.52,8,'Pivot')
    if not i:
        # Three guide rollers on the left shoulder, line reel on the right.
        z=10 if s<0 else 17
        band('silk',s*11,10,[(-16,-22),(-15,z+7),(-7,z+10),(-2,z+7),(2,-12),(-6,-24)],'Return rail')
        side('metal',-9,s*11,z-3,14,11,22.12,3.84,'Drive')
        side('ink',-9,s*11,z-4,11.32,12,17.66,2.21,'Bay')
        hub('shell',(-9,11*s,z),10.14,15.51,14,Y)
        for k in (-1,1):
            hub('main',(-9,11*s+k*7.42,z),11.58,3.82,16,Y)
            hub('edge',(-9,11*s+k*9.22,z),9.57,1.83,16,Y)
            hub('lamp',(-9,11*s+k*10.37,z),6.44,1.27,14,Y)
            hub('ink',(-9,11*s+k*11.02,z),4.32,1.24,12,Y)
        for k in range(4):
            hub('metal',(-9,(6.4+3*k)*s,z),10.66,2.25,16,Y,'Coiled line')
        beam('metal',(-6,s*9,z+9.2),(-16,s*9,1),1.52,n=7)
        side('warm',-9,11*s,-11,13.3,14.3,5.43,1.92)
        if s>0:
            # Whip flag breaks up the reel's silhouette on the parade side.
            cable('shell',s,[(-8,9,z),(-18,16,z+10),(-19,19,z+21.42)],1.37)
            side('lamp',-19,s*19,z+19.43,3.67,3.52,6.43,1.22)
            strap('metal',[((-19,19,z+22),(-19,19,z+14)),((-29,22,z+23),(-27,21,z+17)),((-34,26,z+20),(-31,25,z+15))],(.24,-.29,0),'Pennant')
    else:
        # Offset rows of telescopic range shells. Lit contacts indicate charge.
        side('shell',-9,s*10,-5,18,18,44,3.62,'Pack')
        side('silk',-12,s*11,9,17,23,37,3.52,'Magazine')
        for k in range(2):
            y=s*(5.13+12.61*k);z=(29 if s<0 else 21)+8*(1-k)
            hub('metal',(-11,y,z-14),6.24,26.8,10,Z,'Canister')
            hub('ink',(-11,y,z-4.22),6.41,5.2,10,Z)
            hub('lamp',(-11,y,z-3.41),6.54,1.42,10,Z)
            hub('light',(-11,y,z),6.11,3.81,10,Z)
            hub('steel',(-11,y,z+2.48),4.51,2.97,10,Z)
            side('main',-5,y,z-14,6,10.21,16,2.4,'Plate')
            face('ink',-1.73,y,z-14,1.31,7,12.04,1.42)
            face('warm',-.91,y,z-14,1.27,2.74,9.41,.79)
        for k in range(4):
            side('steel',-15,s*21,-15+4*k,11.26,3.54,2.81,.71)
        pipe('gold',[(-7,s*12,-22),(-8,s*21,-14),(-15,s*24,7),(-11,s*20,16)],1.72)

def shoulder(i,s):
    if not i:
        sculpt('main',[(-13,0,s*1,9.1,8.8,.69),(-8,-1,s*2.1,13,11.71,.72),(-1,-1,s*2,13.86,12.4,.79),
            (5,-1,s*2,11.9,9.61,.84),(8,-2,s*2,8.,6.21,.92)],16,'Speed cup')
        band('metal',s*10.6,4,[(-10,-8),(-12,1),(-4,6),(6,3),(10,-3),(7,-11),(-3,-11)],'Skid')
        hub('shell',(-3.61,13.6*s,-2),7.77,3.71,14,Y)
        hub('ink',(-3.61,15.3*s,-2),6.57,1.53,14,Y)
        arc('lamp',(-3.61,s*16.24,-2),4.91,1.09,1.26,14,-44,214,1)
        hub('gold',(-3.61,s*16.19,-2),2.37,1.26,8,Y)
        if s>0:
            face('silk',12.67,2.47,-3.4,2.39,11.34,8.5,1.71,'Team badge')
            serial(13.97,2.47,-3.4,'6')
        else:
            for k in range(2):
                wrap('light' if k else 'metal',14.13,2.36,s,[(.23+k*3.1,-8),(4+k*3.1,1),(6.82+k*3.1,.54),(2.91+k*3.1,-8)],'Team bar',.96,.39)
        for k in range(5):
            y=1.11*s+k*s*1.41
            box('gold',3.61,y,6.47,1.84,.63,1.53,'Shoulder marks')
        beam('edge',(4,12*s,3),(-12,9*s,6),1.26,1.42,8,'Gusset')
    else:
        side('silk',-2,1*s,-2,31,21,27,5.6,'Shoulder block')
        crown('main',-2,s*3,4.76,34,25,11.66,6.45,'Reinforced cover')
        crown('metal',-2,s*3,9.81,27,21,3.84,5.13)
        side('edge',-2,13*s,2,29,7.8,14,3.26,'Pauldron')
        side('ink',-2,s*16.61,2,23,3.15,10,2.71)
        for j in range(4):
            side('warm' if j<2 else 'steel',-9+j*5,s*17.83,2.11,3.68,2.8,5.88,.81)
        side('shell',-2,12*s,-9.8,24,7.2,10.58,2.8)
        for j in range(2):
            face('main' if j==1 else 'steel',14-j*1.03,s*2,5.61-j*8.73,5.96,17.84,8.93,2.11)
            if j and s>0:serial(16.19,2,-3.11,'7')
            else:face('light' if j else 'silk',17.11-j*1.03,s*2,5.74-j*8.73,1.46,12.39,3.86,.76)
            if not j:face('lamp',18.04,s*2,5.77,1.31,8.74,1.55,.56)
        for k in range(3):box('shell',-5+4.56*k,s*3,11.74,2.83,15.31,1.91,'Tread')
        for k in range(3):side('metal',-10+3.41*k,15.72*s,-10.31,1.74,1.67,5.42,.52,'Cooling strip')
        for k in range(2):fastener((15.61,8.24,-1.41-3.65*k),s,.91)

def glove(i,s,j):
    part(key(i,j))
    sculpt('ink',[(-9,.32,0,4.94,3.12,.63),(-7,.47,0,5.74,3.61,.65),
        (-2,0,0,4.5,3.17,.76),(.9,0,0,3.91,2.78,.74)],12,'Glove')
    band('main',s*3.05,2.73,[(-4.33,-7.11),(-3.51,-1.11),(2.99,-1.33),(4,-7.3)],'Dorsal')
    hub('ink',(0,s*4.35,-4.42),2.67,.82,8,Y)
    hub('lamp',(0,s*4.91,-4.42),1.39,.68,8,Y)
    # The projecting hand splays two fingers to steer the remote tool,
    # while the balancing glove keeps all four fingers loosely curled.
    for a in range(4):
        x=3.99-a*2.41
        spread=(1.5-a)*(.54 if i else .83) if s<0 else 0
        root=(x,s*.96,-7.28)
        joint=(x+.11+spread*.44,s*1.72,-11.17+(.91 if a==3 else 0))
        curl=(1.4 if i else .5)+.45*a if s<0 else 4.17
        tip=(x+.14+spread,-s*curl,(-16.75 if s<0 else -12.81)+abs(a-1)*1.12)
        mid=add(mul(add(joint,tip),.5),(0,s*.63,-.61))
        for u,v,h in [(root,joint,'shell'),(joint,mid,'dark'),(mid,tip,'steel')]:
            beam(h,u,v,1.26,1.09,7,'Digit')
        beam('edge' if a!=1 else 'metal',add(root,(0,s*1.13,0)),add(joint,(0,s*1.04,0)),.91,.71,6,'Knuckle')
        hub('main',joint,1.34,2.4,8,X)
        hub('gold',add(root,(0,s*2.3,0)),1.04,2.14,7,Y)
    pipe('ink',[(3.28,-s*1.12,-3.01),(5.41,-s*2.42,-6.7),(5.63,-s*4.71,-9.11)],1.75,7,'Thumb')
    hub('metal',(5.11,-s*2.39,-6.12),1.98,2.15,8,X)
    arc('metal',(0,0,-1.44),5.49,2.57,2.01,14,axis=2)
def sleeve(i,s):
    j=2 if s<0 else 5
    part(key(i,j))
    beam('dark',(0,0,0),(0,0,-24.5),8.82+1.21*i,6.43+i,12,'Arm')
    hub('steel',(0,0,-24),6.69,12,12,Y)
    shoulder(i,s)
    hub('shell',(0,6.1*s,-24),5.6,1.96,12,Y)
    hub('edge',(0,7.15*s,-24),3.33,1.35,8,Y)
    ribs((0,0,-19),Z,7.71+1.04*i,['ink','metal','silk'],12)
    part(key(i,j+1))
    sculpt('dark',[(-24,0,0,5.62,5,.79),(-16,0,0,6.49,6,.84),(-7,0,0,8.31,7.15,.76),(0,0,0,6.17,6.71,.88)],14,'Elbow')
    sculpt('main',[(-18.6,0,0,6.26,6.63,.67),(-14,0,0,7.71,7.43,.66),(-5,.91,0,9.66,7.52,.68),(-2,0,0,8.71,6.83,.8)],14,'Vambrace')
    if i:
        side('shell',1,s*2.21,-10,18.81,13,20,3.16,'Gauntlet')
        side('main',1,s*6.57,-9,19.31,7.8,17.61,3.26)
        side('dark',1,s*10.31,-9.11,13,2.6,13,1.74)
        for k in range(3):
            side('lamp' if k==1 else 'edge',1,s*11.71,-5.67-3.43*k,9,1.1,1.74,.51)
        for k in range(3):
            z=-4-5.41*k
            face('metal',10,s*3.71,z,2.31,10,4.72,1.11,'Gauntlet tooth')
            face('warm',11.37,s*4.42,z,1.1,4.19,2.1,.5)
        hub('steel',(0,0,-22.9),6.82,7,12,Z,'Cuff')
    else:
        arc('metal',(0,s*7.67,-8),8.48,2.16,2.14,16,139,417,1)
        hub('silk',(0,s*7.61,-8),6.33,4.64,14,Y)
        hub('gold',(0,s*9.92,-8),5.23,1.46,12,Y)
        hub('ink',(0,s*10.67,-8),4.26,1.12,12,Y)
        hub('lamp',(0,s*11.29,-8),2.62,.83,10,Y)
        for k in range(3):
            beam('metal' if k==1 else 'sky',(5.12,(-3+k*3),-18),(9.42,(-4+k*4),-3),1.,1.31,6,'Cable')
    ribs((0,0,-21),Z,7.49,['metal','ink','edge'],12)
    glove(i,s,j+2)

def legs(i):
    part(key(i,11))
    sculpt('dark',[(-15,0,0,10,13,.63),(-12,0,0,14,17,.72),(-6,0,0,17,20,.67),(3,0,0,15.57,19,.61)],14,'Hips')
    sculpt('silk',[(-7,0,0,17,19,.61),(-5.4,0,0,18.34,21.49,.59),(1,0,0,18.2,21.12,.61)],14,'Belt')
    face('metal',18.21,0,-3.4,3.71,13.2,8.63,1.41)
    face('ink',20.13,0,-3.28,2.11,9.77,6.23,1.11)
    mark(i,(21.19,0,-3.23),2.82)
    for s in sides:
        side('shell',-.78,20*s,-6.89,16.43,7.3,14.99,1.71)
        for j in range(3):
            band('edge' if j==0 else 'steel',s*23.42,1.46,[(-6,-3.3-j*3.75),(6,-3.3-j*3.75),(6,-5.21-j*3.75),(-6,-5.21-j*3.75)])
    for s in sides:
        j=12 if s<0 else 15
        part(key(i,j))
        sculpt('dark',[(-39,0,0,7.98,6.78,.76),(-31,0,0,9.26,8.38,.74),(-14,0,0,10.3,9.21,.77),(-5,0,0,10.63,9.17,.71),(2,0,0,9,7.46,.73)],14,'Leg')
        sculpt('main',[(-31,0,0,9.18,8.6,.8),(-27,0,0,10.73,9.94,.69),(-12,0,0,12.33,10.14,.68),(-7,0,0,11,9.43,.81)],12,'Thigh shield')
        if not i:
            for k in range(3):
                side('metal'if k<2 else 'light',1,10*s,-12-4*k,14.,2.36,2.69,1.3)
            hub('ink',(0,s*9.83,-25),5.44,2.71,12,Y)
            hub('lamp',(0,11.11*s,-25),3.12,1.31,12,Y)
            for k in sides:beam('steel',(7,5.45*k,-28),(11,5*k,-8),1.27,n=6)
        else:
            side('shell',0,s*9,-16,20,7,23,3)
            for k in range(3):
                side('metal',k*5.4-5,s*12,-16,4.62,2.83,20,1.62)
                box('light',k*5.4-5,s*13,-14,2.27,1.2,11)
                hub('lamp',(k*5.4-5,s*13,-22),1.3,1.6,6,Y)
            face('silk',10.41,0,-19,5.15,12.21,19,3,'Leg plate')
            face('gold',13.17,0,-18,2.41,7.74,11,2.31)
        hub('steel',(0,0,-39),7.31,15.47,12,Y)
        hub('main',(0,8.39*s,-39),4.72,2.67,12,Y)
        part(key(i,j+1))
        sculpt('shell',[(-36,0,0,6.6,5.9,.73),(-25,0,0,7.31,6.51,.74),(-13,-1,0,9,7.61,.67),(1,1,0,7.25,6.82,.7)],14,'Greave')
        side('main',6.31,0,-15.12,7.31,13.7,28.15,3.41)
        face('metal',10.07,0,-13.06,2.47,10.48,23.14,2.39)
        face('ink',11.13,0,-17.18,1.67,5.22,12.29,1.34)
        face('lamp',11.98,0,-17,.92,2.11,8.46,.78)
        lens('edge',(8,0,-1.58),8.56,11.37,10)
        lens('shell',(12.41,0,-1.58),6.13,4.34,9)
        if i:
            for k in range(4):
                side('main' if k%2 else 'metal',1,s*4,-24+k*5,15,11-k*.83,4,1.32)
        else:
            for k in range(4):
                beam('main',(-5,s*5.1,-23+4*k),(7,s*6.7,-15+4*k),1.3,n=6)
            hub('metal',(0,7*s,-6),4.44,2.91,10,Y)
            hub('lamp',(0,8.4*s,-6),2.62,1.98,10,Y)
        ribs((0,0,-32),Z,7.77,['steel','dark','edge'],10)
        part(key(i,j+2))
        side('dark',3.26,0,-4.21,23.67,14.06,11.66,3.34,'Boot')
        side('ink',4.88,0,-9.16,28,15.52,3.88,1.53,'Sole')
        side('main',11.1,0,-4.67,16,15.4,7.5,2.51,'Toe box')
        if not i:
            # The boot is carried by a continuous skate runner with four exposed hubs.
            side('steel',3.8,0,-11.9,36,7,4.5,1.62,'Runner')
            for k in range(4):
                x=-9.15+8.91*k
                hub('ink',(x,0,-15.34),4.31,6.9,12,Y,'Roller')
                hub('metal',(x,0,-15.34),3.23,7.79,10,Y,'Rim')
                hub('lamp',(x,0,-15.34),1.73,8.29,9,Y,'Axle')
            beam('metal',(-14,0,-12),(-9,0,3),1.82,2.61,7,'Heel')
            side('edge',-7.21,0,1.1,7.31,14.06,7.1,2.1,'Ratchet buckle')
        else:
            for k in range(6):
                side('steel',-9+5.26*k,0,-11.17,4.6,17.61,5.,1.31,'Tread')
            face('metal',17.61,0,-6.91,6.39,16.73,6.02,1.21,'Boot guard')
            face('steel',19.46,0,-6.97,3.48,10.86,3.11,.84)
            for k in range(2):
                side('silk',1.51,0,-1.61+4*k,13.72,16.18,3.72,1.1,'Strap')

def tokens(i):
    part(key(i,10))
    if not i:
        # Pocket-sized physical scout disc. Rotate so the rim faces the flight deck.
        for label,m,v,f in models['furnace_disc']:
            solid(label,'lamp' if m=='pulse' else m,[mul(p,.362)for p in v],f)
    else:
        # A miniature field autoloader, not a generic orb.
        side('shell',0,0,0,24,17.,6.,1.7,'Track bed')
        for s in sides:
            side('silk',0,8*s,-1,26.91,5,9,2.32,'Track')
            side('metal',0,8*s,2,24.31,6.32,3.22,1.12,'Fender')
            for j in (-1,0,1):
                hub('main',(j*8,10*s,-1.33),3.78,3,8,Y)
                hub('lamp',(j*8,11.62*s,-1.33),2.06,1.61,8,Y)
        hub('ink',(0,0,4),7.,4.16,10,Z)
        side('main',-2,0,7.43,13,12.2,7,1.32,'Turret')
        for s in sides:
            side('edge',.4,s*5,9,10.81,4.3,7.39,1.31,'Trunnion')
            hub('lamp',(2,7*s,8),2.17,1.26,7,Y)
        beam('shell',(1,0,9),(11,0,14),2.63,2.31,9,'Fuselage')
        beam('metal',(9,0,13),(13,0,15),3.13,3.46,10,'Bore')
        beam('lamp',(12.11,0,14.55),(13.81,0,15.41),2.31,n=9)
    part(roster[i].lower())
    box('dark',-6.68,-3.67,3.15,1.61,5.61,3.19,'Key')
    face('metal',-7.43,-4.56,3.15,.42,5.17,4.9,1.14,'Buckle')
    face('ink',-7.73,-4.56,3.15,.38,4.74,4.36,1.01,'Plate')
    mark(i,(-8.12,-4.56,3.15),1.91)
def build():
    models.clear()
    gear()
    for i in (0,1):
        chest(i);(juno_head,cairn_head)[i]()
        for s in sides:
            sleeve(i,s);pack(i,s)
        legs(i)
        tokens(i)
if __name__=='__main__':
    build()
    write()
