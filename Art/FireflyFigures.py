"""Firefly / Foxfire courier and Peal artisan operator rigs. +X forward +Y right +Z up in cm."""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
POR=OUT.parent/'Portraits'
roster=('Rill','Orris')
joints=('body','head','upper_l','lower_l','hand_l','upper_r','lower_r','hand_r','panel_l','panel_r','device','waist','thigh_l','shin_l','boot_l','thigh_r','shin_r','boot_r')
def key(i,j):
    n=roster[i].lower()
    return 'deck_'+n if j==0 else n+'_'+joints[j]

def themeof(name):return int('orris' in name)
def colors(i):
    metal=dict(ink='08121c',dark='142633',shell='2e414c',steel='687481',silver='c7d2d7',gold='e4a756',
               glass='081d2c',porcelain='f4ede6')
    if not i:
        return dict(metal,main='d32b38',edge='ff5359',lamp='ff7165',metal='ea8036',warm='ff883e',
                    silk='105667',light='fff1d6',sky='97efec',glaze='91253a')
    return dict(metal,main='563a98',edge='b28bff',lamp='ffe09a',metal='c88939',warm='f1bc58',
                silk='2a2054',light='f5ecd7',sky='bdc9ff',glaze='764bbf')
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


def stand(i):
    part(roster[i].lower()+'_stand')
    for c,a,b,r in [('shell',-59.48,-56.35,30.91),('metal',-56.42,-55.12,30.1),('main',-55.24,-52.65,28.96),('ink',-52.76,-49.69,24.61)]:
        sculpt(c,[(a,0,0,r-.71,r+1.,.91),(a+.51,0,0,r,r+1.7,.91),(b,0,0,r-.71,r+1,.91)],32,'Plinth')
    for j in range(16):
        sector(j*tau/16)
        face('lamp' if j%4 else 'edge',30.9+1.69*abs(sin(j*tau/16)),0,-58.01,1.07,4.21,1.33,.4)
    sector()

# The flared scanner ears and the deep acoustic cowl use separate shell forms.
# Forward is +X. New pieces can be inspected by their vertex group names.
def mark(i,p,r):
    x,y,z=p
    if i:
        for s in sides:
            plate('lamp',x,.17*r,[(y+a*s*r,z+b*r)for a,b in [(.17,.86),(.55,.97),(.57,-.16),(.16,-.63),(.1,-.29)]],'Twin fork')
        face('metal',x,y,z-.58*r,.21*r,.24*r,.93*r)
        jewel('light',(x,y,z+.27*r),.134*r,.31*r,.25*r)
    else:
        for s in sides:
            plate('lamp',x,r*.17,[(y+a*s*r,z+b*r)for a,b in [(0,-.72),(.05,-.06),(.96,.95),(.73,-.08)]],'Swift mask')
            plate('light',x+.03*r,.14*r,[(y+a*s*r,z+b*r)for a,b in [(.28,-.7),(.84,-.31),(1,.03)]],'Wake')
def rill():
    part(key(0,1))
    sculpt('ink',[(-1.5,1,0,7.4,6.6,.75),(3,3,0,10,10,.79),(13,1,0,14,14,.69),(23,-2,0,11,12,.71),(26,-3,0,9,9,.7)],20,'Insulated head')
    sculpt('main',[(9,-6,0,9,13,.79),(18,-3,0,16,15.6,.83),(22,-3,0,16,15,.8),(26,-4,0,13,12.6,.82),(28,-4,0,7,9,.89)],24,'Flight shell')
    sculpt('glass',[(3,10,0,5,7,.85),(7,7,0,11,12,.7),(15,6,0,12.6,14.31,.65),(20,5,0,11,13,.61)],22,'Smoke visor')
    # Contoured short narrow muzzle, ceramic cheek fans and continuous brow.
    spine('light',[(9,8.3,1,10,2,2),(14,6,1,9,1,2),(20,3.7,3.8,8,.7,.94)],'Porcelain snout')
    plate('ink',20.31,2.43,[(-3.2,8.3),(3.2,8.3),(.8,5.67),(-.8,5.67)],'Forward pickup',.74)
    face('lamp',21.63,0,7.6,.36,2.81,.6,.22)
    for s in sides:
        wrap('main',20.2,4,s,[(.03,16),(3,22),(9,24),(16,21),(14,18),(4,14)],'Forehead',.94,.52)
        wrap('edge',22.18,.73,s,[(0,15.7),(1.6,20.17),(11.33,23),(14.61,21.86),(4,18.26)],'Edge',.76,.52)
        wrap('ink',20.55,2.74,s,[(.32,11.3),(1.78,16.9),(14.81,20.8),(14.5,11.73),(6.64,8.64)],'Lens well',.88,.393)
        wrap('lamp',22.02,.74,s,[(2.56,13.55),(12.86,17.69),(10.33,13.38),(5.39,11.81)],'Glass eye',.9,.386)
        wrap('light',22.47,.37,s,[(4.12,13.46),(11.9,16.55),(8.76,14.37)],'Catchlight',.89,.39)
        wrap('main',17.77,4,s,[(.25,6),(8.1,11.16),(17.91,12.4),(13.3,5.2),(6,1.72)],'Red cheeks',.92,.32)
        wrap('light',20.06,1.33,s,[(2.76,5.65),(7.18,9.14),(20.6,11.46),(13.04,6),(6.32,3.39)],'Cheek feather',.9,.32)
        for j in range(2):
            wrap('edge' if j else 'metal',20.76,.58,s,[(6.9+3*j,5.46+1.31*j),(8+3*j,8.45+1.09*j),(9.26+3*j,8.64+1.09*j),(8.1+3*j,6.06+1.31*j)],'Wayfinding slash',.94,.326)
        # Six-sided folded and recessed ears, with a hinge and four receiving traces.
        wrap('ink',1.2,9,s,[(4.9,24.6),(8.5,31),(19.63,41.54),(19.11,28.84),(13.4,18.18)],'Ear base',.97,.33)
        wrap('main',6.02,2.46,s,[(4.31,23.7),(7.88,30.5),(19.91,42.27),(18.22,28.89),(14.36,18.64)],'Fox ear',.91,.33)
        wrap('light',7.48,1.15,s,[(7.87,25.07),(17.61,37.12),(16.43,28.18),(13.56,22.5)],'Ear welt',.94,.33)
        wrap('glaze',8.08,.52,s,[(9.14,25.47),(16.66,34.91),(15.25,28.34),(13.73,23.99)],'Ear membrane',.98,.33)
        for j in range(3):
            beam('lamp',(4.42-j*.35,s*(11.6+j),25.8+j*1.59),(3.42-j*.097,s*(14.05+j*.34),26.23+j*1.59),.36,.22,n=5,label='Receiver trace')
        for y,r,d,m in [(14.46,7.66,5,'shell'),(16.84,6.24,2,'metal'),(18,5.72,1.76,'main'),(18.98,4.19,1,'ink'),(19.59,2.42,.981,'lamp')]:
            hub(m,(-3.15,s*y,12.65),r,d,12,Y,'Audio filter')
        arc('light',(-3.15,s*19.65,12.65),3.9,.55,.55,11,17,242,1)
        cable('silk',s,[(-13,7,14),(-17,12,10),(-16,16,6),(-10,17,4),(-3,16,8)],1.27)
        for j in range(3):
            beam('metal',(-10+j*3,s*10,22),(-6+j*3,s*8,26.66),.56,n=5)
    for s in sides:
        for j in range(2):
            beam('ink',(17.4,s*(12.3+j),7.9-1.45*j),(16.03,s*(17.22+j),9.03-1.67*j),.51,.24,n=6,label='Filament')
    # Mechanical muzzle intake and directional tracking lamp on the right hinge.
    for k in range(3):
        face('glaze',19.64,1.58*k-1.58,4.03,.89,.74,1.1,.19,'Air filter')
    for y in (18.3,19.5):
        hub('light',(-3.07,y,12.65),.97,1.27,8,Y,'Survey pickup')
    band('silk',16,3.14,[(-8,12),(-12,21),(-12.53,24.61),(-10,24.47),(-3.43,16)],'Bent whisker')
    hub('warm',(-11.64,16,23.37),1.74,4.2,10,Y)
    hub('lamp',(-11.64,18.37,23.37),1.02,1.6,8,Y)
    jewel('ink',(20.91,0,19.23),2.31,3.9,3.06)
    jewel('metal',(22.48,0,19.23),1.7,3.04,1.1)
    jewel('lamp',(23.07,0,19.23),.94,1.93,1.04)
    crown('ink',-3,0,27.39,12,4.21,1.72,.76)
    for i in range(4):crown('light' if i==3 else 'metal',-7.48+i*2.84,0,28.52,1.94,2.91,.93,.5)
def orris():
    part(key(1,1))
    # A hanging clapper in an open brass crescent. Two resonators run from
    # the jaw up through the crown on opposite sides of a suspended gem.
    sculpt('silk',[(-3,1,0,9,9,.7),(5,1,0,14,14,.7),(17,-1,0,16,16,.73),(26,-2,0,12,13,.8),(30,-2,0,6,9,.9)],24,'Cowl')
    sculpt('main',[(2,-9,0,8,13,.84),(11,-7,0,13,17,.76),(24,-5,0,13,17.41,.8),(29,-5,0,11.5,14,.83),(32,-4,0,7,9,.89)],24,'Bell bonnet')
    for j in range(2):
        arc('metal' if j==0 else 'gold',(-7+4*j,0,16.1),17.95-j*.07,.94,1.74,24,6,174,0,'Crown bands')
    arc('edge',(-12,0,17),15.71,.98,3,24,0,180)
    hub('dark',(9,0,13.2),15.68,11,24)
    lens('glass',(15,0,13.56),14,6.42,28)
    arc('metal',(17.21,0,13.37),15.56,1.62,3.45,27,138,401,label='Bell rim')
    for s in sides:
        for x,y,r,d,m in [(-4,15,9.1,5.7,'shell'),(-4,18.65,7.68,2.26,'metal'),(-4,19.88,7.1,1.45,'glaze'),(-4,20.86,5.78,1.28,'silk'),(-4,21.67,3.79,1.42,'warm'),(-4,22.55,2.24,1,'lamp')]:
            hub(m,(x,y*s,15.34),r,d,16,Y,'Regulator')
        for j in range(8):
            a=tau*j/8
            hub('gold',(-4+4.85*cos(a),s*21.55,15.34+4.85*sin(a)),.53,1,6,Y,'Peg')
        cable('metal',s,[(-5,20,16),(-2,20,6),(5,19,4),(13,14,9),(16,11,16)],1.19,9,'Earcup linkage')
        wrap('main',18,4,s,[(1,5.7),(13,11.64),(17,15.3),(16,5.42),(5,-1.24)],'Jaw',.94,.15)
        wrap('metal',20.07,1.13,s,[(3,3.9),(14,10.18),(16.4,9.32),(5.2,2.14)],'Jaw trim',.93,.15)
        wrap('metal',17.63,6.21,s,[(1.8,22),(4.34,46.3),(8.93,47.21),(8.2,21.41),(5.41,18.17)],'Fork arm',.94,.235)
        wrap('silk',21,.78,s,[(3.8,23.12),(5.49,44.15),(7.7,44.61),(6.58,22.61),(5,21.61)],'Damper',.91,.235)
        wrap('lamp',21.56,.55,s,[(4.92,23.81),(5.98,42.7),(7.18,42.7),(6.12,24.01)],'Wave trace',.98,.235)
        for j in range(3):
            x=5-2.8*j;y=11.9+j*2.5;h=35.7-j*3.66
            beam('glaze',(x,s*y,20),(x-3.4,s*(y+.83),h),2.5,1.98,label='Organ')
            beam('warm',(x-3,s*(y+.72),h-2.3),(x-3.5,s*(y+.88),h+.65),2.37,n=9)
            hub('ink',(x-3.55,s*(y+.88),h+.94),1.38,1.15,10,Z)
        wrap('metal',19.83,2.8,s,[(0,19),(4.14,22.6),(15,21.56),(17.91,16.64),(8.2,18.1),(0,16.37)],'Temple beam',.91,.24)
        wrap('lamp',20.17,.63,s,[(3,13.27),(4.3,15.18),(11,14.59),(9.69,12.86),(4.45,11.94)],'Luminous aperture',.92,.172)
        for j in range(3):
            face('warm',19.74-j*.43,s*(6.17+2*j),9.6+.75*j,1.06,.63,1.73,.18,'Harmonic mark')
        fastener((20.1,11.88,19.41),s,.98,'light')
    jewel('warm',(19.54,0,18.3),4.61,5.82,4.98)
    jewel('glaze',(22,0,18.3),3.11,4.18,2.32)
    jewel('lamp',(23.32,0,18.3),1.96,2.83,1.6)
    jewel('lamp',(17,0,37.1),2.4,3.13,4.61,6,'Sympathetic gem')
    face('dark',17.92,0,5.27,7.01,10.6,11.18,2.75)
    for k in range(5):
        face('warm' if k%2 else 'metal',21.92,k*1.82-3.64,5.9,.82,1.18,9-abs(k-2)*1.46,.37,'Harmonium grille')

def torso(i):
    stand(i)
    part(key(i,0))
    w=21.85+5.27*i
    sculpt('dark',[(-55,0,0,12,16,.7),(-45,0,0,13,15,.88),(-38,0,0,13.73,16,.77),(-24,0,0,17,w,.75),(-13,0,0,15,w,.72),(-7,-1,0,12,17,.72)],20,'Insulated mesh')
    for j in range(3):
        z=-51+j*4.8
        sculpt('silk' if j!=1 else 'shell',[(z,.5,0,13.8,16+j,.69),(z+1.61,.78,0,15.6,18+j,.75),(z+4.4,0,0,14.57,16.84+j,.71)],16,'Abdominal panels')
        face('metal' if j==1 else 'glaze',16.11,0,z+1.8,1.78,11+2*j,2.14,.74)
    sculpt('main',[(-39,1,0,14,16,.69),(-27,2,0,17.31,w,.65),(-16,.28,0,17.22,w+.31,.65),(-9,0,0,14.61,18,.86)],20,'Jacket')
    hub('shell',(0,0,-4.3),11,12.4,18,Z)
    ribs((0,0,-5),Z,10.13,['metal','dark','edge','shell'],16)
    side('ink',-15,0,-22,11,w*1.68,24,3.71,'Battery case')
    for s in sides:
        hub('dark',(0,s*(w+2),-13),7.94,11.54,14,Y,'Glide joint')
        for j in range(3):
            face('metal',-20.1,s*12,-17-3.84*j,2.24,7.32,1.88,.46,'Fins')
        cable('steel',s,[(-19,10,-31),(-20,15,-26),(-11,19,-18),(-7,18,-13)],1.28)
        side('main',-17,s*11,-9,10,11,10,2,'Buttress')
        for j in range(4):
            x=-13.1-j*2.12
            box('gold',x,s*11,-4.27,1.44,7.1,1.47,'Stitch')
        if not i:
            wrap('silk',18.66,7.42,s,[(2,-30),(17,-11),(22.4,-14),(19.7,-22),(11.5,-34),(6,-35)],'Runner webbing',.94,.41)
            wrap('light',22.87,1.93,s,[(2,-30),(16.51,-14),(17,-18),(7.26,-33)],'Reflector',.94,.41)
            for j in range(3):
                fastener((18.9-j*.76,11+1.83*j,-26+j*2.1),s,.81)
            cable('metal',s,[(15,4,-40),(16,13,-35),(15,19,-27),(6,23,-20)],.88)
            wrap('glaze',17.74,6,s,[(13,-12),(17.84,-20),(23,-17),(22,-10),(17,-7)],'Yoke',.94,.38)
        else:
            wrap('metal',19.67,7.21,s,[(2,-29),(19,-8),(23,-10),(26,-17),(12,-36),(3,-37)],'Forged mantle',.95,.28)
            wrap('silk',23.44,2.92,s,[(4,-30),(19,-11),(22,-13),(24,-17),(12,-34)],'Vitreous',.87,.28)
            for j in range(4):
                y,z=11.3+j*3,-28.11+j*3.46
                beam('warm',(24.77-y*.28,y*s,z),(24.15-y*.28,(y+1.81)*s,z-1.88),.61,n=7,label='Stave')
                jewel('lamp' if j==3 else 'metal',(25.2-.28*y,s*y,z),1.27,1.94,.93)
            for j in range(3):
                cable('gold',s,[(18,2,-26),(20,11,-27.83-j*2),(17,18,-25-j*2),(11,24,-17-j*.91)],.45,5,'Watch chain')
    if not i:
        for j in range(2):
            z=-12.4-j*3.56
            wrap('silk',19.61,3.,-1,[(4,z),(8.62,z+3.71),(15.72,z+1.12),(12.76,z-1.21)],'Radio collar',.91,.35)
        # A forked red muffler at the jaw with a tabbed ivory messenger strap.
        for j in range(3):
            z=-14+j*3.6
            sculpt(['glaze','main','edge'][j],[(z,-1,0,16.2,17.9,.74),(z+2,0,0,17.9,19.1,.75),(z+4.21,0,0,16.5,17.6,.81)],18,'Scarf')
        beam('light',(-3,15,-6),(15,-13,-43),2.27,n=8,label='Harness') # rear cable
        for j in range(4):
            z=-7.81-j*2.42
            beam('warm',(15.59,9,z),(14.1,12,z+.44),.66,n=6,label='Tag')
    else:
        for j in range(3):
            r=17+j*1.3
            rim('metal' if j%2==0 else 'warm',(-2,0,-9.86+j*2.4),r,5,2.61,24,2)
        for j in range(15):
            a=tau*j/15
            hub('glaze',(-2+19*cos(a),19*sin(a),-6),.96,3.64,6,Z)
        # Four domed enameled arches along the clavicle.
        for s in sides:
            for j in range(2):
                x=18.76-j*1.74
                y=6.98+j*4.85
                jewel('warm',(x,y*s,-14.29),3.41,4.72,5.17)
                jewel('main',(x+2,y*s,-14.29),2,3.22,2)
                jewel('lamp',(x+2.89,y*s,-13.87),.89,1.68,1.17)
            arc('warm',(16,s*12.29,-30),7.75,.41,1.05,18,192,349)
            for j in range(6):
                a=radians(201+j*27)
                hub('metal',(16,s*12.29+7.68*cos(a),-30+7.75*sin(a)),.69,1.22,7)
    z=-23.31-2.8*i
    for j,(m,r,d,x) in enumerate([('ink',8.76,6,20),('metal',8.09,2,23.2),('dark',7.12,2,24.11),('silk',5.93,1.36,24.84)]):
        if i:hub(m,(x,0,z),r,d,12,X,'Guild clasp')
        else:plate(m,x,d,[(-r,.22*r),(-.45*r,.9*r),(.45*r,.9*r),(r,.22*r),(.81*r,-.35*r),(0,-1.1*r),(-.81*r,-.35*r)],'Dispatch badge',.96)
        if not i:fit_after(len(current)-1,lambda a,b,c:(a,b,c+z))
    mark(i,(25.61,0,z),5.42)
    for j in range(9 if i else 0):
        a=j*tau/9
        hub('gold' if j%3 else 'lamp',(25.26,6.39*cos(a),z+6.39*sin(a)),.41,.68,6)
def rill_tail():
    # Two controlled sections form a backward S. The second follows a
    # socket on the first, despite both in-game panel tracks being body local.
    for j,path in enumerate([
        [(0,0,0,4.6),(-13,4,-6,4.26),(-19,16,-7,4.7),(-18,29,1,5),(-14,38,16,6.21)],
        [(0,0,0,6.32),(-1,5,10,7.7),(-5,7,19,8.1),(-9,4,29,6.4),(-12,-4,37,4.2),(-15,-14,43,.75)]]):
        part(key(0,8+j))
        if not j:hub('ink',(1,0,0),6.4,6,10,X)
        def ring(k,r=1):
            p=path[k]
            direction=unit(sub(path[min(k+1,len(path)-1)][:3],path[max(k-1,0)][:3]))
            y=unit(cross(X,direction));x=cross(direction,y)
            return [add(p[:3],add(mul(x,r*3.25*cos(tau*u/8)),mul(y,r*p[3]*sin(tau*u/8))))for u in range(8)]
        for k in range(len(path)-1):
            a,b=ring(k),ring(k+1)
            def mix(t,r=1):
                return [add(mul(p,1-t),mul(q,t)) for p,q in zip(ring(k,r),ring(k+1,r))]
            base='light' if j and k>=3 else ('main' if k%2==0 else 'edge')
            loft('Ribbon',base,[a,mix(.27,1.08),mix(.89,1.04),b])
            loft('Break', 'silk' if not j or k<3 else 'metal',[mix(.02,1.03),mix(.09,1.13),mix(.18,1.1)])
            loft('Light piping','lamp' if (j+k)%3==0 else 'warm',[mix(.2,1.11),mix(.245,1.11)])
            beam('glaze',mix(.23,1.05)[0],mix(.88,1.05)[0],.44,.63,n=6,label='Cable')
        hub('metal',path[0][:3],4.35,7.28,12,X)
        hub('ink',add(path[0][:3],(4,0,0)),3.21,1,10)
        jewel('lamp',add(path[0][:3],(4.46,0,0)),2.66,2.66,1.7)
def bells(s):
    part(key(1,8 if s<0 else 9))
    hub('dark',(4,0,0),6.88,16,14)
    hub('metal',(-3,0,0),5.72,4,14)
    hub('lamp',(-5.19,0,0),3.47,1,14)
    # Curved mounting bar with three progressively shorter suspended whistles.
    for m,x,r in [('ink',0,3.74),('metal',3.88,1.51),('warm',5.11,.61)]:
        pipe(m,[(x,0,-1),(x,4*s,10),(x,9*s,19),(x,17*s,24),(x,29*s,26)],r,9,'Yoke')
    for k in range(3):
        z=22+1.76*k
        x=-1.52*k
        y=(13+8*k)*s
        beam('metal',(0,y,z),(x,y,z+8.5-k*4),1.34,n=8)
        beam('warm',(x,y,z+8-k*4),(x,y,z+12-k*4),1.94,n=8)
        hub('gold',(1.12,y,z),3.86,8.31,10)
        hub('silk',(5.34,y,z),2.86,1.6,10)
        jewel('lamp',(6.23,y,z),1.25,2.4,1.43)
        lo=z-21+3*k
        column('glaze',[(lo,3.54,0,y,1),(lo+3,3.4,0,y,1),(lo+6,2.31,0,y,1),(z,1.8,0,y,1)],12,tag='Chime')
        for a,h,r,m in [(lo-.17,1.65,3.55,'warm'),(lo+1.58,1.54,3.72,'metal'),(lo+4,1.17,3.53,'metal'),(lo+5,.81,3.11,'lamp')]:
            hub(m,(0,y,a),r,h,12,Z,'Timbre')
        hub('metal',(0,y,lo-2.39),1.22,4.21,10,Z)
        jewel('warm',(0,y,lo-4),1.83,2.5,3.41)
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

def arms(i,s):
    j=2 if s<0 else 5
    part(key(i,j))
    beam('ink',(0,0,0),(0,0,-24),8.54+i,6.55,n=14,label='Bicep')
    hub('shell',(0,0,-23),6.6,12.96,14,Y)
    for x,m,d,r in [(6.42,'steel',2.33,4.8),(7.74,'dark',1.77,4.11),(8.7,'warm',1.38,2.83)]:
        hub(m,(0,s*x,-23),r,d,10,Y)
    ribs((0,0,-18.6),Z,8.11+i,['silk','edge','metal','dark'],14)
    if not i:
        sculpt('main',[(-12,0,1*s,8,9,.73),(-6,1,1*s,11,11,.77),(1,0,1*s,11.73,10.96,.71),(6,-2,0,9,9,.7),(8,-2,0,6,6,.71)],16,'Waxed pauldron')
        side('glaze',-1,10.1*s,-3.5,14.82,5,13.34,3.7)
        for jx in range(2):
            band('light'if not jx else 'edge',s*12.44,1.12,[(-7+6*jx,-8),(-2+6*jx,1.26),(.53+6*jx,1.26),(-3.67+6*jx,-8)],'Sprint bands')
        band('edge',s*7.94,5.81,[(-20,11.85),(-12,-4),(1,-8),(0,3)],'Slip vane',.91)
        beam('metal',(-17.75,s*10.54,9.25),(-7.13,s*10.86,.2),.48,.86,n=6)
        for k in range(3):
            face('light' if k==1 else 'metal',11.47,1*s,1.06-2.62*k,2.03,9.33-k,1.34,.31,'Retro tape')
    else:
        sculpt('glaze',[(-11,0,0,10,12,.8),(-8,0,0,13,13,.75),(-3,-1,0,12,12.1,.81),(6,-1,0,10.82,10,.8),(10,0,0,6.5,6.5,.91)],18,'Cast bell')
        for z,r,m in [(-8.55,13.24,'metal'),(-7.61,13.01,'warm'),(3.24,11.97,'metal'),(5.2,11.23,'warm')]:
            rim(m,(-.72,0,z),r,1.98,1.44,20,2)
        for k in range(10):
            a=k*tau/10
            beam('gold',(-.79+12.74*cos(a),12.74*sin(a),-7.2),(-.9+11.24*cos(a),11.24*sin(a),4.5),.65,.51,n=5,label='Casting rib')
        hub('dark',(11,0,-1.2),6.83,4,12)
        hub('metal',(13,0,-1.2),6.1,2,12)
        hub('silk',(14,0,-1.2),5.2,1.4,12)
        mark(1,(14.8,0,-1.2),4.36)
    if not i:
        for k in range(3):beam('metal',(7.62-2.91*k,s*5.4,4.26+k*1.11),(7.02-2.91*k,s*7.42,2.69+.99*k),.67,n=6)
        if s>0:
            arc('ink',(8.,6.7,-3.44),4.48,2.62,3.2,18,5,349)
            hub('metal',(9.35,6.7,-3.44),2.82,1.46,11)
            mark(0,(10.3,6.7,-3.44),2.43)
    else:
        for k in range(3):
            xx=-7+7*k
            hub('shell',(xx,11.33*s,-2.31),2.76,3.1,9,Y,'Regulator')
            hub('warm',(xx,13.1*s,-2.31),2.04,1.3,9,Y,'Crown')
            hub('lamp',(xx,14.1*s,-2.31),1.35,.84,8,Y,'Eye')
    part(key(i,j+1))
    span=23+i*2.6
    sculpt('silk',[(-span-1,0,0,5,5,.72),(-span+3,.61,0,6.17,5.92,.73),(-11,0,0,8,7,.75),(-5,0,0,7,6.5,.65),(.6,0,0,5.8,5.39,.69)],14,'Elbow')
    sculpt('main',[(-span+1,0,0,6.74,6.5,.8),(-18.31,0,0,7.62,7.14,.77),(-9,-.85,0,9.47,8.22,.76),(-4,-.48,0,8.3,7.51,.72)],16,'Instrument cuff')
    for z,r,m in [(-span+.7,7.41,'metal'),(-span+2.6,7.72,'ink'),(-span+3.56,7.43,'warm'),(-5.2,8.55,'edge')]:
        rim(m,(0,0,z),r,2.85,1.58,18,2,label='Wrist race')
    side('dark',.23,s*7.35,-12,11,3.66,11.76,2)
    if i:
        for k in range(3):
            x=(k-1)*3.46
            beam('warm',(x,s*9.08,-18+k),(x,s*9.08,-6-k*.42),1.3,1.5,n=9,label='Pitch pipe')
            hub('lamp',(x,s*10.14,-14+k*2),1.25,1,8,Y)
        for k in range(2):
            cable('metal',s,[(6,2,-21),(8.35,3,-16),(8.91,3+k*1.75,-9),(7,2,-5)],.68,7,'Tube')
    else:
        side('light',0,s*9.17,-12,9.56,1.49,8.17,1.75)
        for k in range(3):side('glaze' if k!=1 else 'main',-1+k,s*9.95,-9.42-2.5*k,5.69,1.,1.52,.64)
        cable('light',s,[(-5,3,-22),(-8,5,-17),(-9,5,-5),(-6,3,-1)],1.11,8,'Feed')
    glove(i,s,j+2)
def paws(i):
    part(key(i,11))
    sculpt('silk',[(-14,0,0,11,15,.66),(-8,0,0,14,19,.8),(-3,0,0,15,18,.8),(4,0,0,14,17,.72)],16,'Hip yoke')
    sculpt('glaze'if not i else 'metal',[(-7,0,0,15,18,.71),(-4,0,0,16,21,.67),(1,0,0,16,20,.68)],16,'Webbing')
    face('ink',16,0,-3.3,4,14.31,8.89,2)
    face('warm',18.13,0,-3.3,1.2,12.4,6,1.2)
    mark(i,(18.98,0,-3.3),3.51)
    for s in sides:
        for z in [-1,-5.46]:hub('metal',(12,s*15,z),1.11,3,8,X)
    for s in sides:
        j=12 if s<0 else 15
        part(key(i,j))
        sculpt('dark',[(-40,0,0,7.18,6.92,.81),(-32,1,0,8.65,7.48,.71),(-13,0,0,10.86,9.45,.7),(-3,-1,0,10,9,.66),(3,0,0,7.47,7.26,.7)],16,'Motion liner')
        sculpt('main' if not i else 'silk',[(-29,0,0,10,9,.7),(-12,-1,-s,11.6,11,.7),(-9,0,0,10,10,.7)],14,'Thigh')
        if i:
            band('glaze',s*10.5,6.7,[(-16,-34),(-11,-8),(10,-3),(11,-27),(-1,-37)],'Frock')
            band('metal',s*13.55,1.6,[(-15,-33),(10,-24),(10,-27),(-1,-37)],'Hem')
            for k in range(3):
                side('warm',k*4-6,s*14,-16+k,1.32,.91,13,0)
        else:
            side('shell',-1,s*10,-18,17,6,15.37,2.12,'Courier bag')
            side('light',1,s*13,-16,12.51,1.8,8.73,2.1,'Label')
            for k in range(6):
                side('glaze',-3.2+k*1.68,s*14.1,-16,.54+.29*(k%3),.86,5.31,0)
            for k in range(2):rim('metal' if k else 'light',(0,0,-29-3.44*k),10.08-k,2.31,1.41,16,2)
        hub('shell',(0,0,-39),7.7,13,14,Y,'Knee')
        part(key(i,j+1))
        sculpt('shell',[(-36,0,0,5.81,5.2,.76),(-29,0,0,6,6,.91),(-18,-1,0,8.63,7.8,.77),(-8,0,0,8.25,7,.66),(0,0,0,6.29,6.55,.75)],16,'Shin')
        sculpt('main',[(-31,3,0,4.89,6,.7),(-14,3,0,8,8,.73),(-5,3,0,6.23,7,.74)],12,'Greave')
        hub('metal',(0,s*7,0),5.37,3.69,10,Y)
        hub('ink',(0,s*9.25,0),4.31,1.5,10,Y)
        hub('lamp',(0,s*10,0),2.36,.89,10,Y)
        face('glaze',8,0,0,6.7,13,14.63,3.2,'Cap')
        face('warm' if i else 'light',11.06,0,.06,2,11.2,10.7,2.65)
        for k in sides:beam('warm' if i else 'steel',(-4,k*6.15,-8),(-1,k*5.37,-31),1.28,1,n=8)
        for k in range(3):
            face('warm' if i else 'light',11.07-k*.42,0,-14-4.2*k,1.8,10.74-2*k,1.77,.7)
        if not i:band('edge',s*5,2.41,[(-13,-1),(-4,-7),(-3,-23),(-8,-15)],'Wind brake')
        ribs((0,0,-34),Z,7.79,['ink','metal','glaze'],14)
        part(key(i,j+2))
        spine('ink',[(-10,6,-10,-4,1,1),(-6,8,-10,-3,1,1),(12,8.54,-10,-2,1,1),(19,6,-9,-4,1,1)],'Sole')
        spine('main' if not i else 'silk',[(-8,6,-7,2,1,2),(1,8,-7,5,1,2),(12,7,-7,1,1,2),(17,5,-7,-2,1,1)],'Toe')
        for k in range(5):side('steel',-6+5*k,0,-9.51,2.69,13,1.3,.49)
        for k in range(3):crown('metal' if i else 'light',5+k*2.87,0,4-1.19*k,1.8,15-k*1.24,2.42,.57)
        if i:
            for x in [-4,4,11]:side('metal',x,s*7.51,-5,4.92,2.61,6.31,1.41,'Spat')
        else:
            for k in range(3):side('metal',-3+4*k,s*7.63,-3+k*.46,2.69,1.74,4.87,1.09,'Spring')
        hub('shell',(0,0,0),7.4,14,12,Y)
        jewel('lamp',(17.3,0,-4.4),4.24,1.48,1.69,6)
        if i:face('metal',15.49,0,-3.7,3.12,12,4.81,1.21)
        else:side('warm',-8.33,0,-4.5,6,13,4.7,1.39)
def tokens(i):
    part(key(i,10))
    if i:
        column('glaze',[(-5,6),(-3,5),(-1,3.5),(3,3.1),(4.47,2.81),(5.61,1.2)],18,tag='Chime')
        for z,r,h,m in [(-5.31,6.5,1.38,'metal'),(-4.21,6.02,.67,'warm'),(-2.36,4.66,.61,'lamp'),(3,3.21,.79,'warm'),(5.04,2.41,.71,'gold')]:
            hub(m,(0,0,z),r,h,20,Z,'Bell')
        hub('metal',(0,0,-4.96),1.21,5.59,9,Z,'Clapper')
        jewel('lamp',(0,0,-8),2,2,3.63,8)
        rim('warm',(0,0,6.93),2.18,.76,.82,16)
        for s in sides:
            beam('warm',(0,7.36*s,-4),(0,7.36*s,7.17),.89,1.5,n=8,label='Fork')
            hub('lamp',(0,7.36*s,7.17),1.18,1,10,Z)
            beam('metal',(0,6*s,-4),(0,7.44*s,-3.85),.84,n=7)
        mark(i,(3.49,0,.79),2.12)
    else:
        hub('ink',(0,0,0),5.78,5.4,12)
        for s in sides:
            hub('main',(3*s,0,0),6.33,1.45,12)
            rim('warm',(3.81*s,0,0),5.91,.59,.75,16)
            mark(0,(3.93*s,0,0),4.92)
        for j in range(4):
            a=j*pi/2
            radial('edge',0,6.12,a,0,3.62,1.62,6.79)
            radial('lamp',0,6.92,a,0,2.37,.41,4.9)
        arc('metal',(0,0,0),8.22,.79,1.09,24,0,289)
        arc('lamp',(0,0,0),8.32,.66,1.44,7,237,288)
    part(roster[i].lower())
    box('dark',-6.68,-3.67,3.15,1.61,5.61,3.19,'Key')
    face('metal',-7.43,-4.56,3.15,.42,5.17,4.9,1.14,'Buckle')
    face('ink',-7.73,-4.56,3.15,.38,4.74,4.36,1.01,'Plate')
    mark(i,(-8.12,-4.56,3.15),1.91)
def build():
    models.clear()
    rill();orris();rill_tail()
    for i in (0,1):
        torso(i);paws(i);tokens(i)
        for s in sides:
            arms(i,s)
            if i:bells(s)
if __name__=='__main__':
    build();write()
