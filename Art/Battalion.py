"""Battalion. Original modular enemy foundry. Never edits the installed models."""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'


TYPES=(7,9,10,15,16,18,19)
NAMES=dict(zip(TYPES,('sentinel','harvester','mender','bastion','scorpion','sapper','monk')))
SCALE=dict(zip(TYPES,(1.1,.98,1.,1.24,1.12,1.,1.07)))
BASE=dict(zip(TYPES,('warden','reaper','medic','bastion','scorpion','sapper','monk')))
SLOT=('thigh','upper','torso','head','shin','foot','hand')
LABELS=('near','mid','far')
ROLE={7:('bc382c','ff3c15','ffb040'),9:('6751b7','ff35aa','d9abea'),
      10:('32a080','46ffe1','f9f3db'),15:('244d83','54cbff','efaa46'),
      16:('b5bb31','ff352f','6e962b'),18:('e36b28','ff2b18','f6ce54'),19:('8f3054','6ad1ff','edb255')}
palette=dict(ink='0b121f',carbon='29374b',steel='859baf',ivory='e6e5d9')
def tint(t):palette.update(zip(('paint','eye','trim'),ROLE[t]))
def asset(t,n,k):return 'batt_'+NAMES[t]+'_'+LABELS[n]+'_'+k
BEND={7:47,9:61,10:62,15:25,16:48,18:59,19:67}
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
def screw(p,r,axis=X):
    hub('ink',p,r,r*.49,8,axis,'Captive flange')
    hub('steel',add(p,mul(axis,.25*r)),r*.61,r*.34,6,axis,'Hex socket')
def bridge(mat,s,x,d,p,label='Yoke',shrink=.91):
    plate(mat,x,d,[(s*a,b) for a,b in p],label,shrink)
def skew(mat,x,y,z,w,h,d,a,label='Cut'):
    loft(label,mat,[[(x+i*d/2,y+u*cos(a)-v*sin(a),z+v*cos(a)+u*sin(a)) for u,v in
          [(-w/2,-h/2),(w/2,-h/2),(w/2,h/2),(-w/2,h/2)]] for i in sides])
def hinge(y,x,z,r,d,near):
    hub('ink',(x,y,z),r,d,10 if near else 6,Y,'Hinge')
    if near:
        for s in sides:
            hub('steel',(x,y+s*d*.48,z),r*.74,2,8,Y,'Trunnion')
            hub('carbon',(x,y+s*(d*.5+1),z),r*.46,1.5,6,Y,'Key')
def lower(t,n):
    w=(19,17,25)[t]
    part('thigh')
    stack('ink',[(1,0,0,18,w,5),(-30,0,0,16,w-4,4),(-40,0,0,15,w-3,5)],'Femur')
    if n==2:box('paint',8,0,-16,7,w-3,17,'Thigh shield')
    if n<2:
        stack('carbon',[(-6,0,0,22,w+2,4),(-12,1,0,24,w+1,4),(-28,2,0,16,w-1,5)],'Quadriceps')
        face('paint',11,0,-17,6,w-3,18,4,'Thigh shield')
        if n==0:
            for s in sides:
                beam('steel',(-8,s*(w*.5-1),-9),(-4,s*(w*.5-2),-37),2.7,2,7)
                box('ink',10,s*(w*.5-2),-14,5,2,11,'Side rail')
            for j in range(3):box('ink',14.3,0,-21+j*4,1.5,w-8,1.5,'Joint gate')
    part('shin')
    stack('carbon',[(0,0,0,17,w-1,4),(-17,-1,0,21,w+2,4),(-42,0,0,15,w-4,4)],'Tibia')
    stack('paint',[(-7,4,0,18,w,4),(-15,6,0,16,w+1,4),(-34,6,0,10,w-4,4)],'Greave')
    if n<2:
        hinge(0,0,0,9,w+2,n==0)
        face('ink',8,0,-.75,10,w,15,4,'Knee pad')
        face('paint',12,0,-1,5,w-5,10,2,'Knee lock')
        if n==0:
            face('ink',13,0,-20,4,w-8,16,3,'Shin insert')
            for i in range(3):skew('steel',15.25,0,-25+5*i,w-11,2,1.5,.15,'Shin vents')
            for s in sides:
                beam('steel',(-7,s*(w/2-3),-5),(-7,s*(w/2-3),-38),2.5,n=7)
                band('ink',s*(w/2),3.7,[(-9,-15),(-8,-24),(-3,-31),(2,-18)],'Calf wing')
            box('ivory',14.8,0,-1,2,w-9,2,'Patella glint')
            if t==0:band('paint',0,8,[(-9,-25),(-17,-10),(-5,-14)],'Running spur')
            if t==2:
                for j in range(2):box('steel',-4,0,-16-8*j,12,29,4,'Armored collar')
    part('foot')
    length=(35,31,41)[t]
    toe=length-12
    crown('ink',length*.5-12,0,-6,length,w+2,8,4,'Tread')
    if n==2:
        box('paint',toe-3,0,-3,8,w-2,7,'Toe plate')
        return
    spine('carbon',[(-11,w*.42,-6,6,2,2),(4,w*.5,-6,9,2,3),(toe-2,w*.5,-7,.4,2,2)],'Instep')
    face('paint',toe-5,0,-3,12,w-1,8,2,'Toe plate')
    if n==0:
        hinge(0,0,0,6.7,w+1,False)
        for s in sides:
            face('steel',toe-3,s*w*.23,-4,10,w*.4,7,2,'Articulated toe')
            box('ink',toe+2,s*w*.23,-5.5,1.3,w*.33,1.2,'Toe notch')
            box('paint',-8,s*w*.44,0,9,6,9,'Heel block')
            for j in range(4):box('steel',-7+7*j,s*(w*.5+1),-8,3.6,1,3,'Sole lug')
        for j in range(3):box('ink',6+4*j,0,3-j*1.79,2,w-3,7.8,'Boot fold')
def low_merge(t,n):
    # Bake elbow offsets into the medium and distant rigs. Original pivots
    # remain the hip and shoulder. All motion is then carried by just 5 parts.
    models['torso']+=posed(models.pop('head'),(1,0,67))
    models['upper']+=posed(models.pop('hand'),(0,0,-29),(BEND[t],0,0))
    a=24.47
    knee=spin_euler((0,0,-40),(a,0,0))
    models['thigh']=posed(models['thigh'],A,(a,0,0))+posed(models.pop('shin'),knee,(-23.24,0,0))+posed(models.pop('foot'),(0,0,-75))
    for key in ('torso','upper','thigh'):
        def color(m):
            if n==1:return {'carbon':'ink','ivory':'steel','trim':'steel'}.get(m,m)
            if key=='thigh':return 'paint' if m=='paint' else 'carbon'
            if key=='upper':return 'paint' if m in ('paint','eye') else 'ink'
            return 'paint' if m=='trim' else m if m in ('paint','eye') else 'ink'
        models[key]=[(k,color(m),v,f) for k,m,v,f in models[key]]
def build():
    models.clear()
    for t in TYPES:
        for n in (0,1,2):
            part('torso');torso(t,n)
            part('head');head(t,n)
            legs(t,n)
            part('upper');upper(t,n)
            part('hand');hand(t,n)
            limit(n)
            if n:low_merge(t,n)
            for key in SLOT[:3 if n else 7]:models[asset(t,n,key)]=models.pop(key)
def write():
    OUT.mkdir(parents=True,exist_ok=True)
    for t in TYPES:
        tint(t)
        for n in (0,1,2):
            total=count=0
            sizes=[]
            for k in SLOT[:3 if n else 7]:
                key=asset(t,n,k)
                lines=[]
                colors=set()
                mult=1 if k in ('torso','head') else 2
                for mat,a,b,c in tris(models[key]):
                    col=' '.join(map(str,bytes.fromhex(palette[mat])))
                    colors.add(col)
                    text=' '.join('0' if abs(q)<.0005 else f'{q:.3f}'.rstrip('0').rstrip('.') for q in a+b+c)
                    lines.append(f'{col} {text}\n')
                (OUT/(key+'.tri')).write_bytes(''.join(lines).encode('ascii'))
                total+=mult*len(lines)
                count+=mult*len(colors)
                sizes.append((k,len(lines),len(colors)))
            print(NAMES[t],LABELS[n],total,count)



def heavy(t):return t in (7,15)
def mount(k):
    global current
    current=models[k]
def limit(n):
    for key in list(SLOT):
        def remap(m):
            if n:return m
            if key in ('foot','shin','thigh'):
                return dict(carbon='ink',ivory='steel',trim='paint',eye='paint').get(m,m)
            if key=='hand':return dict(carbon='ink',ivory='steel',trim='paint').get(m,m)
            if key=='upper':return dict(carbon='ink',ivory='steel',eye='trim').get(m,m)
            return m
        models[key]=[(label,remap(m),v,f)for label,m,v,f in models[key]]
def legs(t,n):
    lower(2 if heavy(t)else 1 if t in (10,19)else 0,n)
    if n==2:return
    mount('shin')
    if heavy(t):
        plate('paint',14.68,5,[(-12,-4),(-14,6),(14,6),(12,-4),(0,-10)],'Bumper')
        for j in range(3):skew('ink',17.23,6*(j-1),0,3,8.4,.96,-.28,'Safety mark')
    elif t==10:
        box('steel',15,0,-1,2.34,11.4,11)
        box('ink',16.1,0,-2,1.26,7.2,2.57)
        box('ink',16.16,0,-2,1.29,2.52,7.81)
    elif t==19:
        plate('paint',14,4,[(0,7),(-7,1),(0,-13),(7,1)],'Votive')
    else:
        for s in sides:
            band('paint',10*s,4.6,[(-5,0),(-21,11),(-7,-20),(4,-12)],'Spur')
    if n==0:
        for s in sides:
            screw((0,s*11,0),3.51,(0,s,0))
            box('steel',-11,3*s,-14,2.7,3,14,'Flex')
        mount('foot')
        if t in (9,16):
            for s in sides:beam('steel',(19,5*s,-4),(27,6*s,-8),4.12,1.02,6,'Rake')
        mount('thigh')
        for s in sides:
            beam('ink',(-7,6*s,-10),(-12,5*s,-32),2.82,1.65,6,'Tendon')
            screw((8,s*(11 if heavy(t)else 8),-18),2.66,(0,s,0))
def armor(t,n):
    if t==7:
        for s in sides:
            bridge('paint',s,-17,22,[(10,14),(30,25),(35,66),(25,77),(19,72)],'Crane post')
            bridge('trim',s,-8,8,[(19,61),(33,59),(33,66),(21,69)],'Safety tab')
            if n<2:
                hub('steel',(-19,s*26,69),6.1,25,8,Z)
                hub('ink',(-19,s*26,82),5.1,4,8,Z)
                beam('ink',(-18,s*16,38),(-34,s*17,63),4,5,8)
    if t==9:
        for s in sides:
            bridge('paint',s,-19.8,10,[(12,36),(31,43),(46,94),(27,75)],'Wing shear')
            bridge('trim',s,-15.8,3.7,[(28,58),(44,91),(33,76)],'Wing bevel')
            if n<2:
                for j in range(3):
                    bridge('ink',s,-14,4,[(17,45+7*j),(36,57+8*j),(33,49+8*j)],'Louvre')
                hub('steel',(-19,s*22,44),8.82,16,10,X)
    if t==10:
        for s in sides:
            bridge('ivory',s,-20,11,[(10,31),(36,56),(55,88),(31,85),(13,67)],'Triage canopy')
            bridge('paint',s,-16,8,[(19,62),(29,78),(48,84),(28,60)],'Reflector')
            if n<2:
                for j in range(3):
                    bridge('steel',s,-24,8,[(22,45+8*j),(50,52+8*j),(61,62+8*j),(28,56+8*j)],'Feather')
                hub('ink',(-24,s*14,49),7.81,54,9,Z)
                hub('paint',(-24,s*14,65),8.51,14,9,Z)
                hub('steel',(-24,s*14,76),6.81,6.34,9,Z)
            if n==0:
                for j in range(3):skew('eye',-11.4,s*(28+5*j),66+5*j,2.72,9.62,2,-s*.54,'Feather lamp')
    if t==15:
        side('ink',-21,0,47,26,59,55,8 if n<2 else 0,'Ballast')
        for s in sides:
            side('paint',-22,s*23,62,22,20.48,32,4 if n<2 else 0,'Shield bank')
            box('trim',-12,s*25,68,5,13,6)
            if n<2:
                box('steel',-33,s*21,54,6,16,31)
                for j in range(4):box('ink',-36,s*21,44+j*6,2,11,3,'Exhaust')
    if t==16:
        # Arched segmented tail rising clear behind the face.
        path=[(-10,0,15),(-45,0,28),(-60,0,69),(-43,0,99),(-14,0,113),(10,0,109)]
        for j,(a,b) in enumerate(zip(path,path[1:])):
            beam('paint',a,b,10,7,5 if n else 8,'Chitin')
            if n<2:beam('ink',add(a,mul(sub(b,a),.037)),add(a,mul(sub(b,a),.32)),10.31,9,6,'Collar')
            if not n:
                for s in sides:hub('steel',add(a,(0,s*8.2,0)),4.71,2.4,7,Y)
        beam('ink',(6,0,111),(23,0,99),9.2,1,6,'Stinger')
        if n<2:beam('eye',(11,0,106),(24,0,98),4.5,.88,6)
    if t==18:
        for s in sides:
            a=(-20,16*s,26);b=(-25,25*s,86)
            beam('paint',a,b,11.2,12.3,6 if n else 11,'Depth charge')
            beam('ink',b,(-26,s*27,100),11.61,3.26,6,'Probe')
            if n<2:
                for h in (.18,.74):
                    beam('steel',add(a,mul(sub(b,a),h)),add(a,mul(sub(b,a),h+.12)),12.6,12.9,8,'Belt')
                beam('trim',(-25,s*25,84),(-25.3,s*25.4,88),12.61,12.62,8)
            if not n:
                for k in range(3):
                    hub('ink',(-26,s*22,36+13*k),7.45,20,9)
                    hub('steel',(-36,s*22,36+13*k),4.81,2.61,8)
                box('eye',-13.41,24*s,77,2.8,4.26,8)
    if t==19:
        rim('trim',(-17,0,77),38,5.9,5,10 if n==2 else 16 if n else 28)
        if n<2:
            rim('ink',(-21,0,77),33.1,3.7,7,16)
            for j in range(9):
                a=.35*j+.17
                hub('paint',(-17,36*cos(a),77+36*sin(a)),4.01,8,6)
        if not n:
            for j in range(9):
                a=.35*j+.17
                hub('eye',(-12.9,36*cos(a),77+36*sin(a)),1.94,2,6)
        for s in sides:
            bridge('paint',s,-16,12,[(8,9),(27,6),(32,-41),(13,-16)],'Hem')
            if n<2:bridge('trim',s,-9,2,[(26,1),(30,-37),(27,-32),(23,-2)],'Piping')
def torso(t,n):
    h=heavy(t)
    w=61 if h else 50 if t in (16,18) else 43
    if n==2:
        box('ink',0,0,31,34,w,70,'Chest')
        box('paint',12,0,44,17,w+5,24,'Vest')
        box('ink',0,0,0,24,46,16,'Hip')
    else:
        stack('ink',[(-5,0,0,28,38,6),(19,-2,0,29,w*.8,7),(44,0,0,42,w,7),(60,0,0,28,w-2,7)],'Trunk')
        face('carbon',0,0,3,30,48,21,7,'Hip')
        side('steel',-6,0,52.63,24,74,14,5,'Crossbar')
        hub('ink',(0,0,61),12.8,21,10,Z)
        for s in sides:
            bridge('paint',s,15,17,[(0,39),(4,54),(w/2,59),(w/2+1,43),(7,33)],'Collar')
            bridge('trim',s,23,3,[(3,46),(5,51),(w/2-1,57),(w/2-2,52)],'Inlay')
            if not n:
                beam('steel',(2,s*19,8),(-5,s*22,41),3.12,4.31,7,'Piston')
                beam('paint',(2,s*19,9),(-1,s*19.5,22),4.21,4.11,7,'Sleeve')
                face('carbon',1,17*s,9,33,13,18,4,'Cell')
                for j in range(2):face('steel',17.51,s*17,7+j*5,2,8,2,0,'Life')
                for j in range(3):bridge('steel',s,12.23,11,[(2,13+j*6),(20,17+j*6),(19,21+j*6),(2,17+j*6)],'Rib')
                for y,z in ((7,40),(19,46)):screw((23.6,y*s,z),1.68)
        face('paint',16,0,5,5,17,10,2)
        if not n:
            for j in range(3):box('ink',18.41,-4+j*4,5,1.51,2.31,6)
            for j in range(4):hub('steel',(0,0,55+3*j),13.64,1.78,12,Z)
            face('ink',-19,0,31,13.52,26,41,6,'Drive')
            for j in range(5):face('steel',-25.61,0,19+6*j,2,19,2.58)
    armor(t,n)
    # Combat identifier below the targeting plane.
    if t==10:
        face('ivory',23,0,39,9,24,25,4 if n<2 else 0,'Surgical tile')
        box('paint',28,0,39,1.7,18,6)
        box('paint',28.21,0,39,1.78,6,18)
    elif t in (7,15):
        face('ink',23,0,37,10,25,28,5 if n<2 else 0,'Lock')
        for s in sides:
            bridge('trim',s,28.2,2,[(0,32),(10,42),(10,36),(0,26)],'Chevron')
            if n<2:box('eye',28.5,s*6,44,2.24,7,2.82)
    else:
        hub('ink',(22,0,39),11.31,9,6 if n else 14)
        hub('eye',(26,0,39),6.34,3.19,5 if n else 12)
        if not n:
            rim('trim',(26,0,39),10.44,1.92,3.83,16)
            for j in range(6):
                a=tau*j/6
                hub('steel',(28.23,8.89*cos(a),39+8.89*sin(a)),1.12,1.42,5)


def head(t,n):
    w=36 if heavy(t)else 28
    if n==2:box('ink',0,0,12,33.21,w-.41,30,'Mask')
    else:
        stack('carbon',[(-2,1,0,21,w*.65,5),(9,1,0,28,w,6),(23,-1,0,28,w+3,6),(29,-3,0,18,w*.8,4)],'Helmet')
        face('ink',12,0,12,10,w,19,5,'Glass')
        for s in sides:
            hub('steel',(-2,s*w*.45,12),8.42,7.6,8,Y)
            if not n:
                hub('ink',(-2,s*(w*.5+3),12),6.71,3.62,10,Y)
                hub('trim',(-2,s*(w*.5+5),12),4.3,1.82,9,Y)
                screw((-2,s*(w*.5+6),12),2.36,(0,s,0))
                beam('steel',(13,7*s,2),(-1,s*(w*.5+1),8),2.41,2.31,7,'Breather')
        if not n:
            face('paint',13,0,1,8.14,14.32,9.11,3)
            for j in range(3):box('ink',17.21,-4+j*4,1,1.21,2.16,5.71)
            face('steel',-12,0,14,9,w*.82,16,4)
            for j in range(3):box('ink',-16.57,0,9+5*j,1.88,15,2.77)
    for s in sides:
        if t==7:
            bridge('trim',s,-6,13,[(11,18),(26,21),(31,45),(19,32)],'Breaker horn')
            if n<2:bridge('paint',s,1,5,[(13,23),(24,35),(25,24)],'Horn ferrule')
        if t==9:
            bridge('paint',s,0,21,[(2,26),(29,37),(14,1),(7,-4)],'Hood')
            bridge('paint',s,11.3,12,[(1,24),(19,29),(20,23),(4,17)],'Raptor')
        if t==10:
            hub('ivory',(0,14*s,17),9.59,11.67,6 if n else 12,Y)
            if not n:
                hub('paint',(0,19*s,17),6.38,5.17,11,Y)
                hub('eye',(0,21.81*s,17),3.23,1.42,9,Y)
        if t==15:
            bridge('paint',s,8.39,18,[(14,6),(14,21),(22,35),(24,-1)],'Tower cheek')
            if n<2:box('trim',17.61,17*s,12,2.31,4,11)
        if t==16:
            bridge('paint',s,5,17,[(8,13),(17,15),(21,4),(7,-9)],'Jaw')
            if n<2:
                beam('trim',(-7,10*s,23),(7,29*s,40),2.53,.81,6,'Feeler')
                beam('ivory',(13,12*s,3),(25,8*s,-3),3.32,.93,6,'Tusk')
        if t==18:
            hub('ink',(9,s*12,4),6,16,6 if n else 10)
            if n<2:
                hub('trim',(18,s*12,4),5.81,4,8)
                hub('steel',(20,s*12,4),3.82,2.11,7)
    if t==19:
        hub('paint',(0,0,24),20.1,5,8 if n else 18,Z)
        beam('trim',(0,0,26),(0,0,38),18.81,3.54,6 if n else 16,'Cowl')
        plate('eye',17.36,2.83,[(0,3),(-5,12),(0,21),(5,12)],'Lens')
        if not n:
            rim('trim',(16.96,0,12),9.21,1.26,2.41,16)
            hub('ink',(18.42,0,12),2.01,1.24,6)
    elif t in (10,15,18):
        side('ivory'if t==10 else 'paint',0,0,24.6,34,w+5,10,3 if n<2 else 0,'Helmet')
        if t==10:
            box('paint',16.87,0,24,2.42,11,2.63)
            box('paint',17.14,0,24,2.14,3.21,9.13)
        if t==15:
            for y in (-10,0,10):box('paint',2,y,30,22,6,8,'Merlon')
        if t==18:
            hub('trim',(1,0,29),15,4,8,Z)
            hub('steel',(0,0,30.67),10,6,8,Z)
        box('eye',17.62,0,12,3.93,w*.74,4.65,'Sight')
        if n<2:
            for j in range(-1,2):box('steel',19.27,j*w*.21,12,1.61,1.55,7)
    else:
        if t!=9:face('paint',1,0,23,31,w,11,4 if n!=2 else 0,'Brow')
        if t==7:
            hub('eye',(17,0,12),7.87,4.33,8 if n else 14)
            if n<2:rim('ink',(18.47,0,12),9.18,2.11,3.18,14)
            if not n:hub('trim',(19.14,0,12),3.82,1.43,8)
        else:
            for s in sides:
                bridge('eye',s,17.71,3.74,[(1,11),(14,18),(12,11),(2,8)],'Sight')
                if n<2 and t==16:
                    hub('eye',(16.81,s*5,18),2.41,3.98,7)
            if t==9:plate('steel',19,5,[(-3,13),(3,13),(0,-6)],'Bill')
def upper(t,n):
    width=29 if heavy(t)else 22
    if n==2:
        box('ink',0,0,-13,15,18,36)
        box('paint',0,0,0,25,width,21)
    else:
        beam('ink',O,(0,0,-29),9,8,8)
        hinge(0,0,-29,7.67,16,not n)
        side('paint',0,0,0,28,width,24,6,'Deltoid')
        if not n:
            face('steel',11.39,0,0,6,width-4,17,4)
            face('ink',14,0,0,3,width-8,12,3)
            for j in range(3):skew('trim',15.74,4*(j-1),0,2,7,1.17,-.32)
            for s in sides:
                beam('steel',(4,7*s,-8),(1,7*s,-27),2.21,1.8,7)
                hub('ink',(-2,s*.49*width,1),9.14,4.91,10,Y)
                hub('steel',(-2,s*(.5*width+2),1),7.21,2.34,10,Y)
                screw((-2,s*(.5*width+3),1),3.11,(0,s,0))
            for z in (-14,-18,-22):hub('paint',(0,0,z),9.21,2.61,8,Z)
    if t==7:
        side('trim',0,0,9,26,31,8,2 if n<2 else 0,'Impact ridge')
        if n<2:
            for y in (-8,0,8):beam('steel',(-4,y,10),(-5,y,20),4.43,1.3,6,'Stud')
    if t==9:
        band('paint',0,19,[(12,10),(-26,22),(-13,1)],'Hook')
        if n<2:band('trim',0,21,[(-8,10),(-25,20),(-12,8)],'Blade')
    if t==10:
        bridge('ivory',1,0,23,[(-12,4),(-10,12),(8,13),(13,7)],'Wing cuff')
    if t==15:box('trim',0,0,10,31,30.4,5,'Shoulder mantle')
    if t==16:band('paint',0,16,[(14,0),(-14,17),(-3,-18)],'Spur')
    if t==18:
        hub('paint',(0,0,6),13.83,16,6 if n else 11,Y)
        if n<2:
            for s in sides:box('trim',0,s*9,10,17,3,8)
    if t==19:
        hub('trim',(0,0,7),14,5,6 if n else 12,Z)
        if n<2:beam('paint',(0,0,9),(-6,0,19),10.63,3.44,7)
def hand(t,n):
    if n==2:box('ink',0,0,-15,15.19,15,37)
    else:
        hinge(0,0,0,8.77,18,not n)
        beam('ink',O,(0,0,-31),7.31,9.87,7)
        if not n:
            for s in sides:
                beam('steel',(-1,7*s,-6),(1,7*s,-24),2.73,2.31,7)
            for z in (-7,-10,-13):hub('steel',(0,0,z),8.65,1.74,8,Z)
    if t==7:
        hub('paint',(0,0,-29),16,35,6 if n else 12,Z,'Pile driver')
        box('ink',0,0,-48,27,27,9)
        if n<2:
            for z in (-19,-39,-49):hub('steel',(0,0,z),17,4,9,Z)
            hub('eye',(0,0,-53),12.11,3.14,10,Z)
        if not n:
            for k in range(8):
                a=k*tau/8
                hub('ink',(15*cos(a),15*sin(a),-31),2.81,22,6,Z)
                hub('steel',(15*cos(a),15*sin(a),-42),3.61,8,6,Z)
            rim('ink',(0,0,-54),9,2.01,2.4,15,2)
    if t in (9,16):
        side('paint',0,0,-22,22,18.43,29,5 if n<2 else 0)
        if t==9:
            band('steel',0,7,[(6,-15),(21,-18),(29,-46),(20,-61),(16,-39)],'Sickle')
            hub('ink',(0,0,-41),8.68,31,6 if n else 10,Z)
            if n<2:
                hub('eye',(0,0,-56.21),6.16,3.72,8,Z)
                if not n:
                    for z in (-30,-36,-42,-48):hub('steel',(0,0,z),9.26,2.12,10,Z)
                    band('ink',0,9,[(9,-20),(18,-23),(21,-37)],'Blade heel')
        else:
            for s in sides:
                bridge('paint',s,1,13.62,[(3,-23),(20,-39),(12,-44),(1,-32)],'Claw')
                bridge('paint',s,1,11,[(20,-39),(8,-61),(10,-42)],'Hook')
                if n<2:
                    beam('steel',(0,s*12,-36),(0,s*8,-57),4.22,.83,6,'Serration')
                    hub('ink',(0,10*s,-33),6.14,15,8)
                    hub('eye',(8,10*s,-33),3.21,3,6)
    if t==10:
        hub('steel',(0,0,-28),12.61,24,7 if n else 12,Z)
        for s in sides:
            beam('paint',(0,8*s,-25),(0,s*13,-47),3.81,2.7,6,'Tine')
            if n<2:beam('eye',(0,s*13,-47),(0,7*s,-53),3.22,1.03,6)
        if n<2:
            hub('ink',(0,0,-40),9.34,6,9,Z)
            hub('eye',(0,0,-43),6.72,4.23,9,Z)
        if not n:
            for z in (-22,-27,-32):hub('paint',(0,0,z),13.86,2.11,12,Z)
    if t==15:
        face('paint',10,0,-26,16,40,72,8 if n<2 else 0,'Blast door')
        face('ink',18,0,-24,4,33,51,5 if n<2 else 0)
        for s in sides:bridge('paint',s,20,5,[(0,-47),(16,-29),(16,-17),(0,-35)],'Rampart')
        if n<2:
            for s in sides:
                box('steel',18,17*s,-20,4.87,4,49,'Piston')
                face('eye',20.6,7*s,-8,2,11,4)
            if not n:
                for z in (-13,-20,-27):face('steel',20.35,0,z,1.92,18,3)
                for y in (-13,0,13):
                    for z in (3,-56):screw((18.07,y,z),2.51)
    if t==18:
        hub('paint',(0,0,-32),14.76,46,6 if n else 12,Z)
        hub('ink',(0,0,-58),16.51,9,6 if n else 12,Z)
        if n<2:
            hub('eye',(0,0,-62),11.65,3.84,8,Z)
            hub('ink',(0,0,-64),6.12,2.12,8,Z)
            for z in (-17,-39,-53):hub('steel',(0,0,z),15.32,3.22,8,Z)
        if not n:
            for j in range(6):
                a=j*tau/6
                beam('ink',(14.7*cos(a),14.7*sin(a),-22),(14.7*cos(a),14.7*sin(a),-47),1.92,n=6)
    if t==19:
        side('paint',0,0,-23,18,17,24,3 if n<2 else 0)
        box('steel',0,0,-36,10,21,16,'Palm')
        for j in range(3):
            y=7*(j-1)
            beam('steel',(0,y,-39),(2,y,-55+abs(j-1)*4),3.32,2.51,5,'Finger')
            if n<2:hub('ink',(1,y,-46),3.69,4.83,7,Y)
        if n<2:
            hub('eye',(6,0,-35),6.49,4,9)
            beam('steel',(-4,8,-35),(-6,14,-43),3.32,2.26,6)
        if not n:
            for j in range(8):
                a=tau*j/8
                hub('steel',(9*cos(a),9*sin(a),-22),3.12,5.4,6,Z)
O=A
if __name__=='__main__':build();write()

