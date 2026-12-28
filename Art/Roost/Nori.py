"""Nori. A rescue axolotl with three pairs of water-fed branchiae."""
from math import sin,cos,pi,tau
from mathutils import Vector as V
from Shell import Plate

def head(g):
    # The widest part of the goggle-shaped face sits above the smile seam.
    n=g.sides(32,16)
    rows=[(-9,-.09,7.02,6.45),(-7.64,.3,10.63,8.38),(-4.1,.68,13.61,9.51),
          (.88,.67,14.83,10.46),(5.34,.42,14.51,10.02),(8.19,.18,13.46,8.96),
          (10.41,-.01,11.25,7.04),(11.57,-.44,7.82,5.1),(12.16,-.61,4.42,3.54),
          (12.42,-.62,1.71,1.9),(12.48,-.57,.77,.56)]
    g.x('pink',rows,n)
    g.names.extend(['cotton','cream'])
    for j in range(len(rows)-1):
        for i in range(n):
            c=cos(tau*(i+.5)/n)
            if j<8 and c<-.37:g.indices[2+j*n+i]=2 if c<-.55 else 1
    pts=[(12.09,-5.89,-1.72),(12.24,-5.23,-2.17),(12.49,-3.31,-2.63),(12.55,-1.65,-2.8),
         (12.58,0,-2.85),(12.55,1.65,-2.8),(12.49,3.31,-2.63),(12.24,5.23,-2.17),(12.09,5.89,-1.72)]
    g.curve('mouth',pts,[.25,.28,.31,.32,.34,.32,.31,.28,.25],9)
    for s in (-1,1):
        g.oval('mouth',(12.09,s*5.89,-1.72),.32,8,5)
        g.oval('berry',(12.39,s*1.96,.21),(.16,.33,.17),9,5)
        g.oval('rose',(10.29,s*9.54,-2.54),(1.23,2.19,1.24),14,7)
        g.oval('coral',(10.64,s*9.59,-2.53),(.94,1.76,.76),13,6)
        if not g.low:
            for j in range(3):
                g.oval('cream',(11.66-j*.16,s*(8.83+j*.78),-2.36-.26*(j%2)),.181,7,4)
            g.oval('cotton',(6.95,s*3.71,8.96),(.74,.72,.48),9,5)
            g.oval('rose',(5.56,s*6.25,9.16),(.84,.86,.45),9,5)
        g.oval('reef',(-5.59,s*10.45,1.3),(3.37,2.64,4.71),12,7)
        g.oval('bond',(-5.4,s*11.51,1.1),(2.97,2.01,4.14),12,7)
        g.oval('coral',(-5.14,s*12.43,1.24),(2.55,1.29,3.84),12,6)
    # A copper set water lily on the forehead leaves the face clear.
    g.oval('bond',(10.19,0,6.34),(1.07,2.03,2.04),16,8)
    g.oval('reef',(10.79,0,6.85),(.74,1.69,1.59),16,8)
    g.tip('dew',(11.73,0,6.33),(11.62,0,7.29),(11.21,0,8.23),.57,.28)
    for s in (-1,1):
        g.tip('ceramic',(11.73,0,6.33),(11.55,s*.81,6.71),(11.14,s*1.44,7.35),.42,.23,(.2,-s*.14,1))
    if not g.low:
        g.curve('foil',[(10.19,0,7.73),(8.51,0,9.13),(5.91,0,10.27),(2.15,0,11.03)],(.34,.33,.25,.19),7)

def eye(g):
    n=g.sides(23,12)
    # An inset iris, ink-black pupil and two asymmetrical lens catchlights.
    g.oval('berry',(-.28,0,.1),(2.03,3.55,3.89),20,10)
    g.oval('glass',(.05,0,.02),(2.34,3.33,3.64),24,12)
    g.x('reef',[(.87,-.07,2.96,3.16),(1.68,-.09,2.69,2.89),(2.31,-.19,2.17,2.39)],n)
    g.x('jellyeye',[(1.88,-.14,2.48,2.63),(2.48,-.21,2.13,2.26)],n)
    g.oval('depth',(2.16,-.15,.35),(.92,2.05,2.34),19,10)
    g.oval('pearl',(2.96,-.84,1.45),(.31,.78,.82),12,7)
    g.oval('white',(2.95,1.02,-.24),(.17,.365,.365),9,5)
    if not g.low:
        g.curve('dew',[(2.62,.94,-1.56),(2.54,.24,-1.95),(2.57,-.62,-1.84)],(.14,.27,.13),7)

def jaw(g):
    g.oval('mouth',(5.65,0,.23),(.67,4.08,1.13),18,8)
    g.oval('berry',(5.86,0,-.29),(.49,2.41,.67),14,7)
    g.oval('gilllight',(6.23,-.04,.17),(.24,1.42,.44),12,6)

def shell(g):
    n=g.sides(23,11)
    g.x('rose',[(-17,.27,3.9,4.4),(-12.8,.19,6.46,5.82),(-6.5,.16,8.72,7.8),
                (-.3,.1,9.34,8.61),(5.41,-.48,8.4,7.64),(8.65,-.9,5.66,5.32)],n)
    g.x('cotton',[(-15,-1.63,3.54,4.),(-9,-2.54,6.82,5.52),(-1,-2.24,8.77,6.49),
                   (4.96,-2.17,7.37,6.16),(8.62,-1.3,5.58,4.77)],n)
    g.x('cream',[(-12,-4.25,4.12,2.84),(-5,-5.21,6.69,3.39),(2,-5.3,6.61,3.57),(8,-4.3,4.76,2.41)],n)
    # Home cistern and broad medical collar. The small cylinder reads from
    # behind while the escort is keeping pace with the operator.
    g.x('reef',[(-1.51,0,9.44,8.79),(.82,0,9.57,8.96),(1.45,0,9.21,8.47)],n)
    for x in (-1.56,.82):
        g.x('bond',[(x,.03,9.5,8.89),(x+.37,.03,9.58,8.98)],n)
    g.x('moss',[(-13.8,5.95,3.51,2.23),(-11.05,6.39,4.62,3.2),(-6.44,7.26,4.03,3.31),(-3.6,7.55,3.65,2.31)],g.sides(15,8))
    g.x('brass',[(-14.31,6.94,2.87,2.25),(-13.2,7.04,3.58,2.98)],g.sides(16,8))
    g.x('water',[(-13.24,7.03,3.33,2.89),(-11,7.56,3.68,3.44),(-6,8.22,3.48,3.22),(-5.11,8.05,3.01,2.81)],g.sides(18,9))
    g.x('bond',[(-5.64,8.21,3.67,3.32),(-4.24,8.12,3.52,3.11)],g.sides(16,8))
    g.oval('gilllight',(-14.22,0,6.96),(1.25,2.39,1.78),14,7)
    for s in (-1,1):
        g.curve('dew',[(-13.25,s*1.8,9.17),(-9.33,s*1.88,10.63),(-5.46,s*1.73,11.)],.27,6)
        g.curve('moss',[(-8.83,s*2.54,9.4),(-8.36,s*6.64,5.81),(-7.24,s*8.76,2.3)],.96,7)
        g.curve('bond',[(-8.83,s*2.85,9.79),(-8.24,s*6.96,6.07),(-7.23,s*8.99,2.12)],.43,7)
    g.oval('bond',(.59,0,-8.5),(3.16,3.83,1.2),14,7)
    g.oval('moss',(.73,0,-8.89),(2.88,3.48,1.03),14,7)
    g.curve('gilllight',[(-1.02,0,-9.86),(2.35,0,-9.86)],.55,6)
    g.curve('gilllight',[(.63,-1.73,-9.86),(.63,1.73,-9.86)],.55,6)

def branch(g,index):
    # Six branched external gills. The tips vary by height and position, so
    # their silhouette remains readable through a head turn and in profile.
    last=V([(-6.4,10.46,13.91),(-6.9,16.35,3.15),(-7.21,13.07,-7.76)][index])
    drift=V((0,-last.z,last.y)).normalized()
    forward=last.normalized()
    def stem(t):
        return last*t+V((1.18,.58,1.33))*sin(pi*t)
    g.oval('berry',(.2,.7,.04),(1.66,2.78,2.09),13,6)
    g.curve('berry',[stem(v) for v in (-.08,.21,.53,.8,1.04)],(1.5,1.84,1.56,1.01,.69),10)
    g.curve('red',[stem(v)+V((.41,0,0)) for v in (0,.31,.65,.9,1.025)],(1.41,1.86,1.43,1.1,.55),11)
    for side in (-1,1):
        for i in range(4):
            t=.24+i*.174+(.065 if side==1 else 0)
            p=stem(t)
            d=side*drift
            w=1.18 if i<3 else .95
            length=(4.8-i*.29)*(1.05 if side==1 else .91)
            a=p+forward*(1.95-.17*i)+d*.59
            b=p+forward*(3.18-.04*i)+d*length*.74
            c=p+forward*(4.03-.12*i)+d*length
            axis=V((.1,b.z-p.z,p.y-b.y)).normalized()
            g.petal('coral' if i%2 else 'red',[(p,w*.32,.49),(a,w*.78,.67),(b,w,.78),(c,w*.31,.47)],axis)
            if not g.low:
                g.tip('rose',a+V((.33,0,0)),b+V((.47,0,0)),c+V((.17,0,0)),w*.67,.42,axis)
                g.oval('cotton' if i%2==0 else 'dew',c,(.51,.59,.62),8,4)
    g.curve('water',[stem(t)+V((h,0,0)) for t,h in ((.1,1.74),(.34,2.12),(.65,1.73),(.99,1.1))],(.38,.53,.41,.35),7)
    g.oval('gilllight',stem(1.036)+V((.65,0,.11)),(.93,1.19,1.24),10,6)
    if not g.low:
        g.oval('pearl',stem(1.055)+V((1.32,.045,.56)),(.31,.43,.38),7,4)
        g.oval('dew',stem(.9)+V((1.41,0,.54)),.38,7,4)

def paddle(g,rear):
    p=V((-.2,.5,-.1))
    elbow=V((-3.9 if rear else -.86,3.79,-3.56))
    wrist=V((-6.73 if rear else 3.82,4.48,-7.24))
    toe=wrist+V((-1.32 if rear else 1.28,.13,-1.38))
    direction=-1 if rear else 1
    g.curve('rose',[p,elbow,wrist],(2.31,2.11,1.41),10)
    g.oval('pink',elbow,(2.31,2.11,2.37),12,6)
    g.curve('pink',[elbow,wrist],(2.09,1.64),10)
    if not rear:
        a=elbow.lerp(wrist,.61);b=elbow.lerp(wrist,.84)
        g.curve('reef',[a,b],(2.05,2.02),10)
        g.curve('bond',[a.lerp(b,.6),b],2.11,10)
    g.oval('cotton',toe,(2.19,2.32,1.38),14,7)
    for i in range(5 if rear else 4):
        u=i-(2. if rear else 1.5)
        a=toe+V((.51*direction,u*.52,0))
        b=toe+V(((3.2-.41*abs(u))*direction,u*1.38,-.65-.26*abs(u)))
        g.curve('pink' if i%2 else 'cotton',[a,b],(.72,.55),8)
        if not g.low:g.oval('cream',b,(.57,.55,.57),8,4)

def tail(g,j):
    stations=[
        [(1.92,4.7,5.53),(0,5.11,5.77),(-4.44,4.08,4.91),(-8.48,3.83,4.81),(-13.4,3.11,4.13)],
        [(1.69,3.19,4.),(-.29,3.42,4.21),(-5.8,2.79,3.54),(-12.21,2.06,2.88)],
        [(1.87,2.05,3.08),(-.5,2.44,3.32),(-5.1,2.04,2.83),(-9.87,1.28,1.6),(-14.8,.24,.35)]
    ][j]
    rows=[(x,.3*sin(x*.22),w,h) for x,w,h in stations]
    g.x('pink' if j else 'rose',rows,g.sides(15,8))
    # Dorsal and ventral webbing. Overlapping roots tuck the seams into
    # the previous segment and a thin pearl edge catches the sun.
    height=[[6.5,7.66,8.5,8.8,8.33],[8.5,8.8,9.44,8.38],[8.96,9.23,7.73,4.03,.38]][j]
    for side in (-1,1):
        border=[]
        for i,(x,w,h) in enumerate(stations):
            top=height[i]*(1 if side==1 else .76)
            bottom=h*.55
            reach=w*.26
            border.append([(x,-reach,side*bottom),(x,-reach*.24,side*top),(x,reach*.24,side*top),(x,reach,side*bottom)])
        g.loft('water' if side==1 else 'coral',border)
        g.curve('dew' if side==1 else 'cotton',[v[1] for v in border],
                [.37 if j<2 else .35-i*.059 for i in range(len(border))],6)
        for sign in (-1,1):
            g.curve('cream',[(x,w*sign*.83,h*side*.49) for x,w,h in stations],
                    [.45 if j<2 else .34-.047*i for i in range(len(stations))],6)
        if not g.low:
            for i in range(1,len(border)-1):
                a=V(border[i][0]);b=V(border[i][1])
                g.curve('pool' if side==1 else 'rose',[a,b+V((-1.6,0,-side*.22))],(.32,.12),5)
    if not j:
        g.x('bond',[(-1.22,0,5.06,5.82),(-.6,0,5.21,5.92)],g.sides(16,8))
    elif j==2:
        g.oval('dew',(-13.7,0,.43),(.86,.65,.82),11,6)

def make(name,low):
    g=Plate(name,low)
    side=-1 if name.endswith('_l') else 1
    key=name.split('_')[0]
    if key in ('head','jaw','shell','eye'):globals()[key](g)
    elif key in ('plume','frill','silk'):branch(g,['plume','frill','silk'].index(key))
    elif key in ('palm','foot'):paddle(g,key=='foot')
    elif key in ('caudal','fin','veil'):tail(g,['caudal','fin','veil'].index(key))
    else:raise ValueError(name)
    return g.mirror(side)
