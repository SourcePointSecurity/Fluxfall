"""Two heights of cover plus props for the combat lanes."""
from Loom import *
def build(d):
    start(d,'barricade')
    if d==0:
        cube((0,0,67),(291,803,135),M)
        for k in range(-4,5):
            cube((0,88*k,72),(310,79,132),A if abs(k)%3 else C)
        for i in [-1,1]:
            cube((0,i*305,76),(318,35,147),G)
            cube((149*i,0,91),(22,812,29),I)
    if d==1:
        brassbox(0,0,23,313,805,55,45,D)
        brassbox(0,0,90,269,753,101,33,L)
        brassbox(0,0,139,298,796,16,27,G)
        for i in [-1,1]:
            for k in range(-2,3):beam((136*i,k*121,44),(136*i,k*121,123),22,F,5,14)
    if d==2:
        brassbox(0,0,69,305,788,142,46,M)
        for k in range(-4,5):
            brassbox(0,75*k,82,319,54,121,22,G if abs(k)%2 else C)
        cube((0,0,138),(248,798,18),D)
        for i in [-1,1]:
            cube((0,i*374,68),(263,59,132),A)
    done()
    start(d,'chestnut')
    # A miller's crate, lacquered ore box and reinforced accumulator.
    brassbox(0,0,98,344,448,198,37,(A,L,M)[d])
    for z in [18,181]:
        brassbox(0,0,z,365,465,34,30,D)
        brassbox(0,0,z+9,373,471,13,26,G)
    for i in [-1,1]:
        for j in [-1,1]:
            cube((166*i,203*j,98),(32,47,148),M if d==0 else G)
            cube((132*i,217*j,98),(44,27,148),A)
        if d==0:
            beam((173*i,-175,40),(173*i,183,149),15,M,5)
            beam((173*i,175,40),(173*i,-183,149),14,M,5)
            for z in range(3):
                cube((0,i*225,64+z*37),(239,17,25),M)
        if d==1:
            for n in range(-1,2):
                beam((167*i,110*n,55),(167*i,110*n,140),18,F,6,7)
            cube((0,i*219,94),(175,27,88),D)
            cube((0,i*229,104),(117,17,29),F)
        if d==2:
            for j in range(-3,4):
                cube((174*i,47*j,99),(17,26,112),C if abs(j)>1 else D)
            cube((0,i*225,113),(173,21,77),G)
            cube((0,i*233,112),(87,6,43),M)
        cube((88*i,0,201),(38,402,8),G if d!=0 else C)
    done()
    start(d,'sacks')
    if d==0:
        for i in range(-1,2):
            ball((0,i*121,44),(161,73,51),I,9,5)
            for n in [-1,1]:ball((n*131,i*121,61),(26,46,39),A,8,3)
            beam((3,i*121,65),(3,i*121,102),37,L,8)
    elif d==1:
        pipe((0,0,31),158,62,D,7,162)
        for i in range(-2,3):
            beam((-121,64*i,91),(121,64*i,91),27,L if i%2 else G,6)
    else:
        brassbox(0,0,44,309,392,87,48,D)
        for i in range(-3,4):
            beam((-125,46*i,81),(125,46*i,81),26,M if i%2 else A,8)
        for i in [-1,1]:cube((118*i,0,75),(45,357,64),C)
    done()
    start(d,'tree')
    if d==0:
        # Salt cedar with swept crowns above the shoulder line.
        beam((0,0,0),(51,28,395),59,M,9,21)
        for i,t in enumerate(spokes(7)):
            foot=(31,21,262.+i*23)
            tip=add(foot,add((32,0,139),polar(167-11*i,t)))
            beam(foot,tip,19,M,6,7)
            ball(tip,(175,137,68),L if i%3 else F,8,4)
            ball(add(tip,(24,41,42)),(139,125,93),L,7,3)
            for n in [-1,1]:leaf(tip,t+n*.91,173,23,124,26,G if i%2 else F,False)
        ball((51,0,642),(147,121,127),F,8,5)
    elif d==1:
        pipe((0,0,142),98,288,M,7,69)
        for i,t in enumerate(spokes(9)):
            base=polar(48,t,135)
            tip=polar(161+41*(i%3),t,446+i*31)
            beam(base,tip,28,L,6,63)
            beam(tip,add(tip,polar(31,t,113)),63,F,6,1.48)
            beam(add(base,(0,0,106)),add(tip,(0,0,87)),11,G,6,9)
        beam((0,0,244),(0,0,762),77,L,7,31)
    else:
        pipe((0,0,63),104,135,A,8)
        pipe((0,0,335),64,574,D,10,41)
        for i,z in enumerate([182,310,437]):
            pipe((0,0,z),64,52,G,10)
            for a in spokes(3,i*1.13):
                beam(polar(40,a,z),polar(138,a,z+69),33,M,6,22)
                beam(polar(138,a,z+69),polar(190,a,z+236),31,C,7,18)
                pipe(polar(190,a,z+236),25,41,G,7)
        pipe((0,0,674),32,205,A,8)
    done()
    start(d,'spray')
    for i,a in enumerate(spokes(11)):
        if d==0:
            leaf(polar(33,a),a,126+i%3*26,18,46+i%3*12,39,L if i%2 else F,False)
        elif d==1:
            beam(polar(44,a),polar(153,a,84+i%3*25),22,L if i%2 else F,5,4)
        else:
            cube(polar(109,a,26),(57,42,52),G if i%2 else M,a)
    done()
