"""The Flooded Theatre. Original opera house, warped scenic carpentry, salt
geodes, living coral and kinetic fly system. Run RunArt.cmd using Blender 5.3.
All lengths local cm. +X faces the audience. +Z up. Duty cycle in TheatreClock.h.
"""
from pathlib import Path
import sys,random
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
from Builder import *
import Builder as kit
def finish():
    j=len(catalog)
    write(((j%10-4.5)*2300,(j//10-3.5)*2300,0))
def offset(c,dx,dy,dz):return add(c,(dx,dy,dz))
def disc(p,r,d,co,n=12):
    beam(offset(p,-.5*d,0,0),offset(p,.5*d,0,0),r,co,n)
def bezel(p,r,w,d,co,n=24):
    hoop(p,r,w,d,co,n,(0,1,0),(0,0,1))
def cap(p,r,h,co,n=12):
    pipe((p[0],p[1],p[2]+h*.5),r,h,co,n,r*.08)
def gem(p,r,w,h,co):
    ring=[]
    for x,m in ((-.3,.31),(0,1.),(.38,.75),(.86,.15)):
        for a in spokes(6):ring.append(offset(p,x*r,w*m*cos(a),h*m*sin(a)))
    extrusion(ring,4,6,co)
def ribbon_yz(points,w,d,col):
    # Controlled planar offset, with a closed rectangular sweep.
    ribpath(points,w,d,col)
def contour(center,rows,r,n,c,twist=0.):
    pts=[]
    for j,row in enumerate(rows):
        x,y,z,rx,ry=row
        for t in spokes(n,twist*j):
            pts.append(add(center,(x+rx*cos(t)*r,y+ry*sin(t)*r,z)))
    extrusion(pts,len(rows),n,c)
def archway(x,z,r,h,t,d,c,parts=16,y=0):
    ribbon_yz([(x,y-r*cos(a*pi/parts),z+h*sin(a*pi/parts))for a in range(parts+1)],t,d,c)
def column(p,r,h,n=12):
    for z0,z1,w,t,col in [(0,.08,1.,1.,D),(.08,.14,.88,.67,A),(.14,.78,.65,.54,I),(.78,.84,.55,.96,A),(.84,.93,.96,.94,M),(.93,1.,1.,1.,I)]:
        beam(offset(p,0,0,h*z0),offset(p,0,0,h*z1),r*w,col,n,r*t)
    for a in spokes(n//2):
        beam(add(p,polar(r*.61,a,h*.17)),add(p,polar(r*.50,a,h*.76)),r*.055,G,4)
def swirl(p,s,w,h,co,r=5):
    pts=[]
    for k in range(15):
        a=k*pi/8
        factor=1.-.046*k
        pts.append(offset(p,0,s*w*factor*cos(a),h*factor*sin(a)))
    ribbon_yz(pts,r,r*1.17,co)
def pendant(p,h,r,co):
    x,y,z=p
    beam((x,y,z),(x,y,z-h*.47),r*.118,A,5)
    contour((x,y,z-h),[(0,0,0,.12,.12),(0,0,h*.23,1,1),(0,0,h*.51,.55,.55)],r,6,co)
    pipe((x,y,z-h*.5),r*.69,r*.4,G,7)
def fan(p,r,co,edge,filaments=False,count=11):
    # Cupped ridged fan, fluting splayed around a central salt pearl.
    for j in range(count):
        a=(j/(count-1)-.5)*2.52
        f=r*(.64+.36*cos(a))
        w=f/count*1.36
        pts=[]
        for step,sw in ((0,.31),(.61,.8),(.90,1.),(1.,.19)):
            c=offset(p,.096*f*sin(step*pi)+2.87*cos(j),f*sin(a)*step,f*cos(a)*step)
            for dx,b in ((.29,0),(0,1),(-.29,0),(0,-1)):
                pts.append(offset(c,dx*sw*w,b*w*sw*cos(a),-b*w*sw*sin(a)))
        extrusion(pts,4,4,co if j%3!=0 else edge)
        if filaments and j%2==0:
            beam(offset(p,w*.31,f*sin(a)*.1,f*cos(a)*.1),offset(p,w*.67,f*sin(a)*.93,f*cos(a)*.93),w*.091,edge,4)
    gem(offset(p,r*.092,0,r*.078),r*.19,r*.14,r*.15,edge)
def reef():
    setup(3,'karst')
    for x,y,r,h,co in [(0,0,706,840,M),(-220,351,499,580,A),(260,-460,401,417,D)]:
        contour((x,y,0),[(0,0,-125,.92,1.),(-34,29,.36*h,1.,.88),(30,-55,.82*h,.74,.8),(95,-50,h,.33,.61)],r,8,co,.12)
    finish()
    setup(3,'spire')
    for j in range(5):
        t=j*1.241
        h=970-j*139
        contour(polar(116+j*13,t),[(0,0,0,129,109),(j*10,38,.52*h,70,114),(j*30,-10,h,9,8)],1.,6,M if j<2 else A,.16)
        pipe(add(polar(116+j*13,t),(.32*j*30,8,.45*h)),105,19,L,6)
    finish()
    setup(3,'grotto')
    contour((0,0,0),[(110,0,-320,.34,.41),(0,0,-136,.98,.85),(0,-36,199,1.02,1.),(0,0,336,.74,.82)],530,8,M,.19)
    for j,t in enumerate(spokes(5)):
        p=polar(288,t,-122)
        beam(p,add(p,(92*cos(t),92*sin(t),-290.-(j%3)*91)),122,A if j%2 else D,5,9)
    finish()
    setup(4,'sailshell')
    for j in range(6):
        p=(j*64-165,43*cos(j),21*j)
        fan(p,316-j*24,B if j%2 else F,I,False,7)
    finish()
    setup(4,'prism')
    for j,t in enumerate(spokes(6)):
        c=polar(57,t)
        b=polar(145,t,229+j*23)
        beam(c,b,44,L if j%2 else F,5,31)
        beam(b,add(b,polar(16,t,93)),31,I if j%2 else S,5,2)
    finish()
    setup(4,'twig')
    # A planar acropora colony with forked buds. The terminal nodes are
    # single emissive faceted beads on otherwise unlit mineral branches.
    for j in range(5):
        t=j*1.256
        last=(0.,0.,2.)
        for i in range(4):
            now=add(last,polar(61+31*(i%2),t+.2*i,103+11*j))
            beam(last,now,29.-i*4,C if i<=2 else B,6,24.-i*4.)
            if i>0:
                tip=add(last,polar(80,t+(-1)**(i+j),61))
                beam(last,tip,14,B,5,7)
                ball(tip,11.,S if i==3 else I,5,2)
            last=now
        ball(last,(15,15,22),I,6,3)
    finish()
    setup(0,'reef')
    for j,t in enumerate(spokes(8)):
        origin=polar(193,t,16.-j)
        ball(origin,(125.,98.,71.),M if j%2 else L,6,3)
        leaf(origin,t,97,39,175.-8*j,37.,F,False)
        leaf(origin,t-.5,111.,21.,72.+j*4,63,C,False)
    finish()
    setup(4,'fan');fan((0,0,0),329,C,B,False,11);finish()
    setup(0,'stipe')
    for j,t in enumerate(spokes(9)):
        leaf((0,0,18.),t,121.,32.,302.-j*13,93,L if j%2==0 else F)
        ball(polar(123,t,320.-j*13),18,S,5,2)
    finish()
    setup(0,'pearl');ball((0,0,11),(36,36,23),S,8,4);hoop((0,0,8),33,8,10,G,9);finish()

def jetty():
    setup(0,'steps')
    for i in range(4):
        x=i*66.-99.
        cube((x,0,1.5),(61,781,1.5),M if i%2==0 else A)
        cube((x+24,0,2.46),(4,746,1.14),D)
    for i in (-1,1):
        cube((0,i*317,3.3),(259,12,1.85),G)
        cube((0,i*339,3.5),(260,4,1.52),I)
    finish()
    setup(0,'traction')
    for s in (-1,1):
        beam((-64,156*s,4),(34,s*4,4),8,S,4)
        beam((-107,156*s,4),(0,s*4,4),5,G,4)
    finish()
    setup(2,'rail')
    cube((0,0,86),(256,32,27),M)
    cube((0,0,100),(256,34,5),G)
    cube((0,0,16),(256,28,23),A)
    for s in (-1,1):
        beam((s*68,0,84),(s*104,0,15),7,I,4)
        cube((98*s,0,54),(14,17,95),L)
    finish()
    setup(2,'finial')
    pipe((0,0,53),19,106,A,6)
    pipe((0,0,109),26,13,G,6)
    ball((0,0,126),17,S,6,3)
    finish()
    setup(2,'pier')
    pipe((0,0,179),73,358,M,9,62)
    for h in [31,210,292,354]:pipe((0,0,h),76-h*.02,17,G if h==354 else A,10)
    for t in spokes(4):beam(polar(63,t,44),polar(59,t,350),6,D,4)
    ball((0,0,379),(46,46,18),S,9,4)
    finish()
    setup(2,'cord')
    for i in range(2):
        stroke([(t*87.,4*i,73*(t/6)**2+43*i+24.)for t in range(-6,7)],8.,A if i else G,5)
    finish()
    setup(2,'ship')
    # Full shallow hull lofted along +X; silver strakes and broken cuddy.
    lengths=[-781,-660,-260,145,535,790]
    for k in range(3):
        pts=[]
        for j,x in enumerate(lengths):
            w=[84,188,227,234,157,19][j]
            z=[108,32,4,0,51,199][j]+k*68
            for s,h in [(1,0),(1,1),(-1,1),(-1,0)]:pts.append((x,s*w*(.76+.08*k+.08*h),z+68*h))
        extrusion(pts,len(lengths),4,(D,L,G)[k])
    for x in (-486,-275,-64,147,358):cube((x,0,231),(129,321,25),A)
    for s in (-1,1):
        stroke([(-732,y*s,z) for y,z in [(62,241),(80,332),(97,471)]],11,I,6)
        pendant((-717,92*s,419),140,28,S)
        beam((420,64*s,240),(580,305*s,290),19,I,8)
    beam((-201,0,216),(-230,0,899),23,M,8,9)
    beam((-503,0,693),(442,0,603),16,G,6)
    beam((-118,0,569),(502,0,294),14,L,5)
    cube((-382,0,349),(304,247,201),L)
    for s in (-1,1):
        cube((-382,123*s,363),(195,8,104),G)
        cube((-382,130*s,363),(172,8,77),S)
    cube((-382,0,464),(343,304,41),M)
    for i in range(3):leaf((-220,1,640-i*40),.02*i,556-i*62.,37,179.,60.,C)
    finish()
    setup(0,'beaconpost')
    column((0,0,0),62,330,8)
    pipe((0,0,411),43,176,S,8)
    for t in spokes(4):beam(polar(44,t,322),polar(55,t,492),7,G,5)
    pipe((0,0,502),73,38,G,8,17);finish()
    setup(2,'buoy')
    ball((0,0,39),(71,71,109),C,9,5)
    hoop((0,0,57),70,16,33,I,11)
    pipe((0,0,170),11,64,G,7)
    ball((0,0,208),17,S,6,3)
    finish()

def architecture():
    for name,width,h,bow,color in [('entrance',496,461,209,1),('portal',483,599,243,2)]:
        setup(color,name)
        for s in (-1,1):
            column((0,(width+62.)*s,0),87,h+33,12)
            gem((63,(width+62.)*s,h-65.),69,64,96,S)
            for j in range(4):
                p=(9+9*j,(width+98+j*29.)*s,457-j*40)
                beam((p[0],p[1],30),p,19,I if j%2 else G,8)
            fan((41,s*(width+85.),h+14),169,L,G,False,7)
        archway(0,h,width,bow,119.,98.,I,22)
        archway(68,h,width-22,bow-24,26.,28.,G)
        archway(62,h,width+29,bow+33,20.,16.,L)
        for a in spokes(28):
            if a<=pi:gem((76,width*cos(a),h+bow*sin(a)),12,14,25,S if a<1.6 else G)
        fan((65,0,h+bow-41),146,L,I,True,9)
        gem((95,0,h+bow),81,86,77,S)
        finish()
    setup(2,'moulding')
    cube((14,0,68),(24,808,139),M)
    for k in (18,120):cube((36,0,k),(33,810,18),G)
    for s in range(-3,4):
        gem((48.,s*102,63),25,35,38,I)
    finish()
    setup(2,'pilaster')
    column((0,0,0),103,954,10)
    for s in [-1,1]:
        swirl((99,74*s,778),s,55,58,A,7)
        beam((64,s*68,90),(54,s*55,702),7,L,5)
    gem((65,0,285),26,21,108,I)
    finish()
    setup(5,'corbel')
    cube((17,0,139),(102,118,266),L)
    for j in range(6):
        cube((36,0,54.+36.*j),(80+22*j,113.+j*3,32),I if j%2==0 else G)
    swirl((157,0,180),1,46,78,C,6)
    finish()
    setup(2,'vault')
    archway(0,-44,846,437,105,70,I)
    archway(0,-44,778,451,44,32,G)
    archway(0,0,680,166,24,28,M)
    for j in range(-6,7):
        y=j*102
        beam((0,y,145.-j*j*2.7),(0,y,393-j*j*4.1),6,A,5)
    pendant((0,0,121),201,32,S)
    finish()
    setup(0,'keystone')
    fan((0,0,-110),282,F,G,True,13)
    for s in [-1,1]:swirl((12,s*144,-72),s,69,55,G)
    gem((42,0,-46),48,28,65,S)
    finish()
    setup(2,'skylight')
    # Broken patterned louver with warm clerestory bars.
    for y in [-305,305]:cube((0,y,0),(1118,60,81),M)
    for x in [-572,0,572]:cube((x,0,0),(51,679,72),A)
    for i in range(-5,6):
        if not i:continue
        cube((102*i,0,32),(70,587,12),L if i%2 else M)
        cube((102*i,0,16),(48,532,9),A)
    hoop((0,0,-65),250,12,24,G,24)
    fan((0,0,-131),135,L,G,False,8)
    finish()
    setup(1,'marquee')
    for s in (-1,1):
        column((0,s*711,0),125,831,16)
        for j in range(3):
            pos=(59,s*(765.+91*j),825.-97*j)
            disc(pos,64,42,G,18)
            gem(offset(pos,29,0,0),61,46,47,I if j==1 else S)
    archway(24,513,627,361,181,146,G,32)
    for k in range(5):
        archway(115,511,573+k*29,296+k*31,22,17,[D,I,L,I,D][k],28)
    cube((132,0,866),(152,1767,123),M)
    for s in (-1,1):cube((200,0,866+s*62),(86,1840,19),A)
    for j in range(-15,16):
        gem((242,56.*j,866),12,10,10,S)
    for j in range(25):
        a=pi*j/24
        gem((136,637*cos(a),510+364*sin(a)),12,13,12,S)
    for s in [-1,1]:
        fan((244,233*s,758),228,C,G,True,13)
        swirl((248,416*s,784),s,107,92,A,11)
    bezel((259,0,784),145,37,82,I)
    bezel((280,0,784),111,15,53,G)
    disc((248,0,784),137,32,B,24)
    gem((284,0,786),80,78,122,S);finish()
    setup(2,'kiosk')
    for h,x,y,delta,col in [(19,510,590,38,M),(87,465,532,108,A),(151,521,582,31,G),(393,511,583,49,L),(434,529,594,28,G)]:
        cube((0,0,h),(x,y,delta),col)
    for s in [-1,1]:
        column((205,s*224,163),23,227,7)
        column((-205,s*224,163),23,227,7)
        cube((-9,s*264,236),(372,18,133),L)
    for j in range(-4,5):
        if abs(j)>1:beam((200,45*j,157),(200,45*j,363),7,A,6)
    for s in (-1,1):
        cube((s*222,0,366),(44,431,41),G)
        gem((s*235,0,91),41,152,32,I)
    disc((257,0,301),75,41,D)
    bezel((281,0,301),69,10,11,G)
    gem((281,0,301),26,23,49,S)
    for j in range(6):
        cube((187,-132+j,172+j*3),(81,47,2.7),B if j==2 else I,.09*j)
    finish()
    setup(1,'roll')
    for j in [-1,1]:
        beam((0,-458,j*52),(0,458,j*52),46,L,12)
        for k in [-1,1]:beam((0,k*451,j*52),(0,k*484,j*52),58,G,9,17)
    cube((32,0,0),(16,900,95),I);finish()
    setup(2,'bench')
    for t in (-1,1):
        for j in (-1,1):beam((37*t,254*j,0),(39*t,242*j,61),13,A,6)
        cube((19*t,0,70),(44,579,18),G)
    cube((-44,0,91),(18,577,68),B)
    for k in [-2,-1,0,1,2]:gem((-33,k*113.,99),11.,35.,9.,A)
    finish()
def fabric(name,w,h,color):
    # 26 folded gores. The lower hem has a hand-cut double scallop.
    count=24 if name=='curtain' else 12
    rows=[(0.,.98),(0.26,.82),(.52,.96),(.81,.8),(1.,.96)]
    faces=[]
    for j in range(count):
        points=[]
        for step,width in rows:
            for k,x in [(0,-1.),(1,-1.),(1,1.),(0,1.)]:
                t=(j+k)/count
                a=t*pi*10+step*.42
                points.append((w*(.036*cos(a)+step**2*.052)+x*1.44-j*.039,(t-.5)*w*width,
                    -step*h+step**3*(h*.033*cos(4*t*pi)+8*cos(a))))
        extrusion(points,len(rows),4,(color if j%4<2 else B))
    beam((0,w*-.535,0),(0,w*.535,0),12,A,9)
    for i in range(-3,4):
        t=i/6+.5
        pendant((w*.088,(t-.5)*w*.92,-.935*h),.097*h,8.,G if i%2 else S)
    for s in (-1,1):
        path=[(w*(.036*cos((s+1)*pi*5+step*.42)+step**2*.052),s*w*.5*size,-step*h+step**3*(h*.033+6)) for step,size in rows]
        stroke(path,w*.011,G,5)
def backstage():
    setup(1,'curtain');fabric('curtain',718.,756.,L);finish()
    setup(1,'partition')
    for k in [-1,1]:
        cube((k*91,0,119),(18,997,237),L)
        cube((k*102,0,232),(22,995,10),A)
        for i in [-410,-277,-140,0,140,277,410]:
            cube((k*106,i,119),(13,9,201),M)
    cube((0,0,111),(181,995,218),D)
    finish()
    setup(0,'mirror')
    disc((27,0,123),120,51,M,18)
    disc((49,0,123),99,31,F,18)
    bezel((64,0,123),110,15,24,G,20)
    for i in range(10):
        a=.32+2.46*i/9
        gem((61,153*cos(a),123+153*sin(a)),27,16,16,S)
    for s in [-1,1]:
        beam((6,s*97,69),(82,s*68,143),5,I,4)
        column((24,s*177,-26),18,246,6)
    cube((38,0,1),(96,415,23),I)
    finish()
    setup(1,'wardrobe')
    cube((-108,0,219),(32,549,438),M)
    for s in [-1,1]:
        cube((0,s*264,214),(262,39,421),L)
        if s==1:
            for i in [0,1,2]:cube((18,0,31+i*193),(229,533,32),A)
        gem((138,s*178,292),21,17,29,S)
    for j in range(-2,3):
        cube((29,91*j,137),(187,63,119+j*11),B if j==1 else L)
        beam((-77,75*j,328),(89,81*j,300),57,G if j==2 else C,9,36)
    finish()
    setup(1,'mask')
    # Half-mask of an eider diver. Twin eye-shaped dark sockets.
    ball((41,0,144),(31,88,115),I,12,6)
    for s in (-1,1):
        gem((63,41*s,156),20,33,16,D)
        gem((76,41*s,156),5,18,9,S)
        swirl((79,87*s,209),s,43,57,G,6)
        gem((49,79*s,209),22,18,74,L)
        for j in range(4):gem((74,s*(29+j*15),98+j*18),9,5,7,A)
    gem((66,0,138),48,21,49,G)
    fan((27,0,218),91,G,I,False,7)
    finish()
    setup(1,'vanity')
    cube((0,0,42),(162,550,84),M)
    cube((0,0,97),(178,598,18),I)
    for s in [-1,1]:
        cube((81,s*139,52),(11,251,46),G)
        gem((94,s*139,53),14,39,13,D)
        for k in range(4):
            pipe((s*13,s*(161+39*k),136),13,59,C if k==0 else L,8)
            pipe((s*13,s*(161+39*k),172),9,21,I,8)
    disc((-38,0,193),89,27,F,24)
    bezel((-22,0,193),93,8,16,G)
    for k in range(9):gem((-14,103*cos(k*pi/8),193+103*sin(k*pi/8)),11,9,9,S)
    finish()
    setup(2,'lamp')
    beam((0,0,0),(45,0,51),11,G,8)
    beam((43,0,46),(43,0,154),38,S,7,29)
    for t in spokes(4):beam(add((43,0,46),polar(38,t)),add((43,0,154),polar(33,t)),5,A,4)
    pipe((43,0,170),48,38,G,8,11)
    finish()
    setup(1,'rack')
    for s in [-1,1]:
        beam((0,s*390,0),(0,s*390,216),12,G,6)
        cube((0,s*381,17),(181,24,32),D)
    beam((0,-393,208),(0,393,208),12,G,7)
    for i in range(-4,5):
        z=56.+11*cos(i)
        beam((0,78*i,226),(0,78*i,179),6,G,5)
        beam((0,78*i,z),(0,78*i,171),44,B if i%2==0 else M,6,63)
        ball((0,78*i,171),(72,45,32),L if i%2 else C,6,3)
    finish()

def machinery():
    setup(2,'winch')
    cube((0,0,51),(495,437,101),M)
    for s in [-1,1]:
        cube((0,s*168,212),(321,35,317),D)
        beam((0,135*s,327),(0,192*s,327),183,G,18)
        for t in spokes(8):
            beam((0,s*205,327),(154*cos(t),s*205,327+154*sin(t)),13,A,6)
        gem((244,s*156,52),17,33,16,G)
        beam((0,s*195,327),(0,s*216,327),43,I,12)
        pipe((186,99*s,173),43,167,A,7)
        pipe((186,99*s,261),22,28,S,7)
    beam((0,-152,327),(0,152,327),128,L,14)
    for k in range(-4,5):beam((0,k*29-7,327),(0,k*29+7,327),149,A if k%3 else G,12)
    finish()
    setup(2,'rope')
    for i in (-1,0,1):
        beam((i*42,12,0),(i*42,12,915),7,D if i else A,6)
    for i in range(3):cube((0,14,167+312*i),(128,36,31),G)
    finish()
    setup(2,'bridge')
    for z in [-78.,78.]:
        cube((0,0,z),(1002,79,36),A)
        cube((0,38.,z),(998,24,17),G)
    for j in range(-4,4):
        a=-69. if j%2 else 69.
        beam((j*124.,0,a),((j+1)*124.,0,-a),14,M,5)
        gem((j*124.,-39.,a),29,25,25,S if j%4==0 else I)
    finish()
    setup(2,'spindle')
    column((0,0,0),87,803,8)
    beam((0,0,779),(0,0,994),69,L,9,36)
    for j in range(3):pipe((0,0,810+j*60),72,18,G,10)
    finish()
    setup(2,'pipe')
    for i in range(-2,3):
        h=641.+175*cos(i*1.33)
        pipe((44,i*102,h/2),41,h,L if i%2 else M,7)
        pipe((44,i*102,h),47,51,G,7,39)
        gem((84,102*i,h-56),17,32,47,A if i%2 else S)
    for z in (136,373):cube((85,0,z),(47,535,36),A)
    finish()
    setup(2,'plate')
    for j in range(4):arc((0,0,0),204,.1+j*pi/2,(j+1)*pi/2-.1,14,1.2,A,8)
    for a in spokes(8):leaf((0,0,0),a,107,9,0,.1,G,False)
    finish()
    setup(2,'stand')
    cube((0,0,91),(386,502,180),M)
    for h in [22,182]:cube((0,0,h),(397,515,19),A)
    cube((0,0,221),(365,479,76),L)
    for s in (-1,1):
        beam((0,197*s,9),(0,197*s,268),37,G,8)
        cube((195,145*s,119),(11,168,27),I)
        gem((201,143*s,127),7,37,16,S)
        cube((112*s,0,259),(45,503,16),D)
    cube((-195,0,108),(22,393,61),D)
    finish()
    setup(2,'support')
    column((0,0,0),103,961,8)
    for k in (-1,1):
        for l in (-1,1):
            beam((22*k,24*l,632),(134*k,134*l,945.),16,A,5)
        pipe((0,0,653.+k*41.),71,24,G,10)
    finish()
    setup(2,'crawl')
    for s in (-1,1):
        cube((0,322*s,224),(177,115,449),M)
        pipe((82,321*s,214),23,427,G,7)
    for k in range(5):
        beam((0,-323,k*66+68),(0,323,k*66+68),28,C if k%2==0 else A,8)
    cube((105,0,165),(32,492,143),D)
    for s in (-1,1):
        cube((127,s*92,165),(14,161,97),L)
        beam((146,s*161,165),(146,s*64,165),8,S,4)
    finish()
def hall():
    setup(4,'nave')
    column((0,0,0),171,946,10)
    for s in (-1,1):
        gem((62,137*s,346),28,62,169,L)
        beam((69,125*s,53),(49,151*s,690),21,A,6)
        swirl((117,126*s,811),s,87,59,G,9)
    finish()
    setup(2,'choir')
    cube((0,0,106),(548,556,212),M)
    for j in range(-3,4):
        h=372+219*(.5+.5*cos(j*.74))
        pipe((-128,76*j,194+h*.5),34,h,L,8)
        pipe((-128,76*j,187+h),37,32,A,8,31)
        gem((-104,76*j,164+h),14,18,24,S)
    for s in (-1,1):
        column((93,230*s,190),49,492,10)
        swirl((104,101*s,514),s,66,91,G,9)
        cube((137,121*s,271),(243,215,118),B)
    cube((227,0,239),(75,467,52),D)
    for k in range(-8,9):cube((256,25*k,274),(51,19,9),I if k%3 else M)
    fan((17,0,327),210,G,I,True,13)
    finish()
    setup(4,'relief')
    disc((6,0,0),172,26,D,18)
    bezel((26,0,0),189,16,23,G,24)
    for s in (-1,1):
        swirl((34,s*143,26),s,65,116,L,9)
        gem((37,s*198,-88),12,15,45,I)
        gem((47,s*134,118),11,14,99,S)
    fan((38,0,-117),221,I,G,True,13)
    finish()
    setup(1,'tribune')
    cube((0,0,35),(320,1008,70),D)
    cube((111,0,89),(83,1004,106),A)
    for j in range(-3,4):
        cube((-21,139*j,91),(183,130,52),L)
        cube((128,139*j,132),(71,132,28),B)
        if abs(j)%2==0:gem((157,139*j,105),23,26,27,G)
    finish()
    setup(1,'balcony')
    cube((165,0,0),(328,992,59),D)
    cube((288,0,116),(39,997,196),L)
    for h in [19.,199.]:cube((315,0,h),(51,1011,32),G)
    for j in (-1,0,1):
        gem((317,301*j,117),32,103,55,I)
        gem((341,301*j,112),15,60,44,C)
        gem((356,301*j,113),6,9,11,S)
        beam((0,301*j,-219),(250,301*j,-16),26,A,6)
    finish()
    setup(4,'shell')
    for j in range(8):
        a=.66*j
        x,y,z=(90+j*31,77*cos(a),77*sin(a))
        bezel((x,y,z),285.-j*24.,55.,48.,L if j%2==0 else G,28)
    gem((331,29,-45),110,81,82,S)
    for j in range(12):
        a=j*.52
        beam((66,231*cos(a),231*sin(a)),(113,422*cos(a+.37),422*sin(a+.37)),29,I,6,4)
    finish()
    setup(2,'chord')
    pipe((0,0,465),89,930,G,10)
    for z in (61,888):pipe((0,0,z),116,37,I,12)
    cube((84,0,719),(32,119,315),D)
    cube((101,0,761),(12,91,131),S)
    pipe((0,0,960),81,116,A,14,102)
    finish()
    setup(2,'pedestal')
    for j in range(4):
        pipe((0,0,j*56+28),361-j*58.,56,M if j%2 else A,14,345-j*58)
    fan((104,0,186),320,I,G,True,17)
    finish()
    setup(0,'radius')
    for a in spokes(6):
        leaf((0,0,0),a,84,12,1.,1.,L,False)
        leaf((0,0,0),a+.24,101,8,1.,1.,G,False)
    hoop((0.,0.,2.),118,7,1.,G,24)
    finish()
    setup(1,'score')
    for r in (-60,0,60):cube((r,0,0),(11,744,1.54),G if r==0 else D)
    for s in [-1,1]:
        cube((0,s*298,0),(182,16,.72),I)
    for s in [-2,-1,0,1,2]:
        pipe((s%2*55,s*75.,.6),19,1.38, A if s%2 else G,8)
    finish()
    setup(2,'box')
    cube((0,0,79),(299,402,153),M)
    cube((0,0,139),(304,406,42),A)
    for s in (-1,1):
        cube((67*s,0,79),(43,411,160),D)
        for d in (-1,1):cube((0,s*198,78+d*46.),(308,21,12),G)
    cube((151,0,88),(9,293,67),D)
    cube((159,0,92),(11,122,36),I)
    finish()
    setup(0,'wave')
    for j in [-1,1]:
        arc((0,0,0),711,pi+j*.18,pi+j*.63,41,6,I,8) if j>0 else arc((0,0,0),709,pi-.63,pi-.18,37,9,F,8)
    finish()
    setup(0,'roundel')
    for i in range(32):
        a=i*pi/16
        leaf((0,0,-.5),a,774.-i%2*181.,22,0,.31,A if i%2 else M,False)
        beam(polar(834,a),polar(906,a),11,I,4)
        arc((0,0,0),928,a+.012,a+.175,16.,1.25,G,6)
    hoop((0,0,1.17),796.,17,2.,G,58)
    hoop((0,0,1.03),261.,9,1.2,I,36)
    finish()
    setup(1,'dial')
    disc((0,0,0),280,91,M,31)
    for k in range(4):bezel((50+k*20,0,0),280-k*49,14,31,G if k%2 else I,36)
    for t in spokes(36):
        beam(radial(247,t,57),radial(278,t,84),6,S if abs(cos(t))<.04 else I,4)
        beam(radial(289,t,0),radial(396+36*cos(6*t),t,32),13,A,5,2)
    gem((117,0,0),77,99,91,S)
    finish()
    setup(0,'ribbon')
    for i in range(3):
        arc((0,0,0),336+61*i,-1.,1.,26,1.,L if i!=1 else G,18)
    finish()
    setup(3,'arch')
    archway(0,0,478,507,88,85,I)
    archway(37,0,429,475,43,31,A)
    for i in range(9):
        a=pi*i/8
        gem((68,478*cos(a),507*sin(a)),35,35,39,G)
    finish()

def kinetic():
    setup(1,'banner');fabric('banner',467,545,C);finish()
    setup(2,'drum')
    disc((0,0,0),114,268,L,18)
    for j in range(-5,6):bezel((j*21,0,0),117,20,17,A if j%3 else G,18)
    for s in [-1,1]:
        disc((s*146,0,0),157,42,A,14)
        bezel((s*168,0,0),143,17,19,I,22)
        for a in spokes(9):beam((171*s,0,0),radial(136,a,171*s),11,G,5)
        disc((175*s,0,0),35,36,D)
    finish()
    setup(2,'door')
    # Counterweighted lift: origin at sill, base slides in a deep slot.
    cube((0,0,335),(112,991,670),M)
    for i in range(-6,7):
        y=75.*i
        cube((0,y,335),(123,66,649),D if i%3 else L)
        for x in [66,-66]:
            beam((x,y,52),(x,y,609),4,G,5)
            gem((x,y,127+(i%3)*79),12,28,42,A)
    for h in [36,291,612]:
        cube((0,0,h),(144,985,41),A)
        cube((0,0,h+25),(139,977,8),I)
    for s in [-1,1]:
        for j in [-1,1]:
            beam((s*84,44*j,64),(s*84,423*j,599),14,G,9)
            beam((s*85,87*j,77),(s*85,459*j,599),6,I,7)
        disc((s*73,0,307),142,42,D,21)
        bezel((s*94,0,307),148,23,27,G,28)
        for a in spokes(16):
            y=197*cos(a);z=307+197*sin(a)
            disc((s*95,y,z),14,26,I,7)
    finish()
    setup(1,'lock')
    # Twin diffraction wheels turn as one on an X bearing, read on both sides.
    for s in [-1,1]:
        for k in range(2):
            bezel((s*(125+12*k),0,0),81+47*k,9,23,G if k else Q,24)
        disc((s*111,0,0),58,36,L,16)
        gem((s*131,0,0),s*39 if s==1 else 39,51,56,Q)
        for j,t in enumerate(spokes(9)):
            beam(radial(63,t,s*121),radial(111,t+.47,s*132),11,Q if j%3==0 else C,5,17)
            beam(radial(112,t+.47,s*132),radial(140,t+.48,s*132),17,I,5,3)
    finish()
    setup(0,'badge')
    hoop((0,0,1),123,14,2,Q)
    hoop((0,0,1),97,7,1.3,G)
    for a in spokes(6):leaf((0,0,0),a,94.,16.,2.,2.,Q,False)
    finish()
    setup(4,'irispoint')
    for j,a in enumerate(spokes(6)):
        leaf((0,0,-47),a,44,16,64,-18,I if j%2 else G)
        leaf((0,0,-47),a+.14,28,18,89,-11,L)
    ball((0,0,20),(24,24,42),Q,9,4)
    hoop((0,0,-19),35,4,6,G,12)
    finish()
    setup(4,'mandala')
    # A moving bell of articulated prisms in the ceiling over the stage.
    for z,r in [(0,420),(-125,311),(-230,160)]:
        hoop((0,0,z),r,39,52,G,32)
        hoop((0,0,z+36),r-8,24,9,I,30)
    for j,a in enumerate(spokes(12)):
        for r,z,b in [(429,0,0),(306,-110,.32)]:
            p=polar(r,a+b,z)
            beam(p,polar(r*.6,a+b,-226),13,L,7)
            pendant(p,340. if r==306 else 201.,32.,Q if j%2 else F)
        beam(polar(411,a,8),polar(110,a+.06,438),12,A,7)
        leaf(polar(181,a,-195),a,521,87,514.,-189.,F if j%2 else B)
        leaf(polar(201,a,-167),a,409,55,374.,-178.,I)
        gem(polar(551,a,89),23,31,47,Q)
    pipe((0,0,441),162,77,M,16)
    finish()
    setup(2,'crown')
    for r,z in [(178,0),(129,80),(67,161)]:hoop((0,0,z),r,19,19,I,22)
    for k,t in enumerate(spokes(16)):
        beam(polar(158,t,13),polar(273,t+.24,468),18,G if k%3 else L,7,5)
        pendant(polar(181,t,0),136,19,S)
    pipe((0,0,376),37,687,G,16)
    finish()
    setup(4,'clapper')
    ball((0,0,-276),(75,75,214),S,14,7)
    for z in [-346,-256,-189]:hoop((0,0,z),86,21,12,G,16)
    for t in spokes(8):
        beam((0,0,-561),polar(103,t,-263),15,A,6,12)
        beam((0,0,-73),polar(103,t,-263),9,I,5)
    pipe((0,0,71),29,306,G,9)
    finish()
    setup(2,'basket')
    for s in (-1.,1.):
        cube((0,s*317,0),(721,39,93),G)
        for k in [-1,1]:
            beam((314.*k,s*315,0),(78.*k,s*106,440),9,M,5)
        beam((0,317.*s,0),(0,317.*s,149),12,I,7)
        beam((0,317.*s,149),(0,26.*s,438),6,A,7)
    for j in range(-4,5):
        cube((79*j,0,0),(71,636,45),A)
        cube((79*j,0,67+23*(j%2)),(62,435,92+33*(j%2)),L if j%3 else C)
    ball((0,0,452),52,G)
    pipe((0,0,726),16,583,D,7)
    for s in (-1.,1.):pendant((0,293.*s,6),183,28,S)
    finish()
    setup(2,'drawer')
    cube((0,0,23),(122,165,46),D)
    for s in [-1,1]:
        cube((0,71*s,39),(121,12,37),G)
        cube((s*53,0,42),(16,158,46),I)
        for j in (-1,1):pipe((52*s,69*j,34),14,68,A,7)
    for j,t in enumerate(spokes(12)):
        ball(polar(38,t,48+(j%3)*5),13,Q if j%2 else G,7,3)
    gem((69,0,34),21,21,15,Q)
    finish()
    setup(1,'lid')
    cube((57,0,6),(118,158,15),L)
    beam((57,-79,16),(57,79,16),33,A,12)
    for s in (-1,1):
        beam((57,s*59,15),(57,s*78,15),39,G,14)
        gem((57,52*s,46),16,14,16,S)
    finish()
    setup(2,'surf')
    for j in range(13):
        t=j*.57
        arc((0.,j*68.,0.),371+83*sin(t),-.41,.41,24+4*(j%2),2.,F if j%2 else I,9)
    finish()
    setup(0,'echo')
    # Defocused caustic strokes. Emissive fragments fall on the opposite
    # sides of each reflecting pool and in the grotto ceiling.
    for j in range(8):
        x=191*cos(1.84*j);y=166*sin(1.84*j)
        arc((x,y,.56*j),137+32*cos(j),j*.73,j*.73+1.7,6+(j%2)*4,.27,Q,8)
    finish()
    setup(2,'goblet')
    contour((0,0,0),[(0,0,0,33,33),(0,0,27,11,11),(0,0,66,8,8),(0,0,112,66,66),(0,0,154,74,74)],1.,10,G)
    for t in spokes(8):leaf(polar(33,t,112),t,64,27,69,17,L)
    ball((0,0,163),(39,39,61),Q,10,5)
    finish()

if __name__=='__main__':
    from House import millinery
    reef();jetty();architecture();backstage();machinery();hall();kinetic();millinery(finish)
    if bpy:
        scene.frame_start=1;scene.frame_end=193;scene.render.fps=24
        for obj in list(scene.objects):
            name=obj.name[6:]
            if name not in ['mandala','crown','clapper','drum','basket','door','lock','banner','lid','irispoint']:continue
            at=obj.location.copy()
            for frame in range(1,194,2):
                a=(frame-1)/192
                t=a*2*pi
                swing=(1.-cos(t))*.5
                obj.location=at
                if name=='drum':obj.rotation_euler.x=t*2.
                elif name=='banner':obj.rotation_euler.y=.071*sin(2*t)
                elif name=='mandala':obj.rotation_euler.z=t
                elif name=='clapper':obj.rotation_euler.x=.083*sin(2*t)
                elif name=='crown':obj.rotation_euler.z=-t
                elif name=='irispoint':
                    obj.rotation_euler.z=-t;obj.location.z+=14*sin(t*3)
                elif name=='basket':obj.location.z+=261*swing
                elif name=='lid':obj.rotation_euler.y=-1.33*swing
                elif name=='door':obj.location.z+=716*swing
                elif name=='lock':obj.location.z+=716*swing;obj.rotation_euler.x=t*2.
                obj.keyframe_insert('rotation_euler',frame=frame)
                obj.keyframe_insert('location',frame=frame)
        scene.frame_set(1)
        bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art/Theatre/Theatre.blend'),compress=True)
    print(len(totals),'models',sum(totals.values()),'unique triangles')
