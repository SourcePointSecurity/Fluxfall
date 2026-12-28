"""Cistern studio. Meters expressed as centimeters. +X outward, +Y right, +Z up."""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians,hypot
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
names=('reservoir','clock')
titles=('Tidal reservoir','Solar clepsydra')
theme=('111928 142f40 196168 379e99 7d483d cf8842 f2c470 ecdfbf fff0ff ff355c',
       '22233b 343566 29838c 64d9c6 c76440 aa6e39 f8bd48 f7e8c7 fff0ff ff355c')
glows=('77f7e4','ffe58a')
active=('fcfeec','fcfeec')
tags=('ink','deep','paint','edge','clay','metal','gold','glint','lit','key')
def colors(i,preview=False):
    c=dict(zip(tags,theme[i].split()))
    if preview:c['lit']=glows[i];c['key']=active[i]
    return c
def themeof(name):return names.index(name.split('_')[1])
def filename(i,asset,low=False):return 'cis_'+names[i]+'_'+asset+('_lo' if low else '')
def stage(i,asset):
    part(filename(i,asset,low),(22,0,106) if asset=='valve' else (0,0,470 if asset=='rotor' else 0))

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

def tip(m,x,y,z,w,h,d=3,label='Lozenge'):
    plate(m,x,d,[(y-w,z),(y,z-h),(y+w,z),(y,z+h)],label,.86)
def vane(m,p,q,w,xaxis,label='Petal'):
    # Ridged patinated leaf, arched towards its normal.
    mid=mul(add(p,q),.5)
    u=unit(sub(q,p));n=unit(cross(u,xaxis));v=cross(n,u)
    pts=[p,add(mid,mul(v,w)),q,add(mid,mul(v,-w)),add(mid,mul(n,w*.35)),add(mid,mul(n,-w*.18))]
    solid(label,m,pts,[(4,j,(j+1)%4)for j in range(4)]+[(5,(j+1)%4,j)for j in range(4)])
def ico(m,p,r,axis=Z,n=8):
    beam(m,add(p,mul(axis,-r*.56)),p,r*.63,r,n,'Knot')
    beam(m,p,add(p,mul(axis,r*.56)),r,r*.63,n,'Knot')
def shell(m,rows,x,y,n=10,label='Clay'):
    column(m,[(z,r,x,y,w)for z,r,w in rows],n,tag=label)
def stripe(m,x,y,z,h,d=3):
    plate(m,x,d,[(y-6,z-h/2),(y+1,z-h/2),(y+6,z+h/2),(y-1,z+h/2)],'Chisel')
def diamond(m,x,y,z,r,h,d=6):
    pts=[(y-r,z),(y,z+h),(y+r,z),(y,z-h)]
    loft('Diamond',m,[[(x+u,y+(a-y)*s,z+(b-z)*s) for u,s in [(-d/2,1),(d/2,1),(d/2,.69),(-d/2,.69)]]for a,b in pts],True)
def voussoir(x,y,z,outer,inner,a,b,d,m,tag='Voussoir',bevel=0):
    pts=[(y+r*cos(t),z+r*sin(t))for r,t in [(inner,a),(outer,a),(outer,b),(inner,b)]]
    plate(m,x,d,pts,tag,1-bevel)

def rhythm(m,r,y,z,w,d,h):
    # Upright chamfered drip moulding with taper.
    plate(m,r,d,[(y-w*.53,z+h*.27),(y-w*.36,z-h*.37),(y,z-h*.51),(y+w*.36,z-h*.37),(y+w*.53,z+h*.27),(y,z+h*.49)],'Drip',.8)
def hubcap(x,y,z,r,bulb=True):
    hub('ink',(x,y,z),r,12,lod(12,7))
    if not low:
        rim('metal',(x+5,y,z),r*1.05,r*.18,7,16)
        hub('gold',(x+7,y,z),r*.61,6,8)
    hub('lit' if bulb else 'edge',(x+9,y,z),r*.47,8,lod(10,5))
def scallop(m,x,y,z,r,depth,n=7,lower=0):
    plate(m,x,depth,[(y-r,z+lower),(y+r,z+lower)]+[(y+r*cos(a*pi/n),z+r*sin(a*pi/n)+1) for a in range(n+1)],'Recess')
def drum(i):
    if not i:
        tiers('ink',[(0,294),(16,307),(40,299),(52,262)],20,'Pressure pad')
        axle('metal',42,302,13,24)
        tiers('deep',[(36,249),(101,225),(254,173),(385,201),(430,234)],18,'Caisson')
        tiers('paint',[(377,202),(396,264),(426,271),(441,251)],20,'Track')
        axle('metal',lod(435,432),lod(268,273),lod(14,22),lod(24,20))

        axle('ink',452,196,32,20)

        if not low:
            iris('gold',21,307,8,5,30)
            axle('ink',402,272,14,30)
            iris('edge',410,274,8,6,30)
            for j in range(18):
                sector(tau*(j+.5)/18)
                box('gold' if j%3==0 else 'metal',269,0,419,12,45,16,'Turn rack')
            sector()
    else:
        tiers('clay',[(0,274),(16,289),(42,275),(59,239)],24,'Stereobate')
        axle('glint',45,284,13,24)
        tiers('deep',[(43,221),(83,156),(228,135),(360,157),(426,171)],16,'Water shaft')
        tiers('glint',[(373,174),(391,213),(422,222),(444,204)],20,'Cornice')
        axle('metal',454,151,28,20)
        if not low:
            iris('gold',27,286,9,6,30)
            axle('paint',423,226,16,24)
            iris('gold',427,228,6,4,24)
            for j in range(24):
                sector((j+.5)*tau/24)
                box('metal' if j%2 else 'clay',217,0,399,19,39,15,'Dentil')
            sector()
def reservoir():
    drum(0)
    for j in range(6):
        sector(j*tau/6)
        # Six flying struts rise on flared pressure shoes.
        side('paint',271,0,78,94,93,82,20)
        band('paint',0,52,[(141,215),(218,333),(254,291),(303,73),(212,69)],'Buttress')
        band('glint',0,56,[(185,242),(204,380),(249,383),(268,323),(238,254)],'Hinge block')
        if low:
            hub('lit',(250,0,334),21,51,5)

        if low:continue
        side('metal',272,0,68,102,104,25,8)
        side('deep',292,0,92,65,85,27,7)
        face('metal',320,0,91,14,73,12,5)
        pipe('clay',[(308,0,94),(289,0,190),(253,0,271),(236,0,329)],16,8)
        for s in sides:
            pipe('metal',[(304,22*s,93),(270,30*s,215),(239,20*s,272),(240,16*s,316)],7,6)
            hub('gold',(237,34*s,312),21,15,10,Y)
            hub('ink',(237,41*s,312),11,11,6,Y)
        face('ink',265,0,332,24,67,67,9)
        rim('metal',(276,0,334),30,11,16,10)
        hub('lit',(277,0,334),18,14,10)
        for k in range(4):
            x=309-9*k;z=117+32*k
            band('metal' if k==0 else 'edge',0,49,[(x-31,z+3),(x+8,z),(x+6,z+14),(x-25,z+17)],'Clamp')
        face('ink',241,0,369,40,88,28,6)
        box('gold',260,0,369,10,69,6)
    for j in range(6):
        sector(tau*(j+.5)/6)
        plate('ink',185,62,[(-66,95),(66,95),(73,273),(0,348),(-73,273)],'Lock')
        if low:
            tip('lit',219,0,246,40,68,15)
            hub('lit',(249,0,102),26,99,4)
        if low:continue
        # Glazed pointed gate with window through the face and an intake maw.
        plate('paint',214,14,[(-68,102),(68,102),(57,271),(0,338),(-57,271)],'Grille')
        plate('edge',223,12,[(-54,114),(54,114),(50,257),(0,316),(-50,257)],'Slats')
        diamond('gold',229,0,243,47,74,12)
        tip('lit',230,0,243,34,54,9)
        for s in sides:
            pipe('metal',[(213,s*71,101),(213,s*71,250),(208,s*53,303),(205,0,351)],8.5,6)
            beam('ink',(234,s*16,203),(234,s*16,284),3,n=5)
        for k in range(3):box('ink',228,0,129+k*16,12,98,8)
        hub('ink',(244,0,88),41,87,9)
        rim('metal',(284,0,88),43,9,16,10)
        hub('paint',(289,0,88),31,12,9)
        hub('lit',(296,0,88),24,7,8)
    sector()
def chain(x,y,a,b,r=9):
    if low:return beam('metal',(x,y,a),(x,y,b),r*.64,n=4)
    n=max(2,round((b-a)/(1.72*r)))
    for k in range(n):
        z=a+(b-a)*(k+.5)/n
        rim('metal' if k%2 else 'glint',(x,y,z),r*1.24,r*.55,r*.67,7,k%2)
def floatbell(x,y,z,r):
    shell('clay',[(z-r*1.29,.17*r,1),(z-.36*r,r,1),(z+.77*r,r*.78,1),(z+1.29*r,r*.25,1)],x,y,lod(12,6),'Buoy')
    hub('lit',(x,y,z),r*.97,r*.53,lod(12,6),Z)
    if low:return
    for k in range(4):
        a=tau*k/4
        pipe('metal',[(x+r*s*cos(a),y+r*s*sin(a),z+r*h)for s,h in ((.2,-1.31),(.99,-.36),(.87,.62),(.19,1.33))],r*.076,5)
    for h,w in [(.65,.9),(-.37,1.065)]:
        hub('ink',(x,y,z+h*r),w*r,.14*r,12,Z)
        hub('gold',(x,y,z+h*r+.081*r),w*r-.43,.058*r,12,Z)
    tip('glint',x+.77*r,y,z+.49*r,.24*r,.27*r,r*.32)
    hub('gold',(x,y,z+1.23*r),r*.49,r*.32,10,Z)
def tidehead():
    axle('gold',483,165,26,24)
    tiers('ink',[(487,153),(530,132),(602,82),(785,60),(866,36)],14,'Hoist bearing')
    tiers('paint',[(496,157),(521,160),(548,112)],18,'Ratchet')
    tiers('metal',[(796,78),(858,80),(914,18)],14,'Lantern hood')
    axle('lit',852,83,38,18)
    axle('paint',876,96,21,18)
    if not low:
        column('gold',[(887,62),(910,23),(936,8)],10)
        for k in range(8):
            sector(tau*k/8)
            beam('ink',(73,0,798),(88,0,883),6,n=5)
            box('metal',150,0,511,48,30,22)
        sector()
    for j in range(3):
        sector(j*tau/3)
        # Triangular rolling gantry, flared yoke, pulley with inspection light.
        band('paint',0,44,[(29,733),(80,799),(257,850),(301,784),(82,709)],'Crane')
        beam('edge',(49,0,540),(172,0,748),23,18,lod(9,4))
        hub('ink',(258,0,807),54,53,lod(14,6),Y)
        if low:hub('lit',(258,0,807),29,70,5,Y)
        h=(603,661,587)[j]
        chain(267,0,h+59,785,10)
        floatbell(267,0,h,(55,49,54)[j])
        if low:continue
        for s in sides:
            pipe('gold',[(38,22*s,742),(131,s*28,716),(247,28*s,764),(298,18*s,796)],7.8,6)
            hub('metal',(258,s*28,807),47,13,14,Y)
            hub('edge',(258,s*34,807),30,15,12,Y)
            hub('lit',(258,s*43,807),17,10,9,Y)
            pipe('metal',[(87,s*21,520),(125,s*19,604),(178,s*17,731)],7.24,6)
            beam('ink',(69,s*21,646),(172,s*26,737),8,n=5)
            for k in range(3):
                x=88+k*41;z=754+k*13
                band('deep',s*22,7,[(x,z),(x+29,z+9),(x+24,z+49),(x-7,z+38)],'Relief')
                beam('glint',(x-1,s*26,z+4),(x+24,s*26,z+46),4,n=5)
        hub('metal',(286,0,813),25,51,12)
        hub('lit',(310,0,813),18,11,12)
    sector()
def heroes():
    global low
    for low in (True,False):
        stage(0,'base');reservoir()
        stage(0,'rotor');tidehead()
        stage(1,'base');arcade()
        stage(1,'rotor');keeper()
def build():
    models.clear();heroes()
    for i in range(2):
        controls(i);stories(i);gateways(i);bridge(i)



def amphora(x,y,z,r,h):
    shell('clay',[(z-h*.52,r*.38,1),(z-h*.43,r*.48,1),(z-h*.1,r,1),(z+h*.22,r*.96,1),(z+h*.39,r*.48,1),(z+h*.5,r*.61,1)],x,y,lod(12,5),'Hydria')
    if low:return
    hub('gold',(x,y,z+h*.42),r*.71,h*.081,10,Z)
    hub('paint',(x,y,z+h*.073),r*1.015,h*.16,12,Z)
    if r>24:hub('gold',(x,y,z-h*.17),r*.961,h*.038,12,Z)
    for s in sides:
        pipe('metal',[(x,y+s*r*.6,z+h*.4),(x,y+s*r*1.27,z+h*.36),(x,y+s*r*1.33,z+h*.13),(x,y+s*r*.86,z-h*.1)],r*.12,6)
def frugal():
    axle('clay',27,283,54,14)
    axle('paint',213,161,343,14)
    axle('glint',405,225,74,18)
    axle('metal',451,149,35,16)
    axle('paint',423,232,19,14)
    for j in range(6):
        sector((j+.5)*tau/6)
        beam('glint',(209,0,53),(209,0,402),45,33,5)
        crown('clay',214,0,87,126,97,71,11)
        sector(tau*j/6)
        rim('glint',(179,0,248),133,42,63,4,0,(0,pi),'Vault')
        tip('lit',166,0,223,36,74,30)
        beam('clay',(221,0,48),(221,0,130),55,88,5)
        hub('edge',(221,0,129),74,19,5,Z)
    sector()
def arcade():
    if low:return frugal()
    drum(1)
    for j in range(6):
        sector((j+.5)*tau/6)
        # Wrapped basalt aqueduct supports, column fluting, tiled sandals.
        shell('glint',[(52,47,1),(104,38,1),(195,33,1),(334,27,1),(381,49,1)],209,0,10,'Colonnade')
        crown('glint',216,0,78,134,117,48,15)
        if low:continue
        for z,r,d,m in [(103,48,12,'metal'),(112,45,12,'clay'),(326,33,17,'metal'),(334,41,14,'paint'),(349,43,17,'gold')]:
            hub(m,(209,0,z),r,d,8,Z)
        side('glint',209,0,372,103,123,35,13)
        face('paint',258,0,368,12,101,27)
        for k in range(-2,3):
            a=k*.62
            beam('metal' if k==0 else 'clay',(209+35*cos(a),35*sin(a),110),(209+24*cos(a),24*sin(a),331),4.61,3.77,5)
        for s in sides:
            tip('gold',265,s*33,368,13,11,5)
            tip('edge',285,s*28,78,14,17,7)
    for j in range(6):
        sector(tau*j/6)
        rim('glint',(179,0,248),127,42,63,lod(11,5),0,(0,pi),'Vault')
        # Narrow open gutters drop into six deep collectors.
        face('ink',149,0,226,42,107,233,31)
        face('paint',166,0,222,36,76,217,21)
        tip('lit',189,0,223,30,73,20)
        shell('clay',[(52,52,1),(107,77,1),(124,82,1)],231,0,10,'Collector')
        hub('edge',(231,0,125),79,13,10,Z)
        if low:continue
        rim('gold',(231,0,124),87,12,22,10,2)
        hub('glint',(231,0,108),81,9,11,Z)
        for k in range(7):
            a=pi*k/7
            voussoir(211,0,248,126,91,a+.023,a+pi/7-.023,21,'metal' if k==3 else 'paint' if k%2 else 'clay','Merlon',.94)
        rim('gold',(225,0,248),92,6,8,10,0,(0,pi))
        for s in sides:
            pipe('edge',[(204,s*9,311),(209,s*59,280),(211,s*74,222),(201,s*72,152),(214,s*43,119)],7.78,6)
            beam('glint',(203,s*41,113),(216,s*41,257),6,n=5)
        face('glint',216,0,308,76,68,49)
        face('paint',249,0,310,24,55,33,7)
        face('ink',261,0,309,5,46,19)
        box('lit',263,0,306,5,38,8)
        beam('edge',(264,0,309),(243,0,127),9,15,6)
        for s in sides:
            beam('glint',(264,s*12,307),(243,18*s,127),3.42,2.41,5)
        tip('gold',230,0,360,20,26,31)
        tip('lit',246,0,361,13,17,8)
    sector()
def keeper():
    axle('metal',484,135,28,20)
    if low:
        beam('glint',(0,0,483),(0,0,738),76,45,7)
    else:tiers('glint',[(483,98),(548,59),(618,43),(699,53),(738,33)],14,'Axle')
    tiers('paint',[(513,68),(542,96),(563,93)],14,'Scale')
    for s in sides:
        # Balance beam curves upwards to support opposing bowls. X-axis bolt is also the dial's center.
        plate('metal',-24,44,[(0,637),(0,727),(s*185,731),(s*295,693),(s*283,657),(s*169,669)],'Balance')
        hub('glint',(0,s*256,672),41,97,lod(14,6))
        hub('lit',(53,s*256,672),24,21,lod(12,5))
        r=255
        h=543+10*s
        shell('paint',[(h-37,17,1),(h-24,42,1),(h+23,68,1),(h+32,74,1)],0,r*s,lod(12,6),'Sinking cup')
        hub('gold',(0,r*s,h+26),76,14,lod(12,5),Z)
        hub('edge',(0,r*s,h+34),65,7,lod(12,5),Z)
        for k in [-1,1]:
            beam('metal',(24,s*(256+26*k),677),(8,s*(255+66*k),h+21),6.5,n=lod(6,4))
        if low:continue
        for k in sides:
            beam('metal',(-31,s*(256+29*k),669),(-10,s*(255+64*k),h+24),5.4,n=6)
            if k<0:pipe('clay',[(17,174*s,713),(19,227*s,724),(21,274*s,704),(26,291*s,685)],9.4,6)
        rim('gold',(54,256*s,672),38,11,17,12)
        pipe('metal',[(0,236*s,687),(0,188*s,792),(0,125*s,818),(0,74*s,792)],13,8)
        for j in range(3):
            face('deep',1,(164+26*j)*s,696,12,16,37-j*3,5)
            face('lit',8,(164+26*j)*s,696,5,5,25-j*3,2)
        beam('edge',(0,s*256,639),(0,s*256,h+35),11,6,8)
        tip('gold',66,s*256,h+8,19,32,14)
        for k in range(11):
            a=k*tau/11
            beam('glint',(20*cos(a),255*s+20*sin(a),h-35),(69*cos(a),255*s+69*sin(a),h+24),3.74,5.1,5)
    # A luminous central orb under a hollow sunburst. The lower tip of the gnomen
    # lies behind the azimuth pointer and its calibration teeth.
    z=710
    hub('ink',(0,0,z),97,91,lod(22,9))
    if not low:rim('clay',(0,0,z),150,35,54,lod(24,12))
    rim('gold',(25,0,z),156,lod(14,41),lod(24,56),lod(32,12))
    lens('lit',(47,0,z),86,70,lod(16,7))
    tip('glint',0,0,856,41,80,33,'Finial')
    for j in range(12):
        a=tau*j/12
        def mark(r,t=0):return (r*cos(a)-t*sin(a),z+r*sin(a)+t*cos(a))
        if not low or j%2==0:beam('glint',(-11,*mark(71)),(-11,*mark(137)),11,17,lod(8,4))
        length=217 if j%2 else 182
        if low:
            if j%3==0:
                tip('deep',55,*mark(133),21,23,15,'Backing')
                tip('lit',64,*mark(133),13,15,12,'Quarter hour')
            plate('metal' if j%2 else 'glint',0,19,[mark(133,-24),mark(length),mark(133,24)],'Ray')
            continue
        plate('metal' if j%2 else 'glint',0,19,[mark(134,-19),mark(161,-21),mark(length),mark(161,21),mark(134,19)],'Ray',.93)
        if low:continue
        plate('gold',11,8,[mark(148,-12),mark(length-9),mark(149,12)],'Ray',.86)
        radial('deep',39,131,a,z,12,29,31)
        radial('edge',45,131,a,z,7,20,11)
        for k in [-1,1]:radial('glint',39,137,a+.15*k,z,9,15,5)
        if j%3==0:
            tip('lit',54,*mark(131),11,15,13,'Quarter hour')
        else:hub('lit',(52,*mark(131)),5.42,9,7)
    if not low:
        rim('metal',(46,0,z),94,14,31,24)
        rim('paint',(66,0,z),81,7,9,24)
        beam('glint',(106,-42,675),(106,81,795),7.4,4.41,7)
        tip('clay',102,-55,655,17,21,13)
        hub('ink',(77,0,z),26,26,12)
        hub('gold',(111,0,z),17,13,10)
        hub('paint',(118,0,z),9,8,10)
        beam('gold',(65,110,654),(65,-85,754),5,7,6)
    else:
        hub('metal',(88,0,z),19,36,5)
    plate('ink',98,19,[(-63,669),(-43,650),(88,788),(71,801)],'Gnomon',.84)
    plate('ink',98,21,[(50,800),(98,810),(88,762)],'Pointer')
    if low:return
    plate('gold',109,4,[(62,796),(95,808),(86,775)],'Pointer')
    plate('ink',-43,12,[(-64,667),(-45,650),(88,787),(72,804)],'Counterweight')



def controls(i):
    stage(i,'console')
    ceramic='glint' if i else 'paint'
    crown('ink',-2,0,5.5,86,92,11,12)
    crown('metal',-2,0,11,82,88,7,10)
    crown(ceramic,-5,0,18,74,76,12,13)
    crown('deep',-6,0,46,51,57,58,7)
    face('ink',20,0,48,7,38,46,5)
    for k in [-1,1]:
        y=32*k
        pipe('metal',[(10,y,19),(15,y,33),(15,y,53),(-1,39*k,75),(-1,39*k,106)],4.8,7,'Brass mains')
        for z in (33,53):hub('gold',(15,y,z),6,5,7,Z)
        side('clay',-5,k*27,46,26,6,46,5)
        for z in range(31,65,8):
            box('ink',-6,29*k,z,21,4,4)
        plate('edge',25.4,6,[(3*k,65),(6*k,58),(6*k,33),(3*k,29)],'Capillary')
    for j in range(5):box('key' if j<3 else 'metal',24,0,32+7*j,4,23,3)
    face(ceramic,-12,0,95,45,82,66,12)
    face('gold',-12,0,75,47,86,8,2)
    face('deep',-16,0,115,42,70,39,13)
    hub('ink',(10,0,106),29,7,18)
    rim('metal',(11,0,106),28,3,6,18)
    hub('paint',(13,0,106),22,3,14)
    hub('clay',(15.5,0,106),8,6,10)
    for k in [-1,1]:
        face('ink',9,k*34,99,5.6,11,45,4.4)
        face('key',12,k*34,100,4,6,36,2)
        hub('gold',(-8,k*42,100),12,5,9,Y)
        hub('key',(-8,k*45,100),8.7,4,9,Y)
        for l in (12,24,36):box('edge',-34,k*l,97,8,5,37)
    face('key',3,0,131,10,34,6,2)
    tip('gold',-38,0,102,18,26,9)
    tip('ink',-43,0,102,12,20,5)
    tip('key',-45,0,102,7,13,6)
    stage(i,'valve')
    rim('metal',(22,0,106),27,5.5,7,18)
    rim('gold',(25.6,0,106),25.5,2,3,18)
    for j in range(3 if i else 5):
        a=tau*j/(3 if i else 5)+pi/2
        radial('paint' if i else 'clay',22,13,a,106,6,21.4,6)
        radial('glint',26,14,a,106,3,18,2)
        if not j:
            hub('ink',(31,0,129),4.6,16,8)
            hub('glint',(39,0,129),5,8,8)
            hub('gold',(43,0,129),3.1,4,6)
    hub('metal',(23,0,106),8.2,13,10)
    hub('ink',(30,0,106),6.8,5,8)
    tip('lit',33,0,106,4.7,5.8,3)



def bridge(i):
    steel='paint' if not i else 'glint'
    stage(i,'rail')
    box('deep',0,0,8,14,256,16,'Toe plate')
    box('metal',0,0,16,16,254,4)
    box(steel,0,0,79,12,256,14,'Porcelain bar')
    box('gold',0,0,85,16,254,6)
    for k in [-1,1]:
        for y in [42,114]:
            box('deep',0,k*y,45,8,8,58)
            if y==42:box('metal',0,k*y,62,10,12,10)
        if i:
            plate('metal',0,6,[(k*44,23),(k*110,65),(k*110,75),(k*44,33)])
            plate('edge',0,7,[(k*107,15),(k*107,42),(k*69,15)])
        else:
            plate('paint',0,6,[(k*44,74),(k*110,21),(k*110,14),(k*44,65)])
            plate('edge',0,7,[(k*112,75),(k*112,39),(k*89,75)])
    diamond('gold',0,0,45,31,34,9)
    tip('lit',0,0,45,11,31,11)
    stage(i,'endpost')
    box('deep',0,0,9,36,36,18)
    crown(steel,0,0,56,24,24,82,5)
    box('metal',0,0,21,30,30,8)
    crown('ink',0,0,92,29,29,9,4)
    crown('lit',0,0,104,23,23,19,6)
    hub('gold',(0,0,115),16.5,9,8,Z)
    if i:
        shell('glint',[(117,11,1),(126.5,4,1)],0,0,6)
    else:box('metal',0,0,122,14,14,10)
    for s in [-1,1]:
        tip('edge',s*12,0,56,6,26,6)
        box('ink',0,s*11,105,5,6,20)
    stage(i,'rib')
    # Negative lights through the lacy spandrels. Full clear passage in the center.
    box('deep',0,0,438,67,1024,20)
    box('gold',0,0,431,74,1020,8)
    for s in [-1,1]:
        y=481*s
        crown('deep',0,y,20,88,62,40,7)
        crown(steel,0,y,156,64,45,257,8)
        box('gold',0,y,46,79,57,15)
        box('metal',0,y,278,76,59,26)
        for sign in [-1,1]:
            face('ink',sign*31,y,162,7,24,189,9)
            face('lit',sign*35,y,162,5,9,164,4)
        plate(steel,0,64,[(s*u,v) for u,v in [(456,287),(507,277),(507,437),(411,437),(384,377)]])
        for sign in [-1,1]:
            hub('metal',(32*sign,455*s,365),35,13,8)
            tip('lit',39*sign,455*s,365,18,26,5)
        for j in range(4):
            a=j/4;b=(j+1)/4
            def node(t,d):
                return (411*s*t,371-30*t**3+d)
            plate('glint' if (i and j%2) else steel,0,60,[node(a,-10),node(b,-10),node(b,23),node(a,23)],'Keel')
            u=(a+b)*.5
            yc=411*s*u
            plate('metal',0,68,[(yc-7,374-30*u**3),(yc+8,374-30*u**3),(yc+18,434),(yc-18,434)],'Fish plate')
            if i:
                plate('edge',0,23,[node(a+.018,13),(yc,430),(yc-16*s,430),node(a+.018,24)],'Louvre')
            else:
                plate('paint',0,23,[node(b-.014,14),(yc,432),(yc+19*s,432),node(b-.014,24)],'Louvre')
    plate('metal',0,84,[(-33,430),(-21,356),(0,350),(21,356),(33,430)],'Stop')
    tip('ink',0,0,396,25,36,86)
    tip('lit',0,0,396,12,27,88)



def gateways(i):
    stage(i,'portal')
    shellmat='glint' if i else 'paint'
    box('deep',16,0,357,32,668,76)
    box('metal',26.3,0,393,50,678,12)
    box('ink',25.7,0,323,48,642,10)
    box('gold',39,0,327,31,550,6)
    for s in sides:
        y=293*s
        crown('ink',30,y,23,60,91,46,9)
        crown('metal',36.2,y,43,68,93,14,6)
        box('deep',19.8,y,193,38,72,303)
        face('metal',38,y,197,21,71,280,12)
        face(shellmat,48,y,166,25,51,241,9)
        face('deep',60,y,161,8,26,202,10)
        face('lit',64,y,159,5,12,170,5)
        for k in [-1,1]:
            hub('edge',(50,y+k*32,160),7.8,221,6,Z)
            for z in (66,246):hub('gold',(50,y+k*32,z),9.5,14,6,Z)
        for z in (96,199):
            face('metal',59,y,z,16,58,13,4)
            tip('gold',69,y,z,12,11,10)
        face(shellmat,35,y,288,69,86,36,7)
        hub('ink',(49,y,318),39,32,13)
        rim('metal',(65,y,318),37,6,10,14)
        if i:
            tip('lit',70,y,318,21,25,13)
        else:
            for q in [-1,1]:
                stripe('gold',67,y+q*15,318,30,9)
            stripe('lit',69,y,318,45,10)
        face(shellmat,33,y,378,63,84,57,8)
        face('gold',67,y,381,14,53,19,6)
        for j in range(5):
            u=s*(64+j*43)
            if i:
                face('paint',37,u,359,18,41,57,6)
                tip('edge',48,u,359,17,25,8)
                tip('gold' if j%2 else 'lit',53,u,359,10,17,6)
            else:
                plate('paint',40,21,[(u+20*s,335),(u-9*s,335),(u-20*s,385),(u+11*s,385)],'Louver',.9)
                beam('metal',(52,u+7*s,339),(52,u-5*s,377),4.1,n=5)
                if j%2==0:tip('lit',58,u,360,9,14,10)
    hub('deep',(41,0,363),45,44,14)
    rim('gold',(63,0,363),42,6,11,16)
    if i:
        diamond('paint',68,0,363,30,37,12)
        tip('lit',71,0,363,17,27,14)
    else:
        hub('metal',(67,0,363),25,12,10)
        lens('lit',(74,0,363),18,17,10)
    stage(i,'facade')
    # Fluted intake arcade or columned outdoor bath, with recessed windows.
    box('deep',15,0,248,30,596,492,'Wall')
    box('ink',33,0,29,64,635,58)
    box('metal',36,0,56,68,629,17)
    box('deep',32,0,486,64,636,46)
    box('gold',35.5,0,512,68,640,14)
    box(shellmat,33.5,0,526,62,626,27)
    for y in (-283,-96,96,283):
        if i:
            shell('glint',[(68,30,.82),(118,24,.89),(363,21,.95),(391,32,.9)],43,y,9,'Travertine')
            for k in (-1,0,1):box('gold',63-4.7*abs(k),y+13*k,239,6,4,249)
        else:
            box('ink',40,y,242,39,42,333)
            for k in [-1,1]:
                hub('paint',(58,y+k*13,229),12,306,7,Z)
                for z in (121,343):hub('metal',(58,y+k*13,z),14,17,6,Z)
        for z in (78,390):crown('metal',46,y,z,71,61,32,9)
        face(shellmat,42,y,433,65,57,62,10)
        tip('lit',74,y,439,12,23,7)
    for j,y in enumerate((-188,0,188)):
        scallop('ink',31,y,291,82,14,9,-220)
        if i:
            for k in range(9):
                voussoir(44,y,291,98,69,k*pi/9+.014,(k+1)*pi/9-.014,26,'glint' if k!=4 else 'gold',bevel=.075)
            for k in (-1,1):
                face('paint',45,y+70*k,180,22,16,217,5)
                box('edge',43,y+40*k,218,14,15,252)
                tip('gold',53,y+40*k,151,14,40,9)
            plate('paint',45,16,[(y-15,120),(y+15,120),(y+14,308),(y,354),(y-14,308)],'Mosaic')
            diamond('metal',54,y,261,38,63,15)
            tip('lit',61,y,261,22,47,19)
            face('clay',54,y,106,47,143,44,7)
            for k in (-1,0,1):tip('glint',79,y+44*k,107,16,18,6)
        else:
            face('paint',56,y,158,63,145,161,17)
            for k in range(5):face('ink',84,y,109+19*k,12,104,12,4)
            hub('metal',(55,y,279),82,44,12)
            hub('ink',(76,y,279),68,13,12)
            rim('edge',(84,y,279),61,6,8,13)
            for k in range(6):
                a=pi*k/3
                beam('gold',(82,y,279),(83,y+58*cos(a),279+58*sin(a)),5,9,4)
            hub('lit',(87,y,279),23,13,7)
        for k in (-1,1):
            tip('paint',33,y+k*34,426,25,38,18)
            tip('edge',43,y+k*34,426,13,28,8)
        box('edge',65,y,483,8,162,16)



def stories(i):
    for j in range(5):
        stage(i,'story'+str(j))
        # Single physical shrine or workshop rack. Badge stations encode different shifts.
        face('deep',12,0,141,24,478,274,16)
        face('ink',24,0,146,9,451,217,10)
        face('paint' if i else 'metal',26,0,273,43,495,24,9)
        crown('metal',36,0,20,65,492,31,9)
        crown('glint' if i else 'paint',36,0,34,68,500,9,6)
        for s in sides:
            face('gold',28,229*s,154,16,11,213,5)
            tip('lit',39,230*s,116 if i else 177,12,47,9)
            tip('edge',39,230*s,204 if i else 86,10,22,11)
        for t in range(5):
            tip('lit' if t==j else 'ink',51,(t-2)*63,273,19,8,10)
        if i:hours(j)
        else:tides(j)

def spool(y,z,r):
    hub('metal',(43,y,z),r,35,12)
    hub('ink',(61,y,z),r*.85,8,14)
    rim('gold',(67,y,z),r*.78,r*.09,6,12)
    hub('edge',(70,y,z),r*.38,14,9)
    hub('metal',(77,y,z),r*.22,10,6)
    for k in range(5):
        a=tau*k/5
        beam('glint',(68,y,z),(67,y+r*.74*cos(a),z+r*.74*sin(a)),4,6,5)

def tides(j):
    if j==0: # sounding floats
        for k in range(-2,3):
            y=k*82;r=30 if not k else 23
            z=(151,97,142,104,174)[k+2]
            box('paint',34,y,247,22,44,21)
            pipe('glint',[(46,y,248),(52,y,234),(52,y,z+r)],4,6)
            if not k:floatbell(52,y,z,r)
            else:
                shell('clay',[(z-r*1.25,5,1),(z-r*.35,r,1),(z+r*.5,r*.86,1),(z+r*1.19,5,1)],52,y,7)
                hub('lit',(52,y,z),r,r*.56,7,Z)
                hub('metal',(52,y,z+14),r*.84,4,7,Z)
            hub('metal',(52,y,z-r*1.28),7,17,7,Z)
            tip('edge',31,y,59,17,19,10)
    elif j==1: # idler chain and hand-power winch
        spool(-94,141,83);spool(101,168,67)
        for z,v in [(214,228),(66,107)]:
            beam('clay',(49,-94,z),(49,101,v),9,n=6)
            for k in range(8):
                u=k/8
                hub('glint',(56,-94+195*u,z+(v-z)*u),5,13,6)
        for k in range(6):
            y=-177+64*k
            hub('lit',(38,y,244),8,24,6)
        chain(44,179,34,169,12)
    elif j==2: # rescue station, porcelain medicine flasks
        hub('paint',(44,0,165),85,38,14)
        rim('glint',(64,0,165),81,8,10,18)
        box('lit',66,0,165,13,39,113)
        for s in sides:
            box('lit',66,s*39,165,13,37,39)
            for y,z in [(s*128,106),(s*186,120)]:
                shell('glint',[(36,24,1),(z+22,24,1),(z+42,13,1),(z+64,13,1)],52,y,9)
                hub('metal',(52,y,z+61),15,21,8,Z)
                hub('paint',(52,y,z),25,36,10,Z)
                box('edge',75,y,z,8,14,20)
                pipe('gold',[(49,y,z+64),(49,y,218),(49,s*119,236),(49,s*54,213)],5,6)
        face('gold',32,0,62,17,146,16,5)
    elif j==3: # ferry oars, small boat
        for s in [-1,1]:
            x=42+s*9
            beam('gold',(x,s*135,231),(x,-s*100,91),5,n=7)
            hub('metal',(x,s*128,227),10,16,8)
            plate('glint',x,10,[(-s*u,v) for u,v in [(77,95),(93,117),(168,83),(179,58),(164,48),(113,63)]],'Oar')
        plate('paint',60,30,[(-157,175),(158,175),(78,107),(-84,107)],'Ferry')
        hub('deep',(42,0,159),23,43,8)
        box('metal',64,0,175,34,344,13)
        for k in range(-2,3):
            hub('ink',(76,40*k,148),11,8,9)
            hub('lit',(80,40*k,148),7,7,8)
        for s in [-1,1]:
            pipe('edge',[(32,s*176,175),(32,s*136,203),(32,s*36,203),(32,s*18,192)],6)
        floatbell(59,0,213,21)
        hub('metal',(59,0,244),8,20,8,Z)
        hub('metal',(60,0,257),15,8,7,Z)
        for k in range(7):
            face('edge',31,-90+30*k,66,8,25,12,4)
    else: # flooded arcade gates with shutoff valves
        for k in (-1,0,1):
            y=k*143
            scallop('paint',34,y,176,66,19,7,-132)
            for s in [-1,1]:
                beam('metal',(52,y+s*49,38),(52,y+s*49,180),10,n=6)
                hub('gold',(52,y+s*49,110),13,16,7,Z)
            rim('metal',(50,y,175),60,17,15,10,0,(0,pi))
            for l in range(-1,2):face('lit',45,y+l*22,144,11,9,101,4)
            box('deep',51,y,123,18,92,20)
            if not k:spool(y,98,39)
            else:
                hub('metal',(55,y,98),37,25,10)
                hub('ink',(68,y,98),28,8,10)
                tip('gold',74,y,98,16,22,10)

def hours(j):



    if j==0: # gnomon and bronze hour marks
        hub('paint',(42,0,149),108,34,26)
        rim('metal',(58,0,149),104,8,13,28)
        for k in range(12):
            a=tau*k/12
            radial('gold',63,83,a,149,12,22,11)
            if k%3==0:tip('lit',68,80*cos(a),149+80*sin(a),8,10,7)
        plate('glint',68,16,[(-72,101),(-11,159),(89,180),(26,139)],'Gnomon',.87)
        hub('ink',(72,0,149),21,20,9)
        tip('lit',81,0,149,13,16,7)
        for s in [-1,1]:
            for k in range(-2,3):
                vane('gold',(28,99*s,150),(41,(207-10*abs(k))*s,148+42*k),15,Y)
            tip('clay',52,s*133,148,23,44,13)
    elif j==1: # three levels of measured overflow
        for j,y in enumerate((-127,1,126)):
            z=204-j*51
            face('glint',38,y,z-22,27,80,69,11)
            rim('metal',(46,y,z),43,8,15,13)
            hub('paint',(55,y,z),29,26,11)
            hub('ink',(69,y,z),21,12,12)
            for s in sides:
                pipe('edge',[(70,y+6*s,z),(75,y+s*11,z-8),(76,y+14*s,z-38),(71,y+23*s,z-54)],[5,7,6,4],5)
            face('metal',50,y,z-56,65,133,18,6)
            box('lit',57,y,z-46,50,104,7)
            face('paint',31,y,61,12,67,32,7)
            tip('gold',39,y,60,16,14,8)
    elif j==2: # outdoor hydria merchant
        for k in range(-2,3):
            y=k*76
            h=(102,138,169,116,93)[k+2]
            r=27 if k%2==0 else 24
            z=36+h*.5
            if k==0:amphora(50,y,z,r,h)
            else:
                shell('clay' if k%2 else 'paint',[(z+h*t,u*r,1)for t,u in [(-.51,.45),(-.18,1),(.25,.86),(.42,.51),(.49,.6)]],52,y,8)
                hub('glint',(52,y,z+h*.48),r*.72,9,8,Z)
                hub('gold',(52,y,z),r*.99,h*.14,8,Z)
        for s in sides:
            beam('metal',(31,0,208),(31,s*188,245),5,n=5)
            for k in (1,2,3,4):tip('lit' if k%2 else 'edge',35,s*k*44,209+8*k,15,18,7)
    elif j==3: # rising steps, survey plumb
        for j in range(7):
            y=-176+56*j;z=60+22*j
            face('paint',39,y,(z+36)/2,30,53,z-33,4)
            face('glint',47,y,z,51,56,15,5)
            face('gold',69,y,z,11,38,6)
            if j in (1,4,6):
                hub('gold',(53,y,z+20),13,31,8,Z)
                tip('lit',53,y,z+41,16,25,16)
                tip('lit',61,y,z+41,13,18,6)
        rim('edge',(36,-98,189),66,9,17,19)
        beam('gold',(46,-98,248),(46,-98,162),3,n=6)
        tip('metal',45,-98,155,16,27,15)
        for k in (1,2,3):
            a=pi*k/4
            tip('glint',45,-98+65*cos(a),189+65*sin(a),9,14,9)
    else: # fan of fountain jets over cascading shell
        for j in range(-4,5):
            y=45*j;z=240-24*abs(j)
            pipe('edge',[(36,0,100),(36,y*.6,z-36),(36,y*.91,z),(36,y,z-32)],[8,7,5,4],5)
            tip('lit',42,y,z-43,10,18,13)
        for k in range(-4,5):
            plate('glint' if k%2 else 'gold',54+2*(k%2),33,[(k*6-4,62+k%2),(k*6+4,62+k%2),(k*36+17,81+7*abs(k)),(k*36-17,81+7*abs(k))],'Shell')
        shell('metal',[(35,16,1.4),(53,13,2),(71,24,3.4),(82,29,4.5),(101,31,5.8)],50,0,12)
        hub('paint',(50,0,105),21,19,8,Z)
        face('lit',77,0,92,12,104,10,4)

if __name__=='__main__':build();write()
