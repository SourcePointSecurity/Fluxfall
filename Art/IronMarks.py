"""Hand-side castings, locator glyphs, gauges, bright edge chips and metal inlay."""
from IronParts import *
import IronParts as g
from random import Random
def marks():
    for i,name in enumerate(('reed','ox','kite')):
        g.active=library[name+'_frame'];g.transform=lambda v:v
        m=('hunter','rust','navy')[i];led=('honey','coal','aqua')[i]
        x=(-3.7,-4.6,-2.24)[i]
        top=x-3.03
        rng=Random(1401+i)
        # Legible family display directly below the split rear blade.
        panel('Sighting computer','steel',(top,0,6.8),Y,Z,5.31,1.74,.28,.23,.91)
        panel('Recess','black',(top-.14,0,6.8),Y,Z,4.95,1.45,.19,.18)
        number('silver',top-.239,0,6.81,('12','60','09')[i],.48)
        for s in sides:
            for j in range(4):
                box(led if j<3-i else 'steel',top-.242,(1+j*.29)*s,6.78,.094,.16,.41+.15*j,rot=(0,0,16*s),label='Readiness')
            bolt((top-.223,2.19*s,6.81),(-1,0,0),.179)
            # Chamfers on the removable sight carrier
            panel('Register','steel',(x-1.33,s*1.31,7.73),X,Y,2.56,.34,.145,.08)
            for j in range(5):
                box('black',x-2.25+j*.33,s*1.28,7.81,.08,.26,.069)
            for j in range(5):
                z=6.16+j*.29
                box('silver',top+.51+rng.uniform(-.15,.11),s*2.749,z,rng.uniform(.12,.56),.06,.043,rot=(-5,0,0),label='Worn lacquer')
            # Enameled fire selector, opposing knurled tension knob.
            tube('steel',(-2.38,2.82*s,3.64),.93,.65,1,12)
            tube('black',(-2.38,3.21*s,3.64),.79,.23,1,12)
            arc('brass',(-2.38,3.32*s,3.64),.76,.59,.181,10,1,22,294)
            box('silver',-2.38,s*3.36,3.64,1.13,.19,.17,rot=(-54+23*i,0,0))
            tube('black',(-2.38,s*3.47,3.64),.21,.13,1,8)
            box(m,-.18,s*2.67,3.82,2.68,.76,1.42,.21)
            for j in range(3):
                box('steel' if j else 'brass',-.8+j*.62,s*3.06,3.72,.36,.11,.86,rot=(16,0,0))
        # Laser-etched registration scale along the mounting pad.
        for s in sides:
            for j in range(10):
                box('silver',8.42+j*.54,s*1.58,7.282,.092,.46 if j%3==0 else .21,.038)
            for x0 in (8.23,13.87):bolt((x0,s*.95,7.27),Z,.23)
        # Scalloped stock collars are safe with the legacy firing glove.
        for s in sides:
            box('gun',-4.45,2.11*s,-10.81,4.19,.42,.89,.14,rot=(7,0,0))
            bolt((-5.57,2.31*s,-10.94),mul(Y,s),.27)
        if i==0:
            # Inlaid diamond compass and radiating burst over the walnut comb.
            panel('Comb','black',(-14.22,0,4.39),X,Y,9.61,3.51,.23,.43)
            panel('Parquet','hunter',(-14.22,0,4.53),X,Y,8.71,2.95,.21,.41)
            p=(-14.26,0,4.62)
            arc('brass',p,1.34,1.13,.17,20,2)
            tube('black',p,1.08,.18,2,12)
            extrusion('silver',[(-15.29,0),(-14.4,-.64),(-12.89,0),(-14.4,.64)],4.71,.14,2)
            tube(led,(-14.32,0,4.81),.28,.14,2,6)
            for s in sides:
                for j in range(4):
                    for k in sides:
                        box('brass',-14.26+s*(1.9+.62*j),k*.56,4.63,.21,1.21,.096,rot=(0,s*k*26,0))
            for j in range(12):
                box('steel',-17.91+.55*j,-1.52,4.44,rng.uniform(.13,.28),.11,.07,label='Buckle rub')
            # Distinctive paired under-tube clasps.
            for s in sides:
                for x0 in (45.42,49.63):
                    box('hunter',x0,s*1.68,.46,1.55,1.01,3.93,.32,rot=(13,0,0))
                    bolt((x0,2.18*s,.52),mul(Y,s),.39)
                tube('brass',(47.43,1.81*s,.35),.25,4.52)
        elif i==1:
            # Tilted instrument nacelle on the butt comb with metal graduation bands.
            station('rust',[(-18.98,0,4.06,3.65,1.6,.37),(-17.78,0,4.31,4.19,2.33,.41),(-11.53,0,4.25,4.48,2.68,.6),(-8.38,0,4.51,3.44,1.65,.49)])
            box('black',-14.87,0,5.39,6.47,3.21,.62,.18)
            for j in range(7):
                box('gun',-17.48+j*.88,0,5.77,.39,3.27,.37,.1)
                box(led if j<2 else 'brass',-17.48+j*.88,0,5.94,.19,1.82,.08)
            for s in sides:
                box('steel',-13.12,s*2.16,4.71,4.28,.42,.89,.15)
                for x0 in (-14.63,-11.66):bolt((x0,s*2.36,4.7),mul(Y,s),.28)
            # High-contrast guide on the outer end of the feed tray.
            panel('Gate','black',(7.58,7.57,3.68),Y,Z,4.78,2.54,.32,.41)
            for j in range(5):
                box('brass' if j<4 else led,7.39,6.21+j*.68,3.61,.089,.34,1.54,rot=(0,0,-20))
            for j in range(7):box('steel',10.48+.81*j,10.73,6.1,.35,.39,.061,label='Abrasion')
        else:
            # Skeletal stock with open reduction windows and opposing hinge locks.
            box('navy',-10.68,0,2.42,2.27,5.23,2.96,.53)
            panel('Window','black',(-11.79,0,2.49),Y,Z,4.28,1.94,.28,.31)
            for j in range(5):box(led if j in (1,3) else 'steel',-11.96,-1.38+.69*j,2.51,.09,.27,1.06,rot=(0,0,-19))
            for s in sides:
                for j in range(4):
                    tube('steel',(-12.15-j*.68,1.65*s,2.33),.75,.26,0,10)
                tube('gun',(-10.78,s*2.55,2.5),.87,.89,1,12)
                tube('steel',(-10.78,s*3,2.5),.48,.21,1,8)
                box('black',-10.78,s*3.1,2.5,.55,.06,.16,rot=(47,0,0))
                panel('Latch','navy',(-15.8,1.63*s,1.06),X,Z,1.41,3.76,.71,.43)
                bolt((-15.74,1.98*s,.71),mul(Y,s),.49)
            for k in (0,1):
                x0=31.89+k*1.22
                tube('gun',(x0,0,2.5),2.77,.82,0,16)
                tube('brass',(x0-.21,0,2.5),2.91,.31,0,16)
            # Ribbing follows the compact folding foregrip.
            for s in sides:
                box('black',25.36,1.86*s,.74,6.12,.96,1.17,.26)
                for j in range(4):
                    box('brass',23.57+1.17*j,s*2.32,.7,.52,.14,.71,rot=(-17,0,0))
