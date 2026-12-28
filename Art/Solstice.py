"""Solstice / kinetic operator rigs. +X forward +Y right +Z up in cm."""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
POR=OUT.parent/'Portraits'
roster=('Kora','Vale')
joints=('body','head','upper_l','lower_l','hand_l','upper_r','lower_r','hand_r','panel_l','panel_r','device','waist','thigh_l','shin_l','boot_l','thigh_r','shin_r','boot_r')
def key(i,j):
    n=roster[i].lower()
    return 'deck_'+n if j==0 else n+'_'+joints[j]
def themeof(name):return int('vale' in name or 'waystone' in name)
shared=dict(ink='08111d',dark='172238',shell='304052',steel='667583',silver='bfcfd8',gold='f3b453',
            glass='0a2234',porcelain='f0ede6',pulse='ff355c')
def colors(i):
    return dict(shared,main='c32c44',edge='f05c36',lamp='fed05b',metal='da8b36',warm='feae49',silk='301d3d',light='fdeaca') if i==0 else dict(shared,main='207f74',edge='47b89f',lamp='62ffe0',metal='d2985d',warm='f7bd57',silk='253583',light='faead2')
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



def rune(i,p,r):
    x,y,z=p
    if i:
        for k in range(-1,2):
            u=y+k*.61*r
            jewel('lamp' if k==0 else 'warm',(x,u,z),.27*r,(1-.32*abs(k))*r,.34*r,4,'Linked stones')
    else:
        arc('lamp',(x,y,z+.28*r),r,r*.28,.28*r,13,195,345)
        jewel('gold',(x,y,z+.34*r),.34*r,.56*r,.28*r,6)
def shard():
    # Forged bow, compound bevel and forked sleeve.
    for s in sides:
        pts=[(-7,24),(-2,5),(2,-1),(7,0),(3,13)]
        plate('metal',0,4.5,[(y,s*z)for y,z in pts],'Vanadium',.91)
        plate('pulse',0,2.7,[(y,s*z)for y,z in [(6,0),(7.85,0),(4,13.5),(-7.5,24.7),(-1,14)]],'Sunsteel',.97)
        for t in sides:
            plate('main',2.15*t,1.2,[(y,s*z)for y,z in [(-5,19),(.8,5),(4.5,3),(2,12)]],'Enamel')
            for k in range(2):beam('light',(t*2.68,-.9-k, s*(9+3*k)),(t*2.68,2.5-k,s*(7+3*k)),.45,n=5)
        beam('gold',(0,0,6*s),(0,-6.8,23*s),1.48,.26,6)
    hub('ink',(0,2,0),5.3,6,10)
    arc('metal',(0,2,0),5.55,1.13,7.11,12)
    jewel('pulse',(0,2,0),3.55,4.75,9.91,6)
def knot():
    arc('metal',(0,0,0),7.91,1.66,1.5,16)
    arc('main',(0,0,0),7.65,1.96,2.88,14,axis=1)
    arc('light',(0,0,0),7.22,1.52,3.97,14,axis=2)
    jewel('pulse',(0,0,0),6.66,6.66,11.83,8)
def monolith():
    column('silk',[(0,32),(6,35),(11,35),(14,27),(42,23),(64,16),(77,15)],8,tag='Foundation')
    for z,r in ((8,35.62),(42,24),(70,19)):
        hub('metal',(0,0,z),r,4,8,Z)
    for j in range(4):
        sector(j*pi*.5)
        plate('main',23,13,[(-11,12),(-8,49),(0,60),(8,49),(11,12)],'Shield',.92)
        jewel('light',(30,0,31),6,17,4)
        jewel('pulse',(32,0,31),3,12,3)
        for s in sides:beam('metal',(27,11*s,12),(19,9*s,51),2.7,1.61,6)
        face('ink',22,0,63,13,17,14,3)
        box('pulse',28,0,64,2,11,3)
    sector()
    hub('pulse',(0,0,75),13,6,8,Z)
def blossom():
    column('metal',[(0,11),(5,17),(11,20),(16,18)],8)
    jewel('pulse',(0,0,28),13,23.6,26,6)
    for j in range(4):
        sector(j*pi/2)
        plate('main',18,11,[(-11,6),(-8,22),(0,42),(8,22),(11,6)],'Bloom',.87)
        jewel('silk',(23,0,22),8,14,5)
        jewel('light',(25,0,22),5,11,3)
        jewel('pulse',(26,0,22),3,8,2)
        for s in sides:beam('metal',(19,10*s,8),(18,1*s,39),2.6,.56,6)
    sector()
def fin():
    band('metal',0,11,[(0,0),(14,0),(33,26),(28,54),(6,37)],'Plane',.93)
    for s in sides:
        band('silk',s*5.6,2.1,[(4,5),(13,5),(29,26),(26,49),(8,35)],'Slate')
        band('light',s*6.57,1.6,[(7,14),(23,24),(25,46),(11,32)],'Slate')
        for k in range(3):
            beam('pulse',(8+4*k,s*7.17,16+3*k),(14+4*k,s*7.17,27+3*k),.77,n=5)
    hub('main',(8,0,8),7.5,14,10,Y)
    hub('pulse',(8,0,8),4.2,15.7,10,Y)
def props():
    for n,f in [('sunsteel_shard',shard),('sunsteel_knot',knot),('waystone_base',monolith),('waystone_bloom',blossom),('waystone_fin',fin)]:
        part(n);f()


def kora():
    part(key(0,1))
    sculpt('ink',[(-1,3,0,9,10,.71),(6,4,0,14,13,.79),(16,2,0,18,16,.71),(25,.2,0,18,16,.87),(33,-1,0,15,12,.91),(36,-2,0,8,8,1)],24,'Hood')
    sculpt('glass',[(10,11,0,8,11,.76),(14,7,0,15,14,.7),(22,4,0,18.4,15.7,.63),(26,5,0,13,15,.82)],22,'Visor')
    # Six bands of overlapping lacquer, brass and polished carbon.
    sculpt('main',[(23,-.6,0,21,18,.69),(26,0,0,21.4,18.9,.68),(31,-2,0,20,17,.71),(35,-4,0,14,13,.91),(37,-5,0,8,7,1)],22,'Casque')
    sculpt('gold',[(22.61,.2,0,21.65,18.63,.67),(24.25,.4,0,22.11,19.28,.65),(25.05,0,0,21.17,18.5,.7)],24,'Peak')
    for k in range(3):
        sculpt('main' if k!=1 else 'silk',[(7+5*k,-7,0,14,18-k,.65),(10+5*k,-7,0,14.4,17.4-k,.75),(14+5*k,-5,0,13,16-k,.77)],16,'Nape')
    for s in sides:
        # Spun discs over a hinged cheekbone.
        hub('silk',(-1,17*s,19),9.51,5.72,18,Y)
        arc('metal',(-1,19*s,19),9.97,2.1,3.7,18,axis=1)
        arc('edge',(-1,20.6*s,19),7.6,1.9,2,17,22,272,1)
        hub('lamp',(-1,20*s,19),3.11,3.5,10,Y)
        wrap('main',21.39,5.74,s,[(2,3),(6,12),(16,16),(16,8),(9,3)],'Jaw',.88,.41)
        wrap('gold',23.31,2.27,s,[(6,8),(15,15),(16,13),(9,6)],'Canine',.78,.41)
        wrap('silk',23.5,3.6,s,[(0,12),(6,10),(9,4),(5,.9),(0,1)],'Breather',.87,.31)
        for k in range(3):wrap('metal',25.17,1.3,s,[(1.2,4.8+k*2.06),(5,4+k*2.1),(4.7,3+k*2.1),(1.2,3.6+k*2.06)],slant=.29)
        wrap('lamp',23.2,2.94,s,[(1,17.2),(13.6,21),(10,17.6),(4,15.9)],'Eye',.95,.22)
        wrap('edge',22.89,3.24,s,[(1,18.6),(1,23),(15,24),(14,22)],'Brow',.86,.2)
        wrap('gold',21.2,2.8,s,[(.1,23),(2.7,30),(14.6,35.2),(11.5,29)],'Fascia',.95,.54)
        cable('metal',s,[(-12,8,31),(-3,13,33),(9,12,31),(21,4,25)],1.01)
        # Paired inward tapering horns sharpen to an upturned tip.
        cable('gold',s,[(16,1,26),(16,9,28),(13,16,31),(10,22,36),(7,25,44),(3,25,49)],[4.7,4.1,3.4,2.75,1.27,.24],10,'Sun horn')
        cable('lamp',s,[(19,3,26),(19,9,28),(16,15.8,31),(12.5,22,36),(8,25,44)],[.89,.94,.87,.68,.23],6)
        for a in range(3):fastener((12.1,14.4,8.9+a*2.51),s,.87,'gold',1)
    jewel('metal',(23,0,14),2.22,6.72,5,6)
    hub('silk',(21.1,0,29.5),6.22,7,14)
    arc('gold',(24,0,29.5),6.28,1.58,2.41,16)
    jewel('lamp',(25,0,29.5),3.33,4.83,3.16,6)
    # Folded braid with three bound segments, top knot at back of helmet.
    pipe('silk',[(-11,0,31),(-18,0,38),(-26,0,35),(-33,0,24),(-31,-2,15),(-26,-4,12)],[6,6.5,6.2,4.1,3.2,1],10)
    for k in range(3):
        beam('metal' if k!=1 else 'main',(-12-k*1.61,0,32+k*1.61),(-13-k*1.61,0,33+k*1.61),7.15,n=12)
    for s in sides:
        cable('main',s,[(-18,2,39),(-22,6,38),(-29,4,29),(-33,3,22),(-30,2,16)],1.56)
def vale():
    part(key(1,1))
    sculpt('ink',[(-1,3,0,12,10,.61),(7,5,0,15,13,.58),(14,1,0,18.6,16,.54),(26,.2,0,16,17,.61),(35,-1,0,14,13,.6)],18,'Underseal')
    sculpt('silk',[(21,-1,0,21.45,19.5,.57),(27,0,0,21,19,.63),(34,-1.5,0,19,17,.61),(38,-4,0,13,12,.65)],20,'Survey helmet')
    sculpt('metal',[(23,-.4,0,22,20,.55),(25,-.6,0,22.7,20.4,.55),(26,-2,0,21,19.34,.58)],20,'Eave')
    # Perspective lens runs across one eye with a linear benchmark over the other.
    face('glass',17,0,18.76,8,34,12.7,4.7)
    for j in range(5):
        face('lamp',21.2,1.8+2.73*j,18,1.7,1.36,6.8-j*.7,.61)
    oculus('metal',(20,-7.4,17.95),[(-7.52,8.4),(2,10.2),(4.7,9.18)],20,'Transit')
    hub('ink',(24,-7.4,17.95),8.51,3.1,18)
    arc('gold',(25,-7.4,17.95),8.42,1.09,2.11,18,84,315)
    lens('main',(25,-7.4,17.95),6.65,5.27,16)
    arc('lamp',(27,-7.4,17.95),5.23,1,1.5,16)
    lens('lamp',(27,-7.4,17.95),2.81,4,12)
    for k in range(16):
        a=k*pi/8
        hub('light',(24.7,-7.4+9.06*cos(a),17.95+9.06*sin(a)),.39,.74,5)
    face('main',15.35,0,6.1,13,21,12,4)
    face('ink',21.43,0,6.6,2.8,14,8,2.6)
    for k in range(4):box('metal',22.62,k*3.04-4.56,6.8,1.4,1.3,5.23)
    for s in sides:
        cable('light',s,[(2,15,19),(7,16,12),(12,13,5),(18,8.1,3)],2.56,8)
        hub('shell',(-3,s*15,16),9.51,9,12,Y)
        arc('metal',(-3,s*19.11,16),9.1,2,3,14,axis=1)
        band('main',s*20,3.3,[(-10,13),(-7,23),(1,24),(3,14),(-2,9),(-8,9)],'Transit',.87)
        hub('lamp',(-3,s*21,16),3.76,3,8,Y)
        for k in range(3):
            cable('metal' if k==1 else 'light',s,[(-18,9+k*2,23+k*.11),(-13,10+k*2,34+.23*k),(6,10+k*2,35+.11*k),(16,10+k*2,28+.15*k)],[1.8,2,1.67,1.2],6)
        wrap('main',20,6,s,[(1,25),(6,36),(15,35),(18,26)],'Eaves')
        wrap('light',21.92,3,s,[(4,26),(7,32),(12,32),(15,26)],'Keystone')
    arc('metal',(-9,0,21),24,3,5,28,3,177)
    arc('edge',(-10,0,21),27,2,3.6,26,8,172)
    for k in range(11):
        a=radians(20+14*k)
        hub('lamp' if k%3==2 else 'gold',(-7,24*cos(a),21+24*sin(a)),1.11,4,7)
    jewel('metal',(20.83,0,31),5.81,8.01,6)
    jewel('lamp',(24,0,31),2.35,5.3,2.41)


def pauldron(i,s):
    if i:
        # Bridged lintels over the deltoid. The survey arm carries the longer engraved face.
        for a in range(3):
            h=-11+a*6
            sculpt(('silk','main','light')[a],[(h-3,0,s*2,13+a,11,.49),(h,0,s*2,14+a,12,.48),(h+4,0,s,13+a,11,.51)],12,'Coursing')
            box('metal',13.8+a,s*2,h,.92,18,1.5)
        sculpt('silk',[(3,0,s,16,12,.53),(9,0,0,15,11,.55),(14,-3,-1*s,12,8,.51)],12,'House')
        side('metal',-1,0,9,32,23,3,1)
        for k in range(4):
            y=s*(-6+k*4.53)
            box('main',14,y,9.15,3.73,3.8,12-k%2*4)
            box('lamp' if k==1 else 'light',16,y,8,1.42,1.72,8-k%2*4)
        hub('main',(0,12*s,4),10,5,12,Y)
        arc('gold',(0,14*s,4),9.1,1.67,2.12,14,-35,217,1)
        for k in range(3):
            band('lamp' if k==1 else 'metal',15*s,1.98,[(-7+k*5,0),(-5+k*5,0),(-3+k*5,7),(-5+k*5,7)])
    else:
        sculpt('silk',[(-9,0,0,9,9,.79),(-2,0,0,13,12,.73),(4,0,0,12,10,.76),(10,0,0,6,5,.83)],16,'Gambeson')
        for a in range(4):
            h=-12+4.9*a
            skin=[(h-1,0,s*(5-a),13.1,11.3,.66),(h+3,0,s*(4-a),12.1,10.23,.71),(h+6,0,s*(3-a),10.31,9.71,.63)]
            sculpt('main' if a!=2 else 'silk',skin,16,'Lame')
            sculpt('metal',[(h-1.4,0,s*(5-a),13.41,11.5,.66),(h-.17,0,s*(5-a),13.42,11.66,.66)],16,'Binding')
        for a in range(3):
            y=s*(2+3.24*a)
            pipe('light' if a!=1 else 'gold',[(12.94,y,-12),(13.2,y,-7),(12.79,y,-2),(12.2,y,3),(7,y*.88,8),(0,y*.68,9)],.91)
        hub('main',(0,13*s,-6),6.91,5.2,12,Y)
        arc('gold',(0,16*s,-6),7.23,1.35,1,16,210,470,1)
        hub('lamp',(0,16.1*s,-6),3.42,1.51,7,Y)
        side('metal',0,0,8,18,13,4.2,1.9)
        for k in range(3):hub('edge',(9,(-4+k*4)*s,8),1.52,4,7)
def arm(i,s):
    j=2 if s<0 else 5
    part(key(i,j))
    beam('dark',(0,0,0),(0,0,-24.5),8.82,6.43,12)
    hub('steel',(0,0,-24),6.69,12,12,Y)
    pauldron(i,s)
    hub('shell',(0,6.1*s,-24),5.6,1.96,12,Y)
    hub('edge',(0,7.15*s,-24),3.33,1.35,8,Y)
    ribs((0,0,-19),Z,7.7,['ink','metal','silk'],12)
    part(key(i,j+1))
    sculpt('dark',[(-24,0,0,5.62,5,.79),(-16,0,0,6.49,6,.84),(-7,0,0,8.31,7.15,.76),(0,0,0,6.17,6.71,.88)],14,'Elbow')
    sculpt('main',[(-18.6,0,0,6.26,6.63,.67),(-14,0,0,7.71,7.43,.66),(-5,.91,0,9.66,7.52,.68),(-2,0,0,8.71,6.83,.8)],14,'Vambrace')
    if i:
        for k in range(3):
            side('silk' if k%2 else 'light',.2,s*1.1,-5.1-k*4.9,18.9-k,17-k,4,1.3)
            side('metal',0,s*2,-6.97-k*4.9,18.1-k,16-k,1.47,.7)
        for k in range(4):
            u=k*3.8-5.8
            beam('silk',(u,s*9,-4),(u,s*7.1,-17),1.79,n=6)
            beam('lamp' if k%2 else 'metal',(u,s*10.26,-4),(u,s*8.44,-17),.72,n=6)
        if s<0:hub('metal',(0,0,-23),6.3,6.2,14,Z)
    else:
        arc('gold',(0,8*s,-10),10.9,2.2,3,20,188,385,1)
        arc('lamp',(0,8.6*s,-10),11.4,.61,1.88,20,199,380,1)
        hub('silk',(0,7*s,-10),7,5,12,Y)
        hub('edge',(0,9*s,-10),4.61,2.6,10,Y)
        hub('lamp',(0,10*s,-10),2.56,2.6,10,Y)
        for k in range(4):beam('metal',(6.2,k*2.3-4,-16),(10,k*2.91-4,-3),1,1.22,6)
    ribs((0,0,-21),Z,7.49,['metal','ink','edge'],12)
    for k in range(3):
        hub('gold' if k!=1 else 'main',(0,6.3*s,-20.2+k*1.68),1.31,3.19+k*.32,7,Y)
    part(key(i,j+2))
    sculpt('ink',[(-9,.32,0,4.58,2.91,.66),(-7,.47,0,5.72,3.51,.62),(-2,0,0,4.49,3.49,.75),(.77,0,0,3.83,2.72,.64)],12,'Palm')
    band('edge',s*3.05,2.23,[(-4.33,-7.11),(-3.51,-1.11),(2.99,-1.33),(4,-7.3)],'Dorsal')
    for a in range(4):
        x=3.99-a*2.34
        spread=(1.5-a)*(.84 if i else .41) if s<0 else 0
        root=(x,s*1.22,-7.28)
        joint=(x+.11+spread*.44,s*1.72,-11.17+(.91 if a==3 else 0))
        tip=(x+.14+spread,-s*(-.35 if s<0 else 3.89),(-16.75 if s<0 else -13.19)+abs(a-1)*1.12)
        mid=add(mul(add(joint,tip),.5),(0,s*.41,-.49))
        for u,v,h in [(root,joint,'shell'),(joint,mid,'dark'),(mid,tip,'metal')]:
            beam(h,u,v,1.26,1.09,7)
        beam('light' if a!=1 else 'lamp',add(root,(0,s*1.09,0)),add(joint,(0,s*.89,0)),.91,.71,6)
        hub('main',joint,1.34,2.4,8,X)
        hub('gold',add(root,(0,s*2.3,0)),1.04,2.14,7,Y)
    pipe('ink',[(3.28,-s*1.12,-3.01),(5.41,-s*2.42,-6.7),(5.63,-s*4.71,-9.11)],1.75,7)
    hub('metal',(5.11,-s*2.39,-6.12),1.98,2.15,8,X)
    arc('metal',(0,0,-1.44),5.49,2.57,2.01,14,axis=2)
def wing(i,s):
    part(key(i,8 if s<0 else 9))
    hub('shell',(0,0,0),5.7,8,10)
    if i:
        pipe('metal',[(0,0,0),(-7,7*s,-2),(-10,10*s,7),(-12,11*s,21)],2.16)
        for k in range(3):
            z=-24+11*k;y=s*(9+k*1.61)
            side('silk',-9,y,z,14,16,13.5,2.6)
            box('gold',-16.31,y,z,.9,11,1.73)
        for k in range(3):
            z=18+(9 if s>0 else 0)+8*(k==1)-k*3;y=(5+k*7)*s
            face('main',-11,y,z*.41,9,6.6,z+8,2.4)
            face('light',-6.74,y,z-4,3.73,6.64,11.78,1.61)
            face('lamp',-4.89,y,z-4,1.43,2.42,7.61,.63)
            box('metal',-11,y,z+1.6,11,7.1,3)
            face('edge',-15.71,y,z*.41,1.1,3,z-3,.6)
    else:
        section=[((0,-s*3,3),(-3,s*6,4)),((-10,-s*8,-11),(-8,s*12,-9)),((-9,-s*6,-32),(-14,s*14,-23)),((-19,5*s,-51),(-14,s*22,-41)),((-23,18*s,-69),(-23,s*26,-51))]
        strap('silk',section,(1.7,0,0),'Brocade')
        for k in (0,1):
            pipe('main',[p[k]for p in section],1.89,6)
            pipe('gold',[add(p[k],(-1.5,0,0))for p in section],.8,6)
        for k in range(3):
            pipe('metal',[(-9-k*2.7,4*s,-21-k*8),(-12-k*2,12*s,-19-k*8),(-12-k*2,14*s,-16-k*8)],1.6,6)
        fit_after(0,lambda x,y,z:(x,y,z*.666))
def hardware(i):
    part(key(i,10))
    if not i:
        arc('gold',(0,0,0),10.7,2.6,2.78,24,174,376)
        arc('lamp',(0,0,0),11.15,.98,2.09,24,176,374)
        jewel('lamp',(0,0,.44),3.99,6,6.96,6)
        for s in sides:beam('edge',(0,-1*s,-4),(0,8*s,-7),.87,n=6)
    else:
        jewel('lamp',(0,0,0),6,9,12,6)
        for j in range(4):
            sector(j*pi/2)
            jewel('metal',(5,0,0),4.61,8,3)
            jewel('silk',(6,0,0),4.14,7.25,2.75)
            jewel('lamp',(7,0,0),1.42,4.75,1.83)
        sector()
    part(roster[i].lower())
    y=-4.56
    box('dark',-6.68,-3.67,3.15,1.61,5.61,3.19,'Key')
    face('metal',-7.43,y,3.15,.42,5.17,4.9,1.14,'Buckle')
    face('ink',-7.73,y,3.15,.38,4.74,4.36,1.01,'Plate')
    rune(i,(-8.12,y,3.15),1.91)
def build():
    models.clear()
    for i in range(2):
        torso(i);(kora,vale)[i]()
        for s in sides:arm(i,s);wing(i,s)
        legs(i);hardware(i)
    props()
if __name__=='__main__':build();write()

