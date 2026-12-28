"""Sea wall masonry, marine life and brass compass geometry for Breakwater.py."""
def pools():
    begin('basin',2)
    # Walk-through tessellated shallows. The basalt lip only rises 4 cm.
    pipe((0,0,1.5),516,2,M,24)
    for r,c in [(502,I),(472,C),(438,F)]:
        hoop((0,0,3),r,13,2,c,32)
    for j,a in enumerate(spokes(16)):
        cube(polar(488,a,3.4),(43,114,1.6),I if j%3 else A,a)
        if not j%3:
            p=polar(357,a,3)
            for i in range(4):
                leaf(p,a+i*1.25,69+i*7,9,18+(i%2)*9,0,L if i%2 else F,False)
            for k in range(3):
                x=add(p,polar(25,a+k*1.9,6))
                ball(x,(15,15,10),B if k else G,6,2)
    for i,j in enumerate((0,35,59,104,218)):
        q=polar(216,j,3.7)
        ball(q,(55,28,4),L,7,2)
        for k in range(3):
            ball(add(q,polar(27,2*k,5)),(12,13,5),G if i%2 else I,6,2)
    write((-2180,1700,-1420))
    begin('rose')
    # Low-profile stonework, with each course at a different height to
    # avoid coplanar overlap and no collision on any decorative relief.
    for r,w,c in [(758,32,M),(705,11,C),(674,6,M),(515,4,C),(328,8,C),(294,19,L),(85,9,G)]:
        hoop((0,0,1),r,w,.7,c,56)
    for i,a in enumerate(spokes(48)):
        cube(polar(726,a,1.91),(41 if i%3==0 else 18,8,.7),M if i%3 else C,a)
    for i,a in enumerate(spokes(16)):
        r=637 if i%4==0 else 424 if i%2==0 else 303
        w=72 if i%2==0 else 52
        path=[polar(59,a),add(polar(178,a),polar(w,a-pi/2)),polar(r,a),add(polar(178,a),polar(w,a+pi/2))]
        extrusion([add(q,(0,0,z))for z in (1.56,2.14)for q in path],2,4,C if i%2 else L)
        half=[path[0],path[1],path[2]]
        extrusion([add(q,(0,0,z))for z in (2.25,2.66)for q in half],2,3,M)
    pipe((0,0,2.86),52,.77,I,16)
    write((-3430,-3700,-1420))
    begin('tablet')
    # Ceramic reef folk art on the garden stair. +X is the observer.
    cube((0,0,0),(13,310,155),L)
    for s in (-1,1):
        cube((9,s*146,0),(21,21,163),C)
        cube((9,0,s*69),(19,302,14),I)
        for t in (-1,1):ball((19,s*146,t*67),7,G,6,3)
    ball((12,-16,0),(17,87,41),I,14,6)
    for i in range(3):ball((30,-28+i*26,0),(3,7,36-i*4),L,7,3)
    for k in (-1,1):beam((13,34,0),(15,111,k*35),11,G,7,18)
    ball((26,-72,8),11,D,7,3)
    ball((33,-73,9),6,G,7,3)
    for j in (-1,1):
        stroke([(16,-110+i*18,j*(52.+4*sin(i*1.55)))for i in range(14)],3.3,A,4)
    write((-3430,820,-1370))
def cliff():
    begin('stack')
    for i in range(5):
        for j in (-1,1):
            a=i*.9
            top=395+i*102
            p=(cos(a)*119,j*(447+121*sin(a)),.5*top)
            pipe(p,275-i*25,top,M if i%2 else L,6,201-i*22)
    ribpath([(0,-520*cos(pi*j/12),404+320*sin(pi*j/12)) for j in range(13)],325,239,M)
    for i in (1,2,3):
        cube((0,-465+i*156,785),(165,127,114),I)
        pipe((0,-465+i*156,865),113,81,L,5,14)
    write((-4510,2930,-1420))
def figure():
    # Salvaged gilded seahorse jutting over the stern, ribbed cheeks and
    # paired signal cages. Integrated on the ship so no new draw call.
    for s in (-1,1):
        x=s*960.
        for z in (59,82,213,233,278):cube((x,0,z),(21,711,14),G if z in(82,278)else L)
        for y in (-294.,294.):
            beam((x,y,21),(x,y,378),12,M,8)
            pipe((x,y,299),32,25,C,8)
            pipe((x,y,354),26,77,S,8)
            pipe((x,y,404),39,24,C,9,11)
        for y in (-177.,177.):
            cast(x,y,148,55,42,G)
            cast(x+s*20,y,148,44,32,L)
            cube((x+s*45,y,143),(10,7,99),I)
            cube((x+s*45,y,143),(10,87,6),I)
        neck=[(s*986,-61,136),(s*986,-5,101),(s*986,51,142),(s*986,52,206),(s*986,-26,252),(s*986,-26,313)]
        stroke(neck,17,G,7)
        ball((s*986,-47,319),(26,55,23),G,9,4)
        ball((s*1008,-34,326),7,L,7,3)
        for i in range(5):beam((s*983,-12+i*4,318-i*14),(s*983,21+i*5,351-i*19),9,I,6,3)
    # Colour pennants sewn to the broken side net.
    for i in range(8):
        x=-449+i*114
        z=503+min(i,2)*(-15)+max(0,i-2)*39
        beam((x,0,z),(x,0,z-102),4,C,5)
        beam((x,0,z-21),(x+55,0,z-39),25,B if i%2 else I,3,6)

