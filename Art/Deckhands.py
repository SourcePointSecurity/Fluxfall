"""Deckhands. Dress the ten existing Afterimage rigs for the flight deck.

All geometry is in local centimetres. Keep the original high-speed and cast
meshes for combat. Their fixed-length links, ankle pivots and exact wheel or
boot contact patches are also the starting point for these turntable pieces.
Run with --write to install the seventy meshes and native binding table.
"""
from pathlib import Path
from math import cos, sin, tau, radians
import sys
sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(HERE))
import Afterimage as G
import Solstice, FurnaceFigures, FireflyFigures, SunprintModels

FAMILIES = (G, Solstice, FurnaceFigures, FireflyFigures, SunprintModels)
NAMES = tuple(name.lower() for family in FAMILIES for name in family.roster)
PARTS = tuple(G.joints[12:18])
OUT = ROOT/'Content'/'Models'
IN = G.OUT
assert NAMES == tuple('echo ferris kora vale juno cairn rill orris suri kest'.split())


def palette(i):
    return FAMILIES[i//2].colors(i % 2)


def key(i, j):
    if j==18:
        return NAMES[i]+'_snd_stand'
    return NAMES[i]+'_snd_'+PARTS[j-12]


def coin(s, x, y, z, r, segments, face='lamp', rim='metal'):
    """A countersunk bearing. Keep the decorative surface facing outwards."""
    G.hub('dark', (x, s*y, z), r, 2.40, segments, G.Y, 'Bushed joint')
    G.hub(rim, (x, s*(y+1.31), z), .85*r, 1.27, segments, G.Y, 'Bezel')
    G.hub('ink', (x, s*(y+2.02), z), .64*r, .56, segments, G.Y, 'Gasket')
    G.hub(face, (x, s*(y+2.44), z), .43*r, .59, segments, G.Y, 'Button')


def vane(s, y, root, tip, half, color='main', edge='metal', label='Vane'):
    """Swept side plate with a raised folded rib."""
    x, z = root
    u, v = tip
    a, b, _ = G.unit((z-v, u-x, 0.))
    def outline(t, h):
        return [(x+h*a, z+h*b), (u+t*h*a, v+t*h*b),
                (u-t*h*a, v-t*h*b), (x-h*a, z-h*b)]
    G.band(color, y*s, 2.19, outline(.16, half), label)
    G.band(edge, (y+1.17)*s, .78, outline(.16, half*.46), label+' fold')


def grille(s, x, y, z, width, height, n, color):
    G.side('dark', x, s*y, z, width, 3., height, 1.32, 'Vent backing')
    for k in range(n):
        t=z+height*(.5-(k+.5)/n)
        G.band(color if k else 'lamp', s*(y+1.68), 1.08,
               [(x-width*.43, t+.09), (x+width*.41, t+1.01),
                (x+width*.41, t-.04), (x-width*.43, t-1.08)], 'Vent louvre')


def dial(s, x, y, z, radius, n, accent='metal', pointer=0.):
    """Open rim with live index, quarter marks and counterweight."""
    G.hub('main', (x,s*y,z), radius+.81, 2.08, 16, G.Y, 'Instrument drum')
    G.hub('ink', (x,s*(y+1.3),z), radius, .74, 16, G.Y, 'Glass')
    G.rim(accent, (x,s*(y+1.74),z), radius+.58, 1.16, 1.6, 20, 1)
    for k in range(n):
        a=k*tau/n
        def mark(t):
            return (x+t*cos(a),s*(y+2.06),z+t*sin(a))
        G.beam('lamp' if k%(n//4)==0 else 'light', mark(radius*.62),
               mark(radius*.90), .34, n=6, label='Timing index')
    G.beam('edge', (x-radius*.42*cos(pointer), s*(y+2.24), z-radius*.42*sin(pointer)),
           (x+radius*.70*cos(pointer), s*(y+2.24), z+radius*.70*sin(pointer)),
           .69, .26, 6, 'Needle')
    G.hub('lamp', (x,s*(y+2.65),z), .91, .72, 8, G.Y, 'Pivot')


def diamond(s, x, y, z, r, h, color='lamp'):
    for layer, (scale, ink) in enumerate(((1., 'metal'), (.78, 'dark'), (.49, color))):
        a=r*scale
        b=h*scale
        G.band(ink, s*(y+layer*.81), 1.20, [(x+a,z),(x,z+b),(x-a,z),(x,z-b)], 'Facet')


def leg(i, s):
    """Guards sit outside the existing thigh armor, clear of the knee pivot."""
    if i == 0:  # Echo. A second hand and two winged watch guards.
        G.side('silk', -1, s*10.1, -18.2, 17.7, 4.6, 21.8, 4.2, 'Watch case')
        for t in (0,1):
            vane(s, 12.1, (-.4,-19.3-4*t), (-18.7+4*t, -9.4-9*t), 3.5-t, 'edge', 'light')
        dial(s, .3, 13.3, -18.2, 6.7, 12, 'metal', radians(55*s))
    elif i == 1:  # Ferris. U-shaped induction yoke, polarity terminals.
        G.side('silk', 0, s*10.5, -19., 16.4, 4., 22., 3.4, 'Armature')
        G.rim('metal', (0,s*13.5,-17.4), 9.1, 3.82, 4.42, 16, 1, (0.,tau/2))
        for a in (-1,1):
            G.side('edge', a*7.18, s*13.5, -21.5, 3.73, 4.39, 9.5, .95)
            G.side('light' if a==s else 'lamp', a*7.18, s*13.5, -27., 4.31, 4.91, 3.4, .66, 'Pole')
        coin(s, 0, 13.2, -18., 4.82, 10)
    elif i == 2:  # Kora. Ascending red and gold lamellar skirt.
        for k in range(3):
            x=-.61-1.31*k
            z=-10.82-6.67*k
            y=16.47+.62*k
            G.side('main', x,s*y,z,21.+k,3.32,7.96,1.8,'Tasset')
            G.side('metal', x,s*(y+1.45),z-2.41,20.3+k,1.54,1.67,.61,'Gold hem')
            for j in (-1,1):
                G.hub('light', (x+6.3*j,s*(y+1.8),z+.97), .94, 1.26, 8, G.Y, 'Lacing')
        vane(s, 16.12, (-8.1,-18.),(-17.6,-3.2),3.19,'silk','gold')
    elif i == 3:  # Vale. Twin pressure flasks and a faceted level window.
        for j in (-1,1):
            x=-.4+4.58*j
            G.hub('silk', (x,s*14.6,-18.4),4.36,16.,12,G.Z,'Cylinder')
            for k in (-1,1):
                G.hub('metal',(x,s*14.6,-18.4+k*6.2),4.74,2.81,12,G.Z,'Strap')
            G.hub('lamp',(x,s*14.6,-9.8),2.38,2.48,10,G.Z,'Valve')
        diamond(s,0,18.17,-18.41,3.94,7.66)
    elif i == 4:  # Juno. Number stripe and a faired brake wing.
        G.side('silk',-.81,s*11.13,-18.6,16.76,3.68,21.,3.91,'Brake housing')
        for j in range(3):
            vane(s,12.81,(-2.,-15.-4.33*j),(-20.+3.2*j,-7.6-5.33*j),
                 2.25,'edge','light' if j else 'metal')
        G.side('metal',4.82,s*13.1,-18.6,3.61,2.22,19.,1.5,'Racing stripe')
        coin(s,2.96,14.35,-18.7,4.99,10)
    elif i == 5:  # Cairn. Load-bearing ballast guard with three vent stacks.
        G.side('silk',-.9,s*13.15,-18.,21.71,6.82,24.,4.01,'Counterweight')
        grille(s,-1.,16.1,-17.4,15.7,15.2,4,'edge')
        for x in (-10.,8.):
            G.side('metal',x,s*16.6,-17.7,2.83,2.19,17.93,.91,'Tie')
            for z in (-23.8,-11.8):
                G.hub('light',(x,s*17.92,z),.87,.94,6,G.Y)
    elif i == 6:  # Rill. Folding courier fletches with wheat-colored tips.
        for j in range(3):
            vane(s,14.72, (4.1,-13.5-4.66*j),(-12.7-3.1*j,-5.1-6.27*j),
                 2.94,'main','light' if j==1 else 'edge')
        G.side('silk',4.5,s*15.,-18.1,5.31,3.07,15.36,1.29,'Latch')
        diamond(s,3.93,16.34,-18.,3.42,6.14)
    elif i == 7:  # Orris. Graduated organ pipes on a gilded bell bracket.
        for j in range(4):
            x=4.-4.55*j
            h=13.31+3.1*j
            G.hub('silk',(x,s*15.6,-8.-.5*h),2.36,h,10,G.Z,'Pipe')
            G.hub('metal',(x,s*15.6,-8.-h),2.73,2.65,10,G.Z,'Ferrule')
            G.hub('lamp',(x,s*15.6,-9.63-h),1.54,1.61,8,G.Z,'Reed')
        G.side('warm',-2.94,s*17.68,-13.04,19.32,1.66,3.01,1.28,'Brace')
    elif i == 8:  # Suri. Azimuth dial on a gold-rimmed survey case.
        G.side('glaze',-2.,s*15.08,-17.7,18.26,4.03,20.44,3.91,'Transit')
        dial(s,-1.3,17.02,-17.3,7.03,16,'gold',radians(40-21*s))
        for j in range(2):
            vane(s,16.31,(-8.6,-17.-4*j),(-20.6,-7.3-8.4*j),2.43,'main','gold')
    elif i == 9:  # Kest. Two oxygen bottles and a reflective rescue panel.
        G.side('glaze',-2.,s*15.38,-17.92,17.32,4.05,19.32,3.91,'Belt pocket')
        for j in (-1,1):
            x=-1.1+j*4.71
            G.hub('main',(x,s*17.35,-18.01),4.25,15.54,12,G.Z,'Oxygen')
            G.hub('silver',(x,s*17.35,-10.17),3.61,2.84,10,G.Z,'Regulator')
            G.hub('lamp',(x,s*17.35,-8.54),2.16,1.31,8,G.Z,'Signal')
        G.side('light',-1.1,s*21.06,-18.,16.91,1.62,4.26,1.11,'High visibility')
        diamond(s,-1.1,21.91,-18.,3.1,4.11)


def greave(i, s):
    """Mirror the pilots' headgear on each knee, leaving the bare joint free."""
    if i == 0:
        G.side('main',-1.41,s*7.03,-14.1,14.34,4.79,20.17,2.61,'Shin case')
        coin(s,-1.,9.2,-12.13,6.88,12,'light','edge')
        for k in (-1,1):
            vane(s,9.76,(-2.12,-15.-3.*k),(-17.1+2.51*k,-9.24-5.9*k),
                 2.35,'silk','light' if k<0 else 'edge')
        G.rim('metal',(14.2,0,-1.58),6.16,1.11,1.76,18,0,(.51,5.91))
        for k in range(4):
            a=k*tau/4
            G.hub('lamp',(15.11,5.52*cos(a),-1.58+5.52*sin(a)),.77,1.31,8,G.X)
    elif i == 1:
        G.side('main',-1.,s*7.25,-14.6,17.41,5.23,20.21,3.44,'Clutch housing')
        coin(s,-1.,9.74,-13.1,7.61,14)
        for k in range(8):
            a=tau*k/8
            G.beam('metal',(-1.+6.34*cos(a),s*11.4,-13.1+6.34*sin(a)),
                   (-1.+9.03*cos(a+.12),s*11.4,-13.1+9.03*sin(a+.12)),1.32,.94,6,'Pawl')
        for y in (-4.57,4.57):
            G.face('edge',12.21,y,-17.2,2.44,2.22,16.62,.89)
    elif i == 2:
        G.rim('metal',(14.4,0,-1.98),7.36,1.92,1.6,16,0,(2.88,6.53))
        for d in (-1,1):
            G.plate('gold',14.6,1.06,[(d*4.71,-4.81),(d*10.3,3.96),(d*6.7,-5.4)])
        for j in range(3):
            vane(s,8.86, (2.,-7.-6.1*j),(-12.+2.1*j,-3.9-7.1*j),
                 3.47,'main','metal')
        coin(s,2.,10.,-6.84,3.61,8)
    elif i == 3:
        G.side('silk',-.8,s*8.51,-14.31,14.86,4.78,19.4,3.61,'Water gauge')
        for k in range(3):
            G.side('metal',-4.7+4.38*k,s*10.83,-14.71,3.18,1.33,13.8,.92,'Level')
            G.side('lamp' if k==1 else 'light',-4.7+4.38*k,s*11.38,-14.-k*.92,
                   1.77,1.19,9.4-2.19*k,.64,'Float')
        G.plate('silk',14.6,1.55,[(0,4.3),(4.21,-1.7),(0,-7.7),(-4.21,-1.7)])
        G.plate('lamp',15.53,.91,[(0,2.),(2.13,-1.7),(0,-5.4),(-2.13,-1.7)])
    elif i == 4:
        G.side('silk',-1.,s*8.36,-13.4,16.51,3.89,20.2,2.96,'Kick fairing')
        grille(s,-1.,10.34,-13.1,13.29,14.27,4,'metal')
        for k in range(2):
            vane(s,9.3,(-6.29,-10.1-5*k),(-19.41+3*k,-3.71-6*k),2.31,'main','light')
        for t in (-1,1):
            G.plate('metal',12.1,1.37,[(0,-17.),(4.6*t,-14.04),(4.6*t,-16.61),(0,-19.71)])
    elif i == 5:
        G.side('silk',-3.45,s*8.36,-13.87,14.61,4.29,23.43,3.91,'Track bed')
        for k in range(3):
            x=-3.61+1.68*k
            z=-7.73-k*6.41
            coin(s,x,10.2,z,3.26,8,'light','metal')
        for t in (-1,1):
            G.face('main',12.32,t*4.65,-18.,2.61,4.23,15.81,1.64)
            G.face('lamp',13.49,t*4.65,-15.77,1.17,1.61,5.87,.67)
    elif i == 6:
        G.side('silk',-2.,s*7.01,-13.34,15.31,4.04,17.7,3.18,'Shin buckle')
        for k in range(3):
            vane(s,9.21, (3.,-8.03-5.12*k),(-14.7+2.61*k,-1.12-6.17*k),
                 2.46,'main','light' if k==1 else 'warm')
        coin(s,3.08,10.36,-12.83,3.92,9)
    elif i == 7:
        G.side('silk',-.76,s*7.34,-14.,15.74,4.26,19.87,3.22,'Bell brace')
        G.beam('metal',(-1.,s*11.41,-7.68),(-1.,s*11.41,-17.69),2.13,5.14,12,'Chime')
        G.hub('warm',(-1.,s*11.41,-17.58),5.73,2.28,12,G.Z,'Cuff')
        G.hub('lamp',(-1.,s*11.41,-19.68),2.36,2.52,10,G.Z,'Hammer')
        diamond(s,-1.,15.24,-13.11,2.31,4.61)
    elif i == 8:
        G.side('glaze',-1.12,s*7.57,-14.85,15.73,4.23,17.03,3.71,'Sensor mount')
        for j in range(4):
            x=-3.91+j*2.77
            vane(s,9.3,(x,-13.31),(x+(-2+j)*4.62,-2.21-2.9*abs(j-1)),
                 1.71,'main','gold')
        coin(s,0,10.67,-15.1,6.12,12,'lamp','gold')
    elif i == 9:
        G.side('silk',-1.38,s*7.36,-14.01,16.83,4.31,18.74,2.17,'Rescue mount')
        vane(s,9.13,(-7.91,-18.33),(-15.43,-3.41),4.16,'main','light')
        grille(s,1.,10.02,-12.82,11.23,15.94,4,'edge')
        G.side('light',-.77,s*9.44,-22.61,12.47,2.76,2.86,1.04,'Reflective band')


def shoe(i, s):
    """No new part extends below the contact patch of the original sole."""
    if i < 4:
        # These four began with the same last. The toe box, swept heel and
        # outside ankle hinge are all pilot-specific on the turntable.
        if i == 0:
            G.spine('edge',[(11.9,7.09,-7.63,1.34,1.61,1.63),
                    (17.,7.99,-8.83,.53,1.43,2.63),(22.18,5.34,-8.48,-3.81,1.26,1.99)],'Sabaton')
            G.face('light',22.03,0,-6.02,1.15,7.64,2.22,.73,'Toe stripe')
            for y in (-1,1):
                G.beam('metal',(12.,y*3.4,.99),(18.,y*2.34,-.51),.92,.68,7,'Vamp')
            vane(s,7.73,(-1.,-2.73),(-12.25,5.1),2.55,'main','light')
            coin(s,.37,8.08,-2.1,4.21,10)
        elif i == 1:
            G.side('main',15.26,0,-4.92,12.17,16.63,9.63,2.93,'Toe casting')
            for j in range(3):
                G.face('metal',21.37,5.33*(j-1),-5.04,1.48,4.13,5.21,.91,'Jaw')
            G.hub('edge',(-6.,s*7.34,-3.12),4.5,4.48,12,G.Y,'Heel gear')
            coin(s,-5.26,9.21,-2.64,3.9,10)
            G.side('metal',9.2,s*8.,-6.71,14.33,2.27,2.85,1.13,'Pull rail')
        elif i == 2:
            for j in range(3):
                x=8.43+4.04*j
                G.side('main',x,0,-.71-j*.81,5.1,15.63+.35*j,6.71,1.21,'Lamella')
                G.side('metal',x+1.34,0,2.12-j*.81,1.21,15.92+.35*j,1.13,.44,'Lip')
            G.plate('gold',19.34,2.11,[(-7.7,-6.51),(0,-9.18),(7.7,-6.51),(0,-3.15)])
            vane(s,7.08,(-5.8,-3.93),(-12.61,7.31),3.31,'silk','gold')
            coin(s,-.4,8.36,-2.26,4.63,8,'lamp','gold')
        else:
            G.side('silk',12.91,0,-5.39,15.96,16.46,10.67,2.68,'Pressure cuff')
            G.side('edge',13.44,0,-4.67,8.99,17.37,10.67,2.01,'Gaiter')
            G.face('metal',20.88,0,-5.33,1.73,13.75,5.42,1.17,'Fender')
            G.face('lamp',21.72,0,-5.19,.91,8.41,1.74,.48,'Stop')
            for j in (0,1):
                vane(s,7.41,(-.9,-3.31-j*3.),(-14.+3.*j,2.61-6.32*j),2.,'main','light')
            diamond(s,.13,8.75,-2.36,4.27,4.98)
    elif i == 4:
        G.side('main',7.92,s*7.43,-5.94,18.37,2.28,6.32,1.72,'Skate guard')
        for j in range(3):
            x=2.31+5.04*j
            G.band('metal' if j==0 else 'light',s*8.51,1.07,[(x-1.23,-3.7),(x+1.62,-3.7),
                         (x+3.43,-7.92),(x+.65,-7.92)],'Speed flash')
        vane(s,6.37,(-6.32,-5.07),(-17.83,3.41),2.36,'silk','edge')
        coin(s,-5.,7.48,-4.06,4.03,10)
    elif i == 5:
        G.side('silk',9.31,s*8.67,-6.71,18.27,2.51,6.71,1.31,'Tow link')
        for x in (3.04,15.04):
            coin(s,x,9.51,-6.21,3.11,8,'light','metal')
        for y in (-1,1):
            G.face('main',21.03,5.26*y,-6.24,3.24,4.1,6.46,1.21,'Tow bar')
            G.hub('metal',(22.,5.31*y,-5.),1.7,2.31,8,G.X,'Bolt')
    elif i == 6:
        for j in range(3):
            y=(j-1)*4.81
            G.side('light',17.93,y,-4.46,7.46,3.72,4.93,1.73,'Claw')
            G.side('main',15.66,y,-2.92,7.31,4.22,4.92,1.21,'Claw guard')
        vane(s,7.7,(-3.9,-3.96),(-14.34,7.43),3.,'main','light')
        diamond(s,-3.,8.76,-1.04,3.56,5.44)
    elif i == 7:
        G.side('silk',12.74,0,-4.24,14.98,17.33,7.64,2.12,'Lacquered toe')
        G.face('metal',20.11,0,-5.51,2.18,15.07,3.68,1.14,'Toe rim')
        for x in (11.4,16.66):
            G.side('warm',x,0,-.31,2.79,16.53,2.37,.94,'Binding')
        coin(s,-4.28,8.44,-1.89,4.47,12,'lamp','warm')
        diamond(s,11.5,9.36,-3.67,4.61,3.17)
    elif i == 8:
        G.side('glaze',15.,0,-3.74,13.47,15.63,6.88,2.26,'Survey boot')
        G.rim('gold',(21.24,0,-3.76),5.77,1.98,1.46,14,0,(.08,3.04))
        G.face('light',21.11,0,-4.64,2.26,12.67,2.34,1.,'Lens bed')
        for j in range(2):
            vane(s,8.37,(-.89,-2.73),(-14.87+4.88*j,1.12+5.71*j),2.2,'main','gold')
        coin(s,-4.04,9.38,-1.71,4.1,12,'lamp','gold')
    elif i == 9:
        G.side('glaze',16.71,0,-4.03,10.36,15.11,6.51,1.78,'Rescue toe')
        G.face('light',21.81,0,-4.47,1.68,13.62,3.67,1.08,'Rescue flash')
        G.face('main',22.67,0,-4.63,.91,4.08,3.73,1.04,'Signal band')
        G.side('main',-5.89,s*8.07,-1.18,9.91,4.7,8.47,1.88,'Booster housing')
        G.beam('metal',(-9.61,s*8.06,-1.21),(-14.46,s*8.06,-1.21),
               2.63,3.94,12,'Thrust bell')
        G.hub('dark',(-14.71,s*8.06,-1.21),3.12,.91,12,G.X,'Throat')
        G.hub('lamp',(-15.24,s*8.06,-1.21),1.91,.63,10,G.X,'Beacon')


def stand(i):
    """Twin walking lanes. Preserve the original front badge recess and pin."""
    G.crown('dark',-2.9,0,-52.84,68.4,61.8,4.72,8.08,'Support')
    G.crown('steel',-2.91,0,-50.26,68.72,62.81,1.76,7.61,'Rim')
    G.crown('shell',-2.91,0,-49.51,67.89,62.22,1.02,7.31,'Infill')
    for s in (-1,1):
        G.crown('main',-4.18,s*30.89,-53.11,52.76,4.92,7.22,1.91,'Runner')
        G.crown('metal',-4.34,s*32.69,-52.44,43.37,1.86,1.76,.73,'Trim')
        G.crown('dark',34.84,s*17.03,-52.54,18.47,16.66,6.31,4.15,'Toe support')
        G.crown('steel',36.29,s*17.56,-49.86,17.88,19.29,1.72,3.12,'Toe rest')
        G.face('main',43.28,s*17.61,-53.14,2.64,12.43,4.51,1.16,'Toe rim')
        for k in (-1,0,1):
            G.face('lamp' if k==0 else 'light',44.72,s*(17.66+k*3.71),-53.21,
                   .81,2.26,1.27,.41,'Dock light')
        # Brake pads on either side of the plinth. The skating specialist
        # needs a deeper outside edge for the lateral push on each stride.
        if i == 4:
            G.crown('silk',-13.21,s*42.16,-53.31,57.3,33.66,6.1,7.15,'Skate outrigger')
            G.crown('shell',-13.21,s*44.07,-49.82,57.7,33.2,1.64,6.73,'Roller mat')
            G.face('metal',15.51,s*44.4,-53.7,2.04,15.84,3.11,.77,'Skate trim')
        for k in range(3):
            G.side('lamp' if k==1 else 'light',-4.73+(k-1)*7.81,s*(58.53 if i==4 else 33.47),
                   -54.56,5.09,1.17,1.52,.52,'Wing light')
    G.face('dark',29.55,0,-53.74,3.98,16.81,8.72,2.26,'Badge recess')


def quantize(v):
    return '0' if abs(v)<.0005 else ('%.3f'%v).rstrip('0').rstrip('.')


def packed(i,j):
    label = key(i,j)
    G.part(label)
    if j == 18:
        stand(i)
    else:
        (leg, greave, shoe)[(j-12)%3](i, -1 if j<15 else 1)
    colors = palette(i)
    rows = []
    def add(ink,p):
        rows.append(' '.join([*map(str,ink),*map(quantize,p)]))
    # The original Blender meshes are authoritative. Re-read the authored
    # parts without mutating the existing combat asset or UI fallback.
    source = IN/(NAMES[i]+'_'+('stand' if j==18 else PARTS[j-12])+'.tri')
    for raw in source.read_text('ascii').splitlines():
        if not raw.strip():
            continue
        r = raw.split()
        assert len(r)==12, source
        add(map(int,r[:3]), map(float,r[3:]))
    base = len(rows)
    for color,a,b,c in G.tris(G.models[label]):
        add(bytes.fromhex(colors[color]), a+b+c)
    return ('\n'.join(rows)+'\n').encode('ascii'),base



def soles():
    """Exact support hulls for tilted feet, including the skater's wheels."""
    import numpy as np
    from scipy.spatial import ConvexHull
    offsets = [0]
    lines=['// Generated by Art/Deckhands.py. Left then right per pilot.',
           'inline constexpr V Contact[]={']
    for i in range(10):
        for j in (14,17):
            path = OUT/(key(i,j)+'.tri')
            p = np.unique(np.loadtxt(path)[:,3:].reshape(-1,3), axis=0)
            # Discard upper faces only. Keep rim endpoints as a heel rolls over.
            hull = ConvexHull(p)
            ix = np.unique(hull.simplices[hull.equations[:,2] < -.01])
            lines.append(' // '+key(i,j))
            for q in p[ix]:
                lines.append(' {'+','.join(map(quantize,q))+'},')
            offsets.append(offsets[-1]+len(ix))
    lines += ['};','inline constexpr int Span[]={'+','.join(map(str,offsets))+'};']
    return ('\n'.join(lines)+'\n').encode('ascii')

def metadata():
    lines=['// Generated by Art/Deckhands.py. Each row is left then right, thigh through boot.',
           'static constexpr const TCHAR* Trim[][6]={']
    for i in range(10):
        lines.append(' {'+', '.join('TEXT("'+key(i,j)+'")' for j in range(12,18))+'},')
    lines += ['};','static constexpr const TCHAR* Stands[]={',
              ' '+', '.join('TEXT("'+name+'_snd_stand")' for name in NAMES)+'};']
    return ('\n'.join(lines)+'\n').encode('ascii')


def save(write):
    total=base=0
    for i in range(10):
        n=b=0
        for j in range(12,19):
            path=OUT/(key(i,j)+'.tri')
            payload,source=packed(i,j)
            if write:
                path.write_bytes(payload)
            assert path.read_bytes()==payload, path
            n+=payload.count(b'\n')
            b+=source
        print(f'{NAMES[i]:<8} {n:6d} triangles including {n-b:5d} new')
        total+=n
        base+=b
    path=ROOT/'Source/Flux/DeckhandsTrim.inl'
    if write:
        path.write_bytes(metadata())
    assert path.read_bytes()==metadata(),path
    path=ROOT/'Source/Flux/DeckhandsSoles.inl'
    if write:
        path.write_bytes(soles())
    assert path.read_bytes()==soles(),path
    print(f'Deckhands 60 limb meshes and 10 plinths, {total} triangles, {total-base} new')


if __name__ == '__main__':
    save('--write' in sys.argv)
