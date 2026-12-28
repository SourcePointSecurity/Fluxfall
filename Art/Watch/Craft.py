from Loom import *
def build(d):
    start(d,'building')
    brassbox(0,0,409,1082,1372,832,54,(I,M,A)[d])
    for k in [-1,1]:
        for j in [-1,1]:
            cube((493*k,632*j,433),(98,116,806),M if d==0 else D)
            for z in [87,727]:
                cube((493*k,632*j,z),(106,122,65),G)
        cube((0,k*678,321),(913,31,564),M)
        cube((-539,k*311,412),(18,521,381),D)
        cube((513,k*271,405),(31,481,577),L)
    if d==0:
        for j in [-1,1]:
            cube((0,687*j,456),(742,22,235),D)
            for i in range(-2,3):
                cube((144*i,696*j,449),(107,18,186),F)
                cube((144*i,704*j,443),(111,6,16),A)
            for k in [-1,1]:
                beam((-451,697*j,231),(k*346,704*j,131),19,A)
            for z in range(5):cube((-549,j*353,331+42*z),(20,270,26),L)
    if d==1:
        for j in [-1,1]:
            for n in range(-2,3):
                cube((177*n,684*j,445),(92,21,577),L)
                beam((177*n,694*j,241),(177*n,694*j,586),28,G,5,6)
            if j<0:continue
            for n in range(-1,2):
                cube((-546,287*n,423),(21,237,388),L)
                beam((-553,287*n,281),(-553,287*n,552),33,F,5,13)
    if d==2:
        for i in [-1,1]:
            for j in [-1,1]:
                cube((i*245,688*j,305),(364,18,295),C)
                for k in range(-2,3):cube((i*245,j*696,411+35*k),(286,9,21),D)
            for k in range(-3,4):
                cube((-551,i*310,467+k*49),(17,368,31),G if k==1 else A)
    for j in range(3):
        brassbox(0,0,56+j*350,1101,1390,68,87,M if j==0 else A if d!=2 else G)
    done()
    start(d,'attic')
    if d==0:
        # A pair of ridge chimneys and a flared timber raft.
        cube((0,0,44),(1248,1529,98),M)
        path=[(0,-803,56),(0,-257,341),(0,-46,411),(0,0,437),(0,46,411),(0,257,341),(0,803,56)]
        ribpath(path,1311,58,C)
        for x in [-570,0,570]:
            ribpath([(x,y,z+32)for _,y,z in path],36,41,G)
        for i in [-1,1]:
            for j in range(4):
                cube((0,i*(669-j*161),174+j*84),(1304,44,34),B)
        cube((-320,285,316),(152,178,612),I)
        cube((-320,285,619),(184,208,77),M)
        pipe((-320,285,704),72,158,A,8,80)
    if d==1:
        for j in range(5):
            brassbox(0,0,63+j*98,1218-156*j,1504-164*j,134,157,G if j==0 else L if j%2==0 else D)
        for i in range(-1,2):
            beam((0,174*i,427),(45,301*i,784-abs(i)*154),108,L,6,9)
            pipe((0,174*i,537),122,43,G,8)
        for i in [-1,1]:
            beam((510,i*622,86),(613,i*712,351),43,G,6,11)
    if d==2:
        brassbox(0,0,70,1194,1472,161,84,D)
        brassbox(10,0,176,961,1237,75,87,M)
        for i in [-1,1]:
            pipe((0,348*i,239),234,155,A,14,213)
            pipe((0,348*i,330),203,32,D,14)
            for j in range(-3,4):
                cube((0,348*i+j*50,361),(353-abs(j)*37,31,53),M)
            for j in [-1,1]:
                pipe((j*383,522*i,183),65,371,C,7)
                pipe((j*383,522*i,379),65,65,G,7)
    done()
    start(d,'window')
    # The common spectator window faces the playable floor at X+541.
    brassbox(0,0,-19,42,953,513,17,D)
    for y in [-1,1]:
        cube((18,y*439,0),(33,91,532),A if d==0 else G)
        cube((31,y*420,-49),(21,55,371),L)
    for k in range(-3,4):
        x=k*115
        if d==0:
            cube((20,x,77),(28,97,204),F)
            for i in [-1,1]:cube((31,x,64+i*32),(18,101,13),I)
            for j in range(3):cube((25,x,-133+51*j),(31,107,29),M)
        if d==1:
            beam((21,x,-172),(26,x,145-abs(k)*20),48,F if k%2==0 else L,6,13)
            cube((41,x,144-abs(k)*20),(14,68,43),G)
        if d==2:
            cube((17,x,0),(29,99,349),M)
            for i in range(-3,4):
                cube((36,x,48*i),(21,93,26),G if (i==1 and abs(k)<2) else A)
    for i in [-1,1]:cube((29,0,i*221),(58,1004,46),G)
    done()
    start(d,'gallery')
    brassbox(0,0,62,498,645,163,45,D)
    brassbox(0,0,127,556,683,53,58,G)
    for i in [-1,1]:
        for j in [-1,1]:
            cube((i*245,j*298,205),(29,37,153),M)
        cube((i*245,0,279),(44,640,29),G)
        cube((0,i*299,279),(491,37,31),G)
    done()
    start(d,'frieze')
    brassbox(0,0,0,66,957,173,24,M)
    for i in [-1,1]:
        for k in range(4):
            y=i*(137+95*k)
            beam((49,y-22,-42),(49,y+22,42),16,G if k%2 else F,5)
        cube((23,0,i*82),(62,952,17),A)
    gong((43,0,0),95,25,G,14)
    cabochon((38,0,0),86,38,D,14)
    emblem(d,(67,0,0),81)
    done()
    start(d,'lamp')
    cube((-25,0,0),(96,71,146),M)
    cube((0,0,0),(76,47,124),S)
    for y in [-1,1]:
        cube((32,29*y,0),(25,13,145),G)
        cube((0,0,71*y),(99,87,19),A)
    done()
    start(d,'banner')
    # X-facing, pivot at the cross-beam. In-engine roll animates the pennant.
    beam((0,-83,0),(0,83,0),12,G,8)
    for j in range(-3,4):
        z=250-abs(j)*17
        cube((11*cos(j*1.4),19*j,-z*.5),(18,21,z),[L,C,C][d] if abs(j)<3 else G)
        cube((10+11*cos(j*1.4),19*j,-100+abs(j)*23),(10,22,27),I if d!=1 else F)
        cube((11*cos(j*1.4),19*j,-z),(21,21,16),G)
    done()
    start(d,'basket')
    pipe((0,0,-15),115,184,M,9,141)
    for i in [-1,1]:
        pipe((0,0,-8+i*73),143+i*12,25,G,9)
        beam((0,139*i,47),(0,123*i,201),9,M,6)
    done()
    start(d,'shield')
    cabochon((0,0,63),139,44,L)
    gong((25,0,63),127,24,G,16)
    emblem(d,(39,0,63),124)
    done()
    start(d,'lantern')
    for z,r,h,col in [(17,131,38,M),(65,104,95,G),(141,82,167,S),(225,125,38,G),(291,53,112,A)]:
        pipe((0,0,z),r,h,col,9)
    for a in spokes(6):beam(polar(82,a,82),polar(91,a,229),11,M)
    done()

