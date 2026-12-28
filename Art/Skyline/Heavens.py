"""A fractured moon with an engraved regolith, lantern city and high chart."""
import random
from math import sin,cos,radians,pi,tau,sqrt,atan2,hypot
from mathutils import Vector as V
from Craft import Plate
from Instruments import annulus,polar,rosette

def moon():
    g=Plate('moon')
    # Meridian contours run along the terminator. The night side is one
    # continuous curve with real inset calderas and glints cut from its rim.
    from mathutils import Matrix
    rot=Matrix.Rotation(radians(29),3,'X')
    m=22
    cols=(5,6,3,21,3,6,5)
    n=sum(cols)
    def surface(u,t,r=3180):
        return rot@V((-r*sin(u)*sin(t),-r*cos(u)*sin(t),r*cos(t)))
    def bands(t):
        return (0,.66+.027*sin(t*16)+.069*sin(7*t),1.053+.087*sin(4*t)+.04*sin(13*t+.6),
                1.306+.067*sin(3*t)+.042*sin(12*t),5.01+.08*sin(5*t),5.18+.05*sin(7*t),5.72+.03*sin(t*9),tau)
    faces=[];swatches=[]
    for j in range(m+1):
        t=pi*(j+.09)/(m+.18)
        bounds=bands(t)
        assert all(b>a for a,b in zip(bounds,bounds[1:]))
        for i,k in enumerate(cols):
            for l in range(k):
                u=bounds[i]+(bounds[i+1]-bounds[i])*l/k
                g.points.append(tuple(surface(u,t)))
    for j in range(m):
        index=0
        for k,c in zip(cols,('scar','earth','ash','shadow','ash','earth','scar')):
            for i in range(k):
                a=j*n+index;b=j*n+(index+1)%n
                faces.append((a,b,b+n,a+n));swatches.append(c)
                index+=1
    faces.extend([tuple(reversed(range(n))),tuple(range(m*n,(m+1)*n))])
    swatches+=['shadow','earth']
    g.names.extend(['shadow','earth','scar','ash'])
    g.faces.extend(faces);g.indices.extend(g.names.index(c) for c in swatches)
    def basin(u,t,r,deep,glint,n=10):
        p=surface(u,t,1.)
        a=p.orthogonal().normalized()
        b=p.cross(a)
        def loop(s,h):
            ring=[]
            for i in range(n):
                q=tau*i/n
                radius=s*r*(1+.052*sin(3*q+t)+.075*cos(4*q+u))
                ring.append((p+radius*(a*cos(q)+b*sin(q))).normalized()*(3180+h))
            return ring
        cap=[loop(.96,-66),loop(1.,22),loop(.79,39)]
        if r>.09:cap.append(loop(.38,35))
        g.loft(deep,cap)
        # Only a sunward arc is bright. The physical canted rim never
        # requires a second texture or a transparent decal.
        rings=list(zip(loop(1.,11),loop(1.12,18),loop(1.08,54),loop(.87,51)))
        rings=rings[n//2:]+rings[:n//2]
        g.loft(glint,rings[:n//2+2])
    for u,t,r in [(.36,.49,.12),(.83,.92,.189),(.93,1.23,.057),(.36,1.37,.063),
                  (.57,1.89,.151),(.66,2.06,.064),(.98,1.69,.078),(.73,2.68,.126),
                  (1.31,1.11,.09),(1.80,1.46,.153),(2.36,1.63,.095),(1.81,1.91,.044),
                  (1.59,2.53,.099),(2.24,.78,.167),(2.03,.94,.04),(1.94,1.59,.041)]:
        basin(u,t,r,'earth' if u<.59 else 'shadow','ash' if u>1.3 else 'mist' if u<.59 else 'scar',14 if r>.13 else 9)
    # Fine sloping traces appear as topographic arcs on the lit face.
    for j in range(9):
        t=.73+j*.19
        end=.8+.195*cos(6*t)
        pts=[surface(.05+end*i/7,t+.057*sin(i/4+j),3200) for i in range(8)]
        g.path('earth' if j%3 else 'scar',pts,10,3)
    # Broken corona along the lit side. Three long tapering slivers are
    # interleaved with mineral fragments and a single orbital yoke.
    for a,b,w in [(122,185,(23,113)),(188,232,(140,214)),(236,303,(206,48)),(309,341,(63,13))]:
        annulus(g,'plume',3320,-87,w,116,a,b,max(7,int((b-a)/4)))
    for a,b,r in [(106,172,3504),(197,223,3810),(239,277,3635),(282,301,3511),(318,354,3726)]:
        annulus(g,'mist',r,96,43,64,a,b,14)
    rng=random.Random(40171)
    for i in range(37):
        t=rng.uniform(130,321)
        r=rng.uniform(3520,4090)
        s=rng.uniform(39,89)
        annulus(g,'mist' if i%5 else 'plume',r,rng.uniform(-590,310),(s,s*.22),41,t,t+s*.027,1)
    offset=len(g.points)
    annulus(g,'mist',4690,0,45,45,n=64,twist=74)
    annulus(g,'plume',4810,0,38,38,131,210,n=23,twist=74)
    rosette(g,'plume',(-4410,1190,-2090),(167,289),128)
    rosette(g,'mist',(-280,0,4160),(132,187),64)
    ring=Matrix.Rotation(radians(58),3,'X')
    g.points[offset:]=[tuple(ring@V(p)) for p in g.points[offset:]]
    return g

def city():
    g=Plate('citadel')
    rng=random.Random(883)
    # Clusters of copper lanterns, wind towers and pencil domes. The gap
    # behind the raised dais stays empty through the entire sequence.
    for i in range(34):
        angle=radians(i*360./34+rng.uniform(-2.,2.))
        if abs(sin(angle))<.43 and cos(angle)>0:continue
        r=rng.uniform(17700,21900)
        u=cos(angle);v=sin(angle)
        x=r*u;y=r*v
        style=i%4
        h=rng.uniform(2630,4530)+(1060 if style==0 and u<.55 else 0)
        w=rng.uniform(416,917)
        n=(6,4,8,5)[style]
        def shaft(color,pairs,side=0,facets=n):
            g.z(color,[(z,a*w,a*w,x-v*side,y+u*side) for z,a in pairs],facets,angle+pi/facets)
        shaft('ink' if i%2 else 'turret',[(-560,1.14),(h-330,.96),(h-138,.89)])
        if style==0:
            shaft('ink',[(h-300,1.02),(h-126,1.02),(h+36,.58)])
            shaft('dawn',[(h-166,1.024),(h-130,1.025)])
            shaft('turret',[(h-44,.895),(h+320,.48),(h+450,.163),(h+1390,.044)])
            shaft('ink',[(h+290,.575),(h+403,.592),(h+541,.166)])
        elif style==1:
            shaft('ink',[(h-221,1.11),(h+33,1.13),(h+157,.943)])
            for sign in (-1,1):
                shaft('turret',[(h+94,.324),(h+738,.264),(h+924,.044)],sign*w*.41)
                shaft('dawn',[(h+456,.311),(h+497,.314)],sign*w*.41)
        elif style==2:
            shaft('dawn',[(h-146,.79),(h-44,.79)])
            shaft('turret',[(h-52,.939),(h+176,.84),(h+452,.42),(h+489,.11)])
            shaft('ink',[(h-188,1.03),(h-132,1.04)])
        else:
            shaft('turret',[(h-140,.912),(h+612,.58),(h+988,.079)])
            shaft('ink',[(h+169,.803),(h+321,.832),(h+456,.579)])
        if i%3:
            side=rng.choice((-1,1))*w*1.25
            shaft('ink',[(-341,.43),(h-773,.37),(h-266,.25)],side,5)
            shaft('turret',[(h-423,.42),(h-239,.41),(h+51,.07)],side,5)
        if i%4!=1:
            for j in (-1,1):
                a=x-u*w*.979+j*v*w*.148
                b=y-v*w*.979-j*u*w*.148
                g.z('dawn',[(h-1020.,21,21,a,b),(h-714.+94*j,21,21,a,b)],4)
    return g

def vault(radius,theta,beta):
    a=radians(theta)
    return V((radius*cos(a),radius*sin(a),radius*sin(radians(beta))/cos(radians(beta))))

def charts():
    g=Plate('charts')
    # Celestial calligraphy. Every group is a sparse, angular constellation
    # of a bird in a different part of a wing beat.
    rng=random.Random(52)
    for i in range(7):
        a=19+i*51.428
        b=rng.uniform(29,38)
        f=rng.uniform(.73,1.25)
        wing=7 if i%3 else -6
        stations=[(-13,wing+2),(-6,wing*.76),(0,0),(-3,-3.2),
                  (1.65,-1.86),(8,-.08),(11,-1.4),(5,wing*.52),(14,wing-2)]
        pts=[vault(20240+j*8,a+u*f,b+v*.68) for j,(u,v) in enumerate(stations)]
        for seq in [(0,1,2,4,5,6),(3,2,7,8)]:
            g.path('earth',[pts[q] for q in seq],19,4)
        for j,p in enumerate(pts):
            r=(113 if j in (0,2,5) else 65)*f
            # Deep prism pins present a readable facet from every azimuth.
            g.z('plume' if j in (0,2,5) else 'mist',
                [(p.z+z*r,w*r,w*r,p.x,p.y) for z,w in [(-1.6,.1),(0,.93),(1.6,.1)]],4)
    return g

def flakes():
    g=Plate('spindrift')
    rng=random.Random(803)
    # Low-poly airborne slivers share one rigid layer. Long tails follow
    # apparent orbital tracks and never radiate out of the boss.
    for i in range(134):
        a=rng.uniform(0,360)
        b=rng.uniform(24.5,54)
        r=rng.uniform(16950,19800)
        p=vault(r,a,b)
        w=rng.uniform(15,49)
        if i%7==2:
            g.path('earth',[p,vault(r,a+1.4,b+.18),vault(r,a+3.9,b+.33)],(w*.77,w*.44,6),4)
            w*=1.4
        g.z('plume' if i%4==0 else 'mist',[(p.z+z*w,m*w,m*w,p.x,p.y)
            for z,m in [(-2,.09),(0,.88),(2,.09)]],3,radians(a))
    return g
