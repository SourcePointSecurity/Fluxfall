"""Afterimage / kinetic operator rigs. +X forward +Y right +Z up in cm."""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
POR=OUT.parent/'Portraits'
roster=('Echo','Ferris')
joints=('body','head','upper_l','lower_l','hand_l','upper_r','lower_r','hand_r','panel_l','panel_r','device','waist','thigh_l','shin_l','boot_l','thigh_r','shin_r','boot_r')
def key(i,j):
    n=roster[i].lower()
    return 'deck_'+n if j==0 else n+'_'+joints[j]
def themeof(name):return int('ferris' in name)
shared=dict(ink='08111d',dark='172238',shell='304052',steel='667583',silver='bfcfd8',gold='f3b453',
            glass='0a2234',porcelain='f0ede6',pulse='ff355c')
def colors(i):
    return dict(shared,main='135775',edge='348daa',lamp='35f2e1',metal='aec8dd',warm='fc8361',silk='31345e',light='9eddf2') if i==0 else dict(shared,main='883f29',edge='d87949',lamp='79f7e0',metal='c78856',warm='ffb345',silk='155647',light='50a888')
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
def rune(i,p,r):
    x,y,z=p
    if i==0:
        for k in sides:
            plate('lamp',x,r*.27,[(y-.74*r,z+k*.88*r),(y+.74*r,z+k*.88*r),(y,z+k*.07*r)],'Time gate',.87)
        jewel('light',(x+r*.14,y,z),r*.29,r*.39,r*.32)
    else:
        arc('lamp',p,r*.89,r*.32,r*.21,12,-225,45)
        for s in sides:box('silver',x,y+s*r*.53,z+.71*r,r*.29,r*.35,r*.37)
def torso(i):
    part(key(i,0))
    wide=2*i
    sculpt('dark',[(-56,0,0,13,16,.7),(-49,0,0,15,19,.8),(-38,0,0,14.4,18,.78),
        (-21,1,0,18,25+wide,.79),(-11,0,0,15,26+wide,.64),(-4,-1,0,12,14,.88)],18,'Armored weave')
    for j in range(3):
        z=-49+4.55*j
        sculpt('shell',[ (z,1,0,15.7,18.4,.64),(z+1.5,1,0,16.73,19.87,.7),(z+4.8,1,0,16.8,20,.71)],14,'Power bands')
        face('metal',17.47,0,z+2.75,1.2,13+j*1.1,2.2,.57)
    # Coupled rear spine, detents for the mantle and umbilicals.
    side('shell',-16.7,0,-25,11.7,26,36,3.8)
    face('main',-22,0,-25,5,24,31,3.6)
    face('ink',-24.21,0,-25,2.85,19.6,27,1.6)
    for j in range(7):
        face('lamp' if j==2 else 'metal',-25.42,0,-36+j*3.42,1.54,14.7,1.92,.6)
    hub('ink',(0,0,-1),11,22,18,Z,'Neck')
    ribs((0,0,-8),Z,12.85,['shell','steel','lamp','metal'],16)
    for s in sides:
        # Articulation under the shoulder, diecast collar and quick release.
        hub('shell',(0,s*24,-13),9.9,16,14,Y)
        hub('steel',(0,s*27,-13),10.8,3.2,14,Y)
        pipe('edge',[(-19,s*3,-13),(-17,s*13,-4),(-3,17*s,-2),(9,s*14,-5),(16,10*s,-16)],2.28,9)
        pipe('metal',[(-17,12*s,-41),(-18,16*s,-32),(-17,16*s,-14),(-15,12*s,-10)],1.66,7)
        wrap('main',20.1,9,s,[(0,-38),(0,-10),(13,-5),(27,-13),(23,-30),(10,-39)],'Chest')
        wrap('edge' if i else 'silver',24.75,4.92,s,[(0,-24),(12,-5),(26,-10),(23,-18),(11,-24)],'Gorget')
        if i==0:
            wrap('main',27.66,2.69,s,[(0,-20),(11,-8),(24,-11),(11,-19)],'Fletching')
            for j in range(3):
                wrap('light' if j==0 else 'steel',24.43,4.15,s,[(9,-33+j*3),(22,-26+j*3),(19,-30+j*3),(9,-35+j*3)],'Contour')
            cable('silk',s,[(-18,9,-3),(-8,15,1),(8,16,-1),(19,12,-8),(24,4,-13)],2.71)
        else:
            wrap('silk',24.57,4.63,s,[(7,-36),(12,-18),(21,-14),(23,-29),(18,-37)],'Harness')
            for j in range(3):
                fitting('metal',22.44,16,-33+5.21*j,10.91,3.86,3.25,s,r=.74)
                fitting('lamp' if j==1 else 'ink',24.11,16,-33+5.21*j,7.14,1.47,.73,s,r=.36)
            cable('steel',s,[(9,14,-44),(16,15,-37),(23,16,-32)],1.59)
        for j in range(3):fastener((19.89,20.6,-15.71-j*3.54),s,1.12)
        beam('steel',(-15,s*8,-10),(-18,s*15,-5),4,4.81,10)
    oculus('metal',(23,0,-24),[(-7,10),(3.72,11.24),(5.4,9.18)],14,'Medallion')
    hub('ink',(28.41,0,-24),8.82,2.16,14)
    arc('edge',(29.46,0,-24),7.88,1.66,1.52,16)
    rune(i,(29.91,0,-24),5.87)
    part(roster[i].lower()+'_stand')
    sculpt('shell',[(-59.5,0,0,27,31,1),(-58.6,0,0,28.1,32.2,1),(-56.7,0,0,28.1,32.2,1),(-55.7,0,0,27,31,1)],30,'Turntable')
    sculpt('metal',[(-56,0,0,26.45,30.6,1),(-54.4,0,0,26.75,30.8,1),(-53,0,0,25,29.6,1)],30,'Trim')
    sculpt('main',[(-53.5,0,0,25,29,1),(-52.11,0,0,24.8,28.33,1),(-50,0,0,16,20,.74)],28,'Sleeve')
    for j in range(18):
        a=tau*j/18;r=1/sqrt((cos(a)/28.1)**2+(sin(a)/32.2)**2)
        sector(a);box('lamp' if j%3==0 else 'ink',r-.17,0,-57.61,1.16,3.13,1.11)
    sector()
def echohead():
    part('echo_head')
    # Narrow runner's helmet, split sweep and interrupted rainbow visor.
    sculpt('dark',[(-1,2,0,9,9,.71),(4,3,0,13,12,.87),(9,3,0,15,14,.72),(21,-.5,0,18,16,.74),(29,-2,0,17,15,.85),(36,-4,0,10,9,.81),(38,-5,0,4.4,4.2,1)],22,'Helmet')
    sculpt('glass',[(8.3,10,0,9,10.11,.8),(13.5,8,-1,15,14.71,.81),(23.67,6,0,16.5,16,.73),(28,4,0,14,14.2,.91)],24,'Dusk visor')
    sculpt('silver',[(24.11,-2.16,0,18,17,.86),(28,-1,0,21,17.1,.77),(32.35,-4,0,18,15.48,.86),(37.1,-8,0,12,10.21,1),(39,-10,0,5,5,1)],24,'Crest')
    for s in sides:
        # Two tapered aerodynamic crests. Cross sections lean back with the head.
        strap('main', [((15,s*8,26),(-10,s*13,21)),((8,s*10,32),(-19,s*14,28)),((-1,s*12,37),(-27,s*16,33)),((-25,s*17,44),(-36,s*18,44)),((-41,s*19,47),(-42,s*19,46))],(0,1.98,0),'Flight fin')
        cable('lamp',s,[(9,11.9,30),(-1,13.9,35),(-24,18.96,41.7),(-39,19,46.3)],.61)
        cable('main',s,[(14,8,26),(3,8,34),(-7,6,37),(-18,5,35)],1.63)
        band('silver',17*s,4,[(-15,21),(-8,9),(1,10),(17,22),(4,26)],'Ear shell',.87)
        hub('ink',(-2.44,18.9*s,18.8),6.53,2.13,14,Y)
        hub('edge',(-2.44,20.05*s,18.8),5.49,1.78,16,Y)
        arc('lamp',(-2.44,20.93*s,18.8),4.61,.98,.83,14,-55,195,1)
        hub('shell',(-2.44,21.06*s,18.8),2.86,1.23,12,Y)
        cable('silver',s,[(-8,15,13),(0,15.6,9),(12,12.6,5.6),(17,6,3.8),(17.8,0,4.2)],2.65)
        wrap('main',20.61,6.98,s,[(.19,1),(1,10),(14,13),(11,6),(7,2)],'Breathe',.88,.45)
        for j in range(3):fitting('steel',21.36-j*.37,3+1.7*j,5.52,.73,3.19-j*.48,4.1,s,r=.19)
    # Optical sensors breaking across the visor, with the auxiliary lens low on the left.
    pipe('edge',[(7,-16,16),(16,-13.8,16),(22,-7,18),(23.3,0,20.5),(22,7,22.4),(18,12,23.2),(8,16,25)],1.78)
    pipe('lamp',[(7.5,-17.6,16),(16.91,-15.05,16),(23.33,-7.81,18),(24.92,0,20.5),(23.64,7.19,22.41),(19,13.1,23.2),(8,17.31,25)],.87)
    for j in range(3):jewel('light',(23.31-j*1.12,6.3+2*j,16.43+j*.53),.68,.84,4.12,5)
    lens('silver',(22.22,-9.72,14.43),4.92,7.3,12)
    hub('ink',(25.13,-9.72,14.43),3.63,1.74,12)
    jewel('warm',(26.05,-9.72,14.43),2.62,2.62,2.02,8)
    jewel('porcelain',(27,-9.72,14.43),.98,.98,.83,7)
    for j in range(4):box('steel',-16-j*1.56,0,16+j*3.1,5.12,18.96,1.48)
def ferrishead():
    part('ferris_head')
    sculpt('ink',[(0,1,0,11,11,.72),(9,2,0,17,16,.73),(22,0,0,19.1,16.31,.66),(31,-3,0,15.71,13,.82),(35,-2,0,8,6,.91)],18,'Pressure hood')
    sculpt('silk',[(18,1,0,18.41,17.46,.58),(26,0,0,20.4,18.91,.61),(31,-1,0,18.66,17.39,.69),(36,-2,0,13.45,12,.8)],18,'Porcelain helm')
    # Warm, compact visor. Divergent eyes with concentric magnetic diaphragms.
    face('main',17.05,0,19.06,11.29,36.61,15.7,5.4)
    face('ink',21.4,0,19.01,6.1,34.55,12.42,5.14)
    for s in sides:
        p=(23.74,8.86*s,19)
        hub('edge',p,7.05,4.27,14)
        hub('shell',add(p,(2.29,0,0)),5.83,1.93,14)
        arc('lamp',add(p,(3.29,0,0)),4.68,.98,1.02,16,-61,229)
        jewel('light',add(p,(3.16,0,0)),2.64,2.64,2.04,8)
        jewel('lamp',add(p,(4.03,0,0)),1.61,1.62,1.74,6)
        plate('edge',25.26,6.85,[(s*.6,21),(s*13,23.4),(s*18,29),(s*12,32),(s*1,30)],'Brow',.96)
        plate('gold',28.72,.65,[(s*1.3,21.35),(s*12.56,23.5),(s*14,25.12),(s*2,22.36)],'Fillet')
        face('warm',26.12,s*3.08,11,1.24,1.43,1.23,.36)
        hub('metal',(-1.29,16.9*s,14.04),9.13,7.16,12,Y)
        for j in range(3):hub('ink' if j==1 else 'edge',(-1.32,(19.91+j*1.15)*s,14.04),8.19-j*.92,1.73,12,Y)
        hub('lamp',(-1.3,23.01*s,14),3.17,1.06,10,Y)
        cable('metal',s,[(6,17,12),(7,17,5),(11,16,1),(17,11,2),(20,4,7)],2.41)
        cable('light',s,[(-9,17,16),(-17,14,16),(-18,10,4),(-9,8,3)],1.91)
        wrap('silk',21,8,s,[(0,1),(2,11),(12,12),(11,3),(7,.46)],'Chin',.85,.48)
    side('ink',22,0,7.46,7,10.81,10.44,2.46)
    for j in range(4):face('edge' if j<3 else 'lamp',25.42,0,4.34+j*2.06,1.82,7.36,1.11,.41)
    for j in range(7):
        a=(j-3)*.49
        sector(a)
        h=(9,13,10,16,10,13,9)[j]
        side('main',13,0,32+h*.5,8.91,6.06,h+3,1.92,'Crown casting')
        side('edge',17,0,32+h*.51,4.61,6.24,h,1.27)
        face('silk',19.41,0,32+h*.54,1.32,4.51,h*.67,1.31)
        jewel('lamp',(20.11,0,32+h*.63),1.06,2.06,1.08)
    sector()
    face('main',-18.42,0,20.14,5.22,23.42,17.31,3.11)
    for j in range(4):box('metal',-21.12,0,15.54+3.06*j,1.54,16.81,1.72)


def arm(i,s):
    j=2 if s<0 else 5
    part(key(i,j))
    # Armor mounted on rounded pivots at each end.
    beam('dark',(0,0,0),(0,0,-24.5),8.82,6.43,12)
    hub('steel',(0,0,-24),6.69,12,12,Y)
    if i==0:
        sculpt('main',[(-16,0,0,8.7,8.6,.73),(-8,.1,0,10.81,10.99,.81),(.7,.3,0,12.35,11.81,.68),(7,-1,s*-1,11.84,10.61,.67),(10,-3,-2*s,6.19,5.87,.72)],16,'Pauldron')
        sculpt('silver',[(-4,0,0,12.6,11.72,.78),(1,0,0,13.77,12.7,.67),(7,-1,0,13.22,12.07,.6),(11,-3,-1*s,7.49,7.68,.67)],16,'Aero skin')
        plate('main',12,3.84,[(-8,-2),(-6,7),(0,9),(7,7),(9,1),(4,-6)],'Shield',.87)
        for k in range(3):
            box('lamp' if k==0 else 'edge',13.92,0,4.25-k*3,1.05,9-1.41*k,1.51)
        band('edge',s*10.5,6,[(-14,13),(-10,-3),(0,-9),(10,4)],'Skeg',.88)
        cable('lamp',s,[(-12,12.41,10),(-8,13.49,-1),(-.4,13.72,-5)],.66)
        for t in range(2 if s<0 else 1):
            band('silver',s*13.6,.75,[(-8+t*4,1),(-6+t*4,1),(-4+t*4,6),(-6+t*4,6)],'Rank')
        for z in (-15,-12.4,-10.11):hub('steel',(0,0,z),9.39,1.41,12,Z)
    else:
        side('silk',0,0,-6.87,19.83,17.49,21,3.41,'Insulator')
        sculpt('main',[(-7,0,0,11,12,.66),(0,0,0,14.5,15.1,.65),(7.7,0,0,13.51,14.9,.55),(12.17,0,0,9.45,11.33,.56)],16,'Lift motor')
        side('edge',0,1.7*s,5,30.86,25.11,12.76,3.71)
        for k in range(4):
            face('ink',15.01,(-6.7+k*5.11)*s,5.4,1.77,3.1,7.28,.8)
            face('lamp' if k==(1 if s<0 else 2) else 'warm',15.94,(-6.7+k*5.11)*s,5.41,1.11,1.43,5.32,.6)
        hub('shell',(0,13*s,1),10.32,5.91,12,Y)
        arc('edge',(0,16*s,1),9.41,2.01,2,12,-35,220,1)
        hub('light',(0,16*s,1),5.88,2,12,Y)
        hub('ink',(0,17*s,1),4.4,.72,10,Y)
        arc('gold',(0,17*s,1),7.94,.89,1.27,13,-24,169,1)
        for t in range(3 if s<0 else 1):
            band('gold',s*17.59,.72,[(-2.54+t*1.82,-1),(-1.79+t*1.82,-1),(-.53+t*1.82,3),(-1.27+t*1.82,3)],'Calibration')
        for k in range(3):side('metal',-.41,0,-11.38-k*2.1,21.83,19.51,1.29,.57)
    hub('shell',(0,6.1*s,-24),5.6,1.96,12,Y)
    hub('edge',(0,7.15*s,-24),3.33,1.35,8,Y)
    part(key(i,j+1))
    sculpt('dark',[(-23,0,0,5.62,5,.79),(-16,0,0,6.49,6,.84),(-7,0,0,8.31,7.15,.76),(0,0,0,6.17,6.71,.88)],14,'Elbow')
    sculpt('silk' if i else 'main',[(-18.6,0,0,6.26,6.63,.67),(-14,0,0,7.71,7.43,.66),(-5,.91,0,9.66,7.52,.68),(-2,0,0,8.71,6.83,.8)],14,'Vambrace')
    if i==1 and s<0:
        # A partly suspended left hand, connected by field lines.
        for k in range(4):
            a=k*pi*.5
            beam('edge',(5.2*cos(a),5.2*sin(a),-4),(7.3*cos(a),7.3*sin(a),-17),3.1,3.3,8)
            beam('lamp',(5.2*cos(a),5.2*sin(a),-5),(8.2*cos(a),8.2*sin(a),-22),.91,.42,6)
        for z in (-8,-11.7,-15.41):arc('metal',(0,0,z),11.23,3.28,1.99,14,axis=2)
        hub('lamp',(0,0,-23.87),3.61,4,10,Z)
    else:
        face('edge',7.42,0,-9.47,4.08,9.71,15,2.3)
        face('ink',9.26,0,-9.66,1.39,7.39,11,1.72)
        face('lamp',10.16,0,-9.51,.83,3.31,7.65,1.44)
        cable('metal',s,[(3,6,-4),(2,7.34,-12),(-.5,5.78,-18)],1.27)
    ribs((0,0,-21),Z,7.49,['metal','ink','edge'],12)
    part(key(i,j+2))
    # Four articulated-looking finger shells curled toward the thumb and exposed pads.
    sculpt('ink',[(-9,.32,0,4.58,2.91,.66),(-7,.47,0,5.72,3.51,.62),(-2,0,0,4.49,3.49,.75),(.77,0,0,3.83,2.72,.64)],12,'Palm')
    band('edge',s*3.05,2.23,[(-4.33,-7.11),(-3.51,-1.11),(2.99,-1.33),(4,-7.3)],'Dorsal')
    for a in range(4):
        x=3.99-a*2.34
        tip=(x+.34,-s*(2.04 if s<0 else 3.8),-13.21+(.95 if a==3 else -.54))
        joint=(x+.3,s*1.72,-11.17+(.91 if a==3 else 0))
        beam('shell',(x,s*1.22,-7.28),joint,1.39,1.24,7)
        beam('ink',joint,tip,1.25,1.13,7)
        beam('metal' if a!=1 else 'lamp',(x,s*2.53,-7.31),add(joint,(0,s*.84,0)),1.03,.82,6)
        hub('main',joint,1.31,2.47,8,X)
    pipe('ink',[(3.28,-s*1.12,-3.01),(5.41,-s*2.42,-6.7),(5.63,-s*4.71,-9.11)],1.75,7)
    hub('metal',(5.11,-s*2.39,-6.12),1.98,2.15,8,X)
    if i==1 and s<0:
        fit_after(0,lambda x,y,z:(x*1.29,y*1.29,z*1.23))
        arc('edge',(0,0,-1.44),6.44,2.57,2.01,14,axis=2)
def mantle(i,s):
    j=8 if s<0 else 9
    part(key(i,j))
    hub('shell',(0,0,0),5.7,8,10)
    if i==0:
        # Inverted swallowtail, raised edge piping, staggered timing marks.
        sections=[((0,-s*4,2),(-4,s*4,1)),((-4,-s*11,-8),(-7,s*13,-6)),((-10,-s*10,-24),(-9,s*15,-17)),((-14,-s*8,-34),(-11,s*17,-26)),((-17,-s*3,-46),(-16,s*19,-39)),((-17,5*s,-49),(-21,21*s,-49))]
        strap('silk',sections,(1.61,0,0),'Mantle')
        for k in (0,1):
            pipe('edge',[p[k] for p in sections],1.67,6)
            pipe('lamp',[add(p[k],(-1.51,.17,.11))for p in sections[2:]],.52,6)
        for k in range(3):
            beam('silver',(-9.46-1.12*k,11*s,-14-4*k),(-11.8-.06*k,s*4,-17-4*k),1,.6,6)
        strap('silver',[((0,0,-3),(-4,8*s,-1)),((-4,9*s,3),(-12,13*s,2)),((-12,22*s,13),(-17,25*s,11)),((-21,29*s,19),(-23,28*s,19))],(0,.74,1.07),'Wing')
    else:
        side('main',-8,5*s,-13.51,12.71,14.31,35.11,4.6)
        hub('edge',(-8,5*s,2.61),7.9,4.4,10,Z)
        tube=(-8,5*s,5.37)
        hub('ink',tube,6.47,3.91,12,Z)
        for j in range(3):hub('edge',(-8,s*5,7.11+j*3.02),5.23-j*.59,3.64,10,Z)
        hub('lamp',(-8,5*s,15.24),3.29,1.78,10,Z)
        for j in range(4):
            side('metal',-8,5*s,-6-j*5.7,15.1,16.33,2.69,.93)
            box('lamp',-15.42,5*s,-7.68-j*5.7,.79,7.6,1.62)
        cable('silk',s,[(-10,6,-25),(-5,9,-34),(2,7,-36),(3,5,-27)],2.44)
def legs(i):
    part(key(i,11))
    sculpt('dark',[(-15,0,0,10,13,.63),(-12,0,0,14,17,.72),(-6,0,0,17,20,.67),(3,0,0,15.57,19,.61)],14,'Hips')
    sculpt('main',[(-7,0,0,17,19,.61),(-5.4,0,0,18.34,21.49,.59),(1,0,0,18.2,21.12,.61)],14,'Belt')
    face('metal',18.21,0,-3.4,3.71,13.2,8.63,1.41)
    face('ink',20.13,0,-3.28,2.11,9.77,6.23,1.11)
    rune(i,(21.19,0,-3.23),2.82)
    for s in sides:
        side('shell',-.78,20*s,-6.89,16.43,7.3,14.99,1.71)
        for j in range(3):
            band('edge' if j==0 else 'steel',s*23.42,1.46,[(-6,-3.3-j*3.75),(6,-3.3-j*3.75),(6,-5.21-j*3.75),(-6,-5.21-j*3.75)])
    for s in sides:
        j=12 if s<0 else 15
        part(key(i,j))
        sculpt('dark',[(-39,0,0,7.98,6.78,.76),(-31,0,0,9.26,8.38,.74),(-14,0,0,10.3,9.21,.77),(-5,0,0,10.63,9.17,.71),(2,0,0,9,7.46,.73)],14,'Leg')
        sculpt('main',[(-31,0,0,9.18,8.6,.8),(-27,0,0,10.73,9.94,.69),(-12,0,0,12.33,10.14,.68),(-7,0,0,11,9.43,.81)],12,'Thigh shield')
        face('edge',10.24,0,-19,4.56,12.71,20,3.18)
        face('dark',12.11,0,-19.63,1.86,7.46,12.77,1.91)
        for k in range(3):face('lamp' if not k else 'metal',13.24,0,-16.46-3*k,.87,4.62,1.54,.48)
        hub('steel',(0,0,-39),7.13,15.47,12,Y)
        hub('main',(0,8.39*s,-39),4.72,2.67,12,Y)
        part(key(i,j+1))
        sculpt('shell',[(-36,0,0,6.6,5.9,.73),(-25,0,0,7.31,6.51,.74),(-13,-1,0,9,7.61,.67),(1,1,0,7.25,6.82,.7)],14,'Greave')
        side('main',6.31,0,-15.12,7.31,13.7,28.15,3.41)
        face('metal',10.07,0,-13.06,2.47,10.48,23.14,2.39)
        face('ink',11.13,0,-17.18,1.67,5.22,12.29,1.34)
        face('lamp',11.98,0,-17,.92,2.11,8.46,.78)
        lens('edge',(8,0,-1.58),8.56,11.37,10)
        lens('shell',(12.41,0,-1.58),6.13,4.34,9)
        ribs((0,0,-32),Z,7.77,['steel','dark','edge'],10)
        part(key(i,j+2))
        side('dark',3.26,0,-5.21,23.67,14.06,11.66,3.34)
        side('ink',4.88,0,-10.06,28,15.52,3.88,1.53)
        side('main',12,0,-5.19,14.56,15.07,8.23,2.74)
        side('steel',17.21,0,-6.58,4.31,15.32,5.61,1.5)
        for k in range(3):box('metal',6.32+3.66*k,0,-2+k*.12,1.71,14,2.64)
        hub('edge',(0,6.21*s,-2.11),4.89,3.13,10,Y)
        hub('lamp',(0,7.67*s,-2.11),2.82,1.36,8,Y)


def dial(lamp):
    arc('main',(0,0,0),9.64,2.26,2.54,20)
    arc('metal',(.36,0,0),8.92,.73,2.82,18)
    arc(lamp,(0,0,0),6.82,.61,1.49,16,-136,127)
    for j in range(12):
        a=tau*j/12
        beam(lamp if j%3==0 else 'silver',(1.21,cos(a)*7.9,sin(a)*7.9),(1.47,cos(a)*9.16,sin(a)*9.16),.65 if j%3==0 else .29,n=5)
    beam('edge',(.13,-6.36,-4.76),(.13,6.36,4.76),.71,n=6)
    beam(lamp,(.21,3.91,-6.68),(.21,-3.91,6.68),.51,n=6)
    jewel('silver',(.56,0,0),3.47,4.12,3.44)
    jewel(lamp,(2.01,0,0),2.21,2.82,1.44)
def magnet(lamp):
    sculpt('silk',[(-8.92,0,0,1.9,1.9,1),(-6.27,0,0,5.79,5.79,1),(0,0,0,8.24,8.24,1),(6.27,0,0,5.79,5.79,1),(8.92,0,0,1.91,1.91,1)],12,'Magnet')
    for s in sides:
        hub('edge',(0,0,s*4.16),7.79,2.61,12,Z)
        hub(lamp,(0,0,s*7.01),5.21,1.21,12,Z)
    for j in range(6):
        a=tau*j/6
        sector(a)
        face('metal',7.49,0,0,1.87,4.63,8.63,1.29)
        face(lamp,8.31,0,0,1.22,2.14,5.09,.74)
    sector()
def saw(lamp):
    arc('ink',(0,0,0),10.97,2.01,2.11,18,axis=2)
    arc(lamp,(0,0,0),10.56,.73,2.42,18,axis=2)
    for j in range(9):
        sector(tau*j/9)
        loft('Carbide','edge' if j%3==0 else 'metal',[[(x,y,z) for x,y in [(9.91,-2.96),(12.18,-3.77),(13.98,-.19),(10.11,2.81)]] for z in (-.59,.59)])
    sector()
def hardware(i):
    n=roster[i].lower()
    part(key(i,10))
    if i==0:
        dial('lamp')
        part('echo_dial');dial('pulse')
    else:
        magnet('lamp')
        part('ferris_orb');magnet('pulse')
        part('ferris_saw');saw('pulse')
    part(n)
    y=-4.56
    box('dark',-6.68,-3.67,3.15,1.61,5.61,3.19,'Key')
    face('metal',-7.43,y,3.15,.42,5.17,4.9,1.14,'Buckle')
    face('ink',-7.73,y,3.15,.38,4.74,4.36,1.01,'Plate')
    if not i:
        for s in sides:
            plate('edge',-8.06,.41,[(y-1.14,3.15+s*.34),(y+1.14,3.15+s*.34),(y+2,3.15+s*1.89),(y-2,3.15+s*1.89)])
        rune(i,(-8.27,y,3.15),1.89)
    else:
        rune(i,(-8.19,y,3.15),1.93)
        jewel('warm',(-8.12,y,3.32),.58,.56,.68,6)
def build():
    models.clear()
    for i in range(2):
        torso(i)
        (echohead,ferrishead)[i]()
        for s in sides:arm(i,s);mantle(i,s)
        legs(i);hardware(i)
if __name__=='__main__':build();write()

