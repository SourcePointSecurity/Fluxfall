
"""Inlaid backs, mechanical lightning suppressors, feed and recoil indicators."""
from FoundryParts import *
from random import Random
def trim_stock(i,x,m,cap,c):
    rng=Random(1147+i)
    # Finite register and tritium bars set on the shooter side of the slide.
    panel('Crown','gun',(-6.18,0,7.17),Y,Z,5.46,1.87,.56,.32)
    panel('Zero','black',(-6.46,0,7.12),Y,Z,4.91,1.55,.21,.29)
    number('silver',-6.57,0,7.16,str(39+i),.47)
    for s in sides:
        for j in range(4):
            box(c if j<=i else 'steel',-6.58,(.96+j*.29)*s,7.14,.092,.161,.39+.13*j,rot=(0,0,13*s))
        bolt((-6.49,s*2.3,7.15),(-1,0,0),.21)
        tube('gun',(-4.13,s*2.86,7.86),.78,.92,1,12)
        tube('brass',(-4.13,s*3.31,7.86),.67,.38,1,10)
        for j in range(6):
            a=j*60
            p=polar((-4.13,s*3.39,7.86),.61,a,axis=1)
            tube('gun',p,.176,.33,1,7)
        tube(c,(-4.13,s*3.5,7.86),.26,.16,1,8)
        for j in range(8):
            box('steel',-4.21+.77*j,s*2.906,5.83+rng.uniform(-.23,.34),rng.uniform(.21,.46),.15,.06,rot=(9,0,0))
        # Side saddle with three locator marks
        box('black',-1.51,s*2.84,4.44,4.13,.62,.78,.14)
        for j in range(5):
            box(cap if j>1 else 'steel',-2.94+j*.71,s*3.16,4.46,.36,.07,.53,rot=(-16,0,0))
        for j in range(9):
            box('silver',8.51+j*.57,s*1.48,7.28,.11,.49 if j%3==0 else .24,.036)
        for x0 in (8.2,13.81):bolt((x0,s*.85,7.27),Z,.21)
        tube('gun',(1.09,s*2.91,1.51),.65,.44,1,10)
        tube('brass',(1.09,s*3.13,1.51),.43,.32,1,8)
        box('black',1.09,s*3.31,1.51,.61,.09,.15,rot=(15*i,0,0))
    if i==0:
        # Solar visor. Nested offset facets over a dark rail.
        panel('Forehead',cap,(-11.7,0,6.39),X,Y,9.62,4.41,1.11,.56)
        panel('Baffling','black',(-11.67,0,6.95),X,Y,8.83,3.34,.38,.81)
        arc('brass',(-11.96,0,7.16),1.55,1.31,.26,20,2)
        tube('gun',(-11.96,0,7.15),1.32,.22,2,14)
        for j in range(8):
            a=45*j
            beam('Sunburst',c,polar((-11.96,0,7.26),.48,a,axis=2),polar((-11.96,0,7.32),1.17,a,axis=2),.19,.041,5)
        tube(cap,(-11.96,0,7.32),.52,.29,2,8)
        for s in sides:
            for j in range(4):
                box(m,-11.86+s*(1.92+j*.56),0,7.18,.33,2.11,.16,rot=(0,-s*12,0))
            for j in range(3):
                box(cap,-13.36+j*1.16,s*2.51,4.39,.72,.26,2.44,rot=(22,0,0))
        box(m,-16.38,0,5.11,1.29,5.91,3.22,.36)
        for s in sides:box(c,-16.98,1.78*s,5.62,.34,.46,1.32,rot=(0,0,-27*s))
    elif i==1:
        # Dual pressure flasks floating in thermoplastic isolators.
        box('black',-14.32,0,6.22,12.63,3.89,1.16,.24)
        for s in sides:
            y=s*1.34
            tube('steel',(-14.15,y,6.43),1.21,11.61,0,16)
            tube('tundra',(-14.42,y,6.48),1.31,8.94,0,16)
            for j in range(3):
                x0=-18.65+j*4.32
                arc('gun',(x0,y,6.49),1.46,1.18,.65,12,lip=.13)
                arc(c,(x0+.44,y,6.49),1.34,1.21,.28,12)
            box(m,-14.33,s*2.54,4.1,11.79,.83,1.44,.22)
            for j in range(7):
                box('gun',-17.99+.97*j,s*2.91,4.08,.47,.2,.91,rot=(-21,0,0))
            dial((-20.81,s*1.34,6.39),1.22,c,88+s*42)
        box('steel',-14.22,0,1.34,11.77,5.42,1.71,.33)
        for j in range(4):
            box('gun',-16.89+j*1.87,0,1.31,1.19,5.72,2.06,.21,rot=(-18,0,0))
    elif i==2:
        # Marquetry crescents and gold-ribbed root.
        panel('Jade',m,(-10.45,0,6.34),X,Y,8.45,4.09,1.42,.88)
        for s in sides:
            arc('brass',(-10.75,0,7.07),1.84,1.56,.26,10,2,10+(s+1)*90,170+(s+1)*90)
            wire('brass',[(-14.11,0,6.95),(-12.61,s*1.72,6.82),(-10.34,s*2.15,6.42),(-8.73,s*2.23,5.63)],.21,6)
            wire('patina',[(-13.64,s*1.93,3),(-11.88,s*2.79,4.33),(-10.46,s*2.74,5.31),(-9.36,s*1.31,6.34)],.53,7)
            for j in range(3):
                x0=-13.41+1.53*j
                beam('Leaf','brass',(x0,s*2.26,3.92+j*.72),(x0+1.87,s*2.56,3.11+j*.72),.55,.09,6)
        tube('black',(-10.7,0,7.09),1.33,.39,2,8)
        tube(c,(-10.7,0,7.23),.94,.71,2,6)
        dial((-14.51,0,5.51),2.03,c,137)
    else:
        # Shielded accumulator cells with each end toed outward.
        box('black',-14.24,0,6.41,12.37,5.41,1.23,.29)
        for j in range(8):
            x0=-18.51+j*1.36
            box(m,x0,0,7.31,.93,5.14,1.45,.15,rot=(14,0,0))
            box(c if j%3==1 else 'steel',x0+.15,0,7.96,.44,3.17,.36,.07,rot=(14,0,0))
        for s in sides:
            tube('gun',(-15.81,s*2.41,4.46),1.41,11.77,0,12)
            for j in range(9):tube('brass',(-20.33+j*1.13,s*2.41,4.46),1.54,.56,0,10)
            tube('steel',(-21.52,s*2.41,4.46),1.27,1.51,0,12)
            tube('black',(-22.28,s*2.41,4.46),.95,.28,0,10)
            tube(c,(-22.37,s*2.41,4.46),.61,.33,0,8)
        box('gun',-20.5,0,6.5,2.79,5.57,2.8,.29)
        for j in range(5):
            box(c if j<4 else 'brass',-21.9,-1.87+j*.93,6.83,.34,.51,1.17,rot=(0,0,25))

