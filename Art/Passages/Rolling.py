"""Three original overhead machines. Pivot rides the transport line at Z0."""
from Craft import *
from Props import coil
from Landmarks import bell

def pin(tint,drop):
    # Bearings and a parallelogram frame suspended from a haul rope.
    for x in [-174,174]:
        for k in range(2):
            y=35 if k else -35
            beam((x-81,y,-41),(x+81,y,-41),19,M,5)
            for s in [-1,1]:
                p=(x+s*41,y,-26)
                beam(offset(p,0,-13),offset(p,0,13),27,A,11)
                beam(offset(p,0,-19),offset(p,0,19),12,tint,9)
            beam((x,y,-25),(x*.48,y*1.5,-drop),11,G,6)
    beam((-217,0,-45),(217,0,-45),28,D,7)
    cube((0,0,-drop),(234,158,31),M)
    for x in (-100,100):disc((x,0,-drop+6),29,63,tint,8)

def tram():
    open_set(0,'vehicle')
    pin(C,159)
    # Cream and cinnabar enamel on a chamfered wooden passenger cabin.
    cornice((0,0,0),657,314,-563,61,734,362,D)
    cornice((0,0,0),726,352,-504,152,749,371,C)
    cube((0,0,-283),(716,351,183),L)
    cube((0,0,-364),(773,375,31),I)
    cornice((0,0,0),799,397,-204,41,742,358,C)
    cube((0,0,-166),(721,344,31),I)
    for side in [-1,1]:
        for x in [-313,-182,-72,72,182,313]:
            cube((x,171*side,-283),(99,41,146),M)
            cube((x,188*side,-278),(79,14,117),F)
            cube((x-14,197*side,-281),(7,6,114),I)
            cube((x,197*side,-244),(74,8,14),S)
            cube((x,178*side,-433),(61,24,81),B)
        # Center doors have a recessed grille, handrails and two steps.
        for k in [-1,1]:
            cube((k*54,189*side,-400),(101,26,241),A)
            cube((k*54,201*side,-386),(74,8,136),I)
            cube((k*54,208*side,-389),(58,7,122),L)
            beam((121*k,204*side,-349),(121*k,204*side,-501),9,G,7)
            for z in (-492,-431):
                cube((k*54,214*side,z),(74,18,7),G)
        for z in [-539,-579]:cube((0,181*side,z),(258,69,15),M)
        cube((0,205*side,-182),(608,22,27),G)
        cube((side*356,0,-286),(51,326,171),D)
        cube((side*377,0,-285),(24,292,126),L)
        for k in range(3):
            cube((side*393,-91+91*k,-282),(15,74,102),F)
        for y in [-116,116]:
            disc((368*side,y,-447),46,72,A,14)
            disc((408*side,y,-447),34,21,Q,16)
            beam((318*side,y,-185),(362*side,y,-513),11,I,6)
        for k in range(4):
            cube((378*side,0,-411-21*k),(12,137,8),D)
        for i in [-1,1]:
            for k in range(3):
                t=(236*i+34*k,169*side,-538)
                beam(t,offset(t,0,27*side,0),9,G,6)
    beam((-299,0,-575),(299,0,-575),27,D,8)
    for j in [-1,1]:
        beam((151*j,-161,-567),(151*j,161,-567),17,A,8)
        bell((187*j,0,-658),45,72,G)
    done()

def dig():
    open_set(1,'vehicle')
    pin(L,183)
    for k in (-1,1):
        for j in (-1,1):
            upper=(k*104,j*48,-178)
            low=(k*241,j*209,-413)
            beam(upper,low,15,L,7)
            ball(low,24,G,7,3)
            beam((k*79,j*76,-191),(k*349,j*146,-481),9,A,7)
        beam((k*274,-243,-411),(k*274,243,-411),16,G,8)
    # Hoisted glass found under the dunes. Mineral edges are cut rather
    # than smooth. A yellow striped counterweight sits below the carriage.
    cornice((0,0,0),439,319,-616,225,674,448,M)
    cube((0,0,-411),(706,488,46),G)
    for k in [-1,1]:
        for i in range(6):
            p=((i-2.5)*94.,189*k,-577)
            q=((i-2.5)*116.,232*k,-432)
            beam(p,q,18,C if i%2 else L,6,25)
        for x in [-148,148]:
            beam((x,236*k,-478),(x,249*k,-422),21,F,7)
        disc((304*k,0,-476),86,39,L,10)
        disc((338*k,0,-476),58,49,Q,8)
        beam((183*k,0,-629),(302*k,0,-483),23,G,5)
    for i in range(9):
        t=i*2.3
        p=polar(161+32*cos(i),t,-456)
        h=103+97*(1.+sin(1.+i))
        contour(p,[(0,0,0,66,71),(31,11,.69*h,94,83),(52,22,h,16,11)],5,L if i%2 else F,.104)
        if i%2:beam(offset(p,23,0,h*.4),offset(p,49,19,h),9,I,5,3.)
    for j in range(-4,5):cube((45*j,0,-630),(37,313,51),C if j%2 else G)
    hoop((0,0,-692),168,23,41,L,16)
    pipe((0,0,-689),78,118,M,8)
    pipe((0,0,-747),58,26,Q,10)
    for j in range(5):
        t=2*pi*j/5
        beam(polar(62,t,-665),polar(155,t+.4,-701),13,G,6)
    done()

def rain():
    open_set(2,'vehicle')
    # A swift magnetic single-car parcel train. A four-lobed windscreen
    # and illuminated skids give the silhouette a long forward sweep.
    cube((0,0,-61),(518,136,94),D)
    for j in [-1,1]:
        beam((-298,j*48,-24),(291,j*48,-24),17,L,7)
        for k in (-1,1):cube((k*221,j*102,-72),(149,64,81),A)
    cornice((0,0,0),935,284,-438,153,1021,361,D)
    cornice((-32,0,0),952,367,-286,103,831,341,B)
    cornice((-68,0,0),827,341,-184,99,742,196,M)
    cube((-124,0,-308),(768,344,202),L)
    for j in [-1,1]:
        cube((-87,186*j,-306),(659,19,122),D)
        for k in range(10):
            x=-401+k*64
            cube((x,j*194,-295),(51,18,93),F if k%2 else L)
            cube((x,j*207,-267),(49,16,21),S if k%4==0 else I)
        beam((-409,199*j,-391),(360,199*j,-391),13,B,5)
        beam((339,199*j,-391),(484,132*j,-306),12,Q,7)
        beam((230,156*j,-155),(444,173*j,-243),18,C,5)
        for k in [-1,1]:
            p=(319*k,j*151,-459)
            beam(offset(p,-142),offset(p,148),47,M,8)
            beam(offset(p,-142,-6*j,-32),offset(p,138,-6*j,-32),24,F,6)
        for x in [-367,-326,-284]:cube((x,j*183,-224),(22,37,99),C)
    for k in [-1,1]:
        cube((435*k,0,-361),(69,246,107),D)
        for j in [-1,0,1]:
            disc((469*k,78*j,-361),32,38,A,11)
            disc((492*k,78*j,-361),16,22,Q,8)
    logo(2,(512,0,-296),92,S,C)
    for j in range(9):cube((59*j-236,0,-441),(28,196,29),A)
    done()
