"""Lane boundaries. Material language carries from near signage to gates."""
from Loom import *
def build(d):
    start(d,'arch')
    if d==0:
        # Wind arch shaped around a split hull spanning both moorings.
        for i in [-1,1]:
            beam((0,i*1670,-120),(0,i*1390,1340),174,I,9,114)
            beam((0,i*1670,-20),(0,i*1670,391),222,A,11,176)
            beam((0,i*1530,990),(0,i*780,1280),87,M,7,62)
            for j in [1,2,3]:
                pipe((0,i*(1695-81*j),j*317),180-j*12,49,C,10,163-j*11)
        for j in [0,1]:
            ribpath([(0,-1670+k*334,873+j*171+399*sin(k*pi/10))for k in range(11)],215,103,M if j==0 else A)
        for k in range(11):
            cube((0,-1670+k*334,952+399*sin(k*pi/10)),(211,62,236),G if k%2 else I)
        for i in [-1,1]:
            x=79*i
            stroke([(x,-1430+j*143,1580.-383*sin(j*pi/20))for j in range(21)],15,C)
        for i in range(-5,6):
            y=i*212;z=1250+211*cos(y/980)
            cube((0,y,z+61),(274,134,72),I)
    elif d==1:
        for i in [-1,1]:
            brassbox(0,1560*i,778,441,552,1740,88,D)
            for j in range(4):
                brassbox(0,1560*i,j*390+69,522,577,103,72,G if j==3 else L)
            for j in [-1,1]:
                beam((201,i*1560+j*146,80),(207,i*1560+j*115,1465),58,L,5,33)
            beam((0,1560*i,1260.),(0,945*i,1460),170,G,8)
            pipe((0,1560*i,1910),273,727,L,6,29)
        for k,(w,z,co) in enumerate([(3090,1310,D),(3322,1450,G),(3610,1600,M),(3640,1770,L)]):
            brassbox(0,0,z,446+22*k,w,170,36,co)
        for x in [-1,1]:
            for k in range(-4,5):
                cube((x*251,k*244,1608),(36,123,128),F)
        for j in [-1,1]:
            beam((0,j*735,1994),(0,0,2050),48,L,7)
    else:
        for j in [-1,1]:
            brassbox(0,j*1510,685,475,580,1390,84,D)
            brassbox(0,j*1510,231,535,685,511,58,M)
            cube((236,j*1510,832),(155,386,831),G)
            cube((331,j*1510,821),(68,256,692),C)
            beam((0,j*1550,933),(0,j*955,1413),125,A,6,77)
            for i in range(4):cube((372,j*1510,627+132*i),(33,214,57),I)
        for k in range(3):cube((0,0,1280+k*134),(507,3700-181*k,150),M if k%2==0 else G)
        for i in range(-6,7):
            cube((285,i*211,1372),(78,107,229),G if abs(i)%2 else D)
        for i in [-1,1]:
            cube((0,i*1021,1652),(313,641,130),C)
            pipe((0,i*1390,1880),65,570,A,8)
            pipe((0,i*1390,2180),88,60,S,8)
    done()
    start(d,'insignia')
    cabochon((76,0,0),331,209,D,12)
    cabochon((186,0,0),302,24,L,12)
    gong((207,0,0),273,31,G,24)
    emblem(d,(225,0,0),260)
    for y in [-1,1]:
        cube((171,408*y,0),(83,308,98),G)
        cube((205,411*y,0),(23,217,45),F)
    done()
    start(d,'frame')
    if d==0:
        pipe((0,0,36),108,86,M,10)
        pipe((0,0,565),94,1021,I,8,69)
        for z in [142,511,813]:pipe((0,0,z),99-z*.014,41,C,10)
        pipe((0,0,1067),109,216,C,10,19)
        for y in [-1,1]:cube((50,58*y,282),(47,35,330),A)
    elif d==1:
        brassbox(0,0,508,210,211,1030,47,D)
        for z in [55,570,830]:
            brassbox(0,0,z,221,229,52,58,G)
        pipe((0,0,1043),115,266,L,7,12)
        beam((102,0,601),(102,0,840),17,F)
        for i in [-1,1]:
            cube((84,i*79,324),(39,36,392),L)
    else:
        brassbox(0,0,473,209,222,971,38,M)
        brassbox(0,0,80,222,232,173,34,D)
        brassbox(0,0,1032,196,168,229,42,A)
        for y in [-1,1]:
            cube((87,y*97,489),(42,39,689),C)
            pipe((0,y*56,1118),31,97,G,6)
        for k in range(4):cube((117,0,751+41*k),(25,121,16),G)
    done()
    start(d,'lever')
    cabochon((132,0,0),69,101,D)
    cabochon((207,0,0),39,64,G)
    cube((187,0,111),(51,72,222),M)
    pipe((187,0,221),41,66,Q,8)
    for y in [-1,1]:
        cube((191,y*44,114),(74,21,109),I)
    done()
    start(d,'signal')
    cabochon((54,0,0),86,34,D,10)
    gong((77,0,0),75,12,G,16)
    for k in [-1,0,1]:cube((87,0,k*27),(24,89-abs(k)*18,15),Q)
    done()
    start(d,'marquee')
    for j in [-1,1]:
        beam((-12,j*400,27),(-488,j*421,366),17,M,6)
        beam((-12,j*400,-27),(-483,j*414,271),15,G,5)
    for k in range(-3,4):
        cube((0,154*k,0),(56,144,119),D)
        for i in [-1,1]:
            beam((38,154*k+i*52,32),(38.3,154*k,-22),12,Q if abs(k)<2 else G,5)
    done()
    start(d,'wall')
    cube((-7,0,442),(94,1023,900),M)
    for j in [-1,1]:
        cube((42,j*470,457),(39,62,895),A)
        cube((46,j*470,147),(44,87,299),D)
    if d==1:
        for j in range(-2,3):
            beam((53,j*169,208),(53,j*169,660-abs(j)*57),60,L,5,7)
            cube((60,j*169,607-abs(j)*54),(46,32,42),F)
        cube((43,0,167),(61,913,31),G)
    else:
        for j in range(4):
            cube((45,0,95+202*j),(36,886,83),I if d==0 else A)
    cube((19,0,893),(111,1020,49),G)
    done()
    start(d,'column')
    pipe((0,0,82),192,175,M,8,176)
    pipe((0,0,557),166,934,A if d==0 else D,8,121)
    for i in range(5):
        pipe((0,0,171+i*210),184-i*10,39,G if i in [0,4] else M,10)
    for t in spokes(8):
        beam(polar(156,t,194),polar(113,t,965),27,(I,L,C)[d],6,20)
    pipe((0,0,1080),183,195,M,8,194)
    pipe((0,0,1172),196,38,G,8)
    done()
    start(d,'beam')
    for z in [-1,1]:cube((0,0,z*56),(1023,143,20),A)
    cube((0,0,0),(1020,74,93),D)
    for y in [-1,1]:
        for x in range(-3,4):cube((140*x,y*41,0),(21,34,112),G if x%2 else M)
    done()
    start(d,'bridge')
    cube((0,0,-27),(80,2045,42),G)
    for i in range(-7,8):
        cube((-6,i*136,6),(77,14,43),M)
        cube((36,i*136,2),(8,13,24),F)
    done()
    start(d,'balcony')
    cube((-124,0,-228),(247,2045,447),D)
    for i in [-1,1]:cube((0,0,-239+i*156),(68,2044,63),G)
    for i in range(-5,6):
        cube((22,i*188,-232),(29,43,291),A)
        for j in [-1,1]:
            cube((45,i*188,-220+j*88),(29,57,43),I)
    done()
    start(d,'slat')
    cube((0,0,0),(991,111,23),D)
    for i in range(-3,4):cube((133*i,0,-13),(113,58,9),G if abs(i)>1 else F)
    done()

    # A numbered lane remains physically closed at the rail. The gear
    # behind it rises to reveal each lane's lit lower seal on activation.
    start(d,'screen')
    brassbox(-87,0,392,161,2538,1584,54,D)
    for y in (-1,1):
        for k in range(4):
            x=344+k*213
            if d==0:
                cube((0,y*x,374),(61,197,1461),M if k%2==0 else A)
                for h in [27,547]:
                    beam((21,y*(x-80),h),(27,y*(x+80),h+133),21,I,6)
            if d==1:
                beam((0,y*x,-205),(0,y*x,751-k*72),97,L,7,81)
                beam((0,y*x,751-k*72),(0,y*x,908-k*72),81,F,7,9)
                beam((75,y*x,-195),(71,y*x,570-k*63),21,G,6)
            if d==2:
                cube((0,y*x,394),(115,191,1417),M)
                for h in range(4):
                    cube((77,y*x,-147+h*235),(91,131,176),G if k%2 else C)
                    cube((126,y*x,-137+h*235),(17,112,66),A)
    for z in [-100,695]:
        cube((65,0,z),(131,2486,63),M)
        cube((124,0,z),(28,2412,25),G)
    cabochon((51,0,272),289,176,L if d!=1 else D)
    gong((144,0,272),286,42,G)
    emblem(d,(173,0,272),271,Q)
    for y in [-1,1]:cube((141,y*601,-272),(36,912,38),Q)
    done()
