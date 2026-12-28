"""Signature active horizon machines. Local +X faces play. Bearing at Z1620."""
from Loom import *
def tower(d):
    start(d,'pylon')
    if d==0:
        pipe((0,0,92),613,214,M,12,497)
        pipe((0,0,752),467,1233,I,12,354)
        for i,z in enumerate([174,456,861,1340]):
            r=489-i*37
            pipe((0,0,z),r,48,C if i%2 else A,12)
            pipe((0,0,z+42),r-11,34,G,12)
        for t in spokes(12,pi/12):
            beam(polar(450,t,208),polar(338,t,1278),22,M,5,14)
        for i,z in enumerate([321,627,1100]):
            for a in spokes(8):
                cube(polar(451-34*i,a,z),(52,83,120),M,a)
                cube(polar(467-34*i,a,z),(35,49,77),L if i!=1 else S,a)
        pipe((0,0,1608),364,565,M,12,334)
        pipe((0,0,1879),449,80,A,12)
        pipe((0,0,1920),471,47,G,12)
        pipe((0,0,2148),468,450,C,12,110)
        pipe((0,0,2424),99,131,G,8,65)
        beam((0,0,2450),(0,0,2730),31,A,6,10)
        for t in spokes(8):
            beam(polar(441,t,1933),polar(92,t,2383),19,M,6)
            beam(polar(248,t,2176),polar(297,t,2176),31,I,6)
        cube((0,108,2631),(16,259,75),L)
    if d==1:
        # A tapering terraced belfry and crane cradle.
        for j in [-1,1]:
            brassbox(0,830*j,1390,683,563,2840,149,M)
            for k in range(5):
                brassbox(0,830*j,181+k*540,758,631,131,127,G if k%2==0 else L)
                beam((349,j*830,240+k*540),(349,j*830,543+k*540),105,L,6,19)
            pipe((0,830*j,3040),231,632,L,6,4)
            pipe((0,830*j,2880),274,107,G,8,219)
            beam((-78,1121*j,1656),(-78,1477*j,2661),191,L,6,54)
        brassbox(0,0,2734,693,3100,228,96,M)
        brassbox(0,0,2888,826,3213,103,72,G)
        for j in range(-4,5):
            beam((0,j*313,2810),(0,j*357,3184-abs(j)*67),113,F,6,7)
        cube((-158,0,1896),(239,2039,817),D)
        cube((0,0,105),(660,2270,217),L)
    if d==2:
        # Open lattice salvage crane. Counterweights and rails frame the boom.
        for i in [-1,1]:
            for j in [-1,1]:
                beam((384*i,572*j,0),(251*i,373*j,2480),103,M,6,89)
            for j in range(5):
                x=j*470
                cube((0,i*(569-39*j),x+117),(781,184,128),D)
                beam((302,432*i,x+163),(-253,412*i,x+588),59,G,6)
            brassbox(0,563*i,228,923,561,492,141,A)
            cube((0,563*i,431),(791,773,111),C)
            beam((213,-274*i,1350),(165,360*i,1690),71,A,7)
        cube((0,0,2321),(691,1573,471),M)
        cube((311,0,2356),(126,1234,254),C)
        for k in range(-3,4):
            cube((375,k*157,2360),(46,88,104),S if k<0 else A)
        for z in [2690,2850]:
            cube((-1000,0,z),(2534,450,101),G)
        for j in range(6):
            beam((-2220+416*j,0,2630),(-1930+416*j,0,2910),61,A,7)
        cube((-2060,0,2321),(440,643,789),D)
        for k in range(5):cube((-2060,0,2020+129*k),(489,661,43),C)
        beam((-39,0,2510),(0,0,3320),76,M,6,61)
        for j in [-1,1]:beam((0,0,3320),(j*1790,0,2824),19,D,6)
        pipe((0,0,3340),99,52,S,7)
    # The hoist rides ahead of the wheel so the two silhouettes can cross.
    # Both outboard guide wires continue into the foundation.
    for j in [-1,1]:
        y=j*411
        beam((-19,y,1670),(378,y,2670),41,M,7)
        beam((378,y,2670),(837,y,2840),41,M,7)
        beam((0,y,2840),(1119,y,2840),41,G,6)
        beam((1003,y,24),(1003,y,2860),11,D,6)
        pipe((1003,y,51),62,129,A,8)
    cube((1003,0,2815),(141,1066,156),A)
    cube((1003,0,35),(211,1024,73),M)
    done()
    start(d,'axle')
    cabochon((-197,0,0),202,568,D,16)
    cabochon((0,0,0),226,78,G,16)
    gong((47,0,0),146,29,A)
    done()
    start(d,'bearing')
    cabochon((0,0,0),124,112,M,16)
    gong((62,0,0),117,21,G,24)
    gong((69,0,0),92,12,Q,24)
    emblem(d,(71,0,0),99,Q)
    done()

def sails():
    start(0,'crown')
    # Each vane has tapered fabric stretched over cross ribs. The top selvage
    # is interrupted in alternating lengths. Small red notches show direction.
    for n,t in enumerate(spokes(5,pi/7)):
        def v(r,b,x=0):return add(radial(r,t,x),radial(b,t+pi*.5))
        beam(v(0,0,-22),v(973,0,-22),37,M,7,14)
        beam(v(0,0,-12),v(919,0,-12),16,G,6,7)
        beam(v(174,37,1),v(897,276,1),19,M,5,9)
        for j in range(7):
            z=191+j*94
            b=51+j*31
            beam(v(z,0,7),v(z,b+49,7),13,A,5,8)
            # Closed trapezoids in the blade's orthogonal frame.
            p=[v(rr,st,x) for x in (11,22) for rr,st in [(z-3,0),(z+85,0),(z+85,b+24),(z-3,b)]]
            extrusion(p,2,4,C if j==6 else I if j%2==0 else F if n%2 else L)
        stroke([v(879,5),v(903,247),v(964,3)],14,G)
        for z in (262,620,902):ball(v(z,0,1),19,G,7,3)
    cabochon((0,0,0),192,68,C,20)
    gong((39,0,0),177,37,G,30)
    for j in (273,312):gong((-27,0,0),j,14,M,30)
    done()
    start(0,'drop')
    # Tail counterweight on the dual suspension rods.
    cube((0,0,0),(68,881,43),A)
    for j in [-1,1]:
        pipe((0,j*411,0),39,108,G,9)
        beam((0,j*314,0),(0,j*92,-231),15,D,5)
    pipe((0,0,-165),88,299,C,9,132)
    for z in (-251,-114):pipe((0,0,z),127,28,I,9)
    pipe((0,0,-326),63,50,G,8)
    done()

def gongwork():
    start(1,'crown')
    beam((0,0,-100),(0,0,1017),31,M,7)
    for k in range(6):beam(radial(108,k*pi/3,-48),radial(725,k*pi/3,-48),19,G,6)
    cabochon((-25,0,0),596,49,D,30)
    for r,w,x,co in [(215,164,-7,L),(319,33,10,G),(412,136,6,M),(550,109,4,L),(624,30,13,F),(731,76,-15,G),(811,41,15,L)]:
        gong((x,0,0),r,w,co,42)
    for t in spokes(18):
        beam(radial(647,t),radial(834,t),27,G,5)
        ball(radial(557,t,43),(25,42,42),A,7,3)
        beam(radial(776,t),radial(899,t),42,L,6,9)
        beam(radial(354,t,29),radial(465,t,19),21,G,6,8)
    done()
    start(1,'drop')
    cube((0,0,0),(98,896,55),M)
    for j in [-1,1]:
        pipe((0,j*411,0),52,154,G,9)
        beam((0,325*j,4),(0,204*j,-94),16,G,6)
    pipe((0,0,6),131,298,L,12,92)
    for z,r,col in [(-101,236,M),(-49,215,G),(84,176,G),(117,164,L),(161,120,F)]:
        pipe((0,0,z),r,49,col,12,r-18)
    for a in spokes(8):
        beam(polar(224,a,-116),polar(158,a,90),12,G,5)
    done()
def salvage():
    start(2,'crown')
    cabochon((0,0,0),258,112,D,14)
    for j in [-1,1]:
        beam((0,0,0),(0,j*1408,0),64,G,6)
        beam((0,0,181),(0,j*1408,178),41,C,6)
        for i in range(6):
            y=j*(149+221*i)
            beam((0,y,0),(0,y+103*j,183),24,M,5)
            beam((0,y-73*j,172),(0,y+15*j,0),24,A,5)
        cube((0,j*1227,-28),(113,270,429),C)
        for z in [-151,-73,5,83]:cube((59,j*1227,z),(18,254,25),G)
        gong((0,j*1448,0),121,64,D,14)
        cabochon((41,j*1448,0),65,46,G)
    for t in spokes(12):
        beam(radial(211,t),radial(319,t),23,C)
        ball(radial(184,t,57),24,G,6,3)
    done()
    start(2,'drop')
    cube((0,0,6),(145,939,122),M)
    for j in [-1,1]:
        pipe((0,j*411,0),52,128,G,8)
        beam((0,j*321,-39),(0,j*124,-166),41,C,6)
    pipe((0,0,-148),173,81,D,12)
    pipe((0,0,-190),204,60,C,12)
    pipe((0,0,-222),213,29,G,12)
    for a in spokes(8):cube(polar(179,a,-182),(76,62,36),M,a)
    done()

