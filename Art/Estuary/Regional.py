"""Regional botanical vocabulary. Reusable, fully closed .tri props.
    Tidal catchment, apiculture exchange, rotor storm deck and the freight undercroft.
"""
from Builder import *

def cluster(p,tilt,s,n,reach,base,spine):
    for i,t in enumerate(spokes(n,tilt)):
        end=reach*(.84+.16*(i%2))
        leaf(p,t,end,end*.21,s,base,spine if i%2 else A,False)

def shadowmat():
    # Horizontal paving silhouettes. Wide leaves help direction recognition
    # at low FOV and against the muted stone walls.
    setup(4,'water')
    # Clipped rectangle with octagonal apron, graduated shade into the pool.
    for j,(r,t) in enumerate(((1.,D),(.973,A),(.926,L))):
        ring=[(x*508*r,y*506*r,1.+j*.19+u) for u in (0,.195)
             for x,y in ((.66,-1),(1,-.65),(1,.65),(.66,1),(-.66,1),(-1,.65),(-1,-.65),(-.66,-1))]
        extrusion(ring,2,8,t)
    for i in range(6):
        cube(((i*265)%523-224,i*114-265,1.74),(96+(i%2)*126,9,.24),F)
    write((0,-4800,0))
    setup(5,'comb')
    # Offset hex paving. Deliberately omit a few rim cells.
    for i in range(-1,2):
        for j in range(-1,2):
            c=(311*i,(j+.14*(i%2))*316,1.1)
            pipe(c,171,.49,M if not j else A,6)
            if (i+j)%3==0:
                hoop(add(c,(0,0,.39)),134,6,.22,C,6)
                pipe(add(c,(0,0,.4)),41,.25,G,6)
    write((1600,-4800,0))
    setup(6,'pearled')
    cube((0,0,1.05),(1008,1006,.51),M)
    for s in (-1,1):
        cube((s*471,0,1.41),(61,985,.34),D)
        cube((0,s*471,1.47),(872,61,.40),D)
        cube((s*412,0,1.52),(7,768,.37),A)
        cube((0,s*411,1.52),(731,6,.36),A)
        for k in (-1,1):cube((k*459,s*459,1.86),(25,25,.43),C,.7854)
    write((3200,-4800,0))
    setup(6,'lightning')
    for i,t in enumerate(spokes(4)):
        leaf(polar(27,t,1.94),t,329,77,.76,.72,F if i%2 else L,False)
        leaf(polar(51,t+.78,2.27),t+.78,213,43,.74,.79,A,False)
    hoop((0,0,2.23),81,7,.44,C,12)
    write((4800,-4800,0))
    setup(5,'strut')
    # The Y axis runs along the parapet. Brass clasps meet the handrail.
    for i in (-1,1):
        beam((0,i*445,99),(0,i*223,37),7,C,5)
        cube((0,i*195,99),(63,38,27),M)
        cube((0,i*195,115),(63,39,16),G)
        cube((0,i*195,21),(63,42,46),A)
    cube((0,0,29),(61,842,8),D)
    write((6400,-4800,0))
    setup(1,'risers')
    for i in range(7):
        cube((0,(i-3)*104.,0),(17,89,.79),A if i%2 else M)
    write((8000,-4800,0))

def flora():
    setup(4,'wildrice')
    # Three distinct heights in a single planting strip, backs against
    # parapets and feed flumes. Keep front crossings at ankle height.
    for i in range(11):
        x=79*i-390
        p=(x,-61+(i%3)*49,1.1)
        h=36+(i*37)%112
        leaf(p,i*.3,63,32,h*.46,17,L if i%3 else F,False)
        leaf(p,i*1.2,44,25,h*.78,39,A,False)
        if i%2:
            a=add(p,(33,0,h))
            beam(p,a,3,F,4)
            beam(a,add(a,(9,0,29)),7,C if i%3 else B,4,3)
    write((9600,-4800,0))
    setup(4,'lily')
    # Oversized water lilies fold their bright tips around a bed of
    # sheltering bowl leaves. Short enough to stay below firing height.
    for j,t in enumerate(spokes(3)):
        p=polar(147,t,1.7+j*.43)
        pipe(p,113,.9,A if not j else L,9)
        for a in spokes(5,t):leaf(p,a,65.,27.,18.+j*5,11.,B if j%2 else I,False)
        ball(add(p,(0,0,19)),(18,18,21),G,6,2)
    write((11200,-4800,0))
    setup(4,'bract')
    for j,t in enumerate(spokes(11)):
        q=polar(14,t,51.)
        leaf(q,t,348+j%3*83,102,-10+j%4*32,66,L if j%2 else A)
    for j,t in enumerate(spokes(9,.28)):
        leaf((0,0,71),t,471.,188,124,79,B if j%2 else C)
        leaf((0,0,124),t+.19,302.,129,317,36,B if j%2 else I)
    ball((0,0,262),(139,139,137),G,9,4)
    for t in spokes(7):
        beam(polar(54,t,165),polar(117,t,394),10,F,5)
        ball(polar(117,t,411),24,S,5,2)
    write((12800,-4800,0))
    setup(5,'orange')
    # A heavy seed-bearing orchard. Veiled combs and corkscrewing fruits.
    for j,t in enumerate(spokes(9)):
        leaf((0,0,42),t,561,142,201,160,F if j%2 else G)
        u=polar(388,t,264)
        v=polar(388,t,-67-(j%3)*65)
        beam(u,v,13,L,5)
        ball(v,(73,73,134),C if j%2 else G,7,4)
        hoop(v,77,18,25,I,7)
    for i,t in enumerate(spokes(5,.43)):
        leaf((0,0,24),t,270,112,447,92,L if i%2 else A)
    write((14400,-4800,0))
    setup(6,'fulgur')
    # Each indigo leaf carries its own branched warm conductor vein.
    for i,t in enumerate(spokes(7)):
        h=251.+(i%3)*131
        p=polar(31,t,28);q=polar(342,t,h*.65+85);r=polar(445,t,h)
        leaf(p,t,437,123,h-36,91,B if i%2 else L)
        stroke([p,q,r],8,S,5)
        for j in (-1,1):
            beam(mul(q,.61),polar(304,t+j*.24,h*.49+125),5,S,4)
        ball(r,22,F,5,2)
    beam((0,0,56),(0,0,616),64,A,8,13)
    ball((0,0,639),42,S,7,4)
    write((16000,-4800,0))
    setup(6,'lichen')
    for j,t in enumerate(spokes(9)):
        leaf((0,0,10),t,204.+j%3*36,66,87.+j%4*34,44,L if j%2 else B)
        beam((0,0,46),polar(203,t,119.+j%4*29),4,S,4)
    for i,a in enumerate(spokes(5)):
        leaf((0,0,5),a,114,55,229,69,F)
    write((17600,-4800,0))
    setup(5,'pomelo')
    for j,a in enumerate(spokes(8)):
        leaf((0,0,9),a,287,75,78,100,F if j%2 else L)
        v=polar(151,a,20)
        beam(add(v,(0,0,124)),v,6,M,4)
        ball(v,(33,33,79),G if j%2 else C,7,3)
        hoop(v,35,6,11,I,7)
    for i,t in enumerate(spokes(5,.1)):leaf((0,0,21),t,122,41,226,61,G)
    write((19200,-4800,0))


def stories():
    setup(4,'skiff')
    for side in (-1,1):
        stroke([(-276,side*76,116),(143,side*76,109),(315,side*10,145)],13,I,6)
        beam((-248,side*59,54),(123,side*59,54),39,A,6,47)
        beam((117,side*58,59),(288,side*9,96),44,A,6,21)
        for x in (-186,9,128):beam((x,side*61,55),(x,side*76,123),9,M,6)
    cube((-64,0,34),(381,84,16),M)
    for x in (-242,-116,40,134):cube((x,0,91),(46,144,12),C)
    for s in (-1,1):
        cube((-246,68*s,17),(71,34,34),D)
        cube((92,68*s,17),(71,34,34),D)
        for j in range(3):pipe((-116,s*46,105+j*8),19,7,L if j%2 else F,7)
    pipe((-207,0,141),34,51,B,8,27)
    hoop((-207,0,159),33,5,5,I,8)
    beam((-33,0,45),(-33,0,191),8,D,6)
    leaf((-33,0,180),0,177,53,29,22,B)
    write((0,-6400,0))
    setup(5,'press')
    cube((0,0,52),(178,276,104),M)
    for y in (-94,0,94):
        cube((8,y,60),(181,68,49),C)
        cube((101,y,61),(8,30,8),S)
    for y in (-70,70):
        pipe((0,y,179),56,166,D,8)
        for i in range(4):pipe((0,y,126+i*37),59,26,G if i%2 else I,6)
        pipe((0,y,267),62,18,M,8)
        pipe((0,y,288),48,29,C,8,34)
        beam((0,y,299),(0,y,354),11,A,6)
        beam((0,y,352),(0,0,352),11,A,6)
    beam((84,0,114),(84,0,328),7,I,6)
    ball((84,0,334),18,S,6,2)
    write((1600,-6400,0))
    setup(6,'field')
    cube((0,0,75),(187,262,150),D)
    cube((0,0,100),(198,277,67),M)
    for k in range(-3,4):cube((97,k*31,103),(18,12,37),C if k else S)
    for y in (-88,88):
        pipe((0,y,231),32,157,A,7)
        for k in range(5):pipe((0,y,189+k*28),41,14,F if k%2 else L,8)
        ball((0,y,333),36,I,6,3)
        beam((-64,y,142),(-71,y,305),9,C,6)
        beam((-71,y,306),(0,y,306),9,C,6)
    hoop((31,0,232),46,9,9,S,12,(0,1,0),(0,0,1))
    write((3200,-6400,0))
    setup(6,'kite')
    # Woven wind vanes on the outer pylons. All high-altitude.
    for i,t in enumerate(spokes(3)):
        leaf((0,0,10),t,262,96,188,44,B)
        beam((0,0,19),polar(262,t,203),8,I,5)
        u=polar(211,t,176)
        stroke([u,add(u,(56,0,-96)),add(u,(17,-31,-186))],7,C,4)
    for i in range(4):
        pipe((0,0,i*28),22,31,C if i%2 else M,7)
    write((4800,-6400,0))
    setup(1,'hawser')
    # Pointed catenary measured between two co-level posts, full width 1024.
    points=[(9.,j*64.,-92.+92.*j*j/64.) for j in range(-8,9)]
    stroke(points,5,D,4)
    for k in (3,8,13):
        c=points[k]
        beam(c,add(c,(0,0,-31)),4,A,4)
        ball(add(c,(0,0,-40)),(12,12,19),S,5,2)
    write((6400,-6400,0))
    setup(4,'pump')
    cube((0,0,70),(162,222,140),D)
    for y in (-70,70):
        beam((66,y,41),(112,y,41),24,I,8)
        cube((0,y,135),(181,34,31),M)
    pipe((0,0,195),85,110,A,12)
    hoop((0,0,239),92,12,18,G,16)
    for t in spokes(5):
        c=polar(65,t,255)
        beam(c,polar(85,t,348),7,L,5)
        leaf(c,t,88,33,21,26,F)
    pipe((0,0,323),36,177,M,9,17)
    pipe((0,0,391),66,59,I,10,31)
    ball((0,0,419),(20,20,41),S,7,3)
    write((8000,-6400,0))


def induction():
    # The visible counter of three ceramic capsules is restored from
    # quest state. They attach to the two faces of the iris placard.
    setup(1,'bulb')
    beam((-34,0,0),(34,0,0),17,M,8)
    for x in (-1,1):
        wheel(x*33.,16,5,6,C,12)
        ball((x*38,0,0),(9,13,13),Q,8,3)
    write((9600,-6400,0))
    setup(6,'armature')
    # Centred exactly on (0,0,170) above the transaction mark. The
    # luminous orb is legible from above, below and around a full yaw.
    ball((0,0,0),(42,42,43),Q,14,8)
    for j in (-1,1):
        z=j*47
        pipe((0,0,z),29,8,M,12)
        hoop((0,0,z),29,5,8,C,12)
        pipe((0,0,j*57),19,8,I,12)
        pipe((0,0,j*62),11,3,Q,8)
        hoop((0,0,j*31),46,4,6,G,16)
    for i,t in enumerate(spokes(6)):
        stroke([polar(25,t,46),polar(45,t+.15,25),polar(50,t+.24,-24),polar(26,t+.34,-47)],3,D,5)
        pipe(polar(49,t+.23,0),4,16,I,5)
    place=(-3*1600,-6400,170)
    write(place)
    setup(6,'finlet')
    # Root is radial 48, height -31. Tip sweeps outwards and down
    # about local Y, framing the core without a visual collision shell.
    stroke([(0,0,0),(17,0,25),(22,0,68)],4,D,6)
    leaf((0,0,0),0,23,15,69,4,F)
    leaf((6,0,9),0,17,8,55,11,I)
    beam((19,0,33),(27,0,68),3,C,5)
    ball((25,0,68),5,Q,6,3)
    write((place[0]+48,place[1],139))

