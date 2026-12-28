"""Rainwright, a suspended water works and long-haul coast tender."""
from Sculpt import *
name='Rainwright'
title='Rainwright · reservoir carrier'
lamps=('FECF75','88F7F4')
palette={
    'hull':('1E4056','slate'),'deep':('101F37','slate'),'blue':('246782','paint'),
    'enamel':('51929F','paint'),'green':('47AEA5','paint'),'sea':('176677','paint'),
    'rivet':('65525A','metal'),'steel':('5C7C90','metal'),'white':('E9E4C9','paint'),
    'pearl':('C4D4D2','paint'),'sky':('87BCCD','paint'),'trim':('DFA65B','metal'),
    'red':('9B3B2D','paint'),'rust':('BC622F','metal'),'shell':('D66C3C','paint'),
    'ochre':('EEA641','paint'),'canary':('FAD478','paint'),'glass':('1E3D53','glass'),
    'window':('409EB0','glass'),'tar':('101830','slate'),'keel':('23374B','metal')
}
# Joint offsets in metres. The long brass hinges carry the quench vanes.
hinges=((-9,-12.8,5.6),(-9,12.8,5.6))
def make():
    hull=Hull('rainwright',palette)
    core(hull);forecastle(hull);sponsons(hull);towers(hull);stores(hull);drydock(hull)
    parts=[hull]
    for sign,end in [(-1,'left'),(1,'right')]:
        v=Hull('rainwright_'+end,palette)
        quench(v,sign);parts.append(v)
    return parts,clouds()

def core(g):
    # A box keel and two end fairings cradle the barrel-shaped reservoir.
    g.hull('hull',[(-69,0,2,4.2,3.1),(-61,0,.9,11.2,7.4),(-46,0,0,13.8,8.5),
                   (8,0,-.5,14.1,8.5),(42,0,-.8,13.2,8.),(61,0,1.4,8.8,6.3),
                   (70,0,4.2,3.8,3.7)],.46)
    g.hull('keel',[(-60,0,-3.8,7.5,3.8),(-38,0,-7.1,9.1,5.7),
                   (14,0,-8.2,9.8,5.),(54,0,-3.4,7.3,4.6),(61,0,0,3.1,2.9)])
    g.hull('sea',[(-37,0,-9.5,4.6,1.2),(-28,0,-12.4,5.4,2.8),
                  (13,0,-13.,5.,2.8),(35,0,-9.6,2.8,1.4)])
    for i in range(5):
        g.box('steel',(-25+i*9,0,-14.1),(1.35,11.1,2.96))
    for s in (-1,1):
        g.box('lamp',(-6.8,s*4.72,-14.2),(40,.35,.38))
        g.hull('shell',[(-62,s*7.1,1.9,2.91,3.3),(-48,s*10.,.9,4.64,6.2),
                        (-35,s*12.5,-.6,2.84,4.46),(-32,s*12.4,-.5,1.15,3.6)])
        g.hull('pearl',[(-44,s*10.8,-.1,2.1,2.5),(-26,s*12.2,-1.,2.71,3.56),
                        (18,s*11.5,-.28,3.4,3.2),(36,s*11.7,-.5,2.7,2.76)])
        g.beam('steel',(-40,s*14.25,1.45),(35,s*14.5,1.7),1.38,1.15)
        g.pipe('trim',[(-49,s*12.5,1.9),(-41,s*14.7,2.1),(33,s*14.7,2.1),(46,s*9,1.1)],.58,5)
        for i in range(12):
            x=-34+i*5.77
            g.box('glass',(x,s*14.8,-1.03),(4.9,.53,2.48))
            if i%4!=2:g.box('lamp',(x,s*15.09,-.75),(3.75,.1,.56))
        # Rain deflectors slope out from the keel. The two horizontal
        # trusses under each quench assembly are visible in a low fly-by.
        for x in (-29,-14,1,16):
            g.beam('steel',(x-2,s*7.6,-10.6),(x,s*14.6,-2.7),1.08,1.18)
            g.beam('trim',(x-1.1,s*9.3,-9.2),(x+.4,s*14.94,-3.),.46,.44)
        g.pipe('steel',[(-40,s*11.89,4.3),(-36,s*12.8,5.6),(20,s*12.8,5.6),(29,s*8.7,6.1)],1.,7)
        for x in (-35,-16,3,17):
            g.seal('rust',(x,s*12.8,5.6),(1,0,0),1.52,1.54,8)
    g.disk('green',(-9,0,7.35),(1,0,0),[(-34,4.1),(-29.,9.52),(-26,10.2),(21,10.2),(28,9.4),(33,4.5)],14)
    for i,x in enumerate((-36,-25,-14,-3,8,18)):
        g.seal('white' if i in (0,5) else 'hull',(x,0,7.35),(1,0,0),10.76,1.94,14)
        g.seal('ochre' if i in (0,5) else 'steel',(x,0,7.35),(1,0,0),11.,.66,14)
    g.box('tar',(-8,0,17.6),(53,5.7,1.54))
    g.box('sky',(-8,0,18.2),(49,4.9,.7))
    for x in (-31,-10,11):
        g.seal('trim',(x,0,18.3),(0,0,1),2.8,1.13,10)
        g.seal('hull',(x,0,19.6),(0,0,1),1.89,2.11,10)
        g.seal('pearl',(x,0,20.8),(0,0,1),2.26,.65,10)

def forecastle(g):
    # A long nose radar spine above a split prow. Aft supports tuck
    # through the separate fairings so the ventral view stays interesting.
    g.hull('white',[(16,0,3.,9.6,4.8),(29,0,3.9,13.9,6.8),(47,0,4.92,12.6,7.3),
                    (65,0,5.4,7.8,4.9),(73,0,6.1,4.8,2.7)])
    g.hull('ochre',[(32,0,-2.,13.48,1.59),(47,0,-1.3,12.62,1.81),
                     (67,0,3.2,7.02,1.66),(74,0,5.49,4.2,1.1)])
    g.hull('glass',[(23,0,9.1,10.,2.),(34,0,10.66,11.5,4.8),(45,0,11.4,9.61,5.1),(50,0,10.67,7.75,3.91)])
    g.hull('pearl',[(23,0,12.4,10.4,1.),(34,0,15.,12.2,1.76),(47,0,15.7,10.6,1.65),(53,0,15.1,8.2,.75)])
    for s in [-1,1]:
        g.hull('blue',[(25,s*11.9,5.2,1.4,3.51),(31,s*12.2,4.99,2.72,4.69),
                      (49,s*10.86,5.82,2.79,3.75),(59,s*8.21,6.32,1.68,2.8)])
        for j in range(5):
            g.box('glass',(32+j*3.15,s*(14.65-j*.21),5.98),(2.25,.62,4.),Matrix.Rotation(-.25,3,'Y'))
            g.box('sky',(32.3+j*3.15,s*(15.03-j*.21),6.4),(1.74,.23,2.6),Matrix.Rotation(-.25,3,'Y'))
        for j in range(4):
            g.box('window',(34+j*3.24,s*(11.21-.47*j),13.21),(2.79,.8,2.2))
            g.box('lamp',(34+j*3.24,s*(11.7-.47*j),12.84),(1.81,.24,.96))
        g.hull('sea',[(30,s*8.,-5.,2.09,3.1),(45,s*9.3,-5.5,3.75,4.1),
                      (67,s*6.49,1.2,2.64,3.2),(76,s*4.56,2.35,1.6,1.82)])
        g.beam('white',(44,s*12,-6.),(72,s*6.1,1.49),1.4,1.53)
        g.box('pulse',(76.,s*4.56,2.48),(1.3,2.1,2.25))
        g.pipe('steel',[(39,s*6,13.),(51,s*5.4,18.),(58,s*5.4,20.)],(.49,.39,.14),5)
    g.pipe('trim',[(61,0,9.6),(69,0,10.9),(79,0,11.6)],(.79,.48,.37),6)
    g.seal('lamp',(78.7,0,11.6),(1,0,0),.74,1.3,6)
    for i in (-1,0,1):g.box('lamp',(50.,i*3.1,12.41),(.71,2.62,1.47))

def sponsons(g):
    for s in (-1,1):
        # Four cooling outriggers with inset downward-facing hot rings.
        for x in (-41,29):
            y=s*17.3
            g.hull('hull',[(x-13,s*13,-4.,2.3,2.5),(x-4,y,-4.7,5.98,4.75),
                          (x+4,y,-4.1,5.98,4.02),(x+13,s*13,-3.42,2.78,2.9)])
            g.disk('deep',(x,y,-7.),(0,0,1),[(-6,5.7),(-3.4,6.9),(2.8,6.95),(4.7,4.5)],10)
            g.seal('ochre',(x,y,-8.),(0,0,1),7.08,3.3,10)
            g.seal('hull',(x,y,-13.),(0,0,1),6.3,2.5,10)
            g.seal('pearl',(x,y,-14.2),(0,0,1),6.44,.85,10)
            g.seal('pulse',(x,y,-14.86),(0,0,1),5.68,1.,10)
            g.seal('tar',(x,y,-15.38),(0,0,1),3.14,1.37,10)
            g.seal('pulse',(x,y,-16.12),(0,0,1),1.72,.31,8)
            g.beam('steel',(x-8,s*8.,-9.),(x-3,y,-11.),2.1,2.1)
            for j in (-1,1):
                g.box('deep',(x+2.*j,s*23.76,-7.9),(.56,.89,3.7))
                g.beam('white',(x+3.*j,s*19,-2.7),(x+7.*j,s*11.,3.6),1.17,1.42)
        # The rear is not a second nose. Fuel doors and paired exhausts.
        g.disk('keel',(-61,s*6.31,2.11),(1,0,0),[(-10,3.7),(-3,5.36),(5,5.43)],10)
        g.seal('rust',(-69,s*6.31,2.11),(1,0,0),4.43,2.71,10)
        g.seal('pulse',(-71.4,s*6.31,2.11),(1,0,0),3.18,1.03,10)

def towers(g):
    # Raked stabilizers flare from the dark end of the hull.
    for s in [-1,1]:
        y=s*7.53
        g.polygon('hull',[(-61,y,3.),(-71,y,29.),(-60,y,29.),(-43,y,4.)],(0,2.44*s,0),.05)
        g.polygon('white',[(-69.5,y+2.3*s,24.),(-70.6,y+2.3*s,28.),(-59.6,y+2.3*s,28.),
                           (-56.8,y+2.3*s,24.)],(0,.43*s,0))
        g.polygon('shell',[(-66.5,y+2.21*s,14.),(-69.6,y+2.21*s,24.),(-57.1,y+2.21*s,24.),
                            (-50.3,y+2.21*s,14.)],(0,.51*s,0))
        g.pipe('steel',[(-51,y,6.),(-54,y,12.),(-57,y,14.)],1.46,6)
        g.pipe('trim',[(-56.,y,7.),(-62,y,19.),(-67.,y,31.5)],(.98,.57,.43),5)
        g.seal('lamp',(-67.,y,31.71),(0,0,1),.66,1.18,6)
    g.box('rust',(-47,0,8.99),(16.,14.,11.),taper=.8)
    g.box('ochre',(-47,0,15.),(15.7,14.1,2.4))
    for y in (-3.4,3.4):
        g.disk('keel',(-47,y,18.),(0,0,1),[(-5.,3.6),(0,3.33),(6.1,2.68)],8)
        g.seal('pearl',(-47,y,21.),(0,0,1),3.32,1.32,8)
        g.seal('tar',(-47,y,24.02),(0,0,1),3.1,.76,8)
        g.seal('pulse',(-47,y,24.45),(0,0,1),2.74,.14,8)
    # A narrow mast and twin cables describe the ship's scale from below.
    g.disk('hull',(32,0,21),(0,0,1),[(-5.,3.6),(3.,1.14),(9,.55)],7)
    g.box('white',(32.,0.,24.55),(1.41,14.,1.27))
    g.box('ochre',(32.,0.,31.),(5.12,1.8,2.27))
    g.seal('lamp',(32.,0.,32.4),(0,0,1),.56,1.54,6)
    for s in (-1,1):
        g.pipe('steel',cable((32.,0.,28.),(-66.,s*7.65,29.),6.34,9),.17,4)
        g.pipe('steel',cable((32.,0.,26.),(46.,s*8.79,15.7),2.3,4),.22,4)

def stores(g):
    # Slung pressure packs beneath the tank with armoured stop collars.
    for i,x in enumerate([-19.,-5.,9.]):
        g.box('tar',(x,0,-15.36),(9.2,7.98,5.))
        g.box('rust' if i!=1 else 'ochre',(x,0,-17.52),(10.71,11.81,5.72),taper=.92)
        for j in (-1,1):
            g.box('hull',(x+3.95*j,0,-17.64),(.91,12.3,6.21))
            g.box('canary',(x,j*5.8,-17.04),(4.9,.6,2.77))
        g.box('deep',(x,0,-20.39),(6.71,9.62,.91))
        g.box('lamp',(x,0,-20.91),(3.9,6.31,.14))

def quench(g,s):
    # A wing-like bank of heat exchangers. The whole panel hinges on X.
    g.pipe('deep',[(-27,0,0),(26,0,0)],1.63,7)
    for j in (-25,-8,9,24):
        g.beam('steel',(j,0,0),(j-2.7,s*13.5,2.7),1.74,1.6)
        g.beam('trim',(j-2.5,s*13.1,2.5),(j-1,s*5.6,1.06),1.87,.82)
    g.beam('hull',(-28,s*13.3,2.6),(21.4,s*13.3,2.6),1.87,1.95)
    for j in range(12):
        x=-24.+j*4.1
        g.polygon('shell' if j%4 else 'ochre',[(x,s*.5,0),(x+3.51,s*.5,0),(x-.48,s*13.63,2.57),
                  (x-3.9,s*13.63,2.57)],(0,0,.84))
        if j%3==0:g.box('lamp',(x-3.4,s*14.2,2.88),(2.42,.59,.7))
    g.pipe('pearl',[(-28,s*13.5,2.33),(-25,s*15.,2.55),(20,s*15.,2.65)],.47,5)

def clouds():
    out=[]
    for s in (-1,1):
        for x in (-41,29):
            y=17.3*s
            # Six stations along the widening vent cone. Curved rather
            # than screen-aligned, pinned to the underside of the ship.
            for spin in (0.,90.):
                rows=[]
                for k in range(6):
                    t=k/5
                    p=(x-10*t*t,y+1.7*t*t*s,-15.4-34.*t)
                    w=4.26+7.46*t
                    rows.append((p,turn((w,0,0),spin),turn((0,s*(1.+2.*t),0),spin)))
                out.append(Ribbon(0,1.8*s+x*.35+spin,'78F2FC',.54,rows))
        rows=[]
        for k in range(10):
            t=k/9
            rows.append(((-47.-46.*t*t,3.44*s+4.*t*t*s,21.1+18.*t+5.*sin(pi*t)),
                         (3.2+3.6*t,t*5.*s,14.6*t),(1,3.6*t*s,2.*t)))
        out.append(Ribbon(1,3.*s,'C3DFEE',.82,rows))
        rows=[]
        for k in range(7):
            t=k/6
            rows.append(((-70-39.*t,6.31*s+3.58*t*s,1.86+3.1*t*t),
                        (.8,1.5*s,2.8+5.7*t),(.5,1.6*s,1.21*t)))
        out.append(Ribbon(1,1.61*s,'6ABCD4',.58,rows))
    return out

def drydock(g):
    # Repeating triangular box girders, bypass pipes, underside sounder.
    for s in (-1,1):
        for x in (-29.,-14.,1.):
            g.beam('enamel',(x-2,s*8.46,-10.84),(x+15,s*14.67,-2.69),.81,.91)
            g.beam('enamel',(x,s*14.67,-2.69),(x+13.,s*8.46,-10.84),.81,.91)
        for i in (0,1):
            y=10.3+i*1.39
            g.pipe('shell' if i else 'rivet',[(-48.,s*11.7,-6.1),(-33.,s*y,-11.18),
                   (-24.,s*y,-11.71),(10.,s*y,-11.71),(30.,s*10.,-9.42),(45.,s*8.74,-3.5)],.71,6)
        for x in (-24.,-11.,2.,12.):
            g.box('steel',(x,s*10.53,-11.65),(1.08,4.5,1.88))
            g.box('trim',(x,s*12.3,-11.66),(1.8,.86,2.09))
        g.beam('white',(-29.,s*5.8,-18.45),(23.,s*5.78,-18.45),.78,1.24)
        g.beam('steel',(-30.,s*5.78,-18.65),(-39.,s*5.98,-9.01),1.41,1.56)
        g.beam('steel',(22.,s*5.78,-18.65),(32.,s*6.19,-8.7),1.41,1.56)
        for j in range(6):
            x=-25.+j*5.7
            g.box('steel',(x,s*5.94,-17.2),(.81,1.15,5.91))
        g.pipe('rust',[(-34.,s*6.,-10.8),(-28.,s*7.,-15.08),(17.,s*7.,-15.08),(24.,s*5.,-10.8)],.48,5)
        g.beam('shell',(42.,s*7.4,-6.6),(63.,s*5.,-1.2),1.45,1.6)
        g.beam('hull',(40.,s*3.6,-8.6),(61.,s*3.12,-2.),1.13,.89)
        for i in range(4):
            g.box('steel',(43.+i*4.32,s*4.5,-8.4+1.51*i),(1.26,5.,1.64),Matrix.Rotation(-.4,3,'Y'))
        for x in (-41,29):
            for j in (-1,1):
                g.pipe('red',[(x+j*6.88,s*14.91,-4.2),(x+j*6.28,s*20.,-7.43),
                           (x+j*3.91,s*22.3,-10.8),(x+j*2.8,s*22.,-13.4)],.67,5)
    g.disk('steel',(34,0,-9.),(0,0,1),[(-4.,3.38),(-2.,4.72),(2.,4.87)],10)
    g.seal('ochre',(34,0,-12.2),(0,0,1),4.52,.74,10)
    g.disk('glass',(34,0,-13.),(0,0,1),[(-2.1,1.4),(-1.,2.58),(.87,3.69)],10)
    g.seal('lamp',(34,0,-15.),(0,0,1),1.77,.87,9)
