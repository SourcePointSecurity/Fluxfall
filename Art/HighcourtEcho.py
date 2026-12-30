"""Bespoke articulated commissions. See HighcourtArt.tsv for the roster."""
from HighcourtAtelier import *

def bellows_rex():
    # A broad, pressurized shell viewed edge-on behind the head. Four
    # growing spiral ducts are articulated around the center of buoyancy.
    shell=joint('Nautilus',(0,0,98),idle=(1.1,0,1),tell=(7,0,0),strike=(-6,0,0),
            opened=(14,0,0),guard=CROWN|AFT,fold=(18,0,0,21,0,-34))
    loft('shade',[(-95,0,73,21,27),(-81,0,77,37,56),(-55,0,86,53,68),
          (-31,0,95,48,69),(-17,0,94,31,59),(-11,0,86,23,29)],'X',n=22,
          bands=['trim','shell','shade','shell','steel'])
    for j in range(5):
        x=-84+j*15
        halo('trim',(x,0,83+2*j),52+5*sin(j*.78),5,6,lo=-79,hi=79,n=24)
    for s in LR:
        tag=lateral(s)
        wheel=joint('Spiral whorl'+tag,(-54,42*s,93),parent=shell,idle=(s*4,0,0),
               tell=(21,s*11,0),strike=(-24,0,0),opened=(26,s*9,0))
        p=Vector((-49,42*s,92))
        pin('shell',p,58,21,Y*s,end=52,n=26)
        q=[p+Y*s*15+arcpoint(O,5+49*j/51,j*13,'Y') for j in range(52)]
        tube('ridge',q,[2,3.5,6],n=8)
        for j in range(22,52,3):
            rod('plume',q[j],q[j-20],1.45,n=7)
        bezel(p+Y*s*17,10,'ink',Y*s,'light',n=13)
        halo('bright',p+Y*s*14,53,3,5,'Y',n=31)
        joint('Crown fin'+tag,(-19,s*21,128),parent=shell,tell=(-8,0,s*14),opened=(6,0,-s*9),
            idle=(1,0,s*2.1),guard=CROWN,fold=(14,0,s*25,0,0,-16))
        for h in range(4):
            x=9-14*h
            blade('shell' if h%2 else 'plume',[(x,s*10,112+4*h),(x,s*31,126+4*h),
                (x-9,s*34,138+4*h),(x-34,s*(51+h*2),172-5*h)],
                [7,12,9,.55],[4,7,4,.61],normal='Y',edge='trim')
    joint('Snout',(29,0,37),idle=(1,0,0),tell=(-9,0,0),strike=(11,0,0),opened=(-12,0,0))
    loft('shell',[(9,0,27,46,32),(38,0,27,42,31),(56,0,25,34,26),(61,0,26,26,19)],
         'X',n=20,sq=.73,bands=['shade','shell','trim'])
    pin('ink',(64,0,26),19,6,n=18)
    for j in range(-2,3):
        y=5*j
        rod('light',(67,y,14+abs(j)*2),(67,y,38-abs(j)*2),1.5,n=8)
    halo('trim',(69,0,26),17,4,3,n=23)
    joint('Sight collar',(30,0,83),idle=(0,0,1.5),tell=(0,0,15),opened=(0,0,-14))
    halo('shell',(31,0,83),26,11,21,n=27,edge='trim')
    halo('light',(42,0,83),23,2,2,n=31)
    for a in range(0,360,30):stud(arcpoint((43,0,83),27,a),2.1)
    for s in LR:
        tag=lateral(s)
        jaw=joint('Branchial'+tag,(23,32*s,55),idle=(-3,0,2*s),tell=(-16,0,-s*12),
             strike=(17,0,s*11),opened=(-21,0,-s*19))
        quill('shade',(23,s*32,62),(39,s*52,44),(61,s*43,26),(67,s*26,8),
            [8,14,9,2],[7,10,7,1],edge='trim',stripe='ridge')
        fang((54,s*32,12),(69,s*28,15),(76,s*29,39),(80,s*34,49),6.5,'tusk')
        for j in range(4):
            y=s*(37-j*4);z=57-7*j
            curve('bright',(9,y,z),(19,y+10*s,z),(36,y+15*s,z-9),(55,y,z-11),2.63,1.47,n=7)
        joint('Pressure bezel'+tag,(14,0,0),socket=slot(s,10),idle=(0,0,s*2),tell=(0,0,s*15))
        halo('shade',(20,0,0),31,11,31,n=25,edge='trim')
        for j in range(12):
            a=j*30
            p=arcpoint((35,0,0),32,a)
            stud(p,2.5,glow=(j%3==0))
            rod('ridge',p-X*27,p-X*4,2.9,n=7)
        vent=joint('Pressure chamber'+tag,(0,0,-10),socket=slot(s,12),tell=(-11,0,-s*6),
            strike=(9,0,s*12),opened=(-6,0,s*17),guard=flank(s),fold=(0,0,s*5,0,-s*12,0))
        collar((0,3*s,15),(0,6*s,-43),24,'shade',n=16)
        bezel((7,s*29,-11),16,'shell',Y*s,'eye',n=17,teeth=6)
        for j in range(4):
            y=s*(7+j*6)
            tube('trim',[(14,y,2),(25,y,4),(30,y,-13),(26,y,-32),(14,y,-34)],2.5,n=7)
        joint('Release valve'+tag,(3,s*23,-13),parent=vent,spin=(0,s*32,0),opened=(0,0,0,0,9*s,0))
        halo('bright',(7,s*43,-12),19,3.7,5,'Y',n=19)
        for a in range(0,360,120):
            rod('ridge',(6,s*42,-12),arcpoint((6,s*42,-12),19,a,'Y'),2.3,n=7)
        joint('Gauntlet'+tag,(0,0,-14),socket=slot(s),tell=(0,0,s*14),strike=(0,0,-s*11))
        collar((1,0,8),(0,0,-30),23,'shell',n=18)
        halo('light',(0,0,-23),22,3,6,'Z',n=20)
        bezel((24,0,-9),15,'ink',lit='eye',n=16,teeth=5)
        for j in (-1,1):
            fang((16,s*11+j*8,-26),(27,s*12+j*8,-36),(30,s*9+j*8,-53),(21,s*6+j*6,-56),5.2,'steel')
        joint('Pressure boot'+tag,(8,0,-46),socket=slot(s,8))
        loft('shade',[(3,0,-77,29,18),(3,0,-62,28,19),(0,0,-33,19,18)],
             n=14,sq=.63,bands=['steel','shell'])
        for j in range(3):halo('trim',(0,0,-34-j*8),19+j*2,3,4,'Z',n=17)
        bezel((23,0,-44),9,'shade',lit='light',n=13)


def high_prism():
    # Lobed stained-glass wings. Each window has its own cambered panes,
    # a continuous perimeter and a contrasting leaded vein.
    joint('Sun carapace',(0,0,55))
    loft('shell',[(-10,0,-7,14,19),(-4,0,23,21,25),(-9,0,50,24,32),
          (-16,0,76,19,22)],n=16,sq=.81,bands=['banner','shade','shell'])
    halo('trim',(26,0,38),17,5,11,n=19,edge='bright')
    halo('eye',(32,0,38),13,2,2,n=19)
    for s in LR:
        blade('trim',[(21,s*11,43),(23,s*26,52),(17,s*36,72),(-3,s*37,99)],
             [4,7,5,.51],[3,5,4,.45],edge='bright')
    joint('Diadem',(0,0,81),idle=(1,2,0),tell=(-7,0,0),strike=(9,0,0),
          opened=(7,0,0),guard=CROWN,fold=(29,0,0,-2,0,-16))
    loft('shell',[(8,0,62,13,11),(6,0,74,25,21),(2,0,92,23,24),
         (-7,0,103,21,20),(-21,0,119,7,9)],n=17,bands=['ink','shade','shell','trim'])
    for s in LR:
        mask('ink',[(0,75),(6*s,88),(20*s,92),(17*s,77)],27,5,'bright')
        rod('eye',(31,s*5,78),(31,s*17,87),2.1,1.1)
        quill('plume',(24,s*5,89),(27,s*39,101),(5,s*41,148),(-27,s*31,162),
             [3,9,4,.51],[3,5,3,.49],edge='bright')
        curve('trim',(7,s*16,95),(3,s*36,127),(-27,s*14,155),(-59,s*38,171),2.6,1.23)
        pearl('light',(-59,s*38,171),5,n=9)
    # Long dorsal needles sit behind the exposed center of the host.
    crown=joint('Solar spines',(-22,0,101),idle=(0,0,1.4),tell=(-8,0,0),strike=(9,0,0),
           guard=CROWN|AFT,fold=(41,0,0,19,0,-44))
    for j in range(-2,3):
        blade('shade' if j%2 else 'glass',[(-17,14*j,98),(-29,17*j,130),(-34,19*j,157),(-45,21*j,209-14*abs(j))],
           [6,10,5,.55],[5,7,3,.54],edge='trim',stripe='bright')
    for s in LR:
        tag=lateral(s)
        for j in (0,1):
            d=1 if j==0 else -1
            name=tag+(' high' if j==0 else ' low')
            a=(-22,s*27,65-17*j)
            wing=joint('Window'+name,a,idle=(1.4,-s*6,3*s*d),tell=(0,s*19,-s*d*18),
              strike=(-7,-s*18,s*d*22),opened=(5,s*24,s*d*11),phase=(0,0,-s*d*4),
              guard=flank(s)|AFT|(CROWN if not j else 0),fold=(9,s*55,s*d*11,14,-s*8,-9*d),
              rate=2.52+j*.37,delay=.13*j)
            if not j:
                top=cubic(a,(-43,s*63,144),(-81,s*159,223),(-58,s*181,169),16)
                foot=cubic((-29,s*42,52),(-56,s*139,49),(-57,s*177,94),(-53,s*184,153),16)
            else:
                top=cubic(a,(-38,s*141,67),(-56,s*174,41),(-69,s*155,-38),16)
                foot=cubic((-26,s*32,26),(-52,s*71,-44),(-79,s*117,-74),(-69,s*144,-51),16)
            for k in range(4):
                h=top[k*4:k*4+5]
                f=foot[k*4:k*4+5]
                sail(('shade','shell','glass','plume')[k],h,f,3.8,tension=7,edge='trim')
                q=cubic(h[0],h[0]+X*11,f[0]+X*11,f[0],8)
                tube('bright',q,[1.8,2.3,1.7],n=7)
            tube('trim',top,[5,7,5,3],n=11)
            tube('trim',foot,[4,5,4,2],n=10)
            rod('trim',top[-1],foot[-1],3.3,n=9)
            spine=[lerp(p,q,.51)+X*10 for p,q in zip(top,foot)]
            tube('bright',spine,1.7,n=7)
            p=spine[10]
            joint('Prismatic eye'+name,p,parent=wing,spin=(0,0,d*s*28),tell=(0,0,0,5,0,0))
            bezel(p,21 if j==0 else 16,'banner',lit='light',n=19,teeth=7)
            halo('trim',p+X*8,24 if j==0 else 19,3,6,n=21)
            if j:
                joint('Tail ribbon'+tag,foot[8],parent=wing,idle=(7,s*3,s*4),
                    tell=(5,0,-s*14),strike=(2,0,s*15),opened=(0,0,s*21),delay=.22)
                quill('banner',foot[8],(-64,s*91,-73),(-93,s*74,-61),(-94,s*106,-75),
                     [4,13,7,.49],[3,5,3,.45],edge='trim',stripe='light')
        joint('Sun gauntlet'+tag,(0,0,-19),socket=slot(s),idle=(0,0,s*2),
            tell=(12,0,0),strike=(-8,0,0),opened=(-9,0,s*4))
        collar((0,0,-9),(0,0,-51),15,'shell')
        bezel((6,s*16,-28),10,'banner',Y*s,'eye',teeth=6)
        for j in LR:
            fang((0,j*11,-36),(7,j*29,-43),(22,j*25,-61),(34,j*13,-80),5.6,'trim')
        joint('Pendant'+tag,(0,0,-37),socket=slot(s,8),idle=(1,0,s*2.3),tell=(0,0,s*8))
        collar((-1,0,-25),(0,0,-61),12,'shade')
        blade('plume',[(12,0,-18),(18,0,-41),(14,0,-69),(2,0,-106)],
              [7,14,8,.45],[3,6,4,.53],edge='trim',stripe='light')

def maw_of_glass():
    # A glacier-covered squid. Long harpoons slide through the side rails,
    # leaving each live siphon aperture completely free.
    hull=joint('Glacier mantle',(-24,0,50),socket=13,idle=(1.6,0,1.2),tell=(7,0,0),
        strike=(-12,0,0),opened=(-7,0,0),guard=CROWN|AFT,fold=(21,0,0,22,0,-28))
    loft('shell',[(-19,0,9,52,53),(-21,0,40,55,64),(-35,0,78,47,58),
         (-49,0,112,34,36),(-72,0,151,22,17),(-97,0,183,3,3)],
        n=15,sq=.81,bands=['shade','shell','ridge','plume','glass'])
    for j in range(-4,5):
        y=j*12.8
        blade('plume' if j%3 else 'ridge',
            [(23,y,51),(29-.57*abs(y),y,71),(13-.4*abs(y),.87*y,98),(-57,y*.43,164-11*abs(j))],
            [4,11,10,1.1],[4,8,6,.9],edge='bright')
        stud((34-.5*abs(y),y,73),3.,glow=j%3==0)
    bezel((-76,0,79),26,'shade',-X,'light',n=23,teeth=8)
    joint('Ice iris',(0,0,0),socket=11,idle=(0,0,1.7),tell=(0,0,11),opened=(0,0,-12))
    halo('ink',(13,0,0),28,11,22,n=27,edge='trim')
    halo('light',(24,0,0),24,3,3,n=27)
    for i in range(9):
        a=-80+i*20
        p=arcpoint((10,0,0),27,a)
        d=arcpoint(O,1,a)
        blade('ridge',[p,p+d*13+X*4,p+d*31-X*13],[6,9,.5],[4,6,.73],edge='trim')
    joint('Turbine cage',(0,0,0),socket=12)
    halo('shade',(2,0,0),20,5,11,n=26,edge='trim')
    for j in range(8):stud(arcpoint((9,0,0),20,j*45),2.3,glow=j%2==1)
    for s in LR:
        tag=lateral(s)
        # The forward jaws ride the existing paired fangs.
        hook=joint('Glass jaw'+tag,(5,0,-2),socket=46 if s<0 else 47,idle=(3,0,s*1.4),
               tell=(-18,0,s*14),strike=(21,0,-s*17),opened=(-25,s*16,s*22))
        blade('shade',[(0,0,-1),(17,4*s,-6),(22,6*s,-20),(15,4*s,-35)],
              [5,12,11,3],[3,7,6,2],edge='bright')
        fang((16,7*s,-15),(37,13*s,-17),(43,12*s,-39),(26,0,-57),8,'glass')
        for j in range(3):
            p=(19+3*j,s*11,-10-j*8)
            fang(p,(29+j*2,14*s,-13-j*8),(34,s*7,-16-j*8),(36,-s*3,-18-j*8),3.7,'tusk')
        # Spaced dorsal plates flare like the fins of a deep squid.
        fan=joint('Web fin'+tag,(-41,s*44,44),socket=13,idle=(2,s*4,s*3),tell=(7,-s*11,-s*21),
            strike=(-11,s*13,s*21),opened=(11,s*19,s*16),surge=(0,0,s*6),
            guard=flank(s)|AFT|CROWN,fold=(0,43*s,s*19,24,-s*19,-9))
        for j in range(5):
            y=s*(36+j*2)
            z=58-j*9
            quill('shell' if j%2 else 'ridge',(-24,y,z),(-53,81*s,z+11),
                (-68,s*113,z+34),(-99,s*(126-5*j),168-34*j),
                [7,20,14,.55],[4,7,5,.7],edge='trim',stripe='glass')
        bezel((-21,s*66,53),11,'shade',lit='eye',teeth=6)
        # Lightweight barb forks and recocking linkage.
        shaft=joint('Spear rack'+tag,(-17,s*42,56),idle=(2,s*1.7,s*2),tell=(-11,-s*8,-s*12),
             strike=(-24,s*4,s*8),opened=(7,s*7,s*16),delay=.08*(s+1),
             guard=flank(s)|CROWN,fold=(29,s*23,-s*6,4,-s*29,1))
        y=112*s
        truss((-19,s*34,57),(-27,y,62),9)
        truss((-16,y,36),(-19,y,99),7)
        bezel((-8,y,67),16,'shell',lit='light',teeth=5)
        for d in LR:
            collar((-8,y+13*d,35),(-9,y+13*d,86),6,'steel')
        joint('Harpoon'+tag,(-9,y,63),parent=shaft,tell=(-7,0,0,0,0,-16),
             strike=(-9,0,0,12,0,32),opened=(5,0,0,0,0,-19))
        truss((-10,y,12),(-6,y,132),5)
        blade('glass',[(-6,y,99),(-4,y,124),(-7,y,142),(-21,y,183)],
             [6,16,11,.6],[4,8,6,.71],edge='bright',stripe='light')
        for d in LR:
            blade('trim',[(-5,y,143),(-4,y+13*d,123),(-3,y+26*d,102)],
               [6,9,.43],[4,6,.66],edge='bright')
        joint('Siphon petals'+tag,(0,0,0),socket=31 if s<0 else 37,spin=(0,0,s*14),tell=(0,0,s*14))
        halo('shade',(6,0,0),26,6,17,n=24,edge='trim')
        for j in range(5):
            a=72*j
            p=arcpoint((6,0,0),25,a)
            d=arcpoint((0,0,0),1,a)
            blade('plume',[p,p+X*10+d*2,p+X*16+d*4,p+X*22+d*2],
               [4,7,5,.65],[3,4,3,.8],normal=d,edge='trim')

def last_beacon():
    # Three bowed struts converge at a rotating lighthouse. A heavy
    # collector on the left balances the long storm knife on the right.
    joint('Beacon chest',(0,0,42))
    halo('shell',(26,0,45),26,10,16,n=28,edge='trim')
    for j in range(3):
        halo('light',(35,0,45),26,2.6,2.3,lo=j*120,hi=j*120+79,n=9)
    for s in LR:
        q=cubic((34,0,16),(42,s*33,11),(39,s*42,49),(18,s*32,75))
        blade('shade',q,[5,12,9,2.1],[4,7,5,1.3],edge='trim')
    crown=joint('Signal tower',(0,0,85),idle=(1.2,0,1.3),tell=(-7,0,0),strike=(9,0,0),
            opened=(12,0,0),guard=CROWN|AFT,fold=(23,0,0,5,0,-25))
    loft('shade',[(-14,0,76,29,28),(-22,0,88,36,36),(-21,0,124,44,42),
          (-12,0,134,34,37),(-9,0,145,27,31)],n=18,sq=.8,bands=['ink','shell','steel','trim'])
    for j in range(3):
        a=60+j*120
        q=cubic(arcpoint((0,0,83),36,a,'Z'),arcpoint((0,0,121),64,a,'Z'),
                arcpoint((-9,0,177),50,a,'Z'),arcpoint((-9,0,189),15,a,'Z'))
        tube('trim',q,[6,7,4],n=9)
        for p in q[2::3]:pearl('bright',p,7,n=9,k=4)
    halo('plume',(-9,0,146),32,8,9,'Z',n=22)
    halo('shade',(-9,0,184),28,11,8,'Z',n=21,edge='bright')
    pin('steel',(-9,0,191),19,11,'Z',end=12,n=14)
    pin('light',(-9,0,207),4,29,'Z',end=1,n=9)
    joint('Signal drum',(-9,0,163),parent=crown,spin=(0,29,0),
        tell=(0,51,0,0,0,3),strike=(0,-31,0,0,0,-7))
    pin('ink',(-9,0,163),18,37,'Z',n=12)
    for j in range(3):
        a=j*120
        d=arcpoint(O,1,a,'Z')
        bezel(Vector((-9,0,163))+d*16,13,'glass',d,'light',teeth=4)
    joint('Storm mask',(20,0,89),idle=(1,2.3,0),tell=(-9,0,0),strike=(7,0,0),opened=(-12,0,0))
    loft('shell',[(19,0,66,14,12),(22,0,81,18,23),(21,0,94,23,28),
          (11,0,106,22,32),(1,0,116,18,21)],n=17,sq=.74,
          bands=['steel','ink','shell','ridge'])
    mask('ink',[(-22,95),(-16,83),(0,76),(16,83),(22,95)],43,6,'trim')
    for s in LR:
        rod('eye',(49,2*s,84),(47,19*s,91),2.4,1.1)
        blade('plume',[(44,0,94),(39,s*17,99),(26,s*30,104),(10,s*75,130)],
              [3,7,5,.66],[2,4,4,.42],edge='bright')
    mask('trim',[(0,69),(6,82),(0,100),(-6,82)],48,7,'bright')
    battery=joint('Collector',(-15,-42,62),idle=(2,0,-2.5),tell=(4,-11,17),strike=(-8,6,-21),
          opened=(7,-4,-24),guard=1|AFT,fold=(0,-45,-17,14,20,5))
    truss((-18,-27,53),(-24,-92,54),10)
    pin('shade',(-24,-91,54),42,33,end=47,n=22)
    bezel((1,-91,54),36,'shell',lit='light',n=21,teeth=7)
    joint('Commutator',(0,-91,54),parent=battery,spin=(0,0,21),tell=(0,0,-44),strike=(0,0,33))
    halo('trim',(8,-91,54),42,8,8,n=26,edge='bright')
    for j in range(6):
        p=arcpoint((6,-91,54),42,60*j)
        d=arcpoint(O,1,60*j)
        e=arcpoint(O,1,60*j+90)
        blade('shade',[p,p+d*8+e*9,p+d*15+e*22,p+d*17+e*46],
            [5,12,8,.51],[4,7,5,.76],edge='trim',stripe='light')
    knife=joint('Storm knife',(-9,41,53),idle=(2,3,4),tell=(-17,-4,-21),strike=(-38,-12,29),
          opened=(13,11,24),phase=(0,0,-8),guard=2|CROWN,fold=(4,47,29,-5,-14,2))
    blade('shell',[(-13,23,49),(-19,76,73),(-27,93,106),(-25,127,159),(-37,192,178)],
          [19,32,24,15,.75],[8,18,13,8,.94],edge='trim',stripe='light')
    blade('plume',[(-3,64,69),(-8,101,69),(-21,131,119),(-10,177,147)],
          [9,16,11,.57],[6,9,8,.78],edge='bright')
    bezel((4,78,75),17,'glass',lit='eye',teeth=5)
    for j in range(3):
        p=(-12,74+11*j,68+7*j)
        joint('Lightning vane '+str(j),p,parent=knife,idle=(1,0,2.8),tell=(-11,0,11+4*j),
           strike=(7,0,-14),opened=(6,0,13),delay=.11*j)
        quill('shade',p,(-29,112+j*9,66),(-33,132+j*16,42),(-61,104+j*24,-3+j*15),
            [7,19,8,.52],[4,7,6,.94],edge='trim')
    for s in LR:
        tag=lateral(s)
        joint('Charger cuff'+tag,(3,0,-46),socket=slot(s))
        collar((8,0,-22),(6,0,-59),19,'shade')
        for j in range(4):
            y=(j-1.5)*7
            rod('trim',(25,y,-32),(29,y,-56),2.2,n=7)
        bezel((7,s*21,-44),9,'glass',Y*s,'light',teeth=5)
        joint('Thigh guard'+tag,(17,s*23,7),idle=(1,s*1.4,s*2),tell=(9,0,-s*8),opened=(-7,0,s*13))
        blade('banner',[(26,s*15,13),(33,s*27,0),(28,s*31,-24),(19,s*47,-61)],
              [10,18,16,4],[3,7,5,2],edge='trim',stripe='plume')
        joint('Insulator'+tag,(11,0,-38),socket=slot(s,8))
        collar((2,0,-31),(2,0,-65),16,'shell')
        for i in range(3):
            halo('bright' if i==0 else 'ridge',(2,0,-42-6*i),17,4,3,'Z',n=14)
        bezel((20,0,-43),8,'ink',lit='light',n=13)

def wellbreaker():
    # The double wheel's paddles incline in opposite directions. Steel
    # yokes drive the two hooked bars on a different beat from the shaft.
    joint('Turbine saddle',(-27,0,69))
    loft('shell',[(-60,0,69,23,32),(-51,0,57,41,48),(-33,0,57,56,62),(-13,0,48,42,44)],
         'X',n=19,sq=.77,bands=['trim','shade','shell'])
    bezel((-64,0,61),28,'ink',-X,'light',teeth=9)
    joint('Diving hood',(13,0,86),idle=(2,0,0),tell=(-7,0,0),strike=(9,0,0),opened=(-13,0,0))
    loft('shell',[(9,0,69,21,24),(12,0,81,31,36),(11,0,104,33,43),
         (6,0,118,28,38),(0,0,128,16,26),(-4,0,133,9,17)],n=22,
         bands=['trim','shade','shell','ridge','steel'])
    for s in LR:
        bezel((39,s*19,95),13,'shade',lit='eye',n=15,teeth=5)
        mask('shell',[(0,93),(s*31,121),(s*39,115),(s*22,101)],51,11,'trim')
        blade('ridge',[(53,0,94),(51,s*17,104),(39,s*31,111),(12,s*58,133)],
             [4,8,6,.53],[4,6,4,.66],edge='bright')
        fang((43,s*25,91),(53,s*31,86),(49,s*27,74),(45,s*23,69),3.7,'bright')
        curve('trim',(27,s*19,77),(51,s*28,58),(42,s*41,28),(7,s*29,11),3.)
    collar((36,0,79),(56,0,79),11,'steel')
    pin('ink',(57,0,79),9,3,n=14)
    for j in range(-2,3):rod('light',(60,-6,79+j*2),(60,6,79+j*2),.61,n=6)
    joint('Reservoir',(0,0,102),idle=(1.4,0,.62),tell=(-7,0,0),opened=(12,0,0),
           guard=CROWN|AFT,fold=(18,0,0,11,0,-26))
    for j in range(-2,3):
        y=18*j
        z=167-10*abs(j)
        collar((-14,y,94),(-28,y,z),9,'steel')
        horn('trim',[(-28,y,z-9),(-26,y,z),(-31,y,z+7)],[7,9,13],n=12)
        pin('light',(-28,y,z+4),5,3,'Z',n=10)
    for s in LR:
        tag=lateral(s)
        axle=joint('Axle'+tag,(-24,s*51,71),idle=(1.7,0,2*s),tell=(4,-s*4,-s*8),
             strike=(-8,0,s*14),opened=(7,s*9,s*16),phase=(0,0,-s*3),
             guard=flank(s)|CROWN|AFT,fold=(0,42*s,s*26,21,-s*24,-7))
        y=s*105
        truss((-32,s*39,75),(-34,y,75),13)
        collar((-61,y,75),(-2,y,75),17,'shade')
        bezel((3,y,75),24,'ink',lit='eye',teeth=6)
        for k in range(2):
            d=1-2*k;x=-14-32*k;r=48+12*k
            wheel=joint('Wheel '+str(k)+tag,(x,y,75),parent=axle,spin=(0,0,-s*d*(29+6*k)),
               tell=(0,0,s*d*25),strike=(0,0,-s*d*23),opened=(0,0,0,-8*k,0,0))
            halo('trim',(x,y,75),r,8,10,n=35,edge='bright')
            halo('shade',(x+2,y,75),r-10,7,9,n=30)
            for j in range(10):
                a=36*j
                p=arcpoint((x,y,75),r,a)
                q=arcpoint((x,y,75),14,a+18)
                f=arcpoint(O,1,a)
                g=arcpoint(O,1,a+90)
                blade('steel',[q,lerp(q,p,.7),p],[2,4,5],[2,3,3],edge='trim')
                blade('ridge' if k else 'shell',[p-g*7+X*8,p+f*9,p+f*12+g*11-X*9],
                      [7,11,9],[2,3,2],normal=f,edge='steel')
                stud(p+X*6,2.6,glow=j%2==0)
        bar=joint('Pry bar'+tag,(0,s*23,-38),socket=slot(s),
             idle=(1.4,0,s*2),tell=(16,-s*8,0),strike=(-28,0,s*7),opened=(-12,s*11,0),
             guard=flank(s),fold=(0,0,-s*7,-16,-s*11,4))
        collar((-28,s*24,-51),(41,s*24,-51),23,'shade')
        for j in range(4):
            y=s*(16+6*j)
            rod('ridge',(-31,y,-32),(35,y,-32),2.5,n=8)
        bezel((-33,s*24,-51),18,'glass',-X,'light',n=17)
        q=[(-12,s*31,-38),(11,s*54,-31),(44,s*63,-14),
           (76,s*63,-5),(102,s*61,-13),(111,s*57,-31)]
        blade('steel',q,[9,14,12,11,8,5],[7,10,8,7,6,4],normal='Y',edge='trim',stripe='light')
        joint('Pry head'+tag,q[-1],parent=bar,tell=(16,0,-s*11),strike=(-26,0,s*9))
        for j in (-1,1):
            fang(q[-1],(119,s*54+j*9,-43),(101,s*49+j*13,-57),(89,s*43+j*9,-48),6,'bright')
        joint('Tide boot'+tag,(4,0,-53),socket=slot(s,8))
        loft('shade',[(0,0,-73,22,19),(1,0,-59,24,18),(0,0,-34,17,14)],n=13,sq=.7,bands=['trim','shell'])
        for j in range(3):rod('trim',(25,-12,-62+j*6),(25,12,-62+j*6),1.83,n=6)

def fire_scribe():
    # The two hinges of the book follow the charge independently. Turning
    # pages move under a pair of oversized bronze writing instruments.
    joint('Furnace face',(24,0,45),idle=(0,0,1.3),tell=(0,0,8),opened=(0,0,-9))
    halo('shade',(31,0,45),28,13,21,n=31,edge='trim')
    halo('light',(43,0,45),24,2.5,3,n=31)
    for a in range(0,360,30):
        p=arcpoint((30,0,45),30,a)
        d=arcpoint(O,1,a)
        blade('shell',[p,p+d*11+X*5,p+d*26-X*12],[5,9,.57],[3,5,.71],edge='trim')
    crown=joint('Hood',(-17,0,112),idle=(1,0,0),tell=(-7,0,0),
           strike=(6,0,0),opened=(11,0,0),guard=CROWN|AFT,fold=(21,0,0,0,0,-26))
    halo('shade',(1,0,48),91,26,34,lo=-68,hi=68,n=32,edge='trim')
    halo('trim',(20,0,48),92,2.3,3.1,lo=-66,hi=66,n=31)
    for h in range(-8,9):stud(arcpoint((22,0,48),94,h*7),2.36,glow=h%2==0)
    for j in range(-4,5):
        x=22-2*abs(j);y=j*16;z=169-3*abs(j)**2
        quill('ridge' if j%2 else 'shell',(9,y,93-abs(j)*4),(22,y+7,112),(x,y,131),
            (-19,y+9,z),[6,13,8,.67],[3,7,4,.77],edge='trim',stripe='light')
        stud((28,y+3,109),2.77,glow=j%2==0)
    joint('Book binding',(31,0,-5),idle=(1.1,0,.7),tell=(-4,0,0),strike=(8,0,0))
    collar((46,0,-68),(53,0,5),7.4,'shade')
    for j in range(4):pin('bright',(47+j*1.4,0,-55+j*15),8.3,4,'Z',n=10)
    for s in LR:
        tag=lateral(s)
        book=joint('Book cover'+tag,(46,0,-36),idle=(1.2,2*s,s*1),
             tell=(6,-s*17,s*7),strike=(-14,s*21,-s*7),opened=(-9,s*26,11*s))
        p=[(44,0,-67),(28,69*s,-55),(32,66*s,12),(48,0,0)]
        plate('banner',p,12,edge='trim',crest=.05)
        q=[v(t)+X*8 for t in p]
        plate('tusk',q,7,edge='bright',crest=.04)
        for j in range(8):
            z=-5-j*7
            rod('shell',(59,s*9,z),(51,s*(44+(7*j)%16),z+6),.93,n=6)
        for j in range(3):
            page=joint('Flame slip '+str(j)+tag,(52,s*12,-22),parent=book,
                idle=(2,-s*3,1),tell=(4,-s*14*(j+1),0),strike=(-4,s*16,0),opened=(0,-s*(26+8*j),0),
                delay=.12*j)
            y=s*(13+j*17)
            quill('plume' if j%2 else 'ridge',(56,y,-38),(71,y+9*s,-12),(41,y-s*9,-4),
                  (67,y+13*s,23-5*j),[3,11,6,.61],[2,5,3,.73],edge='bright',stripe='light')
        pen=joint('Feather pivot'+tag,(4,s*79,35),idle=(1.8,0,4*s),tell=(-9,0,s*16),
            strike=(7,0,-s*24),opened=(13,s*12,s*31),phase=(0,0,-s*5),
            guard=flank(s)|CROWN,fold=(12,s*48,s*21,-15,-s*22,-19))
        p=(7,s*74,34)
        truss((-9,s*44,35),p,8)
        bezel((21,s*74,34),18,'shade',lit='eye',teeth=7)
        quill('trim',(17,s*66,-38),(4,s*84,13),(18,s*87,94),(-17,s*154,176),
              [4,7,4,.61],[3,5,3,.5],edge='bright')
        fang((21,s*66,-17),(27,s*66,-32),(41,s*46,-61),(50,s*32,-76),4.3,'bright')
        for j in range(3):
            y=s*(81+j*12);z=41+31*j
            link=joint('Quill '+str(j)+tag,(8,y,z),parent=pen,idle=(0,0,s*2),
                tell=(-4,0,-s*8),strike=(0,0,s*7),opened=(0,0,s*(7+3*j)),delay=.11*j)
            for i in range(4):
                u=s*(87+12*j+3*i);h=z+i*9
                quill('ridge' if i%2 else 'shade',(7,u,h),(8,u+s*21,h+4),
                    (-7,u+s*39,h+11),(-28,u+s*(56-4*j),h+28),
                    [4,8,6,.41],[2.5,4,2,.62],edge='trim',stripe='light' if i==0 else None,n=7)
                blade('shell',[(3,u,h),(9,u-s*19,h+19),(-7,u-s*38,h+37)],
                    [3,7,.5],[2.7,5,.67],edge='bright')
        joint('Ink seal'+tag,(-24,s*29,43),idle=(1.7,s*2,2*s),tell=(0,-s*12,s*6),opened=(0,0,s*7))
        collar((-39,s*39,-22),(-43,s*44,82),15,'shade')
        bezel((-56,s*49,36),13,'ridge',-X,'light',teeth=6)
        for j in range(3):
            y=s*(26+16*j)
            quill('banner',(-44,y,0),(-56,y+s*4,-49),(-63,y+s*51,-61),(-69,y+s*14,-102),
              [7,11,7,.67],[3,6,3,.5],edge='trim')

def pearl_hydra():
    # Three lobster-shaped frozen mantles, a bank of layered gills and
    # pearl clasps. The long tails flutter behind the swivelling skulls.
    joint('Pearl harness',(9,0,0),socket=11)
    halo('shell',(5,0,0),24,9,11,n=25,edge='trim')
    for i in range(8):
        p=arcpoint((11,0,0),24,i*45)
        pearl('tusk',p,3.4,n=8,k=4)
        pin('eye',p+X*3,1.4,1,n=8)
    for i,s in enumerate((-1,0,1)):
        tag=' Center' if s==0 else lateral(s)
        head=joint('Ice shell'+tag,(-12,0,10),socket=22+i*6,
           idle=(1.2,0,s*1.8),tell=(-6,-s*8,-s*4),strike=(5,s*13,s*7),
           opened=(10,s*8,s*11),delay=.09*i,
           guard=CROWN|AFT,fold=(17,0,s*7,13,0,-12))
        loft('ridge',[(-71,0,33,4,5),(-47,0,25,19,22),(-21,0,20,34,26),
             (4,0,24,31,19),(21,0,21,25,11),(25,0,21,19,5)],'X',n=18,
             bands=['plume','ridge','shell','shade','trim'])
        for j in (-1,0,1):
            quill('tusk',(16,11*j,26),(-8,18*j,38),(-42,13*j,55),
                 (-73,24*j+17*s,91-19*abs(j)-13*abs(s)),
                 [4.6,10,7,.56],[4,6,4,.6],normal='Z',edge='trim',stripe='glass')
        pearl('glass',(12,0,34),9,10,11,n=12)
        halo('bright',(17,0,35),11,2,4,n=16)
        for j in LR:
            rod('light',(29,j*4,17),(24,j*21,21),1.8,1.1,n=7)
        # A half-collar and a scalloped bib move with the native mandible.
        joint('Gill bib'+tag,(16,0,-3),socket=23+i*6,idle=(2.3,0,0),tell=(-13,0,0),
           strike=(16,0,0),opened=(-19,0,0))
        halo('shade',(17,0,5),23,9,18,lo=117,hi=243,n=18,edge='trim')
        for j in range(-2,3):
            y=j*8
            blade('plume' if j%2 else 'ridge',[(22,y,-7),(32,y,-16),(30,y,-23),(16,y,-35+4*abs(j))],
                [5,7,5,.46],[3,4,2,.61],edge='bright')
        if s:
            wing=joint('Gill shield'+tag,(-23,s*26,16),parent=head,idle=(1,0,s*2),
                 tell=(5,-s*12,-s*8),strike=(-11,s*14,s*23),opened=(12,s*16,s*31),
                 guard=flank(s)|AFT,fold=(7,s*58,s*28,16,-s*21,7))
            truss((-18,s*18,9),(-28,s*47,21),7)
            bezel((-9,s*35,17),11,'shade',lit='light',teeth=5)
            for j in range(5):
                z=31-j*14
                # Long overlapping scallops are evenly spaced at rest,
                # spreading sequentially from the dorsal to the ventral rib.
                feather=joint('Lamella '+str(j)+tag,(-19,s*27,z),parent=wing,idle=(1,0,s*1.7),
                    tell=(0,0,s*(j+1)*3),strike=(-6,0,-s*(j+1)*2),opened=(7,0,s*6),
                    delay=.056*j)
                q=cubic((-17,s*27,z),(-26,s*58,z+31),(-59,s*83,z+27),
                      (-78,s*(99-j*4),z+32-j*12),11)
                blade('shell' if j%2 else 'ridge',q,[9,21,15,.65],[6,11,8,.74],edge='trim')
                blade('plume',[q[2]+X*7,q[5]+X*13,q[9]+X*6],[3,7,.61],[1.5,4,.65],edge='bright')
                pearl('tusk',q[4]+X*13,5.5,n=9,k=5)
            joint('Long ribbon'+tag,(-57,0,26),parent=head,idle=(3,s*3,s*4),tell=(13,s*7,0),
                 strike=(-11,0,0),opened=(-16,0,s*4),guard=AFT,fold=(12,0,0,21,0,10))
            quill('banner',(-55,s*15,31),(-118,s*44,77),(-151,s*13,35),(-161,s*41,-31),
                 [7,17,11,.5],[3,6,4,.6],normal='Y',edge='trim')
    joint('Belly scale',(24,0,-13),idle=(1,0,0),tell=(8,0,0),opened=(-9,0,0))
    for j in range(-2,3):
        y=14*j
        blade('shade' if j%2 else 'shell',[(38,y,0),(49,y,-13),(41,y,-29),(24,y,-49+6*abs(j))],
              [6,13,9,.52],[4,6,4,.71],edge='bright')
        stud((54,y,-14),3,glow=True)
    for s in LR:
        tag=lateral(s)
        joint('Pearl claw'+tag,(12,0,0),socket=41 if s<0 else 43,
              tell=(11,0,s*7),strike=(-18,0,-6*s),opened=(-7,0,s*12))
        pearl('shell',(11,0,4),18,21,15,n=14)
        for j in LR:
            fang((14,j*13,10),(20,j*34,12),(47,j*26,3),(62,j*6,-8),8,'tusk')
        bezel((16,s*21,4),9,'glass',Y*s,'eye',n=12,teeth=4)

def grave_landlord():
    # White funerary features set into a dark, steep-sided headdress.
    # Every shutter swings from a joint above the visible hanging chain.
    joint('Heavy mantle',(-28,0,34))
    loft('ink',[(-25,0,12,21,37),(-19,0,45,42,66),(-28,0,72,39,84),
        (-31,0,92,24,52)],n=19,sq=.74,bands=['shade','shell','ink'])
    halo('shade',(31,0,45),24,9,19,n=27,edge='trim')
    for j in range(10):stud(arcpoint((42,0,45),24,j*36),2.4,glow=j%2==0)
    headdress=joint('Sepulchral crest',(-9,0,107),idle=(1,0,.7),tell=(-6,0,0),strike=(8,0,0),
        opened=(12,0,0),guard=CROWN|AFT,fold=(28,0,0,12,0,-37))
    loft('shade',[(1,0,89,29,34),(-4,0,106,31,41),(-8,0,131,34,43),
          (-14,0,155,26,31),(-17,0,171,10,11)],n=15,sq=.77,
          bands=['ink','shell','shade','trim'])
    for j in range(-3,4):
        y=12*j
        blade('ink' if j%2 else 'shade',[(18,y,102),(25,y,127),(12,1.3*y,159-5*abs(j)),
              (-22,y*1.9,213-13*abs(j))],[5,10,9,.58],[4,7,6,.69],edge='trim',stripe='ridge')
        stud((31,y,127),2.6,glow=j%2==0)
    joint('Bone face',(21,0,87),idle=(1.3,3,0),tell=(-9,0,0),strike=(8,0,0),opened=(-16,0,0))
    loft('tusk',[(27,0,68,12,12),(29,0,76,14,17),(28,0,88,15,26),
        (22,0,102,16,31),(11,0,108,12,28)],n=16,sq=.79,
        bands=['steel','tusk','tusk','ink'])
    for s in LR:
        mask('ink',[(s*2,89),(s*6,84),(s*18,82),(s*26,95),(s*13,97)],42,6,'shade')
        rod('eye',(46,s*8,88),(46,s*20,93),1.96,.94)
        blade('shade',[(40,0,92),(37,s*17,103),(21,s*34,112),(6,s*53,156)],
            [4,9,7,.55],[3,5,5,.62],edge='trim')
    for j in range(-2,3):
        rod('ink',(43,4*j,69),(43,4*j,79),1.16,n=6)
    mask('ink',[(0,89),(5,80),(-5,80)],43,4,'ink')
    for s in LR:
        tag=lateral(s)
        canopy=joint('Canopy'+tag,(-18,48*s,75),idle=(1.7,0,s*2),
            tell=(5,-8*s,-13*s),strike=(-7,s*11,s*14),opened=(13,s*16,s*22),
            guard=flank(s)|CROWN,fold=(9,s*45,s*9,12,-s*15,16))
        q=cubic((-14,s*28,87),(-28,s*58,133),(-19,s*99,85),(-13,s*143,119))
        blade('shade',q,[13,25,17,1],[9,14,12,1.2],edge='trim',stripe='light')
        for i in range(4):
            y=s*(55+i*23)
            p=q[i*2+3]
            shutter=joint('Obsidian shutter '+str(i)+tag,p,parent=canopy,idle=(2.3+i*.6,s*2,s*(2+i)),
               tell=(5,0,-s*(5+i*4)),strike=(-9,0,s*(11+3*i)),opened=(-5,s*7,-s*(8+i*6)),
               delay=.073*i,rate=2.14+.17*i)
            h=39-i*3
            b=p-Z*h
            for k in range(4):
                x=lerp(p,b,k/3)
                halo('trim',x,5,2.1,3,'X' if k%2 else 'Y',n=12)
            joint('Hanging blade '+str(i)+tag,b,parent=shutter,idle=(3,-s*2,s*3),tell=(4,0,-s*8),
                strike=(-7,0,13*s),opened=(0,s*11,-s*7),rate=2.71+i*.19)
            end=-41+12*i
            blade('ink' if i%2 else 'shade',[b,b-Z*21+X*6,(-19,y,-12),(-38,y+s*6,end)],
                 [7,16,12,.67],[5,9,7,1],edge='trim',stripe='ridge' if i%2==0 else None)
            bezel(b+X*13-Z*17,7,'shade',lit='eye',n=12)
            rod('trim',b,(9,y,48),2.3,n=7)
            blade('banner',[(9,y,48),(21,y,19),(18,y+s*9,-17),(8,y+s*17,end+9)],
                 [8,14,11,.62],[5,9,6,.78],edge='steel')
        joint('Censer bracer'+tag,(4,0,-23),socket=slot(s))
        collar((5,s*4,-12),(4,s*9,-47),16,'shade')
        for j in (-1,0,1):
            y=9*j+s*9
            fang((19,y,-33),(32,y,-36),(37,y,-61),(28,y,-79),6,'tusk')
        bezel((4,s*22,-21),9,'ink',Y*s,'light',n=12)
        joint('Leg plates'+tag,(8,0,-45),socket=slot(s,8))
        for j in range(3):
            z=-14-14*j
            blade('shade' if j%2 else 'shell',[(14,0,z),(26,0,z-13),(19,0,z-29)],
                 [9,17,7],[4,6,3],edge='trim')
            stud((32,0,z-13),2.77,glow=j==0)

def goldwing():
    # A raptor with a divided, tracking beak. The two original mirrored
    # wing roots carry several banks of independently sprung feathers.
    joint('Sun breast',(22,0,45))
    halo('shade',(26,0,45),26,11,17,n=28,edge='bright')
    for a in range(0,360,45):
        v=arcpoint((36,0,45),26,a)
        d=arcpoint(O,1,a)
        blade('trim',[v,v+d*11,v+d*19],[4,7,.57],[3,5,.53],edge='bright')
        stud(v+X*5,2.9,glow=a%90==0)
    helm=joint('Falcon helm',(16,0,92),idle=(1.6,4,0),tell=(-9,0,0),strike=(11,0,0),
               opened=(-12,0,0),rate=1.97)
    loft('shell',[(16,0,72,16,21),(14,0,85,23,34),(13,0,99,25,39),
         (6,0,111,21,36),(-12,0,125,15,14)],n=19,sq=.78,
         bands=['ink','shade','shell','trim'])
    for s in LR:
        mask('ink',[(s*4,89),(s*8,79),(s*26,81),(s*31,103),(s*11,99)],36,8,'trim')
        rod('eye',(42,s*8,87),(41,26*s,95),2.7,1.08,n=9)
        quill('plume',(42,s*3,91),(39,s*14,106),(27,s*39,99),(-16,s*59,126),
             [4,9,5,.6],[3,6,4,.62],edge='bright')
        blade('trim',[(31,s*33,96),(26,s*49,112),(11,s*53,127),(-26,s*62,157)],
             [6,12,8,.65],[4,7,5,.64],edge='bright')
    joint('Beak',(29,0,86),parent=helm,idle=(1,0,0),tell=(9,0,0),strike=(-12,0,0),opened=(14,0,0))
    loft('plume',[(24,0,91,15,12),(38,0,89,17,14),(53,0,84,12,12),
          (62,0,77,8,9),(63,0,69,3,4)],'X',n=11,sq=.78,bands=['trim','plume','trim','bright'])
    joint('Solar disc',(-18,0,92),spin=(0,0,4),guard=CROWN|AFT,fold=(14,0,0,-8,0,-31))
    halo('trim',(-21,0,95),63,9,9,n=37,edge='bright')
    halo('light',(-16,0,95),58,3,3,n=37)
    for j in range(14):
        a=360*j/14
        p=arcpoint((-24,0,95),62,a)
        d=arcpoint(O,1,a)
        blade('shell',[p,p+d*12,p+d*28],[4,8,.6],[2,5,.63],edge='trim')
    for s in LR:
        tag=lateral(s)
        bank=joint('Wing root'+tag,(0,33,15),socket=slot(s),idle=(1.2,0,1.2),
             tell=(6,0,-11),strike=(-9,0,9),opened=(5,0,14),phase=(0,0,-4),
             guard=flank(s)|CROWN|AFT,fold=(0,39,21,0,-23,-8))
        q=cubic((5,14,9),(16,48,72),(6,103,48),(-11,131,83),12)
        blade('shade',q,[10,27,16,3.46],[6,12,8,2],edge='trim',stripe='plume')
        bezel((21,60,34),17,'glass',lit='light',n=19,teeth=8)
        for j in range(5):
            y=38+16*j;z=31+6*j
            feather=joint('Primary '+str(j)+tag,(6,y,z),parent=bank,idle=(2,0,1.8),
              tell=(5,0,-7-3*j),strike=(-12,0,17+j*2),opened=(4,0,12+4*j),
              delay=.067*j,rate=2.1+.17*j)
            q=cubic((7,y,z),(-3,y+31,z-5),(-41,y+69,z+13+j*5),(-73,y+92,z+58+j*11),11)
            blade('plume' if j%2 else 'shell',q,[8,19,12,.52],[5,9,6,.68],edge='trim',stripe='bright')
            blade('banner',[q[2]+X*7,q[5]+X*9,q[9]+X*4],[3,5,.44],[1.8,2.6,.48],edge='trim')
            for k in range(2):
                quill('ridge' if k==0 else 'shade',(17,y,z-12-k*13),(25,y+16,z-44),
                    (11,y+17,z-79-k*11),(-17,y+47,z-105-k*18+j*7),
                    [6,15,10,.53],[4,8,5,.77],edge='trim',n=8)
        joint('Talon'+tag,(0,0,-41),socket=slot(s,8),idle=(2,0,2*s),tell=(14,0,-s*6),
             strike=(-9,0,s*11),opened=(0,0,s*14))
        collar((0,0,-22),(4,0,-51),12,'shade')
        for j in range(-1,2):
            y=11*j
            fang((7,7*j,-33),(31,y,-45),(37,y,-66),(33,y,-86),6,'bright')
        joint('Tail fin'+tag,(-17,s*14,13),idle=(3,0,2*s),tell=(9,0,s*7),opened=(2,0,s*19))
        for j in range(3):
            y=s*(15+j*15)
            blade('banner' if j%2 else 'shade',[(-16,y,22),(-21,y,-13),(-43,y+s*6,-59),(-58,y+s*21,-94+14*j)],
              [7,14,9,.51],[4,6,5,.66],edge='trim')

def fuse_castle():
    # Squat moving fortress. A lightning cage oscillates between two
    # capacitors, with ribbed cannon ports below the sweeping battlements.
    joint('Gatehouse',(12,0,79),idle=(1.6,0,0),tell=(-7,0,0),strike=(9,0,0),opened=(14,0,0))
    loft('shell',[(14,0,62,16,24),(16,0,72,26,44),(11,0,89,29,49),
         (7,0,97,34,53),(1,0,107,34,49)],n=14,sq=.54,
         bands=['trim','shade','steel','shell'])
    mask('ink',[(-28,81),(-21,89),(21,89),(28,81),(14,72),(-14,72)],41,7,'trim')
    for s in LR:
        rod('eye',(47,0,78),(47,s*22,85),2.77,1.4)
        blade('plume',[(41,0,87),(39,s*18,95),(33,s*39,93),(28,s*48,104)],
            [3,6,5,.53],[2,4,3,.61],edge='trim')
    for j in range(-3,4):
        y=13*j
        loft('shade',[(17,y,101,14,5),(12,y,107,16,6),(4,y,119,14,5)],
             n=8,sq=.46,bands=['trim','shell'])
        stud((28,y,108),1.95,glow=j%2==0)
    joint('Lock plate',(25,0,45))
    halo('steel',(28,0,45),22,7,11,n=21,edge='trim')
    mast=joint('Lightning mast',(-25,0,105),idle=(1.4,0,1.7),tell=(9,0,0),strike=(-13,0,0),
          opened=(19,0,0),surge=(-6,0,0),guard=CROWN|AFT,fold=(37,0,0,19,0,-36))
    collar((-23,0,94),(-31,0,164),11,'shade')
    for j in range(4):
        z=121+j*9
        halo('light' if j==2 else 'trim',(-26-j,0,z),12,6,5,'Z',n=17)
    joint('Spark gap',(-30,0,166),parent=mast,spin=(0,73,0),tell=(0,0,0,0,0,9),
          strike=(0,0,0,0,0,-4),opened=(0,0,0,0,0,-11))
    pearl('glass',(-31,0,168),14,n=16)
    halo('trim',(-31,0,168),23,4,7,n=24)
    for s in LR:
        tag=lateral(s)
        fang((-32,s*15,149),(-33,s*31,170),(-29,s*28,181),(-31,s*12,191),4,'bright')
    for s in LR:
        tag=lateral(s)
        keep=joint('Bastion'+tag,(-18,s*41,71),idle=(1.6,0,1.7*s),tell=(3,-s*12,-s*12),
             strike=(-5,s*9,s*7),opened=(5,s*16,s*18),phase=(0,0,-s*6),
             guard=flank(s)|CROWN,fold=(13,s*49,s*8,6,-s*27,-8))
        y=87*s
        truss((-18,s*28,51),(-18,y,55),16)
        loft('shell',[(-4,y,21,17,19),(-9,y,38,24,27),(-15,y,77,25,26),
           (-14,y,91,32,31),(-19,y,104,31,34)],n=13,sq=.68,
           bands=['steel','shell','trim','shade'])
        for a in range(0,360,45):
            p=arcpoint((-17,y,98),26,a,'Z')
            pin('ridge',p+Z*12,7.8,23,'Z',end=8.5,n=7)
            pin('trim',p+Z*20,9,5,'Z',n=8)
        crown=joint('Capacitor'+tag,(-16,y,97),parent=keep,tell=(0,0,0,0,0,14),strike=(0,0,0,0,0,-8))
        pin('steel',(-16,y,114),11,42,'Z',end=8,n=12)
        for z in (108,114,120,126):halo('trim',(-16,y,z),12,4,3,'Z',n=12)
        pearl('light',(-16,y,136),9,n=11)
        gun=joint('Turret'+tag,(9,y,62),parent=keep,idle=(3,4*s,0),tell=(11,-s*7,0),
              strike=(-9,0,0,-14,0,0),opened=(-21,s*14,0),delay=.11*int(s>0))
        collar((-17,y,62),(44,y,62),17,'shade')
        halo('trim',(42,y,62),18,6,12,n=19)
        bezel((45,y,62),14,'ink',lit='eye',n=14,teeth=6)
        for j in range(3):pin('light',(19+j*6,y,62),16,3,n=13)
        joint('Gate shield'+tag,(6,0,-47),socket=slot(s),idle=(0,0,s*1),
            tell=(0,0,s*8),strike=(0,0,-s*6))
        for d in LR:
            y=s*19+d*17
            blade('shell',[(37,y,9),(56,y,-9),(60,y,-60),(52,y,-91)],
                [4,9,8,.61],[3,5,6,1],edge='trim',stripe='ridge')
        for j in range(3):
            z=-21-j*21
            for d in LR:
                halo('shade',(56,s*19+9*d,z),10,4,13,n=13,edge='trim')
        joint('Iron boot'+tag,(9,0,-43),socket=slot(s,8))
        collar((2,0,-34),(2,0,-64),16,'shell')
        for j in range(3):
            blade('shade',[(19,11*(j-1),-29),(26,11*(j-1),-50),(29,11*(j-1),-71)],
                [3,7,4],[2,3,3],edge='trim')
        bezel((28,0,-47),8,'glass',lit='light',n=13)

def coke_beetle():
    # The enormous serrated horn splits at its base. Both halves ride
    # the two real breakaway panels and never bridge the exposed bay.
    joint('Abdomen',(-31,0,20),idle=(1,0,0),tell=(-4,0,0),opened=(8,0,0))
    loft('shade',[(-86,0,21,15,17),(-73,0,27,48,41),(-58,0,34,59,62),
         (-31,0,36,54,51)],'X',n=17,bands=['trim','shell','shade'])
    for j in range(3):
        halo('steel',(-77+j*9,0,33),37+j*9,5.4,4,n=25)
    bezel((-83,0,26),21,'ink',-X,'light',teeth=7)
    joint('Lower mandible',(49,0,-25),idle=(2,0,0),tell=(-17,0,0),strike=(11,0,0),opened=(-23,0,0))
    mask('ink',[(-22,-9),(22,-9),(24,-36),(0,-58),(-24,-36)],73,16,'trim')
    for i in range(-2,3):fang((81,9*i,-31),(91,9*i,-22),(90,8*i,-12),(83,7*i,-2),4.3,'plume')
    for s in LR:
        tag=lateral(s)
        face=joint('Crown shield'+tag,(94,7,28),socket=slot(s))
        loft('shade',[(62,6,43,24,25),(89,12,31,30,39),
             (109,6,23,27,34),(121,4,19,21,19)],'X',n=16,sq=.69,
             bands=['shade','shell','ridge'])
        mask('ink',[(-24,31),(-15,14),(6,9),(29,26),(24,39)],120,8,'ink')
        rod('eye',(126,-16,18),(126,19,30),3.6,2.1,n=9)
        blade('shell',[(126,-23,28),(123,-3,37),(118,17,44),(104,32,54)],
              [4,10,9,1],[3,5,5,1],edge='trim')
        joint('Staghorn'+tag,(92,-16,51),parent=face,idle=(1,0,1.4),tell=(-11,0,8),
             strike=(-34,0,-4),opened=(10,0,13),guard=CROWN,fold=(14,0,12,-16,6,-36))
        q=cubic((87,-13,45),(133,-22,64),(161,-11,104),(133,16,156),14)
        blade('shell',q,[9,14,12,.69],[7,13,9,.82],edge='trim',stripe='light')
        for j in range(4):
            p=q[4+2*j]
            blade('steel',[p,p+X*11-Z*6,p+X*22-Z*19],[6,8,.66],[5,7,1],normal='Y',edge='bright')
        hook=joint('Canine'+tag,(58,s*28,-8),idle=(1,0,2*s),
             tell=(-9,s*18,s*9),strike=(17,-s*14,-s*16),opened=(-24,s*21,s*23))
        fang((58,s*26,-7),(93,s*61,-11),(126,s*53,8),(124,s*26,34),12,'tusk',10)
        bezel((84,s*41,-4),12,'shade',lit='light',teeth=6)
        # Wings reveal the glowing spiracles below the armor as they extend.
        wing=joint('Elytron'+tag,(-16,s*45,53),idle=(2,0,s*2),tell=(9,-s*19,s*29),
            strike=(-9,s*8,-s*12),opened=(13,-s*16,s*37),surge=(0,0,s*9),
            guard=flank(s)|AFT|CROWN,fold=(14,s*11,-s*13,17,-s*11,-12))
        loft('shell',[(13,s*33,42,17,17),(-9,s*51,61,32,37),(-41,s*58,76,34,42),
             (-74,s*61,91,26,34),(-101,s*66,98,16,22),(-124,s*74,112,3,6)],
          'X',n=17,sq=.84,bands=['joint','shell','ridge','shell','trim'])
        for i in range(4):
            x=-5-i*22
            y=s*(74+i*2)
            z=67+i*7
            p=(x,y,z)
            bezel(p,11-1.1*i,'ink',Y*s,'light',n=13)
        for k in range(3):
            q=cubic((7,s*(26+13*k),64),(-13,s*(31+21*k),127),
              (-72,s*(38+18*k),134),(-122,s*74,114),12)
            tube('trim' if k==1 else 'shade',q,[2,4.6,1.32],n=8)
        membrane=joint('Flight wing'+tag,(-27,s*47,54),idle=(1,0,s*4),tell=(6,-s*32,-s*21),
               strike=(-6,s*17,s*18),opened=(7,-s*17,-s*26),phase=(0,0,-s*8),
               guard=flank(s)|AFT,fold=(0,s*32,s*11,23,-s*16,4))
        a=cubic((-26,s*43,60),(-67,s*76,131),(-129,s*128,111),(-131,s*141,69),12)
        b=cubic((-21,s*49,47),(-57,s*68,41),(-94,s*114,16),(-128,s*133,51),12)
        sail('banner',a,b,3.8,tension=8.,edge='trim',rib='bright')
        for h in range(2,12,2):
            tube('ridge',[a[h],lerp(a[h],b[h],.5)+X*10,b[h]],2.26,n=8)
        joint('Cinder wheel'+tag,(0,36,0),socket=slot(s,8))
        halo('shell',(0,36,0),39,12,11,'Y',n=27,edge='trim')
        halo('light',(0,42,0),35,3,3,'Y',n=27)
        bezel((0,38,0),19,'shade',Y,'eye',n=16,teeth=6)
        for j in range(5):
            a=72*j
            q=[arcpoint((0,44,0),r,a+t,'Y') for r,t in ((12,0),(26,17),(44,59))]
            blade('steel',q,[4,8,2],[3,4,1.6],normal='Y',edge='trim')

def keelhaul():
    # Rotating ironclad prows. Two flag masts and the lower keel turn
    # with the chassis only, giving the two rotors a clear speed reference.
    joint('Brake drum',(0,0,0),socket=2)
    halo('trim',(13,0,0),26,6,12,n=24,edge='bright')
    for i in range(12):stud(arcpoint((19,0,0),26,i*30),2.3,glow=i%2==0)
    for j in range(3):
        prow=joint('Ironclad '+str(j),(40,71,8),socket=10+j,idle=(1.2,0,0),
               tell=(6,0,7),strike=(-12,0,-9),opened=(-8,0,14),delay=.14*j)
        q=cubic((34,21,-3),(46,53,-41),(49,91,-37),(33,121,13),12)
        blade('shell',q,[9,24,21,1.4],[5,12,10,1],edge='trim',stripe='bright')
        p=cubic((28,42,9),(37,63,48),(33,103,53),(33,121,13),12)
        blade('shade',p,[7,16,14,1.3],[4,11,8,1],edge='trim')
        halo('ridge',(55,80,9),24,9,12,n=24,edge='trim')
        halo('light',(61,80,9),20,2.3,3,n=24)
        for i in range(8):stud(arcpoint((62,80,9),25,i*45),2.5)
        keel=joint('Cutwater '+str(j),(47,119,-9),parent=prow,
             idle=(1.6,0,1.3),tell=(7,-6,7),strike=(-9,0,-6),opened=(-13,0,9),
             guard=FOLD,fold=(11,17,4,-8,-15,4))
        blade('steel',[(53,91,-16),(66,96,-6),(74,101,18),(64,101,34)],
             [7,13,7,.48],[5,8,6,1],edge='trim',stripe='plume')
        for i in range(3):
            y=56+i*9
            blade('ridge',[(27,y,34),(23,y+7,49),(-9,y+10,49)],
              [5,12,.55],[3,6,.6],edge='trim')
    joint('Rear screws',(0,0,0),socket=13)
    halo('shade',(-53,0,0),95,9,12,n=39,edge='trim')
    for j in range(9):
        a=40*j
        p=arcpoint((-51,0,0),93,a)
        d=arcpoint(O,1,a)
        e=arcpoint(O,1,a+90)
        blade('plume',[p,p+d*11+e*14,p+d*14+e*28,p+d*8+e*51],[6,11,8,.55],[4,7,6,.71],edge='trim')
    for s in LR:
        tag=lateral(s)
        post=joint('Mast'+tag,(-39,s*57,78),idle=(1.7,0,1.8*s),tell=(12,0,-s*14),
            strike=(-7,0,s*11),opened=(15,0,s*23),surge=(0,0,s*4),
            guard=flank(s)|CROWN|AFT,fold=(16,s*38,s*42,18,-s*14,-26))
        a=Vector((-41,s*53,72));b=Vector((-55,s*96,203))
        truss(a,b,6.4)
        pearl('eye',b,8,n=12)
        halo('trim',b,12,4,5,n=16)
        cross=lerp(a,b,.84)
        rod('steel',cross-Y*s*16,cross+Y*s*43,4.5,n=9)
        joint('Banner'+tag,cross,parent=post,idle=(6,2*s,s*4),tell=(9,0,s*12),
             strike=(-6,0,-s*18),opened=(11,0,-s*11),rate=3.4,delay=.12)
        for j in range(2):
            c=cross+Y*s*(j*22+1)
            top=cubic(c,c+Vector((-25,57*s,-11)),c+Vector((-16,44*s,-96)),
                    c+Vector((-41,(49+11*j)*s,-186+j*38)),13)
            bot=cubic(c+Y*s*20,c+Vector((-40,74*s,-7)),c+Vector((-28,76*s,-81)),
                    c+Vector((-54,(67+11*j)*s,-171+j*37)),13)
            sail('shell' if j else 'banner',top,bot,3,tension=4,edge='trim',rib='bright')
            for h in (3,5,7):
                rod('plume',top[h]+X*5,bot[h]+X*5,2.,n=7)
        joint('Bowsprit'+tag,(-32,s*21,-23),idle=(2,0,s*2.1),tell=(8,0,-s*7),
             strike=(-11,0,s*14),opened=(6,0,s*21),guard=AFT,fold=(0,0,-s*14,12,0,24))
        q=cubic((-31,s*24,-17),(-46,s*64,-48),(-36,s*51,-81),(-17,s*15,-94))
        blade('shade',q,[9,21,13,.67],[5,9,5,.91],edge='trim',stripe='light')
        for j in range(3):
            y=s*(19+j*18)
            quill('ridge',(-29,y,-42),(-29,y+s*31,-82),(-54,y+s*24,-83),(-79,y+s*7,-89),
                [7,12,8,.5],[3,5,4,.53],edge='trim')

def cold_arithmetic():
    # A broken mechanical theodolite. The lower ring, outer moon quarters
    # and two measuring arms each follow a different angular rate.
    joint('Observer',(0,0,0),socket=2)
    halo('ink',(19,0,0),34,11,23,n=30,edge='trim')
    halo('light',(32,0,0),32,2.5,2,n=25)
    for i in range(8):stud(arcpoint((31,0,0),36,45*i),2.27)
    for j in range(3):
        ring=joint('Lunar band '+str(j),(0,0,0),socket=12+j,spin=(0,0,(3-j)*8.),
             tell=(3*j,0,8+7*j),strike=(-6,0,-9),opened=(8,0,17))
        r=43+18*j
        for k in range(3):
            a=k*120+j*36
            halo('shade',(21,0,0),r,6,10,lo=a-5,hi=a+89,n=20,edge='trim')
            halo('plume',(27,0,0),r,2,2,lo=a+3,hi=a+72,n=12)
            for h in range(6):
                q=arcpoint((28,0,0),r,a+6+h*12)
                pin('light' if h%3==1 else 'bright',q,1.57,2.61,n=6)
            if j==2:
                p=arcpoint((18,0,0),r,a+75)
                d=arcpoint(O,1,a+75)
                e=arcpoint(O,1,a+165)
                blade('glass',[p,p+d*10+e*9,p+d*27+e*17,p+d*47+e*12],
                   [6,12,9,.51],[4,7,4,.6],edge='trim')
    joint('Telescope',(-27,0,95),idle=(2,0,0),tell=(-6,0,0),strike=(9,0,0),
           guard=CROWN|AFT,fold=(24,0,0,22,0,-27))
    collar((-29,0,63),(-31,0,158),20,'shell')
    for j in range(4):halo('trim',(-32,0,109+11*j),22,6,4,'Z',n=19)
    halo('steel',(-28,0,155),32,8,21,n=26,edge='trim')
    bezel((-11,0,155),26,'glass',lit='eye',teeth=8)
    for s in LR:
        tag=lateral(s)
        arc=joint('Moon quarter'+tag,(-29,s*57,76),idle=(1,0,2*s),
              tell=(9,-s*4,-s*12),strike=(-7,s*7,s*23),opened=(8,s*8,s*13),
              guard=flank(s)|CROWN,fold=(12,s*37,s*29,8,-s*16,-18))
        halo('shade',(-31,0,57),121,21,24,lo=13*s,hi=111*s,n=28,edge='trim')
        for j in range(7):
            a=(20+14*j)*s
            p=arcpoint((-18,0,57),121,a)
            d=arcpoint(O,1,a)
            e=arcpoint(O,1,a+90)
            piece=joint('Fraction '+str(j)+tag,p,parent=arc,idle=(.72,0,s*1.51),
                tell=(0,0,s*8,0,6*d.y,6*d.z),opened=(0,0,s*13,0,16*d.y,16*d.z),delay=.039*j)
            blade('plume' if j%2 else 'shell',[p-e*11,p+d*7,p+e*8+d*17,p+e*23+d*29],
                [4,13,11,.71],[5,9,7,.73],edge='trim')
            stud(p+X*8,2.9,glow=j%2==0)
        arm=joint('Survey joint'+tag,(-22,s*111,27),idle=(2,0,s*2),tell=(0,0,-s*11),
            strike=(-6,s*12,s*9),opened=(0,s*13,s*21),
            guard=flank(s),fold=(0,s*48,s*18,9,-s*18,0))
        y=s*139
        truss((-18,s*83,16),(-4,y,57),9)
        bezel((1,y,56),18,'ink',lit='light',teeth=6)
        joint('Sight arm'+tag,(0,y,57),parent=arm,idle=(4,0,6*s),tell=(-11,0,s*23),
              strike=(9,0,-s*16),opened=(7,0,-s*19))
        truss((-9,y,8),(-9,y,115),6)
        collar((-26,y,109),(24,y,109),11,'shade')
        bezel((26,y,109),13,'shade',lit='eye',n=14)
        pin('plume',(-9,y,14),14,18,'Z')
        joint('Icy lance'+tag,(44,0,0),socket=slot(s),spin=(0,0,s*17))
        halo('shell',(49,0,0),26,9,31,n=24,edge='trim')
        for i in range(4):
            p=arcpoint((43,0,0),23,90*i)
            d=arcpoint(O,1,90*i)
            blade('plume',[p,p+X*17+d*12,p+X*51+d*7,p+X*72],
                 [7,12,7,.67],[4,7,5,.72],normal=d,edge='trim',stripe='light')
        joint('Shin moon'+tag,(0,0,-21),socket=slot(s,8))
        collar((0,0,-5),(0,0,-35),16,'shade')
        bezel((15,0,-16),11,'shell',lit='eye',n=13,teeth=5)

def daybreak():
    # A clock ringing in the first sun. The radiant crest rotates behind
    # the real bells, an independent fanfare lifts on alternating arms.
    joint('East wall',(-63,0,32))
    loft('shade',[(-56,0,-65,46,87),(-78,0,-23,81,114),(-60,0,35,103,131),
         (-54,0,94,67,91)],n=18,sq=.82,bands=['steel','shell','shade'])
    bezel((-159,0,13),41,'glass',-X,'light',n=23,teeth=9)
    sky=joint('Solar halo',(-58,0,213),idle=(0,0,1.3),tell=(7,0,8),strike=(-11,0,-7),
         opened=(12,0,19),guard=CROWN|AFT,fold=(21,0,0,32,0,-75))
    truss((-38,0,67),(-91,0,202),23)
    halo('trim',(-85,0,197),106,19,17,lo=-139,hi=139,n=36,edge='bright')
    halo('light',(-75,0,197),95,8,6,lo=-141,hi=141,n=36)
    joint('Sunrise',(-81,0,197),parent=sky,spin=(0,0,4),tell=(0,0,13))
    for i in range(18):
        a=i*20
        p=arcpoint((-81,0,197),104,a)
        d=arcpoint(O,1,a)
        blade('plume' if i%2 else 'ridge',[p,p+d*16,p+d*(46+20*(i%2))],
             [8,18,1.2],[6,11,1],edge='bright',stripe='light' if i%2 else None)
    for j in range(3):
        tag=' '+str(j)
        joint('Bell crown'+tag,(0,0,-16),socket=10+j,idle=(1.6,0,1.6),
             tell=(-9,0,0),strike=(8,0,0),opened=(11,0,0),delay=.07*j)
        halo('shell',(0,0,-23),42,9,15,'Z',n=25,edge='trim')
        for k in range(6):
            a=60*k
            p=arcpoint((0,0,-23),42,a,'Z')
            d=arcpoint(O,1,a,'Z')
            blade('plume',[p,p+d*7+Z*17,p+d*3+Z*46],
                 [10,18,1],[5,8,1],normal=d,edge='bright')
            pin('light',p+8*d,5,6,d,n=9)
    for s in LR:
        tag=lateral(s)
        base=joint('Choir rack'+tag,(-54,97*s,46),idle=(1.6,0,s*2.9),
            tell=(6,-s*14,-s*17),strike=(-12,s*8,s*11),opened=(9,s*12,s*19),
            guard=flank(s)|CROWN|AFT,fold=(18,s*41,s*17,11,-s*53,-42))
        truss((-62,s*76,25),(-14,s*198,74),19)
        for j in range(3):
            y=s*(157+63*j)
            h=224-j*51
            q=cubic((-42,s*96,41),(-53,y,7),(-188,y,h),(-34,y,h),15)
            tube('steel',q,[13,17,15,12],n=12)
            for k in (4,9,13):
                pin('trim',q[k],19,12,q[k+1]-q[k-1],n=12)
            rear=joint('Fanfare '+str(j)+tag,q[-1],parent=base,idle=(2,2*s,0),tell=(13,-s*11,0),
                 strike=(-16,0,0,-14,0,0),opened=(17,s*11,0),delay=.09*j)
            a=(-36,y,h)
            horn('shell',[a,(-21,y,h),(7,y,h),(31,y,h),(51,y,h),(59,y,h)],
               [11,13,16,21,35,39],n=19,wall=.17,lip='bright')
            halo('light',(46,y,h),22,4.5,6,n=19)
            pin('glass',(26,y,h),13,9,n=15)
            for side in LR:
                rod('trim',(-27,y+side*14,h),(37,y+side*22,h),3.6,n=8)
        joint('Horn'+tag,(-53,s*129,65),idle=(1.4,0,s*2),tell=(6,0,s*7),
              strike=(-11,0,-s*13),opened=(-7,0,s*17),guard=flank(s)|CROWN,
              fold=(0,s*38,s*12,11,-s*41,-22))
        fang((-53,125*s,49),(-132,s*207,209),(-157,s*264,218),(-148,s*312,314),27,'tusk',13)
        joint('Day guard'+tag,(61,0,0),socket=slot(s),tell=(0,0,s*21),opened=(0,0,-s*18))
        collar((25,0,0),(105,0,0),30,'shade',n=17)
        bezel((42,s*27,0),14,'shell',Y*s,'eye',teeth=5)
        for j in range(6):
            p=arcpoint((77,0,0),27,j*60)
            d=arcpoint(O,1,j*60)
            blade('ridge',[p,p+X*19+d*11,p+X*63+d*29],[8,17,1.1],[6,9,1.2],normal=d,edge='trim')
        joint('Banner'+tag,(28,s*89,-34),idle=(1.1,0,s*2),tell=(18,0,s*7),opened=(4,0,s*11))
        q=cubic((83,s*61,-21),(106,s*73,-51),(103,s*67,-97),(84,s*89,-149))
        blade('banner',q,[18,32,18,1.7],[9,13,8,1.2],edge='trim',stripe='plume')
        bezel(q[4]+X*14,14,'ink',lit='light',n=13)

def nightshade():
    # Six dark bracts track the native live petals. The drooping tubular
    # flowers form an outer curtain, leaving the original bud faces visible.
    joint('Root mass',(-81,0,36))
    loft('shade',[(-104,0,-69,45,87),(-117,0,-8,78,126),(-103,0,95,97,155),
           (-49,0,161,61,117)],n=21,bands=['joint','shade','shell'])
    for j in range(6):
        tag=' '+str(j)
        p=joint('Black bract'+tag,(9,0,19),socket=10+j,idle=(1.8,0,2.1),
             tell=(6,0,0),strike=(-13,0,0),opened=(12,0,-8),delay=.03*j)
        blade('shade',[(0,0,12),(34,0,47),(71,0,33),(99,0,9)],
             [21,46,31,2.3],[11,18,8,1.1],normal='Z',edge='trim',stripe='ridge')
        for s in LR:
            curve('light',(12,s*8,31),(25,s*31,54),(53,s*29,57),(83,s*14,24),2.8,1.4,n=7)
        joint('Night claw'+tag,(14,0,20),parent=p,idle=(1.3,0,.7),tell=(14,0,0),
            strike=(-18,0,0),opened=(-21,0,0),guard=FOLD,fold=(-18,0,0,-13,0,-14))
        fang((11,0,34),(-26,0,81),(38,0,96),(84,0,104),18,'plume',12)
    for s in LR:
        tag=lateral(s)
        vine=joint('Black vine'+tag,(-30,s*94,76),idle=(3,s*2,s*2.3),
            tell=(-9,-s*7,-s*13),strike=(11,s*11,s*12),opened=(6,s*14,s*21),
            guard=flank(s)|CROWN|AFT,fold=(15,s*48,s*28,19,-s*44,-24))
        q=cubic((-39,s*93,134),(-103,s*171,343),(-82,s*297,193),(-21,s*302,81),18)
        tube('ink',q,[18,14,8],n=12)
        tube('ridge',[p+X*13 for p in q],[5.1,2.8],n=8)
        for j in range(4):
            a=q[6+4*j]
            p=a+Vector((31,j*5*s,-31+j*2))
            b=joint('Foxglove '+str(j)+tag,a,parent=vine,idle=(3,1.4*s,5*s),tell=(-16,0,-s*9),
                  strike=(14,0,18*s),opened=(-9,s*6,s*11),delay=.073*j,rate=1.79+j*.26)
            q1=cubic(a,a+X*22,p+Z*17,p,7)
            tube('shell',q1,[9,13,21],n=11)
            mouth=p+X*34-Z*47
            shape=cubic(p,p+X*12-Z*31,p+X*23-Z*43,mouth,8)
            horn('shade' if j%2 else 'shell',shape,[19,24,26,31],n=16,lip='plume',inside='ink')
            for h in range(6):
                d=arcpoint(O,1,60*h)
                tip=mouth+d*24
                blade('ridge' if h%2 else 'shade',[tip-X*18+Z*21,tip+X*3,tip+X*16-Z*7],
                      [9,13,.89],[5,7,1.2],normal=d,edge='trim')
            joint('Pollen '+str(j)+tag,mouth,parent=b,idle=(6,0,-s*6),tell=(13,0,s*11),
                  strike=(-25,0,-s*14),opened=(0,s*7,0),rate=2.87+j*.21)
            for h in (-1,1):
                tip=mouth+Vector((17,h*9,-24-j*2))
                rod('trim',mouth-X*13,tip,2.2,n=7)
                pearl('eye',tip,6,6,8,n=10,k=5)
        joint('Frond'+tag,(-19,s*86,83),idle=(2,0,s*2.1),tell=(4,0,-s*13),
            strike=(-11,0,s*17),opened=(7,0,s*18),guard=flank(s)|CROWN,
            fold=(26,s*36,s*17,16,-s*37,-36))
        for j in range(3):
            y=s*(27+j*39)
            z=328-11*j
            quill('ink' if j==0 else 'shade',(-19,y,161),(-53,y+s*53,242),
                 (-18,y+s*104,276),(-73,y+s*61,z),[16,48,31,1.7],[9,21,17,1.8],
                 edge='trim',stripe='light')
        joint('Tendril'+tag,(19,s*79,-71),idle=(2,0,s*2.1),tell=(7,0,-s*11),
              strike=(-9,0,s*11),opened=(3,0,s*16))
        for j in range(3):
            y=s*(39+31*j)
            q=cubic((81,y,-16),(153,y+s*137,-59),(116,y+s*53,-186),(72,y-s*39,-164),16)
            tube('shade',q,[15,11,7,3],n=9)
            for p in q[3::4]:pearl('glass',p+X*8,7,n=9,k=5)
        joint('Clasper'+tag,(66,0,0),socket=slot(s,16),tell=(0,0,s*16),strike=(0,0,-s*12))
        collar((11,0,0),(68,0,0),31,'shade',n=13)
        for d in LR:
            fang((36,21*d,9),(67,77*d,37),(126,47*d,8),(134,12*d,-24),14,'plume',11)
        bezel((61,0,31),17,'shade',Z,'light',n=17,teeth=6)
# NEXT
