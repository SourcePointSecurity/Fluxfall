"""Distant town clusters, strata, hulls, and wildlife across the three wards."""
from Loom import *
def reef(i,d):
    for j,t in enumerate(spokes(3,1.31*i)):
        x,y,z=polar(410,t)
        if d==0:
            base=add((x,y,0),(197,33,0))
            beam(base,(x,y,890+73*i+320*j),393,M,7,178)
            pipe((x,y,821+73*i+320*j),211,73,L,7)
        if d==1:
            beam((x,y,0),(x-276,y+272,1140+219*i+577*j),311,M,7,42)
            beam((x+85,y,0),(x-218,y+200,1505+243*i+518*j),145,L,5,13)
        if d==2:
            cube((x,y,871),(761,648,1782),D)
            pipe((x,y,1665),443,114,M,9)
            for k in range(2):
                pipe((x+k*211,y,1870),117,1331,G if k==0 else C,9)
                pipe((x+k*211,y,2521),133,117,D,9)
def small_hull(c,length):
    for z,r,width,co in [(0,131,41,D),(90,226,157,C),(191,275,52,G)]:
        q=[(c[0]+y,c[1]+x) for x,y in [(length*.5,0),(.37*length,-r),(-length*.43,-r),(-.5*length,0),(-.43*length,r),(.37*length,r)]]
        shape(q,z+c[2]-width*.5,z+c[2]+width*.5,co)
    cube(add(c,(0,-147,302)),(355,496,236),I)
    cube(add(c,(0,-147,390)),(401,556,109),M)
    pipe(add(c,(0,-266,492)),89,284,C,6)
def build(d):
    start(d,'sea')
    if d==0:
        for k in range(4):
            cube((0,0,-65*k),(6600+k*402,9580+k*634,92),(F,L,A,M)[k],.008*k)
            for i in range(-3,4):
                cube((2511-1461*k+51*i,861*i+182*k,66),(18+14*k,186+49*i,10),I,.04*i)
    elif d==1:
        cube((0,0,-108),(6410,10011,191),L)
        for i in [-1,1]:
            for j in [0,1]:beam((0,2211*i,111),(1460*i,j*3234-2114,-117),157,G,10)
    else:
        for k in range(-2,3):
            cube((k*943,0,-830+abs(k)*86),(1028,8122,362),D)
            cube((k*943,0,-643+abs(k)*86),(112,8210,69),G if k%2 else M)
        small_hull((0,0,-371),4490)
    done()
    start(d,'stack')
    if d==0:
        for i,t in enumerate(spokes(6)):
            x,y,z=polar(1806,t)
            beam((x,y,0),(x+101,y-304,4590+i*352),1562,M if i%3 else D,6,765)
            beam((x+101,y-304,4550+i*352),(x+236,y-373,5341+i*352),819,A,6,657)
            pipe((x+224,y-376,5270+i*352),685,204,L,7,594)
            for u in [-1,1]:
                beam((x+211,y+u*256,5161+i*352),(x+244,y+u*256,5821+i*307),74,M,5)
                ball((x+211,y+u*256,5780+i*307),(376,307,212),L,6,2)
    elif d==1:
        for i,t in enumerate(spokes(6)):
            a=polar(1422,t,2730)
            beam(a,polar(1936,t,-405-i*315),1152,D,6,39)
            beam(add(a,(0,519,0)),polar(1983,t,-133-i*289),852,M,7,189)
    else:
        for i,t in enumerate(spokes(5)):
            a=polar(1460,t,0)
            h=5671+i*478
            cube(add(a,(0,0,h*.5)),(1651,1673,h),D,t)
            cube(add(a,(0,0,h)),(1898,1876,341),M,t)
            for k in range(3):pipe(add(a,(704*k-711,0,h+642)),212,1860,A if k%2 else C,8)
    done()
    start(d,'nimbus')
    if d==0:
        # Fair weather stacks, pooled below and billowing up from the lee side.
        for i in range(8):
            z=(701,230,1531,2730,227,1490,670,221)[i]
            u=1016+(i*419)%719
            ball((i*407-1582,i*1110-3936,z*.47),(1327+314*(i%3),u+715,621+z*.48),I,9,5)
        ball((0,530,-152),(2281,3906,716),I,9,4)
    if d==1:
        for j in range(-3,4):
            beam((117*j,621*j,810),(311*j,572*j,-746-218*abs(j)),469,L if j%3 else A,6,22)
    if d==2:
        # Armoured berth cranes high above the playable cranes.
        small_hull((0,0,0),4330)
        for i in [-1,1]:
            beam((0,422*i,317),(0,848*i,1549),107,A,7)
            for j in [-1,1]:
                beam((0,691*i,155),(601*j,868*i,1460),63,M,5)
                if i<0:continue
                ball((566*j,0,1510),(465,2232,502),C,12,6)
                for k in [-1,1]:
                    hoop((566*j,k*966,1510),447,51,86,G,12,(1,0,0),(0,0,1))
        cube((0,0,979),(623,2258,292),M)
        for k in range(-4,5):
            cube((79,k*185,141),(587,71,108),G)
    done()
    start(d,'needle')
    reef(3,d)
    if d==0:
        beam((0,0,22),(87,-71,3665),646,A,7,221)
        pipe((87,-71,3890),201,502,I,9)
        pipe((87,-71,4110),255,149,C,9,116)
    if d==2:
        cube((0,0,2870),(631,601,353),M)
        pipe((0,0,3734),48,1663,G,5)
        cube((0,369,4210),(89,741,292),C)
    done()
    start(d,'spire')
    pipe((0,0,1070),291,2197,D,9,188)
    for j in [0,1,2]:
        pipe((0,0,235+766*j),352-j*29,103,(C,G,M)[j],9)
        pipe((0,0,400+766*j),321-j*32,147,(I,L,A)[d],9)
    if d==0:
        ball((0,0,2200),(304,313,512),C,10,5)
        pipe((0,0,2833),61,931,A,8)
        cube((0,370,2984),(106,771,304),F)
    if d==1:
        beam((0,0,981),(0,0,-1130),451,D,8,41)
        beam((88,55,771),(125,211,-883),204,L,6,72)
    if d==2:
        pipe((0,0,2277),166,520,M,8)
        pipe((0,0,2600),282,140,C,8)
        pipe((0,0,2974),135,642,D,7)
        pipe((0,0,3330),171,71,G,8)
    done()
    start(d,'shell')
    if d==0:
        small_hull((0,0,0),2265)
        pipe((0,177,950),34,1510,M,6)
        for j in [-1,1]:
            beam((0,177,1577),(0,j*788,203),17,G)
        ball((0,0,2032),(657,1355,658),C,14,7)
        for i in [-1,1]:
            hoop((0,522*i,2032),623,46,93,I,14,(0,0,1),(1,0,0))
            beam((0,688*i,276),(0,522*i,1496),16,G,6)
        pipe((0,0,2690),121,71,I)
    if d==1:
        cube((0,0,417),(9621,2301,866),D)
        for i in range(-4,5):beam((1061*i,-839,220),(1011*i,883,-622),343,M,6,159)
    if d==2:
        small_hull((0,0,-171),2291)
        for i in [-1,1]:
            beam((0,i*392,-144),(0,i*737,1622),137,A,8,81)
            cube((0,i*511,718),(236,309,304),C)
        cube((0,0,1393),(291,1827,401),D)
    done()
    start(d,'cliff')
    reef(0,d)
    if d==0:
        beam((0,0,0),(0,88,3120),1370,M,8,791)
        pipe((0,88,3110),821,315,L,8)
    if d==1:
        for i in [-1,1]:
            beam((0,674*i,-187),(0,321*i,4160),844,D,6,342)
            beam((-66,617*i,407),(-636,790*i,3710),371,L,5,42)
    if d==2:
        cube((211,0,780),(1801,2356,1648),D)
        cube((0,0,1570),(2010,2541,217),M)
        for i in [-1,1]:cube((0,i*931,1730),(2112,142,103),G)
    done()
    start(d,'depot')
    cube((0,0,321),(746,1432,661),M)
    for j in [-1,1]:
        cube((125,j*666,490),(552,118,1011),D)
        cube((25,j*611,796),(798,274,389),(I,L,C)[d])
    for j in range(-3,4):cube((368,j*149,398),(24,122,262),(F,G,A)[d])
    cube((0,0,712),(827,1598,145),A)
    done()
    start(d,'skyline')
    for i in range(7):
        x,y=(i%2)*913,i*1096-3240
        h=2764+434*((i*3)%7)
        cube((x,y,h*.5),(1153,1310,h),D)
        cube((x,y,h-264),(1208,1341,127),M)
        if d==0:
            pipe((x,y,h+328),913,913,C,6,47)
        elif d==1:
            pipe((x,y,h+370),641,1049,L,5,23)
        else:
            for j in range(3):pipe((x+214*j,y+121*j,h+781),89,1724,G if j==0 else A,6)
    done()
    start(d,'swarm')
    if d==0:
        # A distant flock, carried by the updraft as a single mesh.
        for i in range(7):
            c=(i*173-481,(i%3)*273-287,(i%4)*93)
            ball(c,(49,22,19),I,6,3)
            for j in [-1,1]:
                beam(c,add(c,(-27,j*73,56)),13,I,5,21)
                beam(add(c,(-27,j*73,56)),add(c,(-103,j*144,23)),18,D,5,3)
    elif d==1:
        for j in range(-4,5):
            pipe((j*154,(j%3)*184,j%4*101),29,103,F,6,5)
            ball((j*154,(j%3)*184,j%4*101),(57,69,44),L,6,3)
    else:
        small_hull((0,0,0),1566)
        for i in [-1,1]:
            beam((0,i*453,60),(-503,i*572,72),41,M)
            pipe((-431,i*584,132),241,147,D,10)
            pipe((-431,i*584,44),180,51,F,10)
    done()

