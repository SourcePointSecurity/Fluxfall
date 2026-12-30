"""Bespoke articulated commissions. See HighcourtArt.tsv for the roster."""
from HighcourtAtelier import *

def kilnjaw():
    # Beamed iron giant. Split refractory lower crucible, shoulder
    # furnace stacks and twin demolition scoops carried by the fists.
    joint('Kiln chest',(24,0,32))
    loft('shade',[(28,0,1,8,20),(27,0,9,16,33),(22,0,29,21,44),
        (16,0,43,21,49),(17,0,59,14,41)],n=20,sq=.67,bands=['trim','shell','shade','joint'])
    mask('ink',[(-17,18),(-24,33),(-14,45),(14,45),(24,33),(17,18)],44,5,'steel')
    for h in (24,30,36,42):rod('light',(48,-15,h),(48,15,h),1.16,n=7)
    for s in LR:
        blade('ridge',[(45,3*s,13),(47,23*s,25),(42,33*s,40),(30,47*s,56)],
              [5,9,8,1.2],[3,5,4,2],edge='trim')
        stud((47,26*s,32),2.)
    # Keep the red heart and both sighting lamps in open circular bezels.
    joint('Forehead',(22,0,104),idle=(1,0,0),tell=(-8,0,0),strike=(7,0,0),opened=(9,0,0))
    loft('shell',[(-26,0,98,11,8),(-14,0,112,24,14),(6,0,117,33,15),
         (23,0,112,34,12),(37,0,106,24,4)],'X',n=18,sq=.72)
    for s in LR:
        blade('ridge',[(39,0,103),(41,14*s,109),(30,25*s,114),(21,40*s,126)],
              [3,7,8,.5],[3,5,4,1.4],edge='bright')
        rod('eye',(41,6*s,103),(40,22*s,108),1.66,.77)
    joint('Stack manifold',(-30,0,38),idle=(-.6,0,0),tell=(3,0,0),opened=(-4,0,0))
    loft('shade',[(-31,0,8,10,33),(-38,0,17,15,40),(-34,0,40,19,42),
          (-30,0,65,18,30),(-25,0,73,12,25)],n=16,sq=.7,bands=['joint','shell','shade','trim'])
    for s in LR:
        bezel((-53,s*18,31),13,'ridge',-X,'light',teeth=6)
        tube('trim',[(-44,s*28,16),(-46,s*36,23),(-43,s*39,46),(-29,s*35,64)],2.36)
    for s in LR:
        tag=lateral(s)
        joint('Smokestack'+tag,(-29,s*32,62),idle=(1.2,0,-s*2),tell=(7,0,s*12),strike=(-9,0,0),
            opened=(0,0,-s*14),fold=(8,0,-s*4,24,-s*8,-11),guard=AFT)
        tube('steel',[(-29,s*32,55),(-49,s*36,67),(-60,s*37,83),(-61,s*39,97)],
             [7,8,9,9],n=14,bands=['steel','joint','steel'])
        for j in range(3):
            halo('trim' if j!=1 else 'light',(-61,s*39,91+j*5),9.8,2.1,3,'Z',n=16)
        pin('ink',(-61,s*39,99),8,4,'Z')
        pin('light',(-61,s*39,101),5,.7,'Z')
        joint('Upper gauntlet'+tag,(1,s*9,-21),socket=slot(s,12))
        loft('shade',[(12,0,-36,22,17),(8,0,-30,26,22),(2,0,-16,27,23),
             (0,0,7,24,23),(-2,0,13,20,19)],n=16,sq=.61,bands=['trim','shell','shade','steel'])
        bezel((2,s*23,-7),13,'ink',Y*s,'eye',n=16,teeth=6)
        blade('ridge',[(23,0,10),(27,0,-2),(33,0,-15),(32,0,-30)],
          [8,17,16,9],[5,6,4,4],edge='trim')
        for j in range(3):
            q=(32+j*2,0,1-j*8)
            rod('joint',Vector(q)-Y*10,Vector(q)+Y*10,2.4,n=9)
            rod('light',Vector(q)-Y*8+X*2,Vector(q)+Y*8+X*2,1.25,n=7)
        joint('Spats'+tag,(2,0,-70),socket=slot(s,8))
        loft('shade',[(1,0,-81,29,20),(0,0,-76,31,21),(2,0,-68,27,20),
             (-5,0,-59,17,17)],n=14,sq=.64,bands=['steel','shell','joint'])
        blade('shell',[(33,0,-80),(34,0,-74),(30,0,-68),(21,0,-59)],
          [16,18,16,7],[2,4,5,3],edge='steel')
        for j in (-1,0,1):stud((36,9*j,-73),1.85)
        bezel((1,s*22,-70),7,'shade',Y*s,'light',n=12)
        # Brass teeth track a separate hinged jaw below the core.
        lower=joint('Crucible'+tag,(21,s*31,67),idle=(-1.6,0,s*1.7),
              tell=(-24,s*8,-s*9),strike=(13,-s*4,0),opened=(-30,s*15,-s*14),surge=(-6,0,0),phase=(0,s*3,0))
        y=s*31
        pin('steel',(24,y,67),9,18,'Y',n=16)
        bezel((26,s*39,67),7.5,normal=Y*s,lit='light',n=14)
        blade('shell',[(22,y,68),(40,s*30,60),(49,s*21,55),(54,s*4,53),(56,s*.8,57)],
          [7,10,13,10,6],[6,8,8,7,5],normal='Z',edge='trim')
        mask('ridge',[(s*1,46),(s*21,46),(s*30,56),(s*18,58),(s*3,56)],52,9,'steel')
        for i in range(3):
            x,y,z=54-i*i, s*(4+8*i),56+i*2
            fang((x,y,z),(x+1,y,z+6),(x-1,y,z+11),(x-5,y,z+13+4*i),3.95)
        joint('Jaw catch'+tag,(22,s*30,69),parent=lower,tell=(8,0,s*21),opened=(10,0,s*29),strike=(-4,0,0))
        curve('joint',(21,s*31,66),(11,s*48,64),(11,s*38,47),(22,s*39,31),3.6,2.1)
        truss((22,s*39,31),(44,s*24,55),2.5)
        # Vented hood mounted on the emitter's aiming gimbal.
        joint('Kiln hood'+tag,(3,0,13),socket=slot(s,10),idle=(0,0,s*2),
              tell=(0,0,s*16),opened=(0,0,-s*9),strike=(0,0,-s*8))
        halo('shell',(19,0,0),29,7,34,lo=-64,hi=66,n=18,edge='trim')
        halo('ridge',(35,0,0),30,6,5,lo=-69,hi=68,n=16)
        for a in range(-48,49,16):
            v=arcpoint((12,0,0),33,a)
            rod('ink',v-X*5,v+X*16,2.4,n=7)
            rod('light',v+Vector((4,0,1)),v+Vector((13,0,1)),1.65,n=6)
        # Fluted half sun behind the head, built in two counter-moving bays.
        boom=joint('Heat cage'+tag,(-27,s*28,58),idle=(1.2,0,s*2.2),
             tell=(-8,-s*8,-s*7),strike=(11,0,s*11),opened=(13,s*4,s*12),phase=(0,0,s*3),
             fold=(32,s*23,s*4,10,-s*27,-39),guard=CROWN|flank(s)|AFT)
        collar((-23,s*24,54),(-35,s*73,85),7,'steel')
        halo('joint',(-36,0,44),101,14,14,lo=s*3,hi=s*99,n=21,edge='trim')
        halo('light',(-28,0,44),101,4,3,lo=s*4,hi=s*96,n=23)
        joint('Radiator'+tag,(-36,0,44),parent=boom,idle=(0,0,s*1.8),tell=(0,0,s*11),
           surge=(0,0,s*7),opened=(0,0,-s*4),strike=(0,0,-s*9))
        halo('shade',(-36,0,44),98,7.3,11,lo=s*2,hi=s*99,n=26)
        for i in range(9):
            a=s*(6+11*i);p=arcpoint((-36,0,44),90,a)
            d=(arcpoint(O,1,a))
            blade('ridge' if i%2==0 else 'shell',[p,p+d*9,p+d*22,p+d*(25+10*(1-i%2))],
                  [4,7,6,.7],[4,8,6,1],edge='bright' if i%2==0 else 'steel')
            stud(p+d*17+X*7,1.9,glow=i%2)
        joint('Slag gauntlet'+tag,(0,s*8,-8),socket=slot(s),tell=(6,0,-s*7),
              strike=(-6,0,0),opened=(0,s*12,0),phase=(0,0,s*3))
        loft('shell',[(0,0,-29,18,20),(0,0,-18,24,23),(0,0,-5,25,25),(-4,0,11,22,24),
             (-4,0,18,20,23)],n=15,sq=.59,bands=['ink','trim','shell','ridge'])
        for i in range(3):
            off=(i-1)*13
            blade('steel',[(21,off,-5),(27,off,-18),(29,off,-31),(22,off,-47)],
                  [3,6,5,1.5],[3,5,6,2],edge='trim')
            stud((28,off,-19),2.1)
        bezel((0,s*24,-6),11,c='ridge',normal=Y*s,lit='light',teeth=5)
        joint('Ash treader'+tag,(12,0,-45),socket=slot(s,8))
        blade('shade',[(19,0,-26),(24,0,-40),(23,0,-52),(27,0,-66)],
              [13,17,14,8],[4,6,6,3],edge='trim')
        for k in range(3):
            rod('ridge',(30,-11,-38-6*k),(30,11,-38-6*k),1.8,n=6)


def kite_widow():
    # Long, closed mourning mask. Six eyelets watch over the moving veil.
    joint('Hood',(0,0,80),idle=(2,0,0),tell=(-8,0,0),strike=(6,0,0),opened=(-12,0,0))
    loft('shade',[(-4,0,64,16,18),(-4,0,73,27,24),(-6,0,91,32,26),
          (-12,0,106,26,23),(-25,0,119,16,13),(-39,0,126,4,4)],
          n=19,sq=.85,bands=['trim','shell','ink','shade','plume'])
    mask('ink',[(-21,81),(-19,98),(0,108),(19,98),(21,81),(0,63)],25,7,'trim')
    for s in LR:
        quill('ridge',(29,0,87),(31,s*12,96),(13,s*24,97),(-15,s*39,116),
              [2,7,4,.7],[1,3,2,.7],edge='bright')
        for i in range(3):
            p=(31-i, s*(6+i*5.9),84+i*2)
            bezel(p,3.25-.45*i,'glass',lit='eye',n=10)
    for j in (-2,-1,0,1,2):
        y=j*6.25
        fold=joint('Veil '+str(j),(28,y,74),idle=(3.6,j,1.3*j),tell=(18,3*j,4*j),
             strike=(-11,0,-3*j),opened=(-18,5*j,-8*j),delay=.07*abs(j))
        blade('banner',[(29,y,75),(38,y,70),(43,y,61),(44,y,54+abs(j)*1.6)],
             [3.1,3.5,3.2,2.7],1.71,edge='steel')
        joint('Veil binding '+str(j),(44,y,54+abs(j)*1.6),parent=fold,idle=(6,0,2*j),
              tell=(9,6*j,3*j),strike=(-19,0,0),opened=(-13,4*j,-6*j),rate=2.71,delay=.05*abs(j))
        z=54+abs(j)*1.6
        length=9 if j==0 else 27+abs(j)*6
        blade('shade',[(44,y,z+1),(42,y+2*j,z-5),(40,y+4*j,z-.77*length),(36,y+6*j,z-length)],
              [2.95,3.7,3.1,.43],[2.3,1.9,1.41,.5],edge='steel')
        rod('trim',(46,y,z),(46,y,z-7),1.1,.65,n=6)
        stud((46,y,z),1.7,glow=j%2==0)
    joint('Spinneret',(-21,0,16),idle=(2,0,0),strike=(-8,0,0))
    loft('shade',[(-58,0,-12,8,8),(-40,0,-5,19,23),(-24,0,24,25,33),(-23,0,51,21,22)],n=16)
    for t in range(3):halo('trim',(-43+t*6,0,t*9),16+t*3,4,2.5,'Z',n=17)
    for s in LR:
        tag=lateral(s)
        y=s*34
        # Opposed steel shears fold behind the white factory wings.
        outer=joint('Scissor wing'+tag,(-9,y,67),idle=(2.6,2.3*s,4*s),
             tell=(6,-s*10,-s*18),strike=(-13,s*11,s*30),opened=(10,s*19,s*16),
             surge=(-4,0,-s*7),phase=(0,0,-s*4),guard=flank(s)|CROWN|AFT,
             fold=(12,s*65,s*35,6,-s*8,-19))
        for i,end in enumerate((111,154)):
            a=cubic((-11,y,69),(-19,s*72,90),(-27,s*115,122),(-49,s*end,177-i*21))
            blade('shell' if i else 'shade',a,[8,19,11,.65],[3,6,4,.8],edge='trim',stripe='light' if i else None)
            tube('steel',a,[3,4,2,.35])
        bezel((-6,y,70),15,'ink',lit='light',teeth=6)
        joint('Outboard knife'+tag,(-29,90*s,111),parent=outer,idle=(0,0,4*s),tell=(0,0,11*s),strike=(0,0,-11*s))
        quill('plume',(-24,s*83,109),(-36,s*116,127),(-39,s*133,130),(-57,s*180,141),
           [8,13,5,.45],[3,4,2,.51],edge='bright')
        under=joint('Cutter'+tag,(-19,s*37,65),idle=(2,-s*2,-s*3.1),
            tell=(0,s*6,s*16),strike=(0,-s*7,-s*27),opened=(0,s*9,s*32),surge=(0,0,s*5),
            fold=(0,s*61,s*23,18,-s*24,13),guard=flank(s)|AFT)
        quill('ridge',(-19,s*37,65),(-14,s*91,67),(-15,s*106,1),(-63,s*165,-54),
             [8,27,15,.5],[3,6,4,.5],edge='trim',stripe='light')
        for h in range(3):
            quill('shade',(-19,s*(39+h*12),64),(-17,s*(48+h*16),52),
              (-27,s*(74+h*13),5),(-63,s*(65+h*21),-72+h*7),
              [5,13,8,.67],[4,4,3,.55],edge='steel')
        joint('Trailing cable'+tag,(-16,s*51,42),parent=under,idle=(3,0,-s*6),tell=(7,0,s*8),strike=(-6,0,0))
        rope=cubic((-16,s*53,43),(-11,s*72,14),(-59,s*102,-21),(-71,s*81,-68),15)
        tube('bright',rope,[1.36,.84],n=6)
        for p in rope[1::2]:pearl('glass',p,1.53,n=7,k=4)
        joint('Wing pin'+tag,(-22,s*28,95),idle=(1,0,-s*2.3),tell=(0,0,-s*10),
              guard=CROWN,fold=(22,0,s*8,0,0,-28))
        fang((-14,s*24,94),(-31,s*21,114),(-31,s*41,143),(-37,s*58,160),5,'plume')
        joint('Grasp'+tag,(4,0,-25),socket=slot(s),tell=(9,0,s*4),strike=(-16,0,0),opened=(5,0,s*21))
        collar((3,0,-15),(3,0,-46),14,'shade')
        bezel((4,s*14,-34),7,'plume',Y*s,'light',n=12)
        for d in (-1,1):
            fang((1,d*12,-39),(18,d*28,-53),(35,d*31,-74),(76,d*12,-71),6,'steel')
        joint('Spur'+tag,(0,0,-42),socket=slot(s,8))
        blade('shell',[(15,0,-26),(14,0,-38),(17,0,-48),(10,0,-75)],
             [7,13,12,3],[2,4,5,3],edge='plume')
        collar((3,0,-48),(1,0,-67),11,'shade')
        fang((1,0,-69),(6,6*s,-81),(4,11*s,-92),(10,s*8,-105),6,'trim')

def sounder():
    # A suspended bathyscape. Both gyroscopic red sights and the two
    # moving siphons are fully open in the center of the brass collars.
    joint('Diving globe',(0,0,12),socket=11,idle=(0,0,1.3),tell=(-2,0,-4),opened=(4,0,11))
    loft('shell',[(-3,0,18,26,41),(-3,0,23,34,43),(-2,0,31,32,41),
         (-2,0,38,24,28),(-4,0,44,13,20),(-5,0,46,11,13)],n=22,
         bands=['shade','shell','shell','trim','steel'])
    halo('trim',(27,0,0),26,4,10,n=28,edge='bright')
    halo('joint',(30,0,0),22,2.8,5,n=28)
    for a in range(0,360,30):stud(arcpoint((33,0,0),26,a),1.6)
    for s in LR:
        for x in range(-20,21,20):
            curve('trim',(x,s*42,8),(x,s*42,33),(x*.74,s*29,44),
              (x*.48,s*12,45),1.8,n=7)
        bezel((0,s*40,19),9,'shade',Y*s,'eye',n=14,teeth=4)
    joint('Slip ring',(0,0,0),socket=12)
    halo('shade',(6,0,0),20,5,15,n=24,edge='trim')
    for theta in range(0,360,90):
        halo('light',(14,0,0),20,2,2,lo=theta+6,hi=theta+60,n=7)
    # The horn tilts toward the listener. A second tilted lip pumps in
    # opposition, leaving the inner vent dark at the end of each note.
    hornroot=joint('Echo pipe',(-39,0,62),socket=13,idle=(3,2,0),tell=(-14,-12,0),
        strike=(14,7,0),opened=(-6,16,0),surge=(-5,0,0),
        fold=(19,9,0,13,0,-44),guard=CROWN|AFT)
    horn('shell',[(-61,0,59),(-67,0,81),(-61,0,106),(-48,0,121),
        (-30,0,126),(-6,0,130),(13,0,135),(19,0,136)],
        [11,14,14,15,18,29,40,43],n=26,wall=.13)
    collar((-76,0,88),(-50,0,121),14,'steel')
    for i in range(16):
        p=arcpoint((18,0,136),44,i*22.5)
        rod('trim',lerp((-3,0,130),p,.46),p,1.31,1.92,n=7)
        stud(p,2.2)
    joint('Echo throat',(6,0,135),parent=hornroot,spin=(0,0,15),tell=(0,0,0,6,0,0),
          strike=(0,0,0,-5,0,0))
    halo('light',(11,0,134),29,3,4,n=26)
    bezel((1,0,134),22,'ink',lit='eye',teeth=7)
    for s in LR:
        tag=lateral(s)
        # Each bell carries a separate rocking clapper on a braided tether.
        arm=joint('Bell crane'+tag,(-15,s*31,41),idle=(1,s*2,2*s),tell=(0,-9*s,-21*s),
              strike=(-4,s*7,12*s),opened=(10,s*14,16*s),surge=(0,-s*4,0),
              fold=(0,s*59,s*27,9,-s*13,-4),guard=flank(s)|CROWN)
        quill('shade',(-15,s*31,35),(-34,s*66,92),(-19,s*104,99),(-4,s*117,93),
           [14,11,7,4],[8,6,5,3],edge='trim',stripe='light')
        tube('joint',[(-5,s*34,43),(-12,s*52,88),(-19,s*87,105),(-4,s*115,91)],2.5)
        bezel((-1,s*117,94),10,'shell',lit='eye',teeth=5)
        z=94
        bell=joint('Diving bell'+tag,(-5,s*117,z),parent=arm,idle=(5,s*4,7*s),
               tell=(13,0,11*s),strike=(-25,0,-s*18),opened=(-11,0,-s*16),
               delay=.16 if s>0 else .04,rate=1.93)
        u=s*117
        truss((-5,u,95),(-5,u,80),3.7)
        horn('shell',[(-5,u,81),(-5,u,77),(-5,u,68),(-5,u,56),(-5,u,44),(-5,u,40)],
              [6,11,18,18,24,25],n=19,wall=.2,lip='bright')
        for rz,r in [(68,18),(51,21),(41,25)]:
            halo('trim' if rz!=51 else 'light',(-5,u,rz),r,2.3,2.6,'Z',n=19)
        for j in range(8):
            q=arcpoint((-5,u,65),18,j*45,'Z')
            d=(q-Vector((-5,u,65))).normalized()
            pin('glass',q,3,2,d,n=7)
            halo('bright',q+d,3.4,1,1,d,n=10)
        joint('Sounding weight'+tag,(-5,u,69),parent=bell,idle=(11,0,14*s),
              tell=(-21,s*9,-16*s),strike=(14,0,16*s),rate=3.63)
        rod('steel',(-5,u,66),(-5,u,31),2.5,n=8)
        pearl('plume',(-5,u,32),7,7,9,n=9)
        joint('Siphon cap'+tag,(0,0,0),socket=31 if s<0 else 37,idle=(0,0,s*4),
              tell=(0,0,s*29),strike=(0,0,-12*s),opened=(0,0,s*19))
        halo('shade',(1,0,0),24,8,23,n=24,edge='steel')
        halo('trim',(14,0,0),25,7,5,n=24)
        for a in range(0,360,60):
            stud(arcpoint((16,0,0),25,a),2.26,glow=(a%120==0))
            rod('ridge',arcpoint((-10,0,0),27,a),arcpoint((8,0,0),27,a),2.1,n=7)
        # Tail feelers carry a light organ at the end of two skin links.
        root=joint('Tail root'+tag,(-31,s*25,20),socket=13,idle=(5,5*s,s*6),tell=(12,8*s,0),
              strike=(-9,-s*13,0),opened=(-12,0,0),fold=(-31,-s*35,0,31,-s*30,4),guard=AFT|flank(s))
        q=cubic((-31,s*25,20),(-76,s*38,43),(-88,s*93,51),(-66,s*137,17),13)
        tube('joint',q,[8,5,3],n=10)
        for p in q[1::3]:pearl('trim',p,6,n=8,k=4)
        joint('Feeler'+tag,q[-1],parent=root,idle=(7,-s*9,6*s),tell=(-14,0,-12*s),strike=(8,0,14*s),delay=.22)
        curve('ridge',q[-1],(-42,s*165,-23),(-6,s*166,-34),(16,s*169,-10),3.5,1.5,n=8)
        pearl('light',(16,s*169,-10),5,6,7,n=10)
        halo('trim',(16,s*169,-10),7,1.5,4,n=12)
        joint('Pressure hose'+tag,(31,s*26,1),idle=(1,0,s*1.4))
        curve('steel',(37,s*22,29),(61,s*43,31),(46,s*46,-28),(17,s*16,-29),4.)
        curve('trim',(39,s*20,23),(58,s*33,13),(34,s*38,-21),(12,s*13,-27),2.1)
        bezel((44,s*30,-4),9,'glass',lit='light',n=15)

def bright_taxman():
    # Counterweighted clerical armor, split sun mask and two enormous
    # miniature treasury pans pitching independently on curved balances.
    joint('Aurum gorget',(12,0,54),idle=(1,0,0),tell=(-4,0,0),opened=(7,0,0))
    halo('shell',(28,0,45),24,8,15,n=24,edge='bright')
    for a in range(0,360,45):
        blade('trim',[arcpoint((37,0,45),21,a),arcpoint((38,0,45),27,a),arcpoint((29,0,45),34,a)],
          [1.5,3,1],[1,1.6,1],edge='bright')
    halo('light',(36,0,45),20,1.3,2.5,n=28)
    joint('Mint press',(-29,0,40))
    loft('shade',[(-33,0,13,13,24),(-25,0,18,21,30),(-28,0,65,18,32),
        (-22,0,91,15,19)],n=12,sq=.56,bands=['trim','shade','shell'])
    bezel((-46,0,47),22,'ridge',-X,'light',teeth=9)
    wheel=joint('Zenith crown',(-22,0,83),idle=(0,0,2),tell=(0,0,16),opened=(0,0,-8),
         guard=CROWN|AFT,fold=(25,0,0,12,0,-36))
    halo('shell',(-22,0,81),79,7,9,lo=-124,hi=124,n=52,edge='trim')
    for j in range(-9,10):
        a=13*j
        k=arcpoint((-19,0,81),77,a)
        end=arcpoint((-23,0,81),93+8*int(j%2==0),a)
        blade('plume' if j%2 else 'trim',[k,k.lerp(end,.44),end],
             [4,6,1.1],[3,4,.42],edge='bright')
        stud(k+X*2,1.99,glow=(j%2==0))
    joint('Lunar dial',(-22,0,81),parent=wheel,spin=(0,0,-9))
    halo('light',(-19,0,81),72,2,2,n=41)
    for a in range(0,360,45):bezel(arcpoint((-17,0,81),72,a),6,'shade',lit='eye',n=12)
    for s in LR:
        tag=lateral(s)
        joint('Divided visor'+tag,(17,s*19,91),idle=(0,-s*2,s*2),
             tell=(-10,-s*8,-s*5),strike=(8,0,s*8),
             opened=(9,-s*22,s*5,0,s*13,0),phase=(0,s*6,0))
        mask('shell',[(s*1,74),(s*1,116),(s*21,105),(s*31,88),(s*14,74)],38,13,'trim')
        mask('ink',[(s*2,84),(s*6,95),(s*24,94),(s*16,84)],46,3,'bright')
        rod('eye',(49,s*5,87),(49,s*19,92),1.9,1.2,n=8)
        quill('trim',(42,s*5,99),(38,s*14,113),(15,s*27,123),(-12,s*46,146),
           [2.3,6,7,.5],[2,3,2,1],edge='bright',stripe='light')
        for k in range(3):rod('steel',(44,s*4,75+k*2.9),(46,s*(11+k*3),77+k*2.9),.83,n=6)
        # The beam pivots at the shoulder. A knuckle joint keeps the
        # articulated chain and pan approximately vertical as it rises.
        balance=joint('Balance'+tag,(-2,s*44,80),idle=(2.5,s*.81,4.6*s),
              tell=(1,-s*12,-9*s),strike=(4,0,12*s),opened=(0,s*7,7*s),phase=(0,0,s*2),
              guard=flank(s)|CROWN,fold=(4,s*54,s*27,0,-s*12,17),delay=.11*int(s>0))
        q=cubic((-15,s*25,71),(-27,s*54,119),(-8,s*104,139),(7,s*131,99),13)
        blade('shade',q,[10,15,5,2],[7,8,5,2],edge='trim',stripe='bright')
        for p in q[2:-2:2]:
            halo('trim',p+X*7,5.3,2,3,n=10)
            pin('glass',p+X*9,3.2,1.6,n=8)
        bezel((4,s*43,90),13,'ridge',lit='eye',teeth=5)
        p=q[-1];u=s*131
        pan=joint('Weigh pan'+tag,p,parent=balance,idle=(4,0,-s*5),tell=(-4,0,s*9),strike=(-7,0,-s*17),
              opened=(0,0,-s*11),surge=(0,0,s*7),rate=2.69)
        bezel(p,7,'shell',lit='light',n=13)
        for a in range(0,360,120):
            v=arcpoint((7,u,42),22,a,'Z')
            rod('trim',p,v,1.1,n=6)
            for j in range(1,6):pearl('bright',lerp(p,v,j/6),1.6,n=6,k=4)
        loft('shell',[(7,u,30,4,4),(7,u,34,17,17),(7,u,39,23,23),(7,u,42,26,26)],
             n=19,bands=['shade','trim','plume'])
        halo('bright',(7,u,42),24,4,5,'Z',n=22)
        joint('Bullion'+tag,(7,u,40),parent=pan,tell=(0,0,0,0,0,8),strike=(0,0,s*4),opened=(0,0,0,0,0,6))
        for j in range(3):
            x,y,z=7+(j-1)*2,u+s*(3-j),46+8*j
            loft('trim',[(x,y,z-4,12-j,15-3*j),(x,y,z-3,13-j,16-3*j),(x,y,z+4,10-j,14-3*j)],
              n=8,sq=.45,bands=['bright','trim'])
            rod('light',(x+12-j,y-5,z),(x+12-j,y+5,z),1,n=6)
        joint('Ledger cuff'+tag,(6,0,-44),socket=slot(s))
        collar((6,0,-24),(8,0,-60),18,'shade')
        for y in (-6,4):
            blade('shell',[(25,y,-26),(29,y,-44),(27,y,-57),(22,y,-69)],
               [4,7,6,2.5],[3,4,4,2],edge='trim')
        bezel((8,s*17,-44),10,'ridge',Y*s,'light',teeth=4)
        joint('Burial strip'+tag,(16,s*26,15),idle=(1,s*3,s*2),tell=(8,0,-6*s),opened=(-5,0,4*s))
        for j in range(4):
            y=s*(20+4*j);z=11-13*j
            blade('banner' if j%2 else 'shade',[(18,y,z),(25,y,z-10),(20,y,z-19)],
               [13,15,9],[2,3,1.4],edge='trim')
            stud((29,y,z-9),2.3)
        joint('Sun greave'+tag,(12,0,-51),socket=slot(s,8))
        blade('shade',[(16,0,-37),(22,0,-49),(22,0,-64),(26,0,-74)],
           [10,14,13,8],[4,6,5,2],edge='trim')
        for j in range(4):rod('bright',(27,-8,-49-j*4),(27,8,-49-j*4),.77,n=6)

def hammer_choir():
    # The forge pipes form a three-note rank of percussion hammers.
    # Each valve cap, striker and hinged clamshell has a different cadence.
    joint('Organ chest',(-26,0,68))
    loft('shade',[(-39,0,11,17,37),(-35,0,22,24,56),(-34,0,73,23,62),
         (-38,0,103,17,54),(-41,0,126,10,38)],n=17,sq=.72,bands=['trim','shell','shade','steel'])
    for j in range(-3,4):
        y=14*j
        collar((-58,y,28),(-53,y,102-abs(j)*4),5.6,'steel')
        halo('light',(-56,y,39+5*abs(j)),5.9,2.7,7,'Z',n=12)
    joint('Grindstone mask',(18,0,85),idle=(1.8,0,0),tell=(-8,0,0),strike=(6,0,0),opened=(-18,0,0))
    loft('shade',[(23,0,69,10,16),(25,0,76,17,23),(20,0,92,22,29),
        (13,0,103,25,35),(7,0,112,19,29)],n=16,sq=.55,bands=['trim','ink','shell','ridge'])
    for s in LR:
        mask('joint',[(s*1,86),(s*2,96),(s*27,98),(s*17,84)],41,7,'trim')
        rod('eye',(47,s*4,88),(46,s*20,94),2.7,1.1)
        fang((42,s*18,86),(48,s*21,81),(48,s*18,71),(44,s*12,63),4,'bright')
    for j in range(-2,3):
        rod('light',(44,5*j,73),(45,5*j,81),1.4,1.1,n=7)
    for i in (-1,0,1):
        # Width follows pitch. Outer bells swing away from the eyes.
        tag=' Center' if i==0 else lateral(i)
        side=i if i else 1
        z=143 if i else 165
        y=89*i
        pipe=joint('Organ pipe'+tag,(-30,40*i,85),idle=(2,i,3*i),tell=(8,-i*11,-i*9),
             strike=(-23,i*6,3*i),surge=(-4,0,0),opened=(18,0,13*i),phase=(3,0,i*4),
             fold=(33,i*39,16*i,17,-i*18,-27),guard=CROWN|AFT|(flank(i) if i else 0),
             rate=1.72+.24*i,delay=(i+1)*.11)
        q=cubic((-32,40*i,85),(-38,71*i,100),(-36,y,z-35),(-16,y,z),12)
        tube('steel',q,[13,9,8,10],n=13)
        for j in (2,6,9):
            pin('trim',q[j],12,4,q[j+1]-q[j-1],n=12)
            pin('light',q[j],12.5,1.62,q[j+1]-q[j-1],n=12)
        weight=joint('Hammer'+tag,q[-1],parent=pipe,idle=(3,3*side,2*i),tell=(11,0,0),
            strike=(-24,0,0),opened=(9,14*i,0),delay=.12*(i+1))
        r=21 if i else 26
        collar((-41,y,z),(25,y,z),r,'shell','trim',n=17)
        pin('steel',(-36,y,z),r*.89,32,n=11)
        halo('ridge',(10,y,z),r+1,4,9,n=19)
        bezel((-55,y,z),r*.89,'ink',-X,'light',teeth=6)
        for a in range(0,360,45):
            rod('bright',arcpoint((-29,y,z),r,a),arcpoint((8,y,z),r,a),1.65,n=7)
        joint('Striker'+tag,(17,y,z),parent=weight,tell=(0,0,0,-6,0,0),strike=(0,0,0,18,0,0),
             opened=(0,0,0,7,0,0),delay=.12*(i+1))
        pin('joint',(24,y,z),r*.7,24,n=16)
        pin('steel',(36,y,z),r*1.02,11,end=r*.93,n=12)
        halo('light',(41,y,z),.8*r,2.4,2,n=20)
        pin('ink',(42,y,z),.66*r,3,n=12)
        for a in range(-2,3):
            d=.52*r-.06*r*abs(a)
            rod('trim',(45,y-d,z+a*4),(45,y+d,z+a*4),1.35,n=7)
    for s in LR:
        tag=lateral(s)
        # A resonator mounted outside each chimney. The bronze shell
        # leaves part of the native claws and drill head readable.
        bellow=joint('Resonator'+tag,(6,s*53,67),idle=(1,2*s,3*s),
            tell=(5,-s*7,-s*20),opened=(5,s*12,17*s),strike=(-5,0,20*s),
            fold=(0,s*54,s*21,0,-s*13,6),guard=flank(s))
        u=s*81
        truss((-13,s*44,70),(-8,u,79),11)
        bezel((7,u,77),24,'ridge',lit='light',n=20,teeth=7)
        halo('shade',(-3,u,77),24,6,25,n=26,edge='trim')
        for d in (-1,1):
            sub=tag+(' upper' if d==1 else ' lower')
            joint('Valve'+sub,(22,u,77+20*d),parent=bellow,tell=(22*d,0,0),strike=(-14*d,0,0),
               opened=(36*d,0,0),surge=(4*d,0,0),idle=(1.1*d,0,0),rate=2.3+.27*d)
            for j in range(-2,3):
                y=u+9*j
                z=77+(19-abs(j)*2)*d
                quill('shell' if j%2 else 'ridge',(21,u,77+26*d),(30,y,77+31*d),(41,y,z),(38,y,77+d*(6+abs(j))),
                    [2,5,6,2.7],[2,3.1,3.3,1.4],normal=(1,0,-.24*d),edge='trim',n=6)
        joint('Forearm jacket'+tag,(1,s*18,-34),socket=slot(s))
        collar((-33,s*23,-53),(17,s*23,-53),23,'shade')
        for y in (-1,1):
            pin('steel',(-13,23*s+8*y,-32),3,32)
        bezel((-34,s*23,-53),17,'shell',-X,'light',teeth=7)
        joint('Apron'+tag,(17,10*s,0),idle=(1,0,s*2),tell=(8,0,-s*4),opened=(-4,0,0))
        blade('shade',[(27,11*s,18),(32,14*s,5),(27,17*s,-11),(19,21*s,-38)],
              [8,15,12,4],[5,5,6,2],edge='trim',stripe='light')
        joint('Sabaton'+tag,(10,0,-42),socket=slot(s,8))
        collar((0,0,-45),(0,0,-62),19,'shell')
        blade('shade',[(14,0,-41),(22,0,-52),(25,0,-60),(27,0,-71)],
              [12,19,14,7],[4,6,5,3],edge='trim')
        bezel((23,0,-53),10,'shell',lit='light',n=13)

def blindneedle():
    # A silent dial surrounded by a whale's ribbed jaws. The long hands
    # rotate around a hole large enough to see the original dynamic core.
    joint('Night casement',(0,0,45))
    halo('ink',(-6,0,45),91,24,27,n=42,edge='trim')
    halo('shade',(-23,0,45),75,12,16,n=39,edge='steel')
    halo('trim',(8,0,45),86,2,1.8,lo=-68,hi=68,n=31)
    halo('ridge',(8,0,45),98,2,2.3,lo=-68,hi=68,n=31)
    for j in range(-8,9):
        a=j*8
        blade('plume' if j%2==0 else 'shade',[arcpoint((10,0,45),82,a),
             arcpoint((13,0,45),90,a),arcpoint((10,0,45),104,a+4)],
             [2.8,4.5,.39],[2,3,.5],edge='trim')
        stud(arcpoint((16,0,45),91,a),1.7,glow=j%2==0)
    for j in range(12):
        a=j*30
        q=arcpoint((-21,0,45),84,a)
        rod('trim',q,arcpoint((-27,0,45),60,a+7),3,2)
        bezel(arcpoint((-32,0,45),72,a),7,'shade',-X,'eye',n=11)
    joint('Blind dial',(29,0,45),spin=(0,0,-12),tell=(0,0,13,3,0,0),opened=(0,0,-14,-3,0,0))
    halo('shell',(39,0,45),31,11,15,n=36,edge='bright')
    halo('light',(47,0,45),27,2,2,n=34)
    for j in range(24):
        a=j*15
        rod('bright' if j%3 else 'light',arcpoint((48,0,45),30,a),arcpoint((48,0,45),35+5*(j%3==0),a),.88,1.7,n=6)
    joint('Screw compass',(45,0,45),spin=(0,0,17),tell=(0,0,51,6,0,0),strike=(0,0,-19,0,0,0),
          surge=(0,0,9),opened=(0,0,-25,-9,0,0),guard=FOLD,fold=(0,0,0,-12,0,0))
    for a in (0,180):
        p=arcpoint((52,0,45),28,a)
        q=arcpoint((58,0,45),82,a)
        blade('ridge',[p,lerp(p,q,.21),lerp(p,q,.52),q],[3,10,6,.61],[3,4,3,.9],edge='bright')
        for s in LR:
            tube('trim' if s==1 else 'light',[arcpoint((59+3*sin(j*.51),0,45),36+j*2.16,
                 a+12*s*sin(.53*j)*(1.-j/26)) for j in range(21)],1.1,n=6)
        bezel(lerp(p,q,.24)+X*4,4.3,'shade',lit='eye',n=9)
    for s in LR:
        tag=lateral(s)
        jaw=joint('Baleen spar'+tag,(4,s*87,44),idle=(2,2*s,2*s),tell=(8,-s*5,-17*s),
             strike=(-7,s*6,8*s),opened=(4,-s*4,-27*s),surge=(0,0,-s*5),
             guard=flank(s),fold=(0,21*s,13*s,-18,-s*11,9))
        q=cubic((4,s*87,44),(38,s*122,-15),(39,s*69,-74),(32,s*4,-76),15)
        blade('shell',q,[16,23,16,4],[11,14,9,2],edge='trim',stripe='ridge')
        tube('steel',q,[5,6,4,2],n=10)
        for p in q[2::3]:stud(p+X*12,2.6,glow=True)
        bezel((29,s*91,39),17,'glass',lit='eye',teeth=5)
        joint('Whale comb'+tag,(28,s*71,-34),parent=jaw,idle=(1,0,s*1),
              tell=(-22,0,-s*4),strike=(11,0,s*7),opened=(-12,s*6,0))
        for j in range(8):
            p=q[6+j]
            r=(p-Vector((4,0,45))).normalized()
            end=p-r*(34+14*sin(j*.56))+X*9
            fang(p,lerp(p,end,.34)+X*11,lerp(p,end,.67)+X*9,end,5.5,'tusk',9)
        # Folding black crown with pivoted lancets.
        arch=joint('Crest'+tag,(-15,s*24,128),idle=(1,s*1,s*2.2),
             tell=(5,-s*7,s*9),strike=(-6,s*3,-s*9),opened=(4,s*7,s*15),
             guard=CROWN|flank(s)|AFT,fold=(18,s*29,s*44,4,-s*6,-34))
        quill('shade',(-17,s*19,118),(-33,s*64,159),(-30,s*121,140),(-36,s*167,109),
              [11,17,12,1],[6,9,5,.84],edge='bright',stripe='light')
        for j in range(4):
            y=s*(17+20*j)
            finial=joint('Fold '+str(j)+tag,(-22,y,129),parent=arch,idle=(1,0,s*1.2),
                tell=(5,0,s*(j+1)*3),strike=(0,0,-s*14),
                opened=(-8,0,s*11),delay=.09*j)
            blade('shell' if j%2 else 'shade',[(-23,y,120),(-14,y+6*s,139),
                (-18,y+12*s,153),(-25,s*(41+28*j),197-j*13)],
                [8,13,12,.61],[4,6,5,.6],edge='trim',stripe='plume')
            stud((-9,y+6*s,139),2.3)
        joint('Base pin'+tag,(0,s*84,41),idle=(0,0,-s*2.4),tell=(0,0,s*6),opened=(0,0,s*11),
             guard=flank(s),fold=(0,s*29,0,-22,-s*24,0))
        halo('trim',(0,0,45),110,10,13,lo=51*s,hi=116*s,n=19,edge='bright')
        for a in (58,75,92,109):
            p=arcpoint((0,0,45),105,a*s)
            q=arcpoint((0,0,45),153,a*s+9*s)
            blade('plume',[p,lerp(p,q,.33),q],[8,12,.43],[4,6,.67],edge='trim',stripe='light')

def copper_asp():
    # Each skull keeps its existing emitter and a jaw tracking the neck.
    # The segmented cobra fans tense before the electrical discharge.
    joint('Heart clamp',(5,0,0),socket=11)
    halo('ink',(4,0,0),21,6,12,n=24,edge='trim')
    for a in range(0,360,60):
        halo('light',(11,0,0),20,2.6,1.8,lo=a,hi=a+34,n=6)
    for i,s in enumerate((-1,0,1)):
        tag=' Crown' if s==0 else lateral(s)
        face=joint('Frill'+tag,(0,0,19),socket=22+i*6,idle=(1,0,1.5*s),
          tell=(-7,0,-s*4),opened=(4,0,s*11),strike=(7,0,0),
          guard=CROWN,fold=(19,0,0,-4,0,-10))
        loft('shell',[(-3,0,11,21,26),(-5,0,17,29,33),
             (-7,0,27,24,29),(-19,0,34,14,18),(-31,0,42,7,6)],
             n=16,sq=.7,bands=['trim','shade','shell','plume'])
        quill('plume',(23,0,17),(14,0,34),(-15,0,37),(-38,s*7,55-7*abs(s)),
             [3,8,6,.7],[2,5,3,.6],normal='Z',edge='trim')
        for h in LR:
            blade('shade',[(28,0,13),(27,h*14,17),(17,h*25,15),(-5,h*34,26)],
                 [1.6,6,5,.71],[2,3,4,1],edge='trim',stripe='eye')
        joint('Fork'+tag,(19,0,-5),socket=23+i*6,idle=(2,0,0),tell=(-16,0,0),
              strike=(12,0,0),opened=(-23,0,0),delay=.04*i)
        blade('shell',[(16,-18,-3),(29,-12,-11),(30,0,-13),(29,12,-11),(16,18,-3)],
             [2.6,6,5,6,2.6],[3,4,4,4,3],normal='Z',edge='trim')
        for h in LR:
            y=h*17
            fang((24,y,-1),(36,y+h*4,-5),(38,y,-19),(30,y-h*6,-29),5.2,'tusk')
            curve('light',(31,0,-13),(37,0,-21),(47,0,-16),(53,h*6,-19),1.5,.39,n=6)
        for side in LR:
            if s and side!=s:continue
            joint('Cobra lobe'+tag+lateral(side),(-11,side*22,13),parent=face,idle=(1,0,side*3),
                tell=(7,0,side*22),strike=(-6,0,-side*21),opened=(0,0,side*24),phase=(0,0,side*4),
                guard=flank(side),fold=(0,side*44,side*3,4,-side*12,3))
            size=1 if s else .59
            for j in range(4):
                y=side*20;z=20-j*6
                quill('ridge' if j%2 else 'shade',(-11,y,z),(-22,y+side*27*size,z+13),
                      (-38,y+side*34*size,z+6),(-43,y+side*41*size,z+7-j*9),
                      [6,10,7,.33],[4,6,3,.5],edge='trim')
            bezel((-17,side*(22+21*size),14),8,'shade',lit='light',n=11)
    for s in LR:
        tag=lateral(s)
        boom=joint('Rattle arm'+tag,(-33,s*32,18),idle=(2,-s*4,s*3),tell=(7,0,-21*s),
             opened=(4,0,21*s),strike=(-7,s*8,17*s),delay=.15*int(s>0),
             guard=flank(s)|AFT,fold=(0,57*s,13*s,17,-s*14,4))
        q=cubic((-33,s*32,18),(-42,s*82,-38),(-19,s*125,-18),(2,s*115,10),12)
        tube('shade',q,[13,9,6],n=13)
        for j in range(2,11,2):
            axis_=q[j+1]-q[j-1]
            pin('trim',q[j],14-j*.3,9,axis_,end=12-j*.3,n=11)
            pin('light',q[j],14-j*.29,2,axis_,n=11)
        last=boom
        for j in range(3):
            y=s*(115+j*5);z=10+23*j
            last=joint('Coil '+str(j)+tag,(2,y,z),parent=last,idle=(1.7,s*1.7,s*5),
                tell=(3,s*3,s*7),strike=(-7,0,-s*11),opened=(0,0,s*12),delay=.07*j,rate=3.2+j*.24)
            r=17-2*j
            collar((2,y,z-2),(2,y+5*s,z+22),r*.66,'joint')
            helix=[(2+r*cos(a),y+(5*s*k/33)+r*sin(a),z+23*k/33) for k,a in
                    enumerate([tau*2*k/33 for k in range(34)])]
            tube('trim',helix,[4.3,3.9],n=7)
            halo('light',(2,y+2*s,z+11),r*.75,2.5,7,'Z',n=13)
            if j==2:
                pearl('plume',(2,y+5*s,z+25),9,n=12)
                fang((2,y+5*s,z+27),(4,y+12*s,z+35),(0,y+s*9,z+48),(-7,y,z+55),5.4,'bright')
        joint('Hand guard'+tag,(12,0,0),socket=41 if s<0 else 43)
        collar((0,0,0),(18,0,0),17,'shade')
        for j in range(-1,2):
            y=j*11.5
            fang((12,y,9),(26,y,14),(44,y,-2),(46,y,-21),5.7,'plume')
        bezel((11,s*16,0),7,'shade',Y*s,'light',n=12)
        joint('Neck cable'+tag,(-26,s*26,9),idle=(2,0,s*1.6))
        curve('steel',(-46,s*25,29),(-13,s*56,-1),(29,s*33,-34),(39,s*7,-8),5.4)
        curve('trim',(-52,s*24,26),(-18,s*57,-12),(21,s*41,-42),(42,s*5,-13),2.43)

def frost_marshal():
    # Lamellar dress uniform, glazed gorget and a seven-facet ice crest.
    joint('Gorget',(18,0,44),idle=(1,0,0),opened=(6,0,0))
    halo('shell',(26,0,45),26,10,18,n=25,edge='bright')
    halo('light',(36,0,45),22,2,2,n=28)
    for s in LR:
        blade('shade',[(27,0,13),(33,s*17,20),(28,s*35,38),(13,s*46,61)],
            [6,11,10,3],[5,6,4,1],edge='trim')
        for i in range(3):stud((37-i,s*(13+5*i),21+4*i),1.8)
    joint('Marshal helm',(0,0,85),idle=(1.7,3,0),tell=(-8,0,0),strike=(7,0,0),
          opened=(-12,0,0),surge=(-6,0,0))
    loft('shell',[(10,0,65,13,11),(9,0,76,23,21),(6,0,96,25,25),
         (1,0,108,23,29),(-9,0,115,18,23),(-14,0,120,11,17)],n=18,sq=.71,
         bands=['steel','ink','shade','trim','shell'])
    for s in LR:
        mask('steel',[(0,78),(0,88),(s*19,83),(s*12,68)],32,6,'trim')
        blade('plume',[(35,0,91),(35,s*13,95),(27,s*22,100),(9,s*35,109)],
           [3,6,5,.56],[2,3,3,1],edge='bright')
        rod('eye',(36,2*s,86),(34,s*18,92),2.2,1.26,n=9)
    mask('shade',[(0,70),(7,84),(0,101),(-7,84)],35,7,'bright')
    bezel((41,0,92),4,'shell',lit='light',n=10)
    crest=joint('Parade crest',(-12,0,109),idle=(1.7,0,1.2),tell=(-9,0,0),strike=(11,0,0),
          opened=(17,0,0),guard=CROWN|AFT,fold=(42,0,0,15,0,-23))
    halo('shade',(-10,0,91),37,9,29,lo=-85,hi=85,n=19,edge='trim')
    for j in range(-3,4):
        y=8*j
        blade('glass' if j%2 else 'plume',[(-8,y,111),(-6,y*1.26,127),
              (-23,y*1.52,139),(-34,y*2.32,186-abs(j)*14)],
              [4.1,8.7,7,.53],[4,7,9,.8],edge='bright')
        stud((3,y*1.26,129),2.1,glow=True)
    for s in LR:
        tag=lateral(s)
        epaulette=joint('Epaulette'+tag,(0,41*s,63),idle=(0,0,s*2),tell=(3,0,-s*13),
            strike=(-8,0,s*8),opened=(3,0,s*18),guard=flank(s),fold=(0,26*s,24*s,-6,-s*8,-8))
        y=59*s
        loft('shell',[(-4,y,55,23,22),(-3,y,60,29,28),(-5,y,71,27,31),
             (-11,y,83,18,26),(-21,y,89,8,15)],n=17,sq=.71,bands=['trim','shade','shell','ridge'])
        bezel((23,y,65),10,'shell',lit='light',teeth=5)
        for j in range(4):
            u=s*(44+j*12)
            blade('plume',[(9,u,76),(7,u+7*s,89),(-8,u+13*s,97),(-21,u+22*s,112-j*6)],
                  [6,9,8,.58],[4,7,5,.7],edge='bright')
        joint('Fringe'+tag,(14,y,56),parent=epaulette,idle=(2.7,0,-s*3),tell=(22,0,s*4),
            strike=(-12,0,-s*6),opened=(-5,0,s*4),delay=.17)
        for j in range(6):
            u=s*(40+j*8)
            curve('trim',(22,u,56),(28,u,45),(27,u,37),(23,u,29-j%2*4),1.8,1.1,n=7)
            pearl('glass',(23,u,27-j%2*4),2.5,2.2,3.6,n=7,k=4)
        # Long poleaxe with a pivot at the outside of the cape. The free
        # rear prong counter-sweeps as the blade releases.
        y=s*104
        pike=joint('Pike'+tag,(-13,y,14),idle=(2,0,2*s),tell=(-33,-s*12,7*s),
             strike=(-49,11*s,12*s),opened=(10,s*6,15*s),phase=(-6,0,s*2),
             guard=flank(s)|CROWN,fold=(27,s*12,-s*18,-15,-s*24,-7))
        truss((-14,y,-42),(-13,y,98),4.8)
        truss((-20,s*46,22),(-13,y,14),5)
        for j in (4,13,22):pin('trim',(-13,y,j),6,5,'Z',n=11)
        fang((-13,y,-39),(-13,y,-53),(-17,y,-67),(-19,y,-75),5,'steel')
        blade('glass',[(-13,y,85),(-9,y,105),(-9,y,114),(-18,y+15*s,173)],
             [6,17,14,.6],[6,9,8,1],edge='bright',stripe='light')
        bezel((-3,y,102),7,'shell',lit='eye',n=12)
        joint('Ice pick'+tag,(-12,y,99),parent=pike,tell=(0,0,s*32),strike=(0,0,-s*24),opened=(0,0,s*19))
        blade('plume',[(-12,y,99),(-14,y+s*17,100),(-19,y+s*28,114),(-26,y+s*42,130)],
              [4,8,5,.62],[3,5,2,.74],edge='trim')
        joint('Skirt'+tag,(-16,s*38,38),idle=(2,0,s*3),tell=(4,0,-s*8),opened=(0,0,s*8))
        for j in range(3):
            u=s*(43+24*j)
            quill('banner' if j!=1 else 'shade',(-18,u,56),(-29,u+s*6,10),
                (-40,u+s*4,-30),(-46,u-s*6,-73+j*8),
                [9,17,17,4],[3,6,5,1.4],edge='trim')
            stud((-21,u+s*3,22),2.2)
        joint('Gauntlet'+tag,(2,0,-34),socket=slot(s))
        collar((4,s*4,-9),(5,s*9,-51),14,'shade')
        for j in range(3):
            y=s*9+(j-1)*10
            blade('ridge',[(19,y,-22),(24,y,-39),(23,y,-56),(19,y,-71)],
                [5,6,5,.65],[3,4,4,1],edge='bright')
        joint('Officer boot'+tag,(9,0,-50),socket=slot(s,8))
        collar((0,0,-38),(0,0,-61),15,'shade')
        blade('shell',[(14,0,-23),(24,0,-41),(22,0,-59),(25,0,-73)],
              [6,14,12,7],[4,7,5,2],edge='trim')
        bezel((28,0,-41),7,'plume',lit='light',n=13)
        for j in range(3):rod('bright',(29,-8,-50-j*5),(29,8,-50-j*5),.99,n=6)

def penumbral():
    # A tilted planetarium. The two bright portals at the wing roots
    # belong to the native chassis and remain visible through the crescents.
    joint('Umbral core',(28,0,45),idle=(0,0,1.3),tell=(0,0,-9),opened=(0,0,18))
    halo('ink',(32,0,45),26,8,16,n=30,edge='trim')
    for j in range(8):
        a=j*45
        p=arcpoint((40,0,45),23,a)
        q=arcpoint((42,0,45),42,a+8)
        blade('ridge',[p,lerp(p,q,.4),q],[3,6,.45],[2,3.3,.6],edge='bright')
    for j in range(2):
        d=2*j-1
        orbit=joint('Arc orbit '+str(j),(0,0,45),spin=(0,0,d*(17+7*j)),
             tell=(d*9,0,d*37),strike=(-d*12,0,-d*18),opened=(0,d*9,d*21),
             guard=FOLD,fold=(0,0,0,-27,0,0))
        r=71+25*j
        for k in range(3):
            a=k*120+23*j
            halo('shade',(-8,0,45),r,7,11,lo=a+4,hi=a+103,n=21,edge='trim')
            halo('light',(-2,0,45),r,1.9,1.8,lo=a+9,hi=a+91,n=19)
            q=[arcpoint((-4,0,45),r+4+i*1.38,a+71+7*i) for i in range(10)]
            blade('plume' if k==0 else 'shade',q,[2,11,4,.67],[2,3,3,.61],edge='trim')
            stud(arcpoint((-1,0,45),r,a+101),2.5,glow=True)
    # Five splintered, discontinuous star points. Each carries its own
    # recoil and a trailing facet, with a deliberately missing sixth tip.
    for i,a in enumerate((-137,-66,0,63,132)):
        upper=abs(a)<70
        p=arcpoint((-21,0,45),60,a)
        u=arcpoint((0,0,0),1,a)
        tag=' '+str(i)
        s=-1 if a<0 else 1
        extent=108 if not a else 86 if upper else 78
        guard=(CROWN if upper else 0)|(flank(s) if a else 0)
        spear=joint('Black point'+tag,p,idle=(1,0,s*1.8),tell=(4,-s*5,-s*7),strike=(-7,s*12,s*8),
             opened=(11,s*8,s*13),phase=(0,0,s*3),delay=i*.058,
             guard=guard,fold=(25 if upper else 0,47*s if a else 0,14*s if upper else -s*9,
                0,-18*s if a else 0,-15 if upper else 24))
        q=[p,p+u*22-X*9,p+u*47-X*6,p+u*extent-X*24]
        blade('ink',q,[14,36,27,.69],[7,12,8,1],edge='ridge')
        blade('shade',[q[1]+X*9,q[2]+X*7,q[-1]+X],[11,16,.82],[4,5,1],edge='bright',stripe='light')
        joint('Fracture'+tag,q[1],parent=spear,tell=(10,0,s*14),strike=(-6,0,-s*11),opened=(4,0,s*24),
            idle=(0,1.6,s*2))
        v=Vector((0,u.z,-u.y))*s
        blade('plume',[q[1]+v*14,q[2]+v*18,q[-1]+v*28-u*9],[8,13,.48],[3,6,.71],edge='trim')
        bezel(q[1]+X*12,8,'shade',lit='eye',n=11)
    for s in LR:
        tag=lateral(s)
        # Both mirrored eclipse arms have a positive local span.
        cover=joint('Half moon'+tag,(0,57,11),socket=slot(s),idle=(3,0,s*2),
              tell=(6,0,-6),strike=(-9,0,11),opened=(4,0,18),guard=flank(s),fold=(0,31,7,-13,-24,5))
        blade('shade',[(8,8,13),(13,39,30),(16,73,42),(11,131,75)],
            [5,24,29,1.8],[5,8,7,1],edge='trim')
        blade('ink',[(12,45,-16),(16,74,2),(15,96,26),(13,117,61)],
             [5,22,19,1.3],[5,8,8,.88],edge='plume')
        bezel((23,74,26),13,'shell',lit='light',teeth=5)
        joint('Moon sickle'+tag,(8,70,9),parent=cover,idle=(0,0,2*s),tell=(0,0,23),
            strike=(0,0,-17),opened=(0,0,-24))
        quill('shade',(12,69,16),(16,122,17),(23,142,-12),(13,149,-54),
            [6,13,8,.47],[5,7,4,.81],edge='trim',stripe='eye')
        joint('Coronal drop'+tag,(0,0,-9),socket=slot(s,8),idle=(2,0,2*s),tell=(-7,0,-s*12))
        collar((0,0,-9),(1,0,-46),13,'shade')
        blade('shell',[(11,0,-26),(16,0,-37),(19,0,-53),(17,0,-94)],
             [6,16,8,.71],[4,7,6,.73],edge='trim',stripe='light')

def iron_archivist():
    # Heavy scroll mechanism and shelves on telescoping crossbeams.
    # The metal pages fan independently as each salvo winds up.
    joint('Book spine',(-27,0,45))
    loft('shade',[(-39,0,4,14,34),(-43,0,15,19,45),(-39,0,76,21,47),
        (-31,0,98,14,37)],n=14,sq=.52,bands=['trim','banner','shell'])
    for j in range(5):
        z=18+j*16
        rod('bright',(-60,-39,z),(-60,39,z),2.8,n=8)
        for s in LR:stud((-62,s*25,z+4),2,-X)
    bezel((-63,0,50),16,'shade',-X,'light',n=19,teeth=6)
    joint('Reading visor',(19,0,85),idle=(2.2,1.5,0),tell=(-11,0,0),strike=(7,0,0),opened=(-14,0,0))
    loft('shell',[(23,0,62,11,21),(24,0,75,16,32),(21,0,90,22,37),
       (13,0,102,21,31),(5,0,112,16,27)],n=16,sq=.54,bands=['ink','shade','shell','trim'])
    mask('ink',[(-23,86),(-28,95),(-21,98),(21,98),(28,95),(23,86),(0,80)],44,4,'trim')
    for s in LR:
        rod('eye',(48,0,85),(48,s*21,91),2.61,1.17)
        mask('steel',[(s*3,77),(s*22,84),(s*17,71),(s*6,68)],41,5,'trim')
        blade('ridge',[(47,0,93),(43,s*21,98),(32,s*37,101),(11,s*53,113)],
           [4,6,5,.72],[2,3,4,1],edge='bright')
    mask('trim',[(0,72),(8,87),(0,101),(-8,87)],47,6,'bright')
    joint('Seal of office',(0,0,94),tell=(-8,0,0),opened=(17,0,0),guard=CROWN,fold=(26,0,0,-3,0,-27))
    for j in range(-3,4):
        y=10*j;z=147-7*abs(j)
        collar((-1,y,99),(-14,y,z),6,'shade')
        pin('plume',(-14,y,z),5,3,'Z')
        blade('bright',[(3,y,108),(1,y,121),(-7,y,z+9)],
             [3,5,.48],[3,3,.84],edge='trim')
    joint('Book clasp',(27,0,45))
    halo('shade',(27,0,45),22.5,5,12,n=23,edge='trim')
    for s in LR:
        tag=lateral(s)
        shelf=joint('Library'+tag,(-3,48*s,73),idle=(1,0,s*1.7),tell=(-5,-s*8,-s*12),
              strike=(13,s*4,s*8),opened=(18,s*12,s*17),phase=(0,0,-s*4),
              guard=flank(s)|CROWN,fold=(22,s*51,s*27,-7,-s*17,-5))
        y=s*77
        truss((-14,s*26,52),(-19,y,74),9)
        truss((-18,s*39,33),(-24,y,60),5)
        tab('shade',[(-45,s*49),(19,s*47),(22,s*109),(-43,s*112)],72,11,'trim')
        for j in range(5):
            u=s*(52+j*12)
            end=125-6*j
            book=joint('Folio '+str(j)+tag,(-7,u,74),parent=shelf,idle=(.7*j,0,s*1),
                tell=(3*j,0,s*(4+j*7)),opened=(-3*j,0,s*(27+j*4)),
                strike=(-8,s*3,-s*12),delay=j*.079)
            fin('banner' if j%2 else 'shell',[(-37,75),(15,75),(13,end),(-36,end+4)],u,11.3,'bright',0.)
            fin('tusk',[(-33,78),(13,78),(9,end-3),(-32,end)],u,11.67,'trim',0.)
            collar((15,u,78),(11,u,end),5.7,'shade')
            for z in (82,end-5):pin('bright',(15 if z==82 else 11,u,z),6.2,2.3,'Z',n=9)
            stud((19,u,(end+76)/2),2.1,glow=(j%2==0))
        # Ink reservoir with a rolled ribbon bearing three locking stamps.
        joint('Ink pot'+tag,(-24,s*92,64),parent=shelf,idle=(6,0,s*4),tell=(9,0,s*9),strike=(-11,0,0))
        collar((-24,s*92,61),(-24,s*92,24),14,'shell')
        bezel((-8,s*92,43),9,'glass',lit='light',teeth=4)
        curve('joint',(-34,s*95,35),(-57,s*114,28),(-58,s*121,11),(-44,s*117,4),2.6,n=7)
        blade('banner',[(-21,s*94,28),(-20,s*102,15),(-12,s*107,-4),(-27,s*124,-39)],
              [6,11,11,2],[3,5,4,1],edge='trim')
        joint('Brass arm binding'+tag,(0,s*19,-42),socket=slot(s))
        for h in (-1,1):
            side=22*s+h*15
            blade('shell',[(47,side,6),(55,side,-12),(62,side,-65),(54,side,-84)],
               [4,6,6,2],[3,5,5,2],edge='trim')
            for j in range(4):stud((63,side,-23-j*15),2.5,glow=j==1)
        for z in (-7,-41,-75):
            rod('trim',(61,7*s,z),(61,37*s,z),2.2,n=8)
        joint('Index plate'+tag,(10,0,-42),socket=slot(s,8))
        collar((0,0,-38),(2,0,-62),16,'shade')
        blade('shade',[(17,0,-34),(23,0,-48),(21,0,-60),(28,0,-70)],
             [9,15,12,8],[4,6,5,2],edge='trim')
        for j in range(4):rod('plume',(29,-9,-47-j*5),(29,8,-47-j*5),1.23,n=6)

def salt_diver():
    # The stock carapace is a moving pair of doors. Keep every upper
    # face plate on its own door so the native break exposes the core.
    joint('Keel grille',(52,0,-24),idle=(1,0,0),tell=(-5,0,0),opened=(8,0,0))
    loft('shade',[(58,0,-64,9,13),(51,0,-58,21,23),(49,0,-30,26,24),
          (52,0,-6,21,26),(49,0,7,14,20)],n=14,sq=.66,bands=['trim','joint','shade','shell'])
    for j in range(6):rod('trim',(76,-19,-13-j*6),(76,19,-13-j*6),2,n=8)
    bezel((74,0,-48),9,'ink',lit='light',teeth=5)
    joint('Dorsal tank',(-39,0,53),idle=(1,0,0),tell=(7,0,0),opened=(-9,0,0),
          fold=(24,0,0,6,0,-25),guard=CROWN|AFT)
    collar((-38,0,14),(-45,0,122),31,'shade',n=19)
    pearl('shell',(-45,0,120),29,29,14,n=17)
    for s in LR:
        q=cubic((-47,s*15,127),(-75,s*27,155),(-91,s*54,119),(-47,s*77,86),11)
        tube('joint',q,[5.5,4],n=9)
        for i in (2,4,6,8):pin('trim',q[i],6,4,q[i+1]-q[i-1],n=11)
    for s in LR:
        tag=lateral(s)
        joint('Shutter'+tag,(91,4,26),socket=slot(s))
        loft('shell',[(52,9,48,25,23),(88,11,44,27,29),(110,7,35,27,34),
            (119,3,26,24,27),(123,0,16,19,19)],'X',n=15,sq=.77,
            bands=['steel','shell','shade','trim'])
        # One side of a split elliptical glass. A thick sloping eyebrow
        # preserves the old expression as the brass grille parts.
        mask('ink',[(-14,15),(-18,39),(-6,43),(23,34),(24,18),(4,10)],124,8,'steel')
        rod('eye',(129,-12,22),(129,17,31),3,2.1)
        for j in range(3):rod('trim',(130,-9+10*j,16),(130,-8+10*j,39),.92,n=6)
        blade('ridge',[(129,-17,38),(129,5,44),(124,23,47),(109,37,57)],
             [4,7,6,.48],[3,5,4,.87],edge='bright')
        for i,p in enumerate([(97,18,67),(79,6,71),(92,-7,68),(76,24,66)]):
            horn('tusk',[p,v(p)+Z*6,v(p)+Z*(12+i)], [7,5.2,6],n=9,wall=.26,lip='trim')
        # Three scalloped tanks with open-lipped barnacle growths.
        mast=joint('Tank brace'+tag,(-18,s*43,49),idle=(0,0,s*2),tell=(0,0,-s*14),
            strike=(5,0,s*5),opened=(7,0,s*11),phase=(0,0,-s*4),
            fold=(25,s*18,-s*6,11,-s*18,-14),guard=flank(s)|CROWN|AFT)
        truss((-17,s*32,48),(-22,s*86,58),8)
        for j in range(3):
            x=-41+j*22
            y=s*(61+12*(j%2))
            h=121-j*12
            collar((x,y,22),(x-7,y,h),13,'shell' if j!=1 else 'steel',n=14)
            pearl('trim',(x-7,y,h),12,12,7,n=12,k=5)
            pin('light',(x-7,y,h+5),7,5,'Z',n=10)
            for k in range(2):
                z=42+j*4+21*k
                p=Vector((x,y,z))
                horn('steel',[p,p+Y*s*14,p+Y*s*20],[9,5,6],n=9,lip='tusk')
                halo('trim',p,13,3,3,'Z',n=14)
            if j==2:bezel((x+11,y,63),10,'glass',lit='light',teeth=6)
        # A pick raised high like an anchor, carried outboard.
        y=s*98
        hinge=joint('Anchor'+tag,(24,y,23),idle=(3,0,s*2),tell=(-46,0,-s*11),
              strike=(36,0,s*24),opened=(10,0,s*33),
              guard=flank(s)|CROWN,fold=(12,0,-s*17,-21,-s*23,-14),rate=2.13)
        truss((5,s*39,34),(24,y,23),7)
        truss((24,y,-11),(24,y,87),5)
        bezel((34,y,23),11,'shade',lit='eye',n=14,teeth=5)
        halo('trim',(24,y,-21),11,5,7,n=20)
        joint('Flukes'+tag,(24,y,78),parent=hinge,idle=(0,0,s*4),tell=(0,0,s*25),strike=(0,0,-s*8))
        for d in LR:
            quill('steel',(24,y,78),(28,y+d*17,99),(30,y+d*43,89),(28,y+d*46,53),
                 [7,12,9,1],[5,9,5,.85],edge='trim',stripe='ridge')
            blade('trim',[(27,y+d*43,78),(30,y+d*44,60),(30,y+d*36,39)],
                 [5,10,.45],[4,7,.89],edge='bright')
        joint('Wheel skull'+tag,(0,34,0),socket=slot(s,8))
        halo('shade',(0,35,0),38,11,12,'Y',n=27,edge='trim')
        bezel((0,39,0),21,'ridge',Y,'light',teeth=6)
        for j in range(6):
            p=arcpoint((0,43,0),36,60*j,'Y')
            blade('steel',[(0,44,0),lerp((0,44,0),p,.67),p],
                [4,7,4],[3,4,2],normal='Y',edge='trim')

def white_squall():
    # The turbines keep their clockwise roll. The outer sails grip the
    # stable chassis instead so a charge reads even as the hub accelerates.
    joint('Squall bezel',(0,0,0),socket=2)
    halo('shade',(8,0,0),25,6,12,n=26,edge='trim')
    for k in range(6):
        halo('light',(16,0,0),25,3,2,lo=k*60,hi=k*60+44,n=8)
    for j in range(3):
        cowl=joint('Fan scoop '+str(j),(43,72,38),socket=10+j,idle=(1.5,0,1),
               tell=(3,4,6),strike=(-7,0,-4),opened=(4,0,8))
        quill('shell',(38,15,16),(49,36,-8),(46,76,-12),(29,111,26),
              [4,16,19,5],[4,6,6,4],edge='trim',stripe='light')
        quill('shade',(27,102,4),(53,119,36),(52,82,77),(24,42,93),
              [7,15,9,1],[3,7,6,.83],edge='plume')
        for h in range(3):
            k=12*h
            blade('plume',[(38,92-k,44+k),(35,101-k,50+k),(19,107-k,66+k)],
                 [5,10,.5],[4,6,.75],edge='bright')
        joint('Governor '+str(j),(59,80,9),parent=cowl,spin=(0,0,-38),
            tell=(0,0,0,6,0,0),opened=(0,0,0,-8,0,0))
        halo('trim',(64,80,9),20,4,9,n=23,edge='bright')
        for i in range(6):stud(arcpoint((69,80,9),20,60*i),2.36,glow=(i%2==0))
    joint('Turbine mast',(-44,0,45),spin=(0,0,8))
    halo('steel',(-54,0,45),95,12,12,n=48,edge='trim')
    for j in range(9):
        a=40*j
        q=arcpoint((-56,0,45),96,a)
        bezel(q-X*7,10,'ink',-X,'light',teeth=5)
    for s in LR:
        tag=lateral(s)
        base=joint('Snow kite'+tag,(-44,s*63,74),idle=(1,3*s,s*4),tell=(6,-s*12,-s*11),
            strike=(-8,0,s*21),opened=(8,s*7,s*22),surge=(-4,0,s*4),
            fold=(0,s*66,s*15,24,-s*25,0),guard=flank(s)|AFT)
        A=(-38,63*s,76);B=(-31,181*s,145);C=(-4,142*s,76);D=(-24,171*s,-5);E=(-41,74*s,50)
        for j,(p,q) in enumerate(((A,B),(B,C),(C,D),(D,E),(E,A),(A,C),(E,C))):
            rod('steel' if j%2 else 'bright',p,q,2.3,1.5)
            if j<4:stud(p,3.1,glow=True)
        upper=cubic(A,(-29,99*s,103),(-34,164*s,118),B,9)
        lower=cubic(E,(-27,97*s,68),(-12,131*s,72),C,9)
        sail('banner',upper,lower,2.65,tension=6.,rib='trim')
        low=cubic((-42,81*s,41),(-41,111*s,23),(-21,152*s,18),D,9)
        sail('shell',lower,low,2.6,tension=3,edge='steel',rib='plume')
        for j in (2,4,6,8):
            a,b,c=upper[j],lower[j],low[j]
            tube('ridge',[a+X*2,lerp(a,b,.5)+X*7,b+X*2,lerp(b,c,.5)+X*4,c+X*2],1.5,n=7)
        bezel(C,9,'glass',lit='eye',teeth=6)
        joint('Streamers'+tag,D,parent=base,idle=(6,0,s*5),tell=(21,0,-s*12),opened=(-7,0,s*6),
             strike=(0,0,s*18),rate=3.2)
        for j in (0,1):
            q=cubic(D,(-29,s*(193-j*14),-17),(-56,s*(134+j*9),-31),(-83,s*(164-j*16),-61-j*12),11)
            blade('ridge' if j else 'plume',q,[2,6,4,.45],[1.5,2,2,.49],edge='bright')
        peak=joint('Weather vane'+tag,(-41,s*17,131),idle=(0,0,1.3*s),tell=(13,0,19*s),
              strike=(-14,0,-s*13),opened=(8,0,s*17),surge=(0,0,-s*5),
              guard=CROWN,fold=(35,0,29*s,9,0,-33))
        for j in range(3):
            y=s*(17+14*j)
            quill('shell' if j==0 else 'plume',(-43,y,114),(-47,y,143),(-45,y+s*8,181),
                (-56,s*(9+30*j),224-18*j),[7,17,11,.58],[7,8,6,.71],edge='trim',stripe='light')
        bezel((-31,s*27,153),11,'shade',lit='eye',teeth=7)
        joint('Keel vane'+tag,(-29,s*32,-33),idle=(2,0,s*2),tell=(6,0,s*15),strike=(-9,0,-s*9),
            opened=(2,0,s*21),guard=AFT,fold=(5,0,-s*17,12,0,37))
        quill('shade',(-33,s*34,-27),(-39,s*68,-58),(-24,s*32,-81),(-36,s*19,-92),
              [11,22,10,.55],[5,7,5,.61],edge='trim',stripe='light')

def red_astrolabe():
    # Ember prominences are articulated separately around the eye. The
    # engraved brass sight ring and sighting guns retain their own axes.
    joint('Equatorial limb',(0,0,0),socket=14)
    halo('shell',(13,0,0),75,9,12,n=52,edge='trim')
    halo('light',(20,0,0),72,2.6,2.2,n=51)
    for j in range(36):
        a=j*10
        pin('bright',arcpoint((20,0,0),76,a),1.76 if j%3==0 else .88,2.84,n=7)
    joint('Reticle',(0,0,0),socket=2,spin=(0,0,-9))
    halo('shade',(26,0,0),33,6,11,n=34,edge='steel')
    for a in (0,90,180,270):
        blade('trim',[arcpoint((35,0,0),28,a),arcpoint((37,0,0),33,a),arcpoint((34,0,0),40,a+5)],
           [2.4,4.7,.52],[2,3,.67],edge='bright',stripe='eye')
    joint('Heliostat',(-39,0,47),idle=(0,0,1.4),tell=(-7,0,0),opened=(11,0,0))
    loft('shade',[(-94,0,44,24,24),(-87,0,44,46,46),(-70,0,44,55,55),(-46,0,44,47,47)],
          'X',n=24,bands=['trim','shell','steel'])
    bezel((-95,0,44),30,'shade',-X,'light',n=24,teeth=12)
    for i,a in enumerate(range(-118,119,17)):
        s=-1 if a<0 else 1
        r=80 if i%2==0 else 76
        p=arcpoint((-13,0,55),r,a)
        d=arcpoint(O,1,a)
        n=Vector((0,d.z,-d.y))
        reach=(61 if i%2==0 else 47)*(1 if abs(a)<84 else .78)
        # Split curves give the red shell and the yellow-hot lip separate
        # profiles. They retract in sequence as the brass horizon folds.
        key=joint('Prominence '+str(i),p,idle=(1.7,0,3*s),tell=(-4,0,s*8),strike=(7,-s*6,-s*9),
           opened=(12,s*4,s*8),surge=(0,0,s*4),phase=(0,0,s*3),delay=.019*i,rate=2.+.073*i,
           guard=(CROWN if abs(a)<72 else 0)|(flank(s) if abs(a)>20 else 0),
           fold=(14,s*23 if abs(a)>35 else 0,6*s,-9,-s*17 if abs(a)>22 else 0,-26 if abs(a)<66 else 0))
        pts=[p,p+d*reach*.35+n*8+X*3,p+d*reach*.71+n*2,p+d*reach+n*16-X*12]
        blade('shell' if i%2 else 'ridge',pts,[8,17,9,.65],[5,10,7,.61],edge='trim',stripe='light')
        blade('plume',[p+n*3+X*6,p+d*reach*.41+n*12+X*7,p+d*reach*.69+n*19+X*12],
             [4,7,.48],[2,4,.81],edge='bright')
        stud(p+d*14+n*6+X*12,2.7,glow=i%3==0)
    for s in LR:
        tag=lateral(s)
        boom=joint('Sextant'+tag,(-10,s*79,30),idle=(2,0,s*2),tell=(-4,-s*8,-s*7),
            opened=(0,s*7,s*23),strike=(5,s*7,6*s),
            guard=flank(s)|AFT,fold=(0,s*37,s*12,19,-s*18,0))
        truss((-11,s*68,16),(-28,s*148,63),6.6)
        halo('trim',(-28,s*104,47),52,8,11,lo=-5*s,hi=125*s,n=27,edge='bright')
        for j in range(10):
            a=j*12*s
            rod('steel',arcpoint((-21,s*104,47),47,a),arcpoint((-21,s*104,47),56 if j%2 else 61,a),1.1,n=6)
        y=142*s
        joint('Survey scope'+tag,(-22,y,70),parent=boom,idle=(4,s*3,0),
            tell=(-18,-s*7,0),opened=(-23,s*8,0),strike=(8,0,0))
        collar((-61,y,72),(19,y,72),12,'shade')
        horn('shell',[(16,y,72),(25,y,72),(34,y,72)],[11,14,19],n=16)
        bezel((29,y,72),13,'ink',lit='eye',teeth=5)
        joint('Sun cannon'+tag,(45,0,0),socket=slot(s),tell=(0,0,9*s),strike=(0,0,-6*s,-7,0,0))
        halo('shade',(36,0,0),24,9,41,n=24,edge='steel')
        halo('ridge',(64,0,0),21,9,14,n=21,edge='trim')
        for a in range(0,360,60):
            q=arcpoint((71,0,0),23,a)
            fang(q,q+X*9,q+X*24,q+X*41+arcpoint(O,8,a+12),4,'trim')
            rod('light',q-X*24,q-X*8,1.72,n=6)
        joint('Ash shield'+tag,(0,0,-18),socket=slot(s,8))
        blade('shell',[(16,0,-2),(22,0,-17),(20,0,-30),(14,0,-42)],
          [9,17,16,2.6],[4,7,5,2],edge='trim')
        bezel((26,0,-21),9,'ink',lit='light',n=14)

def still_singer():
    # The three original moving bells retain open mouths. Only the upper
    # rim and hanger are clothed, with black resonance forks on the flanks.
    joint('Silence crest',(0,0,73),socket=14,idle=(1.3,0,2),tell=(-7,0,0),strike=(6,0,0),
          opened=(12,0,0),fold=(27,0,0,0,0,-51),guard=CROWN)
    loft('shade',[(0,0,59,38,39),(0,0,88,47,55),(-9,0,118,39,52),
         (-14,0,153,23,31),(-19,0,178,8,11)],n=18,sq=.74,bands=['steel','shell','shade','trim'])
    for s in LR:
        blade('ridge',[(29,0,114),(28,s*32,134),(11,s*54,162),(-37,s*74,215)],
             [9,21,13,1],[7,11,6,1],edge='bright',stripe='light')
        rod('eye',(41,s*4,112),(36,s*33,123),5,2.3,n=10)
    joint('Belfry mantle',(-44,0,15))
    loft('shade',[(-62,0,-49,68,95),(-67,0,-21,87,121),(-61,0,38,78,120),(-21,0,86,44,84)],
         n=18,sq=.83,bands=['trim','shell','shade'])
    bezel((-151,0,6),58,'ink',-X,'light',n=27,teeth=12)
    for i in range(3):
        bell=joint('Mute bell '+str(i),(0,0,-11),socket=10+i,idle=(0,i,1.3),
                   tell=(-3,0,4),strike=(6,0,-7),delay=.12*i)
        loft('shell',[(0,0,-36,48,48),(0,0,-30,51,51),(0,0,-19,42,42),
           (0,0,-9,19,19),(0,0,7,11,11)],n=18,bands=['trim','shade','shell','steel'])
        halo('light',(0,0,-28),51,4,3.3,'Z',n=22)
        joint('Bell thorns '+str(i),(0,0,-24),parent=bell,spin=(0,13*(i-1),0),
           tell=(0,26,0),opened=(0,-23,0))
        for k in range(5):
            a=k*72
            p=arcpoint((0,0,-24),41,a,'Z')
            d=arcpoint(O,1,a,'Z')
            blade('plume',[p,p+d*11+Z*7,p+d*14+Z*21,p+d*31+Z*39],
                 [7,13,9,.87],[6,9,7,1],normal=d,edge='trim')
    for s in LR:
        tag=lateral(s)
        # Two articulated, ribbed membranes with a pronounced bat elbow.
        base=joint('Cowl'+tag,(-72,s*93,47),idle=(2,3*s,4*s),tell=(8,-8*s,-17*s),
              strike=(-9,s*14,23*s),opened=(7,s*11,s*25),phase=(0,0,-s*4),
              fold=(16,s*51,s*29,36,-s*31,-21),guard=flank(s)|AFT|CROWN)
        root=(-72,s*93,47)
        elbow=(-79,s*193,225)
        main=cubic(root,(-153,s*106,166),(-107,s*156,196),elbow,13)
        blade('shell',main,[25,32,23,10],[12,17,15,5],edge='trim',stripe='ridge')
        end=(-119,s*115,21)
        for j in range(3):
            u=j/3
            p=lerp(root,elbow,u)
            q=lerp(root,elbow,(j+1)/3)
            a=cubic(p,p+Y*s*26-Z*66,q-X*6-Z*93,q,8)
            b=cubic(p+Z*25,p+Y*s*9-Z*16,q-Z*29,q+Z*17,8)
            sail('banner',a,b,4.5,tension=6.,rib='trim')
        wing=joint('Patagium'+tag,elbow,parent=base,idle=(-3,0,4*s),
              tell=(-6,0,-s*15),strike=(9,0,s*28),opened=(4,0,s*27),delay=.14)
        edge=cubic(elbow,(-63,s*248,251),(-52,s*330,204),(-88,s*361,120),12)
        blade('shade',edge,[12,26,15,1.4],[9,14,9,1],edge='trim',stripe='light')
        for j in range(4):
            p=edge[j*3];q=edge[j*3+3]
            a=Vector((-87,s*(166+45*j),69+8*j))
            b=Vector((-84,s*(211+45*j),77+8*j))
            upper=cubic(p,p+Y*13*s,q-Y*8*s,q,7)
            lower=cubic(a,a+Z*46,b+Z*46,b,7)
            sail('shade' if j%2 else 'banner',upper,lower,5.4,tension=11.,rib='steel')
            blade('ridge',[p,lerp(p,a,.24),lerp(p,a,.84),a-Z*9],[7,13,6,.83],[5,9,4,1],edge='trim')
        bezel(elbow,24,'shade',lit='eye',n=21,teeth=6)
        # A twelve-tooth tuning fork holds a pendulum at its base.
        y=242*s
        fork=joint('Mute fork'+tag,(20,s*123,16),idle=(0,-s*2,s*1.8),tell=(-19,0,-s*13),
             strike=(8,0,s*13),opened=(9,0,s*21),surge=(0,0,-s*4),
             guard=flank(s)|CROWN,fold=(14,s*51,s*26,-26,-s*45,12))
        truss((20,s*121,16),(25,y,21),14)
        for d in LR:
            q=[(24,y,21),(26,y+d*22,36),(31,y+d*29,65),(34,y+d*29,165),(38,y+d*27,184)]
            blade('steel',q,[13,16,13,10,6],[9,14,11,10,7],edge='trim',stripe='light')
            for j in range(6):
                rod('plume',(46,y+d*24,77+13*j),(46,y+d*34,77+13*j),2.1,n=7)
        bezel((36,y,24),20,'glass',lit='eye',teeth=6)
        joint('Mute pendulum'+tag,(25,y,14),parent=fork,idle=(5,0,s*13),tell=(-7,0,s*17),
              strike=(12,0,-s*26),opened=(0,0,-s*17),rate=2.97)
        truss((25,y,13),(25,y,-75),5.4)
        pearl('glass',(25,y,-82),17,17,26,n=12)
        halo('trim',(25,y,-82),25,7,12,n=19)
        joint('Hammer sleeve'+tag,(61,0,0),socket=slot(s),tell=(0,0,s*6),strike=(0,0,-s*9))
        collar((25,0,0),(105,0,0),24,'shade')
        halo('ridge',(79,0,0),28,9,29,n=16,edge='trim')
        for a in range(0,360,60):
            p=arcpoint((78,0,0),33,a)
            quill('plume',p,p+X*28,p+X*54,p+X*82+arcpoint(O,12,a+13),
               [7,10,6,.78],[4,6,4,.87],normal=arcpoint(O,1,a),edge='trim',n=6)

def thunderbloom():
    # Every live petal carries one rail in its own local coordinates. The
    # turret eye, breakable bud center and actual whipping tip stay clear.
    joint('Condenser case',(-57,0,75))
    loft('shade',[(-108,0,-53,51,98),(-117,0,-7,76,147),(-112,0,61,92,164),
          (-97,0,151,78,133),(-67,0,191,43,79)],n=22,bands=['joint','shade','shell','trim'])
    bezel((-196,0,60),61,'glass',-X,'light',teeth=12)
    for j in range(6):
        tag=' '+str(j)
        spine=joint('Petal rail'+tag,(24,0,21),socket=10+j,idle=(2.3,1,1.6),
             tell=(11,0,5),strike=(-12,0,-7),opened=(9,0,-8),surge=(7,0,0),delay=.04*j,
             guard=FOLD,fold=(-8,0,0,-16,0,-16))
        q=cubic((-9,0,18),(31,0,73),(65,0,38),(119,0,2),11)
        blade('shell',q,[8,29,21,1.4],[7,13,9,2],normal=(.4,0,1),edge='trim',stripe='light')
        for s in LR:
            fang((9,s*21,25),(19,s*41,76),(36,s*36,93),(60,s*21,107),10,'plume')
        # Each spar resembles a split tuning tongue, with a tiny emitter
        # bulb hanging in the gap.
        joint('Lightning rod'+tag,(27,0,50),parent=spine,idle=(2,3,0),
            tell=(26,0,0),strike=(-18,0,0),opened=(-21,0,0),delay=j*.06)
        tube('steel',[(21,0,39),(36,0,78),(67,0,97),(85,0,124)],
            [9,7,5,4],n=10,bands=['trim','steel','trim'])
        pearl('eye',(85,0,125),10,n=12)
        halo('trim',(85,0,125),14,4,6,n=15)
    for j in range(6):
        a=60*j+30
        d=arcpoint(O,1,a)
        p=arcpoint((-36,0,65),122,a)
        h=arcpoint(O,1,a+90)
        side=-1 if d.y<0 else 1
        cull=flank(side)|(CROWN if d.z>0 else AFT)
        petal=joint('Stamen '+str(j),p,idle=(1.8,0,side*4),tell=(5,-side*12,-side*7),
             strike=(-7,side*12,side*13),opened=(8,0,side*14),surge=(1,0,side*7),delay=j*.04,
             guard=cull,fold=(17,side*26,side*4,35,-side*38,-32 if d.z>0 else 36))
        length=147 if d.z>-.1 else 107
        q=cubic(p,p+d*61+h*44-X*61,p+d*104+h*41-X*94,p+d*length+h*54-X*34,13)
        blade('shell',q,[13,32,20,2],[7,15,11,2],edge='trim',stripe='ridge')
        blade('plume',[q[3]+X*12,q[6]+X*18,q[9]+X*14,q[-1]+X*4],[12,19,8,1],[6,8,7,1.3],
              edge='bright',stripe='light')
        for k in (4,7,9):stud(q[k]+X*22,5,glow=k!=7)
    for s in LR:
        tag=lateral(s)
        joint('Leaf guard'+tag,(38,0,0),socket=slot(s))
        collar((7,0,0),(94,0,0),28,'shell',n=16)
        for a in range(0,360,90):
            q=arcpoint((34,0,0),26,a)
            d=arcpoint(O,1,a)
            blade('shade',[q,q+X*28+d*14,q+X*55+d*11,q+X*83-d*4],
                 [11,23,14,1],[6,10,7,2],normal=d,edge='trim',stripe='light')
        joint('Electric barb'+tag,(61,0,4),socket=slot(s,16),tell=(0,0,11*s),strike=(0,0,-s*15))
        for h in LR:
            fang((36,13*h,10),(62,43*h,37),(103,44*h,21),(129,17*h,-7),11,'bright')
        bezel((53,0,25),14,'shell',Z,'eye',teeth=4)
        joint('Root plastron'+tag,(28,s*82,-76),idle=(2,s*1,2*s),tell=(-7,0,-s*9),opened=(6,0,s*11))
        for k in range(3):
            y=s*(46+33*k)
            blade('shell' if k%2 else 'shade',[(54,y,-5),(74,y,-36),(79,y,-75),(69,y,-124+13*k)],
                [9,27,21,1],[7,15,12,1.2],edge='trim',stripe='plume')
            stud((91,y,-56),5.5,glow=True)
# NEXT
