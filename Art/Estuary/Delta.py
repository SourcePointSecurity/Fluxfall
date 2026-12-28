"""The Hanging Estuary. Irrigation, terraces and silhouetted orchard gantries."""
from Builder import *
def delta():
    # A 10.24 m ceramic aqueduct tile. It tessellates with clipped, pointed ends
    # to allow mixing curves and tees without z-fighting. Maximum rise 2.4 cm.
    setup(1,'stream')
    for s in (-1,1):
        cube((0,s*164,1.4),(1001,45,.55),M)
        cube((0,s*146,1.86),(950,8,.35),G)
        for i in range(4):cube((i*252-378,s*167,1.83),(171,17,.46),A)
    cube((0,0,1.37),(1022,284,.51),L)
    for x,y in ((-360,41),(-161,-81),(122,106),(312,-36)):
        cube((x,y,1.89),(204,6,.44),F)
    write((0,-3200,0))
    setup(0,'delta')
    # The trough is under flush glass tiles. Organic rim and floating mats.
    pipe((0,0,1.42),380,.56,M,12)
    for j,a in enumerate(spokes(6)):
        c=polar((j%3)*58+169,a,1.84+j*.022)
        pipe(c,46+j*5,.24,L if j%2 else A,7)
        leaf(c,a+.6,54,15,3,4,F,False)
    for j,t in enumerate(spokes(4,.44)):
        c=polar(208,t,2.16+j*.07)
        for y in spokes(5,t):leaf(c,y,31.,7.,6,2,B if j%2 else I,False)
        ball(add(c,(0,0,5)),(11.,11.,6.),G,5,2)
    write((1600,-3200,0))
    setup(1,'drain')
    cube((0,0,1.55),(469,241,.66),D)
    for i in range(13):cube((-213+i*35.5,0,2.06),(22,229,.51),M if i%3 else A)
    for s in (-1,1):cube((0,115*s,2.42),(468,8,.28),G)
    write((3200,-3200,0))
    setup(0,'hedge')
    # Leaf bank only around guard edges and solid planted seats.
    cube((0,0,21),(860,178,40),M)
    cube((0,0,52),(855,153,39),L)
    for i in range(11):
        x=-386+i*78
        for j in (-1,1):
            leaf((x,0,50),1.59*j+i*.22,95,48,20+(i%3)*17,23,F if (j+i)%3 else L,False)
        if i%2:
            q=(x,1,52)
            leaf(q,5.+i,79,34,77,22,A,False)
            ball((x,0,90),(36,28,27),B,6,2)
    write((4800,-3200,0))
    setup(1,'gantry')
    # Twin spars supporting the suspended vineyard. No surface intrudes
    # into the aperture within +/- 458 and under 364 cm.
    for s in (-1,1):
        cube((0,s*530,337),(101,110,674),M)
        cube((0,s*468,307),(60,18,187),G)
        for k in (18,128,516,660):
            cube((0,s*529,k),(158,153,32),A if k<500 else C)
        beam((0,s*495,419),(0,s*299,626),31,I,7)
        cube((0,s*529,730),(53,55,109),L)
        ball((0,s*529,799),(22,22,46),S,7,3)
    ribpath([(0,534*cos(pi*i/16),474+199*sin(pi*i/16)) for i in range(17)],73,49,L)
    cube((0,0,642),(144,1222,39),M)
    for j in range(-4,5):
        cube((0,j*103,648),(156,36,57),C)
        if j%2:beam((0,j*103,644),(0,j*103,498),6,G,5)
    write((6400,-3200,0))
    setup(0,'vine')
    for j in range(7):
        u=-420+j*140
        l=86+j%3*54
        beam((0,u,0),(0,u,-l),5,L,4)
        for a in range(3):
            leaf((0,u,-l*a/3),2.7*a+j,72,29,-63,17,L if a==0 else F,False)
        ball((0,u,-l),(26,24,35),B if j%3 else G,5,2)
    write((8000,-3200,260))
    setup(1,'rib')
    # Open two-level lintel and harvesting catwalk, width 10.24m.
    for s in (-1,1):
        cube((s*77,0,0),(24,1024,31),M)
        cube((s*77,0,-28),(16,1024,26),I)
        cube((s*77,0,-43),(18,1024,9),C)
    for j in range(-4,5):
        cube((0,j*117,-6),(149,16,21),A,.29*(1 if j%2 else -1))
    write((9600,-3200,142))
    setup(0,'bloom')
    # A flowering parasol larger than a house, far above the orchard.
    for j,t in enumerate(spokes(12)):
        leaf((0,0,1),t,614,197,37-52*(j%3),189,L if not j%2 else A)
        leaf((0,0,42),t+.23,526,148,231,106,F if j%2 else L)
        c=polar(462,t,72)
        if not j%2:
            v=(c[0],c[1],-308-j*29)
            beam(c,v,11,M,4,8)
            ball(v,(56,56,81),C,6,3)
    for j,t in enumerate(spokes(8)):
        leaf((0,0,149),t,286,107,261,91,B if j%2 else G)
    ball((0,0,348),(120,120,160),I,8,4)
    write((11200,-3200,670))
    setup(0,'elder')
    for i,t in enumerate(spokes(5)):
        pts=[polar(272,t,0),polar(126,t+.36,230),polar(76,t+1.,551),polar(116,t+1.2,813)]
        stroke(pts,67,M,5)
        leaf(pts[1],t+.1,220,88,306,127,L,False)
    for z in (148,484,729):pipe((0,0,z),179,42,C,10)
    pipe((0,0,401),167,808,L,9,95)
    write((12800,-3200,0))
    setup(2,'fin')
    for i in range(3):
        t=2.0944*i
        p=polar(82,t,0)
        beam(p,polar(62,t+.43,643),21,M,6,14)
        leaf(polar(63,t,359),t-.3,151,38,218,103,F)
    for z in (42,299,559):hoop((0,0,z),92,32,21,C,9)
    pipe((0,0,611),31,223,I,8,51)
    ball((0,0,744),(44,44,78),S,8,3)
    write((14400,-3200,0))
    setup(1,'court')
    # Medallion laid in the stone. Ring gaps guide sight to the exits.
    for j in range(6):
        t=pi*j/3
        arc((0,0,2.63),581,t+.082,t+.99,46,.44,M,7)
        arc((0,0,2.95),602,t+.082,t+.99,4,.17,G,7)
        arc((0,0,2.48),554,t+.19,t+.92,7,.47,C,7)
        for k in range(4):cube(polar(581,t+.19+k*.23,3.),(22,23,.19),I,t+.19+k*.23)
    write((16000,-3200,0))

