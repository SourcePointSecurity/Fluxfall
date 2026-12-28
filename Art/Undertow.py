"""Undertow / four kinetic landmarks. Units cm, Z vertical, +X outward."""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
names=('abyss','salt','bloom','caldera')
titles=('Bathysphere','Wind choir','Sporelight','Pressure house')
theme=(
    '0a1424 14314b 19758a 41cbd1 7d482f c48a4a f9ce83 fffaff',
    '25172a 5e3440 993828 d9753d 94724b d6a757 fceac0 fffaff',
    '151431 372358 692d91 c850bc 125957 38c5a2 b1f2db fffaff',
    '161821 2f3545 435d69 a4bdba 7f3221 d75927 eeb871 fffaff',
    '141e2a 233a45 17656b 60b7b9 995333 d2834b f7e1bf ffb84a')
glows=('4beaff','ffd371','71ffd3','ff7632','ffb84a')
tags=('ink','deep','paint','edge','clay','metal','glint','lit')
def colors(i,preview=False):
    c=dict(zip(tags,theme[i].split()))
    if preview:c['lit']=glows[i]
    return c
def themeof(name):
    if name.startswith('undertow_story'):return (int(name[-2:])-44)//2
    return 4 if name.endswith('_vent') else names.index(name.split('_')[1])
def filename(i,asset,low=False):return 'undertow_'+names[i]+'_'+asset+('_lo' if low else '')
def stage(i,asset):
    part(filename(i,asset,low),(0,0,380 if asset=='rotor' else 0))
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
def nutwheel(x,y,z,r,count,size=6,outer='metal'):
    for j in range(count):
        a=(j+.5)*tau/count
        gland(x,y+r*cos(a),z+r*sin(a),size,outer)
def torus(m,z,r,w,h,n=24,label='Race'):
    rim(m,(0,0,z),r,w,h,n,2,label=label)
def fit_after(index,mapper):
    for i in range(index,len(current)):
        title,m,vs,fs=current[i]
        current[i]=title,m,[mapper(*v) for v in vs],fs
def abyss():
    # Diver's clock. The lower hull and the portholes form a paired diving bell.
    stage(0,'base')
    column('deep',[(1,200),(42,lod(210,217)),(88,lod(178,190)),(255,lod(158,174)),(320,lod(113,117)),(373,72)],lod(22,9),tag='Pressure hull')
    column('metal',[(0,214),(24,214),(35,202)],lod(22,9),tag='Flange')
    column('clay',[(296,152),(314,154),(332,112)],lod(20,7),tag='Shoulder ring')
    windows=len(current)
    for k in range(2):
        sector(pi*k)
        p=(162,0,166)
        hub('ink',p,122,80,lod(22,9),X,'Diving blister')
        rim('metal',(208,0,166),123,25,50,lod(22,9),label='Bronze flange')
        oculus('paint',(204,0,166),[(0,102),(26,96),(42,64),(46,31)],lod(20,7),'Quartz eye')
        if low:
            rim('lit',(242,0,166),79,7,9,8)
            beam('lit',(251,-42,166),(251,-12,180),5,n=3)
            beam('lit',(251,-12,180),(251,9,147),5,n=3)
            beam('lit',(251,9,147),(251,40,166),5,n=3)
            continue
        rim('clay',(191,0,166),127,20,21,16)
        rim('lit',(232,0,166),99,6,6,20)
        rim('glint',(234,0,166),124,6,4,20)
        rim('edge',(245,0,166),72,8,6,18)
        nutwheel(234,0,166,110,8,6.6,'glint')
        # Bathymetry lines and needle pulse carved into the glass.
        for j in range(8):
            a=j*pi/4
            radial('edge',247,52,a,166,7,14 if j%2==0 else 7,3,'Division')
        for a,b in [((-43,166),(-22,166)),((-22,166),(-12,183)),((-12,183),(4,140)),((4,140),(16,173)),((16,173),(25,166)),((25,166),(49,166))]:
            beam('lit',(251,*a),(251,*b),3.1,n=5,label='Depth signal')
    fit_after(windows,lambda x,y,z:(x*.907,.91*y,192+.91*(z-166)))
    for k in range(2):
        sector(pi*k+pi*.5)
        column('paint',[(26,38,169,0,1),(253,38,169,0,1),(289,21,169,0,1)],lod(10,6),tag='Buoyancy tank')
        if low:continue
        for z in (62,226,251):
            hub('metal',(169,0,z),42,13,8,Z,'Belt')
        box('ink',207,0,146,11,31,127)
        box('lit',213,0,146,6,11,109)
        for j in range(4):
            box('metal',215,0,103+j*29,9,32,5)
        for s in sides:
            pipe('metal',[(136,s*76,48),(181,s*74,94),(201,s*61,216),(190,s*52,274),(150,s*47,311),(111,s*39,322)],11,7,'Air line')
            hub('clay',(197,s*62,204),14,16,8,Z)
    sector()
    if not low:
        torus('edge',47,211,9,9,20)
        torus('glint',312,157,9,5,16)
        for j in range(8):
            sector(j*tau/8)
            box('ink',204,0,56,12,21,38,'Drain')
            box('metal',211,0,56,5,11,30)
        sector()
    hub('ink',(0,0,364),98,40,lod(18,8),Z,'Socket')
    stage(0,'rotor')
    hub('metal',(0,0,403.25),86,38,lod(18,8),Z,'Drive')
    column('paint',[(406,53),(466,lod(91,102)),(537,91)],lod(14,7),tag='Medusa')
    # Scalloped umbrella: carved through the same five dominant scallops at both tiers.
    rings=[]
    for z,r,h in [(474,108,1),(490,lod(206,213),15),(534,lod(210,223),7),(599,154,4),(628,72,1),(637,25,0)]:
        ring=[]
        for j in range(lod(30,10)):
            a=j*tau/lod(30,10)
            ring.append(polar(r-h*cos(5*a)*.55,a,z+h*cos(5*a)))
        rings.append(ring)
    loft('Umbrella','paint',rings)
    for k in range(5):
        a=tau*k/5
        # Coral filaments descend further at the outside, remaining above rotor joint.
        path=[polar(175,a,516),polar(208,a+.19,472),polar(223,a+.41,437),polar(247,a+.63,413),polar(278,a+.82,436)]
        pipe('edge',path, [11,13,9,6,3] if not low else [17,19,15,9,5],lod(6,3),'Tendril')
        if low:
            beam('lit',path[-2],add(path[-1],polar(3,a+.82,4)),6,3,4,'Fire tip')
            continue
        pipe('lit',[polar(167,a+.13,511),polar(197,a+.24,472),polar(210,a+.46,431),polar(238,a+.66,409),polar(268,a+.85,431)],4,5,'Lure')
        beam('glint',path[-1],polar(283,a+.89,458),7,2,5,'Anther')
        for j in range(2):
            b=a+j*tau/10
            points=[polar(28,b,636),polar(97,b,625),polar(157,b,600),polar(214,b,536),polar(211,b,494+14*cos(5*b))]
            pipe('clay' if not j else 'edge',points,10 if not j else 5,6,'Bell rib')
            if not j:
                pipe('lit',[add(p,polar(6,b,6)) for p in points],3.2,4,'Cap line')
        a+=pi/5
        pipe('deep',[polar(197,a-.08,488),polar(223,a+.12,457),polar(243,a+.19,449)],10,5,'Gills')
        beam('lit',polar(235,a+.18,452),polar(257,a+.29,460),7,4,5)
    torus('lit',533,216,12,10,lod(26,10))
    if not low:
        torus('metal',547,209,12,13,20)
        for j in range(10):
            sector(j*pi/5)
            plate('edge',202,11,[(-28,519),(0,490),(28,519),(0,545)],'Medallion')
            hub('lit',(212,0,516),9,12,7)
        sector()
        hub('glint',(0,0,638),45,12,18,Z)
    hub('lit',(0,0,642),23,14,lod(10,5),Z)

def crystal(m,x,y,start,radius,tall,dx=0,dy=0,n=5,tip=.18,tag='Salt fang'):
    column(m,[(start,radius,x,y,1),(start+tall*.65,radius*.81,x+dx*.68,y+dy*.68,.91),
              (start+tall,tip*radius,x+dx,y+dy,.75)],n,twist=.24,tag=tag)
def salt():
    # Cut monolith beneath a fork of strings. High-contrast sunrise visible on both approaches.
    stage(1,'base')
    column('clay',[(0,211),(27,211),(43,169)],lod(12,8),pi/8,'Masonry')
    column('glint',[(27,174),(92,lod(184,201)),(294,lod(126,143)),(329,117)],lod(10,6),pi/6,'Saltstone')
    column('deep',[(292,134),(351,81),(384,94)],lod(10,6),pi/6,'Soundbox')
    for k in range(2):
        sector(pi*k)
        # Radial gnomon enclosed in a squat red triangular sail.
        plate('paint',139,84,[(-142,72),(142,72),(93,197),(0,330),(-93,197)],'Sun gate',.85)
        plate('deep',182,11,[(-120,81),(120,81),(0,302)],'Inlaid triangle')
        p=(193,0,164)
        ring=(radians(3),radians(177))
        rim('metal',p,89,20,22,lod(18,7),arc=ring,label='Solstice arc')
        hub('edge',(194,0,164),54,19,lod(20,8),label='Sun')
        beam('lit',(206,-100,157),(206,100,157),6,n=lod(6,4),label='Sunrise')
        if low:
            plate('metal',207,14,[(-9,152),(0,271),(9,152)],'Gnomon')
            for s in sides:
                plate('glint',189,22,[(s*y,z) for y,z in [(83,77),(101,76),(86,205),(11,305)]],'Chalk groove')
            for j in range(3):
                box('paint',205,-3*j,107+j*15,9,80+26*j,7,'Horizon')
            sector(pi*k+pi/2)
            box('deep',132,0,224,51,135,121,'Organ pipe')
        if not low:
            plate('clay',194,18,[(-108,89),(108,89),(75,144),(-75,144)],'Almanac')
            for j in range(13):
                a=(j+1)*pi/14
                radial('ink',205,80,a,164,5,13 if j%3==0 else 8,4,'Hour tick')
            for j,w in enumerate((81,116,137,151)):
                box('paint',205,-3*j,104+j*12,9,w,6,'Horizon')
            rim('edge',(193,0,164),98,6,13,18,arc=ring,label='Iridium')
            plate('metal',207,14,[(-9,152),(0,271),(9,152)],'Gnomon')
            for s in sides:
                plate('glint',189,22,[(s*y,z) for y,z in [(83,77),(101,76),(86,205),(11,305)]],'Chalk groove')
                for j in range(3):gland(203,s*(76-19*j),96+15*j,6,'metal')
            for j in range(8):
                x=-110+j*31
                box('clay',146,x,59,66,22,24,'Dentil')
                box('metal',181,x,56,7,11,9)
            for j in range(4):
                a=k*pi+pi/2
                sector(a)
                t=(-1.5+j)*36
                box('deep',132,t,208+12*j,53,31,136-8*j,'Organ pipe')
                box('metal',160,t,226+12*j,9,17,107-8*j)
                box('ink',167,t,231+12*j,7,7,66)
            sector(pi*k)
        # Salt pan evaporation blades.
        sector(pi*k+pi/2)
        for j,(x,y,z,r,dx,dy) in enumerate([(148,62,179,25,43,31),(157,6,284,25,58,-18),(155,-49,161,36,47,-36)]):
            crystal('edge' if j==1 else 'glint',x,y,16,r,z,dx,dy,lod(6,4))
            if not low:
                crystal('metal',x+17,y+3,21,r*.54,z*.74,dx,dy)
                crystal('glint',x+8,y-18,19,r*.57,z*.51,dx*.88,dy*.56)
    sector()
    if not low:
        for k in range(8):
            sector(pi*(k+.5)/4)
            box('deep',186,0,39,46,28,44,'Chisel')
            plate('metal',210,7,[(-10,26),(10,26),(10,43),(0,57),(-10,43)])
        sector()
        torus('paint',323,119,28,17,20)
        torus('glint',359,99,16,14,20)
    stage(1,'rotor')
    column('metal',[(384.25,85),(417,78),(437,43),(582,24),(613,31)],lod(14,6),tag='Axis')
    crystal('lit',0,0,586,21,62,n=lod(9,5))
    for k in range(3):
        sector(2*pi*k/3+.27)
        # Sweep a convex bridge bed to each wing tip, then run strings from saddle to shoe.
        band('paint',0,57,[(17,407),(167,393),(257,437),(237,464),(127,437),(19,450)],'Soundboard',.89)
        band('clay',0,33,[(182,418),(233,432),(288,632),(248,614)],'Outer limb')
        band('edge',0,21,[(23,496),(106,542),(273,623),(228,626),(65,557)],'Arch')
        if low:
            band('glint',-17,8,[(201,448),(220,461),(278,619),(255,607)],'Arm strip')
            band('metal',-29,11,[(42,419),(151,405),(215,427),(189,434),(136,422),(57,439)],'Bridge')
            strap('paint',[((242,t,604-4*j),(233,t,538+j*18)) for j,t in enumerate((7,42,122))],(5,0,0),'Pennant')
            for j in range(4):
                x=65+j*40
                beam('lit' if not j else 'metal',(x,0,431),(x+40,0,536+j*21),4,n=3,label='String')
            continue
        for s in sides:
            band('glint',17*s,8,[(201,448),(220,461),(278,619),(255,607)],'Arm strip')
            band('metal',s*29,11,[(42,419),(151,405),(215,427),(189,434),(136,422),(57,439)],'Bridge')
            band('deep',s*19,9,[(75,538),(107,543),(252,619),(230,620)],'Crown')
            for j in range(3):
                x=160+27*j
                band('lit',21*s,6,[(x,561+13*j),(x+13,572+13*j),(x+4,581+13*j),(x-7,570+13*j)],'Tension cue')
        # Staggered lower brace and an escalating row of tuned strings.
        for j in range(6):
            x=54+j*27
            y=-9+3*j
            q=(x,y,441-13*sin(j*pi/5))
            t=(x+27,y,535+14*j)
            beam('lit' if j in (0,5) else 'glint',q,t,3.61,2.57,5,'String')
            hub('deep',t,8,37,7,Y,'Tuner')
            hub('metal',add(t,(0,-22.5,0)),6,11,6,Y,'Key')
            hub('metal',q,8,14,6,Z,'Eyelet')
        for a,b,r in [(246,583,12),(212,439,15),(69,424,13)]:
            hub('ink',(a,0,b),r,65,8,Y,'Vane joint')
            for s in sides:hub('metal',(a,s*33,b),r*.65,6.4,6,Y,'Pin')
        # A short crimson pennant on the upwind face gives the motion a direction.
        strap('paint',[((242,t,604-4*j),(233,t,538+j*18)) for j,t in enumerate((7,35,82,122))],(5,0,0),'Pennant')
    sector()
    if low:
        for j in range(6):
            sector(pi*j/3)
            beam('edge',(23,0,559),(57,0,635),11,4,4,'Prong')
        sector()
    if not low:
        torus('deep',479,48,15,17,16)
        torus('metal',496,46,17,7,16)
        for j in range(6):
            sector(pi*j/3)
            beam('edge',(28,0,569),(57,0,635),10,3,6,'Prong')
        sector()

def frond(a,start,length,radius,spread,bend,lift,width,m='paint',label='Frond'):
    # Folded lanceolate sheets with a raised keel. Keep distinct near and distant tips.
    path=[];spine=[]
    for u,w in ([(0,.17),(.44,1),(1,.08)] if low else [(0,.17),(.27,.8),(.53,1),(.81,.66),(1,.06)]):
        angle=a+bend*u
        p=polar(radius+spread*u,angle,start+u*length-lift*sin(pi*u))
        axis=polar(width*w,angle+pi*.5,0)
        r=polar(7*w,angle,6*w)
        path.append([sub(p,axis),add(p,r),add(p,axis),sub(p,mul(r,.7))])
        spine.append(add(p,r))
    loft(label,m,path)
    return spine
def fruit(x,y,z,r,h,drift):
    # Faceted, translucent-looking caps with a narrow glowing underside.
    n=lod(9,5)
    pipe('deep',[(x,y,z),(x+drift*.64,y,z+h*.6),(x+drift,y,z+h)],(r*.29,r*.23,r*.35),lod(6,4),'Stalk')
    x+=drift;z+=h
    column('paint',[(z,r,x,y,1),(z+.33*r,r*.81,x,y,1),(z+.64*r,r*.38,x,y,.92)],n,tag='Spore cap')
    column('lit',[(z-4,r*.76,x,y,1),(z+3,r*1.03,x,y,1)],n,tag='Luciferin')
    if not low:column('edge',[(z+.54*r,r*.45,x,y,1),(z+.68*r,r*.35,x,y,.9)],n,tag='Veil')
def bloom():
    stage(2,'base')
    # Sheared basalt and curving roots. Avoid regular cylinder silhouettes.
    column('ink',[(0,194),(83,lod(173,189)),(256,lod(136,151)),(332,107)],lod(9,7),twist=.38,tag='Obsidian')
    column('deep',[(131,132),(302,108),(352,lod(57,78)),(384,66)],lod(11,6),tag='Heartwood')
    for k in range(6):
        sector(k*pi/3+.36)
        v=(137,217,177,149,234,166)[k]
        column('deep',[(2,53,152,0,1.16),(v,39,164,1,1.26),(v+16,35,164,1,1.26)],lod(6,4),twist=.22,tag='Basalt')
        if not low:
            crystal('ink',135,57,14,36,v*.68,41,12,6,.78,'Basalt')
            column('paint',[(v+13,35,164,1,1.22),(v+22,30,160,1,1.21)],6,twist=.22,tag='Vein')
        spine=frond(.5,22,v+85,177,lod(54,61),.11,47,lod(39,54),('paint' if k%2 else 'clay'),'Reed')
        if low:
            pipe('metal',[(128,0,309),(216,12,v),(185,71,26)],16,4,'Rhizome')
        if not low:
            pipe('metal' if k%2 else 'edge',spine,[4,8,6,4,1],4,'Reed vein')
            path=[polar(r,a,z) for r,a,z in [(118,.08,316),(197,.1,v+44),(211,.2,v-36),(203,.39,v*.57),(201,.6,55),(186,.79,11)]]
            pipe('metal',path,(21,14,11,10,12,6),6,'Rhizome')
            pipe('glint',[add(p,(9,4,0)) for p in path],4,4,'Silver bark')
        if k%2==0:
            fruit(127,4,v-6,lod(48,54),117,50)
            if low:
                beam('paint',(164,-26,v-24),(235,-31,v+63),13,25,4)
                hub('edge',(228,-31,v+68),32,22,5,Z)
            if not low:
                fruit(165,-31,v-17,28,84,66)
                fruit(134,48,v+5,24,38,47)
        elif low:
            beam('paint',(164,0,v-6),(207,0,v+68),16,25,4)
        elif not low:
            fruit(174,0,v+3,29,51,30)
    sector()
    if not low:
        torus('metal',359,75,19,13,16,'Root collar')
        for j in range(6):
            spine=frond(j*pi/3,215,161,108,-7,.5,20,63,'paint','Nectary')
            pipe('lit',spine,[4,6,7,4,1],5,'Edge light')
    stage(2,'rotor')
    column('clay',[(384.25,62),(438,lod(84,96)),(522,137),(552,65)],lod(13,7),tag='Woven stem')
    # Three outward-folding gilled petals. Bright crests face above, gills read from below.
    for k in range(3):
        sector(k*tau/3+.27)
        for band_id in range(2):
            profile=([(35,42,505),(91,87,535),(148,132,554),(199,139,551),(227,115,543),(258,87,514),(269,23,486)]
                if not band_id else [(32,41,546),(111,65,590),(153,60,616),(205,28,620)])
            if low:profile=profile[::2] if not band_id else profile
            layers=[]
            for j,(x,w,z) in enumerate(profile):
                layers.append([(x,-w,z),(x,-.44*w,z+21),(x,0,z+26),(x,.44*w,z+21),(x,w,z),(x,.46*w,z-16),(x,-.46*w,z-16)]
                  if not low else [(x,-w*1.07,z),(x,0,z+29),(x,w*1.07,z),(x,0,z-20)])
            loft('Gilled ray' if not band_id else 'Calyx','paint' if not band_id else 'edge',layers)
            if not low:
                for s in sides:
                    pipe('edge' if not band_id else 'paint',[(x,s*w,z) for x,w,z in profile],6,5,'Lobed edge')
            if band_id:continue
            for t in ((0,) if low else (-.82,-.49,0,.49,.82)):
                pipe('lit' if abs(t)<.51 else 'metal',[(x,t*w,z-19+(abs(t)**3)*16) for x,w,z in profile],
                    9 if low else 5,4,'Gills')
            if not low:
                for j in range(5):
                    a=(j-2)*.34
                    column('glint',[(570-9*abs(a),13,186,a*105,1),(581-9*abs(a),8,186,a*105,1)],6,tag='Pollen')
        if low:pipe('edge',[(65,35,491),(194,149,424),(214,177,462)],13,4,'Filament')
        spine=frond(1.05,414,166,56,206,.34,74,52,'metal','Sepal')
        if not low:
            pipe('lit',spine,[3,4,6,5,1],4,'Vein')
            for j in range(2):
                t=(j-.5)*.51
                path=[polar(r,angle+t,z) for r,angle,z in [(112,.44,499),(174,.62,461),(236,.66,422),(266,.77,442)]]
                pipe('edge' if j else 'clay',path,(13,12,8,4),6,'Filament')
                x,y,z=path[-1];crystal('lit',x,y,z-4,11,39,3,5,6,.24,'Anther')
    sector()
    crystal('lit',0,0,514,37,132,n=lod(12,5),tip=.26,tag='Spore')
    if not low:
        for j in range(5):
            sector(j*tau/5)
            path=[(29,0,543),(55,-18,593),(69,-12,626)]
            pipe('metal',path,(11,7,4),5)
            crystal('glint',69,-12,623,9,18,4,2,6,.42,'Pod')
        sector()

def caldera():
    # Eruption regulator, quenched steel and exposed copper. Two firebox shutters.
    stage(3,'base')
    crown('deep',0,0,24,lod(337,316),lod(337,316),48,69,'Bed')
    column('ink',[(31,169),(287,154),(365,113)],lod(16,8),tag='Crucible')
    column('metal',[(331,131),(354,137),(369,108),(384,94)],lod(16,7),tag='Collar')
    for k in range(2):
        sector(k*pi)
        face('paint',149,0,165,74,244,271,37,'Smelter')
        face('ink',185,0,161,38,191,209,26,'Coke drawer')
        face('lit',205,0,158,5,131,152,19,'Slag')
        for j in range(4):
            box('clay',207,0,105+36*j,19,152,23,'Vent vane')
        if not low:
            plate('metal',157,63,[(-128,262),(128,262),(93,317),(-93,317)],'Mantel')
            plate('deep',191,15,[(-101,274),(101,274),(86,305),(-86,305)],'Mantel recess')
            for j in range(9):
                y=-82+j*20
                plate('glint',198,8,[(y,278),(y+8,278),(y+16,300),(y+8,300)],'Warning')
            for s in sides:
                face('paint',211,s*81,163,24,23,156,9,'Door')
                for j in range(4):
                    hub('edge',(223,s*81,109+36*j),6.5,7,6)
                pipe('clay',[(183,s*89,243),(209,s*89,277),(211,s*74,292),(189,s*60,328),(113,s*61,340)],12,7,'Gas return')
            for j in range(4):box('metal',217,0,115+36*j,6,149,6,'Lip')
            for s in sides:
                hub('clay',(211,s*36,250),16,15,10)
                hub('glint',(219,s*36,250),11,8,6)
            box('ink',204,0,251,19,34,6)
            box('lit',214,0,251,4,25,4)
        sector(pi*k+pi/2)
        # Secondary boiler and return legs are readable above the steam.
        column('clay',[(22,43,162,0,1),(129,lod(62,69),168,0,1),(258,lod(62,71),168,0,1),(320,42,161,0,1)],lod(13,6),tag='Boiler')
        hub('deep',(166,0,319),53,19,lod(13,6),Z,'Stack')
        if low:
            for s in sides:
                pipe('metal',[(122,s*78,42),(178,s*116,158),(204,s*95,271),(159,s*33,325)],19,4,'Steam conduit')
            hub('glint',(225,0,180),37,31,7,X,'Pressure dial')
        if not low:
            for z in (117,238):
                hub('paint',(168,0,z),68,17,14,Z,'Boiler ring')
                hub('glint',(168,0,z+5),70,5,14,Z,'Lip')
            for s in sides:
                pipe('metal',[(122,s*78,42),(146,s*106,87),(182,s*109,143),(201,s*101,256),(188,s*73,315),(159,s*33,325)],22,7,'Steam conduit')
                hub('ink',(198,s*104,229),24,17,8,Z,'Knuckle')
            hub('ink',(225,0,180),45,31,16,X,'Pressure dial')
            rim('metal',(241,0,180),44,9,12,16)
            lens('glint',(242,0,180),34,14,12)
            beam('ink',(250,-7,173),(250,13,206),4,2,5,'Needle')
            hub('metal',(250,0,180),8,7,8)
            for j in range(5):
                a=pi/6+j*pi/6
                radial('deep',249,28,a,180,9,7,4)
    sector()
    if not low:
        for k in range(8):
            sector((k+.5)*pi/4)
            beam('paint',(129,0,316),(59,0,374),19,11,5,'Brace')
        sector()
    stage(3,'rotor')
    column('deep',[(384.25,97),(425,107),(469,52),(602,52)],lod(16,7),tag='Mainshaft')
    column('clay',[(555,63),(602,95),(631,104),(644,86)],lod(16,8),tag='Hotwell')
    torus('lit',645,89,18,9,lod(21,9),'Exhaust')
    for k in range(3):
        sector(k*tau/3+.31)
        # Counterweight yoke, articulated pin and hammered sphere.
        beam('paint',(43,0,420),(201,0,546),lod(23,34),lod(17,26),lod(8,4),'Drive rod')
        beam('metal',(32,0,593),(215,0,530),lod(16,22),lod(18,22),lod(8,4),'Governor')
        hub('deep',(216,0,537),40,73,lod(12,5),Y,'Axle')
        column('metal',[(479,21,222,0,1),(528,lod(61,66),222,0,1),(568,lod(44,51),222,0,1),(lod(581,591),lod(17,29),222,0,1)],lod(14,6),tag='Flyweight')
        if low:hub('ink',(222,0,535),24,156,5,Y,'Pin')
        if not low:
            rim('ink',(222,0,524),64,9,18,16,2)
            rim('lit',(222,0,532),65,8,6,16,2)
            hub('clay',(222,0,574),43,19,12,Z,'Cap')
            for s in sides:
                hub('ink',(215,56*s,535),24,38,10,Y,'Pin')
                hub('edge',(215,77*s,535),16,19,8,Y,'Stop')
                band('edge',s*17,8,[(55,573),(64,599),(192,546),(180,537)],'Strip')
                pipe('clay',[(79,20*s,409),(138,26*s,435),(178,26*s,467),(211,25*s,508)],10,6,'Locking arm')
            cap=[(181,574),(233,590),(255,596),(242,569)]
            band('deep',0,44,cap,'Lock')
            for j in range(3):
                x=97+j*34
                hub('glint',(x,0,465+26*j),13,50,6,Y,'Rivet')
        sector(k*tau/3+1.24)
        beam('clay',(84,0,429),(151,0,482),14,12,lod(6,4),'Regulator')
        if not low:
            for j in range(3):
                beam('glint',(45,0,432+31*j),(123,0,449+19*j),6,4,6,'Fins')
            pipe('metal',[(111,0,422),(159,0,429),(173,0,472),(150,0,501),(86,0,538),(43,0,545)],8,6,'Bleeder')
    sector()
    for j in range(3):
        sector(j*tau/3+.31)
        box('paint',111,0,420,73,17,13,'Spoke')
    sector()
    torus('metal',422,149,18,19,lod(24,9),'Flywheel')
    if not low:
        for j in range(3):
            torus('paint',471+j*30,65,17,14,16,'Fin')
        torus('lit',612,101,9,10,20,'Header')

def arrow(x,y,z,span,accent='lit'):
    # Shared downward relief at every traversal opening and vent.
    for s in sides:
        plate(accent,x,3,[(y+s*span*d,z+span*h) for d,h in [(0,-.41),(.94,.1),(.94,.42),(0,-.09)]],'Threshold')
def gate(i):
    stage(i,'portal')
    for s in sides:
        face('deep',18,s*271,156,34,68,304,11,'Column')
        face('ink',26,s*272,29,52,73,58,9,'Plinth')
        face('metal',39,s*271,50.25,24,69,12,3,'Seal')
        box('lit',38,s*242,166,9,7,212,'Guide')
        if i!=2:
            plate('paint',54,8,[(s*v,z) for v,z in [(244,11),(298,7),(301,19),(298,44),(248,44)]],'Kickplate')
            for j in range(3):
                v=254+j*14
                plate('edge' if j!=1 else 'glint',58,5,[(s*(v+dv),z) for dv,z in [(-4,17),(3,17),(12,39),(5,39)]],'Cleat')
            box('metal',55,271*s,48,7,53,6,'Sill')
        else:
            box('metal',54,271*s,13,7,53,6,'Sill')
        if i in (1,3):
            box('ink',47,s*242,166,12,8,181,'Lamp bed')
            box('lit',54,s*242,166,5,5,176,'Wayfinder')
    face('deep',22,0,308,44,597,43,8,'Lintel')
    face('ink',43,0,311,13,514,31,7,'Socket')
    for s in sides:
        box('lit',49,s*161,306,8,184,6,'Wayfinder')
        box('metal',49,s*138,319,5,142,4,'Inlay')
    face('clay',52,0,312,18,108,46,6,'Lock')
    face('ink',62,0,311,8,85,34,7,'Lock recess')
    arrow(67,0,311,27)
def pressure_gate():
    gate(0)
    for s in sides:
        y=271*s
        pipe('metal',[(26,y,33),(43,y,76),(41,y,246),(52,y,283),(53,s*255,315),(53,s*221,324),(52,s*72,324)],11,7,'Hydraulic return')
        for j in range(3):
            face('paint',52,y,92+j*51,29,37,42,7,'Counterweight')
            face('lit',65,y,92+j*51,7,8,32,3,'Level')
        for z in (67,215,279):
            hub('glint',(43,y,z),16,9,8,Z,'Buckle')
        # Small hydraulic windows centered in the clear shoulder margin.
        hub('ink',(49,y,250),34,27,12)
        rim('metal',(63,y,250),32,9,13,16)
        lens('paint',(63,y,250),23,15,12)
        hub('edge',(70,y,250),12,5,9)
        nutwheel(70,y,250,28,4,3,'glint')
        plate('edge',38,7,[(s*a,z) for a,z in [(268,302),(295,294),(309,308),(307,334),(275,339)]],'Hinge')
        for j in range(4):
            x=s*(81+38*j)
            box('paint',53,x,322,29,12,35,'Block')
            box('glint',66,x,325,8,5,20,'Notch')
def wind_gate():
    gate(1)
    for s in sides:
        y=s*272
        for j in range(3):
            z=54+64*j
            plate('paint' if j!=1 else 'edge',47+j,32,[(y+s*v,z+h) for v,h in [(-22+j,2),(32,6),(23,44),(-22+j,70)]],'Carved sail')
            plate('metal',63,12,[(y+s*v,z+h) for v,h in [(-19,45),(26,23),(23,35),(-19,63)]],'Wing')
            gland(69,y,22+z,6,'glint')
        for j in range(5):
            v=y+s*(j*8-17)
            beam('glint',(69,v,78),(69,v,300-j*5),1.7,n=4,label='String')
            hub('clay',(67,v,69),4.1,18,6,Z,'Peg')
        plate('glint',39,23,[(s*a,z) for a,z in [(241,275),(295,229),(306,258),(308,330),(265,338),(213,322)]],'Wind brace')
        plate('clay',52,18,[(s*a,z) for a,z in [(248,283),(296,248),(298,320),(258,315)]],'Sun shadow')
        hub('metal',(63,s*276,292),22,12,12)
        hub('lit',(69,s*276,292),12,8,9)
        for j in range(5):
            y=s*(71+31*j)
            plate('edge',48,11,[(y+s*a,z) for a,z in [(-11,314),(1,321),(11,338),(-11,329)]],'Flag')
            plate('glint',54,12,[(y+s*a,z) for a,z in [(-11,304),(10,304),(7,315),(-10,315)]],'Flag')
        box('glint',45,s*141,294,13,164,6,'Reveal')
        for j in range(4):
            y=s*(91+j*32)
            box('lit',61,y,307,7,21,5,'Slit')
            box('deep',61,y,314,7,21,5,'Tray')
        for j in range(3):
            gland(56,s*289,28+j*64,5,'clay')
def grotto_gate():
    gate(2)
    for s in sides:
        y=270*s
        for j in range(3):
            x=48+5*j;v=y+s*(j*17-12)
            crystal('paint' if j!=2 else 'clay',x,v,26+2*j,18,91+28*j,3,-7*s,5,.23,'Calcite')
        for j in range(2):
            path=[(46,s*276,58),(44,s*263,115),(47,s*282,175),(44,s*266,225),(46,s*278,283),(49,s*228,317)]
            path=[(x+8*j,y+s*10*j,z-9*j) for x,y,z in path]
            pipe('metal' if not j else 'paint',path,[6,10,11,9,9,6],5,'Tendril')
        for j in range(4):
            # Bloom clusters held against the doorjamb.
            z=139+43*j
            fruit(44,s*(272+8*(-1)**j),z,20,30,12)
        for j in range(4):
            y=s*(75+j*45)
            plate('paint' if j%2 else 'clay',47,22,[(y+s*v,z) for v,z in [(-18,323),(-3,309),(25,317),(28,331),(9,338)]],'Basalt shard')
            plate('glint',60,5,[(y+s*v,z) for v,z in [(-14,324),(21,322),(2,331)]],'Vein')
        pipe('edge',[(60,s*279,231),(42,s*256,274),(49,s*227,318),(61,s*146,330),(58,s*60,321)],6,4,'Spore trail')
def thermal_gate():
    gate(3)
    for s in sides:
        y=272*s
        column('clay',[(39,19,49,y,1),(93,22,49,y,1),(197,23,49,y,1),(227,15,49,y,1)],10,tag='Feed')
        for z in (78,190,220):
            hub('edge',(49,y,z),26,11,9,Z,'Silver band')
        for j in range(4):
            box('ink',70,y,102+21*j,11,32,14,'Vent')
            box('lit',75,y,103+21*j,6,25,7,'Grille')
        pipe('metal',[(51,y,228),(53,y,297),(51,s*251,326),(52,s*192,324),(49,s*64,326)],11,6,'Feed')
        hub('ink',(51,y,264),31,29,12)
        rim('clay',(68,y,264),31,6,11,14,label='Valve')
        hub('edge',(67,y,264),9,19,8)
        for a in range(3):
            t=a*tau/3+.52
            beam('metal',(67,y,264),(67,y+29*cos(t),264+29*sin(t)),4,n=4)
        for j in range(5):
            y=s*(74+39*j)
            box('clay',52,y,322,29,19,30,'Block')
            box('edge',66,y,325,7,7,22,'Notch')
            gland(68,y,314,4)
        plate('paint',24,23,[(s*y,z) for y,z in [(244,312),(276,282),(309,299),(300,338),(265,338)]],'Casting')
def vent():
    part('undertow_vent')
    column('deep',[(0,41),(12,41),(23,26)],10,tag='Shoe')
    column('paint',[(21,25),(78,22),(111,18)],8,tag='Housing')
    face('ink',13,0,92,36,53,58,9,'Console')
    face('metal',29,0,93,9,45,50,6,'Seat')
    rim('lit',(33,0,93),19,4,5,14,label='Signal')
    hub('deep',(33,0,93),14,6,10)
    arrow(37,0,93,10)
    for s in sides:
        pipe('edge',[(12,s*22,16),(6,s*28,41),(-6,s*28,107),(-4,s*24,119),(8,s*21,121)],5,5,'Conduit')
    for j in range(3):
        box('ink',24,0,34+j*10,5,21,7,'Slot')
        box('lit',26,0,34+j*10,5,15,3,'Status')
def build():
    global low
    models.clear()
    for low in (True,False):
        for f in (abyss,salt,bloom,caldera):f()
    for f in (pressure_gate,wind_gate,grotto_gate,thermal_gate,vent):f()
if __name__=='__main__':
    build();write()
