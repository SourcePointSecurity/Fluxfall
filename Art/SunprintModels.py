"""Sunprint and Ramjet. Original operator models in cm. Core loft helpers shared with Firefly."""
from pathlib import Path
from math import pi,tau,cos,sin,sqrt,radians
import sys
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
POR=OUT.parent/'Portraits'
roster=('Suri','Kest')
joints=('body','head','upper_l','lower_l','hand_l','upper_r','lower_r','hand_r','panel_l','panel_r','device','waist','thigh_l','shin_l','boot_l','thigh_r','shin_r','boot_r')
def key(i,j):
    name=roster[i].lower()
    return 'deck_'+name if j==0 else name+'_'+joints[j]
def themeof(name):return int('kest' in name)
def colors(i):
    shared=dict(ink='08111f',dark='182235',silver='d4deeb',glass='071734',light='fff4d6',
                porcelain='f4eddf',steel='65778b',shell='334154')
    if not i:
        return dict(shared,main='087775',glaze='16465a',silk='163349',edge='26ddbf',sky='a5ffee',
                    gold='dfa541',metal='b17430',warm='ffbd37',lamp='72fff3')
    return dict(shared,main='d0331c',glaze='892238',silk='202c4c',edge='fa5120',sky='76e8ff',
                gold='efa54e',metal='ba5530',warm='ff7f2d',lamp='a0f4ff')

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
    def safe(f):
        # The shell uses a few re-entrant inset corners. Pick a valid fan
        # origin on the finished contour rather than cutting across a notch.
        if len(f)<=4:return f
        for j in range(len(f)):
            p=f[j:]+f[:j]
            n=[cross(sub(pts[p[k]],pts[p[0]]),sub(pts[p[k+1]],pts[p[0]])) for k in range(1,len(p)-1)]
            if all(dot(t,n[0])>0 for t in n):return p
        raise ValueError(label)
    current.append((label,mat,pts,[safe(f if vol>0 else f[::-1]) for f in faces]))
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
            coords=' '.join(format(v,'.4f').rstrip('0').rstrip('.') if abs(v)>=.00005 else '0' for v in a+b+c)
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

def seal(i,p,r,side=1):
    """An eclipsing iris and a pair of braking chevrons. Also cast on the weapon pin."""
    x,y,z=p
    def fq(color,dx,depth,rows,label):
        plate(color,x+side*r*dx,r*depth,[(y+r*U,z+r*V) for U,V in rows],label)
    if not i:
        rim('gold',p,.925*r,.138*r,.11*r,24,0,label='Corona')
        for s in sides:
            for t in sides:fq('lamp',.051,.18,[(s*.08,.7*t),(s*.91,0),(s*.43,0)],'Eclipse')
        jewel('light',(x+.068*side*r,y,z),.23*r,.34*r,.16*r,6,'Sun')
    else:
        for j in range(2):
            for s in sides:
                fq('lamp' if j==0 else 'edge',.03,.21,[(s*a,b-.74*j) for a,b in [(0,.96),(.97,.44),(.74,.05),(0,.46)]],'Brake')
        fq('light',.05,.16,[(0,-.94),(.18,-.57),(-.18,-.57)],'Heat')

def pin(i):
    part(roster[i].lower())
    box('dark',-6.68,-3.67,3.15,1.61,5.61,3.19,'Receiver key')
    face('gold' if not i else 'steel',-7.43,-4.56,3.15,.42,5.17,4.9,1.14,'Gasket')
    face('glaze' if not i else 'main',-7.7,-4.56,3.15,.33,4.92,4.56,1.04,'Enamel')
    face('ink',-7.83,-4.56,3.15,.24,4.48,4.19,1.09,'Inlay')
    seal(i,(-8.06,-4.56,3.15),1.87,-1)
    for s in sides:
        for t in sides:
            hub('silver',(-7.94,-4.56+s*2,3.15+t*1.52),.125,.26,6,X,'Rivet')

def eclipse():
    """The cartographer wears a sun-shaped veil. Twin offset slit lenses share an aperture."""
    part(key(0,1))
    sculpt('silk',[(-2,0,0,7,7,.9),(3,0,0,12,12,.78),(10,-3,0,15,14,.83),
        (20,-4,0,15,14,.83),(27,-3,0,11,11,.82),(29,-4,0,7,8,.8)],24,'Floating hood')
    sculpt('main',[(5,-8,0,10,13,.86),(15,-3,0,14.8,15.5,.89),(22,-3,0,14.3,15,.93),
        (27,-3,0,11.9,12.4,.95),(29,-4,0,9,9,.95),(30,-4,0,3,4,.96)],24,'Turquoise crown')
    sculpt('glass',[(1,9,0,4,5,.74),(5,8,0,8,11,.73),(12,6,0,12,14.5,.72),
        (18,5,0,12,15,.74),(23,4,0,10,12,.75)],28,'Sunshade')
    # The central gold keel pinches into a pointed chin like the shadow of a sundial.
    spine('gold',[(9,6,-.3,11,1,1),(16,4,.12,10,1,1),(19.8,1.3,3.9,8,.46,.52)],'Chin keel')
    plate('porcelain',18.2,3.2,[(-5,10),(-.9,.7),(.9,.7),(5,10),(0,12)],'Chin guard',.82)
    plate('metal',20,1,[(-1.65,9),(0,2.46),(1.65,9)],'Gnomon',.7)
    for s in sides:
        wrap('porcelain',20.7,5.3,s,[(.4,4),(6,1.84),(12.9,5),(16,13),(13,16),(1.4,12)],'Mask',.9,.39)
        wrap('main',23.33,.87,s,[(1.3,9),(4,6.6),(11,7.35),(14.6,11),(10.5,13)],'Lacquer line',.87,.395)
        for n in range(3):
            u=5+1.95*n
            wrap('gold',23.49,.54,s,[(u,5.41),(u+.52,5.6),(u+1.22,3.76),(u+.73,3.6)],'Gilded stitch',.9,.41)
        wrap('gold',20.8,3.96,s,[(.34,10),(.83,17),(6.3,20.12),(17.15,18.57),(14.31,11),(6.45,8.42)],'Eye bezel',.93,.352)
        wrap('ink',22.49,1.31,s,[(.74,10.44),(1.21,16.45),(6.36,19.61),(16.43,18),(13.83,11.26),(6.25,8.96)],'Optical glass',.96,.352)
        wrap('glaze',23.26,.42,s,[(2.1,15.7),(6.4,18.67),(13.84,17.46),(10.1,16.1),(5.12,15.65)],'Horizon reflection',.97,.35)
        wrap('edge',23.31,.58,s,[(2.3,13.45),(6.26,15.09),(15.63,17.23),(11.4,13.04),(6.64,11.11)],'Long iris',.95,.351)
        wrap('lamp',23.62,.57,s,[(2.78,13.39),(6.18,14.73),(14.27,16.32),(10.38,13.33),(6.71,11.74)],'Light slit',.98,.35)
        wrap('light',24.01,.36,s,[(5.51,14.22),(7.36,15.57),(8.61,13.44),(6.62,12.37)],'Highlight',.89,.35)
        wrap('porcelain',19.35,6.08,s,[(0,13.24),(16.94,18.34),(14.31,23.85),(4.81,27.11),(0,25.3)],'Brow ridge',.91,.415)
        wrap('gold',22.54,.77,s,[(0,13.88),(16.04,18.61),(15.59,19.72),(1.28,15.93)],'Brow rim',.95,.407)
        wrap('main',22.1,1.24,s,[(3.01,17.74),(8.85,20.55),(12.89,21.18),(7.91,23.19),(2.07,23.71)],'Brow enamel',.95,.41)
        for k in range(3):
            wrap('metal',22.91,.37,s,[(3+1.94*k,23.51-.35*k),(3.7+1.94*k,23.4-.35*k),
                                      (4.67+1.94*k,21-.35*k),(4.13+1.94*k,21.07-.35*k)],'Calibration',.92,.41)
        # Separate pivot points, knurled barrels and trailing braid hold the optic.
        for v,r,d,c in [(14.44,6.96,4.74,'dark'),(16.2,6.1,3.9,'gold'),(18.12,4.86,1.27,'glaze'),
                        (19.01,3.67,1.24,'main'),(19.8,2.6,1.01,'warm'),(20.4,1.34,.6,'lamp')]:
            hub(c,(-2,s*v,12.38),r,d,14,Y,'Focus knob')
        band('gold',s*14.44,2.6,[(-14,11),(-4,14),(-5,8),(-16,2.5)],'Weave')
        cable('edge',s,[(-3,15.81,12),(-11,13.95,11),(-20,9,9),(-21,6,5),(-15,4,1)],1.09)
        band('porcelain',s*13.52,3.74,[(-19,20),(-10,14),(-2,18),(3,22),(-13,27)],'Solar rim')
        cable('metal',s,[(-2,16,14),(-9,15.64,22),(-9,12.11,26),(-6,5.6,29.18)],.73)
    plate('gold',21.6,2.62,[(0,14.24),(4.36,22),(0,31.6),(-4.36,22)],'Sight',.85)
    jewel('main',(23,0,22),2.93,5.53,1.96,4,'Meridian')
    jewel('lamp',(24,0,22),1.69,3.83,1.18,4,'Sun bead')
    shine('light',24.65,0,22,1.76,4,0,.34)
    for k in range(4):
        band('glaze',0,4.29,[(-16+4*k,25.1),(-14+4*k,26.39),(-11+4*k,30.1),(-14+4*k,29.41)],'Crown rib')
    rim('gold',(-3,0,29.52),5.34,1.03,1.47,18,2,label='Pole index')
    hub('edge',(-3,0,30.23),2.71,.44,16,Z,'Azimuth dot')

    # A single brass magnifier turns on the right-hand bearing. The slit remains visible through it.
    sector(radians(20.4))
    for x,r,w,d,c in [(23.03,6.27,1.47,1.99,'glaze'),(24.11,6.31,.69,1.12,'gold'),(24.17,5.54,.48,.97,'edge')]:
        rim(c,(x,0,13.91),r,w,d,24,0,label='Optical ring')
    for k in range(6):
        a=k*tau/6
        hub('light',(24.89,5.91*cos(a),13.91+5.91*sin(a)),.31,.42,6,X,'Lens fixing')
    arc('warm',(24.83,0,13.91),6.94,.59,.83,8,108,222,0,'Calibration mark')
    sector()
    pipe('gold',[(17.81,13.12,13.6),(12.44,17,13.3),(5.51,18.83,12.91),(-1,18.81,12.81)],.89,8,'Lens hinge')
    hub('metal',(17.31,13.71,13.61),1.44,2.82,8,X,'Lens latch')
    for s in sides:
        cable('gold',s,[(1,17,9.31),(1.61,17.62,7.14),(2.43,17.71,5.61)],.47)
        jewel('gold',(2.41,17.71*s,3.41),1.87,3.13,1.7,4,'Pendulum case')
        jewel('edge',(3.39,17.71*s,3.41),1.14,2.71,.87,4,'Pendulum')
        jewel('lamp',(3.87,17.71*s,3.41),.63,1.89,.47,4,'Centre light')

def intake(i,p,r,n=12,face_dir=1,reverse=False):
    """A scalloped fan. Separate swept blades and an outer retaining cage."""
    x,y,z=p
    def blade(a):
        def v(u,q):return y+r*q*cos(a+u),z+r*q*sin(a+u)
        sg=(-1 if reverse else 1)*pi/n
        return [v(-sg*.74,.28),v(.18*sg,.31),v(1.26*sg,.96),v(-.18*sg,.97)]
    hub('dark',p,r,r*.31,n*2,X,'Pump drum')
    rim('metal' if i else 'gold',(x+face_dir*r*.15,y,z),r*.99,r*.083,r*.31,n*2,0,label='Retaining ring')
    for j in range(n):
        a=j*tau/n
        plate(('steel','silver')[j%2] if i else ('glaze','main')[j%2],x+face_dir*r*.19,r*.101,blade(a),'Fan blade',.86)
    hub('ink',(x+face_dir*r*.21,y,z),r*.41,r*.18,n,X,'Fan boss')
    hub('warm' if i else 'edge',(x+face_dir*r*.33,y,z),r*.33,r*.14,n,X,'Fan collar')
    hub('lamp',(x+face_dir*r*.4,y,z),r*.21,r*.067,n,X,'Fan centre')

def rescuer():
    """A swept shell, ice shield and a split respirator big enough for a pressure seal."""
    part(key(1,1))
    sculpt('ink',[(-1.7,0,0,9,8,.73),(4,0,0,14,13,.68),(15,-1,0,16,15.7,.72),
         (22,-3,0,13,13,.83),(27,-4,0,7,7,.9)],24,'Helmet liner')
    sculpt('main',[(3,-9,0,11,13,.68),(11,-5,0,16,16.7,.76),(20,-4,0,15.6,17.35,.73),
        (25,-3,0,13,14,.72),(28,-4,0,9,11,.83),(29,-5,0,4,6,.83)],26,'Rescue enamel')
    sculpt('glass',[(4,6,0,9,9,.73),(9,5,0,15.3,15.3,.63),(17,4,0,16.4,16.3,.67),
        (21,5,0,12,13,.73)],28,'Smoke shield')
    # One aerodynamic centre ridge and a front number panel.
    spine('light',[(-23,2.6,16,20,.62,.61),(-12,3.56,21,28,.96,.84),(-2,3.91,25,30.4,.54,.81),
          (8,3.8,22,28,.6,.95),(16,4.2,18,23,.6,.73)],'Rescue stripe')
    spine('edge',[(-23,1.11,20,20.45,.14,.1),(-12,.97,27.51,28.6,.16,.11),(-2,1,29.84,30.91,.12,.11),
          (8,.81,27.6,28.61,.19,.1),(16,.71,22.48,23.68,.12,.17)],'Pinstripe')
    for s in sides:
        # Intake running back along the temple and the trailing pressure stabilisers.
        band('edge',s*12,4.39,[(-28,27),(-14,15),(4,15),(3,23),(-4,26)],'Brake lip',.94)
        band('ink',s*14.31,1.17,[(-25,26),(-11,19.99),(-3,21.67),(-7,24.91)],'Cooling core')
        for j in range(4):
            x=-11-j*2.9
            band('steel',s*14.9,.51,[(x,21.19+j*.84),(x+.69,21.34+j*.84),(x+1.08,24.19),(x+.41,24.62)],'Cooling fin')
        side('main',-1,s*15.41,11.03,16.7,6.04,17.09,3.81,'Headset')
        for v,r,w,c in [(18.51,6.01,2.29,'steel'),(19.4,5.4,1.29,'ink'),(20.31,4.49,1.16,'edge'),
                        (20.97,3.64,.83,'dark'),(21.52,1.31,.65,'lamp')]:
            hub(c,(-1.31,s*v,11.61),r,w,12,Y,'Hinge')
        for k in range(6):
            a=.1+tau*k/6
            hub('silver',(-1.31+2.81*cos(a),s*21.43,11.61+2.81*sin(a)),.46,.66,6,Y,'Bolt')
        cable('dark',s,[(-2,15,7),(-9,16,4),(-16,11,4),(-19,9,6),(-16,7,10)],1.79)
        for j in range(3):
            hub('metal',(-7-1.64*j,s*(16.14-1.09*j),4.33),1.81,.87,8,X,'Tube ring')
        wrap('edge',19.83,5.8,s,[(0,15.6),(6.74,22),(16.1,21.98),(18.1,16.42),(7.8,17.36)],'Wind lip',.91,.47)
        wrap('main',19.17,4.8,s,[(0,16.72),(10.4,18.73),(13,22.85),(5.2,26.54),(.23,24.91)],'Helmet crown',.9,.54)
        wrap('ink',21.19,4.13,s,[(0,7.61),(9.8,7.06),(15.95,11.81),(16.7,17.71),(5.61,17.04),(0,15.76)],'Visor',.97,.4)
        wrap('glaze',23.28,.66,s,[(.16,14.51),(.24,15.41),(14.83,17.1),(9.46,15.63)],'Sky in glass',.96,.387)
        wrap('sky',23.5,.46,s,[(1.61,11.41),(13.01,15.81),(15,15.31),(12,12.39),(2.5,10.01)],'Readout line',.94,.386)
        wrap('lamp',23.78,.45,s,[(2.28,11.4),(12.63,15.07),(10.28,12.39),(2.8,10.46)],'Eye',.94,.386)
        for j in range(3):
            wrap('light',24.06,.26,s,[(8.7+1.72*j,10.51+.6*j),(9.83+1.72*j,10.84+.6*j),
                                      (9.41+1.72*j,10.01+.6*j),(8.23+1.72*j,9.71+.6*j)],'Signal',.9,.387)
        wrap('main',19.7,6.61,s,[(4.12,7.31),(15.9,11.81),(17.72,4.86),(8.81,.62),(4.2,1.18)],'Jaw',.93,.42)
        wrap('porcelain',22.93,.98,s,[(7.11,7.37),(16.4,10.25),(15.51,7.97),(8.67,5.73)],'Jaw stripe',.94,.42)
        wrap('ink',23.11,.94,s,[(7.63,4.58),(15.67,7.4),(14.21,4.79),(8.32,2.5)],'Jaw vent',.92,.41)
        for j in range(3):
            wrap('warm',23.61,.64,s,[(9.11+j*1.71,3.62+j*.58),(9.77+j*1.71,3.78+j*.61),
                                       (10.72+j*1.71,5.23+j*.63),(10.12+j*1.71,5.11+j*.59)],'Jaw grille',.88,.41)
        band('porcelain',s*18.17,2.81,[(-15.34,16),(-5,16),(-3,18.5),(-21,18.4)],'Racing stripe')
        fastener((8.93,18.33,12.81),s,1.01,'silver',1)
    spine('steel',[(11,5,-1.2,8,1.1,1.24),(19.71,8.31,-.3,9,2,2),(22.61,6.2,1,9.4,2,2)],'Chin')
    face('ink',22.59,0,4.53,1.63,11.51,6.87,1.93,'Filter')
    for j in range(-2,3):
        face('edge' if abs(j)==2 else 'steel',23.51,j*1.7,4.71,.6,.94,4.52-.71*abs(j),.31,'Vane')
    plate('main',23.24,2.66,[(-5.64,7),(0,12.47),(5.64,7),(0,5.01)],'Respirator',.85)
    plate('ink',24.68,.73,[(-2.61,7.89),(0,10.94),(2.61,7.89),(0,6.44)],'Seal',.75)
    jewel('lamp',(25.18,0,8.42),1.37,1.11,.83,6,'Air sensor')
    face('porcelain',21.42,0,20.12,2.48,7.73,7.41,1.39,'White crest')
    face('ink',22.97,0,20.12,.96,6.77,6.31,1.17,'Crest')
    seal(1,(23.58,0,20.11),2.97)

def stand(i):
    part(roster[i].lower()+'_stand')
    for c,a,b,r in [('dark',-59.55,-56.16,30.7),('main',-56.17,-54.44,29.38),
                    ('metal' if i else 'gold',-54.5,-53.4,28.83),('ink',-53.48,-49.8,25.27)]:
        sculpt(c,[(a,0,0,r-.72,r+.84,.9),(a+.46,0,0,r,r+1.57,.9),(b,0,0,r-.71,r+1,.9)],40,'Enamel plinth')
    for k in range(20):
        sector(k*tau/20)
        face('edge' if k%5 else 'lamp',30.67+1.61*abs(sin(k*tau/20)),0,-58.01,1.19,4 if k%5 else 5.81,1.6,.43,'Azimuth marker')
    sector()
    for j in range(8):hub('steel',(22*cos(j*pi/4),22*sin(j*pi/4),-49.68),.94,.47,6,Z,'Socket')

def torso(i):
    stand(i)
    part(key(i,0))
    w=21.9+5.42*i
    sculpt('silk',[(-54,0,0,12,16,.71),(-44,0,0,13,16,.9),(-33,0,0,14,19,.71),
        (-25,0,0,17,w,.73),(-13,0,0,14,w,.7),(-6,0,0,12,14,.72)],22,'Pressure undersuit')
    # Alternating sliding belly and side panels. The plate preview mounts on the same hard points.
    for j in range(3):
        z=-52+4.72*j
        sculpt(('dark' if j!=1 else 'glaze'),[(z,0,0,13,17+j,.73),(z+1.71,.66,0,15,18+j,.69),
                (z+4.57,.98,0,15,17+j,.73)],16,'Lamella')
        face('steel' if i else 'metal',16.31,0,z+1.72,1.62,10.86+j,2.22,.57,'Abdominal lock')
        for s in sides:
            face('shell',13.45,s*(10+j),z+2,2.63,4.74,2.81,.84,'Belt clip')
            face('gold' if not i else 'edge',14.83,s*(10+j),z+2,.68,2.91,1.1,.32,'Clip release')
    sculpt('main',[(-39,1,0,14,18,.7),(-28,1.16,0,17.73,w,.66),(-17,.38,0,17.21,w+.37,.71),
          (-10,0,0,14.54,w-3,.8),(-8,0,0,13,16,.95)],24,'Chest shell')
    hub('dark',(0,0,-4.49),10.71,13.52,18,Z,'Neck seal')
    ribs((0,0,-7),Z,11.57,['metal','glaze','silver','dark','steel'],16)
    side('dark',-16.45,0,-21.83,15.71,w*1.61,27.11,4.5,'Harness')
    side('shell',-21.1,0,-20,8.93,w*1.48,22.83,3,'Power pack')
    face('glaze',-25.1,0,-18.1,2.07,20,21,3,'Rear enclosure')
    intake(i,(-26.38,0,-17.7),7.33,n=10,face_dir=-1)
    for s in sides:
        hub('shell',(0,s*(w+1.63),-13),7.61,12.23,14,Y,'Shoulder socket')
        cable('metal' if not i else 'edge',s,[(-18,6,-31),(-22,9,-27),(-24,14,-23),(-24,17,-15),
                     (-14,19,-13),(-8,20,-17)],1.34)
        side('dark',-20,s*14,-11,12.38,8,11.97,2,'Back mount')
        hub('gold' if not i else 'silver',(-24,s*14,-12),4.7,7.7,12,X,'Drive shaft')
        for j in range(4):
            face('steel',-25.2,s*12,-21-j*2.2,2.03,6.51,1.21,.49,'Battery grille')
        # A folded collar bridges the upper pauldron, neck and chest without touching the face plate.
        wrap('glaze',13.74,10.51,s,[(1,-8.76),(11,-6.49),(19,-8.42),(21,-15.72),(9,-15.18)],'Collar',.9,.44)
        if not i:
            wrap('gold',17.81,3.11,s,[(.2,-9.66),(13,-6.61),(18,-7.78),(20.1,-10.49),(3,-12.74)],'Epaulette',.92,.44)
            wrap('porcelain',19.48,5.5,s,[(2.1,-24.74),(11.8,-9.32),(20.66,-13.26),(19.43,-20.81),
                      (12.81,-29.93),(5.11,-29.39)],'Lapel',.92,.36)
            wrap('gold',22.61,1.48,s,[(3.86,-24.21),(15.41,-11.85),(17.83,-13.3),(6.53,-27.46)],'Survey rule',.91,.367)
            for k in range(4):
                u,v=8.4+1.72*k,-21.7+1.96*k
                wrap('metal',23.31,.5,s,[(u,v),(u+.47,v+.52),(u+2.06,v-.71),(u+1.52,v-1.24)],'Units',.86,.364)
            wrap('silk',18.78,4.63,s,[(1.23,-34.92),(8.84,-36.62),(20.2,-21.21),(22.54,-18.18),(20.31,-29.15),(10.11,-39.43)],'Baldric',.95,.32)
            for k in range(3):
                fastener((16.31-k*1.34,12.36+k*2.95,-34.2+k*3.81),s,1.01,'gold')
        else:
            wrap('silk',18.4,7.31,s,[(.33,-13.26),(21,-8.64),(23.19,-15.52),(18.53,-23.34),(5,-22.33)],'Padded yoke',.92,.41)
            wrap('porcelain',22.56,1.8,s,[(2.37,-15.1),(18.43,-11.4),(20.57,-13.11),(18.52,-15.76),(2.31,-19.27)],'Rescue stripe',.9,.4)
            wrap('ink',19.34,6.42,s,[(10.3,-35.82),(14.46,-18.44),(23.3,-16.47),(19.61,-30.93),(16.76,-36.9)],'Filter bed',.94,.33)
            for k in range(5):
                v=-32.71+2.89*k
                u=12.17+.62*k
                wrap('steel',22.9,1.23,s,[(u,v),(u+4.85,v+1.18),(u+5.59,v+2.68),(u+.4,v+1.57)],'Radiator',.9,.34)
            cable('dark',s,[(9,16,-39),(14,18,-36),(17,19,-31),(20,16,-26),(19,7,-29)],1.32)
            for k in range(2):
                hub('gold',(18.36+k*1.44,s*(17.61-k*2),-29.21+k*2.03),1.4,1.14,8,Y,'Hose band')
    if not i:
        # Nested rose compass, offset meridian and hinged enamel arms.
        for x,r,d,c in [(19,10,4.73,'glaze'),(21.36,9.12,2.63,'gold'),(22.54,7.91,1.24,'ink')]:
            hub(c,(x,0,-25.73),r,d,16,X,'Watch')
        rim('edge',(23.18,0,-25.73),7.32,.45,.81,20,0,label='Minute ring')
        seal(0,(23.61,0,-25.73),6.12)
        for j in range(8):
            a=pi*j/4
            radial('warm',22.91,8.42,a,-25.73,.64,.76,.94,'Hour')
        jewel('lamp',(20.46,0,-12.74),2.61,4.97,3.12,4,'Pole light')
        for s in sides:
            cable('gold',s,[(17,5,-33),(16.61,9,-36),(13.33,16,-34),(5,19,-28)],.51)
    else:
        # The engine motif is a working inlet, with the pilot's double chevron beneath.
        intake(1,(21.44,0,-24.91),9.91,14)
        for s in sides:
            arc('porcelain',(22.8,0,-24.91),10.74,1.16,1.02,10,24+90*(s+1),139+90*(s+1),0,'Rescue clip')
        plate('ink',19.51,3.04,[(-6,-34),(-4.51,-38.2),(0,-40.71),(4.51,-38.2),(6,-34),(0,-31.72)],'Badge',.92)
        seal(1,(21.11,0,-36.24),3.71)

def heliostat(s):
    """Half of the folding heliostat, hinged just behind the pauldron."""
    part(key(0,8 if s<0 else 9))
    hub('metal',(0,0,0),4.61,7,14,X,'Pivot')
    hub('lamp',(-3.91,0,0),2.46,1.23,10,X,'Lock')
    beam('silk',(0,0,0),(-3,s*15,9),3.5,2.91,8,'Yoke')
    beam('warm',(-1,0,2),(-3,s*13,11),1.11,.83,7,'Piston')
    start=len(current)
    p=(-4,-14*s,24)
    def plane(x,d,c,coords,label,draft=.95):
        plate(c,x,d,[(p[1]+s*u,p[2]+v) for u,v in coords],label,draft)
    def point(angle,r):
        a=radians(angle)
        return r*cos(a),r*sin(a)
    for a,b,r,w,d,x,c in [(-62,84,36,6.13,4,-4,'silk'),(-56,83,34.8,3.72,4.42,-3.81,'gold'),
                    (-55,82,33.81,1.52,4.71,-3.59,'main'),(-30,84,29.8,1.11,1.97,-3.5,'metal'),
                    (-50,58,37.4,1.61,1.43,-5,'edge')]:
        if s<0:a,b=180-b,180-a
        arc(c,(x,p[1],p[2]),r,w,d,20,a,b,0,'Solar rail')
    for k,a in enumerate((-42,-26,-10,6,22,38,54,70)):
        r=39.1+(k%3==1)*4.24+(k>3)*2.17
        plane(-4.08,2.11,'gold',[point(a-6,34.57),point(a,r+3.86),point(a+6,34.57),point(a,32.5)],'Sun ray')
        plane(-2.91,.89,'main' if k%2 else 'porcelain',[point(a-4.33,35.62),point(a,r+2.67),point(a+4.33,35.62),point(a,34.71)],'Ray enamel')
        plane(-2.28,.73,'lamp' if k%2 else 'warm',[point(a-1.9,35.77),point(a,r+1.37),point(a+1.9,35.77)],'Ray centre')
        u,v=point(a,32.91)
        jewel('lamp' if k%2 else 'warm',(-1.11,p[1]+s*u,p[2]+v),1.04,1.04,1.93,6,'Degree')
        plane(-3.81,1.69,'metal',[point(a-1,28.94),point(a-1,31.68),point(a+1,31.68),point(a+1,28.94)],'Ratchet')
    u,v=point(84,32.81)
    jewel('lamp',(-3.62,p[1]+s*u,p[2]+v),1.61,3.11,3.42,4,'Opposition')
    plane(-3.73,4.1,'glaze',[(6,30),(13.41,28.54),(10.13,34.81),(6.46,38.19)],'End cap')
    plane(-1.61,1.01,'warm',[(7.46,31.33),(11.43,30.17),(9,34.3),(7.82,35.28)],'Index')
    plane(-3.29,2.67,'gold',[(1.4,32.2),(3.74,37.14),(6.59,34.31),(6.42,30.7),(3.62,28.51)],'Meridian')
    for j in range(8):
        u,v=point(-29+13*j,33.22)
        hub('light',(-1.28,p[1]+s*u,p[2]+v),.64,.71,6,X,'Minute stud')

    # Leave clear space below the Flight Deck's operator strip even at the widest entrance scale.
    fit_after(start,lambda x,y,z:(x,.924*(y+14*s)-14*s,.924*z))

def booster(s):
    """Two outside vanes steer puffs of compressed air around the pressure turbine."""
    part(key(1,8 if s<0 else 9))
    def vane(c,x,d,q,label):plate(c,x,d,[(s*u,z) for u,z in q],label,.94)
    hub('metal',(0,0,0),4.31,7.93,12,X,'Rotor pivot')
    hub('steel',(-4.31,0,0),3.22,1.88,10,X,'Latch')
    hub('lamp',(-5.5,0,0),1.77,1.32,10,X,'Pivot light')
    beam('steel',(0,0,0),(-3,s*10,16),4.39,3.47,8,'Support')
    beam('dark',(-2,s*1.31,5),(-5,s*13.74,31),3.38,1.83,8,'Pressure line')
    vane('silk',-4.33,7.63,[(1,-5),(12,-3),(26,34),(20,44),(7,28)],'Inner cowl')
    vane('main',-3.94,8.91,[(10.37,4),(19.31,9),(31.8,47.11),(22.73,42.61),(10.72,23.53)],'Brake wing')
    vane('porcelain',.58,1.44,[(12.42,18.29),(25.64,31.41),(22.9,35.09),(12.57,24.78)],'Rescue stripe')
    vane('edge',-3.86,7.33,[(18.71,30),(23.44,34.67),(30.72,45.51),(26.42,51.74),(18.94,40.3)],'Fin tip')
    vane('ink',.19,1.78,[(20.19,34.28),(24.53,40.26),(26.94,47.69),(24.86,46.62),(20.62,39.91)],'Running light')
    vane('lamp',1.02,.73,[(21.28,36.99),(24.54,41.56),(25.83,45.93),(24.41,44.79)],'Light bar')
    vane('metal',-5.81,4.23,[(4,14),(6.71,18.34),(15.8,38.51),(11.18,45.19),(5,29.73)],'Inboard rudder')
    vane('silver',-3.41,1.42,[(6.43,21.11),(13.63,37.12),(10.66,43.44),(6.73,30.17)],'Rear reflector')
    for k in range(3):
        vane('ink',1.11,1.21,[(13.64+1.49*k,25.63+1.46*k),(16.79+1.49*k,28.61+1.46*k),
                   (16.23+1.49*k,29.66+1.46*k),(13.14+1.49*k,26.49+1.46*k)],'Brake vent')
    p=(-1.8,s*12.21,16.41)
    hub('edge',p,8.82,10.7,14,X,'Jet intake')
    intake(1,(3.36,p[1],p[2]),8.16,12,1,s<0)
    for x,r,d,c in [(-8.64,7.43,5.3,'dark'),(-10.35,7.91,2.4,'steel'),(-11.64,6.81,1.81,'ink'),
                    (-12.73,5.12,1.27,'warm'),(-13.4,3.43,.81,'lamp')]:
        hub(c,(x,p[1],p[2]),r,d,14,X,'Turbine exhaust')
    for k in range(5):
        a=tau*k/5
        hub('silver',(-11.63,p[1]+7.16*cos(a),p[2]+7.16*sin(a)),.67,.81,6,X,'Casing bolt')
    cable('warm',s,[(-7,1,-1),(-8,3,3),(-9,7,7),(-9,11,9),(-9,11,12)],1.17)

def token(i):
    part(key(i,10))
    if not i:
        for r,w,d,n,x,c in [(8.21,.94,1.13,28,-.77,'gold'),(6.67,.57,1.18,24,.48,'edge')]:
            rim(c,(x,0,0),r,w,d,n,0,label='Magnetic suspension')
        for k in range(8):
            a=tau*k/8
            radial('gold',0,6.22,a,0,1.52,3.06,1.18,'Spoke')
            radial('lamp',.62,7.91,a,0,1,2.23,1.28,'Point')
        oculus('glaze',(0,0,0),[(-3.5,2.1),(-1.91,4.29),(0,5.21),(1.91,4.29),(3.5,2.1)],16,'Lens')
        for s in sides:
            rim('metal',(2.07*s,0,0),4.69,.61,1,18,0,label='Stop')
            jewel('lamp',(3.61*s,0,0),2.61,2.61,1.73,8,'Focus')
            shine('light',4.51*s,0,0,2.91,4,0,.64)
    else:
        intake(1,(0,0,0),7.27,10)
        hub('main',(-1.73,0,0),6.31,3.31,16,X,'Brake housing')
        rim('porcelain',(-3.72,0,0),6.02,.93,1.31,14,0,label='Pressure ring')
        hub('ink',(-3.61,0,0),5.33,1.68,12,X,'Air outlet')
        seal(1,(-4.52,0,0),3.81,-1)
        for k in range(3):
            a=tau*k/3
            radial('main',-.79,6.92,a,0,4.61,2.79,5.36,'Brake')
            radial('lamp',1.67,7.35,a,0,1.17,.85,3.83,'Lamp')



# Shared eighteen-joint glove dimensions keep the established handheld socket.
def glove(i,s,j):
    part(key(i,j))
    sculpt('ink',[(-9,.32,0,4.94,3.12,.63),(-7,.47,0,5.74,3.61,.65),
        (-2,0,0,4.5,3.17,.76),(.9,0,0,3.91,2.78,.74)],12,'Glove')
    band('main',s*3.05,2.73,[(-4.33,-7.11),(-3.51,-1.11),(2.99,-1.33),(4,-7.3)],'Dorsal')
    hub('ink',(0,s*4.35,-4.42),2.67,.82,8,Y)
    hub('warm',(0,s*4.91,-4.42),2.21,.64,6,Y)
    hub('lamp',(0,s*5.17,-4.42),1.33,.83,6,Y)
    # The projecting hand splays two fingers to balance the floating token,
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
        hub('warm',add(root,(0,s*2.3,0)),1.04,2.14,7,Y)
        hub('main',tip,1.16,1.39,8,Y,'Fingertip')
        hub('lamp' if a<2 else 'metal',add(tip,(0,s*.73,0)),.79,.57,7,Y)
    pipe('ink',[(3.28,-s*1.12,-3.01),(5.41,-s*2.42,-6.7),(5.63,-s*4.71,-9.11)],1.75,7,'Thumb')
    hub('metal',(5.11,-s*2.39,-6.12),1.98,2.15,8,X)
    arc('metal',(0,0,-1.44),5.49,2.57,2.01,14,axis=2)

def arm(i,s):
    j=2 if s<0 else 5
    part(key(i,j))
    beam('ink',(0,0,0),(0,0,-24),8.1+.9*i,6.5,n=14,label='Biceps sleeve')
    hub('shell',(0,0,-23),6.83,13.27,14,Y,'Elbow ball')
    for x,m,d,r in [(6.12,'steel',2.31,4.8),(7.74,'dark',1.77,4.13),(8.69,'gold',1.38,2.81),(9.24,'lamp',.61,1.33)]:
        hub(m,(0,s*x,-23),r,d,10,Y,'Elbow hinge')
    ribs((0,0,-19.06),Z,7.78+i,['silk','shell','edge','dark'],14)
    if not i:
        sculpt('porcelain',[(-14,0,1*s,8,8,.75),(-7,1,2*s,11,10,.84),(1,0,1*s,11.43,10.68,.83),
               (6,-1,0,9.9,9.21,.82),(9,-2,0,5.19,5.1,.71)],16,'White sleeve')
        sculpt('main',[(-12,0,1*s,9.62,10,.78),(-5,1,1.4*s,11.81,10.44,.82),(.5,0,1*s,11.91,11.12,.89)],16,'Bicep stripe')
        hub('gold',(0,s*10.81,-4.01),7.17,3.5,16,Y,'Shoulder mount')
        hub('glaze',(0,s*12.62,-4.01),6.22,1.42,16,Y,'Azimuth dial')
        hub('lamp',(0,s*13.43,-4.01),1.61,1.16,8,Y,'North')
        for k in range(8):
            u=tau*k/8
            hub('warm' if k%2 else 'porcelain',(4.77*cos(u),s*13.38,-4.01+4.77*sin(u)),.63,.97,6,Y,'Compass stud')
        for c,z,r in [('gold',-11.8,9.64),('edge',-13.36,8.98)]:
            arc(c,(0,s*.93,z),r,1.54,1.26,18,axis=2,label='Arm ring')
        face('gold',11.67,s*2,-3.97,1.91,6.78,7.91,1.62,'Clasp')
        jewel('glaze',(12.84,s*2,-3.97),2.94,3.53,1.21,4,'Clasp insert')
        jewel('lamp',(13.47,s*2,-3.97),1.62,2.13,.84,4,'Clasp stone')
    else:
        sculpt('main',[(-14,-1,s,9.1,8.19,.58),(-8,0,s,11.92,10.92,.63),
            (2,0,s,12.59,11.17,.68),(6,-2,s,9.27,9.17,.78)],16,'Pauldron')
        band('ink',s*11.21,3.57,[(-10,-10),(-12,3),(-6,6),(10,3),(11,-7),(5,-12)],'Shoulder clamp',.9)
        band('edge',s*13.31,1.66,[(-8.72,-8.82),(-10.1,2),(-6.39,4.21),(8,2),(9.41,-6.97),(4,-10.23)],'Shoulder inset',.93)
        for k in range(3):
            u=-6+4.9*k
            band('light' if k!=1 else 'ink',s*14.22,.94,[(u-1.83,-6.9),(u+2.3,1.1),(u+4.4,1.1),(u+.24,-6.9)],'Hazard stripe')
        face('glaze',11.97,s,-4.46,2.07,12.62,12.3,2.05,'Chest mount')
        face('ink',13.04,s,-4.46,1.13,11.33,11.21,1.46,'Rescue crest')
        if s==1:seal(1,(13.71,s,-4.46),4.81)
        else:
            face('porcelain',13.54,s,-4.46,1.37,8.31,3.28,.32,'Rescue bar')
            face('porcelain',13.57,s,-4.49,1.51,3.28,8.31,.32,'Rescue post')
            for y in (-4.36,4.36):hub('lamp',(13.89,y+s,-8.76),.62,.79,6,X,'Signal')
        ribs((0,0,-14),Z,9.76,['metal','light'],14)
    part(key(i,j+1))
    length=23+2.6*i
    sculpt('silk',[(-length,0,0,5.31,4.98,.81),(-length+3,0,0,5.6,5.71,.84),(-7,0,0,8.16,7.33,.66),
            (-1,0,0,6.31,6.47,.74)],16,'Forearm')
    hub('ink',(0,0,0),6.31,12.27,14,Y,'Elbow socket')
    arc('gold' if not i else 'steel',(0,0,-length+2.11),6.27,1.47,1.87,15,axis=2,label='Cuff')
    arc('main',(0,0,-length+.91),5.61,1.73,1.09,15,axis=2,label='Cuff liner')
    if not i:
        sculpt('main',[(-19,0,s,6.22,5.91,.66),(-11,.41,s*1.37,8.19,7.63,.77),
              (-6,-.33,s,8.33,8.1,.74),(-4,-.84,s,7.1,6.88,.68)],16,'Silk guard')
        band('porcelain',s*7.31,4,[(-8,-3.31),(-10,-8),(-6,-18),(1,-20),(7,-13),(6,-5)],'Outer guard',.89)
        band('gold',s*9.51,1,[(-6,-5),(-4,-13.3),(0,-17),(1,-9),(0,-4.53)],'Gradient',.91)
        side('glaze',2.78,s*9.16,-9.41,4.47,2.21,8.73,1.71,'Plate')
        for k in range(3):side('lamp' if k==0 else 'edge',2.66,s*10.51,-11.31+1.97*k,2.63,.73,.89,0,'Level')
        cable('gold',s,[(5,4,-16),(7,6,-12),(8,6,-7),(6,4,-5)],.61)
    else:
        sculpt('main',[(-20,0,s,6.71,6.21,.61),(-12,0,1.2*s,8.87,7.91,.69),(-8,0,s,8.82,8.01,.62),
               (-5,0,s,7.11,6.91,.64)],16,'Split guard')
        side('ink',0,s*8.66,-11.91,12.71,4.23,15.87,2.72,'Pressure gauge')
        side('steel',0,s*11.16,-11.91,10.71,1.97,14.12,2.21,'Pressure bezel')
        side('glass',0,s*12.09,-11.91,8.38,1.13,12.62,1.53,'Pressure glass')
        for k in range(4):
            side(('lamp','sky','warm','edge')[k],-.81+k*.6,s*12.71,-15.13+k*2.31,4+k*.33,.93,1.55,.4,'Readout')
        for z in (-11,-15):
            face('porcelain',8.11,s,z,2.29,9,1.41,.53,'Trim')
        for k in range(2):cable('steel',s,[(-6,1+k*2,-8),(-9,2+k*2,-11),(-8,2+k*2,-17),(-5,1+k*1.5,-22)],.87)
    glove(i,s,j+2)
    # Threaded seams, separate pressure sensor and illuminated controls.
    for a in (-1,1):side('edge' if i else 'gold',a*3.91,s*4.47,-4.94,.71,.65,4.31,0,'Piping')
    side('glass',0,-s*3.39,-5.44,3.23,.91,3.19,.71,'Palm contact')
    side('lamp',0,-s*3.99,-5.44,1.84,.53,1.93,.56,'Palm cell')

def legs(i):
    part(key(i,11))
    sculpt('silk',[(-14,0,0,11,15,.67),(-8,0,0,14,19,.79),(-3,0,0,15,18,.81),(4,0,0,14,17,.73)],16,'Hip yoke')
    sculpt('dark',[(-8,0,0,15,18,.71),(-4,0,0,16,21,.67),(1,0,0,16,20,.68)],16,'Webbing')
    face('metal',16,0,-3.31,4,13.63,8.89,2,'Belt buckle')
    face('ink',18.16,0,-3.31,1.23,11.53,7,1.2,'Belt plate')
    seal(i,(19.01,0,-3.31),3.66)
    for s in sides:
        face('main',13,s*12,-3.41,7.31,6.13,8.11,1.24,'Clip')
        face('silver',16.71,s*12,-3.23,1.13,4.31,3.81,1,'Toggle')
    for s in sides:
        j=12 if s<0 else 15
        part(key(i,j))
        sculpt('dark',[(-40,0,0,7.17,6.92,.81),(-33,1,0,8.62,7.48,.71),(-13,0,0,10.86,9.45,.7),
                (-3,-1,0,10,9,.66),(3,0,0,7.48,7.26,.7)],16,'Motion liner')
        sculpt('silk' if i else 'main',[(-29,0,0,10,9,.7),(-12,-1,-s,11.6,11,.7),(-9,0,0,10,10,.7)],14,'Thigh guard')
        if not i:
            band('silk',s*10.41,5.71,[(-19,-32),(-9,-6),(9,-7),(11,-29),(-2,-36)],'Split coat')
            band('main',s*13.21,1.67,[(-17.91,-29.73),(-7.81,-7),(8.11,-8.43),(9.73,-27.51),(-1.31,-33.61)],'Coat panel')
            for k in (0,1):
                band('gold' if not k else 'porcelain',s*14.11,.92,[(-16+2*k,-28+3*k),(-1,-32+3*k),
                                  (9.11,-27+3*k),(9.11,-25.37+3*k),(-1,-30.31+3*k)],'Border')
            side('glaze',1,s*14,-14.11,12,2.37,9.61,1.34,'Chart pouch')
            for k in range(3):side('metal',-2+k*3.14,s*15.41,-14.34,1.47,1.1,6.6,0,'Compass stylus')
            rim('gold',(0,0,-28.21),9.91,1.31,1.41,16,2,label='Leg band')
        else:
            side('main',-1,s*10,-18,16.83,6.71,17.64,2.71,'Foam pack')
            side('ink',-1,s*13.74,-18,14.71,1.73,13.74,2.39,'Foam housing')
            for k in range(3):
                a=-5+4.11*k
                side('edge',a,s*14.91,-18,3.42,2.16,10.84,1.14,'Canister')
                side('silver',a,s*15.41,-16.32,3.71,2.1,1.64,0,'Clamp')
            for k in range(2):
                rim('metal' if k else 'light',(0,0,-26.48-3.79*k),10.17-k,2.59,1.49,16,2,label='Thigh strap')
        hub('shell',(0,0,-39),7.7,13,14,Y,'Knee')
        part(key(i,j+1))
        sculpt('shell',[(-36,0,0,5.81,5.2,.76),(-29,0,0,6,6,.91),(-18,-1,0,8.63,7.8,.77),
                    (-8,0,0,8.25,7,.66),(0,0,0,6.29,6.55,.75)],16,'Shin')
        hub('ink',(0,0,-.61),6.6,15,14,Y,'Knee hinge')
        hub('gold' if not i else 'edge',(0,s*8.41,-.61),4.7,2.42,12,Y,'Outer cap')
        hub('lamp',(0,s*9.71,-.61),1.91,.83,10,Y,'Knee sensor')
        wrap('porcelain' if not i else 'main',7.83,5.61,s,[(-5.81,2),(5.81,2),(7.61,-7),(5.21,-23),
                 (-1.54,-27.71),(-6.91,-13)],'Greave',.9,.15)
        face('glaze',10.47,s,-4.62,2.43,9.37,11.11,1.67,'Kneepad')
        seal(i,(11.79,s,-4.62),4.11)
        for k in range(3):
            face('metal' if not i else 'steel',10.11,0,-13.66-2.74*k,1.22,9.91-1.41*k,1.47,.44,'Shin rib')
        ribs((0,0,-31.41),Z,6.81,['dark','light','main'],13)
        part(key(i,j+2))
        spine('ink',[(-10,5,-8.89,1.01,1.29,1.38),(-5,7.83,-9.56,4,1.24,2.11),
              (7.11,7.53,-9.56,2.67,1.56,2.12),(16.41,7.53,-9.56,-.34,1.23,2.16),
              (21,5.89,-7.17,-2,1.11,.81)],'Sole core')
        for k,x in enumerate((-6.54,-1.71,3.12,7.95,12.78,17.61)):
            side('dark',x,0,-9.41 if k<5 else -8.66,3.61,14.11-.24*abs(k-2),1.42,.47,'Tread')
        spine('main',[(-8,6,-5,2,1.41,1.46),(-4,7.23,-4.71,7.81,1.17,1.71),(4,7.91,-5,7.81,1.41,2.17),
            (12,7.23,-6,1,1.03,1.41),(19.98,6.81,-6.11,-1.43,1.11,1.21)],'Pressure boot')
        for k in range(3):
            x=6.22+2.61*k
            crown('metal',x,0,6.19-2.03*k,2.21,12.46,1.31,.73,'Instep buckle')
        side('light',13.71,s*7.53,-4.51,10.23,1.47,2.61,1.01,'Toe reflector')
        side('ink',-6.11,s*7.81,-1.32,7.41,2.46,8.16,1.91,'Heel stop')
        hub('lamp',(-6,s*9.12,-1.16),1.86,1.33,8,Y,'Heel signal')

def build():
    models.clear()
    eclipse()
    rescuer()
    for i in (0,1):
        torso(i)
        pin(i)
        legs(i)
        token(i)
        for s in sides:
            arm(i,s)
            if i:booster(s)
            else:heliostat(s)
    assert len(models)==40

if __name__=='__main__':
    build()
    write()

