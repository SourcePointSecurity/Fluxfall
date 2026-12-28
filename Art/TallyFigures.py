"""Wearable miniature automata for weapon receivers. Model units in cm.
Shared fabrication primitives from Sanctuary and Thunder."""
from math import pi,tau,sin,cos,sqrt,radians
import sys,math
from pathlib import Path
sys.dont_write_bytecode=True
ART=Path(__file__).resolve().parent
OUT=ART.parent/'Content'/'Models'
SRC=ART.parent/'Source'/'Flux'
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
    # Pick a consistent fan for cast outlines including shallow notches.
    def fan(f):
        if len(f)<=4:return f
        for a in range(len(f)):
            g=f[a:]+f[:a]
            n=[cross(sub(pts[g[k]],pts[g[0]]),sub(pts[g[k+1]],pts[g[0]]))for k in range(1,len(g)-1)]
            if min(dot(b,n[0])for b in n)>0:return g
        raise ValueError((label,f))
    current.append((label,mat,pts,[fan(f if vol>0 else f[::-1])for f in faces]))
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

def sweep(m,points,radii,n=8,label='Cable'):
    rings=[]
    for i,(p,r) in enumerate(zip(points,radii)):
        d=unit(sub(points[min(i+1,len(points)-1)],points[max(0,i-1)]))
        u=unit(cross(d,X if abs(d[0])<.94 else Y));v=cross(d,u)
        if rings and dot(sub(rings[-1][0],points[i-1]),u)<0:u,v=mul(u,-1),mul(v,-1)
        rings.append([add(p,add(mul(u,r*cos(tau*k/n)),mul(v,r*sin(tau*k/n))))for k in range(n)])
    loft(label,m,rings)
def crest(m,x,depth,coords,label='Bevel',ratio=.84):
    y0,z0=map(lambda a:sum(a)/len(a),zip(*coords))
    loft(label,m,[[(x+dx*depth,y0+(y-y0)*s,z0+(z-z0)*s) for y,z in coords] for dx,s in
                  [(-.5,ratio),(-.22,1),(.23,1),(.5,ratio)]])
def bolt(p,r=.053,m=None):
    hub(m or ivory,p,r,.046,6,label='Pin')
def radial(m,x,r,angle,w,h,d,y,z,label='Tick'):
    c=cos(angle);s=sin(angle)
    plate(m,x,d,[(y+(r+k)*c-v*s,z+(r+k)*s+v*c) for k,v in
          [(-h/2,-w/2),(h/2,-w/2),(h/2,w/2),(-h/2,w/2)]],label)
ink='1a202f';ivory='fae2aa';metal='d3964b';copper='903432'
storm='256084'; aqua='79d8dd';signal='ff355c'
def hardware():
    part('arm')
    # Strut runs from the receiver ferrule at x=-1 to the rear joint at zero.
    beam(ink,(-1.04,0,0),(0,0,0),.112,.108,10,'Forged cross pin')
    beam(metal,(-1.05,0,0),(-.882,0,0),.209,.163,10,'Press foot')
    hub(ink,(-.889,0,0),.194,.038,10)
    # Cutout over-centre latch. Receiver end is the larger press-fit.
    band(ink,0,.273,[(-.912,-.102),(-.803,-.18),(-.232,-.141),(-.137,-.016),(-.246,.171),(-.785,.186)],'Over-centre rail')
    band(metal,0,.225,[(-.935,.046),(-.795,.062),(-.679,.37),(-.753,.509),(-.885,.27)],'Heel')
    band(metal,0,.225,[(-.79,.398),(-.151,.29),(-.174,.424),(-.74,.56)],'Latch')
    band(metal,0,.225,[(-.288,.342),(-.152,-.076),(-.046,.031),(-.172,.404)],'Tongue')
    for i,m in enumerate(('ff1337','ff8c37','fff137')):
        x=-.753+i*.165
        band(m,0,.316,[(x,-.105),(x+.091,-.105),(x+.127,.112),(x+.036,.112)],'Rank window')
    for x,z in [(-.834,.113),(-.173,.121)]:
        hub(ink,(x,0,z),.089,.282,8,Y)
        hub(metal,(x,0,z),.05,.304,8,Y)
    beam(metal,(-.154,0,0),(.04,0,0),.138,.181,10,'Knob')
    part('hinge')
    oculus(ink,(0,0,0),[(-.61,.125),(-.475,.241),(-.268,.25),(-.216,.217)],12,'Housing')
    hub(metal,(-.30,0,0),.271,.084,12)
    hub(metal,(0,0,0),.116,.514,12,label='Shoulder axle')
    oculus(metal,(0,0,0),[(.177,.145),(.225,.208),(.283,.164)],12,'Hinge cap')
    hub(ink,(.29,0,0),.11,.043,10)
    # The stud is held under a split bezel.
    bolt((.318,0,0),.079,ivory)
def suspension(m):
    rim(m,(0,0,0),.264,.132,.302,16,label='Axle sleeve')
    crest(m,-.03,.211,[(-.12,-.18),(.12,-.18),(.16,-.42),(.135,-.74),(-.135,-.74),(-.16,-.42)],'Tether')
    for i in range(2):face(metal,.043,0,-.343-i*.143,.167,.388,.104,.033,'Cord clamp')
    hub(ink,(0,0,-.62),.228,.34,10,label='Shoulder knuckle')
    hub(metal,(.14,0,-.62),.153,.13,8)
    bolt((.20,0,-.62),.087,signal)

# The ear shutters hinge over a concealed stack of reveal plates.
def furnace():
    part('kiln')
    suspension(ink)
    crest(ink,-.115,.65,[(-.31,-.57),(.31,-.57),(.77,-1.16),(.76,-1.88),
        (.49,-2.32),(.32,-2.48),(-.32,-2.48),(-.49,-2.32),(-.76,-1.88),(-.77,-1.16)],'Head',.72)
    lens(metal,(-.395,0,-1.59),.601,.226,12,'Case back')
    hub(copper,(-.52,0,-1.59),.51,.075,12)
    for s in sides:
        plate(metal,-.565,.038,[(0,-1.25),(s*.351,-1.65),(s*.297,-1.78),(0,-1.44)],'Hallmark')
        # Nested bronze shield cheeks, enamel eyebrows and ceramic incisors.
        crest(metal,.181,.31,[(s*y,z) for y,z in [(.11,-1.51),(.37,-1.166),(.781,-1.135),(.813,-1.514),(.702,-2.04),(.41,-2.16),(.217,-2.073)]],'Mask')
        crest(ink,.338,.13,[(s*y,z) for y,z in [(.194,-1.485),(.691,-1.307),(.66,-1.723),(.258,-1.72)]],'Lens shroud')
        crest(signal,.406,.085,[(s*y,z) for y,z in [(.285,-1.536),(.607,-1.403),(.56,-1.612),(.334,-1.644)]],'Eye')
        hub(copper,(.248,s*.659,-1.944),.251,.275,12)
        bolt((.388,s*.65,-1.904),.103,metal)
        sweep(ivory,[(x,s*y,z) for x,y,z in [(.28,.56,-2),(.43,.591,-2.341),(.514,.775,-2.527),(.553,1.055,-2.555),(.537,1.245,-2.392),(.492,1.343,-2.064)]],
             [.164,.155,.136,.105,.077,.029],10,'Curled tusk')
        beam(metal,(.29,s*.56,-1.981),(.397,s*.587,-2.244),.212,.207,10,'Root collar')
        bolt((.382,s*.686,-1.345),.05)
    crest(copper,.144,.4,[(-.34,-.673),(.34,-.673),(.75,-.997),(.77,-1.289),(0,-1.543),(-.77,-1.289),(-.75,-.997)],'Brow')
    oculus(metal,(0,0,-1.072),[(.201,.365),(.387,.413),(.447,.362)],16,'Furnace')
    hub(ink,(.448,0,-1.072),.30,.093,16)
    lens(signal,(.513,0,-1.072),.206,.097,12,'Burner')
    for j in range(8):radial(ivory,.51,.263,tau*j/8,.04,.102,.058,0,-1.072)
    # Flexible exhaust trunk finishing in a tiny copper pipe.
    q=[(.198,0,-1.767),(.349,0,-2.043),(.38,-.016,-2.355),(.356,-.057,-2.68),
       (.431,-.093,-2.946),(.604,-.148,-3.066),(.843,-.162,-3.062)]
    sweep(ink,q[:5],[.204,.231,.202,.188,.163],10,'Trunk')
    for a,b in zip(q[4:],q[5:]):beam(ink,a,b,.153,n=10)
    for j,(a,b) in enumerate(zip(q,q[1:])):
        d=sub(b,a);r=[.238,.253,.238,.214,.184,.201][j]
        beam(metal if j!=1 else copper,add(a,mul(d,.077)),add(a,mul(d,.802)),r,r*.94,10,'Hose ring')
    hub(metal,(.849,-.161,-3.06),.212,.134,12)
    hub(ink,(.932,-.161,-3.06),.148,.063,10)
    bolt((.973,-.161,-3.06),.086,signal)
    for s in sides:
        p=(.052,.661*s,-1.236)
        hub(metal,p,.245,.262,10)
        for i in range(3):
            y=(.735+i*.157)*s
            face(signal if i==1 else copper,-.153,y,-1.461,.217,.199,.846-.097*i,.075,'Bellows')
    for s in sides:
        p=(.052,.661*s,-1.236)
        part('kiln_'+('l' if s<0 else 'r'),p)
        outline=[(s*y,z)for y,z in [(.58,-1.17),(.838,-.816),(1.33,-.673),
                 (1.54,-.886),(1.539,-1.373),(1.32,-1.964),(1.102,-2.134),(.688,-1.89)]]
        crest(metal,-.039,.335,outline,'Folding ear')
        crest(copper,.121,.142,[(s*1.12+(y-s*1.12)*.796,-1.4+(z+1.4)*.84)for y,z in outline],'Firebrick')
        for i in range(3):
            y=s*(1.051+.137*i);z=-1.503+i*.152
            beam(metal,(.213,y,z-.194),(.207,y+.045*s,z+.164),.045,n=6,label='Bellows grille')
        hub(metal,(.118,.792*s,-1.225),.152,.289,10)
        bolt((.272,.792*s,-1.225),.092,signal)


def manta():
    part('storm')
    suspension(ink)
    crest(ink,-.1,.411,[(0,-.521),(.435,-.763),(.613,-1.162),(.44,-1.641),
                 (.096,-2.445),(-.096,-2.445),(-.44,-1.641),(-.613,-1.162),(-.435,-.763)],'Keel')
    crest(storm,.085,.279,[(0,-.676),(.394,-.846),(.555,-1.274),(.174,-2.203),
                 (0,-2.326),(-.174,-2.203),(-.555,-1.274),(-.394,-.846)],'Mantle')
    hub(ink,(.177,0,-1.243),.411,.196,12)
    rim(metal,(.293,0,-1.243),.352,.08,.076,20,label='Current band')
    lens(signal,(.338,0,-1.243),.209,.168,8,'Vortex')
    hub(metal,(-.294,0,-1.303),.38,.07,12)
    hub(ink,(-.333,0,-1.303),.28,.084,12)
    plate(aqua,-.382,.061,[(0,-1.535),(.167,-1.32),(0,-1.051),(-.167,-1.32)],'Hallmark')
    for s in sides:
        for j in range(3):
            y=.295-j*.059;z=-1.689-j*.142
            beam(metal,(.225,s*y,z),(.225,s*.038,z-.11),.039,n=6,label='Ribs')
        hub(ink,(.084,s*.523,-1.123),.183,.36,10,label='Eye socket')
        bolt((.258,s*.523,-1.123),.109,signal)
        # Horn fins and cheek rails.
        crest(aqua,.087,.16,[(s*u,v)for u,v in [(.254,-.901),(.285,-.596),(.534,-.397),(.542,-.686),(.462,-.95)]],'Cephalic fin')
        hub(metal,(-.034,s*.566,-1.252),.216,.272,10)
    tail=[(-.049,0,-2.226),(-.041,.02,-2.445),(.025,.087,-2.655),(.121,.267,-2.802),(.247,.335,-3.071)]
    sweep(metal,tail,[.117,.115,.083,.066,.042],8,'Tail')
    for j in range(3):
        hub(ink,tail[j+1],.119-.015*j,.18,8)
        bolt(add(tail[j+1],(.095,0,0)),.074-.011*j,aqua)
    crest(signal,.248,.176,[(.273,-2.913),(.467,-3.075),(.437,-3.327),(.232,-3.145)],'Sting')
    for s in sides:
        p=(-.066,.48*s,-1.199)
        part('storm_'+('l' if s<0 else 'r'),p)
        def fin(m,x,w,tup,tag):
            crest(m,x,w,[(s*a,b)for a,b in tup],tag)
        fin(metal,-.109,.185,[(.349,-1.252),(.692,-.991),(1.023,-.845),(1.93,-.682),
                 (1.846,-.963),(1.527,-1.676),(.697,-2.192),(.493,-1.923)],'Leading edge')
        fin(storm,-.056,.172,[(.487,-1.238),(.81,-1),(1.773,-.788),(1.485,-1.584),
                   (.72,-2.101),(.565,-1.873)],'Vane')
        fin(aqua,.069,.082,[(.558,-1.232),(.843,-1.014),(1.786,-.801),(1.412,-1.211),(.714,-1.509)],'Wingtip')
        fin(ink,.053,.095,[(.65,-1.605),(1.385,-1.248),(1.248,-1.532),(.713,-1.921)],'Web')
        fin(signal,.105,.064,[(.771,-1.711),(1.037,-1.46),(1.3,-1.337),(1.086,-1.556)],'Fork')
        fin(signal,.102,.076,[(1.001,-1.52),(1.359,-1.41),(1.255,-1.566),(.955,-1.651)],'Spark')
        fin(signal,.127,.043,[(1.376,-1.139),(1.661,-.907),(1.547,-1.076)],'Gleam')
        for j in range(3):
            hub(metal,(.005,s*(.876+.154*j),-1.921+.104*j),.047,.201,6,label='Stud')
        hub(ink,(.025,.563*s,-1.414),.153,.275,10)
        hub(metal,(.163,.563*s,-1.414),.108,.042,10)

def build():
    models.clear()
    hardware()
    furnace()
    manta()
    return models
def paint(m):
    return tuple(bytes.fromhex(m))
def export(root=OUT):
    build()
    root.mkdir(exist_ok=True,parents=True)
    for name,parts in models.items():
        target=root/('beacon_tally_'+name+'.tri')
        lines=[]
        for m,a,b,c in tris(parts):
            q=[tuple(round(x,3)for x in p)for p in [a,b,c]]
            n=cross(sub(q[1],q[0]),sub(q[2],q[0]))
            assert dot(n,n)>1.05e-8,(name,m,q,n)
            lines.append(' '.join(map(str,paint(m)+sum(q,())))+'\n')
        print(name,len(parts),len(lines),len(set(m for _,m,*_ in parts)))
        target.write_bytes(''.join(lines).encode())
if __name__=='__main__':export()
