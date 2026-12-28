"""Maelstrom foundry. Meters expressed as centimeters. +X outward, +Y right, +Z up."""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians,hypot
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
names=('k','h')
titles=('Kraken | Bathysphere','Hydra | Bronze Choir')
theme=(
    '071827 173343 137776 28b9a3 905233 e0a25b e2f5e6 fff0ff ff355c',
    '0b1625 28313c 117566 55cb94 9c412c eda339 feecab fff0ff ff355c')
glows=('4feaf6','5cffa1')
active=('fbc738','ffb03a')
tags=('ink','deep','paint','edge','clay','metal','glint','lit','key')
def colors(i,preview=False):
    c=dict(zip(tags,theme[i].split()))
    if preview:c['lit']=glows[i];c['key']=active[i]
    return c
def themeof(name):return names.index(name.split('_')[1])
def filename(i,asset,low=False):return 'mael_'+names[i]+'_'+asset+('_lo' if low else '')
def stage(i,asset):part(filename(i,asset))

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



# All limb joints use a +X length of 30. Mesh stretch is confined to the link itself.
O=(0,0,0)
def socket(p,r,n=10,label='Spherical bearing',m='deep'):
    oculus(m,p,[(-.88*r,.35*r),(-.48*r,.88*r),(0,r),(.48*r,.88*r),(.88*r,.35*r)],n,label)
def stud(p,r=1.5,axis=X,m='glint'):
    hub(m,p,r,r*1.61,6,axis,'Bolt')
def flange(x,y,z,r,n=6,m='metal'):
    for j in range(n):
        a=tau*j/n
        stud((x,y+r*cos(a),z+r*sin(a)),r*.11,m=m)
def slash(m,x,y,z,d,w,h,skew):
    plate(m,x,d,[(y-w/2,z-h/2),(y-w/2+skew,z+h/2),(y+w/2+skew,z+h/2),(y+w/2,z-h/2)],'Hash')
def blade(m,cells,y,w,label='Blade'):
    # XZ saber with an elliptical chamfer on both faces.
    loft(label,m,[[(x-a,y-b,z),(x+a,y-b,z),(x+1.4*a,y,z),(x+a,y+b,z),(x-a,y+b,z),(x-1.4*a,y,z)]for x,z,a,b in cells])
def limb(i):
    stage(i,'leg')
    socket(O,11.3,10)
    hub('ink',(0,0,0),9,25,9,Y)
    for s in sides:
        stud((0,s*12.61,0),5.31,Y,'metal')
        beam('metal',(5,6*s,3),(28,5*s,6),2,2.5,6,'Piston')
    spine('paint',[(2,9,-7,7,3,2),(11,12,-11,9,3,3),(26,8,-6,5,2,1),(30,6,-4,3,1,1)],'Armor knuckle')
    side('ink',14,0,1,14,25,9,2,'Cavity')
    for j in range(3):box('edge' if i==0 else 'metal',10+j*4,0,.24,2,26.41,6,'Louver')
    stage(i,'shin')
    socket(O,10.61,10)
    hub('ink',O,8.6,23,10,Y,'Pin')
    for s in sides:
        hub('metal',(0,s*12,0),6.51,3.2,9,Y)
        hub('edge',(0,s*14,0),3.81,2.1,7,Y)
    spine('metal' if i else 'paint',[(2,9,-6,7,2,3),(8,11,-9,9,3,3),(23,8,-5,7,2,2),(29,6,-5,4,1,1)],'Greave')
    box('ink',16,0,0,14,20,6,'Vent')
    for j in (12,16,20):box('glint',j,0,0,2,21,3,'Gill')
    beam('deep',(22,0,0),(30,0,0),7,6,9)
    stage(i,'foot')
    socket(O,8,10)
    crown('ink',3,0,-8,31,21,6,4,'Pad')
    crown('paint'if not i else'deep',5,0,-4,29,24,6,4,'Sole')
    for s in sides:
        hub('metal',(0,9*s,0),6.92,5,8,Y,'Ankle')
        stud((0,12*s,0),3.75,Y,'ink')
    for k in (-1,0,1):
        y=8*k;tip=(24 if i else 20)-abs(k)*3
        spine('glint' if i else'metal',[(6,3.7,-8,1,1,1),(14,4,-9,-2,1,1),(tip,2.5,-10.6,-7,.6,.6)],'Claw',y)
    if not i:
        for s in sides:box('edge',-7,10.7*s,-6,6,4,5)
def collar(i):
    stage(i,'turbine'if not i else'heart')
    hub('ink',(-5,0,0),17,15,16)
    rim('metal',O,18,3,6,18)
    rim('edge',(1.7,0,0),13.72,1.68,6,18)
    hub('deep',(1,0,0),13.13,6,14)
    for j in range(8):
        a=tau*j/8
        radial('glint',3.87,16.39,a,0,3.72,3.53,4,'Tick')
        radial('ink',4,11.4,a,0,2.37,3.81,5,'Impeller')
    lens('key',(5,0,0),9.19,11,15)
    hub('ink',(9,0,0),4.56,4.65,9)
    hub('glint',(11,0,0),2.58,2.73,8)
def kraken():
    i=0
    limb(0);collar(0)
    stage(0,'hull')
    column('ink',[(-44,19),(-34,34),(-6,37,-5,0,1.05),(20,38,-12,0,1.11),(41,27,-13,0,1.16),(49,17,-9,0,1.17)],20,pi/20,'Pressure hull')
    column('paint',[(-37,27),(-22,39),(-9,42,-4,0,1.05),(-5,40,-8,0,1.09)],19,0,'Bell skirt')
    iris('metal',-14,43,6,5,19)
    iris('edge',-27,39,9,7,19)
    axle('deep',-36,29,19)
    for j in range(10):
        a=tau*j/10;sector(a)
        face('deep',38,0,-8,13,19,26,5,'Radial gill')
        face('ink',44,0,-9,4,13,17,2,'Slit')
        for k in (-1,0,1):
            box('metal' if k else 'edge',46,0,-9+4*k,2,11,2,'Baffle')
        stud((43,0,1),2.24)
        beam('metal',(31,0,-32),(41,0,-16),3,1.31,6,'Apron')
    sector()
    for s in sides:
        # Horizontal gill vanes and pressurized hose roots.
        hub('paint',(-6,s*32,16),23,21,14,Y,'Shoulder')
        hub('metal',(-6,s*41,16),19,8,14,Y)
        rim('deep',(-6,s*45,16),16,4,5,14,1)
        beam('edge',(2,s*24,-6),(15,s*27,35),8,12,8,'Cheek')
        pipe('metal',[(23,s*15,-26),(31,s*21,-19),(33,s*23,2),(27,s*25,13)],3.7,7,'Return')
        for j in range(4):
            beam('glint',(25-j,s*25,1+j*6),(32-j,s*19,8+j*6),2,1.3,5,'Scale')
        for k in sides:
            hub('ink',(s*16,k*21,-27),12,16,12,Y,'Hip')
    hub('deep',(25,0,23),22.74,16,16)
    rim('paint',(31,0,23),23.41,4.31,9,18)
    flange(36,0,23,21.65,8)
    # Submerged intake wheel, visible under the upper housings.
    hub('ink',(-35,0,13),28,21,18)
    hub('clay',(-45,0,13),23,7,16)
    rim('metal',(-48,0,13),21,3,7,17)
    for j in range(5):face('deep',-49,0,1+j*6,7,28-abs(2-j)*3,4,1)
    stage(0,'mantle')
    column('deep',[(-9,22,-8,0,1.27),(10,31,-10,0,1.25),(30,35,-13,0,1.21),(56,36,-13,0,1),(76,16,-21,0,1.4),(89,4,-23,0,1.1)],20,0,'Nautilus')
    # Ribbed swept shell with a high submarine sail.
    for k in range(9):
        a=pi/2+pi*k/8;c=cos(a);s=sin(a)
        def ridge(x,z,r,b,w):return [(x+r*c-u*s,r*s+u*c,z+h)for u,h in [(-w,-b),(w,-b),(w,b),(-w,b)]]
        # Flattened bands running over the pressure dome.
        pipe('paint',[(-4+c*33,s*34,6),(-7+c*42,s*43,28),(-13+c*35,s*36,56),(-21+c*14,s*17,78)],6.7,7,'Rib')
        pipe('edge',[(-4+c*35,s*36,6),(-7+c*46,s*47,28),(-13+c*39,s*39,56),(-21+c*17,s*20,77)],2.4,6,'Crest')
        if k%2==0:beam('glint',(-13+c*36,s*37,58),(-31+c*36,s*43,76),4.21,.7,6,'Barb')
    blade('metal',[(-13,52,17,7),(-21,78,11,5),(-38,98,2,.83)],0,3,'Sail')
    for s in sides:
        blade('paint',[(-10,27,19,7),(-23,45,23,14),(-36,62,16,8),(-52,74,1,1)],s*35,0,'Fan')
        beam('metal',(1,39*s,38),(-48,38*s,72),5.2,1,7,'Cuff')
        beam('lit',(-5,43*s,41),(-34,42*s,63),2.21,1,6,'Line')
        for j in range(4):
            hub('deep',(12-j*2,32*s,23+j*6),6.51,13,9)
            hub('metal',(19-j*2,32*s,23+j*6),4.67,3.21,8)
        hub('metal',(2,s*23,48),10,19,9)
        hub('lit',(11,s*23,48),6,6,9)
    # Laminated nacre on the forehead. Two relief rails outline the jewel.
    blade('paint',[(14,26,11,15),(14,45,7,21),(5,57,6,16),(-6,72,5,7),(-20,84,2,1)],0,0,'Forehead')
    plate('metal',19,11,[(0,29),(12,47),(0,63),(-12,47)],'Keel')
    plate('lit',25,6,[(0,34),(7,47),(0,57),(-7,47)],'Tideglass')
    for s in sides:
        pipe('edge',[(14,25*s,20),(19,20*s,41),(13,13*s,57),(0,6*s,73),(-19,0,84)],3,6,'Spline')
        pipe('metal',[(6,32*s,24),(7,24*s,47),(-7,14*s,66),(-23,8*s,74)],2.7,7,'Spline')
        for j in range(4):
            x=11+2*j
            plate('paint',x,10,[(s*(17+j),19+6*j),(s*(31+j),22+6*j),(s*(35+j),28+6*j),(s*(22+j),24+6*j)],'Gill')
            hub('lit',(16.62+2*j,s*(28+j),24+6*j),2.46,4.3,8)
    stage(0,'pilot')
    oculus('ink',O,[(-23,16),(-9,26),(6,25),(13,21)],18,'Pilot')
    rim('paint',(7,0,0),27,6,14,24)
    rim('metal',(13,0,0),23,4.5,8,24)
    rim('deep',(16,0,0),20,4.5,7,24)
    lens('key',(16,0,0),16,14,24,'Eye')
    hub('ink',(21,0,0),7,6,11)
    face('glint',24,0,0,2,4,10,1.8,'Slit')
    for j in range(10):
        a=tau*j/10
        radial('edge',14,24,a,0,6.73,5,7,'Lock')
        hub('ink',(17,24*cos(a),24*sin(a)),2.3,3,7)
        stud((18.5,24*cos(a),24*sin(a)),1.2)
    # Articulated tentacles taper via the kinematic radius, not a second mesh.
    for s in sides:
        plate('metal',13,9,[(18*s,15),(26*s,9),(30*s,24),(16*s,22)],'Brow')
        beam('glint',(14,s*24,11),(18,s*37,36),4.1,.8,7,'Horn')
    stage(0,'hose')
    socket(O,10,8)
    oculus('ink',O,[(1,8),(13,8.6),(29,7.7)],9)
    oculus('paint',O,[(6,10),(10,11),(24,9.1)],9,'Scale')
    hub('metal',(17,0,0),10.31,3.5,9)
    hub('deep',(25,0,0),8.61,4.21,9)
    for s in sides:
        hub('clay',(11,s*9,0),5.91,5,8,Y,'Sucker')
        hub('glint',(11,s*11.7,0),3.8,2.7,7,Y)
        hub('ink',(11,s*13,0),1.89,1.8,6,Y)
    box('edge',14,0,10,11,5,2.81,'Strip')
    for j in (8,21):
        hub('deep',(j,0,-9),4.7,4,8,Z,'Collector')
        hub('lit',(j,0,-11),3.1,2.2,8,Z,'Photophore')
    stage(0,'streamer')
    socket(O,8.7,7)
    beam('paint',O,(30,0,0),9,6,7,'Tail')
    hub('edge',(17,0,0),8.1,6,7)
    beam('metal',(21,0,3),(30,0,10),4,1,5)
    hub('ink',(9,0,0),9.21,7,9)
    for s in sides:
        hub('glint',(10,s*8,0),5.2,5,8,Y)
        hub('lit',(10,s*11,0),3.8,3,8,Y)
    beam('glint',(14,0,-7),(26,0,-17),4.2,.9,6,'Barbel')
    stage(0,'siphon')
    oculus('deep',O,[(-13,9),(-8,16),(3,20),(8,17)],14,'Siphon')
    rim('metal',(7,0,0),21,4,8,20)
    rim('ink',(11,0,0),18,4,8,20)
    lens('key',(11,0,0),15,13,18)
    hub('deep',(16,0,0),5,5,9)
    for j in range(6):
        a=tau*j/6
        radial('paint',0,17.68,a,0,17,9,15)
        radial('edge',9,20.15,a,0,8,6,8)
        hub('glint',(13.55,20.15*cos(a),20.15*sin(a)),2.62,3.5,7)
        beam('glint',(12,16*cos(a),16*sin(a)),(20,12*cos(a),12*sin(a)),2.38,.55,5,'Tooth')
    stage(0,'fang')
    socket(O,7,8)
    blade('glint',[(0,0,5,5.21),(15,-11,6.4,5),(17,-20,4,3),(12,-38,1,1)],0,1,'Mandible')
    hub('paint',(13,0,-12),7.3,11,8,Y)
    stage(0,'fin')
    socket(O,8,8)
    band('paint',0,11,[(-4,-11),(19,0),(39,39),(12,24)],'Fin')
    band('edge',0,15,[(8,-2),(26,19),(34,43),(16,19)],'Blade')
    beam('glint',(7,0,4),(39,0,40),3,1,6)


def hydra():
    limb(1);collar(1)
    stage(1,'hull')
    column('ink',[(-34,22),(-26,33),(-7,37),(7,39,-6,0,1.1),(27,27,-8,0,1.2),(38,21,-10,0,1.08)],15,pi/15,'Breastplate')
    column('paint',[(-23,32),(-14,38),(3,39,-3,0,1.06),(20,33,-9,0,1.19),(26,31,-10,0,1.09)],16,0,'Girdle')
    iris('metal',-18,38,9,8)
    iris('clay',-6,42,12,8)
    for j in range(12):
        sector(tau*j/12)
        plate('metal',37,11,[(-9,-13),(0,-30),(9,-13),(6,2),(-8,-3)],'Scute')
        face('ink',42,0,-12,5,8,9,3)
        stud((45,0,-12),2)
    sector()
    hub('ink',(23,0,24),22,16,17)
    for s in sides:
        hub('deep',(-7,s*34,12),18.6,22,13,Y)
        hub('metal',(-7,s*43,12),16,11,12,Y)
        hub('ink',(-7,s*49,12),11,6,10,Y)
        hub('glint',(-7,s*51,12),7,5,9,Y)
        for k in range(3):
            z=k*9; y=s*(22+2*k)
            beam('metal',(31,y,z),(23,y+10*s,z+10),5.4,4,6,'Scale')
            beam('edge',(31,y,z),(26,y-11*s,z+11),3.44,3.8,7)
        hub('deep',(-4,s*23,-9),14,25,11,Y)
        beam('metal',(-22,s*23,8),(-23,s*33,41),16,7,7)
        pipe('edge',[(-20,s*29,-15),(-39,s*11,-4),(-42,s*22,15),(-31,s*23,22)],4,6,'Manifold')
        for j in range(5):
            x=-27+9*j
            stud((x,s*34,-13),2.32,Y)
        plate('clay',22,17.22,[(11*s,25),(26*s,11),(47*s,14),(51*s,25),(26*s,33)],'Collar')
        for k in range(3):
            blade('paint',[(17,9,9,7),(13,18,12,6),(24,30+3*k,1,1)],(29+9*k)*s,5,'Horn')
    rim('clay',(-36,0,4),20,8,14.78,16)
    for y in (-14,0,14):beam('glint',(-33,y,5),(-62,y,30),6,1.32,7)
    # Flexible scales. Skulls follow the last spine tip, lower jaws hinge independently.
    for s in sides:
        # Graduated forged shoulder lames, split heat channels, breather pipes.
        for j in range(3):
            y=s*(19+12*j)
            plate('metal',31,7,[(y,23),(y+s*3,3+j*2),(y+s*12,11+j*2),(y+s*9,25+j*2)],'Pauldron')
            box('deep',34,y+s*6,18+j*2,4,6,8,'Slash')
            hub('glint',(36,y+s*6,19+j*2),1.97,3.71,7)
        pipe('clay',[(6,s*30,-21),(28,s*27,-20),(33,s*27,-8),(31,s*24,7)],4.2,8,'Braided cord')
        shield=[(32*s,-15),(43*s,-28),(55*s,-12),(51*s,7),(38*s,6)]
        plate('paint',12,19,shield,'Overhang')
        beam('metal',(20,s*33,-13),(20,s*42,-24),3.11,1.31,6)
        beam('metal',(20,s*52,-10),(20,s*42,-24),3.11,1.31,6)
        for j in range(3):slash('edge',22,s*(37+j*6),-5,4,3,11,-s*3)
    hub('ink',(-39,0,4),15,13,12)
    hub('edge',(-46,0,4),11,7,12)
    hub('clay',(-48,0,4),7,6,12)
    stage(1,'neck')
    socket(O,11.2,9)
    hub('ink',(16,0,0),9.4,28,10)
    oculus('paint',O,[(2.6,9),(9,13),(24,10)],10,'Vertebra')
    hub('metal',(12,0,0),12.8,4.75,10)
    for s in sides:
        beam('edge',(6,s*8,-5),(24,s*7,-7),3,2,6,'Tendon')
        stud((6,s*12,0),3.4,Y,'clay')
    blade('metal',[(12,8,8,6),(6,15,6,4),(-2,21,1,.81)],0,0,'Crest')
    box('glint',16,0,-11,11,9,4)
    for s in sides:
        hub('clay',(11,s*12,0),4.73,4.9,8,Y)
        hub('glint',(11,s*14.21,0),2.32,2.8,6,Y)
    beam('deep',(13,0,11),(26,0,13),4,2,6)
    stage(1,'skull')
    spine('deep',[(-21,9,-6,9,4,3),(-9,20,-13,18,6,4),(7,18,-11,15,5,4),(16,14,-8,9,3,3)],'Skull')
    hub('ink',(14,0,0),13.4,13.2,13)
    rim('metal',(18,0,0),14,3,7,17)
    lens('key',(20,0,0),11.67,12.53,16,'Eye')
    hub('ink',(24,0,0),4.42,6,8)
    box('glint',27,0,0,2,2,6.3)
    for s in sides:
        y=14*s
        # Flared cobra hood, paired cheek screens and forward fangs.
        blade('metal',[(-11,-7,8,5),(-6,5,17,9),(-12,18,11,6),(-29,28,1,1)],y,0,'Crown')
        blade('paint',[(-9,-3,7,6),(-7,2,13,7),(-10,12,12,6),(-21,26,1,1)],20*s,0,'Hood')
        hub('deep',(-3,s*23,4),8.45,11.31,10,Y)
        hub('glint',(-3,s*29,4),5.34,4.61,10,Y)
        hub('ink',(-3,s*31,4),3.76,2.53,9,Y)
        band('metal',y,9,[(2,1),(2,13),(18,17),(22,7)],'Brow')
        beam('glint',(14,s*15,7),(21,s*17,-9),4.3,1.24,7,'Fang')
        beam('edge',(-15,s*13,15),(12,10*s,14),4.2,2,7,'Strip')
        for k in range(3):
            x=-18+8*k
            beam('clay',(x,s*16,-5),(x+4,s*18,7),3.11,4,6,'Frill')
        hub('metal',(3,s*15,-6),6.4,12,11,Y)
        hub('clay',(3,s*20,-6),4.2,5,9,Y)
    blade('glint',[(-1,9,10,5),(-4,19,11,5),(-13,34,1,1)],0,0,'Crown')
    blade('metal',[(9,8,4,7),(9,14,5,7),(14,19,.67,1)],0,0,'Caruncle')
    for s in sides:
        # Two smaller forward lamps define the face even when the counter iris dims.
        plate('paint',17.2,6,[(s*10,5),(s*24,9),(s*19,19),(s*6,12)],'Temple')
        plate('ink',20.5,5,[(s*7,9),(s*20,10),(s*22,15),(s*13,15)],'Orbit')
        plate('lit',23.3,3,[(s*10,10),(s*19,11),(s*20,14),(s*13,12)],'Gaze')
        beam('glint',(4,s*13,13),(-12,s*26,38),5,1,7,'Diadem')
        pipe('edge',[(0,s*20,-1),(13,s*21,3),(13,s*14,9)],2.7,7,'Hood strip')
        for k in range(4):
            y=s*(7+k*4)
            stud((10,y,15-k*2),1.6)
        # Directional fangs project below the counter socket.
        beam('glint',(17,s*13,3),(22,s*14,-17),3.3,.63,6,'Venom tooth')
    rim('ink',(21,0,0),13.81,2.61,4,15)
    hub('deep',(23,0,0),4,6.41,9)
    stage(1,'jaw')
    spine('paint',[(-4,11,-6,3,2,2),(4,16,-12,3,2,3),(22,13,-11,-5,2,2),(28,7,-8,-4,1,1)],'Jaw')
    side('ink',12,0,-5,17,23,7,3)
    for s in sides:
        for j in range(3):
            beam('glint',(10+j*6,s*10,-8),(10+j*6,s*10,1+j),2.5,.75,5,'Tooth')
        beam('metal',(4,14*s,-6),(25,9*s,-8),4,2,6)
    box('lit',24,0,-9,7.6,11,3)
    stage(1,'tail')
    socket(O,10,7)
    beam('paint',O,(30,0,0),12,7,8)
    hub('clay',(9,0,0),11.6,6,9)
    blade('metal',[(15,8,6,6),(20,13,6,5),(30,23,1,.71)],0,0,'Fin')
    stage(1,'arm')
    socket(O,11)
    spine('paint',[(2,10,-8,6,4,2),(13,11,-11,9,4,3),(30,8,-7,7,2,2)],'Arm')
    hub('metal',(14,0,0),12,6,10)
    stage(1,'talon')
    socket(O,10)
    side('metal',10,0,1,21,22,18,5,'Palm')
    hub('ink',(11,0,0),9,26.8,11,Y)
    for s in sides:stud((11,13*s,0),5.36,Y,'edge')
    for k in (-1,0,1):
        y=9*k
        blade('glint',[(12,3,5,4),(24,0,6,4),(29,-7,3,3),(23,-20,1,1)],y,0,'Talon')
        hub('clay',(23,y,0),6,8.46,7,Y,'Joint')
        hub('ink',(23,y,0),4.36,9.17,7,Y,'Joint')
    for s in sides:
        hub('glint',(24,s*14,0),2.75,3.4,7,Y)
        beam('paint',(1,s*8,9),(15,s*8,8),3.3,5.23,7,'Knuckle')
def build():
    models.clear();kraken();hydra()
if __name__=='__main__':build();write()

