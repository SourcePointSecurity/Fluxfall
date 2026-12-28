"""Actual collision and ramp modules, deck inlays and team relays."""
from Loom import *
def build(d):
    stone=[A,L,M][d]
    start(d,'tile')
    if d==0:
        # Each floor tile is a limestone and timber octant inset.
        for i in [-1,1]:
            cube((0,i*475,.02),(934,6,.76),D)
            cube((i*475,0,.02),(6,935,.76),D)
            cube((i*116,-13,.015),(3,919,.62),M)
            for j in [-1,1]:
                lozenge((443*i,443*j,0.),68,68,.65,A)
        cube((-308,274,.1),(195,3,.76),M)
        cube((307,-127,.11),(208,4,.79),M)
    elif d==1:
        brassbox(0,0,.04,988,988,.64,97,D)
        brassbox(0,0,.31,974,974,.59,96,M)
        for i in [-1,1]:
            cube((0,467*i,.45),(653,5,.41),A)
            for j in [-1,1]:
                lozenge((405*i,405*j,.56),55,55,.69,A)
        lozenge((0,0,.5),216,300,.51,D)
    else:
        for i in [-1,1]:
            brassbox(244*i,0,.04,476,947,.6,41,M)
            cube((i*480,0,.37),(6,801,.38),D)
            for j in [-1,1]:
                cube((i*418,j*420,.51),(36,13,.63),A)
                cube((i*354,j*420,.51),(53,13,.63),A)
        cube((-276,308,.49),(181,12,.45),A)
    done()
    start(d,'tread')
    for j in [-1,1]:
        cube((0,j*366,0),(248,82,3.5),M)
        for i in [-1,1]:
            cube((i*68,j*365,1.81),(91,36,1.4),G if d!=1 else F)
    for i in [-1,1]:cube((i*91,0,.075),(13,644,2.7),D)
    if d==2:
        for j in range(-2,3):cube((0,112*j,0),(64,38,3),A)
    done()
    start(d,'arrow')
    for i in [0,1]:
        x=51-i*116
        for j in [-1,1]:
            cube((x,j*97,.11),(213,27,2.14),I if d==0 else F if d==1 else G,.43*-j*pi*.45)
    done()
    start(d,'rail')
    if d==0:
        for h,col in [(39,M),(84,A)]:cube((0,0,h),(255,22,19),col)
        cube((0,0,96),(255,25,8),I)
        for i in [-1,1]:cube((i*108,0,40),(27,31,81),M)
    elif d==1:
        cube((0,0,32),(255,31,64),M)
        cube((0,0,69),(255,31,14),A)
        cube((0,0,83),(255,43,20),L)
        cube((0,0,96),(255,31,8),G)
        for i in [-1,1]:cube((i*95,0,52),(24,36,37),G)
    else:
        cube((0,0,42),(255,28,84),D)
        cube((0,0,88),(255,32,19),C)
        cube((0,0,99),(255,34,6),A)
        for j in [-1,1]:cube((0,16*j,57),(188,6,11),G)
    done()
    start(d,'post')
    pipe((0,0,41),18,84,M,8,15)
    pipe((0,0,79),20,14,G,8)
    if d==0:
        pipe((0,0,97),24,22,A,8,18)
        pipe((0,0,115),20,18,I,8,9)
    elif d==1:
        pipe((0,0,110),15,51,L,6,4)
        pipe((0,0,96),24,24,G,6,21)
    else:
        cube((0,0,99),(40,39,34),M)
        cube((0,0,119),(35,31,15),C)
    done()
    start(d,'runner')
    cube((0,0,0),(493,18,2),A)
    for i in [-1,1]:cube((i*213,4,.144),(27,54,2.32),G)
    done()
    start(d,'plate')
    for r,b,h,col in [(273,33,3.5,D),(286,4,3.7,G),(256,8,3.94,G),(347,5,3,D),(720,8,2,A)]:
        hoop((0,0,.11),r,b,h,col,60)
    for a in spokes(24):
        cube(polar(313,a,.3),(33,9,3),G if d!=1 else F,a)
    for a in spokes(4):
        for j in [-1,1]:
            cube(tr((543,j*74,0),a),(298,16,3.11),A,a)
            cube(tr((627,j*74,.45),a),(93,7,3.6),G,a)
    done()
    start(d,'course')
    for j in [-1,1]:
        for r in [-1,1]:
            cube((r*226,j*439,.24),(348,8,1.91),A if d!=1 else L)
        cube((211,j*439,.47),(46,23,2.42),G)
    done()
    start(d,'wedge')
    lozenge((0,0,0),175,112,2.2,D)
    lozenge((0,0,1.04),141,92,1.15,G if d!=1 else F)
    lozenge((-15,0,1.68),88,50,1.26,M)
    done()
    start(d,'track')
    for i in [-1,1]:
        for j in range(4):cube((j*175-268,i*140,.25),(99,15,2.73),M,-.66*i)
    for j in range(-5,6):cube((-402,j*166,.87),(142,63,2.16),G if abs(j)>3 else A,.45)
    done()
    start(d,'pad')
    # Flush machined outline. Only Q lit at full strength in live defense.
    pipe((0,0,-.35),195,3.9,D,20)
    hoop((0,0,1.7),189,13,1.87,G,36)
    for a in spokes(8,pi/8):
        arc((0,0,2.15),161,a-.282,a+.282,11.8,1.49,Q,6)
        cube(polar(178,a+.389,2.25),(20,7,2),I,a+.389)
    for j in [-1,1]:
        for i in range(3):
            cube((68-i*66,49*j,2.61),(113,21,1.82),Q if i==0 else I,-.542*j)
    done()
    start(d,'brace')
    for j in [-1,1]:
        arc((0,0,.2),202,j*pi/2-.66,j*pi/2+.66,16,3.6,Q,11)
        cube((158,j*61,.2),(76,20,3.49),Q,-.75*j)
    done()

