from Craft import *
from Homes import strut,snowroof
from Props import coil

def bell(c,r,d,col=G):
    s=.59*r
    contour(c,[(0,0,0,r,r),(0,0,.13*d,r,r),(0,0,.28*d,.75*r,.75*r),(0,0,.75*d,s,s),(0,0,.94*d,.41*r,.41*r),(0,0,d,.16*r,.16*r)],14,col)
    for z,k in [(.19,.92),(.72,.64)]:pipe(offset(c,0,0,d*z),r*k,.057*d,A,14)
    ball(offset(c,0,0,-.04*d),.26*r,C,8,4)
def harp(p,w,h):
    x,y,z=p
    beam((x,y-w,z),(x,y+w,z),16,G,6)
    for i in range(-4,5):
        q=(x,y+i*w*.21,z-h*(1.-abs(i)*.13))
        beam((x,q[1],z),q,8,L if i%2 else G,6)
        ball(q,11,G,6,3)
def propeller(c,w,r):
    for i,t in enumerate(spokes(6)):
        start=add(c,radial(.25*r,t+.27))
        h=add(c,radial(.89*r,t+.06))
        beam(start,h,11,M,5)
        tri=[add(c,radial(r,t+.13)),add(c,radial(.28*r,t+.06)),add(c,radial(.86*r,t-.13))]
        triangular(tri,w,A if i%2 else G)

def portals(d):
    peak=d==0;dig=d==1
    open_set(d,'portal')
    # Aperture radius 4.7m or more through all jambs. Separate door
    # elements physically slide inside the masonry behind this return.
    for i in [-1,1]:
        if peak:
            strut(16,i*639,3,192,836,A)
            for z in [127,539,773]:
                cube((57,i*640,z),(134,209,53),L)
                cube((123,i*639,z),(14,177,26),G)
            for z in [280,408]:jewel((114,i*640,z),26,57,58,I)
            bell((153,i*563,741),66,115,G)
            beam((13,i*596,810),(53,0,987),32,C)
            cube((62,i*756,309),(41,42,596),M)
        elif dig:
            cornice((63,i*678,0),219,344,0,912,154,284,A)
            for z,c in [(49,M),(738,G),(861,L)]:cube((72,i*689,z),(242,368,79),c)
            cube((161,i*676,402),(54,171,552),L)
            for k in range(6):
                jewel((182,i*675,211.+76*k),32,49,36,I if k%2 else G)
            beam((74,i*739,818),(124,i*247,950),31,G,7)
            triangular([(131,i*716,726),(131,i*299,747),(131,i*389,911)],33,M)
        else:
            cube((34,i*654,421),(144,282,838),D)
            cube((87,i*507,417),(66,65,802),A)
            for y in (522,728):
                cube((135,i*y,411),(31,37,755),F if y==522 else B)
            for j in range(9):
                cube((128,i*626,78.+84*j),(39,82,64),C if j%2 else B)
                disc((157,i*621,76+84*j),21,21,S if j%3==1 else M,8)
            coil((191,i*590,829),106,L)
    cube((11,0,810),(119,1644,233),M if peak else A if dig else D)
    for z in (706,949):cube((81,0,z),(125,1756,37),I if peak else G if dig else B)
    for i in [-1,1]:
        for k in range(4):
            y=(249+119*k)*i
            if peak:beam((123,y-52,702),(123,y+25,859),17,C,5)
            elif dig:jewel((121,y,751),28,41,34,I)
            else:stroke2((116,y,796),[(-42*i,-68),(27*i,0),(-47*i,64)],15,F)
    done()
    open_set(d,'crest')
    disc((31,0,0),229,95,D,18)
    bezel((87,0,0),218,25,36,C if peak else G if dig else F,20)
    bezel((97,0,0),179,11,32,I if peak else L if dig else B,20)
    for i,t in enumerate(spokes(12)):
        jewel(radial(224,t,103),26,17,19,G if i%3 else S)
    logo(d,(128,0,0),157,S,G if d!=2 else B)
    done()
    open_set(d,'flag')
    # Tall painted socket attached to a wall.
    cube((7,0,-78),(58,149,409),M)
    cube((53,0,56),(52,646,61),G if dig else A)
    for s in [-1,1]:
        beam((29,0,-164),(53,s*260,54),23,L,6)
        beam((55,s*312,54),(55,s*364,54),47,G if not d==2 else F,7,36)
        disc((48,61*s,72),21,57,I if dig else S)
    done()
    open_set(d,'flap')
    # A rigid weighted pennant bent around a transverse batten. Local
    # hinge is at the broad edge, including the two suspension loops.
    for j in range(7):
        y=56*j-168
        h=582.-85.*abs(j-3) if not dig else 381.+18*j
        if d==2:h=324.+73.*(j%2)
        path=[]
        for a in range(9):
            x=12*cos(j*2.46)+21*sin((a/8)*4.)+3.12*a
            path.extend([(x+ox,y+ay,-a*h/8.)for ox,ay in [(-3.7,27),(3.7,27),(3.7,-27),(-3.7,-27)]])
        extrusion(path,9,4,C if peak and j%2 or dig and j%3 else L if d!=2 else B if j%2 else F)
        beam((x,y-26,-h),(x,y+26,-h),9,G,6)
        if peak:
            pipe((x,y,-h-19.),17.,26,G,6,7)
            ball((x,y,-h-35.),7,S,5,2)
        if dig:jewel((x,y,-h-26),18,17,29,F)
        if d==2:
            jewel((x,y,-h-11),11,19,26,I)
            cube((38,y,-126),(38,9,147),S)
    for s in [-1,1]:
        hoop((0,141*s,12),79,15,21,G,12,(1,0,0),(0,0,1))
    done()

def station(d):
    # Transit buildings provide a physical lower envelope. The exposed
    # bullwheel at the front runs independently of the overhead car.
    open_set(d,'station')
    cube((0,0,374),(1265,1510,747),A if d==1 else M)
    for side in [-1,1]:
        for u in [-1,1]:
            strut(557*side,u*681,0,151,822,A)
            if d==2:cube((615*side,692*u,348),(42,93,618),F)
        for k in range(6):
            t=182*k-456.
            cube((t,side*756,421),(144,45,462),D)
            for z in [229,347,466,583]:
                cube((t,side*786,z),(130,22,74),C if d==1 else F if k%3 else B)
        for z in (62,679,770):
            cube((0,0,z),(1308,1562,66),L if d==1 else C if d==0 else A) if side>0 else None
        cube((633,side*299.,235),(32,563,447),D)
        for j in range(5):
            y=side*(68+114*j)
            cube((656,y,231),(31,83,407),L)
            for z in [104,166,228,290,352]:
                cube((672,y,z),(98,86,21),I if z==228 else A if d!=2 else B)
    if d==0:
        snowroof(657.,871.,537.)
        for i in [-1,1]:
            for j in range(5):
                beam((411-217*j,741*i,670),(411-217*j,853*i,811),21,G,6)
    elif d==1:
        cornice((0,0,0),1371,1585,717,212,890,970,L)
        for k in range(7):
            y=k*160.-480.
            beam((321,y,743),(327,y+31,936),41,G,7)
        cube((0,0,922),(998,1324,55),A)
    else:
        cube((0,0,843),(1421,1697,122),D)
        for i in [-1,1]:
            cube((0,815*i,884),(1343,84,101),B)
            for j in range(9):cube((j*140-560.,850*i,877),(103,41,49),S)
    done()
    open_set(d,'axle')
    disc((61,0,0),236,129,D,24)
    for i in [-1,1]:
        beam((4,441*i,-258),(61,0,0),42,L,6)
        beam((4,351*i,294),(61,0,0),32,A,6)
    bezel((102,0,0),271,39,53,G if d==1 else C if d==0 else B,26)
    done()
    open_set(d,'spool')
    bezel((45,0,0),204,28,84,A if d!=2 else F,19)
    bezel((85,0,0),173,9,37,G,28)
    for j,a in enumerate(spokes(12)):
        beam(radial(52,a,60),radial(189,a+.22,57),12,L if d==1 else G,6)
        disc(radial(206.,a,84),11,44,S if j==0 else D,7)
    disc((1.,0,0),31,53,D,9)
    disc((68.,0,0),61,106,M,12)
    disc((134.,0,0),31,56,G if d!=2 else B,9)
    done()

def alpine_tower():
    d=0
    open_set(d,'shrine')
    cube((0,0,394),(1168,1297,763),I)
    for i in [-1,1]:
        for j in [-1,1]:
            strut(510*i,582*j,0,179,884,A)
            for z in [101,191,620]:cube((559*i,615*j,z),(84,142,66),C)
        for j in range(5):
            cube((568*i,172*j-339.,392),(61,147,312),L)
            cube((606*i,172*j-339.,392),(39,81,216),D)
            cube((184*j-348.,661*i,477),(144,44,371),C)
        for y in [-1,1]:
            bell((138*i,666*y,234),88,157)
    for z in [72,731,818]:cube((0,0,z),(1213,1374,51),C if z!=818 else L)
    done()
    open_set(d,'array')
    for y in [-1,1]:
        for x in [-1,1]:
            strut(479*x,501*y,-826,111,822,A)
            beam((469*x,473*y,-172),(473*x,181*y,98),37,A,6)
    for i in range(4):
        yaw=pi*.5*i
        beam(polar(520,yaw,0),polar(520,yaw+pi/2,0),41,C,6)
    contour((0,0,0),[(0,0,0,1005,1005),(0,0,60,941,941),(0,0,145,746,746),(0,0,427,333,333),(0,0,537,191,191)],8,L,0.,pi/8)
    for j,t in enumerate(spokes(8,pi/8)):
        beam(polar(961,t,7),polar(192,t,537),39,I,6)
        ball(polar(953,t,-51),64,G,7,4)
        beam(polar(945,t,8),polar(953,t,-77),14,G,5)
    for z,r,co in [(0,957,M),(72,921,I),(515,222,C),(589,168,L)]:pipe((0,0,z),r,43,co,8)
    pipe((0,0,656),91,166,M,8)
    ball((0,0,711),123,G,12,6)
    pipe((0,0,862),35,201,G,8,5)
    done()
    open_set(d,'rotor')
    # A revolving open carillon nested inside the four fixed uprights.
    for z,r in [(-309,390),(296,426)]:hoop((0,0,z),r,51,47,A,24)
    for j,t in enumerate(spokes(8)):
        beam(polar(381,t,-310),polar(421,t,297),17,C,7)
        bell(polar(327,t,-124.),100 if j%2==0 else 81,175)
        beam(polar(327,t,41),polar(414,t,285),12,G,7)
    bell((0,0,-157.),205,348)
    pipe((0,0,244),42,205,M,9)
    for i in range(4):beam((0,0,273),polar(407,pi*.5*i,287),22,G,7)
    done()

def sun_dial():
    d=1
    open_set(d,'shrine')
    for z,h,w,l,co in [(0,94,1251,1400,M),(94,104,1187,1322,G),(198,161,1099,1270,A),(352,304,1050,1190,A),(652,135,1121,1246,G),(787,122,1204,1331,M)]:
        cornice((0,0,0),w,l,z,h,w-45,l-62,co)
    for ix in [-1,1]:
        for iy in [-1,1]:
            cornice((481*ix,532*iy,0),248,280,81,853,126,128,L)
            for k in range(5):
                cube((547*ix,562*iy,217+124*k),(64,114,79),F if k==3 else C)
        for k in range(9):
            y=k*109.-438.
            jewel((542*ix,y,492),81,41,119,G if k%2 else M)
            cube((y,601*ix,462),(69,34,293),L if k%2 else I)
        for z in [317,731,781]:cube((0,0,z),(1151,1264,32),D) if ix==1 else None
    done()
    open_set(d,'array')
    # The excavation finished just in time for an eclipse. Cast shadows
    # from the two angular cheek plates frame the needle, planets, scale.
    for side in [-1,1]:
        for x in [-151,151]:
            triangular([(x,side*950,-714),(x,side*57,941),(x,side*572,-712)],113,A)
            beam((x,side*914,-718),(x,side*31,903),52,G,6)
            beam((x,side*578,-719),(x,side*24,822),25,L,5)
            for k in range(8):
                y=(867-k*99)*side
                cube((x,y,-626+179*k),(163,85,124),M if k%3 else I)
        beam((283,959*side,-773),(-235,959*side,-773),32,G,6)
        jewel((247,778*side,-564),67,54,93,F)
    for r in [671,744]:bezel((313,0,0),r,39,128,G if r==671 else L,48)
    for i,t in enumerate(spokes(48)):
        beam(radial(617,t,324),radial(732+(i%3)*21,t,324),13,I if i%6 else S,5)
    cube((0,0,-730),(631,2008,124),C)
    beam((-168.,0,-767.),(-168.,0.,7.),62.,L,8)
    disc((98.,0.,0.),57,555,G,14)
    done()
    open_set(d,'rotor')
    # Ecliptic ring face lies in YZ at X+490. The inner model rotates
    # independently from the stationary sunstone.
    p=(480.,0,0)
    bezel(p,555,53,91,L,52);bezel(p,452,16,44,G,39)
    for j,t in enumerate(spokes(12)):
        b=add(p,radial(523,t))
        jewel(b,61,47,51,G if j%3 else F)
        beam(add(p,radial(399,t-.16)),b,21,C,6)
    for k,t in enumerate(spokes(3)):
        end=add(p,radial(349,t))
        beam(add(p,radial(51,t+.5)),end,26,A,6)
        ball(end,89,L,11,6)
        bezel(end,101,21,34,G,19)
        disc(offset(end,69),45,45,S,12)
    ball(p,179,I,22,10)
    bezel(offset(p,62),198,29,46,G,29)
    for i,t in enumerate(spokes(18)):
        triangular([add(p,radial(188,t+.13)),add(p,radial(277,t)),add(p,radial(188,t-.11))],14,G if i%2 else C)
    disc(offset(p,150),105,59,L,27)
    logo(1,offset(p,204),104,G,S)
    done()

def market():
    d=2
    open_set(d,'shrine')
    cube((0,0,461),(1162,1326,922),D)
    for j in [-1,1]:
        cube((543*j,0,514),(163,1368,413),M)
        for i in [-1,1]:
            for k in range(2):
                z=229+437*k
                cube((512*j,560*i,z),(229,106,410),A)
                cube((596*j,566*i,z),(81,143,281),B)
                for x in range(3):
                    cube((455*j,627*i,z-116+x*72),(74,33,53),S if x==0 else F)
        for z in [106,241,721,811]:
            cube((0,j*675,z),(1158,42,63),L if z<700 else C)
        for n in range(7):
            x=-493+n*163.
            disc((616*j,x,437),71,74,D,14)
            disc((653*j,x,437),36,17,F if n%2 else B,10)
            cube((x,j*688,463),(123,58,338),L)
            cube((x,j*719,463),(17,26,314),B if n%2 else F)
    cube((0,0,881),(1223,1415,96),A)
    done()
    open_set(d,'array')
    # Circular rooftop sign with a catwalk, static outer lights and a
    # school of cranked fish in parallax. Advertising geometry is physically
    # above playable height.
    disc((0,0,0),761,191,D,36);bezel((90,0,0),723,45,116,B,35)
    bezel((121,0,0),627,14,91,F,36)
    for i,t in enumerate(spokes(32)):
        b=radial(712,t,177)
        jewel(b,32,21,21,F if i%3 else S)
    for side in (-1,1):
        beam((0,0,0),(-411,side*644,-804),66,M,8)
        cube((47,side*821,-226),(92,111,866),M)
        cube((98,side*846,-236),(42,81,901),C)
        for j in range(6):disc((113,side*796,72-128*j),49,94,S if j%2 else G,8)
    logo(2,(139,0,0),272,B,S)
    # The market machine is a rim drive set over a fixed shop sign.
    bezel((137.,0.,0.),508,41,91,L,38)
    for t in spokes(8,pi*.125):disc(radial(508,t,181),29,52,G,9)
    done()
    open_set(d,'rotor')
    bezel((223.,0.,0.),506,16,30,C,32)
    # Twin fish in a large rotating rose around the savoury-broth stall.
    for j,t in enumerate([0.,pi]):
        p=(273.,0.,396.*(-1 if j else 1))
        if j==0:logo(2,p,288,Q,B)
        else:
            for h in [1.,-1.]:
                stroke2(p,[(-278.,0),(-143.,h*74.),(-47.,h*36.),(67.,h*133.),(208.,h*104.),(288.,0.)],17,Q)
            disc(offset(p,47,141,30),28,28,I,12)
        for k in range(7):
            a=t+1.123*k*.18
            ball(radial(429.,a,271.),25.-k*2.8,F if j else B,8,3)
    bezel((248.,0.,0.),506,27,33,C,32)
    for i,t in enumerate(spokes(20)):
        beam(radial(521,t,226),radial(575,t+.07,252),16,F if i%3 else B,5)
    done()
