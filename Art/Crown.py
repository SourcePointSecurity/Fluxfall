"""Crown / casting equipment. +X forward +Y right +Z up in cm."""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
POR=OUT.parent/'Portraits'
scene=('Undertide','Moon Gate')
def themeof(n):return int(n.endswith('6') or 'moon' in n)
def colors(i):
    tags=['ink','dark','body','metal','bright','ivory','signal','mint','sky']
    rows=['082137','123653','197678','da9162','f9d784','ffd4bc','ff355c','55f6ee','55f6ee'] if not i else ['171133','222453','6645ab','8c9bc4','f2ca74','dde5ff','ff355c','bfaaff','bfaaff']
    return dict(zip(tags,[v.replace('ffd4bc','fed4bc') for v in rows]))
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
            for c in range(4):
                x=24.7-c*.45
                z=-19-c*3.8
                beam('gold',(x,6.5*s,z),(x-5,22.14*s,z+4),1.04,n=6)
            wrap('main',27.66,2.69,s,[(0,-20),(11,-8),(24,-11),(11,-19)],'Fletching')
            for j in range(3):
                wrap('light' if j==0 else 'steel',24.43,4.15,s,[(9,-33+j*3),(22,-26+j*3),(19,-30+j*3),(9,-35+j*3)],'Contour')
            cable('silk',s,[(-18,9,-3),(-8,15,1),(8,16,-1),(19,12,-8),(24,4,-13)],2.71)
        else:
            for k in range(4):
                wrap('light',27.3,1.46,s,[(4+k*4,-17),(6+k*4,-17),(8+k*4,-12),(6+k*4,-12)],'Measure')
            wrap('silk',24.57,4.63,s,[(7,-36),(12,-18),(21,-14),(23,-29),(18,-37)],'Harness')
            for j in range(3):
                fitting('metal',22.44,16,-33+5.21*j,10.91,3.86,3.25,s,r=.74)
                fitting('lamp' if j==1 else 'ink',24.11,16,-33+5.21*j,7.14,1.47,.73,s,r=.36)
            cable('steel',s,[(9,14,-44),(16,15,-37),(23,16,-32)],1.59)
        for j in range(3):fastener((19.89,20.6,-15.71-j*3.54),s,1.12)
        beam('steel',(-15,s*8,-10),(-18,s*15,-5),4,4.81,10)
    for s in sides:
        for a in range(5):
            u=10.7+2.75*a
            z=-8.56-.51*a
            beam('metal',(22.72-.21*u,u*s,z-3.01),(25.56-.21*u,(u-1)*s,z),1.28,n=7)
            hub('light' if a%2 else 'ink',(26.9-.21*u,u*s,z-2.5),.77,2.44,7)
        for k in range(3):
            cable('metal' if k!=1 else 'light',s,[(9.7+k*1.1,9.61,-7.6),(15.1,10.6+k*1.5,-4.6),(21.7,12.9+k*1.34,-8.16)],1,6)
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
        if not i:
            # Flared articulated waist tassets. Each tier travels with its own thigh.
            for k in range(4):
                y=s*(10.3+k*1.11)
                z=-6-4.9*k
                band('silk' if k==1 else 'main',y,5.81,[(-10,z),(-8,z+4),(9,z+3),(13,z-3),(8,z-5),(-11,z-4)],'Tasset',.89)
                beam('gold',(-10.1,y+s*2.27,z-3.3),(10.36,y+s*2.27,z-3.92),.8,n=6)
                for a in [-5,5]:
                    hub('light',(a,y+2.52*s,z),1.06,1.98,7,Y)
        else:
            side('silk',0,s*9,-16,19,6,24,3)
            for j0 in range(3):
                box('metal',j0*5.4-5,s*12,-16,4.62,2.3,20)
                box('light',j0*5.4-5,s*13,-14,2.27,1.2,11)
                hub('lamp',(j0*5.4-5,s*13,-22),1.3,1.6,6,Y)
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
        if i:
            for k in range(4):
                side('main' if k%2 else 'metal',1,s*4,-24+k*5,15,11-k*.83,4,1.32)
        else:
            for k in range(4):
                beam('main',(-5,s*5.1,-23+4*k),(7,s*6.7,-15+4*k),1.3,n=6)
            hub('metal',(0,7*s,-6),4.44,2.91,10,Y)
            hub('lamp',(0,8.4*s,-6),2.62,1.98,10,Y)
        ribs((0,0,-32),Z,7.77,['steel','dark','edge'],10)
        part(key(i,j+2))
        side('dark',3.26,0,-5.21,23.67,14.06,11.66,3.34)
        side('ink',4.88,0,-10.06,28,15.52,3.88,1.53)
        side('main',12,0,-5.19,14.56,15.07,8.23,2.74)
        side('steel',17.21,0,-6.58,4.31,15.32,5.61,1.5)
        for k in range(3):box('metal',6.32+3.66*k,0,-2+k*.12,1.71,14,2.64)
        hub('edge',(0,6.21*s,-2.11),4.89,3.13,10,Y)
        hub('lamp',(0,7.67*s,-2.11),2.82,1.36,8,Y)



P=(-9.4,1.77,5.45)
U=unit((1,-.03,-.09))
V=unit(cross((0,.30,.954),U))
W=unit(cross(U,V))
def wrist(v):
    d,y,z=v
    return add(P,add(mul(W,1.94+.84*d),add(mul(U,.833*z),mul(V,-.93*y))))

def polar2(y,z,r,a):return y+r*cos(a),z+r*sin(a)
def nautilus(x,glow):
    # Chambered relief, each wall widens continuously at the shell mouth.
    def point(t):
        a=-.68-t*1.57*tau
        r=.245*7.55**t
        return (x+.14*t,*polar2(-.06,.39,r,a))
    path=[point(j/36)for j in range(37)]
    pipe('metal',path,[.095+.149*(j/36)**2 for j in range(37)],7)
    pipe(glow,[add(p,(.106+.123*k/36,0,0))for k,p in enumerate(path)],.067,5)
    for k in range(13,36,2):
        a=path[k];b=path[max(0,k-21)]
        beam('ivory',a,b,.061,.03,5)
    for k in range(9):
        t=-.86+k*.291
        u=t+.21
        def v(r,a):return polar2(0,0,r,a)
        plate('body' if k%2 else 'metal',x-.037,.185,[v(1.32,t),v(1.91,t),v(1.92,u),v(1.28,u)],'Tab',.93)
        hub('bright',(x+.084,*v(1.81,t+.11)),.071,.091,6)
    for s in sides:
        for k in range(3):
            beam('ivory',(x+.02,1.43*s,-1.51+.14*k),(x+.02,s*(2.6-k*.12),-1.27+k*.32),.2,.033,6)
    jewel('ivory',(x+.17,-.06,.39),.33,.33,.4,10)
    jewel(glow,(x+.31,-.06,.39),.21,.21,.24,9)
    for s in sides:
        plate('ivory',x,.25,[(s*.26,-2.71),(s*1.91,-1.24),(s*1.16,-.96),(s*.15,-1.6)],'Lip',.84)
        beam('bright',(x+.11,s*.22,-2.49),(x+.11,s*1.63,-1.26),.089,.117,5)
    jewel(glow,(x+.08,0,-1.99),.36,.98,.58,5)
def silver(x,glow):
    for s in sides:
        a=0 if s==1 else pi
        def pt(r,t):return polar2(0,0,r,t+a)
        for k in range(8):
            p=.22+.32*k;q=p+.31
            plate('ivory',x,.31,[pt(1.32,p),pt(1.95+.34*sin(p),p-.13),pt(1.96+.34*sin(q),q-.13),pt(1.32,q)],'Tile',.97)
        for k in range(4):
            p=1.76+k*.211
            plate('metal',x,.365,[pt(2.11,p),pt(2.83-k*.135,p),pt(2.1,p+.23)],'Pinion')
        pipe(glow,[(x+.14,*pt(1.54,t*.149+.21))for t in range(19)],.088,6)
        jewel('bright',(x+.17, *pt(1.76,.29)),.39,.39,.38,6)
    jewel('metal',(x+.01,0,0),1.04,1.29,.58,10)
    jewel(glow,(x+.32,0,0),.83,1.01,.89,9)
    shine('dark',x+.75,0,.02,.69,4,.23,.24)
def talisman(i):
    part('focus'+str(i+5))
    hub('ink',(.08,0,0),1.72,.77,12)
    hub('body',(.17,0,0),2.16,.44,16)
    arc('bright',(.36,0,0),2.23,.21,.29,24)
    hub('dark',(.45,0,0),2.01,.19,18)
    if i:silver(.61,'sky')
    else:nautilus(.59,'mint')
def focus(i):
    talisman(i)
    fit_after(0,lambda x,y,z:wrist((x,y,z)))


def wave():
    part('wavecrest')
    # The wave front folds over a darker reservoir. Ends fall toward the floor.
    for k in range(3):
        sections=[]
        for j in range(-7,8):
            u=j/7
            x=-31+k*6+8*abs(u)
            h=(69-9*k)*(1-.71*u*u)+3*sin(11*u)+k*2.3
            sections.append([(x,87*u,0.6+k*.13),(x+12,87*u,.8+k*.17),
                             (x+20,87*u,h*.62),(x+44,87*u,h*.88),
                             (x+24,87*u,h),(x+3,87*u,h*.68)])
        if k==0:loft('body','body',sections)
        elif k==1:pipe('signal',[add(v[3],(-5,0,3))for v in sections],2.7,5)
        else:pipe('bright',[add(v[3],(-27,0,4))for v in sections],1.74,5)
    for j in range(-4,5):
        y=j*19
        h=69-2.6*j*j
        for s in (0,1):
            shape=[(-12,.29*h),(-12,h*.55),(-7,h*.95),(13,h*.99),(34,h*.78)]
            pipe('ivory' if not s else 'body',[(x+s*4,y+s*7,z-2*s) for x,z in shape],4.21 if not s else 3.88,5)
        jet=[(-7,y,h*.95),(13,y,h),(32,y,h*.79),(33,y,h*.61),(23,y,h*.54)]
        pipe('signal',jet,3.6,5)
        jewel('metal',(23,y,h*.54),4.5,5,6)
        if j%2==0:
            beam('bright',(-20,y,6),(21,y,h*.41),4,1.3,5)
            beam('body',(-17,y,7),(5,y,h*.21),6,3,5)
def spire():
    part('tide_spire')
    for z,r in [(8,57),(33,42),(73,30)]:
        hub('metal',(0,0,z),r,9,9,Z)
    column('dark',[(0,52),(28,46),(76,24),(129,18),(191,7)],9)
    for k in range(5):
        sector(k*tau/5)
        # Spiral flutes climb a segmented capillary. Ribs roll around one another.
        path=[(41,-32,12),(46,-14,43),(29,14,91),(6,26,142),(-11,20,183),(-5,3,218)]
        pipe('body',path,[6,13,12,8,6,1.4],7)
        pipe('signal',[add(q,p)for q,p in zip(path,[(3,-2,0),(10,-3,0),(8,5,0),(0,6,0),(-4,3,0),(0,0,0)])],[3.1,3.2,3.6,3.42,2,1.1],5)
        band('ivory',0,7,[(25,63),(31,112),(51,153),(47,81)],'Wing',.83)
        jewel('bright',(40,0,85),7,15,12)
    sector()
    fit_after(0,lambda x,y,z:(x*.95,y*.95,z))
def pearl():
    part('moon_pearl')
    column('signal',[(-11.9,.95),(-7,8.9),(-1,10.21),(6,8.81),(11.9,.99)],9)
    for k in range(4):
        sector(k*pi/2)
        pipe('metal',[(2,0,-10),(8,-2,-6),(11,0,.56),(6,2,9),(.9,0,11)],1.12,5)
    sector()
    arc('bright',(0,0,.25),11.81,2.1,1.41,18,axis=2)
    fit_after(0,lambda x,y,z:(x*.974,y*.974,z*.976))
def blade():
    part('moon_blade')
    # Center aperture lets the pearl counter-rotate.
    arc('ink',(0,0,0),16,2.86,4,22,axis=2)
    arc('signal',(0,0,0),13.85,1.53,4.41,18,axis=2)
    for s in sides:
        sector(pi if s<0 else 0)
        for k,m in enumerate(('body','metal','ivory')):
            path=[]
            for j in range(10):
                t=j/9;a=t*2.73-.15+.012*k
                radius=16+10*t+1.96*k
                w=(2.6-.54*k)*(.55+sin(pi*t))*(1-.72*t)
                path.append([polar(radius+w,a,0),polar(radius,a,w),polar(radius-w,a,0),polar(radius,a,-w)])
            loft('Feather',m,path)
        pipe('signal',[polar(20+10*t/8,t/8*2.73-.15,1)for t in range(9)],.93,5)
        for k in range(3):
            a=.24+k*.39
            beam('bright',polar(15,a+.2,0),polar(19+2*k,a,0),2.17,1.42,6)
        hub('metal',(17,0,0),5.9,5.9,9,Z)
        hub('signal',(17,0,0),3.37,7.55,8,Z)
    sector()
def gameplay():wave();spire();pearl();blade()
def build():
    models.clear()
    for i in range(2):focus(i)
    gameplay();palms()


def palms():
    # Glyphs face -X toward the camera. Filament coil and rolling double wave.
    part('crown_tide_heart')
    nautilus(.01,'signal')
    hub('dark',(-.04,0,0),1.79,.19,12)
    fit_after(0,lambda x,y,z:(-2.14*x,-1.21*y,1.24*z))
    part('crown_tide_orbit')
    arc('body',(0,0,0),4.76,.24,.43,30)
    for j in range(3):
        a=j*tau/3
        def pos(r,t,x):return (x,*polar2(0,0,r,t+a))
        pipe('ivory',[pos(4.18+1.77*.0625*k,.121*k,-.3+.23*sin(k*.3))for k in range(17)],[.09+k*.021 for k in range(17)],5)
        pipe('signal',[pos(4.52+.122*k,.12*k,-.51+.2*sin(k*.3))for k in range(17)],.15,5)
        jewel('metal',pos(4.78,.31,-.44),.5,.7,.63)
        jewel('signal',pos(4.78,.31,-.75),.26,.41,.51)
        beam('body',pos(5.94,1.92,-.1),pos(4.41,2.12,.2),.44,.21,6)
    part('crown_moon_heart')
    jewel('signal',(0,0,0),1.65,2.21,3.11,10)
    for k in range(3):
        a=tau*k/3
        arc('bright',(-.04,0,0),2.66,.44,.66,10,120*k+1,120*k+113)
        jewel('ivory',(-.38,*polar2(0,0,2.63,a)),.39,.49,.79,7)
        beam('body',(0,0,0),(0,*polar2(0,0,2.72,a)),.21,.23,6)
    shine('dark',-1.53,0,0,1.27,4,.2,.29)
    part('crown_moon_orbit')
    arc('metal',(.03,0,0),4.21,.33,.43,26)
    for j in range(2):
        def q(r,t):return polar2(0,0,r,t+j*pi)
        for k in range(10):
            t=k*.261
            plate('ivory' if k%2 else 'body',0,.8,[q(3.99,t),q(4.35+t,t+.11),q(4.55+t,t+.349),q(3.99,t+.231)],'Lune',.96)
        pipe('signal',[(-.4,*q(4.24+k*.131,k*.123+.17))for k in range(20)],.16,5)
        jewel('bright',(-.21,*q(4.3,1.45)),.64,.55,.99)
        jewel('signal',(-.61,*q(4.3,1.45)),.37,.43,.64)
    fit_after(0,lambda x,y,z:(x,y*.94,z*.94))
if __name__=='__main__':build();write()

