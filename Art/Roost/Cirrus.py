"""Cirrus. A kestrel-shaped targeting companion with folding flight feathers."""
from math import cos,sin,tau,pi
from mathutils import Vector as V
from Shell import Plate

def feather(g,A,B,width,thick,colors,bow=.6,shaft=None,side=0.,liner=None):
    # A continuous cambered vane with a coloured subterminal band. Each
    # station is a real cross-section, including the underside and the quill.
    A=V(A);B=V(B);D=B-A
    cross=V((-D.y,D.x,0.)).normalized()
    def spine(t):
        return A+D*t+(V((0,0,bow))+cross*side)*sin(pi*t)
    if g.low:
        pattern=[(0,.57,.84),(.49,1.,1.),(.78,.82,.75),(1.,.149,.24)]
        paint=[colors[0],colors[1],colors[-1]]
    else:
        pattern=[(0,.39,.71),(.26,.83,.98),(.61,1.,1.),(.741,.94,.85),(.86,.68,.61),(1.,.103,.17)]
        paint=[colors[0],colors[0],colors[1],colors[2],colors[-1]]
    before=len(g.indices)
    g.petal(colors[0],[(spine(t),w*width,h*thick) for t,w,h in pattern],cross)
    for c in paint:
        if c not in g.names:g.names.append(c)
    g.indices[before+1]=g.names.index(paint[-1])
    n=4 if g.low else 6
    for j,c in enumerate(paint):
        for k in range(n):g.indices[before+2+n*j+k]=g.names.index(c)
    if shaft and not g.low:
        pts=[spine(t)+V((0,0,h*thick*.963)) for t,w,h in pattern[:-1]]
        g.curve(shaft,pts,(.17,.139,.107,.079,.028),5)
    if liner and not g.low:
        pts=[spine(t)-V((0,0,h*thick*.93)) for t,w,h in pattern[:-1]]
        g.curve(liner,pts,(.071,.176,.119,.078,.031),5)

def shell(g):
    n=g.sides(24,12)
    g.x('navy',[(-18.77,.15,3.94,3.65),(-15.4,.42,5.71,4.89),(-10.5,.51,7.43,6.84),
        (-2.1,.44,9.06,8.23),(4.,.33,9.63,8.64),(8.35,.96,8.6,7.92),(12.7,1.68,5.82,5.28)],n)
    g.x('white',[(-14.67,-1.12,4.82,3.84),(-9.79,-2.05,6.57,5.57),(-4.4,-2.71,7.73,5.93),
        (1,-2.67,8.44,6.78),(6.55,-2.2,8.61,6.81),(11.37,-1.36,7.18,5.66),(14.67,-.65,4.38,3.31)],n)
    # Overlapping mantle feathers and a layered bib below the sight.
    for sign in (-1,1):
        for j in range(4):
            y=sign*(4.7+j*1.01)
            g.tip('sky' if j%2 else 'sea',(7.2,y,5.2-j*.92),(-6.14,y+.63*sign,5.36-j*1.04),
                  (-17.6,y-2.14*sign,1.61-j*.62),1.88,.77,(0,sign*.52,1))
        for j in range(3):
            y=sign*(2.45+1.69*j)
            g.tip('ceramic' if j==2 else 'frost',(8.71,y,1.7),(6.99,y+sign*.83,-5.37+j*.69),
                  (-2.94+j,y-sign*.154,-9.63+j*1.27),1.93,.72,(0,1,0))
    for j in (0,1,2):
        feather(g,(7.1,j*1.73-1.73,7.58),( -13.1-j*2,j*2.7-2.7,5.35),
                2.11,1.07,('blue','sea','sky','frost'),1.07,'sky')
    g.x('moss',[(5.41,-.19,9.8,9.44),(7.21,-.11,9.33,9.22)],n)
    g.x('bond',[(6.82,-.21,9.61,9.4),(7.62,-.21,9.54,9.37)],n)
    # The painted mark lives in the bronze transit lens.
    g.oval('chassis',(11.42,0,-4.16),(3.45,4.23,4.54),16,8)
    g.oval('bond',(12.55,0,-4.48),(3.1,3.83,4.01),17,8)
    g.oval('glass',(13.34,0,-4.46),(2.96,3.18,3.41),17,8)
    g.oval('featherlight',(14.93,0,-4.43),(1.71,2.18,2.31),15,8)
    if not g.low:
        g.hoop('foil',(15.45,0,-4.42),(1,0,.18),2.24,.14,20,5)
        for s in (-1,1):
            g.curve('pearl',[(15.95,s*1.49,-4.64),(15.02,s*2.64,-4.84)],.21,6)
    g.oval('dew',(16.47,0,-4.37),(.55,.68,.72),9,5)

def head(g):
    n=g.sides(26,14)
    g.x('sky',[(-9.52,-.46,5.7,5.79),(-7.36,.07,8.23,7.46),(-3.82,.39,9.66,8.44),
          (.33,.6,10.53,8.93),(4.36,.67,9.93,7.72),(6.73,.65,7.88,6.33),(8.76,.36,4.51,4.14)],n)
    g.x('white',[(-7.15,-3.19,6.72,4.31),(-2.9,-3.41,9.57,5.12),
        (1.36,-3.53,10.01,5.91),(5.22,-3.15,8.92,5.31),(8.17,-2.83,5.91,3.71)],n)
    # Falco eye stripe and pale cheek ruffs.
    for s in (-1,1):
        g.oval('blue',(1.5,6.34*s,1.64),(6.53,4.56,4.26),18,9)
        for j in range(3):
            g.tip('white' if j==0 else 'frost',(5.8,s*(6.09-j*.63),-1.54-j*1.37),
                (.55,s*(9.26-j*.66),-2.61-j*1.16),(-10.5+j*1.29,s*(8.01-j*.85),-3.44-j*1.79),
                2.13,1.12,(0,0,1))
        g.tip('navy',(6.79,s*6.88,.21),(5.04,s*8.34,-2.16),(3.38,s*9.35,-5.93),
            1.27,.95,(1,s*.13,0))
        g.petal('navy',[((8.04,1.96*s,5.02),.39,.66),((7.04,4.2*s,4.99),1.28,1.33),
            ((4.83,7.18*s,5.07),1.49,1.36),((-6.84,10.56*s,4.06),.36,.17)],(0,0,1))
        g.petal('frost',[((7.89,1.94*s,5.51),.29,.36),((6.41,4.8*s,6.16),1.03,1.21),
            ((5.18,s*7.11,6.11),1.46,.96),((-8.83,s*8.41,6.61),.17,.11)],(0,0,1))
        g.curve('bond',[(-3.14,s*9.65,.93),(-3.24,s*11.11,1.33)],(2.33,2.09),14)
        g.curve('chassis',[(-3.24,s*11.04,1.33),(-3.28,s*11.46,1.35)],1.71,12)
        g.curve('pearl',[(-3.28,s*11.43,1.35),(-3.3,s*11.58,1.35)],.79,10)
    # The cere flows into a sharply downturned, dark keratin point.
    g.x('mouth',[(6.2,-2.33,3.44,.59),(9.8,-1.98,3.42,.56),(12.57,-1.78,1.42,.61)],g.sides(14,8))
    g.x('sun',[(4.81,-.14,3.97,2.92),(6.66,.31,4.33,2.84),
               (8.59,.52,3.89,2.57),(10.51,.24,2.94,1.99),(12.36,-.39,1.79,1.55)],g.sides(16,9))
    g.x('chassis',[(12.11,-.36,1.88,1.58),(13.18,-.91,1.26,1.22),
                   (13.81,-1.84,.75,.97),(13.94,-3.02,.24,.36)],g.sides(13,7))
    g.curve('citrus',[(7.33,0,2.92),(9.99,0,2.57),(12.16,0,1.21)],(.62,.43,.12),7)
    for s in (-1,1):
        g.oval('rust',(8.53,s*2.98,1.91),(.87,.51,.5),10,5)
        g.oval('chassis',(8.61,s*3.08,2.14),(.56,.33,.32),8,4)

def jaw(g):
    n=g.sides(16,9)
    g.x('rust',[(-1.14,-.49,3.74,1.44),(1.3,-.62,3.73,1.56),(4.79,-.11,2.56,1.13),(6.22,.03,.76,.46)],n)
    g.x('sun',[(.77,-1.05,3.23,1.23),(3.66,-.66,2.92,1.29),(5.93,-.26,1.06,.55)],n)
    g.oval('featherlight',(4.17,.02,.58),(1.71,1.73,.49),13,7)

def eye(g):
    # Nested amber optics under swept white brows, with a hard catchlight
    # still readable on the distant mesh.
    g.oval('navy',(-.38,0,0),(2.62,3.16,3.92),20,11)
    g.oval('chassis',(.41,0,.04),(2.46,3.01,3.53),20,10)
    g.oval('rust',(1.42,0,-.04),(1.77,2.58,2.94),18,9)
    g.oval('suneye',(1.84,0,-.13),(1.76,2.41,2.72),18,9)
    g.oval('depth',(2.48,-.32,.27),(1.47,1.81,2.16),18,10)
    g.oval('pearl',(3.65,-.98,1.46),(.32,.63,.72),11,6)
    g.oval('white',(3.92,.41,.17),(.13,.258,.27),8,4)
    if not g.low:g.curve('citrus',[(3.32,-.61,-1.92),(3.28,.32,-1.88),(2.91,1.31,-1.67)],(.11,.2,.16),6)

def crown(g):
    for j in range(-2,3):
        a=abs(j)
        feather(g,(4.91,j*1.19,-.56-1.13*a),(-10.43+1.18*a,j*3.36,4.26-a*1.18),2.11,.93,
                ('sky' if not a else 'sea','frost','sky','white'),1.69,'frost',j*.21)
    g.tip('bond',(5.6,0,1.44),(2.03,0,2.86),(-5.04,0,5.47),.68,.33)

def spar(g,rows):
    # Closed swept airfoil sections along the outward span.
    air=[(1.,.24),(.74,.84),(.06,1.),(-.7,.57),(-1.,.04),(-.52,-.47),(.43,-.72),(.83,-.46)]
    if g.low:air=[(1.,.31),(.21,1.),(-1.,.07),(-.32,-.42),(.58,-.53)]
    g.loft('blue',[[(x+u*r,y,z+v*h) for u,v in air] for x,y,z,r,h in rows])
    g.curve('sky',[(x+r*.91,y,z+h*.25) for x,y,z,r,h in rows],[r*.23 for x,y,z,r,h in rows],9)
    g.curve('bond',[(x+r*1.05,y,z+h*.52) for x,y,z,r,h in rows],[r*.064 for x,y,z,r,h in rows],6)
    g.curve('sea',[(x+r*.49,y,z-h*.51) for x,y,z,r,h in rows],[r*.319 for x,y,z,r,h in rows],8)
    if not g.low:
        g.curve('sky',[(x+r*.48,y,z-h*.51-r*.311) for x,y,z,r,h in rows],[r*.064 for x,y,z,r,h in rows],6)

def hinge(g,x,y,z):
    g.curve('bond',[(x,y,z+.51),(x,y,z-.08)],(1.97,1.69),12)
    g.curve('blue',[(x,y,z+.08),(x,y,z-.26)],(1.36,1.21),11)
    g.curve('pearl',[(x,y,z-.19),(x,y,z-.37)],(.62,.54),9)

def arm(g):
    g.oval('navy',(-.79,.35,.03),(6.42,5.21,4.17),16,8)
    spar(g,[(-1,-.77,.12,6.04,3.37),(-1.06,4.83,1.56,6.76,3.37),
            (-2.53,10.76,2.06,5.36,2.21),(-1.46,15.2,.94,3.76,2.04),(-.8,18.04,.64,2.98,1.76)])
    # Long secondaries and shorter coverts overlap to allow flex at the elbow.
    for j in range(6):
        y=j*2.74
        feather(g,(-.7,y,-.43),(-15.12-j*.73,4.28+y*1.15,-2.03+.17*j),2.52,.8,
            ('navy','sea','frost' if j%2 else 'sky','blue'),.69,'sky',.43,'sea' if j%3 else 'foil')
    for j in range(5):
        y=1.32+j*3.27
        feather(g,(1.47,y,2.41),(-9.84-j*.93,4.18+y*1.13,.06),2.54,1.06,
            ('blue','sky','frost','sky'),1.96,'frost',.21)
    g.oval('sea',(.53,3.08,2.81),(5.79,5.71,2.67),14,8)
    feather(g,(5.53,2.51,3.44),(-7.94,10.04,2.86),2.49,1.03,('white','ceramic','white','foil'),1.28,'foil')
    g.oval('bond',(2.37,3.77,4.84),(2.81,2.81,.98),13,6)
    g.oval('chassis',(2.35,3.76,5.23),(2.12,2.16,.94),13,6)
    g.oval('pearl',(2.36,3.77,5.71),(1.23,1.21,.56),11,5)

def wrist(g):
    g.oval('chassis',(-.33,.07,.14),(3.38,3.79,2.11),14,7)
    hinge(g,-.16,.29,-1.97)
    spar(g,[(-.6,-1.92,.11,3.41,1.98),(1.14,4.11,1.44,3.63,2.04),
            (1.83,8.18,1.72,3.39,2.06),(2.21,13.94,.4,3.03,1.56)])
    for j in range(5):
        y=j*2.69
        feather(g,(-2.79+j*.52,y,-.31),(-20.14+j*.52,6.93+y*1.09,-2.14+.1*j),
                2.49,.77,('navy','sea','white' if j%2 else 'sky','blue'),.77,'sea',.55,'sea' if j%3 else 'foil')
    for j in range(4):
        y=.78+j*3.2
        feather(g,(1.94,y,1.41),(-12.67+j*.66,5.34+y*1.14,-.24),2.44,.96,
                ('sea','sky','white','frost'),1.43,'sky',.44)
    g.oval('bond',(-.46,.16,1.69),(2.34,2.03,1.02),13,6)
    g.oval('sky',(-.31,.37,2.16),(1.84,1.79,.88),12,6)
    feather(g,(3.31,3.19,2.44),(-3.13,16.07,1.12),1.84,.55,('sky','frost','white','sea'),.78,'ceramic')

def flight(g):
    g.oval('blue',(-.65,1.04,.03),(4.24,4.36,1.83),14,7)
    hinge(g,-.45,1.31,-1.78)
    fingers=[(.41,22.44,1.48),(-4.52,24.04,2.06),(-9.28,22.81,1.11),(-14.33,20.58,.21),
             (-18.43,17.62,-.48),(-20.73,13.28,-.83),(-21.16,8.63,-1.33)]
    for j,end in reversed(list(enumerate(fingers))):
        start=(1.71-j*1.38,1.37+.41*j,.39-j*.22)
        feather(g,start,end,2.27+.063*j,.69,
            ('sea' if j<2 else 'blue','sky','frost','navy' if j>1 else 'white'),
            .96,'sky' if j>1 else 'white',-.92,'sky' if j%3 else 'foil')
    for j in range(5):
        start=(1.84-j*1.14,.07-j*.46,1.01)
        end=(-2.29-j*3.09,14.66-j*1.61,.54-j*.33)
        feather(g,start,end,2.5,.72,('sky','frost','white','sky'),1.24,'white',-.48)
    # A narrow luminous slit splits the alula. It remains visible folded.
    g.curve('navy',[(2.76,1.86,1.15),(2.47,7.04,1.94),(1.85,13.27,1.94),(1.31,18.29,1.68)],
            (1.51,1.21,.78,.46),9)
    g.curve('featherlight',[(3.41,1.84,1.61),(3.24,7.96,2.44),(2.47,13.15,2.13),(1.73,17.63,1.71)],
            (.68,.66,.42,.22),7)
    g.oval('bond',(1.44,.5,1.86),(2.61,2.24,.86),12,6)
    g.oval('featherlight',(1.57,.51,2.23),(1.54,1.44,.81),11,5)

def talon(g):
    g.oval('ceramic',(-1.6,.46,-1.97),(3.31,3.26,3.38),14,7)
    g.curve('blue',[(-1.89,0,-3.74),(-1.11,0,-5.46),(-.84,0,-6.91)],(1.89,1.49,1.14),9)
    g.curve('bond',[(-1.38,0,-4.51),(-.996,0,-5.74)],(1.85,1.72),10)
    g.curve('sun',[(-.91,0,-6.15),(.37,0,-8.6)],(1.41,1.35),10)
    g.oval('amber',(.81,0,-8.41),(2.03,1.89,1.37),12,6)
    for j in (-1,0,1):
        t=4.83-abs(j)*.91
        p=V((t,2.27*j,-8.92))
        g.curve('sun',[(.83,j*.83,-8.41),(t*.71,j*1.72,-8.32),p],(1.03,.83,.73),8)
        g.curve('chassis',[p-V((.38,0,-.21)),p+V((.71,.1*j,-.49)),p+V((.88,.26*j,-2.08))],(.76,.63,.11),7)
    g.curve('amber',[(.24,0,-8.57),(-2.31,0,-8.44),(-3.31,0,-9.22)],(1.03,1.02,.74),8)
    g.curve('chassis',[(-3.01,0,-8.85),(-3.71,0,-9.62),(-3.92,0,-11.15)],(.78,.53,.12),7)

def tail(g):
    g.oval('navy',(-.73,0,.61),(5.43,5.16,3.76),14,7)
    for j in (-1,0,1):
        a=abs(j)
        feather(g,(-1.42,j*2.36,1.76-a*.33),(-34.38+a*2.68,j*5.07,1.03-a*.81),
            3.56-a*.41,.81,('blue','sky','frost','navy'),1.43,'sky',.28*j)
    feather(g,(1.03,0,3.65),(-19.37,0,2.48),3.71,1.,
        ('sea','sky','white','frost'),1.33,'foil')
    g.oval('bond',(-1.43,0,4.02),(3.14,3.71,1.04),14,7)
    g.oval('sea',(-2.47,0,4.57),(2.34,2.54,.72),12,6)
    g.oval('pearl',(-2.94,0,4.89),(1.28,1.57,.69),10,5)

def fan(g):
    for j in range(2):
        feather(g,(-1,.82*j,-.61*j),(-27.68+3.14*j,5.42+4.82*j,-.54-1.13*j),
            3.81,.79,('navy','sea','frost','blue'),1.61,'sky',.44)
    feather(g,(-1,1.24,1.17),(-15.79,6.55,.38),2.9,.81,('blue','sky','frost','sea'),1.39,'frost')

def make(name,low):
    g=Plate(name,low)
    side=-1 if name.endswith('_l') else 1
    globals()[name.split('_')[0]](g)
    return g.mirror(side)
