"""Fathom. Animated, layered casting and impact relics. Blender authoring source."""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'


LEGACY=next(p/'Content'/'Models' for p in HERE.parents if (p/'Content/Models/hand_cast.tri').exists())
ROOT=LEGACY.parents[1]
NAMES=('volt','pyre','rime','pack')
TITLES=('Chain Lightning','Fireball','Ice Storm','Spirit Wolf')
SWATCH=(
    ('1a2041','3758ca','a6bcff','d9a75c','75d9ff','a3caff'),
    ('35182a','b32d1b','ff9043','e6aa55','ff3014','ffe996'),
    ('102b40','138fb9','a5ecf4','e3fbff','3ceeff','92f5ff'),
    ('152b38','1e876e','8ef0bb','c5b374','36ffef','75ffc2'))
palette={}
def tint(i):
    global school
    school=i
    palette.update(zip(('dark','base','edge','trim','source','glow'),SWATCH[i]))
def key(i,k):return 'fathom_'+NAMES[i]+'_'+('heart','orbit','crest','wake')[k]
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
    global current,offset,spin
    current=models[name]=[]
    offset=pivot;spin=0
def solid(label,mat,verts,faces):
    pts=[sub(rot(p,0,spin),offset) for p in verts]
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
        return add(p,q if axis==0 else (q[1],q[0],q[2]))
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
def side(m,x,y,z,w,d,h,r=0,label='Door casting'):
    if not r:box(m,x,y,z,w,d,h,label)
    else:band(m,y,d,octo(x,z,w,h,r),label)
def face(m,x,y,z,d,w,h,r=0,label='End cap'):
    if not r:box(m,x,y,z,d,w,h,label)
    else:plate(m,x,d,octo(y,z,w,h,r),label)
def crown(m,x,y,z,w,d,h,r,label='Roof insert'):
    loft(label,m,[[(a,b,z+i*h*.5) for a,b in octo(x,y,w,d,r)] for i in sides])
def spine(m,profile,label,y=0):
    # x, half beam, lower Z, upper Z, bottom bevel and roof bevel
    rings=[]
    for x,w,lo,hi,a,b in profile:
        assert a+b<hi-lo and w>max(a,b),label
        rings.append([(x,y+t,z) for t,z in
          [(-w+a,lo),(w-a,lo),(w,lo+a),(w,hi-b),(w-b,hi),(-w+b,hi),(-w,hi-b),(-w,lo+a)]])
    loft(label,m,rings)

A=(0,0,0)
ONE=(1,1,1)
def spin_euler(p,r):
    return rot(rot(rot(p,0,-radians(r[2])),1,-radians(r[0])),2,radians(r[1]))
def posed(parts,location=A,angles=A,scale=ONE):
    def p(v):return add(location,spin_euler(tuple(q*w for q,w in zip(v,scale)),angles))
    return [(k,m,[p(v) for v in vertices],polys) for k,m,vertices,polys in parts]
def stack(m,profile,label='Carapace'):
    loft(label,m,[[(a,b,z) for a,b in octo(x,y,w,d,r)] for z,x,y,w,d,r in profile])
def point(r,a,x=0):
    return x,r*cos(a),r*sin(a)
def polar(r,a,z=0):
    return r*cos(a),r*sin(a),z
def diamond(mat,a,b,r,n=5,label='Geode',t=.41):
    w=unit(sub(b,a));u=unit(cross(w,Z if abs(w[2])<.82 else X));v=cross(w,u)
    at=add(a,mul(sub(b,a),t))
    pts=[add(at,add(mul(u,r*cos(i*tau/n)),mul(v,r*sin(i*tau/n)))) for i in range(n)]
    faces=[tri for i in range(n) for tri in ((i,(i+1)%n,n),((i+1)%n,i,n+1))]
    solid(label,mat,pts+[a,b],faces)
def curve(mat,samples,guide,label):
    # Rectangular ribbon frames follow the motion path rather than the view.
    loops=[]
    for k,(p,w,h) in enumerate(samples):
        t=unit(sub(samples[min(len(samples)-1,k+1)][0],samples[max(0,k-1)][0]))
        u=unit(cross(t,guide));v=cross(t,u)
        loops.append([add(p,add(mul(u,a*w),mul(v,b*h))) for a,b in [(1,1),(-1,1),(-1,-1),(1,-1)]])
    loft(label,mat,loops)
def stroke(m,verts,r=.085,label='Filament'):
    for a,b in zip(verts,verts[1:]):beam(m,a,b,r,n=5,label=label)
def triangle(mat,p,r,d,angle=0):
    x,y,z=p
    plate(mat,x,d,[(y+r*cos(angle+k*tau/3),z+r*sin(angle+k*tau/3)) for k in range(3)],'Triad',.86)
def arc(m,x,r,w,h,a,b,n=8):
    rim(m,(x,0,0),r,w,h,n,0,(a,b),'Cut arc')
def volt():
    # Blue fulgurite spindle. The internal Z-shaped filament stays readable
    # while the floating outer commutator rolls around it.
    part(key(0,0))
    for s in sides:
        curve('base',[((0,s*y,z),w,.47) for y,z,w in [(1.84,3.18,.09),(2.19,1.5,.26),(1.92,-1.04,.42),(1.06,-2.63,.31),(.19,-3.24,.1)]],X,'Fork')
        stroke('trim',[(-.44,s*y,z) for y,z in [(1.84,3.16),(2.19,1.5),(1.92,-1.04),(1.06,-2.63)]],.081,'Inlay')
        beam('trim',(0,s*2.01,1.67),(0,s*1.93,2.42),.438,.378,8,'Pole cap')
        diamond('source',(0,s*1.95,2.19),(0,s*1.56,3.79),.324,5)
        for j in range(3):box('edge',-.44,s*(2.08-.09*j),.15-j*.43,.15,.58,.123,'Fin')
        plate('dark',.1,2.14,[(s*1.45,.1),(s*2.42,-.19),(s*2.1,-1.5),(s*1.46,-1.83)],'Dielectric')
        hub('trim',(-1.04,s*1.94,-.8),.45,.29,10,X,'Bus')
        hub('base',(-1.23,s*1.94,-.8),.33,.18,8)
        hub('source',(-1.35,s*1.94,-.8),.19,.15,7)
    for x,m in [(.62,'dark'),(-.73,'trim')]:
        rim(m,(x,0,0),1.76,.147,.162,9,label='Gimbal')
    diamond('base',(0,0,-2.5),(0,0,2.6),1.38,7,'Lattice')
    # Three overlapping wedge inlays make one asymmetric electric bolt.
    plate('source',-1.54,.32,[(.36,2.68),(1.01,2.68),(-.17,.1),(-1.25,-.24)],'Crown of lightning')
    plate('source',-1.59,.241,[(-1.24,-.24),(-.74,.39),(1.07,.38),(.78,-.24)],'Link')
    plate('source',-1.66,.31,[(.15,.14),(1.07,.38),(-.71,-2.37)],'Tail')
    diamond('trim',(0,0,-3.93),(0,0,-2.1),.56,6)
    part(key(0,1))
    for k in range(3):
        a=tau*k/3
        arc('base',0,4.58,.37,.52,a+.08,a+1.51,6)
        arc('source',-.292,4.54,.105,.12,a+.14,a+1.02,5)
        arc('trim',-.19,4.94,.22,.36,a+.32,a+1.54,7)
        for j in range(4):
            t=a+.16+j*.24
            beam('trim',point(4.12,t,-.03),point(4.79,t,-.03),.093,n=5)
        diamond('source',point(4.63,a+1.67),point(4.34,a+1.98),.35,5)
        p=point(4.39,a+1.49,-.42)
        triangle('trim',p,.69,.32,a+.45)
        triangle('base',add(p,(-.19,0,0)),.37,.17,a+.45)
    part(key(0,2))
    # Impact. Open negative space around the target with six forking needles.
    for i in range(6):
        a=i*tau/6
        path=[polar(r,a+u,z) for r,u,z in [(27,.03,2),(48,.26,12),(52,-.05,27),(75,.17,40),(91,-.13,57 if i%2 else 25)]]
        curve('source',[(p,w,h) for p,w,h in zip(path,(1.45,3.8,2.4,2.5,.24),(1,2,2,1,.28))],Z,'Fork')
        diamond('edge',path[2],polar(86,a-.2,37),4.6)
        diamond('source',polar(81,a+.28,27),polar(95,a+.55,35),3.4)
    part(key(0,3))
    for j in range(3):
        a=tau*j/3
        curve('base',[(polar(68-9*i,a+u,z),3,.95) for i,(u,z) in enumerate([(0,29),(.37,36),(.83,33),(1.22,25),(1.63,21)])],Z,'Static field')
        for k in range(3):
            angle=a+.22*k
            diamond('source',polar(46,angle,31),polar(69+k*4,angle-.1,59+12*k),4.6)
def pyre():
    # Split solar furnace. Curved opposing vanes leave air between the
    # white-hot interior facets and the smoked copper skin.
    part(key(1,0))
    for m,r in [('base',2.14),('source',1.79)]:
        for i in range(6):
            a=tau*i/6
            curve(m,[(polar(r*h,a+.86*t,2.71*t),r*.24,.18) for t,h in [(-1,.18),(-.54,.77),(0,1),(.6,.78),(1,.16)]],X if abs(cos(a))<.65 else Y,'Twisted flame')
    diamond('source',(0,0,-2.45),(0,0,3.32),1.72,7)
    for s in sides:
        curve('trim',[((-.68,s*y,z),w,.27) for y,z,w in [(.21,-3.09,.1),(2,-2.21,.27),(2.71,-.44,.46),(2.73,1.05,.29),(2.21,2.67,.07)]],X,'Burner')
        diamond('source',(-.67,2.71*s,.35),(-.74,2.13*s,3.58),.349)
        for j in range(3):box('dark',-1.014,2.62*s,-1+j*.411,.27,.6,.14,'Louver')
    hub('trim',(-2.21,0,-.18),1.29,.86,10,X,'Sun seal')
    hub('dark',(-2.63,0,-.18),1.089,.39,10)
    for i in range(8):
        a=i*tau/8
        diamond('edge',point(.92,a,-2.83),point(1.42,a,-2.83),.129)
    diamond('source',(-3.44,0,-.09),(-2.61,0,-.09),.76,9)
    part(key(1,1))
    for j in range(3):
        a=j*tau/3
        v=[point(r,a+q,x) for x,q,r in [(.38,.1,3.5),(.55,.62,4),(.1,1.19,4.38),(-.55,1.74,4.5),(-.44,2.12,5.14)]]
        curve('base',[(p,w,.28) for p,w in zip(v,(.08,.4,.7,.39,.03))],X,'Corona')
        stroke('source',[add(p,(-.31,0,0)) for p in v[:4]],.09,'Combustion seam')
        for z in range(3):
            b=a+.53+z*.35
            diamond('trim',point(4.32,b,.38),point(5.43-.2*z,b+.33,-.4),.264,6)
        diamond('source',point(3.98,a+1.66,.04),point(5.33,a+2.05,-.27),.33)
    part(key(1,2))
    for j in range(7):
        a=tau*j/7
        v=[polar(r,a+u,h) for r,u,h in [(18,-.2,8),(37,.12,14),(53,.29,36),(62,.1,57),(84,.22,68+21*(j%2))]]
        curve('base',[(p,w,w*.28) for p,w in zip(v,(2,10,7.2,4.6,.41))],Z,'Fire petal')
        curve('source',[(add(p,(0,0,3)),w,w*.39) for p,w in zip(v,(1.2,4,3,2,.28))],Z,'Hot filament')
        diamond('source',polar(72,a-.1,17),polar(92,a+.18,45),4)
    part(key(1,3))
    for j in range(6):
        a=tau*j/6
        curve('source',[(polar(r,a+q,h),w,1.29) for r,q,h,w in [(77,0,3,1),(71,.24,4,2.7),(69,.55,8,3.34),(74,.8,9,1)]],Z,'Cinder helix')
        diamond('edge',polar(68,a+.94,0),polar(90,a+.76,21),6)
        diamond('source',polar(57,a+.7,12),polar(62,a+.54,43),3.4)

def rime():
    part(key(2,0))
    # Pale mechanical snow crystal. The six paired bars point towards the
    # shared hexagonal bore; its suspended blue-white seed never fills the gap.
    for j in range(6):
        a=j*tau/6+pi/6
        diamond('base',point(.39,a),point(4.04,a),.636,5,'Prism')
        diamond('edge',point(1.7,a,-.45),point(3.89,a,-.26),.42,4)
        beam('source',point(1.25,a,-.61),point(3.34,a,-.52),.11,.066,5,'Capillary')
        for s in sides:
            diamond('edge',point(1.58,a),point(3.26,a+s*.35),.37,5)
            diamond('base',point(1.74,a,.18),point(2.75,a+s*.53,.19),.311,5)
        hub('dark',point(1.37,a,-.73),.29,.37,7)
        hub('source',point(1.37,a,-.96),.206,.15,6)
    rim('dark',(-.33,0,0),1.78,.43,1.1,6,label='Lock')
    rim('trim',(-.96,0,0),1.406,.184,.33,6,label='Diadem')
    diamond('source',(-1.91,0,0),(.53,0,0),1.17,6,'Frozen star')
    part(key(2,1))
    for i in range(6):
        a=tau*i/6
        arc('base',.41,4.73,.186,.27,a-.32,a+.29,3)
        arc('source',.31,4.91,.125,.18,a-.11,a+.34,3)
        diamond('edge',point(4.18,a+.58,-.62),point(5.46,a+.58,.15),.31)
        triangle('dark',point(4.21,a,.08),.618,.33,a)
        triangle('source',point(4.21,a,-.191),.349,.32,a)
        for s in sides:beam('edge',point(4.82,a+s*.23,.17),point(5.1,a+s*.24,.16),.1,n=5)
    part(key(2,2))
    for i in range(6):
        a=tau*i/6
        diamond('base',polar(64,a,-1),polar(91,a+.12,30+(i%2)*10),6,5,'Geyser')
        diamond('source',polar(67,a,3),polar(90,a+.12,34+(i%2)*9),2.53)
        diamond('edge',polar(68,a+.12,1),polar(96,a+.27,15),5.8)
        diamond('edge',polar(72,a-.09,0),polar(77,a-.24,26),4.24)
    part(key(2,3))
    for i in range(6):
        a=tau*i/6
        p=polar(59,a,4)
        diamond('edge',p,polar(93,a-.13,9),2.51)
        diamond('source',p,polar(86,a+.15,12),2.25)
        curve('source',[(polar(82,a+j*.109,11+6*cos(j*.44)),1.4,.74) for j in range(6)],Z,'Frozen wake')
        diamond('base',polar(73,a+.41,14),polar(75,a+.53,46),4.1)
def pack():
    # Paired fangs and a carved mask. Forward for the face is camera -X.
    part(key(3,0))
    stack('dark',[(-2.8,-.31,0,1.58,1.53,.51),(-1,-.4,0,2.92,3.01,.67),(.62,0,0,4,4.33,.9),(2.6,.24,0,2.59,3.51,.72)],'Wolf mask')
    for s in sides:
        def cheek(m,x,d,pts,title):
            plate(m,x,d,[(u*s,v) for u,v in pts],title,1.12)
        cheek('base',-.3,1.91,[(.52,1.75),(1.31,3.03),(3.29,4.64),(2.47,1.13)],'Quartz ear')
        cheek('trim',-1.39,.39,[(1.24,2.15),(2.93,4.11),(2.26,1.89)],'Ear line')
        cheek('dark',-1.64,.22,[(1.6,2.22),(2.7,3.66),(2.18,2.18)],'Ear inset')
        cheek('base',-1.35,1.69,[(.17,-.33),(.42,1.03),(2.4,1.51),(3.12,.19),(2.02,-1.83)],'Cheek')
        cheek('edge',-1.54,1.66,[(1.69,-.77),(2.99,.3),(2.81,-1.28),(1.2,-2.98)],'Hackle')
        cheek('dark',-2.27,.31,[(.24,.17),(1.94,1.15),(1.81,-.04),(.46,-.48)],'Visor')
        cheek('source',-2.54,.35,[(.37,.04),(1.82,.76),(1.29,-.05),(.66,-.23)],'Eye')
        cheek('trim',-2.48,.43,[(.24,.34),(.32,.79),(2.27,1.48),(1.98,1.03)],'Brow')
        cheek('edge',-1.9,.8,[(.36,.85),(1.98,1.69),(.65,2.32),(.22,2.13)],'Forehead')
        diamond('edge',(-2.23,.72*s,-1.81),(-2.02,.73*s,-3.43),.25,6)
        for i in range(2):
            cheek('source',-2.46,.19,[(1.74-i*.33,-.62-i*.37),(2.55-i*.22,-.41-i*.53),(1.78-i*.22,-1.16-i*.58)],'Whisker')
    stack('edge',[(-2.44,-2.28,0,.93,1.24,.253),(-1.73,-2.2,0,1.91,2.06,.55),(.08,-1.69,0,1.24,1,.31)],'Snout')
    plate('dark',-3.1,.38,[(-.84,-1.57),(-.5,-1.23),(.5,-1.23),(.84,-1.57),(0,-2.17)],'Nose')
    plate('base',-2.13,.71,[(-.75,2.19),(0,3.17),(.75,2.19),(0,.46)],'Crown')
    plate('source',-2.59,.2,[(-.34,2.18),(0,2.68),(.34,2.18),(0,1.12)],'Star')
    part(key(3,1))
    for k in range(2):
        a=k*pi
        # Long green tails scoop in opposite directions around the mask.
        v=[point(3.34+.18*j,a-1.67+.29*j,.99-.13*j) for j in range(11)]
        curve('base',[(p,.43*sin(.3*j)+.07,.19) for j,p in enumerate(v)],X,'Tail')
        curve('source',[(add(p,(-.25,0,0)),.15*sin(.3*j)+.05,.09) for j,p in enumerate(v)],X,'Vein')
        for j in range(4):
            angle=a+.46*j-1.2
            diamond('edge',point(3.51+j*.2,angle),point(4.97+j*.17,angle+.38),.33,5)
        diamond('trim',point(4.8,a+1.1),point(5.46,a+1.44),.39)
    part(key(3,2))
    for k in range(3):
        a=tau*k/3
        path=[polar(77-18*u,a+1.7*u,4+92*u) for u in (0,.18,.36,.58,.82,1)]
        curve('base',[(p,w,2.3) for p,w in zip(path,(1,8,7,6,4,.4))],Z,'Rising spirit')
        curve('source',[(add(p,(0,0,3)),w,1.1) for p,w in zip(path,(.56,2.45,2.12,1.55,1,.26))],Z,'Lifeline')
        for j in range(3):
            diamond('edge',polar(61,a+.55+j*.38,13+j*22),polar(96,a+.72+j*.33,52+j*17),4.81)
    part(key(3,3))
    for j in range(3):
        x=(j-1)*24
        path=[(x-29,-59,2),(x-9,-33,16),(x+15,0,23),(x+19,29,13),(x+11,76,4)]
        curve('source',[(p,w,w*.36) for p,w in zip(path,(.29,6.1,4.5,3,.46))],Z,'Claw')
        diamond('edge',path[1],(x+11,29,39),2.9)
def build():
    models.clear()
    for f in (volt,pyre,rime,pack):f()
def write():
    OUT.mkdir(exist_ok=True,parents=True)
    for i in range(4):
        tint(i)
        for k in range(4):
            name=key(i,k)
            rows=[]
            for m,a,b,c in tris(models[name]):
                col=' '.join(map(str,bytes.fromhex(palette[m])))
                coords=' '.join('0' if abs(q)<.00005 else f'{q:.4f}'.rstrip('0').rstrip('.') for q in a+b+c)
                rows.append(f'{col} {coords}\n')
            (OUT/(name+'.tri')).write_bytes(''.join(rows).encode('ascii'))
            print(name,len(rows),len(set(m for _,m,*_ in models[name])))
if __name__=='__main__':
    build();write()

