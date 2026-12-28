"""Starfall / cartographer and smith. Units cm, Z vertical, +X outward."""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
POR=OUT.parent/'Portraits'
roster=('Lyra','Beryl')
extra=('lyra_orrery','beryl_foundry')
pivots=((-28,0,21),(10,-36,15))
def deck(i):return 'deck_'+roster[i].lower()
def themeof(name):return int('beryl' in name)
shared=dict(ink='080f1d',dark='101928',shell='213344',steel='587086',silver='abcbd6',bronze='a76535',
            brass='ce8648',gold='edb964',porcelain='f6ebd3')
def colors(i):
    if not i:return dict(shared,blue='272253',silk='584596',trim='9a85ed',moon='afdef4',rose='ff2ba8',
                 glass='231435',nebula='4b2467',comet='cc438d',star='ffd2ee',aqua='41dbf8')
    return dict(shared,deep='0d3d3c',green='1d6554',patina='429575',jade='83c8a3',
                 cup='6c3623',amber='ffb43b',coal='ff3411',white='ffdf85',crimson='b64b29')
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
def cradle(i):
    main,lamp=(('blue','rose'),('deep','amber'))[i]
    # Direct deck datum. Vent teeth and signal sectors surround a tapered inner race.
    sculpt('shell',[(-59.5,0,0,28,33.8,1),(-58.6,0,0,29,35.35,1),(-56.85,0,0,29,35.35,1),(-55.8,0,0,27.5,33.3,1)],32,'Cradle')
    sculpt('steel',[(-56.2,0,0,27.7,33.65,1),(-54.4,0,0,27.7,33.65,1),(-53.3,0,0,26,31.64,1)],32,'Trim')
    sculpt(main,[(-53.5,0,0,26.2,31.8,1),(-51.1,0,0,25.1,30.28,1),(-49,0,0,22,26.77,1)],32,'Sleeve')
    for j in range(24):
        a=tau*j/24
        r=1/sqrt((cos(a)/29)**2+(sin(a)/35.35)**2)
        sector(a)
        box(lamp if j%3==0 else 'ink',r-.12,0,-57.64,1.1,3 if j%3==0 else 2.1,1.29,'Bearing mark')
    sector()
    sculpt('dark',[(-51.4,0,0,21,25,.71),(-45,0,0,19,22,.63),(-16,0,0,23,29,.73),(-8,0,0,20,23,.67),(-3,0,0,15,17,.78)],18,'Flexweave')
    # Public rear view is an independent angle, with a replaceable battery and latches.
    side('shell',-17.4,0,-31.5,14,29,34,3.5,'Battery')
    face(main,-24.31,0,-31.7,6.1,26.5,31,3.1,'Spine')
    face('dark',-27.12,0,-30.32,2.2,21,23.4,2.7,'Access hatch')
    for j in range(5):
        face('steel',-28.16,0,-35.55+j*3,1.3,16.8,1.77,.49,'Louver')
    for s in sides:
        box('steel',-26,11*s,-31.31,4.31,2.3,22,'Battery clamp')
        box(lamp,-28.1,s*6,-20.62,1.12,6.91,1.44,'Signal strip')
        for z in (-40,-26,-18):
            fastener((-26.5,12,z),s,.93,'steel')
        for j in range(3):
            side('shell',1,24*s,-35+6*j,35,6,5,1.7,'Rib web')
        # Flex joint inside the first shoulder knuckle.
        hub('ink',(0,s*27,-19),12,17,14,Y)
        hub('steel',(0,s*28,-19),12.75,4,14,Y)
    hub('ink',(0,0,-1),13.6,22,18,Z,'Neck')
    for j in range(4):
        hub('steel' if j!=1 else lamp,(0,0,-5+3*j),14.2,1.36,18,Z,'Pressure seal')
def lyra():
    part(deck(0))
    cradle(0)
    # Sailor collar and wrapped capes, tucked to preserve fit of the interchangeable armor.
    for s in sides:
        wrap('blue',24,9,s,[(0,-49),(0,-17),(13,-7),(28,-14),(22,-33),(11,-48)],'Carapace')
        wrap('silk',27,4,s,[(6,-38),(9,-14),(21,-7),(31,-13),(22,-24)],'Hood')
        wrap('porcelain',26.3,6.2,s,[(.3,-27),(19,-4),(28,-9),(24,-16),(3,-35)],'Gorget',.93,.23)
        wrap('gold',29.52,1.22,s,[(1,-26),(18,-5),(20,-6),(2,-28)],'Seam',.98,.23)
        for j in range(3):
            wrap('silk',25.3,2.64,s,[(7+j*1.35,-44+j*4),(21+j,-37+j*4),(19+j,-41+j*4),(6.35+j,-47+j*4)],'Slash')
        cable('blue',s,[(4,14,0),(16,16,-5),(22,13,-15),(24,9,-25)],2.46)
        for j in range(3):
            x=22.56+j*.67;y=13.47-j*.9;z=-13.3-2.12*j
            beam('gold',(x,s*y,z),(x+.32,s*(y-.44),z-1.27),2.62,n=9,label='Ferrule')
        # Twin pauldrons: overlapping arch, a sloping ivory lip, side-mounted flight pin.
        sculpt('blue',[(-32,0,34*s,12,9,.65),(-21,0,36*s,14.4,11.9,.63),(-10,0,34*s,15.1,13,.58),(-4,0,31*s,11,9,.71)],14,'Deep mantle')
        sculpt('porcelain',[(-18,1,35*s,14.3,13.4,.68),(-12,1,35*s,16.5,13.77,.56),(-3,2,33*s,13.76,12.2,.56),(1,1,32*s,9.4,6.5,.74)],14,'Pauldrons')
        sculpt('silk',[(-20,0,35*s,15,13,.62),(-17,0,35*s,15.52,13.88,.62),(-15.28,0,35*s,15.5,13.82,.62)],14,'Piping')
        for j in range(3):
            fitting('shell',14.26,30+j*4,-22,2.64,6.4,3.06,s,'Gasket',.64)
            fitting('rose' if j==1 else 'gold',15.8,30+j*4,-21,1.52,3.82,.66,s,'Collar light',.56)
        wrap('blue',18.56,5.49,s,[(26,-16),(29,-5),(37,-3),(42,-11),(39,-16)],'Chevron',.88,.032)
        shine('gold',20.62,33*s,-10,4.79,d=1.31)
        for j in range(2):fastener((20.34-.19*j,30+6*j,-11.1),s,.7,'porcelain')
        arc('gold',(0,47.9*s,-15.47),6.81,1.23,1.34,16,axis=1)
        hub('blue',(0,47.8*s,-15.47),5.89,1.8,14,Y)
        hub('rose',(0,48.68*s,-15.47),1.82,1.03,10,Y)
        # Sail backstay, double cap, housing and wake lights.
        wrap('silk',-14.8,5.7,s,[(14,-26),(27,-28),(39,-3),(33,9),(20,-3)],'Sail',.88,.04)
        cable('gold',s,[(-17,16,-35),(-18.2,30,-22),(-18,36,-4),(-17,33,8)],1.03,6,'Stay')
        pipe('steel',[(-12,s*30,-8),(-14,s*34,6),(-14,s*31,13)],1.52,8,'Navigation aerial')
        jewel('aqua',(-14,s*31,13.2),2.3,3,4)
    oculus('blue',(24.46,0,-27),[(-6,10.71),(0,11.8),(2.51,10.6)],12,'Brooch')
    arc('gold',(26.74,0,-27),10.23,1.29,2.68,16)
    hub('glass',(27.1,0,-27),8.97,2.27,16)
    shine('trim',28.5,0,-27,6.71,4,.785,1.32)
    shine('star',29.1,0,-27,8.67,4,0,1.88)
    jewel('rose',(30.2,0,-27),2.7,3.86,2.32)
    # Pressure hood and polarizing convex visor.
    sculpt('blue',[(2,-1,0,13,14,.65),(8,0,0,18.5,17.6,.67),(24,0,0,20.7,20.45,.76),(37,-.5,0,19,18.87,.8),(44,-2,0,14,14,.87)],22,'Hood')
    sculpt('porcelain',[(26,-.37,0,20.66,20.56,.81),(35,-.74,0,20.7,21.72,.78),(41,-2,0,18,18.96,.82),(46,-3,0,13,14,.85),(49,-4,0,7.14,9,.87)],24,'Star helm')
    # The vertical dome brightens toward the lower rim, interlocking latitudes.
    sculpt('glass',[(8,8.6,0,13,11,.72),(15,7.4,0,17.2,18,.72),(24,5,0,21.7,21.2,.72),(33,6.2,0,18,19.41,.75),(37,5,0,14.22,17.63,.81)],30,'Visor')
    sculpt('nebula',[(10,11,0,11.34,12.72,.65),(15,11,0,14.51,17,.68),(20,10.5,0,16.16,18.65,.69),(23,9.84,0,16.82,19.16,.7)],28,'Reflective coating')
    for s in sides:
        # Sculpted half-moon jaw and an angled navigation visor.
        wrap('porcelain',23.7,6.58,s,[(2,1),(3,8),(21,18),(20,11),(12,1),(5,-1)],'Jaw',.85,.34)
        wrap('silk',26.3,1.83,s,[(6,5),(12,12),(20,15),(14,7)],'Cheek',.91,.34)
        wrap('gold',26.2,2,s,[(1,33),(15,32),(22,31),(21,28),(3,30)],'Shade',.94,.32)
        wrap('porcelain',25.91,5.4,s,[(.15,31),(.15,40),(11,41),(21,34),(20,31)],'Brow',.84,.34)
        cable('rose',s,[(27.4,.21,21.6),(27.1,6,22.2),(25.74,12,23.62),(22.14,17.4,26),(18,20.1,27)],.92,6,'Primary sight')
        cable('comet',s,[(26.31,3.5,18.71),(25.62,9,19.44),(23,14.21,21.17),(17,19.36,23.92)],.46,5,'Secondary sight')
        for j,(x,y,z) in enumerate([(26.8,3,26.1),(25.03,8,27.56),(23.72,12.4,26.25),(22.4,14.1,28.61)]):
            jewel('star',(x,s*y,z),.46 if j else .82,.75 if j else 1.38,.89)
        cable('silk',s,[(26.61,3,26.1),(24.91,8,27.56),(23.51,12.4,26.25),(22.3,14.1,28.61)],.24,4,'Chart')
        # Astrolabe ear harness.
        for y,r,w,m in [(20,10.61,5.4,'blue'),(22,9.54,4.52,'porcelain'),(24,8.25,3.21,'gold'),(25.2,7.14,2.19,'silk'),(26.2,4.32,2.64,'dark'),(27,2.86,1.98,'rose')]:
            hub(m,(-1,y*s,21),r,w,16,Y,'Azimuth selector')
        for j in range(6):
            a=j*pi/3
            fastener((-1+cos(a)*6,26.5,21+sin(a)*6),s,.71,'gold',1)
        wrap('blue',-1,6,s,[(16,22),(19,40),(28,53),(28,32),(24,19)],'Sextant fin',.9,.09)
        wrap('gold',2,1.87,s,[(19,29),(22,40),(27,50),(23,33)],'Quadrant',.91,.09)
        pipe('trim',[(-6,s*23,24),(-12,s*19,12),(-13,s*16,6),(-5,s*14,1)],1.38,7,'Tether')
        cable('blue',s,[(17,9,39),(8,11,46),(-6,10,48.22),(-15,8,44.12),(-20,6,36)],2.48)
        cable('gold',s,[(16,8,41),(8,10,47.94),(-6,9,50.24),(-15,7,45.89)],.87,6)
    jewel('blue',(25,0,36.32),7.73,8.38,8.92)
    shine('star',29.34,0,36.45,5.44,d=1.61)
    jewel('rose',(30.1,0,36.45),1.34,2.28,1.34)
    jewel('blue',(22.5,0,6.1),8.7,8.22,11.84,6)
    for j in range(3):
        face('dark',27.13,0,4.54+j*1.87,2.4,8.2-1.5*j,1.26,.36)
    box('rose',28.46,0,6.39,.74,2.7,.71)
    detail_lyra()
    # Rear support survives if the optional rotor is not mounted.
    hub('steel',(-20.5,0,21),11,8.04,16)
    arc('gold',(-24.19,0,21),9,1.76,1.9,20)
    hub('blue',(-24.44,0,21),7.34,2.92,16)
    part(extra[0])
    arc('gold',(0,0,0),31,.89,1.5,42)
    for j in range(4):
        a=90*j
        arc('silk',(.44,0,0),32.28,1.36,1.42,8,a+9,a+61)
        p=(.87,30.23*cos(radians(a)),30.23*sin(radians(a)))
        jewel('rose',p,3.14,3.14,2.13)
        jewel('star',add(p,(.74,0,0)),1.28,1.28,1.84)
    hub('gold',(.63,0,0),3.38,4.27,12)
    for s in sides:
        pipe('silk',[(0,0,0),(0,s*11,7),(0,s*19,15),(0,s*23,20)],.71,4,'Limb')
def detail_lyra():
    # Bridge-piece and clasped navigation scarf.
    jewel('blue',(20,0,-12.7),10.37,10.62,9.58,6,'Scarf')
    jewel('silk',(24.42,0,-14.14),7.23,7.18,4.12,6,'Scarf')
    for s in sides:
        wrap('moon',18.25,5.15,s,[(4,-13),(14,0),(24,1),(16,-11),(7,-19)],'Neckline',.86,.22)
        wrap('silver',21.12,1.83,s,[(6,-14),(18,-2),(14,-8),(7,-16)],'Piping',.91,.22)
        fitting('blue',23.7,10,-42,7.2,9.21,3.11,s,'Shoulder key',1.5)
        for j in range(3):fitting('gold' if j==0 else 'trim',25.47,10,-44.2+j*2.3,5.3,1.15,.92,s,'Thread',.36)
        # Folded breast piping and individual inset mounting lugs.
        cable('silk',s,[(26,4,-25),(25,10,-18),(23,16,-10),(18,21,-6)],.89)
        for j in range(4):
            wrap('gold',29.28,2.05,s,[(15+j,-10-j*1.7),(19+j,-9-j*1.7),(18+j,-10-j*1.7)],'Service mark',.95,.23)
        for j in range(3):
            y=31.3+j*4.19
            wrap('blue',17.2,3.51,s,[(y,-6.8),(y+1.61,-7.6),(y+1.3,-10.9),(y-.3,-10.1)],'Stitch',.92,.044)
            cable('moon',s,[(13,30+j*4,-25),(14.35,29+j*4,-26.5),(13.56,29+j*4,-28)],.72,5)
        cable('gold',s,[(-11,28,-1),(-3,30,1.25),(6,32,1.83),(12,34,-2.22),(15,35,-6.86)],.81,6,'Cord')
        # Quadrant trim and constellation indicators crown the helmet.
        cable('gold',s,[(17.59,17.2,18),(20,15,15.44),(24,8.91,11.49)],.62,5)
        cable('moon',s,[(18,12,38.1),(14,13,39.4),(5,17.27,39.61),(-10,16.59,39.11),(-15,14,37)],.7,5)
        cable('trim',s,[(1,7,48.32),(-2.4,6.2,49.5),(-9.68,6.2,48.64),(-15,6.9,46.1)],.48,5)
        for j in range(3):
            x,y,z=26.1-.93*j,7.96+2.45*j,35.28-.69*j
            jewel('gold',(x,s*y,z),.75 if j==0 else .53,1.02,.98,4,'Pearl')
        # Comms backplate, loom, two pigment breaks and a single clear lens.
        hub('dark',(-11.56,s*17.33,25.4),7.33,5.81,12,Y,'Carrier')
        for j in range(3):
            side('silk',-10.52-j*1.87,s*19,22.43+j*2.51,7,4.28,1.12,.41,'Baffle')
        cable('moon',s,[(-13,15,7),(-16.2,16,14),(-18,13,26),(-14,12.1,31)],.91,6)
        cable('blue',s,[(-17.93,27,-24),(-17.64,34,-6),(-14,32,8)],1.14,7)
        for j in range(3):
            box('gold',-18.54,s*(23.3+2*j),-12+j*1.9,2.24,1.03,5.4)
    # One brass astrolabe eyepiece and a small horizon scale.
    p=(25.82,-13.28,19.28)
    arc('gold',p,4.58,.86,2.33,16)
    arc('blue',add(p,(-1,0,0)),4.73,1.75,2.14,16)
    for j in range(5):
        t=.43+.61*j
        hub('star',(27.2,p[1]+4.13*cos(t),p[2]+4.13*sin(t)),.38,.65,6)
    cable('gold',-1,[(24.2,16.37,20),(20,21,19),(12,23.3,18),(5,23.7,21)],.86,6)
    arc('gold',(28.31,0,-27),9.41,.63,1.17,10,a=203,b=336)
    for j in range(3):
        jewel('rose' if j==1 else 'trim',(26.8,0,-16.9+2.68*j),1.1,1.5,2.3)
    for j in range(7):
        a=(j-3)*.35
        x,y,z=28.19,9.65*sin(a),-27+9.65*cos(a)
        hub('blue',(x,y,z),.54,.62,6)
    # Navy cap rail.
    arc('silver',(0,0,43.41),16.87,1.45,1.23,14,23,163,axis=2)
    crown('silk',-2,0,49.49,13,14,1.57,3.35)
    for j in range(4):box('gold',-4.3+2.21*j,0,50,1.11,8.67,.98)
def beryl():
    part(deck(1));cradle(1)
    # Interlocking pectoral armor with a load-bearing waist and dual furnace vents.
    for s in sides:
        wrap('deep',19,13.5,s,[(.1,-46),(0,-14),(12,-5),(23,-8),(29,-24),(19,-46)],'Sternum',.83,.19)
        wrap('green',24.82,5.05,s,[(.28,-33),(.25,-16),(15,-5),(26,-7),(25,-19),(18,-33)],'Bastion',.91,.18)
        wrap('patina',26.52,4.21,s,[(1,-17.46),(13,-8),(20,-7.51),(22,-10),(17,-16),(3,-21)],'Bolt catch',.95,.21)
        wrap('brass',24.36,5.71,s,[(2,-44),(5,-30),(21,-30),(18,-42),(12,-46)],'Rib gasket',.94,.17)
        for j in range(3):
            fitting('dark',25.25-j*.4,13,-33.31-j*4.17,13.44,3.16,4.18,s,'Glove catch',.92)
            fitting('steel',27.48-j*.4,13,-33.1-j*4.17,9.41,1.31,1.22,s,'Grip',.42)
        for j in range(2):
            wrap('ink',27.03,1.38,s,[(14,-18.34-j*3),(22,-16.27-j*3),(21,-18.3-j*3),(14,-20.61-j*3)],'Gills',.86,.18)
        fitting('steel',19.22,23,-20.3,6.21,29,8.3,s,'Upright',1.61)
        fitting('dark',22.5,23,-20.1,4.85,23,4.55,s,'Inset',1.16)
        for j in range(4):
            fitting('brass' if j!=1 else 'amber',24.88,23,-13.21-4.36*j,4.37,2.31,1.43,s,'Lock',.72)
        # Bellied pauldrons, chamfered green plates, dark moats, copper highlights.
        side('dark',-.58,34*s,-20.1,29.1,23.34,30,5.58,'Pauldron')
        side('green',.52,35.8*s,-14,31.37,23.04,20.11,4.1,'Upper arm')
        side('brass',.52,35.6*s,-15.61,31.86,24.2,7.44,2.32,'Girth')
        side('deep',.48,35.61*s,-9.6,32.37,25.4,13.7,4.82,'Shoulder roof')
        side('patina',1.58,35.24*s,-8.32,32.41,24.73,11.43,3.67,'Shoulder coping')
        for j in range(3):
            # Crenellations stay below the open flywheel on the left.
            x=-10.1+10.8*j
            side('green',x,s*35.61,-3.14,8.13,23.3,7.41,2.18,'Merlon')
            crown('jade',x,s*35.61,.57,7.1,22.38,1.43,.56,'Cap')
            side('brass',x,s*47.23,-3.15,5.4,.91,3.41,.59,'Apron')
        # Side-facing forged hex action and riveted retaining ring.
        for y,r,w,m in [(46.15,8.73,3.2,'shell'),(47.84,7.21,2.43,'bronze'),(48.39,5.6,1.79,'ink'),(49.21,3.19,1.38,'amber')]:
            hub(m,(.74,y*s,-17.73),r,w,8,Y,'Shoulder coupling')
        for j in range(6):
            a=j*pi/3
            fastener((.74+cos(a)*6.6,48.81,-17.63+sin(a)*6.6),s,.82,'gold',1)
        fitting('ink',16.81,35.4,-12.21,17.92,16.32,4.9,s,'Shield',3.16)
        fitting('green',19.08,35.36,-11.37,16.16,15.26,3.57,s,'Shield skin',3.12)
        if s==1:fortress(20.89,35.4*s,-11.43,5.43,'gold','white')
        else:
            hub('cup',(21.2,-35.4,-11.43),5.96,1.5,10)
            arc('brass',(22,-35.4,-11.43),5.6,.77,1.1,16)
            arc('dark',(22.5,-35.4,-11.43),4.44,1.49,1.3,16)
            for j in range(6):
                a=j*pi/3
                hub('amber' if j==0 else 'steel',(23.11,-35.4+3.52*cos(a),-11.43+3.52*sin(a)),.63,.63,6)
            jewel('white',(22.16,-35.4,-11.43),1.62,2.34,1.31)
        for j in range(3):
            fitting('bronze',14.54,35.21,-22.4-4*j,18.2-j*2,3.8,3.1,s,'Louver',1.09)
            fitting('steel',16.2,35.21,-22.3-4*j,11.53,1.51,1.12,s,'Shoulder key',.48)
        # Segmented air lines, two industrial tanks on the pack.
        cable('ink',s,[(7,18,-9),(13,20,1),(16,18,9),(19,13,11)],2.18,9)
        for j in range(5):
            beam('brass',(10+j*1.1,s*(19.1-j*.21),-4.13+j*2.14),(10.51+j*1.1,s*(19.1-j*.21),-2.98+j*2.14),2.35,n=9,label='Baffle')
        for j in range(2):
            y=19+j*7.91
            hub('deep',(-18,s*y,-17.1),4.78,42.9 if not j else 34.2,10,Z,'Tank')
            for t in (-31,-10,-4):
                hub('bronze',(-18,s*y,t),5.11,2.47,10,Z,'Tank wrap')
            hub('brass',(-18,s*y,3-j*4.2),4.5,5.7,10,Z)
            hub('amber',(-18,s*y,6.12-j*4.2),3.54,1.63,10,Z)
        cable('brass',s,[(-17,20,-29),(-24,19,-34),(-25,11,-38)],1.86)
    # Kiln hatch, beveled central escutcheon and starter lug.
    face('ink',24,0,-26,6.1,20.63,22,4.22,'Clasp')
    face('brass',27.61,0,-26,4.42,18.6,19.18,3.41,'Escutcheon')
    face('deep',29.55,0,-26,2.38,15.98,16.45,3.21,'Insignia')
    fortress(30.91,0,-25.88,6.6,'gold','amber')
    for s in sides:
        for z in (-31,-20):fastener((29.63,8.09,z),s,.68,'steel')
    for j in range(4):
        box('dark',23.61,0,-38-j*3,7.26,10.3,2.29,'Buckle')
        box('patina',27,0,-38.26-j*3,1.91,6.71,1.11,'Strake')
    # Angular steel sallet with flared front and an inset orange slit.
    sculpt('deep',[(1,0,0,14.47,13,.55),(8,-.63,0,19.32,17.4,.56),(24,-.51,0,20.77,21.21,.57),(37,-1,0,18.48,19.97,.52),(41,-1,0,17,16,.53)],20,'Sallet')
    sculpt('ink',[(11,3,0,18,16,.48),(20,4,0,21,20.68,.54),(28,4,0,21.35,20.8,.54),(32,1,0,19,19,.59)],22,'Face shadow')
    sculpt('cup',[(19,4,0,20,18.42,.48),(23,5.68,0,20,20.51,.49),(28,5.22,0,20.73,20.28,.48)],24,'Visor')
    sculpt('green',[(26,-.14,0,22.61,23.12,.53),(32,.53,0,22.5,23.24,.57),(42,-2.7,0,17,19,.56),(45,-3,0,13,14,.55)],22,'Casque')
    # Exhaust stack and upper reinforced brow.
    for s in sides:
        wrap('bronze',24.66,7.73,s,[(.12,28),(15,29),(22,34),(11,43),(.2,45)],'Brow',.92,.24)
        wrap('green',27.38,5.51,s,[(.15,28),(12,29),(21,30),(10,40),(.21,43)],'Brow plate',.89,.24)
        wrap('gold',29.12,2.47,s,[(1,27),(13,27),(21,29),(21,31),(13,29),(1,30)],'Brow edge',.94,.24)
        wrap('amber',26.8,2.21,s,[(1.65,22),(4,25.35),(16.68,25.87),(15.41,22.77),(6,21.11)],'Optic',.98,.094)
        wrap('white',27.95,.92,s,[(2.92,23.87),(5.6,25.13),(12.87,25.16),(12,24.46),(6,23.72)],'Dazzle',.95,.094)
        wrap('bronze',24.13,6.86,s,[(7,4),(11,19),(22,23),(21,9),(16,4)],'Cheek',.92,.22)
        wrap('brass',26.66,3.24,s,[(12,9),(14,17),(21,21),(20,13)],'Cheek ridge',.9,.22)
        wrap('patina',21.72,5.38,s,[(11,3),(17,4),(23,14),(24,9),(17,0)],'Jaw',.94,.26)
        for j in range(3):
            fitting('shell',20.17,20.3,11+2.65*j,4.1,1.72,4.35,s,'Intake',.54)
        # Ribbed ear gate with a three-color radial valve.
        for y,r,w,m in [(20,11.48,6.75,'bronze'),(22.68,10.18,4.77,'deep'),(24.31,8.62,3.53,'brass'),(25.56,6.72,2.58,'ink'),(26.35,4.83,2.56,'green'),(27.52,2.41,1.21,'amber')]:
            hub(m,(-3,y*s,20),r,w,10,Y,'Valve')
        for j in range(5):
            a=tau*j/5
            fastener((-3+7.62*cos(a),26.05,20+7.62*sin(a)),s,.87,'gold',1)
        for j in range(3):
            side('green',-10.45+11*j,s*12.39,41.19,8.12,9,10.26,1.92,'Crenel')
            side('brass',-10.45+11*j,s*12.31,46.19,7.77,8.15,1.39,.63,'Ridge')
        cable('brass',s,[(-16,18,22),(-22,15,27),(-23,11,38),(-11,9,45)],1.81)
        for j in range(3):
            side('shell',-18.6,s*11.77,10.19+j*4.53,8.61,10.17,3.29,1.21,'Louvre')
            fastener((-17,17.13,10.19+j*4.53),s,.96,'silver',1)
    face('brass',26.1,0,36.4,6.71,9.21,21.31,2.12,'Keystone')
    face('ink',29.42,0,37.1,1.83,6.9,13.13,1.66,'Maker seal')
    jewel('amber',(30.1,0,37.11),2.31,5.13,2.21)
    face('dark',25.42,0,24.2,4.29,4.4,9.6,2,'Bridge')
    # Grille of the blacksmith's breathing filter.
    face('bronze',21.43,0,11.17,9.37,23.51,18.11,3.23,'Furnace')
    face('ink',26.52,0,11.37,4.27,20.74,16.31,3.31,'Breather')
    for j in range(5):
        box('brass',28.26,(j-2)*3.45,11.46,2.55,1.33,12.3,'Grille')
    for j in range(4):
        box('coal',28.51,(j-1.5)*3.45,12.94,.66,1.49,7.84,'Heat')
    for s in sides:
        for z in (5.78,16.87):fastener((28.3,7.72,z),s,.81,'steel')
    # The governor's back and pedestal remain with the body on low-cost equipment.
    face('deep',2.03,-35.63,6.1,11.28,15.1,22.4,3.71,'Gear support')
    hub('bronze',(5.48,-36,15),9.04,5.3,14)
    hub('steel',(7,-36,15),3.01,6,12)
    hub('ink',(-6,36,11.54),5.13,23,10,Z,'Forge chimney')
    for j in range(3):hub('brass',(-6,36,13+4*j),6.3,2.45,10,Z)
    hub('deep',(-6,36,23.41),5.37,4.41,10,Z)
    crown('amber',-6,36,25.34,6.24,6.2,1.26,1.26,'Chimney')
    detail_beryl()
    part(extra[1])
    # Mechanical governor, full 12-tooth wheel with an eccentric orange witness line.
    arc('brass',(0,0,0),9.72,2.32,3.65,24)
    arc('cup',(1.75,0,0),9.1,1.23,1.16,24)
    hub('ink',(0,0,0),3.38,4.62,12)
    hub('gold',(2.12,0,0),2.39,2.47,6)
    for j in range(12):
        a=j*pi/6
        radial('amber' if j%4==0 else 'bronze',0,10.37,a,0,3.16,2.04,2.36,'Gear tooth')
    for j in range(6):
        a=j*pi/3
        radial('patina',0,5.32,a,0,2.55,5.88,2.53,'Spoke')
def fortress(x,y,z,r,mat,signal):
    for j in (-1,0,1):
        h=r*(1.31 if j else 1.81)
        box(mat,x,y+j*.58*r,z+h*.5-.83*r,1.07,r*.41,h,'Tower')
    box(mat,x+.11,y,z-r*.15,1.3,1.5*r,.31*r,'Bridge')
    jewel(signal,(x+.7,y,z+.34*r),r*.16,r*.29,.67)

def pin(i):
    part(roster[i].lower())
    paint='blue' if not i else 'deep'
    metal='gold' if not i else 'brass'
    y=-4.56
    box('dark',-6.68,-3.67,3.15,1.61,5.61,3.19,'Key')
    face(metal,-7.43,y,3.15,.42,5.17,4.9,1.14,'Buckle')
    face('ink',-7.73,y,3.15,.38,4.74,4.36,1.01,'Plate')
    if not i:
        shine('trim',-7.97,y,3.15,1.85,4,.785,.27)
        shine('star',-8.06,y,3.15,2.23,4,0,.33)
        jewel('rose',(-8.31,y,3.15),.74,1.14,.44)
    else:
        for j in (-1,0,1):
            h=2.69 if j else 3.99
            face('gold',-8.13,y+1.36*j,1.27+h*.5,.47,1.03,h,.21,'Bastion')
        box('amber',-8.41,y,2.83,.21,3.78,.68)
        jewel('deep',(-8.42,y,4.21),.46,.81,.23)
def build():
    models.clear()
    lyra();beryl();pin(0);pin(1)

def detail_beryl():
    # An offset casting chute introduces an asymmetric shoulder line.
    side('cup',-6,36,4.1,13.7,14.41,7.41,2.14,'Flue')
    pipe('bronze',[(-6,36,11),(-9,36,12),(-14,34,9),(-18,28,3)],2,7,'Drain')
    for j in range(4):
        box('patina',-1,36,8+j*2.71,4.17,3.11,1.31)
    side('deep',-16,-28,-10,11.52,11.32,23.84,3.6,'Pack')
    pipe('brass',[(1,-34,16),(-7,-33,16),(-15,-32,9),(-17,-27,-5)],1.77,7,'Belt return')
    arc('patina',(-19.77,0,20),9,1.53,5,18)
    hub('ink',(-21,0,20),8.73,4.17,16)
    arc('steel',(-23.1,0,20),7.45,1.44,1.87,16)
    face('cup',-23,0,20,3,9.56,9.38,2,'Ignition')
    for j in range(3):
        box('amber',-24.32,2.22*(j-1),20,1.43,.91,6.45)
    for s in sides:
        # Hard-hat ribs, clamping lugs and pressure teeth.
        side('deep',-.5,s*5.72,44.6,29.65,4.79,4.52,1.32,'Rafter')
        for j in range(3):
            x=-10.45+11*j
            hub('dark',(x,s*12.38,46.62),2.19,.99,8,Z)
            hub('steel',(x,s*12.38,47.26),1.51,.62,6,Z)
        cable('gold',s,[(15,9,38),(6,11,42),(2,12,45)],.66)
        wrap('deep',28.26,1.61,s,[(6,36.3),(6.35,38.43),(12.26,37),(16.31,33),(12.81,33.74)],'Talon',.96,.24)
        for j in range(3):
            y=7+j*2.62;z=34.62-j*.44
            box('patina',28.11-y*.24,s*y,z,1.66,1.22,3.31,'Vent')
        for j in range(2):
            fastener((25.04-.51*j,14+3*j,12.23+3*j),s,.93,'gold')
            fastener((20.87,39-8*j,-17.21),s,.89,'gold')
        for j in range(3):
            y=29+j*5.61
            fitting('patina',15.13,y,-4.78,2.61,5.62,3.16,s,'Trim',.81)
            fitting('brass',16.38,y,-4.9,1.21,3.22,1.52,s,'Seam',.41)
            cable('steel',s,[(-13.87,y,-7),(-16,y,-19),(-12,y,-29)],1.08,5,'Lashing')
        wrap('brass',19,5.53,s,[(4,-7),(9,-2),(26,-7),(19,-13),(14,-9)],'Collar',.91,.23)
        wrap('green',22.32,3.73,s,[(4,-8),(6,-4),(15,-7),(19,-13),(8,-13)],'Flap',.92,.23)
        # Hardened chest seams.
        cable('brass',s,[(26.11,6.24,-18.43),(23.7,12,-14),(22.63,18,-13.04)],.94,6,'Bond')
        for j in range(3):
            fitting('brass',24,14.61+j*1.71,-13.11-.68*j,1.14,3.14,2.18,s,'Clasp',.39)
        side('green',-15,s*12,-39,17,8.63,13,2.51)
    # Fragment-resistant short gable over the gorget.
    face('ink',19,0,-12.76,10.63,16.14,9.19,2.11,'Flexible collar')
    for j in range(3):
        box('steel',24.8,0,-9.91-2.42*j,2.44,12.71-1.21*j,1.34)
    face('brass',25.19,0,-10.15,2.42,5.46,3.8,.86)
    box('amber',26.65,0,-10.15,1.12,2.72,1.28)
    # Cooling cap split across the cheeks.
    face('brass',27.36,0,4.52,3.66,16.7,2.72,1,'Trim')
    for j in range(4):
        box('dark',29.26,(j-1.5)*3.49,4.71,.96,1.21,1.67)
    for s in sides:
        cable('brass',s,[(24.17,9.81,18.82),(26,9.11,17.86),(28.14,8.67,15.36)],.69,6)
        for j in range(3):fitting('cup',26.7-j*.33,6.21+3.14*j,24.26,1.14,1.24,1.49,s,'Contrast',.37)

if __name__=='__main__':
    build();write()
