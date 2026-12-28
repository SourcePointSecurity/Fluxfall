from Builder import *
def millinery(finish):
    setup(1,'drapery')
    for j in range(-4,5):
        x=j*108.
        h=172+278*(1.-j*j/16)
        cube((26,x,-h/2),(79,112,h),L if j%2 else B)
        gem=((72,x,-h+58))
        ball(gem,(24,17,31),G,5,3)
        beam((0,x,-h),(74,x,-h),13,G,5)
    cube((66,0,0),(111,1022,62),A)
    finish()
    setup(2,'filigree')
    arc((-404,0,0),427,-1.42,1.42,16,1.1,G,11)
    arc((404,0,0),427,pi-1.42,pi+1.42,16,1.15,G,11)
    for i in (-1,1):
        for j in (-1,1):
            beam((i*166,0,0),(i*396,j*243.,0),5,A,4)
            beam((i*198,j*34.,1),(i*444,j*18.,1),6,F,4)
        pipe((i*158,0,0),39,1.31,D,9)
        pipe((i*158,0,1),21,1.24,I,9)
        cube((0,i*465,0),(954,23,1.22),L)
    finish()
    setup(2,'harp')
    for j in range(-4,5):
        h=271.+32*j
        beam((33,98*j,0),(33,98*j,h),13,L if j%2 else G,5)
        ball((33,98*j,h),21,A,5,2)
    for j in [-1,1]:
        beam((54,410*j,0),(54,410*j,271.+147*j),29,I,7)
    beam((54,-460,119),(54,460,420),34,A,8)
    beam((54,-460,0),(54,460,0),35,G,8)
    finish()
    setup(2,'seam')
    for j in range(-3,4):
        cube((130*j,0,0),(94,48,1.2),G if j==0 else A)
        cube((130*j+48,62,0),(19,74,1.3),L)
    cube((0,-58,0),(915,12,1.3),I)
    finish()
    setup(1,'splice')
    cube((0,0,0),(512,19,1.4),D)
    for i in (-1,1):
        beam((0,0,0),(i*152,120,0),7,G,4)
        beam((i*152,120,0),(i*229,8,0),4,A,4)
    finish()
    setup(2,'foot')
    cube((0,0,17),(381,958,34),D)
    for i in range(-4,5):
        cube((21,i*102,66),(143,91,77),A)
        beam((102,i*102,86),(135,i*102,101),29,I if i%2 else L,7)
    finish()
    setup(3,'gill')
    for j in range(-3,4):
        h=279.+160*cos(j*.79)
        beam((8,61*j,0),(8,61*j,h),16,A,5)
        beam((8,61*j,h),(94,61*j,h+45),17,L,5)
        ball((94,61*j,h+45),17,I,5,3)
    cube((29,0,26),(47,451,38),I)
    finish()
    setup(2,'foil')
    for i in range(5):
        beam((0,-550,i*48),(0,550,i*48),21,A if i%2 else M,7)
        beam((0,-311,i*48),(0,-247,i*48),26,G,7)
    for j in [-1,1]:
        cube((37,419*j,93),(52,80,312),M)
        cube((65,419*j,90),(18,71,107),S)
    finish()
    setup(0,'lunette')
    # Traversal leaves the fan dark. Each rib catches fire only on a win.
    for i,t in enumerate(spokes(36)):
        beam(radial(149,t,61),radial(399+19*sin(t*9),t,32),10,A if i%2 else D,6,4)
    disc_at=lambda r,x,c:beam((x,0,0),(x+16,0,0),r,c,48)
    disc_at(317,0,M);disc_at(285,18,D)
    for r in (301,274,218,165):wheel(57,r,9,19,Q if r==274 else A,36)
    for i in range(8):
        t=i*pi/4
        beam(radial(85,t,79),radial(207,t+.54,97),24,L,6,39)
        beam(radial(95,t,94),radial(216,t+.6,118),8,G,6,5)
    ball((128,0,0),(104,99,99),Q,18,8)
    finish()
    setup(2,'vellum')
    disc_at(305,0,D)
    wheel(35,273,13,49,A,41)
    for i in range(19):
        a=(i/18.-.5)*2.4
        beam((42,19*sin(a),-185),(96,212*sin(a),360*cos(a)-124),9,L,5,21)
        if i%3==0:beam((71,24*sin(a),-159),(125,193*sin(a),339*cos(a)-124),9,Q,4,7)
    ball((91,0,-191),(64,68,47),G)
    finish()
