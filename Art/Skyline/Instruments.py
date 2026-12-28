"""Twin meridians for Moonsail. All dimensions are in Unreal centimetres.
The eye looks along +X. A positive angular offset travels from +Z toward +Y.
"""
from math import sin,cos,radians,tau
from mathutils import Vector as V, Matrix
from Craft import Plate

def polar(x,r,a):
    return V((x,r*sin(radians(a)),r*cos(radians(a))))
def annulus(g,key,radius,x,width,depth,a=0,b=360,n=56,bevel=0,twist=0):
    # Tapered turnings and plates share the same cross section.
    loop=(b-a==360)
    frames=[]
    rot=Matrix.Rotation(radians(twist),3,'Z')
    for i in range(n if loop else n+1):
        u=i/n
        w=(width if isinstance(width,(int,float)) else width[0]+(width[1]-width[0])*u)*.5
        d=depth*.5;z=min(bevel,w*.8,d*.8)
        cross=[(-d,-w),(-d,w),(d,w),(d,-w)] if not z else [
            (-d,-w+z),(-d,w-z),(-d+z,w),(d-z,w),(d,w-z),(d,-w+z),(d-z,-w),(-d+z,-w)]
        frames.append([rot@polar(x+i,radius+j,a+(b-a)*u) for i,j in cross])
    g.loft(key,frames,loop)
def petal(g,key,poly,x,d):
    g.wafer(key,[(x,y,z) for y,z in poly],(-d,0,0),.105)
def rosette(g,key,at,size,thickness=38):
    x,y,z=at
    ry,rz=size
    # Eight-point prism with a projecting crown.
    rim=[(x,y+ry*sin(i*tau/8)*(.31 if i%2 else 1),
           z+rz*cos(i*tau/8)*(.31 if i%2 else 1)) for i in range(8)]
    facets=[(i,(i+1)%8,8) for i in range(8)]+[((i+1)%8,i,9) for i in range(8)]
    g.append(key,rim+[(x-thickness,y,z),(x+thickness,y,z)],facets)
def bearing(g,at,r=160):
    x,y,z=at
    g.x('ink',[(x+172,z,r,r,y),(x-83,z,r,r,y),(x-100,z,.78*r,.78*r,y)],10)
    g.x('gold',[(x-100,z,.77*r,.77*r,y),(x-129,z,.65*r,.65*r,y)],10)
    g.x('plume',[(x-129,z,.4*r,.4*r,y),(x-148,z,.29*r,.29*r,y)],8)
def cradle():
    g=Plate('cradle')
    # Shoulder of the city. Open supports hold the meridian clear of the base.
    g.z('ink',[(-5530,620),(-3380,514),(-3120,635),(-2910,635),(-2500,450)],10)
    g.z('petrol',[(-4290,563),(-3370,581),(-3250,538)],10)
    g.z('gold',[(-3320,562),(-3210,624),(-3150,620)],10)
    g.z('ink',[(-2900,510),(-2630,873),(-2510,868),(-2260,434)],10)
    g.z('gold',[(-2650,890),(-2580,886)],10)
    for sign in (-1,1):
        a=lambda *pairs:[(y*sign,z) for y,z in pairs]
        petal(g,'petrol',a((288,-3270),(794,-2960),(1744,-1760),(1840,-1200),(1550,-1300),(770,-2290)),225,482)
        petal(g,'gold',a((488,-3070),(910,-2710),(1728,-1520),(1540,-1610),(970,-2310)),-240,74)
        petal(g,'porcelain',a((628,-2870),(803,-2570),(1310,-2010),(1160,-2350)),-315,38)
        g.path('gold',[(-110,sign*535,-4260),(-108,sign*610,-3200),(-91,sign*1110,-2530)],(52,72,48),6)
        g.path('ink',[(130,sign*535,-4350),(140,sign*1110,-2910),(124,sign*1760,-1680)],(111,152,71),6)
    for x,z,r in [(-652,-2990,307),(-668,-3460,137)]:
        rosette(g,'gold',(x,0,z),(r,r*1.18),92)
        rosette(g,'plume',(x-70,0,z),(r*.61,r*.8),56)
    # Porcelain scales are separate plates over a continuous carbon channel.
    annulus(g,'ink',2124,0,249,282,n=56,bevel=36)
    annulus(g,'gold',2011,-125,48,78,n=64)
    annulus(g,'gold',2228,-110,44,73,n=64)
    for i in range(12):
        a=30*i
        annulus(g,'petrol' if i%3==0 else 'porcelain',2120,-148,131,42,a-13.6,a+13.6,n=6)
        annulus(g,'plume',2120,-166,62,26,a+14.12,a+15.88,n=1)
        # Brass indexes protrude into the opening.
        for j in range(-1,2):
            t=a+j*7.5
            long=j==0
            annulus(g,'gold',1930 if long else 1965,-105,195 if long else 112,49,
                    t-(1.16 if long else .6),t+(1.16 if long else .6),n=1)
    # A second open ecliptic with four sweeping fins.
    for sign in (-1,1):
        a=lambda *pairs:[(y*sign,z) for y,z in pairs]
        annulus(g,'gold',2370,18,45,80,sign*12,sign*68,14)
        annulus(g,'petrol',2352,100,(209,26),163,sign*45,sign*7,9)
        petal(g,'porcelain',a((2100,94),(2225,285),(2415,422),(2505,710),(2471,81),(2320,-133)),91,225)
        petal(g,'gold',a((2150,80),(2384,350),(2320,-29),(2220,-95)),-132,88)
        petal(g,'petrol',a((2204,-80),(2560,142),(2520,-134),(2250,-521)),213,147)
        petal(g,'ink',a((2317,-18),(2436,-160),(2250,-1020),(2180,-726)),72,173)
        g.path('ink',[(1328,0,0),(1308,sign*1570,0),(110,sign*2160,0)],(113,102,156),6)
        g.path('gold',[(1260,0,0),(1250,sign*1525,0),(110,sign*2160,0)],33,5)
        bearing(g,(-178,sign*2118,0),213)
    g.x('ink',[(1390,0,171,171),(1150,0,184,184),(50,0,109,109)],10)
    # The stationary sight remains a complete instrument with the movable
    # telescope detached. Preserve a running gap to the rotating front plate.
    g.x('gold',[(590,0,142,142),(413,0,233,233),(111,0,347,347),(63,0,291,291)],14)
    g.x('petrol',[(74,0,280,280),(-4,0,231,231)],14)
    g.x('plume',[(-4,0,159,159),(-52,0,100,100)],12)
    annulus(g,'gold',418,225,39,44,n=24)
    for sign in (-1,1):
        annulus(g,'petrol',475,167,(152,44),78,sign*24,sign*131,n=9)
        rosette(g,'plume',(163,sign*461,119),(86,149),49)
    petal(g,'porcelain',[(-114,502),(0,831),(114,502),(0,316)],153,85)
    petal(g,'gold',[(-100,-463),(0,-759),(100,-463),(0,-425)],141,52)
    petal(g,'petrol',[(-215,2170),(0,2750),(215,2170),(0,1900)],-35,215)
    petal(g,'gold',[(-144,2220),(0,2655),(144,2220),(0,2060)],-237,66)
    rosette(g,'plume',(-313,0,2320),(116,222),51)
    return g

def hand():
    g=Plate('hand')
    # The skewed ecliptic makes an ellipse in projection and precesses around
    # the spindle. All of the small moons and sights move as one rigid part.
    tilt=38
    annulus(g,'petrol',1660,0,138,114,n=48,bevel=19,twist=tilt)
    annulus(g,'gold',1720,-57,45,55,n=48,twist=tilt)
    for i in range(4):
        t=90*i
        annulus(g,'plume',1620,-61,36,44,t+7,t+67,10,twist=tilt)
        annulus(g,'gold',1650,-64,161,54,t-4,t+4,2,twist=tilt)
    for a,r in ((59,134),(239,206)):
        p=Matrix.Rotation(radians(tilt),3,'Z')@polar(-80,1660,a)
        g.ball('porcelain',p,r,10,5)
        g.hoop('gold',p,(.71,-.24,.58),r*1.49,28,14,5)
    # Telescope, swept vane and counterweight. A diamond aperture is open
    # between the two forward prongs.
    g.z('ink',[(-1560,71),(-990,90),(-312,146),(384,156),(890,81),(1590,66)],8)
    for s in (-1,1):
        reflect=lambda *seq:[(s*y,z) for y,z in seq]
        petal(g,'porcelain',reflect((81,343),(192,202),(433,562),(30,1665),(78,1065),(227,553)),-91,145)
        petal(g,'gold',reflect((196,294),(302,259),(408,561),(89,1532),(295,581)),-187,93)
        petal(g,'petrol',reflect((108,-195),(138,-788),(0,-1530),(364,-954),(471,-338)),-80,144)
        petal(g,'gold',reflect((416,-365),(390,-737),(88,-1312),(232,-691)),-207,78)
    g.z('gold',[(-1132,174),(-938,228),(-850,191)],10)
    g.z('plume',[(688,90),(731,94),(800,79)],10)
    g.ball('porcelain',(0,0,-1280),221,12,6)
    g.hoop('gold',(0,0,-1280),(.51,0,1),358,31,16,5)
    g.path('gold',[(0,0,1278),(0,0,1853)],(84,15),6)
    bearing(g,(-252,0,0),403)
    rosette(g,'plume',(-435,0,0),(263,363),82)
    return g
