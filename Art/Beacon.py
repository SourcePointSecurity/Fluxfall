"""Beacon, Titan of the breakwater. +X faces approach."""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
POR=OUT.parent/'Portraits'

palette=dict(ink='091829',night='1d3a54',salt='e9e0bf',steel='7793a3',amber='fba330',
             copper='b8693e',jade='369085',pulse='ff355c')
def colors(i):return palette
def themeof(key):return 0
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


O=(0,0,0)
P={'hull':(0,0,85),'leg':(0,22,85),'arm':(0,69,129),'fist':(36,0,-47),'lamp':(5,68,183),'lens':(38,0,0)}
def stripe(x,y,z,n,s=1,m='amber',w=2.2,h=6.9,k=2):
    for j in range(n):
        u=y+s*(j-(n-1)/2)*w*1.71
        plate(m,x,.91,[(u+s*j0,z+a)for j0,a in ((-w*.5,-h*.5),(w*.5,-h*.5),(w*.5+k,h*.5),(-w*.5+k,h*.5))],'Caution')
def lug(x,y,z,r=.9,m='steel'):hub(m,(x,y,z),r,1.31,6,label='Hex')
def rings(p,n,r,d,z=0,col='steel'):
    for j in range(n):
        t=tau*j/n+z
        lug(*add(p,(0,r*cos(t),r*sin(t))),d,col)
def hull():
    part('beacon_hull',P['hull'])
    # Layered prow, sacrifical ice shoe, winch room, storm lantern and crown.
    spine('night',[(-38,24,83,140,6,9),(-32,38,76,149,9,13),(4,43,72,151,12,14),(24,37,81,147,11,9),(34,21,95,131,7,6)],'Pressure hull')
    column('ink',[(72,27,0,0,1.16),(84,26,0,0,1.36),(108,35,0,0,1.11)],14,tag='Bilge')
    face('steel',22,0,88,12,47,18,6,'Keel')
    for s in sides:
        def cheek(m,x,d,pts,tag):
            plate(m,x,d,[(y*s,z)for y,z in pts],tag,.86)
        cheek('jade',23,13,[(13,94),(25,91),(41,106),(47,136),(23,144)],'Fender')
        cheek('salt',31,10,[(1,114),(8,138),(41,149),(42,132),(24,116),(4,106)],'Prow')
        cheek('night',35,4.25,[(5,114),(8,120),(41,140),(40,132),(24,118)],'Plimsoll line')
        cheek('amber',36.4,2.4,[(6,115),(8,119),(37,136),(36,132)],'Livery')
        cheek('steel',26,11,[(9,90),(28,93),(39,109),(32,117),(11,104)],'Rubbing strake')
        for j in range(3):
            cheek('ink',32,1.8,[(17+3*j,95+5*j),(27+3*j,99+5*j),(28+3*j,102+5*j),(17+3*j,98+5*j)],'Drain')
        for y,z in ((14,132),(30,139),(36,130),(11,115),(31,105)):
            lug(36.3 if z>112 else 32,y*s,z,1.41)
        # Working gangway and guarded headlight trunnion, no single-sided faces.
        side('ink',0,46*s,129,31,20,30,8,'Ballast box')
        hub('copper',(0,52*s,129),13.72,12,12,Y)
        hub('steel',(0,57*s,129),9.69,19,12,Y)
        hub('jade',(0,53*s,129),12.68,2.51,12,Y)
        side('copper',-12,s*41,140,23,12,30,5,'Lift motor')
        box('night',-8,s*42,151,35,21,12)
        box('steel',-8,s*40,157,36,23,3)
        for j in range(3):
            box('amber',9.76,s*(35+j*5),151.5,1.12,3,8)
        beam('night',(-16,s*37,149),(-7,s*67,182),8,11,9,'Outrigger')
        beam('amber',(-16,s*43,151),(-11,s*54,166),8.32,9.7,8,'Boot')
        beam('steel',(-10,s*54,166),(-7,s*68,183),6,7,8,'Strut')
        pipe('jade',[(-26,25*s,144),(-24,41*s,150),(-18,49*s,169),(-8,64*s,183)],2.66)
        # Pressure relief bells, visible from the rear.
        hub('ink',(-34,s*19,117),12.61,10,12)
        rim('steel',(-39,s*19,117),12.12,2.45,2.86,16)
        for j in range(-2,3):
            box('jade',-39.37,19*s,117+3.42*j,1.32,20.3-1.72*abs(j),1.67,'Grating')
        pipe('copper',[(-13,37*s,113),(-23,40*s,113),(-30,39*s,103),(-37,22*s,95),(-19,18*s,88)],2.1)
        side('amber',-36,s*12,139,7.33,19,8.44,2,'Refuge')
    face('ink',33,0,106,10,19,35,5,'Mooring lock')
    face('copper',37,0,106,4,14,31,6)
    # Embossed anchor and rescue flukes.
    rim('salt',(39.6,0,115),4.28,1.71,2.31,12,label='Anchor eye')
    box('salt',39.65,0,105,1.96,2.36,17.34)
    box('salt',39.72,0,109,2.07,12.13,1.83)
    for s in sides:
        plate('salt',39.61,2.14,[(s*y,z) for y,z in ((0,95),(7.21,98),(7.21,102),(0,98))],'Anchor')
        plate('salt',39.67,2.21,[(s*4,102),(s*9,104),(s*9,99)],'Fluke')
    # Gallery and pilot light. Its angular eyebrows leave the center clear from ground level.
    column('steel',[(132,22),(146,27),(151,22),(178,19),(185,22)],12,tag='Watch house')
    column('ink',[(147,26),(154,25),(174,22),(181,23)],14)
    column('salt',[(177,22),(183,24),(188,20)],14)
    column('copper',[(186,24),(190,21),(198,7),(199,4)],14,tag='Lantern roof')
    hub('amber',(0,0,200),4,8,9,Z)
    for j in range(9):
        sector((j+2)*tau/12)
        beam('jade',(24,0,149),(21.7,0,179),2.42,1.77,6,'Mullion')
        beam('copper',(23,0,180),(21,0,187),2.63,1.84,6,'Cap')
    sector()
    oculus('ink',(0,0,168),[(3,17),(17,21),(25,19)],14,'Pilot')
    rim('amber',(24,0,168),18.8,3.4,5,16)
    rim('copper',(26.35,0,168),16.9,2.8,3.61,16)
    oculus('pulse',(25,0,168),[(-1,12),(3,13.6),(6,10.1),(7,4.6)],16,'Crit')
    rim('ink',(29.51,0,168),9.41,1.46,4,16)
    # Vertical aiming slit. The pilot reads differently from the paired annuli.
    plate('ink',31,4,[(-1.7,158),(1.7,158),(4.3,168),(1.7,178),(-1.7,178),(-4.3,168)],'Pilot pupil',.78)
    face('pulse',33.16,0,168,1.65,2.38,11.85,.89,'Reticle')
    for s in sides:
        plate('night',30.15,3.38,[(s*y,z)for y,z in ((0,177),(15,180),(13,184),(0,182))],'Sun shield')
        plate('amber',31.59,1.26,[(s*y,z)for y,z in ((1,178),(12,180),(14,182),(1,180))],'Brow')
        beam('copper',(-5,23*s,178),(-5,25*s,189),1.18,1.05,6)
        pipe('steel',[(-22,4*s,187),(-16,18*s,187),(-5,24*s,187),(9,24*s,187),(16,19*s,185)],1.03)
        beam('steel',(9,23*s,184),(9,24*s,189),1,1.2,6)
    rings((26.57,0,168),8,17.24,1.25,.38,'salt')
    for s in sides:
        plate('salt',24,8,[(s*1,185),(s*20,183),(s*22,191),(s*1,189)],'Rain hood',.91)
        side('night',-21,s*18,167,12.15,8.34,35,3,'Whistle')
        hub('amber',(-21,s*18,180),6.31,8.34,10,Z)
        hub('steel',(-21,s*18,189),5.83,12.48,10,Z)
        hub('ink',(-21,s*18,195),4.11,1.37,10,Z)
    # Salvage number 05. Slanted transverse grille and recessed maintenance panel.
    face('steel',-39.14,0,98,4.29,19,24,4,'Hatch')
    face('ink',-41.13,0,98,2.11,15,20,3,'Registry')
    for a,z in enumerate([104,98,92]):
        box('amber',-42.63,0,z,1.29,8.48,2.19)
    for s in sides:
        box('amber',-42.57,s*3.28,98-s*3,1.19,2.18,5.77)
        for z in (104,92):lug(-41.36,s*7.56,z,1.18)
        pipe('steel',[(-31,s*27,127),(-41,s*28,111),(-42,s*26,96),(-37,s*12,86),(-27,s*6,82)],1.57)
        for j in range(3):
            beam('copper',(-40.63,s*28,107-j*3.81),(-40.81,s*27.61,105.43-j*3.81),2.16,n=7)
        pipe('jade',[(7,s*35,128),(12,s*45,132),(9,s*55,133)],2.62)
    box('ink',27,0,141.47,11,33,8)
    stripe(32.41,0,141,6)


def leg():
    part('beacon_leg')
    hub('ink',O,15,32,12,Y)
    hub('steel',(0,0,-10),14,23,10,Z)
    column('night',[(-66,17),(-44,13),(-32,16),(-20,13),(-10,14)],10,tag='Strut')
    for s in sides:
        side('jade',-6,12*s,-45,13.65,8.71,40,2)
        hub('ink',(0,15*s,-30),9.48,4.62,10,Y)
        hub('amber',(0,17*s,-30),6.31,2.43,10,Y)
        hub('steel',(0,18*s,-30),3.41,1.45,6,Y)
        beam('copper',(-17,6*s,-23),(-16,s*6,-52),3.74,3.22,8)
        beam('steel',(-16,s*6,-52),(-16,s*6,-66.17),2.3,2.4,7)
    face('steel',13,0,-31,16,29,21,6)
    face('ink',21,0,-31,3,22,14,5)
    stripe(22.5,0,-31,4)
    plate('salt',13,8,[(-13,-43),(13,-43),(11,-57),(0,-62),(-11,-57)],'Ice shield',.91)
    for s in sides:
        for z in (-45,-55):
            lug(17,s*8,z,.98,'copper')
        pipe('copper',[(1,s*13,-17),(-10,s*15,-18),(-18,s*14,-26),(-18,s*7,-38)],1.67)
    for j in range(3):
        face('night',17,0,-47-3.6*j,1.34,17-3*j,1.79)
    spine('night',[(-24,12,-82,-66,2,2),(-9,18,-82,-60,4,5),(14,18,-82,-62,4,5),(30,13,-81,-71,2,3)],'Boot')
    crown('ink',3,0,-81.7,52,36,4.41,6,'Vulcanized sole')
    for j in range(5):
        box('steel',-17+10*j,0,-83.31,7.75,33,3.38,'Grouser')
    spine('amber',[(15,16,-77,-64,4,3),(24,16,-79,-66,3,4),(32,13,-78,-70,3,2)],'Toe')
    for s in sides:
        side('steel',0,17*s,-71,27,3.11,11,2)
        for j in range(2):hub('copper',(-7+14*j,18.31*s,-71),2.6,1.08,6,Y)
def arm():
    part('beacon_arm')
    hub('ink',O,17.68,33,14,Y)
    side('night',10,0,-16.6,31,30.55,43.3,6,'Crank')
    band('copper',0,29,[(-9,3),(7,12),(30,-17),(40,-46),(22,-61),(-8,-22)],'Forging')
    for s in sides:
        hub('steel',(0,16*s,0),15.38,3.39,12,Y)
        hub('amber',(0,17.99*s,0),12.11,2.28,12,Y)
        hub('ink',(0,19*s,0),8.45,1.66,10,Y)
        hub('jade',(0,19.44*s,0),5.32,1.03,6,Y)
        beam('night',(1,14*s,-12),(34,14*s,-47),5.23,4.53,7,'Rigging')
        beam('steel',(3,14*s,-14),(18,14*s,-30),5.41,5.12,7)
        band('salt',s*15.39,4.23,[(-11,-7),(-1,14),(14,11),(23,-13),(8,-22)],'Storm guard')
        pipe('copper',[(-7,s*10,-8),(-8,s*12,-27),(9,s*12,-56),(31,s*9,-62)],2.86)
    face('jade',18,0,-4,11,23,21,4,'Capstan')
    face('ink',24,0,-4,2,20,15,2,'Throttle')
    for j in range(4):
        box('steel',25.23,0,.81-3.17*j,1.16,15.78,1.62,'Intake')
    for s in sides:
        pipe('copper',[(3,s*9,9),(18,s*9,7),(23,s*10,3)],1.71)
        beam('steel',(18,s*9,-12),(29,s*11,-33),2.5,2.16,7,'Guide rod')
        beam('amber',(18,s*9,-12),(23,s*10,-22),3.77,3.17,7,'Bumper')
        for z in (-40,-56):lug(55.45,s*9,z,1.16,'copper')
    # Upper arm sockets point into the piledriver's rod tunnel.
    side('night',36,0,-48,36,35.4,32,5,'Ram casing')
    hub('steel',(36,0,-34),15.41,8,14,Z)
    hub('jade',(36,0,-30),12.46,5.15,12,Z)
    hub('ink',(36,0,-27),9.21,3.14,12,Z)
    hub('amber',(36,0,-25),5.67,2.54,8,Z)
    rim('copper',(36,0,-63),18.27,4.54,6.1,12,2)
    for s in sides:
        hub('ink',(37,s*17,-48),10.78,3.75,12,Y)
        hub('steel',(37,s*19,-48),8.17,1.83,10,Y)
        hub('copper',(37,s*19.07,-48),4.89,1.82,6,Y)
        for k in range(3):box('amber',26.14,17.5*s,-41.24-5.5*k,3.39,1.76,3.5)
    face('salt',53,0,-48,5,27,25,4,'Striping')
    face('ink',55.37,0,-48,2.4,21.16,15.42,3)
    stripe(56.42,0,-48,4,1,'amber',2.46,10)
    part('beacon_fist')
    hub('ink',O,8,40,12,Z)
    hub('steel',(0,0,-13),11.71,33.33,14,Z)
    for j in range(3):
        hub('jade',(0,0,-7.1-6.34*j),12.37,2.73,12,Z)
    column('night',[(-44,15),(-41,19),(-29,19),(-24,14)],12,pi/12,'Hammer')
    hub('amber',(0,0,-37),19.25,4.44,12,Z)
    hub('ink',(0,0,-43),15.13,4.14,12,Z)
    rim('steel',(0,0,-45),13.92,3.43,3.52,12,2)
    hub('amber',(0,0,-45.1),8.12,2.53,8,Z)
    for j in range(3):box('ink',-4+j*4,0,-46.51,1.65,9.34,.97,'Die')
    for k in range(8):
        sector(k*tau/8)
        side('copper',16.95,0,-36,5.1,7.41,19.2,2)
        lug(19.2,0,-34.3,1.41)
    sector()
def lamp():
    part('beacon_lamp')
    oculus('night',O,[(-15,13),(-9,20),(1,24),(23,26),(31,23)],18,'Weather drum')
    oculus('jade',O,[(-16,9),(-14.1,15),(-10.13,20)],14,'Counterweight')
    rim('amber',(-9,0,0),21.04,4.71,4.42,16)
    rim('steel',(9,0,0),25.51,4.17,3.33,16)
    rim('copper',(27,0,0),27.83,7.73,6.17,20)
    rim('ink',(32,0,0),26.39,7.93,6.13,20)
    rim('salt',(31,0,0),28.74,2.91,5.22,20)
    hub('ink',(29,0,0),20,6,16)
    for k in range(10):
        a=tau*k/10
        radial('salt',4.14,23.91,a,0,11.21,2.14,4.32,'Rib')
        radial('amber',18.46,25.13,a,0,12,2.49,5.11,'Baffle')
        radial('ink',27.51,27.29,a,0,5.41,2.42,3.71,'Latch')
    for k in range(8):
        radial('steel',-7.5,20.42,k*tau/8+.15,0,6.25,2.36,4.1,'Crown')
    hub('ink',(-16,0,0),10.22,5,10)
    for j in range(-1,2):
        box('amber',-18.61,0,j*4.23,1.63,13.71,2.1)
    part('beacon_lens')
    oculus('ink',O,[(-9,15),(-5,20),(-1,24),(3.5,24)],22,'Carrier')
    rim('jade',(2,0,0),25.32,4.12,5.17,20)
    rim('amber',(4.57,0,0),24.44,3.97,4.03,20)
    # Stepped glass annuli share a glowing base. Two shutters cast broad rotating breaks.
    oculus('pulse',O,[(1,19),(7,20),(9,18),(10,12),(13.8,6)],24,'Beacon')
    rim('steel',(7.76,0,0),21.29,1.9,4.13,20)
    rim('night',(8.1,0,0),16.81,1.63,3.91,20)
    rim('jade',(10.4,0,0),12.51,1.21,3.47,18)
    rim('ink',(12.2,0,0),8.61,1.46,2.71,16)
    for s in sides:
        plate('night',9.06,6.41,[(s*y,s*z)for y,z in ((6,-1),(17,-4),(24,-3),(24,4),(14,3))],'Eclipse',.84)
        plate('salt',12,1.88,[(s*y,s*z)for y,z in ((10,0),(22,-2),(22,2))],'Pointer')
        lug(12.63,s*18,0,1.47,'copper')
        for j in range(3):
            radial('salt',5.54,22.42,radians((64+13*j)*s),0,3.72,3.63,2.22,'Index')
def build():
    models.clear()
    hull();arm();leg();lamp()
if __name__=='__main__':
    build();write()
    print('Assembled',sum(sum(1 for row in tris(items))*(1 if k=='beacon_hull' else 2)for k,items in models.items()))

