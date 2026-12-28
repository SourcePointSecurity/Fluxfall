"""Eight Undertow district markers, authored in relief for rear gallery installation."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Undertow as U
from Undertow import *
districts=('Bellwater','Sounding Lock','Sun Choir','Argent Steps','Lantern Root','Violet Hollow','Cobalt Spring','Ash Weir')
def meshname(n):return 'undertow_story'+str(n)
def stem(m,x,y,z,w,h,b=4,label='Node'):
    face(m,x,y,z,6,w,h,b,label)
def relief(m,x,d,y,z,points,title='Relief',shrink=.95):
    plate(m,x,d,[(y+u,z+v) for u,v in points],title,shrink)
def mirrored(m,x,d,s,points,title='Relief',shrink=.95):
    plate(m,x,d,[(s*u,v) for u,v in points],title,shrink)
def line(m,x,p,q,r=3,n=4,label='Stroke'):
    beam(m,(x,*p),(x,*q),r,n=n,label=label)
def link(m,x,points,r=3,n=4,label='Conduit'):
    pipe(m,[(x,y,z) for y,z in points],r,n,label)
def mirrorlink(m,x,s,points,r=3,n=4,label='Conduit'):
    link(m,x,[(s*y,z) for y,z in points],r,n,label)
def mail(m,x,s,y,z,dy,dz,w,r,label='Pin'):
    mirrored(m,x,w,s,[(y+u,z+v) for u,v in octo(0,0,dy,dz,r)],label)
def facet(m,x,y,z,w,h,tip=12,label='Diamond'):
    # A cut pyramidal relief with a smaller front plateau.
    relief(m,x,tip,y,z,[(-w/2,0),(0,-h/2),(w/2,0),(0,h/2)],label,.26)
def triplet(x,y,z,h,mat='glint'):
    for j in range(3):
        s=.44*h*(j-1)
        relief(mat,x,4,y+s,z,[(-.18*h,-.48*h),(.02*h,-.48*h),(.21*h,.48*h),(.01*h,.48*h)],'Slash')
def boltcap(x,y,z,r=8):
    hub('ink',(x,y,z),r,8,6)
    hub('glint',(x+5,y,z),r*.56,5,5)
def bellwater():
    # Diver's helmet with filter, hose, recovery cable and tide line.
    part(meshname(44))
    face('deep',10,0,175,20,483,113,26,'Carrier')
    plate('ink',26,18,[(-192,49),(-116,128),(116,128),(192,49),(147,17),(-147,17)],'Shoulders')
    oculus('metal',(26,0,203),[(0,112),(15,138),(29,124),(37,82)],18,'Bell shell')
    face('metal',40,0,85,39,261,64,23,'Collar')
    face('glint',59,0,93,13,245,12,4,'Compression rim')
    face('deep',61,0,70,17,227,22,8,'Key')
    for s in sides:
        face('deep',33,s*126,211,27,44,92,13,'Clamp')
        mail('metal',52,s,130,211,21,76,17,8)
        hub('ink',(59,s*127,224),13,9,7)
        plate('metal',38,11,[(s*a,z) for a,z in [(124,110),(192,75),(249,134),(231,162),(164,172)]],'Air intake')
        for j in range(3):
            box('deep',44,s*(160+20*j),131,8,9,41,'Vent')
        mirrorlink('metal',38,s,[(142,224),(184,251),(236,246),(268,204),(277,105),(295,62)],11,5,'Hose')
        mirrorlink('glint',47,s,[(144,224),(184,251),(236,246),(268,204),(277,105),(297,63)],3,4,'Braid')
        for j in range(3):
            box('metal',27,s*(222+j*21),182+10*j,23,14,58+26*j,'Trim')
        box('lit',42,s*253,198,11,78,9,'Waterline')
    hub('ink',(63,0,211),104,11,18)
    rim('glint',(70,0,211),101,14,17,20)
    lens('paint',(69,0,211),87,27,16,'Window')
    for d in (-1,0,1):
        line('deep',84,(42*d,211-(87 if d==0 else 77)),(42*d,211+(87 if d==0 else 77)),5)
    for d in sides:
        line('deep',86,(-81,211+d*35),(81,211+d*35),5)
    for j in range(8):
        t=(j+.5)*pi/4
        hub('deep',(80,94*cos(t),211+94*sin(t)),5,6,6)
    for s in sides:
        box('lit',84,s*22,210,9,23,29,'Eyes')
    triplet(71,0,69,14)
    for s in sides:
        for j in range(2):
            hub('deep',(39,s*(277+8*j),109-19*j),13,8,7,Z,'Clasp')
            boltcap(47,s*(173+20*j),149-j*3,5)
        mirrorlink('metal',42,s,[(110,31),(138,49),(170,49)],7,4,'Pauldrons')
        for j in range(4):
            box('glint',69,s*(52+13*j),71,5,6,10)
    rim('lit',(75,0,211),87,6,11,8,arc=(.51,2.39))
    face('metal',41,0,33,14,133,13,4)
    box('lit',51,0,32,10,76,4,'Charge')
    for s in sides:
        mirrorlink('glint',51,s,[(65,31),(110,44),(146,69)],4,4,'Seam')
        for j in range(3):hub('metal',(46,s*(90+j*16),48+3*j),4.6,26,5)
def lock():
    part(meshname(45))
    # A fixed sonar sweep acquiring an angular deep-water probe.
    face('deep',12,0,171,24,582,227,34,'Panel')
    face('ink',22,86,180,19,412,179,22,'Screen')
    hub('metal',(21,-125,184),160,29,18)
    hub('ink',(36,-125,184),145,19,20)
    for j,r in enumerate((61,101,137)):
        rim('paint' if j<2 else 'glint',(46,-125,184),r,5 if j<2 else 9,9,18 if j<2 else 24)
    for j in range(12):
        a=j*pi/6
        line('metal',51,(-125+116*cos(a),184+116*sin(a)),(-125+132*cos(a),184+132*sin(a)),4)
    for a in (.2,2.82,4.66):
        line('paint',49,(-125,184),(-125+129*cos(a),184+129*sin(a)),2)
    hub('metal',(53,-125,184),19,19,10)
    line('lit',57,(-125,184),(-52,285),5)
    facet('lit',49,-88,255,21,23)
    for y,z in [(-198,211),(-217,174),(-175,133)]:
        facet('glint',50,y,z,21,18)
    # High-contrast submarine relief with a tether to its side-scan transducer.
    plate('paint',42,34,[(21,181),(62,214),(193,221),(235,202),(241,184),(206,159),(83,147)],'Probe hull',.9)
    plate('metal',58,16,[(61,169),(83,198),(190,210),(206,186),(175,168)],'Shroud')
    plate('glint',63,21,[(178,172),(204,220),(228,209),(245,184),(213,161)],'Canopy')
    plate('metal',43,39,[(51,173),(19,234),(47,246),(97,186)],'Tailfin')
    face('ink',68,134,181,11,84,20,8)
    for j in range(3):
        hub('lit',(75,108+25*j,181),7,6,6)
    for p in [((70,170),(4,116)),((149,210),(140,248)),((117,201),(109,246))]:
        line('glint',50,*p,7)
    box('metal',46,128,244,21,66,19,'Sensors')
    link('lit',34,[(94,143),(79,117),(110,105),(163,128),(184,102),(218,131),(267,106)],4,4,'Seabed')
    for j in range(7):
        box('glint',34,181+j*12,243,9,4,19 if j%2==0 else 11,'Readout')
    link('glint',35,[(68,141),(83,133),(124,131),(155,144)],3,4,'Hull')
    link('metal',34,[(143,203),(181,263),(231,267),(285,292)],4,4,'Tether')
    for j in range(3):
        hub('paint',(36,262,158+19*j),7,15,6)
    box('metal',31,203,72,18,79,6)
    for j in range(5):box('paint',31,36+j*28,72,18,19,11,'Travel')
    for s in sides:
        face('metal',33,270,172+75*s,23,25,46,6)
        boltcap(47,270,172+75*s)
    for j in range(4):
        a=.5+j*.16
        line('paint',48,(-174-69*cos(a),177-61*sin(a)),(-167-39*cos(a),184-38*sin(a)),2,4)
    link('metal',38,[(-207,220),(-165,276),(-105,277),(-73,253)],5,5,'Contact band')
    box('deep',54,138,165,27,108,8,'Keel')
    for j in range(3):
        box('metal',46,71+j*27,113,22,12,11,'Trace')
    for j in range(2):
        rim('paint',(33,265,193),22+j*11,4,24,6,arc=(-.83,.83),label='Beacon')
def choir():
    part(meshname(46))
    # A six-string radiant harp. Each tier of the fan has its own returning edge.
    hub('deep',(18,0,173),119,36,16)
    for j in range(11):
        a=pi*j/10
        radial('metal',30,130,a,169,15,69 if j%2==0 else 43,16,'Ray')
    hub('paint',(39,0,169),103,31,22)
    rim('metal',(55,0,169),91,19,19,20)
    rim('lit',(58,0,169),68,6,11,18)
    hub('ink',(53,0,169),59,14,14)
    for s in sides:
        mirrored('deep',21,27,s,[(77,93),(163,96),(256,193),(277,297),(98,247)],'Wing spar')
        for j in range(4):
            z=108+j*40
            a=176+j*34
            mirrored('glint' if j%2==1 else 'metal',36+j*3,23,s,[(88,z-17),(128,z-23),(a+23,z+20),(a+9,z+48),(103,z+38)],'Feather')
            mirrored('paint',52+j*2,11,s,[(109,z),(143,z-4),(a+16,z+27),(a+8,z+36),(138,z+11)],'Fluting')
        mirrored('glint',65,19,s,[(78,71),(94,126),(113,259),(152,300),(181,292),(154,238),(117,103)],'Lyre arm')
        mirrorlink('metal',77,s,[(93,113),(129,258),(160,279)],6,5)
        hub('deep',(75,s*154,275),17,17,8)
        hub('lit',(85,s*154,275),9,9,6)
        for j in range(3):
            y=19+j*36
            line('glint',74,(s*y,82),(s*(y+12),249),3,5,'String')
            hub('metal',(74,s*y,92),9,13,6,label='Tuning peg')
    face('metal',64,0,247,22,274,22,8,'Bridge')
    face('paint',69,0,77,26,213,32,10,'Saddle')
    plate('metal',63,21,[(-79,62),(0,12),(79,62)],'Tail')
    triplet(83,0,73,19)
    facet('lit',69,0,159,21,67,22)
    for s in sides:
        mirrorlink('metal',40,s,[(107,99),(138,65),(186,89),(238,143)],10,4,'Quill')
        mirrored('glint',44,17,s,[(65,38),(101,19),(151,69),(98,65)],'Skirt')
        for j in range(4):
            facet('paint' if j!=3 else 'lit',50,s*(108+26*j),67+16*j,18,27,15)
        facet('glint',65,s*29,158,6,39)
        for j in range(2):
            boltcap(81,s*(41+39*j),82,7)
        mirrorlink('lit',66,s,[(97,127),(119,177),(137,221)],3.5,4,'String')
def steps():
    part(meshname(47))
    # A flight of polished stone treads on a terraced cliff. The caravan route winds upward.
    plate('deep',16,32,[(-289,28),(-264,148),(-98,312),(138,299),(277,200),(280,40)],'Moraine')
    hub('paint',(33,-131,230),121,21,18)
    rim('metal',(47,-131,230),108,13,12,22)
    hub('metal',(46,-131,230),68,15,14)
    for j in range(4):
        box('lit',53,-131,213+j*15,7,126-8*j,7,'Dawn')
    for y,z,w,h in [(-216,76,110,89),(-72,54,182,87),(200,87,124,143)]:
        relief('paint',41,23,y,z,[(-w*.48,-20),(-w*.17,h),(.12*w,.91*h),(.61*w,-17)],'Scree')
    for j in range(6):
        y=-139+53*j;z=67+j*35
        r=29+10*j
        face('ink',59,y,z*.5+17,23,62,z-26,9,'Step riser')
        face('metal',72,y,z,14,73,24,6,'Tread')
        box('glint',81,y,z+9,7,63,8,'Chalk edge')
        box('paint',72,y,z-30,9,39,22,'Riser')
        facet('lit',79,y,z-31,19,16,8)
    for s in sides:
        for j in range(3):
            y=s*(219+27*j);z=35+(30 if s==1 else 0)
            h=(214 if s==1 else 117)+(1-j)*31
            dx=(-1 if j==0 else 1)*31
            mirrored('metal',38+j*6,25,s,[(abs(y)-21,z),(abs(y)-18+dx,z+h-28),(abs(y)+dx,z+h),(abs(y)+19,z+7)],'Crystal')
            mirrored('glint',55+j*6,14,s,[(abs(y)-13,z+3),(abs(y)+dx-14,z+h-28),(abs(y)+dx-3,z+h-8),(abs(y)-1,z+6)],'Face')
    # Echoes of trail flags in the valley.
    link('glint',59,[(-248,135),(-181,153),(-87,131),(-5,202),(79,204),(132,270)],5,4,'Switchback')
    line('glint',77,(124,225),(124,343),5,5,'Flagpole')
    plate('paint',78,15,[(123,337),(189,330),(227,296),(126,298)],'Survey flag')
    triplet(86,158,317,23)
    face('deep',32,0,36,18,382,29,5,'Footing')
    for j in range(7):box('metal',36,-178+44*j,29,19,21,8,'Footing')

    # The mountain carries the six stations of the survey.
    for j in range(5):
        v=-19+34*j
        relief('paint',73,14,v,59,[(-12,0),(-10,12+10*j),(10,26+10*j),(11,0)],'Pilaster')
        box('metal',76,v,65,13,18,9,'Toe')
    for j in range(4):
        x=-50+j*41
        facet('glint',36,x,252+12*(j%2),12,29)
    for j in range(3):
        line('glint',35,(120+j*27,79),(165+j*27,103),4)
    link('metal',62,[(23,140),(105,202),(152,185),(206,214)],4,4,'Survey')
def root_garden():
    part(meshname(48))
    # A fossil nursery housed in a bough. Lamps grow from the branches like fruit.
    plate('ink',13,26,[(-237,181),(-174,258),(122,308),(238,297),(137,146),(0,42),(-116,94)],'Vault')
    plate('deep',26,33,[(-75,25),(-20,211),(36,281),(75,201),(48,25)],'Spindle')
    for s in sides:
        for j in range(2):
            mirrorlink('paint' if not j else 'metal',32+13*j,s,[(4,48),(28+14*j,140),(12+24*j,201),(112,238+j*24),(208,211+36*j),(259,260+j*19)],12 if not j else 8,5,'Branch')
        mirrorlink('paint',35,s,[(18,85),(57,52),(122,41),(167,73),(218,55)],10,5,'Root')
        mirrored('metal',36,26,s,[(164,233),(233,322),(274,338),(239,267),(211,243)],'Leaf')
        mirrored('metal',39,25,s,[(228,232),(288,267),(302,261),(282,229)],'Leaf')
        mirrored('edge',39,24,s,[(97,251),(115,290),(183,316),(146,262)],'Petal')
        mirrored('edge',38,36,s,[(36,221),(29,300),(59,349),(77,271)],'Corolla')
        mirrorlink('lit',55,s,[(32,219),(49,268),(54,311)],4,4,'Vein')
    for j,(y,z,crown,r) in enumerate([(-227,159,246,27),(-130,131,246,42),(-64,178,220,17),(99,135,248,39),(184,190,242,24),(251,124,252,33)]):
        line('metal',47,(y,crown),(y,z+14),6)
        # Lanterns are closed eight-sided seed pods with curved seams.
        column('paint',[(z-48,9,49,y,1),(z-11,r,49,y,1),(z+21,r*.68,49,y,1),(z+30,6,49,y,1)],7,tag='Seed pod')
        hub('metal',(49,y,z+21),r*.84,13,7,Z,'Veil')
        if j%2==0:
            facet('lit',49+r*.75,y,z-9,r*.85,44,17)
        else:
            for s in sides:
                link('lit',49+r*.68,[(y,z-38),(y+s*r*.49,z-7),(y,z+18)],5,4,'Fiber')
        facet('metal',45,y,z-48,14,21)
    facet('metal',52,0,109,63,150,36,'Bud')
    facet('lit',68,0,109,26,77)
    for s in sides:
        mirrorlink('edge',41,s,[(22,45),(65,39),(121,27),(174,47)],5,4,'Sap')
        mirrorlink('metal',44,s,[(56,152),(74,190),(116,222)],11,5,'Stem')
        mirrorlink('lit',43,s,[(57,206),(109,243),(171,255),(220,235)],4,4,'Vein')
        for j in range(3):
            facet('edge',43,s*(58+31*j),57-j*4,17,33)
            facet('lit',48,s*(109+45*j),242+8*j,14,21)
        mirrored('paint',33,24,s,[(55,114),(106,81),(89,49),(58,73)],'Root fin')
        mirrored('metal',47,19,s,[(0,203),(14,295),(46,185),(6,169)],'Bough')
def hollow():
    part(meshname(49))
    # Indigo cave moth, ochre ocelli and refracting antennae. Built from folded facets.
    face('ink',11,0,174,22,182,165,39,'Case')
    for s in sides:
        mirrored('deep',27,22,s,[(15,202),(84,252),(234,336),(300,305),(225,151),(35,118)],'Forewing')
        mirrored('paint',38,27,s,[(37,195),(81,247),(233,319),(267,288),(194,162),(43,147)],'Wing scale')
        mirrored('edge',59,21,s,[(53,207),(208,293),(81,192)],'Wing rib')
        mirrored('metal',58,18,s,[(96,177),(266,289),(190,177)],'Wing rib')
        mirrored('deep',27,30,s,[(32,158),(188,203),(226,108),(104,28),(39,75)],'Hindwing')
        mirrored('edge',45,21,s,[(45,139),(152,174),(178,109),(98,48)],'Eyespot')
        hub('ink',(60,s*118,117),43,16,11)
        hub('metal',(70,s*118,117),32,12,11)
        facet('deep',78,s*118,117,45,55)
        facet('lit',84,s*118,117,18,41)
        for j in range(4):
            facet('lit' if j==2 else 'metal',40,s*(242+10*j),217+j*24,16,28)
        for j in range(5):
            y=133+15*j
            facet('paint' if j%2 else 'edge',46,s*y,66+j*12,13,23)
        mirrorlink('metal',53,s,[(13,231),(33,296),(92,332),(107,323)],6,5,'Antenna')
        facet('lit',57,103*s,330,23,36)
        mirrorlink('paint',52,s,[(18,171),(38,89),(50,67),(33,13)],7,5,'Streamer')
        mirrorlink('lit',52,s,[(192,291),(245,317),(272,302)],4,5,'Fringe')
    facet('paint',50,0,162,99,232,57,'Abdomen')
    facet('edge',76,0,163,64,177,18)
    facet('lit',84,0,167,20,118)
    lens('deep',(54,0,245),37,56,8,'Crown')
    for s in sides:facet('lit',79,s*15,246,15,20,11)
    for s in sides:
        mirrorlink('edge',52,s,[(65,175),(124,198),(181,246),(219,268)],5,5,'Cell')
        mirrorlink('metal',55,s,[(108,239),(188,275),(231,277)],4,4,'Cell')
        for j in range(4):
            facet('metal',48,s*(57+j*15),225+j*9,9+j,17+j,29)
        for j in range(3):
            facet('edge',52,s*(151+18*j),189+10*j,21,18)
        mirrorlink('paint',45,s,[(104,58),(134,37),(213,89),(233,109)],5,4,'Fringe')
        mirrorlink('lit',52,s,[(72,151),(88,168),(132,170)],5,4,'Ocellus')
        for j in range(3):
            facet('metal',61,s*(14+j*2),108+j*34,12,31,33)
def spring():
    # Copper pump train, climbing around a cutaway spring chamber.
    part(meshname(50))
    face('deep',13,0,173,26,558,172,27,'Gallery')
    for k,(y,z,r) in enumerate([(-166,232,92),(104,157,127)]):
        hub('paint',(26,y,z),r+16,37,16)
        hub('ink',(44,y,z),r,22,16)
        rim('metal',(54,y,z),r-4,15,19,22)
        rim('lit',(59,y,z),r-23,5,9,17)
        for j in range(6):
            a=j*pi/3+.5*k
            p=(66,y+r*.22*cos(a),z+r*.22*sin(a))
            q=(66,y+(r-9)*cos(a+.49),z+(r-9)*sin(a+.49))
            beam('glint',p,q,9,14,4,'Curved paddle')
        hub('metal',(59,y,z),r*.34,29,11)
        hub('glint',(75,y,z),r*.23,13,7)
        hub('ink',(83,y,z),r*.13,8,6)
    for j in range(3):
        y=-196+42*j
        link('paint',41,[(y,153),(y,66+j*8),(y+26,42+j*7),(16,42+j*7),(33,92)],11,5,'Overflow')
        hub('metal',(41,y,94),16,15,6,Z,'Tie')
    for j in range(3):
        y=248+22*j
        line('metal',42,(y,98),(y,302-30*j),9,6,'Pipe')
        hub('glint',(42,y,275-30*j),12,17,7,Z,'Stop')
    box('paint',41,263,133,19,80,19,'Header')
    link('metal',46,[(-85,243),(-55,295),(113,324),(206,324),(246,287)],9,5,'Steam return')
    line('glint',48,(-143,48),(-157,26),6)
    link('lit',40,[(-55,181),(-12,251),(94,289)],5,4,'Vapor')
    for j in range(5):
        v=-261+24*j
        box('metal',32,v,99,16,13,16+j*9,'Rake')
    link('glint',32,[(-245,94),(-266,115),(-260,185)],5,4,'Intake')
    link('paint',40,[(175,271),(216,306),(227,276),(258,209)],9,6,'Return')
    for y,z in [(-251,158),(25,271),(270,133)]:
        hub('paint',(38,y,z),12,26,8)
        boltcap(51,y,z,9)
    for j in range(3):
        box('glint',31,-32,116+23*j,19,49,13,'Comb')
        box('lit',44,-31,116+23*j,11,24,5,'Flow gauge')
def weir():
    part(meshname(51))
    # A control-room diorama of a floodgate system venting lava.
    plate('ink',14,28,[(-277,67),(-278,238),(-137,285),(161,282),(279,216),(280,65)],'Basalt cut')
    plate('paint',32,19,[(-241,213),(-64,339),(77,279),(199,141),(45,43),(-146,86)],'Ash field')
    for j in range(3):
        y=(-117,29,169)[j];z=(247,274,228)[j]
        face('deep',46,y,144,28,110,182,14,'Gate')
        face('metal',62,y,143,18,77,156,17,'Fall')
        for n in range(3):
            v=y+20*(n-1);drop=(11*j+17*n)%37
            path=[(v,174-drop),(v,82),(v-16,54),(v-22-12*j,35+drop*.5)]
            link('lit',74,path,5.5,4,'Hot flow')
        for n in range(3):
            box('paint',77,y,194-17*n,14,89,11,'Shutter')
        face('paint',58,y,z-17,29,76,31,9,'Gearbox')
        triplet(73,y,max(z-19,220),16)
    for j in range(4):
        y=-192+j*145;z=(241,306,280,237)[j]
        face('paint',39,y,z*.5+19,47,45,z-41,12,'Pillar')
        face('glint',59,y,z-35,18,52,22,5,'Cap')
        box('metal',63,y,123,12,17,122,'Inset')
        for k in range(3):
            box('deep',68,y,139+13*k,12,25,6,'Grating')
    link('metal',42,[(-231,182),(-181,235),(-49,292),(100,274),(256,218),(266,138)],11,5,'Walkway')
    link('glint',34,[(-282,174),(-206,243),(-64,325),(90,288),(264,219)],6,4,'Cable')
    for s in sides:
        for j in range(3):
            y=s*(169+j*35)
            facet('metal',36,y,39+j*3,51,56,35,'Scree')

    for s in sides:
        for j in range(3):
            y=s*(230+j*19)
            face('paint',34,y,117,28,22,96-j*14,5,'Tower')
            box('glint',48,y,137,9,18,10)
    for j in range(3):
        y=-117+146*j
        link('glint',78,[(y-22,159),(y-22,115),(y-33,83)],3,4,'Current')
        for s in sides:box('paint',64,y+s*46,116,27,11,119,'Guide')
        for k in range(2):
            box('metal',76,y-7+k*12,(229,251,222)[j],18,6,7,'Pilot')
def build_stories():
    models.clear()
    U.low=False
    for f in (bellwater,lock,choir,steps,root_garden,hollow,spring,weir):f()
if __name__=='__main__':
    build_stories();write()
