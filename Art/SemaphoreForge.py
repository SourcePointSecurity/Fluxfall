"""Palimpsest brass semaphore. Rigid hand-polished mechanical cues in centimetres."""
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians
import sys
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content/Models'
PALETTE=dict(zip('ink dark blue silver gold copper light pulse'.split(),'090f23 133543 168e9c 86a7a4 f5bf55 975022 f6efd0 ff355c'.split()))
O=(0,0,0)
low=False
NAMES=['semaphore_'+k for k in ('chain_l','chain_r','arrows_l','arrows_r','seal_l','seal_r','tooth')]
# Core hard-surface primitive library from SummitForge.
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

def orb(m,p,r,n=10,k=5,title='Amber'):
    a,b,c=r
    loft(title,m,[[add(p,(a*sin(t)*cos(v*tau/n),b*sin(t)*sin(v*tau/n),c*cos(t)))for v in range(n)] for t in (.18+(pi-.36)*j/(k-1)for j in range(k))])
def coat(m,p,r,a,b,axis=X):
    hub('ink',p,r,a,10,axis)
    hub(m,add(p,mul(axis,a*.48)),r*.88,b,10,axis)
    hub('gold',add(p,mul(axis,a*.48+.42*b)),r*.46,b*.72,8,axis)
def point(r,a,x=0):return x,r*cos(a),r*sin(a)

def rail(m,p,q,r=1,n=6):
    beam(m,p,q,r,n=n,label='Facet')
def stud(y,z,x,r):
    hub('copper',(x,y,z),r,.86,9)
    hub('light',(x+.42,y,z),r*.71,.43,7)
    hub('ink',(x+.6,y,z),r*.29,.31,6)
def chain(s):
    # A rotated square link with scalloped ends. The middle pin slips
    # behind its twin when the halves meet, as on an anchor swivel.
    x=2.85*s
    for metal,r,d,a in [('copper',9.7,2.4,-.9),('ink',9.09,2.7,.10),('gold',8.7,1.2,1.16),('pulse',8.12,.82,1.74)]:
        w=4.52 if metal in ('copper','ink')else 3.26 if metal=='gold'else 2.12
        loft('Chain',metal,[[(x+a+t,9.1*s+rad*cos(j*pi/4)*1.14,rad*sin(j*pi/4)) for t,rad in
            ((-d/2,r-w),(d/2,r-w),(d/2,r),(-d/2,r))] for j in range(8)if not j%2],True)
    for q in sides:
        stud(9.1*s,7.81*q,x+2.2,.99)
    face('copper',x,16.98*s,0,4.95,4.89,5.4,.67)
    hub('dark',(x+2.51,16.98*s,0),2.26,.78,10)
    stud(16.98*s,0,x+3.12,1.41)
    plate('blue',x+2.2,1,[(12*s,-2),(15.35*s,0),(12*s,2)],'Spur')
def arrows(s):
    # Crossing trajectories, raised at different heights for the two blades.
    x=s*3.45
    def stroke(m,h,r,bow):
        gap=bow*r*.37
        beam(m,(x+h,-s*(14+gap),7+.5*gap),(x+h,s*(14+gap),-7-.5*gap),r,n=8,label='Shuttle')
        for y,z in ((14*s,3+gap),((5-gap)*s,-10-gap/3)):
            beam(m,(x+h,s*(14+gap*.64),-7-.5*gap),(x+h,y,z),r*.94,n=8,label='Fletching')
        orb(m,(x+h,14*s,-7),(r,r,r),8,4)
    stroke('copper',-.62,2.15,1)
    stroke('ink',.46,2.04,1)
    stroke('gold',1.67,1.56,1)
    stroke('pulse',2.5,1.14,1)
    hub('dark',(x+.5,-14*s,7),2.7,4.2,8)
    stud(-14*s,7,x+2.96,2.23)
    for j in range(3):
        y=(-12+j*3.1)*s
        beam('blue',(x+2.67,y,abs(y)*.5-1.4),(x+2.67,y+1.4*s,abs(y)*.5+1.4),.45,n=5)
def seal(s):
    # Interleaved tide rings, with a narrow faceted guard on the outside.
    x=2.4*s
    for m,h,r,w,d,n in [('ink',-.88,8.2,4.3,2.1,12),('copper',.25,8.1,3.8,1.7,12),
                       ('gold',1.01,7.77,3.22,1.1,16),('pulse',1.54,7.25,2.12,.7,16)]:
        rim(m,(x+h,s*5.13,0),r,w,d,n)
    for z in sides:
        plate('gold',-.55,2.5,[(17.89*s,5*z),(4*s,11*z),(4*s,8*z),(14*s,3*z)],'Keeper')
        plate('dark',-.55,2.7,[(14*s,0),(18*s,0),(18*s,4*z),(14*s,5*z)],'Dock')
        pipe('dark',[(1,16*s,.25*z),(1,16*s,4*z),(1,s*4.1,z*9.36)],1.32,6)
        pipe('pulse',[(2.24,16*s,.4*z),(2.24,16*s,4*z),(2.24,s*5.1,z*9.0)],.89,6)
    stud(16*s,0,2.94,1.93)
def tooth():
    # A single timer scale shared six times. Local Y is tangential,
    # +Z is the outer gold edge. The two end caps contrast against the rail.
    def bezel(m,x,w,h,d,u):
        loft('Clock arc',m,[[(x+a,y,h+z-y*y*.023)for a,z in
            ((-d,-u),(d*.33,-u),(d,-u*.66),(d,u*.66),(d*.33,u),(-d,u))]for y in (-w,-w*.5,0,w*.5,w)])
    bezel('copper',0,9,0,2.62,2.34)
    bezel('ink',1.25,8.92,.26,2.04,2.05)
    bezel('gold',2.72,8.33,.23,.97,1.84)
    bezel('pulse',3.5,7.59,.23,.77,1.35)
    for s in sides:
        face('light',2.1,s*8.42,-1.51,3.48,1.04,4.44,.34)
        hub('ink',(3.74,s*8.4,-1.51),.5,.57,7)
    plate('gold',0,3,[(0,-4.4),(-3.51,-1.3),(3.51,-1.3)],'Pointer')
    plate('blue',1.59,1.1,[(0,-3.54),(-2.1,-1.8),(2.1,-1.8)],'Glow well')
def build():
    models.clear()
    for i,fn in enumerate((chain,arrows,seal)):
        for j,s in enumerate(sides):
            part(NAMES[2*i+j]);fn(s)
    part(NAMES[6]);tooth()
def files():
    OUT.mkdir(exist_ok=True,parents=True)
    def val(v):return format(v,'.3f').rstrip('0').rstrip('.')if abs(v)>=.0005 else '0'
    for key in NAMES:
        lines=[]
        for mat,a,b,c in tris(models[key]):
            color=' '.join(str(v)for v in bytes.fromhex(PALETTE[mat]))
            lines.append(f"{color} "+' '.join(val(v)for v in a+b+c)+'\n')
        (OUT/(key+'.tri')).write_bytes(''.join(lines).encode())
        print(key,len(lines),'triangles')
if __name__=='__main__':build();files()
