"""Close-range relief, arch receding planes and larger graphic tile patterns."""
from Loom import *
def build(d):
    start(d,'fillet')
    # Trim on the OUTSIDE of each stair, changing from pegs to grille to struts.
    cube((0,0,0),(14,235,65),M)
    cube((5,0,-21),(12,241,8),G)
    if d==0:
        for j in [-1,1]:
            beam((9,99*j,-16),(9,0,24),4,I,5)
            cabochon((10,j*84,16),10,9,G,6)
    if d==1:
        for j in range(-2,3):
            beam((12,j*40-11,-18),(12,j*40+11,22),7,L if abs(j)==1 else F,5)
    if d==2:
        for j in range(-3,4):
            cube((9,30*j,1),(14,16,30),G if abs(j)>1 else C)
    done()
    start(d,'strut')
    # 10 m of retaining face. Thick web and contrasting ties etched below the lip.
    cube((-6,0,194),(18,1008,386),D)
    for h,col in [(64,A),(331,A),(296,G)]:
        cube((1,0,h),(11,1017,19),col)
    for j in [-1,1]:
        cube((4,476*j,199),(23,45,414),A)
        if d==0:
            for k in range(5):
                cube((5,412*j,88+44*k),(18,108,31),M)
            beam((5,363*j,263),(6,67*j,114),16,I,5)
            beam((5,351*j,104),(6,47*j,269),17,M,7)
        if d==1:
            for k in range(3):
                beam((10,j*(158+114*k),72),(13,j*(149+114*k),225),27,F if k%2 else L,6,8)
        if d==2:
            for k in range(3):
                beam((10,j*(108+114*k),72),(13,j*(169+114*k),279),25,C if k%2 else M,6)
        for h in [47,343]:cube((13,j*477,h),(15,71,66),G)
    gong((16,0,187),97,15,A,12)
    cabochon((9,0,187),63,21,L,10)
    cabochon((23,0,187),23,13,G,8)
    done()
    start(d,'orbit')
    # A single quarter-turn. Full radial motif stays under first-person play.
    low,high=.08,pi/2-.08
    if d==0:
        for j in [0,1]:
            arc((0,0,0),1490+21*j,low,high,8+j*3,.84,M if j==0 else G,19)
        for j in range(7):
            a=.197+.196*j
            cube(polar(1430,a,.04),(76,11,1.04),A,a)
            if j%2:
                lozenge(polar(1320,a,.14),112,61,1.06,G,a)
            else:
                lozenge(polar(1340,a,.14),94,51,1.06,M,a)
        for j in range(3):
            a=.388+j*.395
            for h in [-1,1]:
                lozenge(polar(1820,a+h*.05,.32),384,87,.91,M if j==1 else A,a+h*.31)
            lozenge(polar(1710,a,.32),166,72,.91,G,a)
    if d==1:
        for j in [0,1,2]:
            arc((0,0,.01),1570+j*34,low,high,27 if j==1 else 9,1.25,L if j==1 else G,21)
        for j in range(9):
            a=(1+j)*pi/20
            lozenge(polar(1281,a,0),417,143,1.,A,a)
            lozenge(polar(1281,a,.68),332,95,.66,L if j%2 else D,a)
            cube(polar(1727,a,.16),(84,71,1.1),G,a+pi*.25)
    if d==2:
        for j in [0,1]:
            arc((0,0,.08),1480+j*71,low,high,20,1.34,A if j==0 else D,18)
        for j in range(19):
            a=.106+j*.0756
            cube(polar(1514,a,.06),(37,66,1.25),G if abs(j-9)>5 else C,a+.1)
        for j in range(3):
            a=.368+.417*j
            lozenge(polar(1856,a,.15),334,240,1.22,M,a)
            lozenge(polar(1856,a,.81),224,140,.56,G,a)
    done()
    start(d,'works')
    if d==0:
        # Split-level timbers over a splash wheel.
        for i in [-1,1]:
            cube((-227,i*627,301),(513,138,638),M)
            beam((0,i*681,58),(0,i*172,911),57,A)
            cube((-163,i*822,761),(632,429,509),I)
            cube((-83,i*820,974),(886,571,117),C)
            cube((174,i*819,808),(43,253,97),L)
            for j in range(3):cube((201,i*(724+97*j),799),(31,17,122),G)
        cube((-47,0,1150),(388,2170,221),A)
        for r,w,c in [(484,91,M),(310,25,G),(179,116,I)]:gong((100,0,533),r,w,c,21)
        for a in spokes(12):
            tip=add((91,0,533),radial(522,a))
            beam((91,0,533),tip,23,M,6)
            cabochon(tip,67,256,A,6)
    if d==1:
        # Foundry reliquary, three facet prisms in an oxidised filigree case.
        for k in [-1,1]:
            brassbox(-70,k*871,731,389,267,1461,63,D)
            for i in range(3):brassbox(-70,k*871,330+519*i,444,330,88,54,G)
        brassbox(-204,0,630,110,1983,1307,42,D)
        for i in range(-3,4):
            z=1018-183*abs(i)
            beam((41,169*i,166),(11,i*196,z),119,L,6,93)
            beam((11,i*196,z),(-36,i*219,z+252),93,F,6,7)
            beam((119,169*i,184),(101,i*196,z),11,S if i%2==0 else G,5)
        for z in [152,1269]:brassbox(-73,0,z,376,2011,142,64,M)
        for y in [-1,1]:
            beam((116,y*746,1144),(142,0,1550),61,G,6)
            beam((7,y*712,1310),(3,y*398,1580),31,L,6)
    if d==2:
        # Thermal stacks under a row of ceramic heat sinks.
        for k in range(-3,4):
            pipe((-161,k*236,547),114,1111,A,9)
            for i in range(4):
                pipe((-161,k*236,218+i*236),125,46,C if i!=2 else G,9)
            beam((-57,k*236,122),(-55,k*236,802),24,G if k%2 else S)
        for z in [123,720,1051]:cube((-102,0,z),(306,1829,44),D)
        for j in [-1,1]:
            cube((0,j*919,589),(267,185,1178),M)
            cube((76,j*919,706),(196,155,384),C)
        cube((2,0,1256),(451,2100,164),A)
    done()
    start(d,'triumph')
    # Structures behind objective rings, well out of attack lanes.
    if d==0:
        for j in [-1,1]:
            beam((19,j*2211,0),(43,j*1763,2810),64,I,9)
            pipe((0,j*2100,920),164,1556,C,9,44)
            beam((55,j*1926,1866),(58,0,1097),16,M,6)
            for k in range(6):
                a=(k+.34)/6.
                base=(29,j*1936*a,1097+769*a)
                beam(base,add(base,(6,j*86,-207)),116,F if k%2 else C,4,9)
    elif d==1:
        for j in [-1,1]:
            beam((0,j*1630,-421),(0,j*1535,2670),211,M,7)
            beam((37,1689*j,2307),(77,0,3120),96,G,6)
            beam((-167,j*1612,2659),(-141,j*1143,3131),117,L,6,37)
            for i in range(7):
                x=j*(2474+i*47)
                beam((-133,x,0),(-220,j*(2113+i*175),2002-i*191),137,L if i%2 else M,6,9)
        gong((0,0,2560),392,46,L,26)
        cabochon((0,0,2560),107,147,G,8)
    if d==2:
        for j in [-1,1]:
            beam((0,j*1920,0),(0,j*1724,2550),131,A,6)
            cube((0,j*1898,721),(293,526,1419),D)
            for z in [1500,1710,1990]:
                cube((0,j*1780,z),(411,468,99),C)
            for i in range(5):
                beam((0,j*(317*i+44),2234),(0,j*(317*i+199),2601),46,G,6)
        for z in [2181,2630]:cube((0,0,z),(247,3889,161),D)
        cube((0,0,2400),(310,574,544),M)
        gong((162,0,2410),182,62,G,14)
    done()
