"""Alpine copper and glass tubing, bird-headed sighting vanes, tidal koi.
Pivot at masonry parapet, wall paintings face +X with rear skin 2 cm below X0.
"""
from Craft import *
from Landmarks import bell,harp

def koi(c,h,s,axis,lamp):
    # A folded tube sculpture with overlapping fins. Runs across local Y, banked in YZ.
    f=lambda x,y,z:offset(c,h*x,s*h*(y*cos(axis)-z*sin(axis)),h*(y*sin(axis)+z*cos(axis)))
    ps=[]
    for j,(a,w,z,sink) in enumerate([(-371,17,7,-91),(-270,36,35,-39),(-115,65,82,12),(90,68,127,27),(239,56,98,42),(305,33,41,72)]):
        for t in spokes(9,.16*j):
            ps.append(f(cos(t)*w,a,sin(t)*z+sink))
    if s>0:ps=[p for j in range(6) for p in reversed(ps[j*9:j*9+9])]
    extrusion(ps,6,9,D)
    def wire(path,r,col,x=72.):stroke([f(x,u,w) for u,w in path],r*h,col,6)
    wire([(-374,-84),(-218,53),(-117,109),(63,165),(206,151),(279,119),(317,77),(282,29),(146,-57),(11,-87),(-135,-65),(-224,-66),(-374,-84)],12,lamp)
    for j in range(3):
        u=107-j*75
        wire([(u,121.-j*13),(u-69,48.-j*5),(u-14,-49)],10,B if j!=1 else S,85+j)
    for path in [[(-355,-71),(-489,7),(-526,-41),(-384,-96),(-469,-216),(-365,-171),(-355,-71)],
                 [(-27,153),(-184,221),(-135,147),(-152,82)],
                 [(37,-62),(-93,-176),(-54,-55)]]:
        triangular([f(0,a,b)for a,b in path[:3]],17*h,L)
        wire(path,8,lamp,11.)
    for y,z,w in [(-517,82,11),(-433,141,21),(337,179,29),(379,247,16),(479,349,9)]:
        bezel(f(28,y,z),w*h,7*h,15*h,F,9)
    disc(f(67,211,75),28*h,38*h,G)
    disc(f(91,211,75),14*h,22*h,S)

def belfry():
    # A shed lantern with open rafters, bell ringer and asymmetric weathercock.
    d=0;open_set(d,'roofline')
    cube((0,0,39),(277,986,79),A)
    for i in [-1,1]:
        for j in [-1,1]:
            cube((94*i,387*j,229),(68,74,376),C)
            beam((94*i,382*j,233),(94*i,147*j,437),25,I,5)
            beam((94*i,382*j,256),(94*i,494*j,437),25,A,5)
    for i in range(-2,3):
        p=(0,146*i,155+abs(i)*41)
        r=78-abs(i)*10
        bell(p,r,r*2.04);pipe(offset(p,0,0,r*2.07),11,177,A,7)
    cube((0,0,445),(332,981,73),C)
    eave((0,0,483),264,594,135,25,L,11)
    eave((0,0,505),267,596,137,16,I,11)
    for side in [-1,1]:
        for j in range(9):pipe((side*164,115*j-455,449),17,43,G if (j+1)%3 else S,6)
        beam((-243,side*513,516),(243,side*513,516),16,I,7)
    pipe((19,-86,754),19,323,G,6)
    beam((9,-292,816),(9,239,816),16,C,5)
    triangular([(9,281,816),(9,91,903),(9,91,761)],22,G)
    for i in [-1,1]:beam((9,-127,815),(9,-251,815+i*114),17,I)
    ball((16,-86,929),47,G,7,3)
    done()
def stela():
    d=1;open_set(d,'roofline')
    cornice((0,0,0),285,1021,0,154,246,887,L)
    for y in [-1,1]:
        beam((0,y*397,146),(0,y*262,429),67,A,6)
        for j in range(3):
            k=106-j*22
            x=265-j*18
            p=(86-j*34,y*(402.-j*52),311.+j*108)
            v=[offset(p,0,-k*y,-32),offset(p,0,k*y,125),offset(p,0,k*y,-25)]
            triangular(v,42,G if j!=1 else F)
        jewel((143,319*y,119),27,103,46,S)
    c=(0,0,469)
    bezel(c,322,53,158,A,24)
    bezel(offset(c,81),289,22,53,G,24)
    bezel(c,254,16,47,F,24)
    for i,t in enumerate(spokes(16)):
        c1=add(c,radial(304,t,93))
        jewel(c1,27,13,11,I if i%2 else S)
        if i%2==0:beam(add(c,radial(122,t,17)),add(c,radial(299,t,17)),9,M)
    disc(c,143,95,L,16)
    logo(1,offset(c,71),116,S)
    for j in range(5):
        x=-98+j*53
        jewel((x,0,842+27*(j%2)),39,31,89,G)
    done()
def fish():
    d=2;open_set(d,'roofline')
    for k in (-1,1):
        cube((0,k*296,314),(81,78,628),D)
        cube((0,k*296,66),(232,161,129),L)
        for i in range(3):cube((27,296*k,111+i*59),(45,118,25),S if i%2 else B)
    for z in [231,416,581]:beam((-25,-458,z),(-25,458,z),26,M,6)
    koi((113,0,464),.89,-1,.19,S)
    beam((0,386,212),(0,386,872),7,A,7)
    ball((0,386,871),31,B,9,4)
    done()

def trim(d):
    open_set(d,'frieze')
    if d==0:
        cube((0,0,0),(29,729,492),L)
        for i in [-1,1]:
            cube((31,0,i*226),(38,782,29),G)
            cube((31,i*344,0),(38,29,461),I)
            for n in range(3):
                x,y,z=47,i*(87.+106*n),0.
                for k in range(2):
                    c=(x+5*k,y,z+109*k-28*n)
                    triangular([offset(c,0,-62,-115),offset(c,0,51,-115),offset(c,0,0,59)],16,I)
                beam((54,y,-186),(54,y,4),11,G,5)
        disc((22,-257,157),41,32,S,12)
        for n in range(7):beam((57,-338+n*101,-89+11*(n%3)),(57,-251+n*94,-119),8,F,5)
    elif d==1:
        # Reverse carving of a lunar procession on the dig wall.
        cube((0,0,0),(24,803,601),D)
        for s in [-1,1]:
            cube((13,373*s,0),(42,49,586),G)
            cube((13,0,285*s),(42,807,41),A)
        for n in range(7):
            y=n*101-293
            p=(13,y,106.+52*cos(pi*n/3))
            disc(p,42,21,G if n%2 else L,16)
            disc(offset(p,11,-23),34,16,D if n>0 else S,14)
            for k in [1,2,3]:
                z=-202.+46*k+17.*sin(2*n+k)
                cube((19,y,z),(31,77 if k%2 else 33,11),L if k==1 else S if n==2 else C)
        for i in range(2):cube((17,0,-211+i*37),(21,624,19),G)
    else:
        cube((0,0,52),(23,847,527),M)
        koi((61,0,11),.66,1,.29,B)
        for s in [-1,1]:
            cube((33,404*s,41),(39,27,533),F)
            cube((33,0,41+254*s),(39,832,29),L)
    done()
    open_set(d,'lintel')
    cube((0,0,0),(178,1004,88),D if d==2 else A)
    cube((47,0,41),(183,989,52),I if d==0 else G if d==1 else L)
    for s in [-1,1]:
        beam((84*s,-417,35),(84*s,417,35),16,S if d==2 else G,6)
        for j in range(3):
            cube((88*s,j*373-370,-16),(54,86,116),C if d==0 else L)
    if d==0:
        for j in range(11):
            pipe((84.,89*j-447.,-59),14.+4*(j%3),117+25*((2*j)%3),I,6,4)
    elif d==1:
        for j in range(8):jewel((102.,j*121-419.,38),39,47,41,F)
    else:
        for j in range(9):cube((98,j*94-381,-17),(26,51,23),S if j%3 else B)
    done()
def horizon(d):
    # Distant-only silhouette without tiny individual needles or bottles.
    open_set(d,'horizon',1)
    if d==0:
        pipe((0,0,279),42,558,M,6,18)
        for j in range(4):
            height=281.+125*j
            r=211-32*j
            contour((0,0,0),[(3,-5,height-63,r,r),(12,0,height+64,.71*r,.71*r),(11,17,height+166,9,9)],7,L,.16*j)
            contour((22,4,0),[(0,0,height+25,r*.8,r*.81),(2,9,height+29,r*.83,r*.83),(0,6,height+217,6,6)],7,I if j%2 else F,.05*j)
        pipe((0,0,838),42,138,I,6,1)
    elif d==1:
        for y in [-66,209]:
            cornice((0,y,0),246,171,0,702,161,111,L)
            cornice((0,y,0),159,108,701,116,11,9,G)
            for h in (128,309,415,596):cube((103-h*.058,y,h),(14,81,23),I)
            disc((83,y,631),27,32,S,7)
        for h in (110,302):cube((0,61,h),(43,429,30),A)
    else:
        cube((2,0,96),(47,927,391),D)
        for i in range(4):
            y=-337.+224.*i
            cube((26,y,108),(31,211,335),L if i%2 else M)
            for k in range(2):
                cube((44,y,32+77*k),(21,146,25),S if (i+k)%3==0 else B)
            cube((62,y,212),(52,216,34),F)
        for i in range(7):
            y=-389+129*i
            cube((51,y,246),(48,124,148+28*sin(i*7.)),B if i%2 else A)
            cube((85,y,244),(19,53,68),S if i%4 else L)
        cube((45,0,-77),(74,960,43),B)
    done()
