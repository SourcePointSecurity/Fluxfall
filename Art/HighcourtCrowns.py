"""Bespoke articulated commissions. See HighcourtArt.tsv for the roster."""
from HighcourtAtelier import *

def abyss_duchess():
    # The mantle rises like a cathedral roof behind the closed heart
    # shutters. The four hunting arms are pivoted at two bends each.
    root=joint('Squid mantle',(-19,0,66),idle=(1.8,0,.6),tell=(6,0,0),strike=(-12,0,0),
          opened=(9,0,0),guard=CROWN|AFT,fold=(19,0,0,34,0,-76))
    loft('shell',[(-17,0,38,74,81),(-16,0,84,92,112),(-18,0,142,94,122),
          (-46,0,205,81,101),(-71,0,261,57,64),(-105,0,311,38,29),
          (-137,0,339,9,7)],n=27,sq=.86,bands=['joint','shade','shell','shell','ridge','plume'])
    for j in range(-4,5):
        y=j*24
        q=cubic((58-.29*abs(y),y,83),(89-.23*abs(y),y*1.31,145),
              (17-.19*abs(y),y*.83,257),(-96,y*.26,316-12*abs(j)),17)
        blade('ridge' if j%2 else 'shade',q,[12,21,17,6,1.4],[7,13,10,5,1.7],edge='trim')
        for k in (2,5,8,11,13):
            p=q[k]+X*(13-k*.34)
            pearl('light' if k in (5,11) else 'glass',p,5-k*.12,n=9,k=5)
    for j in range(3):
        halo('trim' if j!=1 else 'ridge',(-79-9*j,0,276+j*12),50-j*8,5,7,'Z',n=22)
    for s in LR:
        quill('shell',(-86,s*17,273),(-94,s*41,299),(-114,s*37,333),(-139,s*16,351),
           [11,18,9,.63],[7,13,6,1],edge='trim',stripe='light')
    bezel((-128,0,178),47,'shade',-X,'light',n=22,teeth=9)
    joint('Crowned beak',(48,0,98),idle=(2,1,0),tell=(-8,0,0),strike=(11,0,0),
          opened=(-11,0,0),surge=(-6,0,0))
    loft('shade',[(45,0,78,32,34),(38,0,97,58,69),(36,0,124,57,81),
         (22,0,148,47,58)],n=22,sq=.73,bands=['ink','shade','shell'])
    mask('ink',[(-59,135),(-49,105),(0,86),(49,105),(59,135)],94,12,'trim')
    for s in LR:
        blade('plume',[(99,0,121),(91,s*28,137),(75,s*61,146),(51,s*108,178)],
            [8,18,14,.91],[5,11,9,1],edge='bright')
        rod('eye',(104,s*12,108),(98,s*51,124),5.7,2.71,n=10)
        for k in range(3):stud((93-k*6,s*(57+7*k),116+5*k),4.4,glow=True)
    blade('trim',[(97,0,137),(117,0,117),(123,0,98),(110,0,80)],
        [11,22,12,1.1],[7,13,11,1],edge='bright')
    joint('Heart lip',(0,0,0),socket=11)
    halo('shade',(7,0,0),51,13,34,n=32,edge='trim')
    halo('light',(24,0,0),49,4,4,n=32)
    for s in LR:
        tag=lateral(s)
        # Put the iridescent ribs directly on the native Nacre fan so
        # the fan angle continues to identify its current attack.
        bank=joint('Rib fan'+tag,(0,s*33,49),socket=slot(s,31),idle=(1,0,s*2.1),
              tell=(4,-s*8,-s*11),strike=(-7,s*5,s*12),opened=(7,s*11,s*19),
              guard=flank(s)|CROWN,fold=(17,s*32,s*16,0,-s*23,-12))
        for k in range(6):
            y=s*(28+k*17)
            tip=(-52,s*(81+k*34),282-k*17)
            q=cubic((11,y,38-k*5),(41,y+s*54,87),(-31,s*(89+k*47),169-k*12),tip,13)
            blade('shade' if k%2 else 'shell',q,[15,37,26,1.3],[8,19,11,1.2],edge='trim',stripe='light')
            for j in range(4,12,2):
                p=q[j]+X*(21-j*.45)
                stud(p,4.4,glow=j%4==0)
        joint('Membrane'+tag,(-7,s*52,127),parent=bank,idle=(0,0,3*s),
             tell=(0,0,-s*14),strike=(0,0,s*6),opened=(8,0,s*17))
        for j in range(3):
            y=s*(103+37*j)
            quill('banner',(-31,y,107-25*j),(-77,y+101*s,106-34*j),
                (-83,y+102*s,176-j*29),(-111,y+118*s,208-j*32),
                [13,38,24,1.3],[9,18,11,1.4],edge='trim',stripe='ridge')
        joint('Shutter fang'+tag,(9,s*18,1),socket=slot(s,14),idle=(0,0,s*1.4),
             tell=(-7,0,s*7),strike=(8,0,-s*11),opened=(0,0,s*16))
        blade('shell',[(14,s*12,42),(23,s*24,21),(26,s*21,-13),(14,s*11,-49)],
              [8,16,11,1.1],[6,11,8,1],edge='trim',stripe='plume')
        fang((22,s*9,22),(42,s*19,15),(46,s*17,-28),(35,-s*8,-57),8,'tusk',10)
        joint('Eye cup'+tag,(0,0,0),socket=slot(s,12),spin=(0,0,s*13),tell=(0,0,s*21))
        halo('shade',(-1,0,0),40,17,46,n=26,edge='trim')
        halo('ridge',(24,0,0),42,9,9,n=24)
        for j in range(8):
            p=arcpoint((27,0,0),42,45*j)
            stud(p,4.3,glow=True)
            d=arcpoint(O,1,45*j)
            tube('trim',[p-X*46-d*3,p-X*29+d*9,p-X*11+d*6,p],[5,6,4,2.5],n=7)
        for j in range(2):
            name=tag+' '+str(j)
            arm=joint('Hunting arm'+name,(17,s*(50+j*17),-22-j*18),idle=(3,4*s,s*5),
                tell=(11,-s*11,-s*23),strike=(-14,-s*21,s*11),opened=(-7,s*19,s*15),
                guard=flank(s)|AFT,fold=(13,s*57,s*7,25,-s*27,16),
                delay=.11*j,rate=1.9+j*.37)
            tip=(31-j*66,s*(208-31*j),-73-21*j)
            q=cubic((34,s*(49+16*j),-25),(-46*j,s*111,-134+j*24),
                (3-j*73,s*161,-114-j*11),tip,14)
            tube('shell' if j else 'shade',q,[24,21,13],n=12)
            for p in q[2::3]:bezel(p+X*17,8,'ink',lit='light',n=10)
            joint('Hook'+name,tip,parent=arm,idle=(3,6*s,s*8),tell=(-13,-s*18,-s*16),
                strike=(13,s*21,s*28),opened=(0,s*21,s*9),rate=2.24+.26*j,delay=.17+.04*j)
            q=cubic(tip,(87-j*77,s*(319-j*32),-51),(99-j*79,s*(292-j*26),64+j*37),
                    (45-j*87,s*(233-j*43),72+46*j),17)
            tube('ridge',q,[14,13,8,1.4],n=10)
            for p in q[2:-2:2]:pearl('glass',p+X*8,6,n=8,k=4)
        joint('Boot scale'+tag,(24,0,0),socket=19 if s<0 else 22)
        collar((9,0,0),(54,0,0),26,'shade',n=17)
        for d in LR:
            q=[(12,d*16,17),(38,d*17,28),(61,d*12,26),(82,d*19,28)]
            blade('shell',q,[8,16,9,.81],[5,9,6,.91],normal='Z',edge='trim')


def cathedral_forge():
    # A travelling furnace made of arches. Its two bell towers ride the
    # existing exhaust stacks, while a keystone rises out of the center.
    joint('Transept',(-76,0,34))
    loft('shade',[(-135,0,42,58,44),(-112,0,56,97,73),(-71,0,54,114,89),(-17,0,63,73,72)],
         'X',n=16,sq=.67,bands=['joint','shell','shade'])
    for j in range(-3,4):
        y=j*26
        blade('shell',[(-119,y,-7),(-147,y,21),(-145,y,76),(-118,y,131)],
             [8,16,15,1.1],[7,10,9,1],normal=-X,edge='trim')
        rod('light',(-158,y,16),(-156,y,75),2.33,n=8)
    body=joint('Chancel',(22,0,114),idle=(1,0,.7),tell=(-7,0,0),
           strike=(12,0,0),opened=(13,0,0),guard=CROWN|AFT,fold=(18,0,0,11,0,-43))
    loft('shell',[(31,0,78,64,66),(31,0,117,76,82),(23,0,152,71,77),
          (18,0,176,51,61),(3,0,221,27,32),(-29,0,296,6,6)],
          n=20,sq=.6,bands=['steel','shade','shell','ridge','shade'])
    for j in range(-2,3):
        y=27*j;h=199-15*abs(j)
        blade('ink',[(106,y,114),(105,y,138),(84,y,161),(59,y,h)],
             [9,14,11,1],[6,8,7,1],edge='trim')
        rod('light',(115,y,123),(103,y,152),3.2,n=7)
    for s in LR:
        blade('trim',[(63,s*21,182),(41,s*24,206),(17,s*17,248),(-16,s*6,292)],
              [6,10,7,1.1],[5,9,7,1],edge='bright')
        for j in range(3):stud((57-j*17,s*(16-2*j),211+j*17),4.5,glow=True)
    bezel((89,0,184),32,'shade',lit='eye',n=21,teeth=9)
    for s in LR:
        tag=lateral(s)
        buttress=joint('Buttress'+tag,(0,0,80),socket=slot(s,29),idle=(1,0,1*s),
            tell=(3,0,-s*9),strike=(-8,0,s*7),opened=(7,0,s*14),
            guard=CROWN|AFT|flank(s),fold=(17,s*12,s*24,14,-s*29,-48))
        loft('shade',[(0,0,12,31,35),(0,s*9,44,47,48),(0,s*14,129,43,45),
              (-9,s*18,143,52,53),(-11,s*21,166,47,48),(-13,s*24,201,28,29)],
             n=12,sq=.55,bands=['trim','shade','steel','shell','trim'])
        for j in (-1,0,1):
            y=s*14+22*j
            blade('ink',[(44,y,38),(47,y,69),(44,y,123),(36,y,141)],
                 [7,12,11,1.3],[6,9,7,1],edge='trim')
            rod('light',(55,y,59),(51,y,117),3.6,n=8)
        for a in range(0,360,90):
            p=arcpoint((-8,s*22,158),41,a,'Z')
            pin('ridge',p+Z*22,9,66,'Z',end=7,n=8)
            pin('bright',p+Z*66,12,49,'Z',end=1.4,n=7)
        turret=joint('Smokestack'+tag,(-12,s*23,188),parent=buttress,
            tell=(0,0,0,0,0,19),strike=(0,0,0,0,0,-10),opened=(9,0,s*8),phase=(0,0,0,0,0,16))
        collar((-13,s*24,166),(-14,s*24,249),21,'steel')
        for j in range(4):
            halo('light' if j%2 else 'trim',(-14,s*24,208+j*11),21,5,6,'Z',n=17)
        horn('shell',[(-14,s*24,238),(-14,s*24,261),(-14,s*24,273)],[19,26,33],n=16)
        joint('Flying arch'+tag,(-51,s*87,81),idle=(1,0,s*2.3),tell=(6,0,-s*11),
            strike=(0,s*3,s*9),opened=(9,0,s*12),guard=flank(s)|CROWN,
            fold=(14,s*41,s*19,17,-s*41,-24))
        q=cubic((-54,s*77,131),(-107,s*117,225),(-109,s*229,155),(-61,s*217,39),17)
        blade('shell',q,[12,24,21,6],[7,13,11,3],edge='trim',stripe='light')
        for p in q[3:-1:3]:
            fang(p,p+Z*31,p+Z*49+Y*s*11,p+Z*58+Y*s*23,10,'trim')
        shackle=joint('Chain stock'+tag,(-34,s*201,73),idle=(2,s*2,s*4),
            tell=(9,0,-s*22),strike=(-17,0,s*21),opened=(4,0,s*12),
            guard=flank(s),fold=(0,s*43,s*17,-18,-s*66,33))
        truss((-32,s*87,54),(-37,s*201,73),14)
        last=shackle
        for j in range(3):
            p=(-36,s*211,65-29*j)
            last=joint('Link '+str(j)+tag,p,parent=last,idle=(4,0,s*3),
                 tell=(-6,0,-s*5),strike=(11,0,s*8),rate=2.7+j*.18,delay=.05*j)
            halo('steel',p,18,9,11,'Y' if j%2 else 'X',n=17,edge='trim')
        joint('Shackle'+tag,(-41,s*211,-27),parent=last,idle=(3,0,s*3),
            tell=(-11,0,-s*11),strike=(9,0,s*13),opened=(5,0,-s*7))
        halo('trim',(-41,s*211,-49),31,16,21,n=22,edge='steel')
        pin('shade',(-39,s*211,-77),14,76,'Y',n=11)
        # A crouching gargoyle on top of either muzzle.
        sentinel=joint('Gargoyle'+tag,(-11,0,22),socket=slot(s,12),
            idle=(1.9,s*2.1,0),tell=(-9,0,0),strike=(8,0,0),opened=(13,0,s*17))
        loft('shell',[(-6,0,28,31,37),(-13,0,52,38,39),(-19,0,77,29,31),
             (-26,0,89,18,21)],n=16,sq=.71,bands=['joint','shade','shell'])
        for d in LR:
            fang((-21,22*d,70),(-54,62*d,81),(-37,57*d,119),(23,39*d,124),13,'tusk',11)
            rod('eye',(27,d*6,62),(22,d*29,72),4.8,2.1,n=9)
            fang((24,18*d,52),(36,23*d,47),(41,21*d,39),(44,12*d,23),6.5,'bright')
        joint('Cannon ring'+tag,(0,0,0),socket=slot(s,12),spin=(0,0,s*9),tell=(0,0,s*21))
        halo('shade',(9,0,0),39,11,34,n=31,edge='trim')
        for a in range(0,360,45):stud(arcpoint((28,0,0),39,a),4.5,glow=a%90==0)
        for j in range(2):
            joint('Bell wheel '+str(j)+tag,(0,s*43,0),socket=19+j+(2 if s>0 else 0))
            halo('steel',(0,s*39,0),47,15,17,'Y',n=24,edge='trim')
            bezel((0,s*46,0),28,'shell',Y*s,'light',teeth=6)

def glass_harrier():
    # A hunting bird built around an electrical bow. Each limb folds
    # separately around the live gun. Split vanes tip the swept wings.
    joint('Harrier hood',(29,0,91),idle=(1.6,3,0),tell=(-9,0,0),strike=(12,0,0),
          opened=(-14,0,0),surge=(-6,0,0))
    loft('shade',[(36,0,65,29,41),(34,0,94,51,67),(29,0,125,53,78),
          (8,0,158,48,56),(-14,0,185,21,23)],n=21,sq=.7,bands=['ink','shade','shell','trim'])
    mask('ink',[(-53,113),(-41,98),(0,79),(41,98),(53,113),(0,109)],84,17,'trim')
    for s in LR:
        rod('eye',(94,s*7,95),(92,s*44,107),5,2.9,n=11)
        quill('plume',(87,0,117),(76,s*43,126),(47,s*86,147),(-37,s*114,237),
              [8,21,14,.71],[5,12,8,1.2],edge='bright',stripe='light')
        blade('shell',[(46,s*47,87),(37,s*71,106),(24,s*83,151),(-17,s*91,177)],
             [11,21,16,1],[7,11,7,1.4],edge='trim')
    blade('trim',[(82,0,132),(106,0,112),(132,0,96),(116,0,77)],
          [9,23,16,1.4],[7,16,9,1.2],edge='bright')
    halo('trim',(43,0,152),16,6,11,n=19)
    # Main spar bank. The independent primary feathers fan out before
    # discharge in sequence from the elbow to the wingtip.
    for s in LR:
        tag=lateral(s)
        bank=joint('Long wing'+tag,(-24,s*61,66),idle=(2,s*2,s*3),
             tell=(8,-s*17,-s*14),strike=(-12,s*14,s*21),opened=(11,s*16,s*24),phase=(0,0,-s*6),
             guard=flank(s)|CROWN|AFT,fold=(11,s*53,s*15,13,-s*39,-13))
        q=cubic((-29,s*43,46),(-76,s*89,215),(-81,s*268,199),(-126,s*381,291),16)
        blade('shell',q,[21,42,31,1.7],[13,22,14,1.5],edge='trim',stripe='light')
        for h in range(3):
            p=q[3+h*4]
            bezel(p+X*21,17,'shade',lit='eye',teeth=6)
        for j in range(5):
            p=q[4+2*j]
            wing=joint('Lightning foil '+str(j)+tag,p,parent=bank,idle=(2,0,s*2),
                tell=(5,0,-s*3*j),strike=(-7,0,s*(12+j*2)),opened=(8,0,s*(8+j*3)),
                delay=.052*j,rate=2.1+j*.19)
            d=Vector((-39,(145-j*7)*s,31+j*9))
            qf=[p,p+Vector((-3,s*47,-58)),p+d*.63-Z*26,p+d*.77-Z*44,p+d]
            blade('shade' if j%2 else 'ridge',qf,[14,33,23,19,1.4],[11,18,13,11,1.2],
                 edge='trim',stripe='plume')
            blade('glass',[qf[1]+X*17,qf[2]+X*17,qf[3]+X*14,qf[4]+X],
                 [5,12,9,.8],[3,6,4,1],edge='bright')
            quill('shell',p-X*17,p+Y*s*63-Z*112,p+Y*s*129-Z*98,p+Y*s*152-Z*46,
                 [13,26,18,.8],[9,14,11,1],edge='trim')
        # A bow on each gun. The rim always remains outside the pupil.
        frame=joint('Trigger yoke'+tag,(0,0,0),socket=slot(s,12),idle=(0,0,s*4),
              spin=(0,0,s*6),tell=(0,0,s*41),strike=(0,0,-s*19),opened=(0,0,s*56))
        halo('ink',(3,0,0),43,19,43,n=31,edge='trim')
        halo('light',(26,0,0),40,4,4,n=30)
        for j in range(10):stud(arcpoint((28,0,0),47,j*36),4.23)
        for d in LR:
            bow=joint('Bow limb'+tag+lateral(d),(0,d*41,0),parent=frame,
                 idle=(0,d*1.4,0),tell=(0,-d*11,0),strike=(0,d*27,0),opened=(0,-d*14,0),
                 guard=flank(s),fold=(0,d*36,0,-14,-d*31,0))
            arm=cubic((4,d*39,0),(49,d*57,5),(16,d*99,6),(-42,d*123,0),13)
            blade('shell',arm,[7,16,11,1.3],[5,9,6,1.3],normal='Z',edge='trim',stripe='plume')
            tube('light',[(-16,d*31,0),(-42,d*123,0)],2.2,n=7)
            bezel(arm[9],9,'glass',lit='eye',n=14)
            bolt=joint('Bolt'+tag+lateral(d),(11,d*42,0),parent=bow,
                tell=(0,0,0,-17,0,0),strike=(0,0,0,37,0,0))
            truss((-23,d*54,0),(61,d*54,0),4.6)
            blade('glass',[(49,d*54,0),(62,d*54,0),(94,d*54,0)],
                  [4,9,.78],[4,6,.81],normal='Z',edge='bright')
        joint('Brake wing'+tag,(-22,s*49,-41),idle=(1.6,0,s*3),tell=(11,0,-s*8),
             strike=(-7,0,s*11),opened=(7,0,s*19),guard=flank(s)|AFT,
             fold=(0,s*46,s*6,19,-s*21,29))
        for j in range(4):
            y=s*(47+23*j)
            quill('shade' if j%2 else 'shell',(-17,y,-28),(-37,y+83*s,-59),
                 (-75,y+54*s,-121),(-98,y+26*s,-181+j*23),
                 [13,33,21,1.1],[7,14,11,1.2],edge='trim',stripe='light')
        joint('Anchor claw'+tag,(10,s*34,-101),idle=(2,0,s*2),tell=(13,0,-s*7),
              strike=(-17,0,s*6),opened=(11,0,s*13))
        collar((14,s*33,-59),(13,s*38,-137),23,'shade',n=14)
        for j in (-1,0,1):
            y=s*38+j*18
            fang((14,y,-111),(57,y,-118),(76,y,-149),(53,y,-181),11,'bright',10)

def polar_leviathan():
    # A whale's high forehead and deep grooves break up a mass of ice.
    # The huge paired tusks follow the shoulder guns' aim without covering
    # their brass mouths. A folded sail cuts across the dorsal surface.
    joint('Whaleback',(-43,0,83),idle=(1,0,.7),tell=(3,0,0),strike=(-6,0,0),
          opened=(6,0,0),guard=CROWN|AFT,fold=(11,0,0,22,0,-31))
    loft('shell',[(-173,0,51,34,33),(-121,0,85,86,71),(-78,0,107,128,87),
          (-29,0,121,137,98),(21,0,128,117,81),(67,0,129,84,61),(97,0,119,53,29)],
          'X',n=23,sq=.8,bands=['steel','shade','shell','shell','ridge','plume'])
    for s in LR:
        q=cubic((83,s*37,131),(76,s*109,229),(-81,s*141,214),(-163,s*55,101),15)
        tube('trim',q,[6,8,4],n=10)
        for p in q[3::3]:pearl('glass',p,9,n=9,k=5)
    for j in range(4):
        x=13-44*j
        fin=joint('Glacier sail '+str(j),(x,0,159-j*17),idle=(1,0,2),
            tell=(7,0,(j-2)*8),strike=(-14,0,3),opened=(16,0,(j-2)*11),
            guard=CROWN|AFT,fold=(29,0,19,31,0,-46),delay=.059*j)
        q=cubic((x,0,159-j*17),(x-19,0,223-j*14),(x-67,0,263-j*19),(x-102,0,314-34*j))
        blade('glass' if j%2==0 else 'plume',q,[27,43,26,1.5],[23,31,18,1.7],
             normal='Y',edge='bright',stripe='light')
        for s in LR:
            blade('ridge',[q[2]+Y*s*17,q[4]+Y*s*39,q[8]+Y*s*29],
                [9,21,.71],[7,11,1],normal=Y*s,edge='trim')
    joint('Forehead',(61,0,96),idle=(1.4,1,0),tell=(-7,0,0),strike=(6,0,0),
          opened=(-6,0,0),phase=(0,0,0,5,0,-8))
    loft('shade',[(52,0,71,43,37),(63,0,84,52,73),(59,0,114,67,101),
          (39,0,139,73,94),(17,0,161,57,73)],n=21,sq=.71,bands=['steel','shade','shell','ridge'])
    for s in LR:
        mask('ink',[(7*s,119),(56*s,133),(73*s,127),(51*s,103),(21*s,98)],119,15,'trim')
        rod('eye',(129,s*21,109),(125,s*58,122),5.4,2.4,n=10)
        for j in range(4):
            x=113-j*4
            y=s*(31+8*j)
            curve('plume',(x,y,89),(109,y+s*17,82),(73,y+s*58,57),
                  (33,y+s*39,27),5,2.4,n=8)
    for s in LR:
        tag=lateral(s)
        # Side fins are attached directly to the two actual fans.
        base=joint('Ice shelf'+tag,(0,42*s,16),socket=slot(s,31),idle=(2,0,2*s),
            tell=(7,-s*11,-s*13),strike=(-9,s*16,s*12),opened=(9,s*13,s*17),
            guard=flank(s)|CROWN|AFT,fold=(9,s*48,s*19,17,-s*41,-29))
        for j in range(5):
            y=s*(29+19*j)
            h=199-j*21
            q=cubic((-11,y,56-j*6),(39,y+s*23,126-j*9),(-19,y+s*93,139-j*15),(-46,y+s*(96+j*7),h),13)
            blade('shell' if j%2 else 'plume',q,[14,31,27,1.2],[11,22,13,1],
                edge='trim',stripe='glass')
            stud(q[6]+X*21,6,glow=j%2==0)
        joint('Shelf break'+tag,(-23,s*119,98),parent=base,
             tell=(0,0,-s*16),strike=(0,0,s*13),opened=(2,0,s*17))
        for j in range(3):
            y=s*(111+33*j)
            blade('glass',[(-22,y,94),(-6,y+s*29,117),(-39,y+s*47,151),(-81,y+s*65,217-j*16)],
                 [15,32,19,1.1],[9,21,13,1.4],edge='bright')
        point=joint('Tusk root'+tag,(-7,s*21,-24),socket=slot(s,12),
              idle=(1.7,0,s*2),tell=(9,-s*7,-s*11),strike=(-16,0,s*14),opened=(8,s*6,s*19),
              guard=flank(s),fold=(0,23*s,12*s,-11,-s*36,0))
        q=cubic((-24,s*21,-15),(37,s*111,-94),(178,s*145,-41),(191,s*131,119),22)
        tube('tusk',q,[24,23,19,13,6,.82],n=14)
        for j in range(1,10,2):
            pin('trim' if j!=5 else 'light',q[j],26-j*.51,10,q[j+1]-q[j-1],n=13)
        for j in range(4):
            p=q[4+j*3]
            fang(p,p+Y*s*24,p+Y*s*38+Z*13,p+Y*s*41+Z*32,7,'glass')
        joint('Frost ring'+tag,(0,0,0),socket=slot(s,12),spin=(0,0,-s*8))
        halo('shade',(4,0,0),39,14,46,n=27,edge='trim')
        halo('ridge',(28,0,0),41,9,8,n=27)
        for a in range(0,360,45):stud(arcpoint((33,0,0),41,a),4.5,glow=True)
        joint('Heart plate'+tag,(11,s*16,-6),socket=slot(s,14),
            idle=(0,0,s*1),tell=(0,0,-s*7),strike=(8,0,s*8),opened=(12,0,s*17))
        blade('shell',[(13,s*9,46),(22,s*22,21),(24,s*21,-24),(15,s*12,-54)],
           [7,16,11,1.1],[6,10,8,1.2],edge='trim',stripe='light')
        joint('Baleen'+tag,(48,s*46,-68),idle=(2,s,s*2),
            tell=(9,0,-s*8),opened=(5,0,s*14))
        for j in range(5):
            y=s*(11+11*j)
            fang((81,y,-39),(111,y,-53),(89,y,-73),(63,y,-103+4*j),6.5,'plume')
        joint('Greave'+tag,(28,0,0),socket=19 if s<0 else 22)
        collar((4,0,0),(57,0,0),25,'shell',n=14)
        for j in range(3):
            y=(j-1)*16
            blade('ridge',[(7,y,21),(36,y,32),(73,y,26)],
                 [7,14,2],[5,8,2],normal='Z',edge='trim')

def gilded_tyrant():
    # Heraldic brass lion. A winged face is carried above the native
    # opening, with its own jaw sector, glass eyes and articulated mane.
    brow=joint('Sun lion',(36,0,126),idle=(1.3,2,0),tell=(-7,0,0),strike=(9,0,0),
         opened=(11,0,0),surge=(-5,0,0),guard=CROWN,fold=(13,0,0,-22,0,-23))
    loft('shell',[(64,0,113,46,61),(67,0,151,63,91),(47,0,193,79,103),
         (19,0,218,76,84),(0,0,243,44,54)],n=23,sq=.78,
         bands=['shade','shell','ridge','trim'])
    mask('shade',[(-82,191),(-53,158),(0,151),(53,158),(82,191),(0,209)],123,19,'trim')
    for s in LR:
        blade('bright',[(138,0,180),(124,s*35,199),(106,s*81,203),(48,s*129,237)],
             [9,19,14,1.1],[7,11,9,1.1],edge='trim')
        rod('eye',(139,s*12,170),(136,s*62,184),6,2.9,n=10)
        pearl('plume',(126,s*23,145),31,28,21,n=14)
        for j in range(3):stud((154,s*(21+5*j),149-5*j),3.1)
        fang((132,s*34,141),(144,s*51,129),(147,s*45,109),(136,s*27,102),8,'tusk')
    mask('ink',[(-21,162),(0,139),(21,162),(0,169)],155,16,'bright')
    joint('Lion jaw',(96,0,134),parent=brow,idle=(1.9,0,0),tell=(-14,0,0),
          strike=(7,0,0),opened=(-17,0,0),phase=(-3,0,0))
    loft('shade',[(101,0,111,21,27),(111,0,118,31,47),(109,0,132,32,42)],
         n=13,sq=.76,bands=['trim','ink'])
    for j in range(-2,3):
        pin('light',(142,j*10,125),3.1,8,'Z',n=7)
    disc=joint('Solar disk',(-31,0,168),idle=(0,0,1.3),tell=(4,0,14),opened=(9,0,-9),
          guard=CROWN|AFT,fold=(18,0,0,13,0,-39))
    halo('shade',(-31,0,168),109,27,39,lo=-108,hi=108,n=31,edge='trim')
    halo('light',(-10,0,168),111,6,6,lo=-99,hi=99,n=33)
    for j in range(-7,8):
        a=j*13
        p=arcpoint((-31,0,168),110,a)
        d=arcpoint(O,1,a)
        blade('plume' if j%2 else 'ridge',[p,p+d*17,p+d*39,p+d*(47+24*int(j%2==0))],
             [9,19,12,1],[6,11,8,1],edge='bright')
    for s in LR:
        tag=lateral(s)
        wing=joint('Winged mane'+tag,(11,s*71,137),idle=(2,0,2*s),
             tell=(7,-s*8,-s*11),strike=(-8,s*11,s*14),opened=(13,s*13,s*17),
             guard=flank(s)|CROWN,fold=(6,s*37,s*17,0,-s*18,-21))
        for j in range(5):
            y=s*(65+11*j)
            q=cubic((52,y,199-j*11),(71,y+41*s,197-j*12),
                   (46,y+69*s,213-j*16),(-23,y+s*96,249-21*j),11)
            blade('shell' if j%2 else 'plume',q,[14,29,18,1.2],[9,17,13,1.1],
                  edge='trim',stripe='bright')
        # Twin standards with a cast lion climbing the field of each.
        standard=joint('Standard'+tag,(-66,114*s,97),idle=(1.4,0,s*1.1),
            tell=(8,0,-s*11),strike=(-12,0,s*9),opened=(8,0,s*12),
            guard=flank(s)|CROWN|AFT,fold=(21,s*39,s*23,14,-s*31,-31))
        y=s*224
        truss((-74,s*74,53),(-99,y,97),16)
        truss((-99,y,-14),(-99,y,259),11)
        pin('trim',(-99,y,276),19,69,'Z',end=1.2,n=11)
        truss((-89,y-62,231),(-89,y+62,231),6)
        joint('Silk'+tag,(-89,y,229),parent=standard,idle=(5,0,s*3),
            tell=(12,0,s*11),strike=(-7,0,-s*13),opened=(0,0,-s*14),rate=2.47)
        mask('banner',[(y-51,231),(y+51,231),(y+52,51),(y,11),(y-52,51)],-81,13,'trim',0.)
        for j in LR:
            fang((-68,y+j*18,136),(-66,y+j*49,167),(-64,y+j*42,181),(-63,y+j*27,199),8,'bright')
            rod('light',(-56,y+j*7,154),(-56,y+j*24,166),4.6,2.4,n=7)
            blade('trim',[(-66,y+j*24,143),(-67,y+j*36,112),(-69,y+j*29,82),(-65,y+j*34,46)],
                 [7,13,9,.83],[5,8,7,1],edge='bright')
        mask('trim',[(y,194),(y+32,151),(y,107),(y-32,151)],-69,12,'bright')
        bezel((-56,y,132),13,'shade',lit='eye',n=13)
        # Scepters swivel on the outer faces of the two gun mounts.
        scepter=joint('Scepter'+tag,(-17,s*31,-14),socket=slot(s,12),
            idle=(2,0,s*2),tell=(-17,0,-s*11),strike=(-39,0,s*16),opened=(4,0,s*23),
            guard=flank(s),fold=(0,0,-s*9,-34,-s*19,-12))
        y=s*76
        truss((-14,s*9,-27),(11,y,-46),13)
        truss((11,y,-114),(11,y,61),9)
        for z in (-67,-51,-35):pin('trim',(11,y,z),14,9,'Z')
        joint('Scepter head'+tag,(11,y,83),parent=scepter,spin=(0,0,s*11),
            tell=(0,0,s*23,0,0,11),strike=(0,0,-s*16,0,0,-14))
        bezel((11,y,83),29,'shade',lit='light',n=22,teeth=8)
        for a in range(0,360,60):
            p=arcpoint((9,y,83),26,a)
            d=arcpoint(O,1,a)
            blade('plume',[p,p+d*13,p+d*36],[6,12,.71],[4,7,.81],edge='bright')
        joint('Blazon'+tag,(0,0,0),socket=slot(s,12),spin=(0,0,s*9))
        halo('shade',(2,0,0),39,13,37,n=27,edge='trim')
        for a in range(0,360,45):stud(arcpoint((22,0,0),40,a),4.5,glow=True)
        for j in range(2):
            joint('Wheel '+str(j)+tag,(0,s*36,0),socket=19+j+(2 if s>0 else 0))
            halo('shell',(0,s*42,0),43,13,21,'Y',n=24,edge='bright')
            bezel((0,s*46,0),26,'shade',Y*s,'light',teeth=7)

def the_unspun():
    # A broken, suspended loom. The web is quartered so each side can
    # fold away from cover. A second mobile spindle turns inside the hub.
    joint('Mirror mask',(31,0,106),idle=(1.6,2.9,0),tell=(-8,0,0),strike=(9,0,0),
           opened=(-17,0,0),surge=(-7,0,0))
    loft('ink',[(33,0,66,31,28),(41,0,89,43,57),(37,0,127,51,63),
          (24,0,159,47,44),(14,0,184,17,21)],n=19,sq=.73,bands=['trim','ink','shade','shell'])
    for s in LR:
        blade('plume',[(92,0,126),(78,s*34,144),(61,s*53,164),(21,s*83,212)],
             [9,17,13,1.1],[6,11,9,.93],edge='trim')
        mask('shade',[(s*3,115),(s*19,94),(s*51,119),(s*34,144)],84,14,'bright')
        for k in range(3):
            p=(96,s*(14+k*11),111+k*7)
            bezel(p,9-k,'ink',lit='eye',n=12)
        fang((75,s*21,104),(107,s*51,96),(108,s*32,76),(117,s*9,68),11,'tusk')
    bezel((83,0,154),15,'shade',lit='light',teeth=5)
    joint('Loom spindle',(-56,0,28),spin=(0,0,-9),guard=AFT,fold=(0,0,0,18,0,0))
    halo('trim',(-83,0,28),127,12,16,n=41,edge='bright')
    pin('shade',(-63,0,28),71,93,n=20)
    bezel((-113,0,28),52,'glass',-X,'light',n=21,teeth=11)
    for j in range(10):
        a=j*36
        truss(arcpoint((-101,0,28),62,a),arcpoint((-83,0,28),127,a+14),5)
    for sector in range(4):
        a=sector*90
        d=arcpoint(O,1,a)
        mid=Vector((-76,0,28))
        guard=(4,2,8,1)[sector]
        web=joint('Web '+str(sector),mid+d*86,idle=(1.6,0,1.6),
             tell=(3,0,3,0,d.y*12,d.z*12),strike=(-6,0,-4),opened=(7,0,6),
             guard=guard,fold=(12 if sector==0 else 0,31*d.y,-19*d.y,16,-d.y*64,-d.z*72))
        r=175 if sector==2 else 273
        halo('shade',mid,r,19,18,lo=a-42,hi=a+42,n=20,edge='trim')
        halo('light',mid+X*11,r,5,4,lo=a-39,hi=a+39,n=20)
        for j in range(5):
            ang=a+(j-2)*21
            h=arcpoint(O,1,ang)
            p=mid+h*77
            q=mid+h*r
            rod('trim',p,q,4.2,2.3,n=7)
            if j%2==0:
                blade('shell',[q-h*36,q,q+h*31],[11,21,1.7],[7,13,1.2],edge='trim')
                bezel(q+X*11,13,'shade',lit='eye',n=12)
            if j<4:
                for k in range(3):
                    rad=133+(r-134)*(.24+.24*k)
                    p1=arcpoint(mid+X*4,rad,ang)
                    p2=arcpoint(mid+X*4,rad,ang+21)
                    p3=arcpoint(mid+X*7,rad-21,ang+10.5)
                    curve('ridge' if k==1 else 'trim',p1,p3,p3,p2,2.1,n=6,count=6)
        # Slender bobbins slide out of each sector of the web.
        moving=joint('Shuttle '+str(sector),mid+d*151,parent=web,
            idle=(0,0,2),tell=(0,0,12,0,d.y*31,d.z*31),
            strike=(0,0,-14,0,-d.y*17,-d.z*17),opened=(0,0,9))
        p=mid+d*(113 if sector==2 else 141)+X*17
        collar(p,p+d*67,14,'banner')
        for k in range(3):pin('plume',p+d*(21+k*11),14,5,d,n=10)
    for s in LR:
        tag=lateral(s)
        # Each gun carries a pupil frame and nested pairs of mirror
        # pincers. None of these parts is used for the actual aim line.
        joint('Mirror iris'+tag,(0,0,0),socket=slot(s,12),spin=(0,0,s*13),
              tell=(0,0,s*21),opened=(0,0,-s*39))
        halo('shade',(1,0,0),42,19,43,n=29,edge='trim')
        halo('light',(24,0,0),39,5,4,n=24)
        for i in range(8):stud(arcpoint((24,0,0),46,i*45),3.9)
        for f in LR:
            claw=joint('Pincer'+tag+lateral(f),(-11,s*24,f*24),socket=slot(s,12),
                 idle=(2,0,s*f*2),tell=(f*18,0,-s*f*16),strike=(-f*33,0,s*f*31),
                 opened=(f*9,0,-s*f*21),guard=flank(s),fold=(0,23*s,-s*f*7,-18,-s*13,-f*9))
            q=cubic((-18,s*17,f*27),(-44,s*57,f*74),(23,s*101,f*83),(71,s*88,f*41),11)
            blade('shell',q,[13,23,19,9],[9,14,11,6],edge='trim',stripe='plume')
            bezel(q[6]+X*14,15,'ink',lit='light',teeth=5)
            joint('Nail'+tag+lateral(f),q[-1],parent=claw,idle=(2*f,3*s,0),
                tell=(-f*12,0,-s*f*15),strike=(f*24,0,s*f*23),opened=(f*11,0,-s*f*11),delay=.1)
            fang(q[-1],(114,s*89,f*21),(119,s*74,f*14),(132,s*57,f*3),12,'tusk',11)
        # Warp weights on the bottom edge. Draw the cable through a
        # swivelling bracket before the weighted end diverges.
        base=joint('Loom leg'+tag,(-23,s*52,-38),idle=(3,0,2*s),tell=(9,0,s*21),
             strike=(-12,0,-s*21),opened=(16,0,s*16),guard=flank(s)|AFT,fold=(0,s*41,0,17,-s*22,27))
        quill('shade',(-31,s*54,-31),(-63,s*127,-146),(-34,s*171,-86),(-18,s*187,-77),
             [18,31,19,11],[9,16,13,8],edge='trim',stripe='light')
        for j in range(3):
            y=s*(96+39*j)
            p=(-21,y,-76-j*6)
            joint('Weight '+str(j)+tag,p,parent=base,idle=(6,0,s*9),tell=(4,0,s*16),
                strike=(-11,0,-s*13),opened=(0,0,s*12),rate=2.31+j*.24,delay=.075*j)
            collar(p,(-23,y,-141),5.5,'steel')
            blade('ridge',[(-19,y,-124),(-19,y,-146),(-23,y,-161),(-29,y,-193+11*j)],
                [5,17,13,1.1],[4,12,9,1.2],edge='trim')
            stud((-6,y,-149),5,glow=True)
# NEXT
