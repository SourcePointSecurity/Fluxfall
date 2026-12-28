"""Lush working valley. Blender 5.3. All measurements centimetres in actor-local XYZ."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
from Builder import *
import Builder as kit

def place(x,y,z=0):
    write((x*1600,y*1600,z))
def full(c,w,h,t,z,r,col):
    leaf(c,t,w,h,z,r,col)
def sprout(c,t,n=4,h=79):
    for i,a in enumerate(spokes(n,t)):
        leaf(c,a,42+11*(i%2),16,66-(i%2)*18,h*.20,F if i%2 else A,False)
    beam(c,add(c,(0,0,h)),3,L,5)
    q=add(c,(0,0,h))
    for j,a in enumerate(spokes(5,t)):leaf(q,a,26.,9.,13,6,B if j%2 else C,False)
    ball(add(q,(0,0,9)),8,G,5,2)
def garden():
    setup(0,'stem')
    for r,h,c,k,z in [(106,22,M,110,11),(110,55,A,87,48),(96,8,I,96,75),(87,48,M,112,102),(111,9,G,111,123),(99,9,D,99,126)]:
        pipe((0,0,z),r,h,c,12,k)
    for t in spokes(6,.2618):
        cube(polar(96,t,80),(21,14,90),C,t)
    pipe((0,0,245),40,246,M,9,28)
    pipe((0,0,380),27,95,L,9,23)
    for i,t in enumerate(spokes(7)):
        p=polar(70,t,124)
        beam(p,polar(23,t+.95,213),15,L if i%2 else F,5,6)
        leaf(p,t+.5,34,11,31,18,A,False)
    for j in range(6):pipe((0,0,145+j*39),42-j*2,13,C if j%3 else G,9)
    for j,t in enumerate(spokes(6)):
        p=polar(76,t,350+25*(j%2))
        beam((0,0,287),p,14,M,5,9)
        beam(p,polar(110,t+.25,421),10,M,5,6)
        if j%2:ball(polar(79,t,340),(17,17,31),C,6,3)
    place(0,0)
    setup(0,'grove')
    ball((0,0,22),(130,130,53),M,9,3)
    for i,a in enumerate(spokes(13)):
        b=polar(29,a,14)
        w=193+29*(i%3)
        leaf(b,a,w,48,-64-22*(i%3),85,A if i%3==0 else L)
        beam(b,polar(96,a,71),6,M,4,4)
        if i%2:
            p=polar(152,a,54)
            beam(p,add(p,(0,0,-95)),4,M,4,2)
            ball(add(p,(0,0,-104)),(19,19,34),B if i%3 else C,6,3)
            pipe(add(p,(0,0,-133)),8,15,G,5)
    for i,a in enumerate(spokes(10,.19)):
        leaf((0,0,60),a,147+32*(i%3),53,68-38*(i%3),67,F if i%2 else L)
    for i,a in enumerate(spokes(6,.25)):
        leaf((0,0,60),a,62,31,128+29*(i%2),44,G if i%3==0 else F)
    place(0,0,413)
    setup(0,'fern')
    cube((0,0,48),(373,179,94),M)
    cube((0,0,34),(384,188,22),C)
    cube((0,0,82),(392,188,14),I)
    for s in (-1,1):
        cube((0,s*92,61),(92,12,11),G)
    for i in range(5):
        x=i*66-132
        for j,t in enumerate(spokes(6,i*.81)):
            leaf((x,0,87),t,48+(i+j)%4*11,19,42+j%3*11,26,L if j%2 else F,False)
        if i%2:sprout((x,0,100),i,3,75)
    place(1,0)
    setup(0,'iris')
    pipe((0,0,1.4),285,1.9,M,20)
    hoop((0,0,2.1),284,13,1.5,A,20)
    hoop((0,0,2.3),230,4,1.5,L,20)
    for j,t in enumerate(spokes(4,.47)):
        v=polar(175,t,3.1+j*.19)
        pipe(v,49,1.7,L,8)
        if j%2:pipe(add(v,(0,0,1.5)),29,1.,F,6)
        leaf(v,t,48,11,8,12,B,False)
        leaf(v,t-1.,44,13,7,10,G,False)
    place(2,0)
    setup(0,'fruit')
    for i,t in enumerate((-.59,.56)):
        leaf((0,0,1.9),t,64,16,1.5,1.2,G if i else F,False)
    pipe((2,0,2.1),12,2.2,S,6)
    place(3,0)
    setup(0,'basket')
    pipe((0,0,-57),37,49,C,8,59)
    hoop((0,0,-33),59,11,10,G,10)
    for i,t in enumerate(spokes(4)):
        p=polar(51,t,-36)
        beam(p,(0,0,0),3,D,5)
        leaf(p,t,78,23,-71,69,L if i%2 else F)
        leaf(p,t+.27,48,12,-124,61,A)
    sprout((0,0,-47),.3,4,53)
    place(4,0,201)
    setup(0,'reed')
    for i,a in enumerate(spokes(9)):
        p=polar(i*7,a,1)
        leaf(p,a,38,14,13+i*2,11,L if i%2 else A,False)
        if not i%3:leaf(p,a+.43,18,8,39,6,F,False)
    place(5,0)


def industry():
    # Pavilion. A layered weathered oval collar with an open petal roof
    # lets direct light trace the rim and stripes on the floor.
    setup(1,'glass')
    for h,r,c in ((0,775,D),(15,803,C),(19,781,G),(146,513,A),(250,189,M),(266,198,F)):
        hoop((0,0,h),r,28,14,c,24)
    for i,t in enumerate(spokes(16,pi/16)):
        path=[polar(800,t,8),polar(514,t,146),polar(190,t,251)]
        stroke(path,10,I,5)
        if i%2==0:
            q=polar(770,t,10)
            leaf(q,t+pi,450,105,141,58,L,True)
            ball(add(q,(0,0,-5)),(27,27,41),C,6,3)
    place(0,1)
    setup(1,'lintel')
    for s in (-1,1):
        cube((0,s*566,225),(82,112,450),I)
        for z in (68,356):cube((0,s*559,z),(104,129,54),L)
        cube((0,s*505,227),(38,18,149),G)
        beam((0,s*519,322),(0,s*314,438),28,M,6)
    cube((0,0,431),(79,1082,76),C)
    for k in range(-4,5):cube((0,k*96,388),(88,62,34),G if not k else M)
    place(1,1)
    setup(1,'viaduct')
    ribpath([(0,450*cos(a*pi/16),364+171*sin(a*pi/16)) for a in range(17)],41,49,I)
    ribpath([(0,448*cos(a*pi/16),349+162*sin(a*pi/16)) for a in range(17)],48,16,L)
    for s in (-1,1):
        cube((0,s*459,342),(55,90,82),M)
        beam((0,s*475,356),(0,s*491,502),12,C,6)
        ball((0,s*488,510),27,G,6,3)
        cube((0,s*466,234),(45,42,222),G)
    cube((0,0,515),(66,101,73),M)
    cube((0,0,479),(37,55,29),S)
    place(2,1)
    setup(1,'ladder')
    for s in (-1,1):cube((0,s*54,165),(14,11,330),M)
    for j in range(9):cube((0,0,44+j*29),(13,104,11),C)
    place(3,1)
    setup(1,'grille')
    cube((78,0,0),(16,108,112),D)
    for i in range(-3,4):cube((91,0,i*14),(14,96,8),A if i else S)
    for s in (-1,1):cube((91,56*s,0),(13,9,109),C)
    place(4,1,82)
    setup(1,'barrel')
    for s in (-1,1):
        c=(s*59,0,0)
        pipe(add(c,(0,0,69)),54,138,L if s>0 else A,10)
        for z in (13,106,132):pipe(add(c,(0,0,z)),58,13,G if z==106 else M,10)
        pipe(add(c,(0,0,140)),30,9,C,10)
        pipe(add(c,(18,0,146)),12,10,D,8)
    place(5,1)
    setup(1,'crate')
    cube((0,0,65),(251,152,130),D)
    cube((0,0,54),(256,156,69),A)
    for i in range(-2,3):
        cube((i*49,0,111),(39,158,29),G if not i else C)
    for side in (-1,1):
        cube((side*80,0,66),(21,161,132),L)
        cube((side*119,0,134),(19,131,9),M)
        cube((0,side*79,65),(95,9,24),D)
        cube((0,side*84,65),(47,4,7),I)
    place(6,1)
    setup(1,'path')
    for s in (-1,1):
        cube((0,s*68,1.93),(168,23,.94),C,-s*.85)
        cube((-39,s*68,2.03),(149,12,.84),G,-s*.85)
    place(7,1)
    setup(1,'rope')
    pipe((0,0,9),57,18,M,8)
    pipe((0,0,47),29,73,C,8)
    pipe((0,0,87),41,12,G,8)
    place(8,1)
    setup(3,'weather')
    pipe((0,0,414),71,806,M,6,27)
    for z in (122,450,703,802):pipe((0,0,z),81,25,C,6)
    for j,a in enumerate(spokes(4)):
        t=polar(320,a,292)
        beam(t,(0,0,91),11,D,4)
        beam(t,(0,0,618),8,I,4)
        leaf((0,0,542),a,364,89,93,185,F,False)
    place(0,2)
    setup(3,'shelf')
    pipe((0,0,-220),126,910,D,7,517)
    pipe((0,0,177),498,141,A,7,502)
    pipe((0,0,270),512,64,L,7,441)
    for i,t in enumerate(spokes(6)):
        p=polar(377,t,295)
        beam(p,add(p,(0,0,-760+i*41)),63,M,5,14)
        q=polar(259,t,287)
        leaf(q,t,281,108,145,34,F if i%2 else L,False)
    place(1,2)
    setup(3,'shoal')
    for i,t in enumerate(spokes(5)):
        h=244+i*23
        p=polar(242,t,h)
        beam(p,add(p,(0,0,-355-i*15)),24,D,5,56)
        for j,y in enumerate(spokes(4,i)):
            leaf(p,y,231,99,-22,105,L if j%2 else F,False)
    place(2,2)
    setup(3,'cloud')
    for j,a in enumerate(spokes(6)):
        ball(polar(338,a,35*(j%3)),(379,361,185+j*26),A if j%2==0 else B,6,3)
    ball((0,0,174),(441,460,287),B,6,3)
    place(3,2)


def plinth(shape):
    # Socket and stem run to z=466. Outside moving sections start at 473.
    for r,z,d,r2,col in [(209,18,36,217,M),(217,51,30,195,C),(185,107,106,148,L),(154,168,21,151,I),
                          (136,186,18,135,C),(118,214,42,82,A),(95,252,51,93,D),(98,288,21,91,G),
                          (81,336,89,69,M),(90,384,18,90,C),(66,404,25,66,L),(84,426,18,78,M),
                          (66,446,22,57,G),(40,460,16,36,D)]:
        pipe((0,0,z),r,d,col,14 if shape==1 else 17,r2)
    for i,t in enumerate(spokes(12)):
        p=polar(198,t,57)
        beam(p,polar(129,t+.04,177),15,G if i%3==0 else M,6,11)
        ball(polar(174,t+.24,113),15,F if i%3 else S,6,2)
        cube(polar(199,t,63),(29,29,25),A,t)
        if not i%2:beam(polar(105,t,194),polar(78,t,382),12,I,6,9)
        cube(polar(91,t,335),(9,14,61),S if not i%3 else L,t)
    hoop((0,0,386),107,19,13,I,20)
    hoop((0,0,447),79,10,9,M,20)

def machines():
    # Golden rain collector, with a fixed water harp under the crown.
    setup(1,'weir')
    plinth(0)
    for i,a in enumerate(spokes(8)):
        p=polar(143,a,139);q=polar(289,a,386)
        stroke([p,polar(186,a+.17,239),q],12,M,6)
        for h in range(3):
            t=a+h*.098;beam(polar(133,t,154),polar(251,t,362),2.8,C,5)
            pipe(polar(252,t,361),7,22,G,6)
        leaf(p,a,107,37,189,41,F)
        ball(q,(24,24,36),I,8,3)
        beam(q,polar(184,a+.28,425),9,A,6)
    hoop((0,0,392),290,22,16,C,32)
    hoop((0,0,418),196,32,15,G,24)
    place(-2,0)
    setup(1,'ladle')
    pipe((0,0,33),66,56,M,12,94)
    pipe((0,0,96),91,75,L,12,37)
    pipe((0,0,200),24,155,C,12)
    for j,t in enumerate(spokes(8)):
        a=t+.36
        z=127.+j%2*108.
        v=polar(337.,a,z)
        stroke([polar(43,t,43),polar(152,t,51),v],13,I,6)
        leaf(polar(42,t,26),a,287,43,z-43,44,F)
        pipe(v,29,27,C,8,66)
        hoop(add(v,(0,0,16)),69,14,10,G,12)
        pipe(add(v,(0,0,16)),54,5,Q,10)
        for h in range(3):leaf(v,a+h*.87-.87,83,22,79+h%2*28,13,L if h%2 else F)
    for n in (132,224,268):hoop((0,0,n),76,15,14,G,16)
    ball((0,0,319),(58,58,77),Q,9,5)
    for a in spokes(5):leaf(polar(33,a,213),a,39,24,199,31,I)
    place(-2,0,470)
    # Horizontal honeycomb cassettes. Rotating wing cage above them.
    setup(1,'hive')
    plinth(1)
    for i,t in enumerate(spokes(6)):
        a=polar(1,t);b=polar(1,t+pi/2)
        for j,(r,z,off) in enumerate([(157,269,0),(200,372,-55),(200,372,55)]):
            p=add(polar(r,t,z),mul(b,off))
            beam(p,add(p,mul(a,-106)),58,M,6,37)
            hoop(p,58,9,9,C,6,b,(0,0,1))
            if i%2==0 or j:
                beam(p,add(p,mul(a,6)),47,G,6,41)
                beam(add(p,mul(a,5)),add(p,mul(a,13)),14,S,6)
        beam(polar(183,t+.52,152),polar(240,t+.52,435),13,I,6,9)
    hoop((0,0,434),240,16,14,C,24)
    place(-2,1)
    setup(1,'reel')
    pipe((0,0,177),61,340,L,12,86)
    for z,r,c in [(16,82,D),(42,77,C),(266,98,M),(314,109,C),(337,101,I)]:
        pipe((0,0,z),r,19,c,12)
    for t in spokes(5):
        q=polar(288,t,289)
        beam(polar(53,t,92),q,18,I,7)
        beam(polar(87,t,303),q,11,A,6)
        p=polar(306,t,194)
        beam(p,q,22,M,7,12)
        pipe(p,41,118,G,8,51)
        ball(add(p,(0,0,-61)),(35,35,43),Q,7,4)
        for h in (149,189,257):hoop(polar(306,t,h),48,10,9,C,8)
        for s in (-1,1):
            leaf(q,t+s*.95,111,33,112,22,F)
            leaf(q,t+s*1.78,123,28,52,12,I)
    ball((0,0,367),(68,68,86),F,12,5)
    place(-2,1,470)
    # Stormcrown. Porcelain wind collectors with paired sweeping tines
    # and an iris of discharging vanes in indigo and sunlit terracotta.
    setup(2,'turbine')
    plinth(2)
    for i,t in enumerate(spokes(7)):
        c=polar(179,t,282)
        pipe(c,32,147,D,8,44)
        for j in range(5):pipe(add(c,(0,0,-40.+j*21)),41,11,L if j%2 else F,8)
        ball(add(c,(0,0,84.)),43,I,8,4)
        stroke([polar(157,t,164),polar(238,t,348),polar(188,t+.23,417)],12,C,6)
        beam(polar(81,t,282),c,10,G,6)
    hoop((0,0,425),210,53,27,L,21)
    hoop((0,0,441),211,26,8,I,21)
    place(-2,2)
    setup(2,'vane')
    pipe((0,0,107),74,204,M,9,105)
    hoop((0,0,183),123,33,24,I,18)
    for i,a in enumerate(spokes(9)):
        path=[polar(61,a,51),polar(160,a+.13,56),polar(289,a+.34,144),polar(330,a+.74,318)]
        stroke(path,10,C,6)
        # Cut porcelain sails follow the actual spiral, with a rolled hem.
        strip=[]
        for j in range(9):
            f=j/8
            t=a+.11+.67*f
            q=polar(106+236*f,t,81+255*f*f)
            side=polar(1.,t+1.570796)
            w=10+48*sin(pi*f)
            strip.extend(add(q,add(mul(side,v), (0,0,h))) for v,h in ((w,0),(0,12),(-w,0),(0,-9)))
        extrusion(strip,9,4,F if i%2 else B)
        ball(path[-1],18,Q,6,2)
        beam(polar(89,a,112),polar(91,a,302),7,I,6,5)
    ball((0,0,226),(97,97,109),Q,10,5)
    pipe((0,0,361),28,92,G,9,7)
    hoop((0,0,316),119,14,14,C,24)
    place(-2,2,470)


def craft():
    # Cargo beetle. Three old hydrogen cells, twin ballast fins and a
    # suspended gondola full of ceramic bulbs in protective copper cages.
    setup(1,'packet')
    ball((-31,0,52),(615,163,166),M,16,8)
    for i in range(-3,4):
        scale=sqrt(1-(i*.207)**2)
        hoop((i*127-31,0,52),174*scale,18,22,C if i%2 else I,24,(0,1,0),(0,0,1))
    for s in (-1,1):
        q=(18,s*144,86)
        ball(q,(398,86,108),L,12,6)
        for i in range(-2,3):hoop((18+i*117,s*144,86),105 if abs(i)!=2 else 89,13,21,G,12,(0,1,0),(0,0,1))
        beam((-398,s*83,4),(-711,s*254,149),25,C,6)
        leaf((-391,s*112,2),pi-s*.36,341,56,180,38,I)
        leaf((-437,s*55,6),pi-s*.27,321,48,-63,27,C)
        beam((341,s*74,-46),(390,s*115,-221),14,C,6)
        for x in (-245,-43,167):
            beam((x,s*144,12),(x,s*80,-199),8,I,5)
    cube((15,0,-205),(632,205,61),D)
    cube((15,0,-178),(616,209,24),C)
    cube((281,0,-169),(172,165,138),M)
    for s in (-1,1):
        for j in range(3):cube((242+44*j,83*s,-131),(29,9,45),S)
        cube((270,s*91,-212),(161,29,23),L)
    for x in (-210,-62,86):
        ball((x,0,-275),(62,62,83),F,8,4)
        for z in (-229,-297):hoop((x,0,z),68,14,15,G,10)
    ball((537,0,53),(66,84,92),C,9,4)
    ball((596,0,53),(23,47,47),S,9,4)
    place(-4,0)
    setup(1,'sail')
    pipe((0,0,20),77,28,M,12)
    for i,t in enumerate(spokes(3)):
        beam(polar(33,t,18),polar(295,t+.25,21),7,I,5)
        leaf((0,0,27),t+.14,322,41,32,7,F)
        ball(polar(301,t+.29,19),14,Q,5,2)
    place(-4,0,251)
    setup(1,'courier')
    ball((0,0,0),(68,39,38),G,10,5)
    for x in (-31,0,31):wheel(x,42 if not x else 38,8,8,D,14)
    for s in (-1,1):
        ball((43,s*23,4),(21,13,19),Q,8,4)
        for j in (1,-1):leaf((10*j,20*s,24),s*(1.59+.45*j),84,22,28,22,F)
        beam((-28,s*29,-14),(-17,s*31,-68),4,D,5)
    ball((0,0,-73),(33,34,37),F,8,4)
    hoop((0,0,-74),35,6,8,C,12)
    place(-4,1,274)

def cues():
    setup(1,'stamp')
    pipe((0,0,1.7),95,1.4,D,18)
    hoop((0,0,2.9),88,8,1.5,C,18)
    for j in range(3):
        a=j*pi*2/3
        arc((0,0,3.1),65,a+.13,a+1.92,12,1.8,Q,6)
    for t in spokes(6):
        cube(polar(97,t,2.5),(15,11,3),I,t)
        cube(polar(22,t,2.7),(28,11,2),Q,t)
    pipe((0,0,3.),14,1.65,G,6)
    place(0,-1)
    setup(0,'fruiting')
    for z,r,c in ((-48,22,M),(-41,26,G),(-31,21,C),(33,14,G),(39,9,F)):
        pipe((0,0,z),r,6,c,10)
    ball((0,0,-1),(26,26,36),Q,9,5)
    for t in spokes(6):
        stroke([polar(18,t,-38),polar(33,t,-6),polar(11,t+.49,33)],3,G,5)
        leaf(polar(4,t,33),t,35,10,13,11,F if t>3 else L)
    place(1,-1,150)
    setup(2,'wheel')
    hoop((0,0,0),51,8,13,I,18)
    for t in spokes(6):
        beam(polar(8,t,0),polar(70,t,0),6,G,5)
        cube(polar(68,t,0),(16,15,22),Q,t)
    pipe((0,0,0),15,16,M,8)
    pipe((0,0,7),11,6,Q,6)
    place(2,-1,140)
    setup(1,'chest')
    cube((0,0,31),(72,113,56),D)
    cube((0,0,33),(75,115,36),M)
    for x in (-31,31):
        for y in (-47,47):cube((x,y,9),(21,26,15),A)
        cube((x,0,52),(15,122,9),C)
    for y in (-48,48):
        cube((0,y,35),(81,15,53),G)
        cube((33,y,36),(16,16,13),L)
    cube((35,0,36),(12,52,23),L)
    cube((41,0,36),(3,39,8),Q)
    cube((0,0,59),(55,91,3),Q)
    beam((-37,-55,57),(-37,55,57),6,C,7)
    place(3,-1)
    setup(1,'lid')
    cube((37,0,9),(77,117,14),M)
    cube((37,0,21),(62,106,14),L)
    for y in (-48,48):
        cube((37,y,22),(69,14,19),C)
        cube((37,y,31),(49,12,6),I)
    pipe((37,0,29),16,5,G,8)
    place(3,-1,60)
    setup(1,'sign')
    # Crooked iris flag in a surveyor's sextant. Brass and linen faces, no text.
    for y in (-1,1):
        cube((0,76*y,170),(24,24,340),M)
        cube((0,76*y,341),(38,38,21),G)
        beam((0,76*y,322),(0,157*y,416),11,C,6)
        leaf((0,76*y,337),y*1.57,167,33,67,9,F)
    cube((0,0,222),(39,143,122),L)
    cube((0,0,133),(48,164,47),D)
    hoop((0,0,220),67,17,47,C,16,(0,1,0),(0,0,1))
    for x in (-1,1):
        hoop((24*x,0,220),38,10,6,S,12,(0,1,0),(0,0,1))
        cube((23*x,0,220),(8,43,43),I)
    place(4,-1)

if __name__=='__main__':
    from Regional import shadowmat,flora,stories,induction
    from Delta import delta
    garden();industry();machines();craft();cues();delta();shadowmat();flora();stories();induction()
    print(totals)
    if bpy:
        scene.frame_start=1;scene.frame_end=361;scene.render.fps=30
        for name,rate in zip(('ladle','reel','vane','sail'),(1,-2,3,-7)):
            obj=bpy.data.objects['estuary_'+name]
            for k in range(121):
                obj.rotation_euler.z=rate*k*pi/60
                obj.keyframe_insert(data_path="rotation_euler",frame=1+k*3)
        for name in ('grove','courier'):
            obj=bpy.data.objects['estuary_'+name]
            for k in range(121):
                obj.rotation_euler.x=.081*sin(k*.38)
                obj.rotation_euler.y=.055*sin(k*.55)
                obj.keyframe_insert(data_path="rotation_euler",frame=1+k*3)
        scene.frame_set(1)
        bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art/Estuary/Estuary.blend'))

