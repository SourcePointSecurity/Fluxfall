"""Layered thorax, gill slats, paired fins, dorsal electrode and flexible barb."""
from math import sin,cos,tau,pi
from mathutils import Vector as V

def keel(g):
    if g.low:
        colors=['shell','porcelain','petrol','cerulean','copper','ceramic','pool','ink']
        g.x('deep',[(-78.,2.,20.,19.),(-64.,3.,36.,28.),(-39.,2.,54.,39.),(-18.,1.,63.,46.),
            (7.,0.,66.,48.),(32.,1.,64.,47.),(59.,3.,50.,39.)],16)
        g.striping(0,colors+colors[::-1])
        for s in (-1,1):
            g.curve('lamp',[(-62.,15.*s,20.),(-43.,33.*s,31.),(-23.,41.*s,37.),
                   (6.,44.*s,38.),(29.,41.*s,33.)],(1.52,2.16,1.9,1.76,1.38),8)
        g.oval('ink',(-3.,0,-39.),(33.,26.,12.46),21,11)
        g.oval('copper',(-3.,0,-44.1),(18.,18.,8.16),18,10)
        g.oval('lamp',(-3.,0,-49.53),(9.33,9.33,3.8),16,10)
        return
    sections=[(-78,2,18,17),(-65,3,33,25),(-41,2,49,34),(-18,1,58,41),
              (7,.3,61,44),(33,1,58,42),(59,3,45,35)]
    g.x('deep',sections,g.sides(32,16))
    # Individual ceramic plates step from the collar to the tail stock.
    for k in range(4):
        first,mid,end=sections[k:k+3]
        def raise_row(row,offset):
            x,z,w,h=row
            return x,z,w+offset,h+offset
        panel=[raise_row(first,1.23),raise_row(mid,4.77),raise_row(end,2.21)]
        g.half('petrol' if k==0 else 'cerulean' if k<3 else 'porcelain',panel,(-57,57),3.14,14)
        if not g.low:
            rim=[raise_row(first,1.37),raise_row(mid,5.27),raise_row(end,2.49)]
            for s in (-1,1):g.half('wire',rim,(52*s,56*s),1.72,3)
    g.half('shell',[(-44,1,54,40),(-27,2,59,46),(-6,2,64,48),(9,1,67,51),(41,4,58,47)],
           (-14,14),4.4,9)
    g.half('reed',[(-58,2,48,34),(-32,2,56,46),(4,2,57,52),(42,3,52,48)],
           (-3,3),2.97,4)
    for s in (-1,1):
        def tile(key,span,d,lo,hi,n=7,seal=2.51):
            u=[(x,z,w+d,h+d) for x,z,w,h in span]
            g.half(key,u,(lo*s,hi*s),seal,n)
        tile('midnight',sections[1:],2.5,58.,130.,14)
        tile('petrol',sections[1:],4.06,59.,87.)
        tile('copper',sections[1:-1],4.71,85.,92.,6)
        tile('ceramic',sections[1:],5.34,103.,138.,10)
        tile('ivory',sections[2:],5.79,121.,144.,8)
        tile('ink',sections,2.47,141.,174.,10)
        tile('reed',sections[1:],5.86,141.,145.,4)
        # Underside filter vents. Alternating deep vanes and inset traces
        # are readable from below the wing as the creature passes.
        for j in range(4 if not g.low else 2):
            x=-27.41+j*(14.76 if not g.low else 32.83)
            a=abs(x-6.1)
            data=[(x-9,0,68.2-a*.253,50.08-a*.15),(x-2,0,72.68-a*.21,53.36-a*.17),
                  (x+3,0,70.78-a*.19,49.25-a*.13)]
            tile('pool' if j%2 else 'steel',data,.77,113,149,6)
            if not g.low:
                tile('lamp',data[1:],1.01,131,142,3)
        # A lateral power line threads through the shoulder plates.
        g.curve('ink',[(-71,18*s,19),(-43,36*s,35.),(-23,41*s,38.),
                (6,44*s,39.),(26,42*s,37.)],(3.9,4.48,3.84,3.2,2.7),9)
        g.curve('lamp',[(-70,18*s,22.1),(-43,36*s,39.1),(-23,41*s,41.5),
                (6,44*s,42.1),(26,42*s,39.6)],(1.08,1.71,1.5,1.31,.9),7)
        if not g.low:
            for j in range(4):
                x=12.59-14.81*j
                y=28.47-1.03*j
                z=47.75-max(0,j-2)*2.34
                g.tube('graphite',(x,s*y,z-6.72),(x,s*y,z-.55),3.3,2.44,7)
                g.tube('titanium',(x,s*y,z-1.34),(x,s*y,z+.66),1.86,1.41,7)
    # The belly carries a recessed reverse-fan with a metal torque band.
    g.oval('ink',(-3.,0,-38.1),(35.69,24.26,12.46),18,8)
    for i,(c,r,z) in enumerate([('copper',18.44,-45.),('midnight',15.74,-48.03),('steel',13.09,-49.89),('lamp',8.74,-51.18)]):
        g.z(c,[(z+3.42,r*1.04,r,-2.),(z-1.62,r*.96,r*.94,-2.)],g.sides(21,10))
    g.oval('void',(-2.1,0,-52.5),(6.06,6.06,2.19),12,6)

def crown(g):
    # Swept dorsal antenna. The cap at (-28,0,43) anchors all three arcs.
    g.oval('ink',(-3,0,4.72),(34.,19.,11.29),18,9)
    g.oval('copper',(-1,0,7.6),(30.62,16.61,11.27),16,8)
    g.oval('deep',(-2.33,0,13.72),(23.87,13.44,9.34),16,8)
    g.petal('petrol',[((8.,0,7.64),20.,8.8),((-3.4,0,23.61),16.4,8.3),
                    ((-29.23,0,41.3),8.8,4.49),((-57.,0,51.62),1.77,1.6)],(1,0,0))
    for s in (-1,1):
        g.tip('ceramic',(20.,s*7.3,7.),(-8.,s*10.03,24.),
              (-49.43,s*4.37,43.8),7.3,2.87,(0,0,1))
        g.tip('dusk',(9,s*10,8.),(-16.,s*13,20.),(-54.,s*14.,32.),6.2,3.6,(0,0,1))
        g.curve('wire',[(22.5,s*6.4,11.),(-.31,s*6.4,30.),
            (-23.54,s*4.3,42.81),(-53.82,s*1.85,51.23)],(1.36,1.43,1.02,.41),7)
        g.curve('lamp',[(4.83,s*9.81,19.),(-6.31,s*12.93,25.),
            (-27.,s*6.41,39.16)],(1.36,1.43,.83),7)
    g.oval('ink',(-27,0,41.13),(8.44,7.93,8.7),12,7)
    g.oval('lamp',(-28,0,43),(7.9,8.74,8.21),14,6)
    g.tube('wire',(-28.,-9.13,43),(-28.,9.13,43),4.26,4.26,10)

def clasper(g):
    # Paired posterior fins sit either side of the central whip.
    points=[((6.,0.,.23),13.,8.),((-12.,7.,-3.1),17.14,7.11),
            ((-36.,14.,-4.4),14.88,5.26),((-61.,20.1,-7.62),6.71,2.88),((-81.,21.,-1.1),1.47,1.77)]
    g.petal('ink',points)
    g.petal('cerulean',[(V(q)+V((0,.12*w,.32*h)),w*.93,h*.92) for q,w,h in points])
    g.petal('pool',[(V(q)+V((0,.16*w,.91*h)),w*.53,h*.44) for q,w,h in points])
    g.tip('porcelain',(9.,13.,3.),(-24.,26.,-1.),(-68.,36.4,-2.3),7.,2.57)
    g.curve('copper',[V(q)+V((0,w*.95,0)) for q,w,h in points],(1.51,2.05,1.8,.96,.52),8)
    g.curve('ice',[V(q)+V((0,w*.16,h*1.26)) for q,w,h in points],
            (1.02,1.3,.71,.62,.3),6)
    if not g.low:
        for j in range(3):
            q=-16.-j*7.6
            g.tip('deep',(q,4.+j*3.6,5.21-j*1.6),(q-5.,16.+j*2.3,4.03-j*1.79),
                  (q-17.,30.,-.78-j*2.02),2.3,1.5,(1,0,0))

def segment(g,index):
    span=[30,32,31,27][index]
    r=[15.2,12.8,10.17,8.42][index]
    env=[(-span-2,.5,r*.66,r*.65),(-span+4,.6,r*.81,r*.73),
         (-span*.4,.3,r*.91,r*.89),(-2.,.1,r,r),(3.9,0,r*.87,r*.87)]
    g.x('ink',env,g.sides(16,9))
    g.x('graphite',[(-3.6,0,r,r),(3.,0,r,r),(r*.75,0,r*.61,r*.61)],g.sides(11,7))
    g.tube('copper',(-.3,0,0),(-5.03,0,0),r*1.13,r*1.13,15)
    g.tube('steel',(-span+5.17,0,0),(-span+1.77,0,0),r*.83,r*.83,14)
    for s in (-1,1):
        rows=[(-span-6,1.,r*.49,r*.71),(-span+9,.41,r*1.07,r*1.24),
              (-6.8,.41,r*1.21,r*1.25),(-4.9,.32,r*1.08,r*1.06)]
        g.half('petrol' if index<2 else 'midnight',rows,(s*8,s*137),1.77,8)
        g.half('reed',rows[1:],(s*37,s*45),1.77,4)
        g.curve('ice',[(x,r0*s*.92,z+.28*h) for x,z,r0,h in rows],
                (.73,1.31,1.46,.71),6)
        if not g.low and s==1:
            g.tube('wire',(-8.12,0,0),(-9.21,0,0),r*1.02,r*1.03,11)
            g.bolt('titanium',-6.9,r*.99,pi,1.2)
    g.tip('ceramic',(-.21,0,r*.88),(-span*.45,0,r*1.23),(-span-9.,0,r*.97),r*.37,r*.24)

def barb(g):
    g.x('graphite',[(-26.,0,3.5,3.5),(-17.,0,6.7,6.4),(-4.,0,9.,9.33),(3.,0,7.,7.)],g.sides(16,9))
    g.rim('copper',-1.74,9.84,8.43,3.21,16)
    for s in (-1,1):
        g.petal('wire',[((.21,s*5.,-.4),3.83,4.41),((-13.,s*9.01,2.72),4.41,4.12),
            ((-24.,s*9.63,6.55),3.17,2.97),((-34.,s*4.57,10.39),.77,.94)],(0,1,0))
        g.curve('ink',[(-2.,s*6.,-1.),(-13.,s*10.91,2.4),(-24.,s*11.2,5.21),(-33.,s*5.61,9.53)],
                (2.31,1.83,1.47,.67),7)
    g.oval('lamp',(-27.,0.,4.),(5.77,6.41,6.77),14,8)
    g.curve('ice',[(-4.7,0,8.6),(-15.,0,7.73),(-24.,0,8.61)],(1.87,1.39,.84),7)
