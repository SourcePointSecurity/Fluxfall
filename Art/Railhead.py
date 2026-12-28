"""Railhead studio. Meters expressed as centimeters. +X outward, +Y right, +Z up."""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians,hypot
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
names=('leaf','oxide','codex','dusk')
titles=('Bloom Ferry','Garnet Forge','Sapphire Scriptorium','Night Lens')
theme=(
    '0d232c 125359 27896f 92d996 976442 e8a85c e2f5dc fff0ff ff355c',
    '21192a 403340 b44836 f88656 20747b 50d6ce eee1bd fff0ff ff355c',
    '131e39 203752 254f91 49a3ca 914c38 e79454 ecdac3 fff0ff ff355c',
    '140d2b 342142 71346f d16799 9d582f eeb14c f6e1bd fff0ff ff355c')
glows=('bcff83','62faff','ffcd70','ff9bdc')
active=('57fcdb','ffaf53','84e8ff','ffe07b')
tags=('ink','deep','paint','edge','clay','metal','glint','lit','key')
def colors(i,preview=False):
    c=dict(zip(tags,theme[i].split()))
    if preview:c['lit']=glows[i];c['key']=active[i]
    return c
def themeof(name):return names.index(name.split('_')[1])
def filename(i,asset,low=False):return 'rail_'+names[i]+'_'+asset+('_lo' if low else '')
def stage(i,asset):
    part(filename(i,asset,low),(0,0,310 if asset=='rotor' else 0))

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


# Stock is double-ended. Operators watch either direction as the train reverses.
O=(0,0,0)
def flank(mat,x,y,z,r,l,n=12,label='Axle'):
    hub(mat,(x,y,z),r,l,n,Y,label)
def disc(mat,x,y,z,r,h,n=12,label='Drum'):
    hub(mat,(x,y,z),r,h,n,Z,label)
def crossbar(m,a,b,r=4,n=6,label='Stay'):
    beam(m,a,b,r,n=n,label=label)
def hashmarks(x,y,z,count,length,height=17,d=5,m='glint',signal=False):
    for j in range(count):
        u=x+length*(j-count*.5)/count
        w=length/count*.56
        band('key' if signal and j==0 else m,y,d,[(u,z),(u+w,z),(u+w+height*.61,z+height),(u+height*.61,z+height)],'Safety slash')
def seal(m,x,y,z,r,d=6,s=1):
    # North arrow, readable from both ends of a vehicle.
    for k in sides:
        plate(m,x,d,[(y,z+s*r),(y+k*r,z+s*.04*r),(y+k*r,z-s*.65*r),(y,z+s*.22*r)],'Route arrow')
def rivets(x,y,z,count,pitch,r=6):
    for j in range(count):flank('glint',x+pitch*j,y,z,r,5,6,'Hot rivet')
def access(x,y,z,w,h,m='edge'):
    s=1 if y>0 else -1
    side('ink',x,y,z,w,11,h,9,'Hatch groove')
    side(m,x,y+s*4,z,w-8,9,h-9,7,'Access cover')
    box('deep',x,y+s*9.1,z+4,24,4,8,'Recess')
    for k in sides:box('metal',x+k*(w*.5-7),y+s*8,z,9,5.6,15,'Hinge')
def trucks(i):
    # Continuous center keel, split armatures with insulated shoes and bus.
    spine('ink',[(-592,67,46,86,12,9),(-430,137,29,122,18,21),(430,137,29,122,18,21),(592,67,46,86,12,9)],'Keel')
    for k in sides:
        x=349*k
        side('deep',x,0,36,251,235,60,18,'Bogie')
        if low:
            box('metal',x,0,10,214,167,20,'Shoe')
            for s in sides:box('deep',x,s*139,48,233,59,54,'Motor')
            continue
        side('metal',x,0,10,217,175,20,6,'Induction shoe')
        for s in sides:
            y=s*132
            side('ink',x,y,52,227,61,69,22,'Traction motor')
            side('paint',x,s*163,51,194,14,44,14,'Axle cover')
            for g in sides:
                flank('deep',x+g*81,s*173,51,29,12,10)
                flank('metal',x+g*81,s*179,51,19,7,8)
                flank('key',x+g*81,s*183,51,11,6,7,'Running lamp')
            box('lit',x,s*171,51,75,5,10,'Power feed')
            for j in range(4):box('ink',x+32*j-48,s*166,67,16,12,10,'Tooth')
        for z in (42,67):
            pipe('clay',[(k*268,143,z),(k*190,156,z),(k*162,156,z-14),(k*99,148,z-14),(k*87,122,z)],7,6,'Compression feed')
    for s in sides:
        side('paint',0,s*133,62,331,48,62,13,'Equipment well')
        box('lit',0,s*158,44,272,6,8,'Rail clearance')
        if not low:
            for j in range(9):box('ink',28*j-112,s*158,72,17,7,25,'Heat exchange')
            for k in sides:side('metal',k*155,s*156,65,17,13,53,3,'Heat sink')
def deck(i):
    # Apron, recessed return panels and independent corner lamps.
    a=(176,196,161,180)[i]
    spine('deep',[(-640,a*.65,91,126,13,8),(-508,a,74,142,17,19),(508,a,74,142,17,19),(640,a*.65,91,126,13,8)],'Suspension deck')
    for s in sides:
        side('metal',0,s*a,103,967,13,19,6,'Seam')
        if low:continue
        for k in sides:
            side('ink',s*389,k*(a-3),102,203,25,31,8,'Recess')
            side('key',s*402,k*(a+10),102,112,3,12,4,'Inductor')
            hashmarks(s*320,k*(a+10),94,3,42,12,5,'glint')
        sector(0 if s==1 else pi)
        face('ink',620,0,96,55,140,54,18,'Towhead')
        face('clay',642,0,96,19,88,36,11,'Release')
        face('metal',649,0,98,11,59,22,6,'Lock')
        for k in sides:
            box('ink',646,24*k,96,16,12,31,'Clevis')
            beam('metal',(540,135*k,77),(609,111*k,94),12,9,6,'Spring')
        sector()
def fairing(i):
    # A flared transom with raised window mouldings. Heights vary by service.
    r=(161,174,145,156)[i]
    top=(300,291,305,257)[i]
    for s in sides:
        sector(0 if s==1 else pi)
        spine('paint',[(299,r,117,top-8,12,25),(481,r+4,114,top,21,31),(589,r-17,107,top-37,16,26),(641,r-45,123,191,22,15)],'Pilothouse')
        spine('ink',[(317,r+2,184,top-24,13,16),(488,r+5,184,top-23,11,13),(592,r-14,172,top-47,8,10),(634,r-45,172,211,12,16)],'Glass canopy')
        face('glint',639,0,153,19,2*r-84,59,16,'Fender')
        if low:
            for k in sides:
                box('key',648,k*66,158,10,68,18,'Headlight')
            sector();continue
        face('ink',647,0,159,11,2*r-106,36,11,'Fender recess')
        for k in sides:
            face('key',651,k*65,159,7,62,18,7,'Headlight')
            face('metal',648,k*(r-51),139,10,14,37,4,'Buffer')
            band('deep',k*(r+4),10,[(337,204),(337,top-34),(473,top-34),(485,210)],'Side glass')
            for j in range(2):
                band('metal',k*(r+7),9,[(346+92*j,187),(360+92*j,188),(376+92*j,top-17),(362+92*j,top-17)],'Pillar')
            box('lit',408,k*(r+11),196,72,5,9,'Aisle')
            box('edge',386,k*(r+4),150,161,11,22,'Sash')
            rivets(346,k*(r+11),150,4,27,4.7)
            pipe('metal',[(614,k*(r-38),183),(596,k*(r-13),221),(480,k*(r+9),top-17),(319,k*(r+4),top-18)],6,6,'Rain channel')
            flank('clay',514,k*(r-2),152,26,18,12,'Route plaque')
            flank('metal',514,k*(r+7),152,18,7,10)
            flank('ink',514,k*(r+10),152,10,7,7)
            for j in range(i+1):
                box('glint',514+(j-i*.5)*5,k*(r+14),153,2.84,4,12,'Line index')
        seal('metal',652,0,156,23,5)
        pipe('glint',[(632,0,175),(631,0,208),(584,0,top-41),(472,0,top-6)],7,7,'Windscreen spline')
        side('glint',389,0,top-3,161,2*r-44,18,8,'Cab roof')
        side('deep',387,0,top+6,116,131,17,6,'Louver')
        for j in range(5):box('metal',351+18*j,0,top+15,9,104,7,'Defogger')
        sector()
def bearing(i):
    disc('ink',0,0,291,122,28,lod(24,9),'Slew base')
    disc('metal',0,0,304,96,12,lod(20,8),'Outer race')
    if low:
        # Fixed distant geometry represents the visual envelope of the moving pod.
        disc('deep',0,0,343,66,70,8)
        disc('key',0,0,372,70,31,8)
        count=(6,3,5,4)[i]
        if i==0:disc('lit',0,0,405,33,87,6)
        for j in range(count):
            sector(tau*j/count)
            if i==0:beam('edge',(47,0,366),(177,0,432),38,22,5,'Bloom')
            if i==1:
                side('edge',109,0,372,134,63,45,0,'Rotor proxy')
                flank('metal',146,0,406,39,99,6)
            if i==2:
                box('metal',88,0,355,117,49,22)
                disc('glint',138,0,400,43,109,6)
            if i==3:
                beam('metal',(22,0,361),(123,0,432),22,31,6)
                hub('paint',(131,0,410),46,112,7)
                hub('key',(183,0,412),37,24,6)
        sector()
    else:
        for j in range(10):
            sector(j*tau/10)
            disc('glint',108,0,305,6,5,6,'Ring bolt')
        sector()
def salon(i):
    # Passenger and cargo cells, distinct from the cab glass.
    if i==0:
        spine('glint',[(-369,161,99,275,26,42),(-248,177,121,287,16,29),(248,177,121,287,16,29),(369,161,99,275,26,42)],'Pearl hull')
        for s in sides:
            side('deep',0,s*178,223,531,23,83,24,'Canopy')
            side('paint',0,s*176,149,554,27,43,14,'Waterline')
            for k in sides:
                x=149*k
                side('ink',x,s*184,229,128,19,78,16,'Observatory')
                if low:continue
                side('paint',x,s*193,225,104,8,56,12,'Curved pane')
                band('edge',s*198,3,[(x-48,220),(x-41,247),(x+5,247),(x-21,220)],'Reflection')
                for j in (-1,1):
                    beam('metal',(x+j*57,s*196,189),(x+j*61,s*186,267),5,7,6,'Suspender')
                pipe('metal',[(89*k,s*186,202),(106*k,s*199,177),(180*k,s*198,159),(243*k,s*177,157)],6,6,'Planter lip')
                side('clay',x,s*190,171,99,29,28,12,'Ceramic planter')
                for j in range(5):
                    a=15*(j-2)
                    beam('edge',(x+a,s*200,180),(x+1.5*a,s*203,212-abs(a)*.61),6,1,5,'Sage leaf')
            side('metal',0,s*184,196,123,22,158,19,'Door arch')
            side('ink',0,s*193,195,99,12,132,16,'Door well')
            if low:continue
            for k in sides:
                side('paint',24*k,s*198,193,43,11,114,11,'Sliding door')
                side('lit',24*k,s*202,219,25,6,44,8,'Porthole')
                side('glint',24*k,s*203,160,21,6,7,3,'Step')
                beam('glint',(265*k,173*s,125),(301*k,158*s,239),11,14,6)
            for j in range(4):box('metal',0,s*200,134+7*j,84,8,3,'Stair')
        for k in sides:
            wing=[((212,65*k,248),(376,118*k,254)),((297,71*k,314),(393,109*k,283)),((439,89*k,355),(448,96*k,350))]
            for a in sides:
                sector(pi if a<0 else 0)
                strap('edge',wing,(0,6*k,1))
                if not low:beam('metal',(236,74*k,262),(436,88*k,351),6,1,7,'Leaf vein')
            sector()
    if i==1:
        spine('paint',[(-335,172,107,243,21,19),(-199,187,99,282,14,37),(199,187,99,282,14,37),(335,172,107,243,21,19)],'Furnace')
        side('ink',0,0,265,439,289,48,12,'Load deck')
        for s in sides:
            side('ink',0,s*176,201,524,45,89,18,'Coolant channel')
            side('metal',0,s*190,195,563,20,18,6,'Coolant')
            for j in range(3):
                x=(j-1)*174
                side('paint',x,s*186,193,134,33,146,15,'Scrap hatch')
                if low:continue
                access(x,s*196,197,113,105,'clay')
                hashmarks(x,s*205,129,6,106,12,6,'glint')
                side('lit',x,s*204,237,72,7,11,3,'Pressure')
                for a in sides:
                    box('edge',x+a*52,s*202,253,14,11,38,'Hinge')
            for k in sides:
                x=294*k
                flank('ink',x,s*76,297,74,146,lod(16,7),'Capstan')
                flank('edge',x,s*150,297,69,21,lod(16,6),'Drum side')
                if low:continue
                flank('deep',x,s*164,297,53,18,14)
                flank('metal',x,s*173,297,39,9,12)
                flank('ink',x,s*180,297,22,9,10)
                for j in range(6):
                    a=j*tau/6
                    flank('glint',x+46*cos(a),s*175,297+46*sin(a),5,8,5)
                for j in range(3):flank('clay',x,s*(29+41*j),297,79,21,8,'Cable')
                pipe('metal',[(x+51*k,s*171,175),(x+64*k,s*171,272),(x+40*k,s*186,304),(x,s*188,304)],8,6,'Yoke')
            for x in (-95,95):
                box('metal',x,s*127,282,31,61,32,'Vent')
    if i==2:
        spine('clay',[(-385,140,106,246,25,28),(-215,161,106,288,35,24),(215,161,106,288,35,24),(385,140,106,246,25,28)],'Archivist barge')
        side('paint',0,0,203,759,342,69,21,'Book spine')
        for s in sides:
            side('metal',0,173*s,158,611,17,18,4,'Gilt edge')
            side('metal',0,173*s,251,611,17,18,4,'Gilt edge')
            for x in (-204,-102,0,102,204):
                flank('ink',x,s*151,202,52,55,lod(12,6),'Stack')
                flank('glint',x,s*175,202,44,27,lod(12,6),'Folio')
                if low:continue
                flank('clay',x,s*191,202,34,15,11,'Reel')
                flank('metal',x,s*199,202,21,9,11)
                flank('lit',x,s*204,202,11,6,7)
                for k in sides:
                    beam('metal',(x+41*k,s*179,157),(x+39*k,s*182,247),6,7,6,'Stay')
            for k in sides:
                x=251*k
                side('deep',x,s*119,265,32,101,112,11,'Steeple')
                beam('glint',(x,117*s,309),(x,117*s,362),39,5,6,'Spire')
                if not low:
                    disc('metal',x,s*117,307,43,16,9)
                    pipe('metal',[(x,120*s,307),(x,174*s,270),(x,186*s,215)],6.5,6)
                    for j in range(3):box('edge',x+27*k,151*s,251+13*j,47,38,4,'Page')
        if not low:
            for j in range(6):side('edge',0,0,289-j*3,366-8*j,277+j*11,3.4,1)
    if i==3:
        spine('deep',[(-431,154,101,199,12,20),(-239,184,94,237,13,57),(239,184,94,237,13,57),(431,154,101,199,12,20)],'Trapezoid')
        spine('paint',[(-263,120,183,280,25,13),(-143,139,174,290,12,16),(143,139,174,290,12,16),(263,120,183,280,25,13)],'Optic house')
        for s in sides:
            for k in sides:
                sector(0 if k>0 else pi)
                band('paint',s*148,47,[(156,132),(355,146),(433,225),(186,327)],'Delta vane')
                band('edge',s*173,18,[(211,159),(380,215),(201,298)],'Parallax mirror')
                if not low:
                    band('ink',s*184,13,[(222,174),(362,211),(214,285)],'Iris')
                    flank('metal',261,s*193,222,38,11,10)
                    flank('lit',261,s*200,222,26,7,10)
                    beam('metal',(181,s*168,308),(421,s*164,224),7,5,7,'Cut edge')
                    pipe('edge',[(401,s*161,154),(480,s*155,137),(601,s*109,165)],6,6)
                    beam('glint',(215,s*171,288),(269,s*138,384),14,2,7,'Spike')
                sector()
            for j in (-1,0,1):
                x=99*j
                band('metal',s*183,21,[(x-45,197),(x,245),(x+45,197),(x,126)],'Relay diamond')
                if low:continue
                band('ink',s*194,9,[(x-31,194),(x,232),(x+31,194),(x,149)],'Recess')
                flank('key',x,s*199,193,16,8,7,'Signal')
                for a in sides:box('edge',x+39*a,s*189,162,6,15,55,'Guide')
            if not low:
                for j in range(9):box('metal',j*26-104,s*133,242,11,18,69,'Heat vane')
def cars(i):
    global low
    for low in (False,True):
        stage(i,'car')
        trucks(i);deck(i);fairing(i);salon(i);bearing(i);detail(i)
    low=False


def spinners(i):
    stage(i,'rotor')
    disc('deep',0,0,328,81,36,16,'Hub')
    disc('key',0,0,345,75,15,16,'Power rim')
    disc('metal',0,0,357,82,18,16,'Spider')
    if i==0:
        tiers('paint',[(356,54),(403,46),(467,17)],14,'Pistil')
        disc('key',0,0,453,27,19,11)
        for k in range(6):
            sector(k*tau/6)
            leaf('edge',(46,0,350),(124,370),(163,432),(193,483),44)
            beam('glint',(55,0,353),(140,0,395),7,5,6,'Vein')
            beam('glint',(140,0,395),(188,0,468),5,2,6,'Vein')
            sector(k*tau/6+pi/6)
            beam('metal',(45,0,356),(101,0,429),7,4,6,'Stamen')
            disc('key',102,0,429,12,21,8,'Pollen')
        sector()
    if i==1:
        disc('clay',0,0,374,46,37,12)
        disc('edge',0,0,397,39,17,9)
        iris('metal',356,174,18,17,16)
        for k in range(3):
            sector(k*tau/3)
            side('paint',126,0,366,120,53,34,12,'Flyweight')
            box('ink',149,0,380,64,67,14,'Socket')
            flank('metal',149,0,402,41,85,10,'Magnet')
            for s in sides:
                flank('ink',149,43*s,402,29,9,10)
                flank('key',149,49*s,402,18,9,8)
                beam('clay',(164,s*53,392),(114,s*50,454),9,n=6,label='Tensioner')
            box('edge',111,0,454,22,119,16,'Cross tie')
        sector()
    if i==2:
        tiers('paint',[(358,49),(420,57),(470,16)],10,'Bell')
        disc('key',0,0,423,56,21)
        iris('metal',356,184,27,14,16)
        for k in range(5):
            sector(k*tau/5)
            box('clay',121,0,356,122,33,21)
            disc('glint',138,0,404,43,87,10,'Vellum')
            for z in [367,441]:
                disc('edge',138,0,z,47,17,10)
            disc('metal',138,0,456,25,19,9)
            seal('key',180,0,404,24)
            pipe('metal',[(42,0,412),(88,0,430),(126,0,430)],7,5)
        sector()
    if i==3:
        disc('paint',0,0,401,41,76)
        tiers('key',[(403,14),(444,34),(488,4)],8,'Crystal')
        for k in range(4):
            sector(k*pi*.5)
            beam('metal',(27,0,397),(153,0,421),11,17,8,'Telescope')
            hub('paint',(133,0,422),57,74,12)
            hub('metal',(168,0,422),61,25,12)
            hub('ink',(182,0,422),53,11,12)
            lens('key',(189,0,422),36,16,12)
            for a in sides:
                beam('edge',(44,a*48,358),(152,a*37,403),7,11,5,'Gimbal')
        sector()
def detail(i):
    if low:
        for k in sides:
            if i!=2:box('glint',389*k,0,(300,291,305,257)[i],139,223,29,'Canopy')
            if i in (0,3):
                for a in sides:
                    flank('metal',548*k,117*a,65,33,37,5)
                    if i==3:beam('glint',(215*k,155*a,280),(269*k,138*a,376),14,2,5,'Spike')
        return
    for k in sides:
        sector(pi if k<0 else 0)
        if i==0:
            spine('glint',[(468,103,265,288,6,7),(530,81,239,273,8,7),(584,59,217,255,8,9)],'Pearl cowling')
            for side_sign in sides:
                beam('metal',(384,66*side_sign,306),(572,50*side_sign,252),6,4,6,'Spline')
                for h in range(5):
                    x=51+24*h
                    band('clay',side_sign*190,5,[(x,139),(x+17,139),(x+27,144)],'Aging')
        if i==2:
            for s in sides:
                band('metal',159*s,21,[(263,163),(372,167),(358,221),(289,219)],'Scroll bar')
                hashmarks(310,s*170,176,4,73,28,6,'deep')
        if i==3:
            spine('metal',[(453,127,216,254,8,19),(510,83,211,246,7,8),(627,22,163,204,9,11)],'Bow')
            for s in sides:
                beam('edge',(435,114*s,244),(617,22*s,190),14,4,6)
                beam('glint',(296,122*s,220),(380,120*s,295),14,6,6,'Spike')
            box('key',652,0,139,5.9,21,5,'Low beam')
        if i in (0,3):
            for s in sides:
                rim('metal',(556,s*126,53),25,7,17,11,1)
                flank('deep',556,s*117,53,21,16,10)
                flank('lit',556,s*128,53,12,9,9)
                beam('clay',(556,s*118,53),(500,s*147,99),11,14,7)
                if i==0:
                    band('paint',s*155,29,[(249,126),(386,112),(364,258),(267,268)],'Arc cheek')
                    side('metal',311,s*168,197,66,11,74,15,'Badge')
                    flank('ink',311,s*173,197,27,10,9)
                    for d in (-1,1):beam('edge',(310,s*181,183),(310+d*16,s*181,210),5,9,6)
                else:
                    band('clay',s*147,31,[(420,113),(509,126),(499,190),(412,166)],'Vanity plate')
                    for j in range(4):
                        x=428+j*19
                        band('metal',s*166,13,[(x-9,132),(x+6,132),(x+13,169),(x-3,168)],'Vent')
                    pipe('metal',[(217,s*142,210),(300,s*159,209),(389,s*166,218),(487,s*149,222)],4,5)
                    for h in (189,202,215):box('edge',576,s*121,h,35,50,8,'Light grille')
        sector()






def portal(i):
    stage(i,'portal')
    # All thin edges lie outside the rectangular traversal aperture.
    face('deep',18,0,351,36,651,84,21,'Lintel')
    box('metal',39,0,314,14,615,12,'Soffit')
    for s in sides:
        y=286*s
        face('ink',18,y,190,34,84,372,24,'Pier')
        face('paint',35,y,191,31,75,319,21,'Enamel')
        box('metal',49,260*s,169,16,14,290,'Nosing')
        box('lit',56,261*s,179,6,8,201,'Light strip')
        face('deep',28,y,39,56,86,78,13,'Foot')
        face('edge',53,y,44,18,71,44,7,'Kick rail')
        seal('glint',63,y,45,16,7)
        if i==0:
            for k in range(3):
                z=89+72*k
                bridge=292*s
                plate('edge',50,14,[(s*272,z),(s*320,z+39),(s*317,z+77),(s*285,z+59)],'Leaf tile')
                crossbar('glint',(59,s*279,z+8),(59,s*311,z+61),4,5,'Midrib')
            plate('glint',45,22,[(s*202,320),(s*262,325),(s*325,391),(s*247,377)],'Petal lintel')
            pipe('metal',[(52,s*273,209),(56,s*270,302),(55,s*237,341),(51,s*191,354),(50,s*55,354)],7,6,'Trellis')
            for k in range(3):hub('lit',(56,s*(90+k*38),356),9,18,8)
        if i==1:
            for k in range(4):
                z=109+52*k
                tag('metal',52,y,z,15,13,20*s)
                box('edge',53,s*319,z,9,12,36,'Scale')
            pipe('metal',[(51,278*s,277),(53,s*282,321),(53,227*s,359),(53,s*55,359)],12,7,'Hydraulic')
            valve(51,269*s,329,37,'lit',10)
            for k in range(4):tag('glint',43,(87+38*k)*s,333,11,16,15*s)
        if i==2:
            for k in range(3):
                z=106+71*k
                face('clay',53,s*294,z,19,51,58,11,'Binding')
                hub('glint',(63,294*s,z),18,10,8)
                hub('metal',(68,294*s,z),11,6,7)
            plate('clay',45,19,[(s*219,328),(s*300,311),(s*319,357),(s*271,394)],'Mitre')
            for k in range(5):
                box('metal',48,s*(70+33*k),353,26,19,58-6*k,'Vault key')
                box('lit',61,s*(70+33*k),345,4,9,23-3*k)
            valve(50,s*278,350,26,'edge',9)
        if i==3:
            for k in range(3):
                z=110+k*72
                plate('metal',52,16,[(s*274,z),(s*299,z+34),(s*325,z),(s*304,z-28)],'Prism')
                plate('edge',62,9,[(s*282,z),(s*299,z+23),(s*319,z),(s*301,z-16)],'Facet')
            for k in range(4):tag('metal',37,s*(68+59*k),354,13,33,s*33)
            rim('edge',(51,s*286,344),44,9,27,16)
            lens('lit',(58,286*s,344),23,23,9)
    face('ink',42,0,352,34,111,71,14)
    seal('lit',61,0,349,29,8)
    for a in sides:
        for j in range(i+1):box('edge',42,a*(49+8*j),381,19,5,18,'Route tooth')
    for s in sides:
        box('metal',36,s*328,170,25,9,205,'Return')
        for z in (88,244):
            face('deep',48,s*322,z,14,20,24,6,'Corner block')
            hub('glint',(57,s*322,z),6,7,5,X,'Fastener')
        for k in range(3):
            z=112+56*k
            box('glint',60,s*250,z,15,9,13,'Key')
            box('ink',52,s*250,z+13,13,8,8,'Notch')
            # relief and repeated scratches sit on the strike side
            tag('clay',58,s*261,z+31,3,7,4*s)
        if i!=2:
            for k in range(3):
                y=s*(193+33*k)
                hub('deep',(37,y,375),9.44,9,6,X,'Socket')
                hub('glint',(42,y,375),5.21,8,6,X,'Socket')
def landing(i):
    stage(i,'landing')
    tiers('deep',[(0,65),(11,71),(23,54),(87,36),(132,23)],14,'Base')
    disc('metal',0,0,23,58,11,14)
    for j in range(6):
        sector(j*tau/6)
        box('edge',51,0,32,12,24,14,'Anchor')
        beam('paint',(48,0,29),(36,0,96),13,8,6,'Fin')
        disc('glint',60,0,14,6,8,6)
    sector()
    disc('ink',0,0,94,48,19,14)
    disc('key',0,0,101,52,9,16)
    hub('deep',(0,0,136),39,62,16,X,'Relay')
    rim('metal',(30,0,136),43,9,14,18)
    # Faceted milkglass wraps past both sides of the front lens.
    lens('key',(37,0,136),34,29,16,'Button')
    seal('glint',52,0,134,17,6)
    for s in sides:
        flank('metal',-5,s*40,136,27,19,10)
        flank('key',-5,s*51,136,21,9,11,'Side light')
        if i==0:beam('edge',(-15,s*42,118),(-31,s*61,176),16,1,6)
        if i==1:box('paint',-1,s*57,163,37,10,33,'Scraper')
        if i==2:disc('glint',-30,s*43,151,13,53,7)
        if i==3:beam('edge',(-36,31*s,116),(-42,42*s,169),9,3,5)
    for j in range(i+1):face('lit',48+(0 if i<2 else -3),12*(j-i*.5),65,12,7,19,2)
    hub('paint',(-32,0,136),34,22,12)
    hub('key',(-45,0,136),21,13,10)
    # Backlit perimeter and mechanical locks mark reachable height from the side.
    for k in range(10):
        a=tau*k/10
        hub('ink',(38,38*cos(a),136+38*sin(a)),4.25,5,6,X,'Bezel')
        hub('glint',(41,38*cos(a),136+38*sin(a)),2.61,5,5,X,'Index')
    for s in sides:
        pipe('metal',[(-8,s*44,18),(-22,s*47,57),(-21,s*36,92),(-17,s*32,122)],5,5,'Conduit')
        for a in (pi/3,2*pi/3):
            sector(s*a)
            box('clay',46,0,55,14,7,26,'Brace')
            box('metal',54,0,46,12,13,7,'Cleat')
            sector()
def facade(i):
    stage(i,'facade')
    face('deep',17,0,275,34,587,550,45,'Facade')
    for s in sides:
        box('metal',38,269*s,276,29,24,509,'Post')
        box('lit',55,269*s,302,11,11,281,'Spine')
        face('paint',44,0,275+231*s,46,591,79,22,'Lintel')
        box('edge',69,0,275+231*s,11,512,17)
    if i==0:
        for y in (-155,0,155):
            face('ink',42,y,264,43,143,360,49,'Bay')
            face('paint',65,y,270,17,126,319,45,'Glazing')
            tag('edge',78,y-26,278,13,102,41)
            box('metal',78,y,286,12,13,318,'Frame')
            for z in (185,314):box('glint',78,y,z,14,132,12,'Muntin')
            for s in sides:
                plate('edge'if s==1 else'lit',84,16,[(y,131),(y+54*s,181),(y+47*s,223),(y+9*s,182)],'Herb')
            face('clay',81,y,123,32,142,47,12,'Basket')
            hub('metal',(74,y,432),36,24,11)
            lens('lit',(87,y,432),25,21,9)
    if i==1:
        for s in sides:
            y=130*s
            face('ink',47,y,281,42,225,379,24,'Flue')
            for z in range(135,465,39):
                plate('paint',65,44,[(y-91,z-13),(y+92,z-9),(y+87,z+16),(y-86,z+15)],'Deflector',.89)
                box('edge',83,y,z+8,14,176,9,'Lip')
            for k in sides:
                pipe('metal',[(33,y+86*k,122),(84,y+69*k,164),(84,y+68*k,394),(43,y+83*k,446)],9,6)
            for j in range(3):box('lit',88,y,213+78*j,14,113,10)
        hub('clay',(65,0,254),71,54,13)
        rim('ink',(78,0,254),65,12,37,14)
        seal('glint',94,0,251,46)
    if i==2:
        for j in range(4):
            y=115*(j-1.5)
            face('clay',52,y,269,38,101,391,15,'Spine')
            face('paint',72,y,268,21,88,311-j*17,9,'Leather')
            for k in range(3):box('metal',82,y,181+k*93,17,102,17)
            for k in range(j+1):tag('glint',84,y+14*(k-j*.5),307,4,23,6)
            hub('metal',(72,y,394),45,45,12)
            hub('lit',(94,y,394),29,11,9)
            seal('ink',97,y,394,21,6)
    if i==3:
        for k in range(5):
            y=92*(k-2);z=267+34*(k%2)
            plate('paint',47,36,[(y-68,z),(y,z+174),(y+68,z),(y,z-171)],'Pane')
            plate('metal',66,21,[(y-39,z),(y,z+141),(y+39,z),(y,z-141)],'Beacon strip')
            plate('edge',78,14,[(y-28,z),(y,z+92),(y+28,z),(y,z-113)],'Inset')
            hub('ink',(81,y,z),36,22,11)
            lens('lit',(92,y,z),26,15,12)
        for s in sides:
            pipe('metal',[(18,241*s,103),(43,244*s,193),(61,247*s,381),(37,248*s,474)],11,7)


    # A service strip runs along the sill. Different pilaster fills face each line.
    for s in sides:
        face('ink',66,s*197,44,23,134,41,9,'Inspection port')
        for k in range(5):tag('metal',78,s*(146+k*21),44,5,14,16*s)
        for z in (106,444):
            face('clay',49,261*s,z,42,38,86,0,'Mount')
            for h in (-22,22):
                hub('deep',(71,261*s,z+h),14,13,6)
                hub('glint',(79,261*s,z+h),8,6,5)
        pipe('metal',[(25,248*s,419),(66,244*s,485),(86,193*s,511),(79,89*s,518),(44,54*s,510)],6.4,5,'Rain chain')
        for j in range(3):box('glint',56,286*s,192+j*69,12,12,20,'Hinge')
        if i!=1:
            box('metal',46,234*s,267,31,11,319,'Frame')
            for k in range(2):box('glint',63,234*s,167+211*k,7,21,17,'Clip')
            
    face('ink',68,0,503,24,98,62,10,'Service')
    for k in range(4):box('lit' if k==i else 'clay',81,(1.5-k)*18,504,8,9,37,'Service code')
def pedestal(i):
    # The core fills the collision cylinder. Individual fins start outside it.
    tiers('deep',lod([(0,230),(54,262),(99,208),(159,182),(293,167),(334,178)],[(0,262),(54,267),(99,250),(159,222),(293,188),(334,178)]),24,'Cistern')
    disc('metal',0,0,56,265,27,lod(24,10))
    disc('paint',0,0,306,191,61,lod(24,10))
    disc('lit',0,0,334,187,16,lod(24,10),'Level')
    if low:
        for j in range(8):
            sector(j*tau/8)
            beam('paint',(237,0,61),(166,0,289),45,36,4,'Footing')
        sector()
        return
    iris('edge',112,212,51,15)
    for j in range(8):
        sector(j*tau/8)
        side('clay',247,0,38,49,69,76,11,'Anchor')
        disc('metal',254,0,77,17,19,6)
        column('paint',[(80,51,227,0,.89),(148,44,196,0,.89),(294,34,161,0,.9)],7,0,'Buttress')
        beam('metal',(269,0,94),(183,0,293),9,11,7,'Leading ridge')
        for s in sides:
            beam('glint',(250,s*26,96),(201,s*19,217),6,4,5,'Brace')
        plate('ink',176,24,[(43,158),(73,148),(85,258),(28,268)],'Register')
        for k in range(3):tag('lit',190,54,182+29*k,14,6,-4)
    sector()
    hub('deep',(192,0,222),56,88,12)
    rim('edge',(233,0,222),53,9,21,18)
    seal('glint',239,0,218,36,12)
def mill():
    # Axle in +X. Split buckets preserve the see-through wheel at both tiers.
    z=603
    r=264
    for s in sides:
        box('clay',s*118,0,452,49,89,244,'Stanchion')
        beam('paint',(s*130,-143,296),(s*136,0,610),33,24,lod(9,5),'Brace')
        beam('paint',(s*130,143,296),(s*136,0,610),33,24,lod(9,5),'Brace')
        rim('metal',(s*65,0,z),r-14,25,29,lod(32,15))
        hub('deep',(s*149,0,z),66,55,lod(18,7))
        hub('glint',(s*174,0,z),45,31,lod(12,6))
        if low:continue
        rim('deep',(s*50,0,z),164,13,34,24)
        rim('edge',(s*80,0,z),r-31,9,12,36)
        hub('lit',(s*189,0,z),36,16,16)
        for j in range(6):
            a=j*tau/6
            hub('clay',(s*173,53*cos(a),z+53*sin(a)),9,17,6)
    hub('deep',(0,0,z),43,349,lod(15,7))
    for j in range(12):
        a=tau*j/12
        def q(x,y,h):return add(rot((x,y,h),0,a),(0,0,z))
        if j<12:
            beam('paint',q(0,19,0),q(0,253,0),24,19,lod(8,5),'Spoke')
        radial('edge'if j%3 else'glint',0,254,a,z,164,39,62,'Scoop')
        if low:continue
        radial('clay',0,242,a,z,148,19,86,'Scoop bed')
        radial('lit',0,275,a,z,115,7,19,'Waterlight')
        for s in sides:
            beam('metal',q(0,54,0),q(63*s,224,0),8,6,6,'Tension')
            hub('deep',q(81*s,239,0),15,13,5)
            hub('metal',q(88*s,239,0),8,11,4)
    if low:
        for s in sides:
            pipe('metal',[(0,s*169,105),(39,s*275,239),(38,s*280,351),(10,s*234,411)],22,4,'Lift pipe')
    else:
        for s in sides:
            pipe('metal',[(0,s*163,80),(31,s*231,189),(41,s*287,255),(38,s*280,351),(10,s*234,411)],18,7,'Lift pipe')
            for j in range(4):
                x=-67+j*44
                z0=306+23*(j%2)
                beam('edge',(x,s*144,z0),(x+43,s*221,z0+89),19,3,6,'Papyrus')
def magnet():
    # Twin cutaways reveal the hanging horseshoe and deep salvage sling.
    for s in sides:
        beam('paint',(-117,s*96,289),(-176,s*61,844),46,34,lod(9,5),'Crane')
        beam('edge',(96,s*128,290),(-148,s*71,733),29,24,lod(7,5),'Boom')
        band('clay',s*64,41,[(-209,831),(187,737),(243,765),(-129,886)],'Jib')
        flank('ink',-166,s*79,819,53,86,lod(13,6))
        flank('metal',-166,s*114,819,41,33,lod(13,6))
        flank('deep',192,s*31,764,46,64,lod(13,6))
        beam('ink',(181,s*29,766),(181,s*29,622),9,n=5,label='Hoist')
        if not low:
            flank('lit',-166,s*133,819,18,14,10)
            flank('metal',192,s*76,764,36,51,12)
            flank('lit',192,s*98,764,17,16,8)
            for j in range(6):
                x=-143+j*51;z=832-14*j
                band('glint',s*85,11,[(x,z),(x+21,z-5),(x+35,z+19),(x+17,z+24)],'Caution')
            beam('metal',(-164,s*99,789),(159,s*68,751),9,7,6)
            pipe('metal',[(-130,s*96,326),(-79,s*111,437),(-109,s*113,591),(-168,s*105,787)],11,7,'Service')
            for j in range(4):
                z=433+75*j
                beam('metal',(-112-j*7,s*88,z),(-35-j*34,s*86,z+47),11,7,6,'Tie')
    for z,r,d,m in [(612,64,48,'deep'),(603,72,17,'metal'),(578,57,39,'paint'),(558,58,14,'lit')]:
        disc(m,181,0,z,r,d,lod(17,7))
    for s in sides:
        plate('paint',181,71,[(38*s,596),(104*s,556),(124*s,488),(84*s,497)],'Jaw')
        plate('edge',181,58,[(80*s,506),(120*s,494),(41*s,442)],'Jaw tooth')
        if low:continue
        hub('ink',(215,s*82,550),22,21,11)
        hub('glint',(225,s*82,550),15,13,9)
        for j in range(3):tag('metal',218,(79+j*9)*s,515+j*12,6,8,9*s)
    if low:
        side('ink',-67,0,381,171,344,122,0,'Cab')
        for s in sides:
            pipe('metal',[(-130,s*96,326),(-79,s*111,437),(-109,s*113,591),(-168,s*105,787)],18,6)
            flank('deep',-146,s*91,738,45,105,7)
            flank('metal',192,s*83,764,36,51,7)
            for j in range(4):
                z=433+75*j
                beam('metal',(-112-j*7,s*88,z),(-35-j*34,s*86,z+47),11,7,5,'Tie')
        for z in range(436,808,43):flank('metal',-145-(z-439)*.113,0,z,10,178,4)
    else:
        for s in sides:
            for x in (-153,-87,-21):
                disc('clay',x,s*154,350,29,107,10,'Hydraulics')
                disc('metal',x,s*154,384,33,19,9)
                disc('lit',x,s*154,359,32,12,9)
                disc('deep',x,s*154,403,17,24,8)
                pipe('ink',[(x,s*154,414),(x,s*151,435),(x,s*97,435)],8,6)
            pipe('edge',[(-163,s*123,417),(-172,s*144,465),(14,s*143,465),(14,s*103,419)],8,7)
            for j in range(4):
                x=-139+43*j
                beam('metal',(x,143*s,465),(x,106*s,416),5,n=6)
            flank('deep',-146,s*91,738,45,91,14)
            flank('lit',-146,s*131,738,27,21,11)
        for z in range(436,808,43):
            x=-145-(z-439)*.113
            flank('metal',x,0,z,10,178,6,'Ladder')
        side('ink',-69,0,382,171,270,110,23,'Cab')
        side('edge',-49,0,438,155,256,19,9,'Cab roof')
        face('metal',13,0,390,19,222,66,22,'Gasket')
        for y in (-62,62):face('deep',22,y,392,16,84,52,15,'Glass')
def scriptorium():
    tiers('paint',[(321,142),(408,126),(671,111),(713,141)],18,'Stack')
    for z,m,r in [(381,'clay',191),(668,'metal',193),(705,'clay',178),(757,'glint',116)]:
        disc(m,0,0,z,r,37,lod(20,8))
    tiers('paint',[(699,170),(754,115),(785,49),(874,12)],12,'Roof')
    disc('metal',0,0,863,25,31,lod(9,6))
    for j in range(8):
        sector(j*tau/8)
        disc('glint',139,0,528,47,264,lod(11,5),'Document')
        disc('metal',139,0,616,53,28,lod(10,5))
        disc('clay',139,0,426,55,33,lod(10,5))
        if low:
            pipe('metal',[(179,0,301),(233,0,412),(231,0,604),(187,0,667)],14,4,'Rack')
            box('paint',214,0,673,133,38,54,'Eaves')
            continue
        disc('metal',139,0,463,49,14,10)
        box('paint',184,0,526,16,39,97,'Label')
        seal('lit',194,0,517,17,8)
        for k in range(3):box('metal',192,0,541+9*k,6,29-k*4,5,'Note')
        pipe('metal',[(179,0,301),(233,0,412),(241,0,587),(187,0,667)],11,6,'Rack')
        beam('paint',(184,0,671),(275,0,695),29,14,7,'Flying eave')
        disc('edge',265,0,675,14,61,7)
        disc('lit',265,0,645,21,29,7,'Lantern')
        beam('metal',(154,0,717),(23,0,790),13,5,6)
    sector()
    if not low:
        for j in range(4):iris('edge',714+j*11,175-j*13,42,9,16)
def array():
    # Forked gold mount and a line of three separated optics.
    tiers('paint',[(336,131),(476,74),(515,98)],16,'Azimuth')
    for s in sides:
        plate('paint',0,73,[(42*s,386),(259*s,511),(264*s,730),(154*s,574)],'Fork')
        beam('edge',(0,188*s,533),(0,240*s,789),39,23,lod(10,5),'Wing')
        flank('metal',0,s*232,645,69,110,lod(12,6))
        flank('ink',0,s*288,645,47,32,lod(11,6))
        if low:
            hub('metal',(0,229*s,781),54,58,8)
            pipe('metal',[(27,s*24,385),(54,s*181,478),(51,s*223,573),(37,s*224,638)],13,5)
            continue
        flank('lit',0,s*306,645,33,17,11)
        hub('metal',(0,229*s,781),54,58,12)
        hub('ink',(0,229*s,781),41,72,12)
        hub('lit',(0,229*s,781),30,86,11)
        pipe('metal',[(27,s*24,385),(54,s*181,478),(51,s*223,573),(37,s*224,638)],11,8)
        for j in range(3):
            tag('metal',43,s*(168+j*18),523+j*14,11,13,20*s)
    flank('deep',0,0,645,31,414,lod(11,5))
    for x,r,m in [(-144,116,'edge'),(0,165,'metal'),(139,201,'paint')]:
        rim(m,(x,0,645),r,lod(26,34),42,lod(32,16))
        if low:continue
        rim('lit',(x+18,0,645),r-22,7,16,30)
        for j in range(8):
            a=j*tau/8
            radial('metal',x,r,a,645,49,26,27,'Optical gate')
            if x==139:hub('lit',(x+24,r*cos(a),645+r*sin(a)),9,11,8)
    lens('lit',(19,0,645),76,113,lod(21,8))
    for j in range(4):
        a=j*tau/4+pi/4
        beam('edge',(-149,104*cos(a),645+104*sin(a)),(151,197*cos(a),645+197*sin(a)),11,8,lod(7,5))
    if not low:
        for z in (376,409,433):iris('metal',z,125-(z-376)*.43,18,10,22)
def beacons(i):
    global low
    for low in (False,True):
        stage(i,'beacon')
        pedestal(i)
        (mill,magnet,scriptorium,array)[i]()
    low=False




chapters=(('Tea Stair','Papyrus Lock','Canopy Silo','Pearled Weir','Glass Orchard','Clover Exchange'),
          ('Sunken Bogies','Magnet Reef','Brake Kilns','Last Coupling','Crane Hollow','Oxide Fan'),
          ('Index Sound','Lantern Pens','Tidal Scriptorium','Seal Vault','Inkwell Dock',"Librarian's Cut"),
          ('Parallax Reach','Umbra Flight','Eventide Mirror','Gold Horizon','Zenith Laboratory','Quiet Aperture'))
# Small legible wall reliefs. Each is a section through machinery or a trade emblem.
def plaque(i,j):
    stage(i,'story'+str(j))
    face('ink',10,0,145,20,434,290,38,'Setting')
    face('deep',20,0,158,16,385,243,29,'Bed')
    for s in sides:
        face('paint',25,193*s,153,34,42,226,13,'Stile')
        box('metal',45,s*193,158,9,24,154,'Latch')
        box('lit',50,s*193,168,5,10,93,'Pilot')
        for z in (63,245):hub('glint',(47,s*193,z),12,11,6)
    face('clay',29,0,31,32,369,46,9,'Shelf')
    face('metal',29,0,275,25,357,19,6,'Crown')
    for k in range(6):
        face('lit' if k==j else 'ink',46,(2.5-k)*38,30,11,23,17,4,'Route index')
def jewel(y,z,r,x=43,m='lit',n=10):
    hub('ink',(x,y,z),r,39,n)
    rim('metal',(x+19,y,z),r*.97,r*.23,11,n)
    lens(m,(x+23,y,z),r*.65,15,n)
def blossom(y,z,s=1,m='glint'):
    for a in sides:
        plate(m,43,33,[(y,z),(y+43*s*a,z+17*s),(y+53*s*a,z+50*s),(y+13*s*a,z+38*s)],'Bloom')
        beam('metal',(58,y,z),(62,y+42*s*a,z+40*s),5,1,5)
    plate('edge',61,17,[(y-16*s,z+23*s),(y,z+76*s),(y+16*s,z+23*s),(y,z-2*s)],'Bud')
    hub('lit',(69,y,z+12*s),12*s,13,7)
def leaves(j):
    if j==0: # terraced gardens
        for k in range(4):
            y=-120+k*77;z=85+31*k
            face('clay',43,y,z,41,86,39,11,'Trough')
            box('edge',61,y,z+14,13,83,9,'Rim')
            blossom(y,z+8,.85,'paint')
            if k:box('metal',38,y,73+k*14,18,11,k*31,'Stair')
    if j==1:
        for k in (-1,1):
            y=116*k
            pipe('metal',[(37,k*88,46),(50,k*101,95),(50,k*140,167),(44,k*91,219),(22,k*92,221)],10)
            blossom(y,160,.88)
            box('paint',48,42*k,154,53,73,171,'Lock')
            for z in (94,142,193):box('edge',68,k*42,z,23,79,10)
        jewel(0,154,49,52)
    if j==2:
        for k in (-1,0,1):
            y=k*108
            face('edge',35,y,151,39,92,179,33,'Silo')
            face('paint',52,y,158,29,73,112,21,'Shade')
            blossom(y,123,.74)
            box('clay',51,y,93,32,101,22,'Band')
            for b in range(3):tag('metal',59,y-23+b*22,217,7,17,7)
    if j==3:
        for a in (-1,1):
            for k in range(4):
                y=a*(20+37*k)
                plate('paint' if k%2 else 'edge',41,33,[(y-14,73),(y-14,187+14*k),(y+14,191+14*k),(y+14,83)],'Cascade')
                lens('glint',(62,y,90+k*21),16,27,9)
            beam('clay',(59,a*11,138),(59,a*158,221),13,8,6)
        jewel(0,163,59)
    if j==4:
        for y,z in [(-109,190),(123,166),(-53,112),(34,201),(49,99)]:
            plate('edge',44,36,[(y-37,z),(y,z+49),(y+38,z),(y,z-39)],'Glass fruit')
            hub('paint',(59,y,z),24,26,8)
            lens('lit',(73,y,z+5),13,16,9)
        for y in (-139,3,142):crossbar('metal',(32,0,62),(39,y,191),8)
    if j==5:
        for a in range(4):
            y=79*cos(a*pi/2);z=159+63*sin(a*pi/2)
            hub('paint',(38,y,z),51,37,11)
            rim('metal',(54,y,z),43,10,12,11)
            lens('glint',(62,y,z),24,19,9)
        for a in sides:
            plate('edge',34,23,[(92*a,112),(159*a,204),(157*a,123)],'Spur')
        jewel(0,158,31,54)
def winch(y,z,r,m='edge',n=12):
    hub('clay',(35,y,z),r*.93,32,n)
    rim(m,(55,y,z),r,r*.22,23,n)
    for j in range(5):
        a=tau*j/5;crossbar('metal',(49,y,z),(52,y+r*.88*cos(a),z+r*.88*sin(a)),r*.09,5,'Spoke')
    hub('ink',(57,y,z),r*.31,27,9)
    hub('glint',(72,y,z),r*.17,15,7)
def scrap(j):
    if j==0:
        for a in sides:
            winch(84*a,130,72)
            face('paint',47,81*a,222,47,144,51,13,'Bogie')
            beam('edge',(68,125*a,212),(70,16*a,120),11,8,6)
        box('metal',53,0,201,21,118,25,'Grip')
    if j==1:
        rim('paint',(44,0,169),94,47,46,22,0,(-.27,pi+.27))
        for s in sides:
            box('glint',48,s*68,117,49,48,78,'Pole')
            box('lit',51,s*68,83,56,51,16,'Field')
            for k in range(3):tag('edge',29,s*131,112+32*k,11,11,21*s)
        for k in range(4):tag('metal',29,(k-2)*18,107+23*k,6,16,7)
    if j==2:
        for s in sides:
            y=s*77
            face('clay',42,y,155,46,141,183,24,'Kiln')
            face('edge',62,y,142,23,116,112,16,'Heat')
            for k in range(4):box('deep',76,y+25*k-38,139,11,11,95,'Grill')
            for k in range(5):box('lit',65,y+k*21-44,220,8,11,23,'Pilot')
            pipe('metal',[(21,y-29,269),(43,y-29,245),(43,y,207)],12)
    if j==3:
        for s in sides:
            y=s*89
            rim('metal',(44,y,155),75,15,45,18)
            beam('edge',(49,s*97,80),(55,s*144,178),19,13,6)
            box('paint',42,s*43,157,42,78,82,'Lock')
            for z in (103,197):hub('glint',(52,y,z),16,35,8)
        jewel(0,154,48,53)
    if j==4:
        winch(-109,201,49,'metal')
        beam('metal',(37,-138,64),(41,-112,201),18,n=6)
        plate('paint',44,31,[(-125,214),(-101,253),(143,210),(116,184)],'Jib')
        for k in range(7):tag('glint',60,k*27-63,225-k*4,7,13,13)
        pipe('edge',[(51,92,212),(49,91,133),(50,34,111)],11,6)
        rim('metal',(40,74,111),48,17,34,13,0,(1.36,5.97))
        hub('lit',(51,97,207),21,35,9)
    if j==5:
        for k in range(8):
            a=k*tau/8
            p=lambda u,v:(u*cos(a)-v*sin(a),u*sin(a)+v*cos(a)+156)
            plate('metal'if k%2 else'paint',39,29,[p(11,0),p(97,-25),p(107,11),p(67,25)],'Fan')
        rim('edge',(43,0,156),108,13,36,24)
        jewel(0,156,41,50)
        for s in sides:
            for h in range(5):tag('glint',29,141*s,h*27+99,18,6,s*4)
def scroll(y,z,r=35,k=0):
    h=4*r
    face('glint',36,y,z,29,r*1.77,h,11,'Page')
    for a in sides:
        flank('clay',49,y,z+a*h*.5,19,2*r+14,10)
        flank('metal',49,y,z+a*h*.5,13,2*r+24,9)
    for j in range(k+3):box('paint',54,y,z+27-15*j,11,r*(.81 if j%2 else 1.31),6,'Script')
def archive(j):
    if j==0:
        for k in range(5):
            y=k*65-130;h=(53,96,71,89,39)[k]
            face('clay',38,y,154,42,51,2*h,13,'Index')
            box('glint',59,y,159,16,31,h,'Page')
            for a in range(k+1):box('metal',61,y,134+12*a,17,23,6,'Bar')
            hub('lit',(64,y,156+h*.71),13,19,7)
    if j==1:
        for k in range(3):
            y=103*(k-1);z=149+29*(k%2)
            pipe('metal',[(38,y-25,269),(54,y-25,z+51),(53,y,z+45)],9,6)
            face('clay',37,y,z,35,83,120,23,'Lantern')
            lens('lit',(51,y,z),34,29,10)
            for a in sides:box('metal',67,y+18*a,z,13,7,79,'Guard')
            beam('edge',(41,y,z-52),(46,y,z-81),17,2,6)
    if j==2:
        scroll(-86,153,41,2);scroll(21,177,31,1)
        for y in (97,121,149):
            beam('glint',(41,y-42,73),(48,y,206),5,10,6,'Nib')
            plate('edge',43,21,[(y-31,156),(y-22,221),(y+18,236),(y+8,186)],'Quill')
        face('clay',43,83,88,61,72,63,13,'Inkpot')
    if j==3:
        for k in range(8):
            a=tau*k/8
            beam('metal',(44,0,157),(44,113*cos(a),157+99*sin(a)),9,19,6,'Bolt')
            hub('lit',(50,106*cos(a),157+96*sin(a)),11,31,8)
        winch(0,157,83,'clay',16)
        for s in sides:
            for k in range(3):box('metal',44,s*146,k*58+92,36,21,33,'Key')
    if j==4:
        for s in (-1,0,1):
            y=s*106;z=132+26*(s+1)
            face('paint',39,y,z,36,86,94,19,'Inkwell')
            box('metal',44,y,z+48,47,61,21,'Cap')
            jewel(y,z,33,51)
        for k in range(3):box('edge',37,k*21-113,225,28,11,55,'Straw')
    if j==5:
        scroll(0,162,41,1)
        for s in sides:
            plate('metal',51,51,[(34*s,92),(107*s,216),(149*s,253),(148*s,187)],'Shear')
            beam('glint',(76,36*s,95),(75,143*s,235),7,3,5,'Edge')
            rim('clay',(44,s*86,92),36,13,36,12)
            hub('lit',(59,s*67,139),13,32,8)
def optic(j):
    if j==0:
        beam('metal',(37,-128,105),(37,132,198),13,n=7)
        for y,z in [(-104,118),(104,191)]:
            rim('paint',(41,y,z),61,17,34,16)
            jewel(y,z,34,52)
        for a in range(4):tag('edge',29,-35+a*21,216-a*43,6,14,12)
    if j==1:
        for s in sides:
            for k in range(4):
                y=s*(36+32*k)
                plate('edge'if k%2 else'metal',39+k,33,[(y,106+k*24),(y+43*s,137+k*26),(y+29*s,85+k*23),(y,67+k*24)],'Wing')
            beam('paint',(54,s*24,107),(55,s*148,218),18,5,7)
        plate('metal',47,42,[(-35,117),(0,251),(35,117),(0,64)],'Spar')
        lens('lit',(73,0,144),23,24,9)
    if j==2:
        for k in range(6):
            a=tau*k/6
            p=lambda u,v:(u*cos(a)-v*sin(a),u*sin(a)+v*cos(a)+155)
            plate('edge'if k%2 else'paint',43,46,[p(0,0),p(90,-45),p(110,11),p(86,48)],'Facet')
        rim('metal',(39,0,155),109,9,36,24)
        for s in sides:flank('clay',45,128*s,155,38,83,10)
        jewel(0,155,38,53)
    if j==3:
        hub('edge',(43,0,165),86,38,22)
        rim('metal',(45,0,165),96,16,46,23)
        for k in range(4):face('deep',72,0,81+26*k,14,299-k*33,16,7,'Shadow')
        box('lit',46,0,163,69,301,11,'Horizon')
        for s in sides:beam('metal',(27,98*s,208),(45,135*s,249),7,12,6)
    if j==4:
        for k in (-1,0,1):
            y=109*k
            face('clay',44,y,157,49,79,181,35,'Specimen')
            plate('paint',62,26,[(y-31,157),(y,233),(y+31,157),(y,83)],'Prism')
            for s in sides:hub('metal',(58,y,155+s*67),15,32,8)
            lens('lit',(69,y,158),27,24,11)
    if j==5:
        rim('metal',(45,0,156),107,15,47,23)
        for k in range(7):
            a=tau*k/7
            p=lambda u,v:(u*cos(a)-v*sin(a),u*sin(a)+v*cos(a)+156)
            plate('edge'if k%2 else'paint',34+3*k,26,[p(30,-14),p(57,-82),p(95,-19),p(33,33)],'Shutter')
        lens('lit',(45,0,156),32,42,12)
        for s in sides:
            for k in range(4):tag('metal',29,s*139,112+27*k,19,8,8*s)
def stories(i):
    for j in range(6):
        plaque(i,j)
        (leaves,scrap,archive,optic)[i](j)
def build():
    models.clear()
    for i in range(4):
        cars(i);spinners(i);beacons(i);facade(i);portal(i);landing(i);stories(i)
if __name__=='__main__':build();write()

