"""Highline player hands. Plain Python exports all deployed ASCII meshes.
Blender --background --factory-startup -t 2 -P HighlineBlender.py adds the editable source.
"""
from pathlib import Path
from collections import Counter
import sys,math
from math import sin,cos,sqrt,radians,tau,pi
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
project=next(p for p in HERE.parents if (p/'Content'/'Models').is_dir())
SRC=project/'Content'/'Models'
OUT=HERE if HERE.name!='Art' else SRC
NAMES='rifle pistol shotgun lmg smg sniper ak revolver scatter coil rotary vector pulse lance hammer fang cannon prism vortex breaker needle cyclone bullpup breach ion harpoon'.split()
PALETTE=dict(rubber=(15,20,29),weave=(39,51,67),plate=(74,95,114),edge=(177,196,201),crew=(48,178,155),light=(90,226,255))
RIGHT=(-6.,4.,-9.)
TRIGGER=(7.,-.55,3.2)
X,Y,Z=(1,0,0),(0,1,0),(0,0,1)
def add(a,b):return tuple(x+y for x,y in zip(a,b))
def sub(a,b):return tuple(x-y for x,y in zip(a,b))
def mul(a,t):return tuple(t*x for x in a)
def dot(a,b):return sum(x*y for x,y in zip(a,b))
def cross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def unit(a):return mul(a,1/sqrt(dot(a,a)))
def mix(a,b,t):return add(a,mul(sub(b,a),t))
def spin(p,r):
    x,y,z=p
    pitch,yaw,roll=r
    for j,q in enumerate((-roll,-pitch,yaw)):
        if not q:continue
        s,c=sin(radians(q)),cos(radians(q))
        if j==0:y,z=y*c-z*s,y*s+z*c
        elif j==1:z,x=z*c-x*s,z*s+x*c
        else:x,y=x*c-y*s,x*s+y*c
    return x,y,z
def smooth(a,b,t):
    t=max(0,min(1,(t-a)/(b-a)))
    return t*t*(3-2*t)
def data(name,folder=SRC):
    path=folder/(name+'.tri')
    if not path.exists():return []
    return path.read_bytes().splitlines()
def deserialize(rows):
    for row in rows:
        v=row.split()
        yield (tuple(map(int,v[:3])),*(tuple(map(float,v[i:i+3])) for i in (3,9,6)))
def key(row):
    t=row.split()
    return tuple(map(int,t[:3]))+tuple(map(float,t[3:]))
def separate(name):
    body=data(name)
    magazine=data(name+'_mag')
    action=data(name+'_action')
    assert body and data(name+'_preview')
    preview=Counter(map(key,data(name+'_preview')))
    moving=Counter(map(key,magazine+action))
    assert not (moving-preview)
    receiver=preview-moving
    result=[]
    for row in body:
        k=key(row)
        if receiver[k]>0:
            result.append(row)
            receiver[k]-=1
    assert not +receiver and len(body)-len(result) in [2208,3044,3596],name
    return result
def bounds(rows):
    return [(min(values),max(values)) for values in zip(*(v for _,*tri in rows for v in tri))]
def start(name,mapper=lambda p:p):
    global active,transform
    active=library[name]=[]
    transform=mapper
def shape(title,material,rings):
    n,m=len(rings[0]),len(rings)
    assert all(len(q)==n for q in rings)
    faces=[tuple(range(n-1,-1,-1)),tuple(range(n*(m-1),n*m))]
    for j in range(m-1):
        for i in range(n):
            a,b=j*n+i,j*n+(i+1)%n
            faces.append((a,b,b+n,a+n))
    pts=[transform(v) for ring in rings for v in ring]
    vol=sum(dot(pts[f[0]],cross(pts[f[k]],pts[f[k+1]])) for f in faces for k in range(1,len(f)-1))
    assert abs(vol)>1e-7,title
    active.append((title,material,pts,[f if vol>0 else f[::-1] for f in faces]))
def rounded(y,z,w,h,b):
    w*=.5;h*=.5
    return [(y+u,z+v) for u,v in [(-w+b,-h),(w-b,-h),(w,-h+b),(w,h-b),(w-b,h),(-w+b,h),(-w,h-b),(-w,-h+b)]]
def panel(name,mat,p,u,v,w,h,thick,bevel=.18,draft=.9):
    u=unit(u);n=unit(cross(u,v));v=cross(n,u)
    ring=rounded(0,0,w,h,min(bevel,min(w,h)*.45)) if bevel else [(-w/2,-h/2),(w/2,-h/2),(w/2,h/2),(-w/2,h/2)]
    shape(name,mat,[[add(add(p,mul(n,t)),add(mul(u,i*s),mul(v,j*s))) for i,j in ring] for t,s in [(-thick/2,1),(thick/2,draft)]])
def beam(name,mat,a,b,ra,rb=None,n=7,twist=0):
    d=unit(sub(b,a));u=unit(cross(d,Z if abs(d[2])<.87 else X));v=cross(d,u)
    shape(name,mat,[[add(p,add(mul(u,r*cos(i*tau/n+twist)),mul(v,r*sin(i*tau/n+twist)))) for i in range(n)] for p,r in [(a,ra),(b,rb or ra)]])
def line(mat,a,b,r,n=5):beam('Piping',mat,a,b,r,None,n)
def dpad(name,mat,p,axis,normal,w,h,d,bevel=.14):
    panel(name,mat,p,axis,cross(normal,axis),w,h,d,bevel)
library={}
# Every pose is built from five explicit articulated paths. Each phalanx includes a
# fabric overlap, a back plate and a recessed fingertip contact surface.
def digit(j,points,norms,radius=1):
    title=('Index','Middle','Ring','Little','Thumb')[j]
    for k,(a,b,n) in enumerate(zip(points,points[1:],norms)):
        t=unit(sub(b,a));l=math.dist(a,b)
        up=unit(cross(t,cross(n,t)))
        right=cross(up,t)
        ra=radius*[1,.94,.844][k]
        rb=ra*(.74 if k==2 else .93)
        p=add(a,mul(t,-ra*.37))
        q=add(b,mul(t,.30*ra if k<2 else .06*ra))
        beam(title+' | knit','weave',p,q,ra,rb,8,pi/8)
        # Accordion seam and hinge pad.
        if k:
            beam(title+' | seam','rubber',add(a,mul(t,-.14)),add(a,mul(t,.26)),ra*1.07,ra*1.09,8)
        mid=mix(a,b,.48)
        dpad(title+' | shell','plate' if k==0 else 'rubber',add(mid,mul(up,ra*.815)),t,up,l*.78,ra*1.51,.31,.17)
        if k==0:
            dpad('Reinforcement','rubber',add(mid,mul(up,ra*.994)),t,up,l*.50,ra*.87,.098,.08)
            dpad('Seal','crew' if j in (0,4) else 'edge',add(mid,mul(up,ra*1.045)),t,up,.22,ra*.62,.1,0)
        if k==2:
            dpad('Tactile sensor','crew',add(mid,mul(up,ra*1.01)),t,up,l*.44,ra*1.1,.083,.05)
            beam(title+' | toe','rubber',mix(a,b,.79),add(b,mul(t,.35)),ra*.86,ra*.64,7)
            for idx in range(2):
                center=add(mix(a,b,.34+idx*.21),mul(up,-ra*.83))
                line('rubber',add(center,mul(right,-.36)),add(center,mul(right,.36)),.101,4)
def palm():
    # Curved heel, taper across the metacarpals and layered impact plate.
    shape('Glove liner','weave',[[(x,y,z) for y,z in rounded(yy,zz,w,h,b)] for x,yy,zz,w,h,b in [
        (-1.9,-.05,0,5.2,5.9,1.48),(.65,-.1,.32,5.56,6.35,1.49),(3.7,.02,.59,4.48,8.35,1.24),(6.18,.26,.45,3.4,8.67,.92),(7.31,.31,.56,2.9,7.6,.78)]])
    # Back-of-hand geometry oriented to the viewer on a support grip.
    u=(1,.18,.04);n=(.18,-1,0)
    dpad('Floating guard','rubber',(3.18,-2.28,.3),u,n,5.4,6.1,.71,1.03)
    dpad('Floating guard','plate',(3.09,-2.68,.34),u,n,4.93,5.61,.45,.94)
    dpad('Index chevron','crew',(3.17,-2.93,.48),u,n,3.42,3.64,.23,.81)
    dpad('Inset','rubber',(3.2,-3.064,.48),u,n,2.99,3.02,.22,.62)
    for s in (-1,1):
        line('edge',(2.39,-3.35,.49),(3.44,-3.18,.48+s*.92),.14)
        line('crew',(3.34,-3.18,.49),(4.09,-3.01,.48+s*.63),.115)
        for x in [1.5,4.56]:
            y=-3.01+(x-3.1)*.18
            beam('Rivet','edge',(x,y+.11,.3+s*1.99),(x,y-.064,.3+s*1.99),.19,None,6)
    for j in range(4):
        z=3.51-j*2.02
        dpad('Impact pad','rubber',(6.39,-1.44,z),(1,.14,0),n,1.67,1.67,.54,.32)
        dpad('Impact pad','plate',(6.39,-1.75,z),(1,.14,0),n,1.24,1.21,.22,.23)
        dpad('Fiducial','crew',(6.39,-1.89,z),(1,.14,0),n,.26,.73,.1,0)
    # Palm-side grip tape.
    for j in range(3):
        dpad('Grip patch','rubber',(1.41+1.76*j,2.52-.261*j,.39),X,Y,1.27,4.5,.29,.29)
    # Inset contact disc in the palm, functional read when cast palm-first.
    beam('Conductor','rubber',(4,1.96,.58),(4,2.45,.58),1.69,None,8)
    beam('Seal','crew',(4,2.44,.58),(4,2.54,.58),1.39,None,8)
    beam('Palm well','rubber',(4,2.53,.58),(4,2.59,.58),1.02,None,8)
    for s in (-1,1):
        line('edge',(3.71,2.61,.58+s*.68),(4.45,2.61,.58),.147)
        line('crew',(1.35,-1.21,.23+s*3.05),(5.64,-.66,.43+s*4.11),.142)
        for j in range(4):
            x=2.01+j*.86;z=.37+s*(3.46+j*.19)
            line('edge',(x,-1.12,z),(x+.41,-1.02,z+.08*s),.076,4)
    beam('Wrist gasket','rubber',(-2.82,0,0),(-.74,0,0),3.69,3.55,12)
    beam('Seal','crew',(-1.75,0,0),(-1.41,0,0),3.68,3.61,12)
def finger(j,pose):
    # Left canonical palm faces +Y. The four fingers curl at distinct angles.
    z=3.2-j*1.98
    a=(7-.19*max(0,j-1),.55,z)
    r=(1.02,1.03,.99,.894)[j]
    if pose=='right' and j==0:
        points=[a,(9.26,.95,5.53),(10.02,3.09,5.94),(8.25,4.39,5.84)]
    elif pose in ('vertical','pair','right','load'):
        f=[0,.12,0,-.46][j]
        if pose=='vertical':
            points=[a,(9.94+f,2.11,z-.23),(9.79+f,5.23,z-.28),(8.00+f,8.21,z-.37)]
        elif pose=='load':
            points=[a,(9.85+f,1.23,z),(10.22+f,4.06,z-.14),(9.96+f,6.18,z-.24)]
        elif pose=='pair':
            points=[a,(9.25+f,2.44,z-.13),(9.31+f,5.49,z-.2),(8.89+f,7.53,z-.25)]
        else:
            points=[a,(7.13+f+.18*j,2.65,z+.1),(7.04+f+.2*j,5.57,z+.18),(5.46+f+.27*j,7.45,z+.15)]
    elif pose in ('cradle','box'):
        if pose=='box':points=[a,(10.11,.98,z+.06),(12.71,1.28,z+.09),(14.26,1.96,z+.14)]
        else:points=[a,(10.,.68,z+.06),(12.24,1.68,z+.09),(12.72,3.87,z+.14)]
    else:
        spread={'cast':.58,'point':.28,'cup':.43,'ready':.19}[pose]
        bend={'cast':(.21,.5,.8),'cup':(.43,1.,1.43),'point':(.66,1.64,2.51),'ready':(.39,.8,1.51)}[pose]
        if pose=='point' and j==0:bend=(.02,.05,.18)
        points=[a]
        for k,l in enumerate([3.14,2.60,2.07]):
            t=bend[k]+[.0,-.02,.06,.13][j]
            shift=(1.43-j)*spread*(.93 if k else 1)
            points.append(add(points[-1],(l*cos(t)*r,l*sin(t)*r,shift)))
    normals=[cross(sub(b,a),Z) for a,b in zip(points,points[1:])]
    digit(j,points,normals,r)
def thumb(pose):
    if pose=='right':pts=[(2.33,.61,2.9),(-1.04,3.3,4.15),(-.21,6.51,4.15),(3.17,7.75,4.83)]
    elif pose=='vertical':pts=[(2.06,1.06,2.99),(3.61,1.66,4.32),(6.29,1.84,4.52),(8.48,1.51,4.32)]
    elif pose=='pair':pts=[(2,.57,3.26),(4.44,1.72,4.97),(7.39,1.98,5.47),(9.83,1.77,5.8)]
    elif pose=='load':pts=[(1.83,.92,3.01),(1.88,1.68,5.39),(4.7,1.71,5.77),(7.04,1.68,5.61)]
    elif pose in ('cradle','box'):pts=[(1.91,.84,3.26),(2.78,3.08,4.37),(2.85,5.51,4.72),(3.59,7.28,4.47)]
    elif pose=='cast':pts=[(2.29,.42,3.37),(3.33,1.55,5.98),(5.42,2.52,7.92),(7.47,3.04,8.75)]
    else:pts=[(2.29,.42,3.37),(3.89,2.36,5.79),(6.38,4.14,6.09),(8.39,5.35,5.49)]
    digit(4,pts,[(0,-.4,1),(-.4,-.21,1),(0,-.31,1)],1.22)
def glove(pose):
    def mapping(p):
        x,y,z=p
        if pose in ('box','cradle'):return z,x,y
        if pose=='right':return x,-y+.81*max(0,min(1,(x+2)/2.5))*max(0,min(1,(6-y)/3))*max(0,min(1,(7-x)/1.34)),z
        return p
    start('hand_'+pose,mapping)
    palm()
    thumb(pose)
    for j in range(4):
        if j or pose!='right':finger(j,pose)
    if pose=='right':
        start('hand_trigger',lambda p:sub(mapping(p),TRIGGER))
        finger(0,pose)

def sleeve(left):
    start('sleeve_left' if left else 'sleeve_right',lambda p:p if left else (p[0],-p[1],p[2]))
    # Outer sleeve length 32 cm, wrist at origin, elbow at -X.
    def wrap(name,mat,profile,n=12):
        shape(name,mat,[[(x,r*cos(tau*i/n+pi/n),r*sin(tau*i/n+pi/n)*.945) for i in range(n)] for x,r in profile])
    wrap('Sleeve','weave',[(-32,6.48),(-28,6.82),(-22,6.24),(-13,5.56),(-4,4.53),(0,3.56)])
    for x,r in [(-31,6.72),(-28,6.89),(-25,6.66),(-10,5.68),(-8,5.32),(-6,5.22),(-3.5,4.63)]:
        wrap('Accordion','rubber',[(x-.62,r-.08),(x-.24,r+.24),(x+.45,r-.04)])
    wrap('Wrist lock','plate',[(-5.5,4.98),(-4.8,5.22),(-2.24,5.12),(-1.75,4.37)])
    wrap('Seal','crew',[(-4.1,5.32),(-3.3,5.3)])
    wrap('Cable ring','rubber',[(-2.19,4.61),(-1.31,4.4),(.33,3.72)])
    wrap('Bicep strap','rubber',[(-25.72,6.77),(-22.03,6.87)])
    wrap('Piping','crew',[(-23.48,6.94),(-22.53,6.96)])
    for j in range(8):
        a=tau*(j+.5)/8
        n=(0,cos(a),sin(a))
        panel('Cuff ratchet','rubber',add((-3.74,0,0),mul(n,5.08)),X,cross(n,X),1.36,1.34,.48,.16)
        beam('Rivet','edge',add((-3.73,0,0),mul(n,5.22)),add((-3.73,0,0),mul(n,5.42)),.32,None,6)
    for a in [-1.26,0.,1.34,2.43,3.3]:
        n=(0,cos(a),sin(a))
        u=unit(sub(X,mul(n,.095)))
        p=add((-16.32,0,0),mul(n,5.59));w=3.69 if a in (1.34,2.43) else 3.09
        dpad('Armor bed','rubber',p,u,n,12.21,w+1.18,1.28,.81)
        dpad('Cuirass','plate',add(p,mul(n,.61)),u,n,11.71,w,.75,.63)
        dpad('Inlay','weave',add(p,mul(n,.986)),u,n,9.21,w*.64,.19,.45)
        dpad('Stripe','crew',add(p,mul(n,1.091)),u,n,7.83,.49,.14,0)
    # Wrist instrument with a recessed telemetry panel and separate physical switches.
    n=(0,.30,.954);u=(1,-.03,-.09);v=unit(cross(n,u))
    p=(-9.4,1.77,5.45)
    def pad(name,mat,x,y,z,w,h,d,b=.32):
        q=add(add(p,mul(n,z)),add(mul(u,x),mul(v,y)))
        dpad(name,mat,q,u,n,w,h,d,b)
    pad('Instrument','rubber',0,0,0,8.36,7.41,1.87,.91)
    pad('Instrument','plate',0,0,.99,7.72,6.96,.72,.84)
    pad('Glass','rubber',0,0,1.4,6.77,5.82,.33,.61)
    pad('Status','light',-2.49,0,1.63,.29,3.96,.15,0)
    for j in range(5):
        pad('Meter','light' if j<3 else 'crew',-1.66+j*.71,-.9,1.63,.45,1.82 if j<3 else 1.04,.15,0)
    for s in (-1,1):
        pad('Tactile key','crew',1.91,s*3.43,1.1,1.3,.81,.72,.12)
        p1=add(add(p,mul(n,1.68)),add(mul(v,1.98),mul(u,1.59*s)))
        p2=add(add(p,mul(n,1.68)),mul(v,.74))
        line('light',p1,p2,.13,4)
        for j in range(3):pad('Tick','edge',-1.32+j*.57,s*2.49,1.66,.26,.25,.12,0)
    for j in range(3):
        x=-20.9+j*1.49
        panel('Heat sink','rubber',(x,-3.52,5.41),X,(0,.74,.65),.83,4.12,.53,.13)
        panel('Heat sink','edge',(x,-3.63,5.61),X,(0,.74,.65),.31,3.37,.33,0)
def generate():
    for pose in ('right','vertical','cradle','pair','box','load','cast','cup','point','ready'):glove(pose)
    sleeve(True)
    sleeve(False)
def triangles(parts):
    for label,material,pts,polys in parts:
        for f in polys:
            for j in range(1,len(f)-1):yield material,pts[f[0]],pts[f[j]],pts[f[j+1]]
def write():
    total=0
    for name,parts in library.items():
        lines=[]
        for m,a,b,c in triangles(parts):
            rgb=' '.join(map(str,PALETTE[m]))
            verts=' '.join(f'{v:.3f}'.rstrip('0').rstrip('.') if abs(v)>=.0005 else '0' for v in a+c+b)
            lines.append(f'{rgb} {verts}\n')
        (OUT/(name+'.tri')).write_bytes(''.join(lines).encode('ascii'))
        print(name,len(lines),len(set(m for _,m,*_ in parts)))
    for n in NAMES:
        rows=separate(n)
        (OUT/(n+'_frame.tri')).write_bytes(b'\n'.join(rows)+b'\n')
        total+=len(rows)
    print('26 naked receivers',total)
if __name__=='__main__':
    generate()
    write()



