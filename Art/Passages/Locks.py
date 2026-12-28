from Craft import *
from Props import coil

def openers(d):
    # Repeatable left/right shutter from a single cubicle. Geometry is
    # symmetric in X so all finishes are legible on the way back too.
    open_set(d,'door')
    if d==0:
        cube((0,0,332),(112,507,663),M)
        for j in range(7):
            cube((0,71*j-213,337),(129,67,633),C if j%3 else L)
        for s in [-1,1]:
            for z in [51,547,647]:
                cube((66*s,0,z),(36,503,36),A)
                for y in [-196,-62,62,196]:
                    disc((88*s,y,z),14,15,G,7)
            beam((68*s,-217,629),(67*s,220,93),24,I,5)
            beam((73*s,226,624),(68*s,-208,71),21,C,5)
            disc((84*s,0,327),188,36,D,16)
            bezel((96*s,0,327),157,26,37,G,20)
            logo(0,(114*s,0,327),124,Q,C)
    elif d==1:
        cube((0,0,333),(111,505,665),M)
        for i in range(6):
            cube((0,0,52+109*i),(152,503,103),A if i%2 else G)
        for s in [-1,1]:
            for j in [-1,1]:
                beam((74*s,209*j,57),(79*s,209*j,589),24,L,4)
                triangular([(89*s,j*190,91),(89*s,j*88,241),(89*s,19*j,73)],17,L)
            disc((88*s,0,358),186,33,D,6)
            logo(1,(111*s,0,363),163,Q,F)
            for t in spokes(6):
                jewel(offset(radial(179,t,111*s),0,0,358),16,27,23,G)
    else:
        cube((0,0,334),(114,503,668),D)
        for j in range(14):
            cube((0,0,28+47*j),(135,497,41),M)
        for s in [-1,1]:
            for y in [-216,216]:
                cube((68*s,y,331),(34,42,659),B)
            for i in range(3):
                cube((71*s,0,119+203*i),(27,377,14),L)
            disc((82*s,0,351),162,18,D,14)
            bezel((91*s,0,351),173,17,23,F,18)
            logo(2,(105*s,0,351),143,Q,B)
            for i in range(-3,4):cube((76*s,i*52,68),(24,36,29),C if i%2 else F)
    done()
    open_set(d,'disc')
    n=[18,6,12][d]
    pipe((0,0,1.1),117,2.,D,n)
    hoop((0,0,3),112,15,2.9,Q,n)
    hoop((0,0,4),90,9,2.,G,n)
    for i,v in enumerate(spokes(n)):
        cube(polar(72.,v,3.8),(17,13,2.),I if i%2 else L,v)
    k=[6,3,4][d]
    for t in spokes(k):
        beam(polar(18,t,4.),polar(62,t,4.),3,Q,5)
    done()
    open_set(d,'clue')
    # The canonically shootable node is (0,0,150). Small floor markers
    # keep the stepping target recognizable from directly overhead.
    if d==0:
        for i,t in enumerate(spokes(6)):
            leaf(polar(13,t,-31.),t,44.,13.,41.,-10.,C,False)
        ball((0,0,0),(24,24,36),Q,9,6)
        hoop((0,0,-34),34,7,11,G,15)
        pipe((0,0,-47),11,28,M,8)
        ball((0,0,-63),16,G,7,4)
    elif d==1:
        for i,t in enumerate(spokes(3)):
            beam(polar(52,t,23),polar(52,t+2*pi/3,23),8,L,5)
            beam(polar(52,t,23),(0,0,-42),6,G,5)
            beam(polar(52,t,23),(0,0,67),6,F,5)
        ball((0,0,0),24,Q,9,4)
    else:
        ball((0,0,0),(28,28,31),Q,11,6)
        for z in [-19,19]:hoop((0,0,z),41,9,8,B,9)
        bezel((0,0,0),59,7,16,F,15)
        for k in range(-2,3):disc((26,k*13,0),7,19,I,7)
    done()
    open_set(d,'key')
    if d==0:
        for a in spokes(5):leaf((0,0,-17.),a,55,18,22,5,I)
        ball((0,0,16),22,Q,7,4)
        hoop((0,0,-16),28,6,11,G,12)
    elif d==1:
        ball((0,0,0),24,Q,9,4)
        bezel((0,0,0),41,11,14,L,14)
        for a in spokes(5):jewel(radial(57,a),11,11,16,G)
    else:
        paper=[(29,-29,-14),(21,-69,58),(-26,5,14)]
        triangular(paper,7,B)
        triangular([(-8,14,18),(7,65,47),(25,13,-10)],7,F)
        ball((0,0,0),26,Q)
    done()
    open_set(d,'coffer')
    cube((0,0,38),(129,157,73),L if d!=0 else M)
    cube((0,0,62),(134,166,16),G if d!=2 else B)
    for j in (-1,1):
        cube((7,61*j,41),(131,16,84),A)
        cube((70,61*j,41),(16,19,69),I)
        cube((-55,61*j,29),(45,26,46),D)
    disc((72,0,42),25,21,D,10)
    logo(d,(87,0,43),19,Q,G)
    cube((0,0,78),(101,121,4),Q)
    done()
    open_set(d,'lid')
    cornice((66,0,0),132,171,0,33,131,114,C if d!=2 else A)
    cube((64,0,32),(118,96,16),M)
    for i in (-1,1):
        beam((0,64*i,9),(131,64*i,9),11,G,6)
        cube((64,41*i,37),(139,21,15),A)
        beam((0,19*i,6),(0,69*i,6),11,L,7)
    for j in [-1,1]:
        cube((37,j*77,21),(76,8,17),I)
    done()
    open_set(d,'terminal')
    for s in [-1,1]:
        pipe((0,s*120,79),17,153,C if d!=1 else L,8)
        ball((0,s*120,151),25,G,7,3)
        beam((0,s*121,27),(0,s*133,124),8,G,6)
        for k in range(4):
            cube((0,s*118,27+31*k),(42,41,11),Q if k%2 else G)
    hoop((0,0,4),128,13,8,Q,18)
    done()
    open_set(d,'ripple')
    if d==0:
        for k in range(6):arc((0,0,1.1*k),143+k*21,.34*k,.34*k+.91,7.,.6,Q,7)
    elif d==1:
        for j in range(4):arc((0,0,1.+j),129.+23*j,.53*j,.53*j+1.76,11.,.5,Q,9)
    else:
        for k in range(4):
            y=83*k-132.
            for j in range(6):
                w=206.-23.*j+61*cos(k*8+j)
                cube((32*sin(j*11+k),y+j*11,1.1+k*.41),(w,6,1.7),Q if j%3 else L)
    done()

