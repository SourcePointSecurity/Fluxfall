"""Slipstream, aerial wings and chase robots. +X faces the listener."""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
POR=OUT.parent/'Portraits'


LEGACY=next(parent/'Content'/'Models' for parent in HERE.parents if (parent/'Content/Models/drone_body.tri').exists())
NAMES={3:'Wisp',4:'Reaper',8:'Hornet',20:'Wasp'}
BASE={3:'drone',4:'assassin',8:'hornet',20:'wasp'}
SCALE={3:1.,4:1.,8:1.,20:.9}
LABELS=('Near','Mid','Far')
mapping=('thigh','thigh','upper','upper','torso','head','shin','shin','foot','foot','hand','hand')
palette=dict(ink='0c1120',steel='556c80',ice='a1c1d4',white='f0f2df',trim='e2ae57',rim='a78750')
skins={3:('168398','ff485e','58c2cc'),4:('882040','ff2564','d14d57'),8:('e77919','ff980b','e4b641'),20:('97c437','ff4334','bfdc65')}
def colors(i):return dict(palette,paint=skins[i][0],eye=skins[i][1],glint=skins[i][2])
def tint(i):palette.update(colors(i))
def themeof(k):return next(t for t in NAMES if NAMES[t].lower() in k)
def asset(t,n,section):return 'slip_'+NAMES[t].lower()+'_'+LABELS[n].lower()+'_'+section
def posed(parts,p,a=(0,0,0),scale=(1,1,1)):
    pitch,yaw,roll=map(radians,a)
    def point(v):
        return add(p,rot(rot(rot(tuple(u*k for u,k in zip(v,scale)),0,-roll),1,-pitch),2,yaw))
    return [(l,m,[point(v) for v in vs],fs) for l,m,vs,fs in parts]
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
            # Existing FluxLoadMesh recognizes saturated red tags (R>225 G<65)
            # as a signal. The head MID is recolored at bind by SlipstreamMotion.
            rgb=list(bytes.fromhex(palette[mat]))
            if mat=='eye':rgb[1]=min(rgb[1],60)
            color=' '.join(str(v) for v in rgb)
            coords=' '.join(f'{v:.4f}'.rstrip('0').rstrip('.') if abs(v)>=.00005 else '0' for v in a+b+c)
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


def begin(section):
    part(asset(T,L,section))
def paint(x,p,y='paint'):
    return x if near else p if mid else y
def head():
    # Pivot is 13 cm below the existing critical centroid.
    if near:begin('head')
    global offset
    if not near:offset=(0,0,-66)
    dim={3:(21,19),4:(14,19),8:(24,16),20:(16,16)}
    w,h=dim[T]
    if T==3:
        oculus('ink',(0,0,13),[(-20,10),(-9,20),(9,21),(16,14)] if not far else [(-18,14),(8,21),(14.5,14)],D(14,9,6),'Orbit')
        spine('paint',[(-23,9,5,25,4,4),(-6,19,15,35,5,7),(15,14,21,30,3,3)],'Brow')
        if not far:
            rim('white',(13,0,13),17,4,7,D(18,10,6))
            for s in sides:
                hub('paint',(0,s*19,13),10,8,D(12,7,5),Y)
                if near:
                    hub('steel',(0,s*23,13),7,4,10,Y)
                    hub('ink',(0,s*25,13),4,3,8,Y)
                    beam('steel',(-4,s*19,19),(-12,s*27,42),1.3,.81,6)
                    beam('white',(-11,s*26,39),(-13,s*28,45),1.38,1,5)
            if near:
                rim('steel',(16,0,13),12.85,2.6,5,18)
                for j in range(8):radial('ink',16,15,j*tau/8,13,3,5,2.6)
                for j in range(3):face('steel',15,-6+6*j,26.71,3.68,4.31,2)
        lens('eye',(16.1,0,13),12.1,6,D(16,9,6))
        if near:
            lens('white',(19,0,13),4,3,12)
            rim('ink',(19,0,13),7,1,1.5,18)
    if T==4:
        spine('ink',[(-18,11,-3,23,5,5),(-4,15,-8,28,6,5),(14,11,1,21,4,5)],'Skull')
        spine('paint',[(-21,7,14,25,4,4),(-3,16,16,34,4,7),(21,9,16,22,2,3)],'Helm')
        plate('eye',16,6,[(-15,15),(0,9),(15,15),(14,19),(-14,19)],'Visor')
        if not far:
            for s in sides:
                plate('white',13,9,[(s*13,14),(s*15,7),(s*6,-7),(s*3,1)],'Fang')
                band('paint',s*14,6,[(-19,9),(-32,38),(-8,28),(2,13)],'Ear')
                if near:
                    hub('steel',(-4,s*16,9),7,5,10,Y)
                    hub('ink',(-4,s*19,9),4,3,8,Y)
                    beam('white',(-12,s*18,16),(-30,s*18,35),1.5,1,5)
                    beam('steel',(6,s*13,24),(-14,s*11,30),2,1,6)
                    face('ink',19,s*9,17,1.77,1.53,4.85)
            for j in range(3):box('steel',14,-3+3*j,3,4,1.72,8)
            if near:
                spine('white',[(-14,2.4,26,31,1,1),(3,3,23,34,1,1),(17,2,20,25,1,1)],'Stripe')
                diamond('eye',19.35,0,13,5,2,2)
    if T==8:
        face('ink',-2,0,12,38,47,30,9)
        face('paint',-3,0,22,41,50,21,6)
        face('ink',15,0,11,8,40,21,6)
        for s in sides:
            if not far:
                band('white',s*22,7,[(-18,18),(-7,-4),(17,2),(10,23)],'Mandible')
                hub('steel',(-4,23*s,16),7,9.72,D(10,6,5),Y)
                beam('steel',(-11,20*s,23),(-13,30*s,46),2.4,1.46,6)
                hub('paint',(-13,30*s,45),3.75,6,6,Z)
                if near:
                    hub('ink',(-4,28*s,16),4,3,7,Y)
                    beam('steel',(-10,19*s,26),(-21,20*s,41),2,1,6)
                    for j in range(3):box('ink',17,14*s,22+3*j,3,9,1.33)
        for j in range(-1,2):
            p=(18,j*11,10+abs(j)*4)
            if near:hub('steel',p,6,7,10)
            hub('eye',(19,j*11,p[2]),4.63 if near else 5.81,8,D(10,6,5))
            if near:hub('white',(23,j*11,p[2]),2.14,2,8)
        if not far:
            for j in range(4):side('steel',-9+7*j,0,32,4,18,4)
    if T==20:
        spine('ink',[(-29,10,5,27,3,4),(-2,17,-5,29,6,6),(17,9,7,19,3,2)],'Helmet')
        spine('paint',[(-39,4,21,36,2,2),(-8,16,19,33,5,4),(22,7,17,23,2,2)],'Hood')
        diamond('eye',16,0,13,6.5,15,6)
        if not far:
            for s in sides:
                beam('white',(-18,s*14,30),(13,s*11,20),2.5,1.3,5)
                band('paint',s*12,7,[(-28,22),(-16,-3),(10,-8),(18,4)],'Jaw')
                if near:
                    hub('steel',(-5,16*s,9),7,6,8,Y)
                    hub('ink',(-5,20*s,9),4,4,7,Y)
                    box('eye',19,s*6,13,3,8,2)
                    for j in range(3):
                        band('steel',s*16.2,3,[(-12+j*5,6),(-8+j*5,5),(-5+j*5,0),(-8+j*5,-1)],'Rake')
            plate('white',18,6,[(-5,7),(5,7),(0,-5)],'Beak')
            if near:
                diamond('ink',19,0,13,5,4,2)
                diamond('eye',20.1,0,13,3,2,1.6)
    offset=(0,0,0)

def diamond(m,x,y,z,h,w,d):
    plate(m,x,d,[(y,z-h),(y+w,z),(y,z+h),(y-w,z)],'Badge',.87)
def D(a,b,c):return (a,b,c)[L]
def body():
    begin('torso')
    # Shaded collar overlaps the self-leveling head.
    hub('ink',(0,0,60),15,30,D(12,8,6),Z)
    if T==3:
        column('paint',[(-23,12),(-9,23),(16,33),(39,31),(56,18)],D(14,9,6),pi/6)
        oculus('ink',(0,0,24),[(-35,15),(-20,27),(14,29),(27,19)],D(12,8,6))
        hub('paint',(27,0,24),15,5,D(14,8,5))
        if not far:
            rim('steel',(30,0,24),15.46,3,5,D(16,8,5))
            lens('ink',(31,0,24),10,9,D(14,7,6))
            hub('white',(35,0,24),5,3,D(10,6,4))
            rim('white',(0,0,48),26,5,5,D(14,9,6),2)
            rim('steel',(0,0,-5),25,6,7,D(14,10,6),2)
            hub('ink',(0,0,-19),17,14,D(12,6,6),Z)
        if near:
            for i in range(10):radial('ink',31,14,tau*i/10,24,4,5,2)
            rim('steel',(-32,0,24),21,6,12,16)
            hub('ink',(-38,0,24),13,6,14)
            for k in range(5):box('steel',-41,0,15+k*4.5,3,19,1.8,'Grille')
            for s in sides:
                band('white',s*24,8,[(-30,29),(4,31),(17,41),(0,46),(-24,43)],'Split panel')
                band('ink',s*28,5,[(-23,31),(-3,30),(0,39),(-18,40)],'Vent')
                for k in range(4):box('steel',-19+k*4.6,s*31,35,2.1,3,6)
                pipe('steel',[(13,s*12,-5),(18,s*16,0),(14,s*21,14)],2.22)
                beam('white',(-21,s*18,-1),(-36,s*26,-21),4,2,6)
        if not far:
            # Rescue buoy. Reinforced windows, etched spine and V-fold cladding.
            hub('steel',(0,0,58),17.41,6,D(12,8,5),Z)
            for s in sides:
                plate('white',20,9,[(s*6,-5),(s*21,8),(s*18,15),(s*5,3)],'Hull flash')
                if near:
                    plate('ink',21,6,[(s*4,37),(s*14,41),(s*20,55),(s*8,51)],'Baffle')
                    beam('steel',(17,s*17,48),(24,s*14,37),2.13,n=5)
                    pipe('steel',[(18,s*9,4),(16,s*21,4),(13,s*28,18)],2.51,6)
                    hub('ink',(0,s*23,0),7,11,8,Y)
                    hub('white',(0,s*28,0),4,4,7,Y)
                    beam('paint',(-22,s*21,35),(-32,s*32,57),5,1.4,6)
                    beam('steel',(-29,s*31,51),(-36,s*34,64),2.64,1,5)
            if near:
                hub('ink',(0,0,62),18,4,16,Z)
                for j in range(4):
                    face('ink',23,0,48-j*3,7,18+j*3,2.4,.77)
                hub('steel',(0,0,-23),13,7,10,Z)
                hub('ink',(0,0,-28),9,4,8,Z)
                for j in range(4):box('ink',23,-5+j*3.51,.6,4,2,8)
    elif T==4:
        spine('ink',[(-22,16,-7,49,6,7),(0,24,-14,59,6,8),(16,14,-5,45,4,5)],'Cable suit')
        column('paint',[(22,18,1,0,1.12),(48,23,1,0,1.5),(60,18,1,0,1.1)],D(10,8,5),pi/6)
        for s in sides:
            plate('paint',16,14,[(0,37),(s*6,54),(s*36,64),(s*30,37),(s*10,25)],'Gorget')
            if not far:
                plate('white',23,5,[(s*6,40),(s*25,54),(s*31,50),(s*10,32)],'Mark')
                hub('steel',(0,30*s,53),10,17,D(10,6,5),Y)
                band('paint',s*16,10,[(-17,38),(-42,57),(-53,1),(-35,-27)],'Scarf')
                if near:
                    band('white',s*21.21,3,[(-42,44),(-48,4),(-36,-18),(-38,17)],'Blade')
                    for j in range(3):
                        plate('steel',18-j,8,[(s*6,5+7*j),(s*22,11+7*j),(s*20,17+7*j),(s*3,9+7*j)],'Ribs')
                        box('ink',25,15*s,35+j*6,3,7,2)
                    pipe('steel',[(-9,23*s,48),(-20,25*s,28),(-17,20*s,11),(0,17*s,0)],2.25)
                    hub('ink',(0,17*s,0),12,18,10,Y)
        if not far:
            diamond('ink',23,0,40,15,9,7)
            diamond('white',27,0,40,11,4,4)
            face('steel',15,0,0,11,37,12,3)
            if near:
                diamond('paint',22,0,0,6,9,8)
                for j in range(6):face('steel',-23,0,9+j*7,7,18+3*j,5,2)
        if near:
            hub('steel',(0,0,59),13,7,12,Z)
            for s in sides:
                for j in range(3):
                    hub('steel',(24,11*s+s*6*j,48+j*4),2.27,4,7)
                    box('steel',-14,s*17,48-6*j,16.8,14,3.14)
                band('ink',s*20,9,[(-17,18),(-30,9),(-33,-16),(-21,-25),(-15,-3)],'Tasset')
                beam('paint',(-27,s*24,1),(-26,s*24,-18),4.76,2,6)
                pipe('steel',[(9,s*14,12),(11,s*21,20),(8,s*23,38)],2.04,6)
            for j in range(3):box('ink',29,0,35+j*5,3.45,6,2.51)
    elif T==8:
        column('ink',[(-47,10,-4,0,1),(-23,21,-8,0,1),(0,26,0,0,1.23),(42,32,0,0,1.3),(61,19,0,0,1.7)],D(12,8,6),pi/6)
        spine('paint',[(-43,19,18,47,6,5),(-21,38,14,65,8,11),(12,39,11,53,9,11),(27,22,18,34,6,6)],'Munitions bay')
        for j in range(D(4,3,2)):
            z=-13-11*j;r=25-4*j
            hub('paint' if j%2==0 else 'steel',(-4,0,z),r,7,D(12,8,6),Z)
        face('ink',26,0,25,11,37,25,6)
        if not far:
            diamond('white',32,0,25,9,14,4)
            for s in sides:
                hub('steel',(-31,s*22,33),15,26,D(10,7,5))
                hub('ink',(-45,s*22,33),11,8,D(10,7,5))
                if near:
                    rim('white',(-48,22*s,33),11,2.76,4,12)
                    hub('steel',(-48,22*s,33),6,5,10)
                    band('ink',37*s,8,[(-27,45),(-19,53),(15,40),(14,31)],'Cheek')
                    for j in range(4):box('steel',-20+8*j,41*s,46-2.8*j,4,3.65,8)
                    pipe('steel',[(-30,s*22,21),(-28,s*22,0),(-15,s*16,-18)],3.62)
                    for j in range(2):box('white',25,s*20,23+5*j,6,4,3)
            if near:
                beam('steel',(-4,0,-38),(-3,0,-56),10,4,8)
                diamond('ink',34,0,25,5,7,3)
        # Belly scales open towards the paired rotary magazines.
        if not far:
            face('paint',24,0,45,16,56,22,6)
            face('ink',31,0,44,7,37,13,4)
            for s in sides:
                band('paint',s*31,10,[(-26,49),(-12,73),(13,57),(14,32)],'Shoulder helmet')
                plate('paint',24,12,[(s*7,-4),(s*23,0),(s*26,16),(s*7,13)],'Jowl')
                if near:
                    beam('steel',(16,s*27,43),(24,s*34,62),4,2.51,7)
                    beam('white',(14,s*25,53),(-12,s*29,69),3,1.76,6)
                    band('ink',s*35,6,[(-10,57),(-1,62),(9,56),(4,47)],'Inset')
                    hub('steel',(0,s*39,56),4,5,8,Y)
                    pipe('steel',[(19,s*21,8),(30,s*29,13),(31,s*28,34)],2.81)
                    diamond('ink',31,s*18,7,6,6,4)
            if near:
                for j in range(6):
                    box('steel',35,-13+5.2*j,45,4,3.1,9)
                box('white',35.96,0,40,4,15,2.6)
                for j in range(3):face('ink',25-j*4,0,-5-j*8,6,16-j*3,8,2)
                for j in range(3):hub('steel',(19-j*4,0,-7-j*8),4,5,8)
    else:
        spine('ink',[(-47,10,-17,29,6,5),(-13,28,-27,59,11,14),(8,23,-14,54,6,8),(27,8,11,32,5,6)],'Fuselage')
        spine('paint',[(-67,4,0,11,2,2),(-36,26,12,54,9,11),(12,24,28,56,7,7),(33,7,19,34,5,5)],'Cowling')
        if not far:
            spine('white',[(-19,8,48,57,3,3),(10,7,45,58,3,4),(31,4,32,41,2,2)],'Chevron')
            hub('ink',(-48,0,9),13,12,D(12,8,6))
            hub('steel',(-53,0,9),8,7,D(10,6,6))
        for s in sides:
            band('paint',s*19,10,[(-42,32),(-70,87),(-47,73),(-21,46)],'Dorsal')
            if not far:
                beam('white',(-65,s*19,78),(-32,s*19,49),3.4,1.2,6)
                if near:
                    band('steel',s*24,4,[(-45,41),(-55,68),(-37,60),(-27,43)],'Rudder')
                    for j in range(4):box('ink',-41+6*j,s*24,38-2*j,3,6,11)
                    pipe('steel',[(-34,s*13,-4),(-20,s*19,-25),(0,s*17,-14)],3.5)
                    beam('paint',(-9,s*13,-16),(-39,s*22,-48),7,2,6)
            if near:beam('steel',(8,s*18,16),(32,s*7,17),5,2,6)


        if not far:
            # Arrowhead keel and split air intakes
            spine('paint',[(-11,17,-25,3,5,5),(19,13,-16,19,4,5),(32,6,-1,13,3,5)],'Keel')
            plate('white',32,6,[(-9,15),(9,15),(0,-3)],'Chevron')
            if near:
                plate('ink',35,4,[(-6,13),(6,13),(0,4)],'Keel vent')
                beam('steel',(18,0,-16),(34,0,8),5,1.87,6)
                for s in sides:
                    band('ink',s*11,6,[(18,1),(33,20),(7,26),(1,18)],'Intake')
                    pipe('steel',[(16,s*14,0),(23,s*14,7),(31,s*10,18)],2.8)
                    hub('ink',(-7,s*24,40),7,9,8,Y)
                    hub('white',(-7,s*29,40),3.5,3,7,Y)
                hub('steel',(-54,0,9),10,4,12)
                hub('ink',(-58,0,9),7,6,10)
                for j in range(3):face('steel',16-j*5,0,-14-j*4,9,16-j*3,5.4,1)
def fan(x,y,z):
    # Fan bearing is concentric with the moving impeller. Keep visible air
    # between the blade tips and the outer containment band.
    r={3:27,8:28,20:29}[T]
    axis=0 if T==20 else 2
    p=(x,y,z)
    rim('paint',p,r,5 if not far else 7,D(10,9,10),D(18,12,8),axis)
    if not far:
        d=X if axis==0 else Z
        rim('steel',add(p,mul(d,-4.8)),r+.45,5.56,3,D(18,12,8),axis)
        if near:
            for j in range(4):
                a=tau*j/4+pi*.12
                rim('white',add(p,mul(d,4.86)),r+1,5,2.84,3,axis,(a,a+.72))
                rim('ink',p,r+1.4,5,11.7,3,axis,(a+.76,a+1.16))
            for j in range(3):
                a=tau*j/3
                q=(x-6.7,y+cos(a)*(r-2),z+sin(a)*(r-2)) if T==20 else (x+cos(a)*(r-2),y+sin(a)*(r-2),z-6.7)
                beam('steel',add(p,mul(d,-7)),q,2.5,1.6,5)
            hub('ink',add(p,mul(d,-7)),7.6,8,9,d)
            for j in range(8):
                a=tau*j/8
                def at(r,h):
                    return add(p,(h,r*cos(a),r*sin(a)) if axis==0 else (r*cos(a),r*sin(a),h))
                hub('steel',at(r-2,5.6),1.84,4.1,6,d)
                if not j%2:
                    hub('ink',at(r,-2),4.06,8,7,d)
                    hub('white',at(r,-6),2.71,3.84,6,d)
        else:
            if T!=20:hub('ink',add(p,mul(d,-8)),7.6,10,7,d)
def flight():
    x,y,z={3:(-4,58,43),8:(-10,71,62),20:(-17,61,32)}[T]
    for s in sides:
        if T==20:
            band('paint',s*29,12,[(-57,28),(-28,42),(4,42),(15,20)],'Wing')
            # Long aft delta, banked keel and winglet.
            plate('paint',-38,14,[(s*17,40),(s*87,69),(s*68,47),(s*24,33)],'Canard')
            if not far:
                band('ink',s*30,13,[(-25,36),(-14,38),(1,36),(11,22),(-23,21)],'Flap')
                if near:
                    for j in range(4):face('steel',4,s*30,24+j*4,7,12.38,2.61,.85)
                    beam('white',(5,s*26,22),(-20,s*33,42),2.3,1.72,6)
                    for j in range(3):plate('steel',-32,7,[(s*(40+9*j),53+3*j),(s*(48+9*j),55+3*j),(s*(57+9*j),50+3*j),(s*(49+9*j),48+3*j)],'Stiffener')
                beam('white',(-43,s*25,49),(-43,s*87,69),3,2,6)
                beam('steel',(-36,s*19,22),(-36,s*61,32),6,3,7)
                beam('ink',(-36,s*61,32),(-24.2,s*61,32),7,4,8)
                if near:
                    pipe('steel',[(-24,s*27,28),(-37,s*40,34),(-30,s*62,31)],3.51)
                    hub('ink',(-31,s*61,32),11,15,10)
        else:
            beam('ink',(x,s*20,z-21),(x,s*y,z-11.2),8,4,D(8,6,4))
            beam('paint',(x,s*17,z-6),(x,s*(y-23),z-2),10,4,D(8,6,4))
            if near:
                for u in sides:
                    beam('steel',(x+u*9,s*20,z-19),(x+u*3,s*y,z-11),3.65,2.2,6)
                hub('ink',(x,s*(y-26),z-2),6,7,10,Y)
        if not near:
            fan(x,s*y,z)
            shot(5 if T==20 else 12,s*17,29 if T==20 else 19)
    head()
    begin('upper')
    axis=X if T==20 else Z
    hub('ink',(0,0,0),7.5,12,D(10,8,5),axis)
    for j in range(D(5 if T!=8 else 4,4,3)):
        a=tau*j/D(5 if T!=8 else 4,4,3)
        r={3:19.41,8:20.37,20:21.14}[T]-(3 if far else 0)
        shape=[(3,-2),(r-6,-8),(r,-4),(r,2),(6,2)]
        def blade(m,coords,d):
            def v(x,y,h):
                b=x*cos(a)-y*sin(a);g=x*sin(a)+y*cos(a)
                h+=y*.34
                return (h,b,g) if T==20 else (b,g,h)
            loft('Impeller',m,[[v(x,y,h) for x,y in coords] for h in (d-1.1,d+1.1)])
        blade('steel',shape,0)
        if near:blade('white',[(r-5.4,-6.67),(r-.91,-3.7),(r-.84,1.04),(r-4.51,1.08)],1.45)
    if near:
        hub('paint',mul(axis,5),6,6,10,axis)
        hub('white',mul(axis,9),3,3,9,axis)
        begin('foot');fan(0,0,0)
        begin('hand');shot(0,0,0)
    begin('thigh')
    hub('ink',(0,0,0),11,15,D(10,7,5),Y)
    if T==3:
        band('paint',0,14,[(-14,0),(5,3),(9,-30),(-1,-40),(-14,-29)],'Pod')
        if not far:
            face('steel',6,0,-16,7,17,23,3)
            if near:
                for j in range(3):box('ink',9,0,-10-6*j,4,13.1,2.81)
                beam('steel',(-14,0,-4),(-17,0,-28),3,3,6)
                hub('ink',(0,0,-34),8,18,8,Y)
    if T==8:
        column('paint',[(-37,8),(-26,15),(0,14),(6,9)],D(12,8,5))
        if not far:
            hub('ink',(0,0,-25),15.5,6,D(12,7,5),Z)
            hub('steel',(0,0,-7),15.6,5,D(12,7,5),Z)
        if near:
            for j in range(3):
                y=(j-1)*7
                box('ink',13,y,-16,4,3,13)
            hub('ink',(0,0,-34),10,17,10,Y)
            hub('steel',(0,0,-34),6,22,8,Y)
    if T==20:
        spine('paint',[(-34,4,-21,-12,2,2),(-8,13,-36,1,3,8),(15,7,-28,-4,3,4)],'Flask')
        if not far:beam('steel',(-23,0,-6),(1,0,-34),4.77,n=7)
        if near:
            for j in range(4):box('ink',13,0,-10-4.5*j,5,11,2.81)
            hub('ink',(0,0,-32),9,15,8,Y)
    if near:begin('shin')
    lower(0 if near else -34)
def lower(z):
    # Distinct lower profiles occupy the original lower collision sample.
    if T==3:
        beam('steel',(0,0,z+3),(-9,0,z-20),6,4,D(8,5,4))
        spine('ink',[(-30,3,z-25,z-20,1,1),(-9,7,z-27,z-14,3,4),(15,5,z-24,z-19,1,1)],'Skid')
        if near:
            beam('paint',(0,0,z),(9,0,z-22),3,2,6)
            hub('steel',(-9,0,z-19),5,17,8,Y)
            for s in sides:box('paint',-7,6*s,z-22,15,3,6)
    if T==8:
        column('ink',[(z-32,5),(z-21,12),(z-5,14),(z,8)],D(10,7,4))
        hub('paint',(0,0,z-9),15,8,D(10,6,4),Z)
        if near:
            rim('steel',(0,0,z-17),14,4,5,10,2)
            hub('white',(0,0,z-30),7,5,8,Z)
            for s in sides:beam('paint',(0,s*12,z-11),(1,s*8,z-31),3,1.65,5)
    if T==20:
        band('paint',0,12,[(-9,z+2),(9,z+2),(-16,z-35),(-29,z-39)],'Rudder')
        beam('steel',(5,0,z),(-19,0,z-29),3.3,1.65,5)
        if near:
            face('ink',1,0,z-9,7,16,14,4)
            hub('white',(6,0,z-9),4.51,5,8)
            for j in range(3):
                face('steel',-6-4*j,0,z-17-5*j,7,16,5,2)
            for s in sides:
                beam('white',(-3,s*6,z-2),(-22,s*6,z-32),2.53,.46,5)
def shot(x,y,z):
    # Paired sliding launchers, short/round for Hornet and long on Wasp.
    end={3:29,8:23,20:44}[T]
    radius={3:8,8:12,20:7}[T]
    hub('ink',(x+end*.44,y,z),radius,end*1.3,D(10,6,4))
    hub('paint',(x+end*.72,y,z),radius+1,9,D(10,6,4))
    if not far:
        rim('steel',(x+end*1.13,y,z),radius-.5,3,5,D(12,7,5))
    if near:
        hub('ink',(x+end*1.13,y,z),radius-3,4,10)
        for k in range(3 if T==8 else 1):
            a=tau*k/3
            hub('eye',(x+end*1.19,y+cos(a)*(4 if T==8 else 0),z+sin(a)*(4 if T==8 else 0)),2.8,4,7)
        if T==20:
            for s in sides:beam('steel',(x+13,y+s*7,z),(x+50,y+s*7,z),2.12,1.72,6)
        else:
            for s in sides:box('steel',x+6,y+s*radius,z,12,4,6)


def reaper():
    head()
    begin('thigh')
    hub('ink',(0,0,0),10,18,D(10,7,5),Y)
    beam('ink',(0,0,0),(0,0,-40),10,7,D(10,7,5))
    band('paint',0,17,[(-10,-6),(8,-5),(11,-23),(1,-36),(-9,-30)],'Cuisses')
    if near:
        beam('steel',(-10,0,-7),(-8,0,-35),3,2,7)
        face('steel',9,0,-14,7,19,7,2)
        for j in range(3):box('ink',11,0,-18-j*4,4,14,2)
        for s in sides:
            band('ink',9*s,3,[(-7,-9),(5,-15),(7,-27),(-6,-24)],'Web')
            hub('steel',(0,11*s,-19),3,4,6,Y)
        for s in sides:
            beam('steel',(7,7*s,-20),(6,10*s,-37),2.1,1.46,6)
            hub('ink',(0,s*10,-5),5.71,4.31,8,Y)
            hub('steel',(0,s*12,-5),3.25,3.63,6,Y)
        begin('shin')
    z=0 if near else -40
    hub('ink',(0,0,z),9,22,D(12,7,5),Y)
    beam('ink',(0,0,z),(-1,0,z-42),8,6,D(9,6,4))
    band('paint',0,16,[(-5,z+5),(14,z+9),(11,z-17),(2,z-40),(-4,z-32)],'Greave')
    if not far:
        face('steel',13,0,z,5,14,13,4)
        if near:
            diamond('ink',16,0,z,5,6,3)
            for s in sides:
                beam('steel',(-6,5*s,z-7),(-7,5*s,z-36),2.4,2.8,6)
            for j in range(3):box('ink',10-j,0,z-11-5*j,5,17-j*2,3)
            begin('foot')
    z=0 if near else -75
    spine('ink',[(-12,7,z-10,z+3,2,3),(1,10,z-10,z+7,4,3),(23,7,z-10,z-2,2,2)],'Sole')
    if not far:
        band('paint',0,16,[(-2,z+4),(11,z+6),(22,z-2),(16,z-5),(2,z-3)],'Toe')
    if near:
        hub('steel',(0,0,z),6,21,10,Y)
        for j in range(3):box('steel',4+j*5,0,z+5-j*2,3,14,2.6)
    begin('upper')
    hub('ink',(0,0,0),13,22,D(12,7,5),Y)
    beam('ink',(0,0,0),(0,0,-29),8,6,D(8,6,4))
    band('paint',0,23,[(-23,19),(1,14),(11,6),(12,-8),(-9,-16)],'Spike')
    if not far:
        band('steel',0,20,[(-20,14),(-32,24),(-8,16),(4,9)],'Tip')
        if near:
            for s in sides:
                hub('ink',(0,s*12,0),8,4,10,Y)
                hub('steel',(0,s*14,0),5,3,8,Y)
                hub('paint',(0,s*16,0),2,2,6,Y)
            for j in range(3):box('steel',8,0,-15-j*4,6,13,3)
            for s in sides:
                band('steel',s*12.7,3,[(-22,15),(2,11),(6,8),(-10,9)],'Spike')
                beam('ink',(-9,s*8,-7),(-5,s*7,-27),3,2,6)
                hub('ink',(0,s*7,-27),6,7,9,Y)
            begin('hand')
    offsetstart=len(current)
    hub('ink',(0,0,0),9,19,D(10,7,4),Y)
    band('paint',0,16,[(-7,1),(10,-3),(16,-21),(2,-29),(-10,-13)],'Glove')
    hub('ink',(3,0,-26),9,13,D(10,7,4),Y)
    # Scythe has a black fuller, bright edge and reversed point.
    band('steel',0,7,[(10,2),(22,-13),(24,-45),(12,-70),(9,-20)],'Scythe',.8)
    if not far:
        for s in sides:
            band('ink',s*4.4,3,[(14,-10),(19,-21),(20,-44),(13,-57)],'Fuller')
            if near:beam('eye',(15,5*s,-14),(16,5*s,-43),1.27,.71,5)
        if near:
            for j in range(3):hub('steel',(2-j*3,0,-24-j*2),4,18,7,Y)
            beam('steel',(-7,0,0),(-13,0,-24),4,2,6)
            for s in sides:
                hub('steel',(0,s*10,0),6,4,10,Y)
                hub('ink',(0,s*12,0),4,3,8,Y)
                pipe('ink',[(12,s*5,-11),(6,s*9,-5),(0,s*9,-5)],2.16)
                band('paint',s*4.51,3.41,[(9.74,-14),(13,-18),(13,-56),(9.74,-42)],'Tang')
                beam('white',(22,s*3,-18),(23,s*3,-42),1.4,1.23,5)
            for j in range(3):box('steel',5-j*3,0,-28,2.36,15,6)
            for j in range(3):face('steel',11+j,0,-10-4*j,6,15,3,1)
            band('ink',0,7,[(-18,-4),(-15,-7),(-7,-13),(-11,-4)],'Counterweight')
    if not near:current[offsetstart:]=posed(current[offsetstart:],(0,0,-29),(55,0,0))
def finish(name):
    # Reduce section count based on distance before writing to disk.
    k=asset(T,L,name)
    sec=models[k]
    def pick(m):
        if far:
            if name=='torso':
                if m in ('ink','paint','eye'):return m
                return 'paint'
            return 'ink' if m=='ink' else 'paint'
        if mid:
            if name=='torso':
                if m in ('paint','ink','eye','white'):return m
                return 'steel'
            return 'steel' if m=='white' else m
        return m
    models[k]=[(l,pick(m),v,f) for l,m,v,f in sec]
def build():
    global T,L,near,mid,far,low
    models.clear()
    for T in NAMES:
        for L in (0,1,2):
            near,mid,far=L==0,L==1,L==2
            low=far
            body()
            if T==4:reaper()
            else:flight()
            for name in set(mapping[:5 if L else 12]):finish(name)
def metrics():
    for t in NAMES:
        for n in range(3):
            count=sec=0
            for m in mapping[:5 if n else 12]:
                v=models[asset(t,n,m)]
                count+=len(list(tris(v)))
                sec+=len({p[1] for p in v})
            print(t,n,count,sec)
if __name__=='__main__':build();write();metrics()
