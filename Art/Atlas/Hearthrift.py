"""Hearthrift. A breached crater with cooling channels cut into folded basalt."""
from Sculpt import *
import random
name='Hearthrift'
title='Hearthrift · copper caldera'
lamps=('FEC667','FC6430')
palette={k:(v,'basalt') for k,v in {
    'coal':'241D2D','iron':'392532','night':'211E31','ash':'59404D','dust':'65424A',
    'blade':'795253','lava':'BE3824','melt':'EA6026','crust':'461E25','brick':'76322A',
    'fume':'402C3C','shadow':'181828','ore':'61404B','garnet':'7F3434',
    'rind':'562A32','cool':'413143','tin':'483E4F','ember':'CB5330','sulfur':'CB7445'
}.items()}
# Sector samples align the opaque rim, stream beds and transparent surface.
count=96
rivers=[(-14,2),(-3,3),(10,2)]
stations=[0.,.047,.092,.134,.193,.25,.301,.36,.418,.46,.512,.566,.626,.688,.732,.788,.855,.924,1.]
def contour(j,t):
    a=tau*j/count
    bend=(.105*sin(8.7*t-1.17)+.048*sin(17.76*t+.79)+.098*sin(t*7.+a*2.4))*min(1.,t*6.+.32)
    angle=a+bend
    rim=174.-11.*cos(a)+11.*sin(3.*a+.63)+7.3*sin(6.*a-.45)+6.4*cos(11.*a)
    spurs=11.*sin(4.*a-1.16)+6.1*sin(8.*a)+4.12*cos(14.*a-.43)+2.8*sin(28.*a+.45)
    flare=4.4*sin(t*14.)+1.91*sin(t*31.)
    r=59.4+132.*t**1.14+.84*spurs+flare
    x=-12.+(.783*r)*cos(angle)
    y=-7.+(1.112*r)*sin(angle)+12.*t
    return V((x,y,rim*(1.-t)-19.*t))
def river(j,span,t):
    a=tau*j/count
    axis=norm((cos(a),.84*sin(a),.63))
    p=contour(j,t)
    w=1.32+.37*sin(11.8*t+a*4.)+.185*cos(32.*t+2.33*a)
    half=span*2.51*w*(1.+.44*t)
    tangent=norm((-.78*sin(a),1.19*cos(a),.13*sin(28.*t+a)))
    if j==rivers[1][0]:half*=1.19
    p.z-=7.48*(1.-t)
    inside=p-axis*(1.44+2.*t)
    return inside,tangent*half,axis*(-.98-.36*sin(a+t*18.)),axis

def make():
    g=Hull('hearthrift',palette);rng=random.Random(521)
    sheets=[]
    rings=[]
    # The inner shelf has a raised back and a sheer, torn front lip.
    inner=[V((-12+26.*cos(tau*j/count),-7+32.*sin(tau*j/count),146.)) for j in range(count)]
    wall=[]
    for j in range(count):
        q=contour(j,0)
        q=inner[j].lerp(q,.49);q.z=154.+7.*cos(9.*tau*j/count)
        wall.append(q)
    rings.extend([inner,wall])
    water={j:[] for j,s in rivers}
    for i,t in enumerate(stations):
        points=[]
        for idx in range(count):
            j=idx if idx<count//2 else idx-count
            p=contour(j,t)
            a=tau*j/count
            m=(1+sin(14.*a-.9)*.35)*(1.+t*.44)
            p+=V((m*rng.uniform(-2.9,2.9),m*rng.uniform(-2.3,2.3),rng.uniform(-1.77,1.77)))
            for k,width in rivers:
                if abs(j-k)<=width:
                    mid,side,bend,face=river(k,width,t)
                    u=(j-k)/width
                    p=mid+side*u+bend*(1.-u*u)
                elif abs(j-k)==width+1:
                    p.z+=3.6+1.7*sin(28.*t+j)
            points.append(p)
        for k,width in rivers:
            mid,side,bend,face=river(k,width,t)
            water[k].append((mid+face*.38,side,bend))
        rings.append(points)
    vertices=[p for ring in rings for p in ring]
    faces=[];colors=[]
    def push(c,a,b,d):
        faces.append((a,b,d));colors.append(c)
    # Explicit shared diagonals keep molten sheets a few centimetres above
    # the corresponding physical bed. The fallback always has a lit flow.
    for i in range(len(rings)-1):
        for index in range(count):
            k=i*count+index;n=i*count+(index+1)%count
            j=index if index<count//2 else index-count
            key=rng.choice(('coal','iron','ash','fume','ore','cool','night'))
            if i==0:key=rng.choice(('pulse','melt','ember'))
            elif i==1:key=rng.choice(('brick','crust','rind','garnet','melt'))
            else:
                layer=(cos(.96*j)+sin(.65*j-.2)>0 if i%4 else False)
                if layer:key=rng.choice(('coal','iron','night','fume'))
                if i in (3,7,11,15):key=rng.choice(('blade','dust','ash','ore'))
                for center,width in rivers:
                    d=abs(j+.5-center)
                    if d<width:key='pulse' if d<width-.6 or (i+index)%4!=2 else 'melt'
                    elif d<width+1:key=rng.choice(('crust','rind','garnet','brick'))
                    elif d<width+2:key=rng.choice(('rind','iron','garnet','fume'))
            push(key,k,n,n+count)
            push(key,k,n+count,k+count)
    for rank,(z,color) in enumerate([(146.,'pulse'),(-24.,'coal')]):
        origin=len(vertices);vertices.append(V((-12.,-7.,z)))
        for j in range(count):
            a=(len(rings)-1)*rank*count
            if rank==0:push(color,origin,a+(j+1)%count,a+j)
            else:push(color,origin,a+j,a+(j+1)%count)
    g.add(colors,vertices,faces)
    for j,w in rivers:
        sheets.append(Ribbon(2,j*.62,'FE400C',1.,water[j],cols=2*w))
    outcrops(g,rng)
    glass(g,rng)
    columns(g,rng)
    skyline(g,rng)
    # Reach above the foreground foundry walls without lifting the foot.
    # Use the same affine map for the channel beds and flowing surfaces.
    # The local origin sits 55 m above sea level to centre the rock bounds
    # in the fixed-point RailArt format. AtlasMotion restores that datum.
    grade=1.44
    g.points=[(x,y,z*grade-55.) for x,y,z in g.points]
    sheets.extend(plume())
    for tape in sheets:
        tape.rows=[tuple(V((x,y,z*grade-(55. if j==0 else 0.))) for j,(x,y,z) in enumerate(row))
                   for row in tape.rows]
    return [g],sorted(sheets,key=lambda sheet:sum(x[0][0] for x in sheet.rows)/len(sheet.rows))

def outcrops(g,rng):
    def mass(j,t,size,height,rim=False):
        p=contour(j,t)
        a=tau*j/count
        q=V((cos(a),sin(a),.0))
        p+=q*(size*.04)
        n=rng.choice((5,6,7));rings=[]
        angles=[tau*k/n+a+rng.uniform(-.12,.12) for k in range(n)]
        strata=[rng.uniform(.82,1.21) for k in range(n)]
        point=p-q*size*.69
        for v,scale,thrust in ((-.49,.89,-.3),(.07,1.,.4),(.6,.71,.37),(.91,.31,.2)):
            top=[]
            for k,b in enumerate(angles):
                r=size*strata[k]*scale
                rise=height*(v+rng.uniform(-.037,.057))
                top.append(point+V((cos(b)*r,sin(b)*r,rise))+q*(thrust*size))
            rings.append(top)
        def strataColor(k,m):
            if k==3:return rng.choice(('sulfur','brick','ember','blade')) if rim else rng.choice(('tin','dust','ore'))
            if k>=2 and rim:return rng.choice(('crust','garnet','brick','rind'))
            return rng.choice(('night','coal','iron','cool','fume','shadow','ash','tin'))
        g.loft(strataColor,rings)
    for j in (-34,-29,-22,-19,-9,4,6,15,20,27,31,38):
        mass(j,.019,rng.uniform(5.,10.),rng.uniform(11.,31.),True)
    for j,t,s,h in [(-24,.46,31,66),(-25,.77,39,71),(-19,.59,23,49),(-10,.68,12,31),
                     (5,.58,18,32),(17,.46,25,49),(23,.71,36,58),(30,.68,26,36),
                     (29,.18,14,41),(-21,.11,14,48)]:
        mass(j,t,s,h)
        for k in (-1,1):
            mass(j+1.5*k,t+.07,s*.51,h*.72)
    for j in (-21,-9,4,18):
        for i in range(4):
            mass(j+rng.uniform(-.36,.36),.164+.195*i,rng.uniform(4.,10.),rng.uniform(8.,18.))

def glass(g,rng):
    # A little dark clinker emerging through bright outflow, with a warm
    # rim along the upstream face. Follow the same descending channel.
    for j,w in rivers:
        for z in range(7):
            t=.032+z*.103+rng.uniform(.002,.044)
            mid,side,bend,axis=river(j,w,t)
            u=rng.choice((-.78,.78))+rng.uniform(-.14,.105)
            p=mid+side*u+bend*(1.-u*u)
            r=rng.uniform(1.31,3.29)
            color=lambda i,k:'coal' if i>=1 else ('brick' if k%2 else 'melt')
            g.disk(color,p,axis,[(-r*1.87,r),(.19,r*1.17),(.82*r,r*.74)],5)

def plume():
    tape=[]
    # Three-dimensional curved fronts, with different offsets to avoid
    # a uniform silhouette. The source lies just inside the front lip.
    for x,y,z,w,h,k in [(18,-5,126,63,101,1),(7,-27,132,45,87,2),(-9,24,137,48,80,3)]:
        rows=[]
        for j in range(7):
            t=j/6.
            rows.append(((x-7.*t+3.*sin(t*4.1+k),y+4.*t*t,z+t*h),
                         (-3.*t,w*(1.-.25*t),4.2*cos(t*8.+k)),(9.7-3.*t,0.,7.1)))
        tape.append(Ribbon(3,k*1.72,'FE560C',.93,rows,cols=10))
    for x,y,z,w,h,d,k in [(-15,-38,161,46,115,78,1),(-11,-1,158,91,131,75,2),
                          (-33,29,158,51,94,93,3),(-29,13,174,110,143,97,4)]:
        rows=[]
        for j in range(8):
            t=j/7.
            rows.append(((x-27*t*t,y+t*t*d+7.*sin(4.1*t+k),z+t*h),
                         (8.*sin(2.*t+k),w*(.55+.54*t),7.*t),(-15.,5.*cos(4.*t+k),11.*t)))
        tint=('251E2A','1D1422','3D262B','211B2A')[k-1]
        tape.append(Ribbon(1,k*2.31,tint,.91,rows,cols=8))
    for j,w in rivers:
        mid,side,bend,axis=river(j,w,.27)
        rows=[]
        for k in range(6):
            t=k/5
            rows.append((mid+axis*(1.4+8.*t)+V((4.*t,t*t*21.,47.*t)),
                         side*(.84+1.54*t),axis*(1.2+3.6*t)))
        tape.append(Ribbon(1,j*.42,'D17E65',.54,rows))
    return tape

def columns(g,rng):
    # Polygonal columns break off from the cooling flanks. Each touches the
    # parent slope below its knuckle, often exposing a rusty, glowing side.
    for j,t in [(-28,.44),(-21,.28),(-17,.63),(-9,.29),(3,.095),
                (5,.317),(4,.68),(14,.24),(17,.48),(21,.28)]:
        outward=norm((cos(tau*j/count),sin(tau*j/count),.37))
        across=norm(outward.cross(V((0,0,1))))
        for i in range(4):
            Q=contour(j,t)+across*(i-1.5)*3.3
            tip=Q+outward*(3.2+rng.uniform(-1.,3.))+V((0.,0.,rng.uniform(7.,19.)))
            foot=Q-outward*6.-V((0,0,16))
            r=rng.uniform(1.75,3.36)
            sets=[]
            for z,f in ((0.,1.17),(.91,.99),(1.,.78)):
                sets.append(ring(foot.lerp(tip,z),norm(outward*.39+V((0,0,1))),r*f,6,.23))
            def heat(b,k):
                if b==2:return rng.choice(('dust','ash','blade'))
                if b==1:return 'ore' if i%3 else 'garnet'
                return rng.choice(('iron','fume','night','coal','crust','tin'))
            g.loft(heat,sets)

def skyline(g,rng):
    # Outlying caldera walls behind the foreground cone. Their peaks and
    # bases sit in different depth planes as the viewer traverses the city.
    for s in (-1,1):
        for j in range(7):
            x=-86.+rng.uniform(-37.,34.)
            y=(98.+j*18.)*s
            height=122.-5.5*j+32.*sin(4.6*j+s)+rng.uniform(4.,37.)
            w=27.+rng.uniform(-4.,5.)
            rings=[]
            for t,r in [(-.21,1.31),(.51,1.),(.81,.64),(1.,.26)]:
                row=[]
                for k in range(7):
                    a=tau*k/7+j*.71
                    q=w*r*rng.uniform(.82,1.17)
                    row.append((x+q*2.46*cos(a)+17.*t,y+q*sin(a)+s*(6.*t),height*(t+rng.uniform(-.07,.039))))
                rings.append(row)
            def bedrock(i,k):
                if i==3:return 'ash'
                return rng.choice(('iron','tin','fume','cool','coal','night'))
            g.loft(bedrock,rings)
