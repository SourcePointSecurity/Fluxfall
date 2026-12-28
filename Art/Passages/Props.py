from Craft import *

def glass(p,r,col,weight=1.):
    pipe(offset(p,z=1.2*r),r,2.2*r,col,8,r*.83)
    for j in (0,2.2):pipe(offset(p,z=j*r),r*1.06,r*.21,D,7)
    pipe(offset(p,z=2.44*r),r*.45,r*.58,G,7)
    beam(offset(p,z=2.71*r),offset(p,y=r*.68,z=3.1*r),r*.13,A,5)
def coil(p,r,co,n=10):
    disc(p,r,31,M,n)
    bezel(offset(p,17),r*.87,r*.115,21.,co,n)
    radial_rays(offset(p,22),r*.81,7,A,.15,r*.072)
    disc(offset(p,29),r*.23,31,co,7)
def stream(c,t,w,h,co):
    v=[]
    for k in range(9):
        q=k/8
        cx=h*(.14*sin(q*7.45+t)+.11*q)
        cz=-h*q
        for y,x in [(-1,1),(1,1),(1,-1),(-1,-1)]:
            v.append(add(c,tr((cx+x*2.6,y*w*(1.-.36*q**2),cz),t)))
    # cross-section +X → +Y → -X describes +Z; path is downward
    extrusion([pt for i in range(9)for pt in reversed(v[i*4:i*4+4])],9,4,co)

def make(d):
    Icy=d==0;Dust=d==1;Live=d==2
    open_set(d,'crate')
    if Icy:
        cube((0,0,76),(252,320,137),M)
        for k in range(5):cube((k*51-102,0,146),(48,337,9),I if k==1 else A)
        for s in [-1,1]:
            for y in [-125,125]:
                if s>0:cube((0,y,72),(266,21,147),D)
                disc((129*s,y,68),13,21,G,7)
            beam((126*s,140,138),(126*s,-140,18),17,A,4)
    elif Dust:
        cornice((0,0,0),274,353,2,121,249,316,A)
        cube((0,0,136),(272,346,23),I)
        for i in [-1,1]:
            cube((132*i,0,65),(38,169,91),L)
            logo(1,(159*i,0,67),49,G,F)
            for y in (-122,122):cube((137*i,y,71),(18,25,110),G)
    else:
        cube((0,0,72),(261,344,141),M)
        for i in [-1,1]:
            for z in (19,125):cube((0,166*i,z),(269,34,29),D)
            cube((128*i,0,88),(14,255,74),D)
            for j in range(6):cube((138*i,-106+42*j,98),(9,24,47),L if j%2 else F)
        for j in range(11):cube((0,-148+30*j,146),(229,9,9),A)
    done()
    open_set(d,'barrier')
    if Icy:
        for k in range(8):cube((0,k*88-308,53),(276,78,106),M if k%2 else A)
        cube((0,0,104),(291,722,23),I)
        for i in (-1,1):
            cube((136*i,0,98),(22,697,43),C)
            for y in [-274,0,274]:disc((141*i,y,96),18,23,G,6)
    elif Dust:
        cornice((0,0,0),279,717,0,91,229,696,A)
        cube((0,0,106),(271,708,29),I)
        for j in range(-4,5):cube((0,j*74,65),(260,42,45),L if j%2 else M)
    else:
        cube((0,0,59),(251,678,118),D)
        for i in [-1,1]:
            cube((0,315*i,53),(279,77,116),A)
            for z in (22,71):cube((126*i,0,z),(18,565,31),L)
            for j in range(-3,4):
                beam((136*i,-27+77*j,12),(136*i,19+77*j,82),13,B if j%2 else F,5)
        cube((0,0,116),(222,639,7),M)
    done()
    open_set(d,'bench')
    if Dust:
        for t in [-1,1]:
            cube((12,t*200,42),(212,148,83),A)
        cornice((0,0,0),224,549,67,35,251,578,L)
        cube((0,0,99),(232,539,17),G)
    else:
        for j in (-1,1):
            cube((0,231*j,38),(240,41,73),D)
        for k in range(7):
            cube((k*34-102,0,79),(31,551,33),A if Icy else L)
        cube((-86,0,99),(29,514,27),I if Icy else B)
        if Live:
            for j in [-1,0,1]:cube((115,j*170,74),(11,147,26),S)
    done()
    open_set(d,'column')
    if Icy:
        pipe((0,0,335),137,670,A,8,109)
        for a in spokes(8,pi/8):beam(polar(126,a,88),polar(111,a,621),11,C,5)
        for z in [46,116,538,622]:
            pipe((0,0,z),169,59,L,8)
            pipe((0,0,z+31),171,16,G,8)
        pipe((0,0,657),169,42,I,8)
    elif Dust:
        cornice((0,0,0),326,324,0,632,253,259,A)
        for j in range(4):
            a=j*pi*.5
            cube(polar(143,a,301),(51,122,446),M,a)
            cube(polar(166,a,311),(14,65,404),L,a)
            for z in [126,339,466]:cube(polar(171,a,z),(17,56,42),G,a)
        for z in [38,550,623]:cube((0,0,z),(343,344,69),I if z==623 else A)
        cube((0,0,675),(271,288,38),C)
    else:
        cube((0,0,335),(301,301,663),D)
        for j in range(4):
            a=j*pi*.5
            cube(polar(150,a,346),(32,231,598),M,a)
            for t in [-1,1]:
                pipe(add(polar(164,a,342),polar(t*121,a+pi*.5)),14,608,C,7)
            for i in range(7):
                cube(polar(169,a,128.+66*i),(17,181,38),L if i%3 else B,a)
        for z in (55,612):cube((0,0,z),(352,352,94),A)
        cube((0,0,666),(337,337,24),F)
    done()
    open_set(d,'span')
    if Icy:
        cube((0,0,66),(1021,132,128),A)
        for k in range(-4,5):
            beam((103*k-28,-45,213),(103*k+43,42,118),22,M,4)
        cube((0,0,214),(1021,155,33),I)
    elif Dust:
        cube((0,0,72),(1021,189,139),A)
        cornice((0,0,0),991,153,138,65,1020,231,G)
        for j in range(-5,6):cube((88*j,0,82),(56,198,84),L if j%3 else M)
        cube((0,0,214),(1019,231,29),I)
    else:
        for s in [-1,1]:
            for z in [6.,124.]:
                beam((-507,s*81,z),(507,s*81,z),21,A if z>101 else D,7)
            for j in range(8):
                beam((-498+124*j,s*81,0),(-374+124*j,s*81,127),10,L,5)
        cube((0,0,155),(1019,204,41),M)
        cube((0,0,90),(997,27,21),B)
    done()
    open_set(d,'lamp')
    cube((0,0,89),(64,28,174),M)
    beam((0,0,156),(116,0,191),12,A,7)
    if Icy:
        pipe((114,0,107),59,112,D,6,41)
        for a in spokes(6):
            p=add((114,0,0),polar(41,a,112))
            pipe(p,15,93,S,5,9)
        pipe((114,0,176),85,69,C,6,6)
        ball((114,0,32),15,G,6,3)
    elif Dust:
        for s in [-1,1]:
            triangular([(51,s*12,25),(104,s*57,98),(104,s*5,194)],17,G)
            beam((118,s*53,115),(118,0,24),12,L,4)
        jewel((115,0,111),38,46,78,S)
    else:
        pipe((116,0,108),59,141,B,10)
        for i in range(7):pipe((116,0,41+23*i),53+18*sin(i*.45),11,S if i==4 else C,9)
        for z in [29,201]:pipe((116,0,z),43,36,D,8)
        jewel((201,0,96),16,36,58,I)
    done()
    open_set(d,'firepan')
    pipe((0,0,52),75,96,D,8,46)
    for z in [92,117,128]:pipe((0,0,z),z*.84,17,G if z==92 else M,9)
    pipe((0,0,135),74,8,S,9)
    for i,t in enumerate(spokes(8)):
        leaf(polar(52,t,118),t+.4,29,23,83-6*i,4,C if i%3 else G,False)
    done()
    open_set(d,'bus')
    # Variations use a ground-stamped loading berth. No new obstacle.
    for j in range(6):
        a=2.*pi*j/6
        arc((0,0,3),242,a+.06,a+.97,27 if Icy else 14,1.5,A if Icy else L,4)
        cube(polar(214,a,4),(28,44,3),G if not Live else F,a)
    for s in [-1,1]:
        for j in range(-2,3):
            beam((73*j,-186*s,1.5),(79*j,-86*s,1.5),2,M,4)
    done()
    open_set(d,'wares')
    # Three distinctive stalls: mountain bakery, field survey cart and a
    # noodle counter. These are physical cover; none carry actionable glows.
    cube((0,0,71),(362,853,141),M)
    cube((0,0,153),(376,846,31),G if not Live else B)
    for j in range(-3,4):
        cube((179,j*116,83),(16,108,88),A if j%2 else L)
    for t in [-1,1]:cube((-127,t*379,208),(44,44,204),G if not Live else A)
    if Icy:
        cube((-93,0,288),(190,854,31),L)
        for j in range(-4,5):
            y=j*83
            cube((-35,y,310),(163,77,32),I if j%2 else C)
            y+=7*(j%2)
            cube((62,y,179),(189,74,22),A)
            for k in (0,1):
                ball((27+83*k,y,203),(39,31,23),G if k==1 else C,7,3)
                for a in (-18,0,18):cube((23+83*k+a,y,223),(7,36,5),I,.32)
    elif Dust:
        cube((-127,0,282),(144,849,62),A)
        for j in range(6):
            y=-316.+126*j
            pipe((111,y,171),48,9,L,9)
            if j%2:
                glass((114,y,182),29,G)
            else:
                contour((114,y,179),[(0,0,0,38,34),(0,0,27,57,48),(0,0,81,43,31),(0,0,112,10,11)],7,L if j!=0 else C,.087)
            b=(7,y,218)
            beam(offset(b,0,-51),offset(b,0,51),38,I,9)
            cube(offset(b,0,0,33),(39,96,6),G)
    else:
        for j in range(-3,4):
            y=j*104
            pipe((101,y,201),26,54,I if j%3 else C,8,52)
            pipe((101,y,226),47,5,C,8)
            for s in (-1,1):beam((101,y+s*9,227),(117,y+s*12,307),4,G,5)
            glass((-67,y,173),31,L)
        cube((167,0,260),(28,813,55),D)
        for j in range(10):cube((177,-368+80*j,271),(24,47,46),F if j%3 else S)
    done()
