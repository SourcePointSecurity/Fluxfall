"""Brass Isles. Original articulated guardians, statuary and the contract portraits.
Build with Blender -b --factory-startup --disable-autoexec -t 2 --python-exit-code 1
--python Art/BrassIsles.py -- --portraits. Coordinates in cm. X toward the player.
The rig table is shared between the authored Blender animation and the runtime.
"""
from pathlib import Path
import sys, math
from math import sin,cos,pi,sqrt,radians
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Zephyr as z
from Zephyr import beam,band,pipe,arc,ball,cube,spokes,leaf,add,sub,mul,unit,polar,tr,strip
from Zephyr import D,M,A,I,C,G,L,F,B,S,Q
names=['hart','crab','dragon']
titles=['Glass Hart','Cinder Crab','Monsoon Dragon']
colors=['071526 2d495c 6c91a2 f6f3d5 d98566 f4bf69 176d76 6eddca c54f79 fff0ff ff355c',
        '1a1424 422b42 744346 ead492 df4732 f1ac41 871f37 f78a40 6c8994 fff0ff ff355c',
        '0e1030 243a71 5264ac e7f5ed aa4c81 f4bb69 296b92 51deeb ab98fa fff0ff ff355c']
parts=[[],[],[]]
def begin(k,name):
    z.setup(k,name)
    z.stem='brassisl_'+names[k]+'_'+name
    z.colors=colors[k].split()
def finish():
    assert all(z.colors[v][0:2]!='ff' or v in (Q,S) for v in z.groups)
    z.write((0,0,0))
def piece(k,name,parent=-1,at=(0,0,0),rot=(0,0,0),motion='Fixed',index=0):
    # Reflections use an inherited Y scale. Children inherit the parent handedness.
    p=parts[k]
    assert parent<len(p)
    p.append((name,parent,at,rot,motion,index))
    return len(p)-1
def body(rings,col,n=14,axis=0):
    vertices=[]
    for x,y,h,r,d in rings:
        for a in spokes(n):
            vertices.append((x,y+r*cos(a),h+d*sin(a)) if axis==0 else (x+r*cos(a),y+d*sin(a),h))
    z.extrusion(vertices,len(rings),n,col)
def fang(p,q,r,c,n=7):
    beam(p,q,r,c,n,.38)
def curve(path,radii,col,n=9):
    for a,b,u,v in zip(path,path[1:],radii,radii[1:]):
        beam(a,b,u,col,n,v)
    for a,r in zip(path[1:-1],radii[1:-1]):
        ball(a,r*1.04,col,n,4)
def pivot(x,y,h,r,depth=6):
    for a,b,w,c in [(-depth,depth,r,D),(0,depth+2,r*.9,G),(depth+1,depth+3,r*.68,M),
                    (depth+2,depth+4,r*.41,I),(depth+3,depth+4.5,r*.23,L)]:
        beam((x,y+a,h),(x,y+b,h),w,c,12)
def rondel(x,y,h,r,col=Q,spikes=8):
    for k,(a,d,c) in enumerate([(1,5,M),(.92,3,G),(.8,3,D),(.67,4,I),(.59,5,L),(.43,6,col)]):
        beam((x+k*1.84-3,y,h),(x+k*1.84+d-3,y,h),r*a,c,18)
    for a in spokes(spikes):
        beam((x+1,y+r*.78*cos(a),h+r*.78*sin(a)),(x+4,y+r*.78*cos(a),h+r*.78*sin(a)),.066*r,G,6)
    ball((x+12,y,h),(r*.32,r*.38,r*.38),col,10,5)
def gill(p,angle,w,h,s,c):
    leaf(p,angle,w,6*s,h,4*s,c)
    leaf(add(p,(0,0,s*1.1)),angle,w*.89,1.85*s,h*.89,5*s,G)
def edge(origin,a,b,h,c):
    # A ridge above and below each pennant reads as a folded sheet in silhouette.
    u,v=a,b
    n=unit(z.cross(sub(u,origin),sub(v,origin)))
    p=mul(add(origin,add(u,v)),1/3.)
    first=len(z.pts)
    z.pts.extend([origin,u,v,add(p,mul(n,h)),sub(p,mul(n,h))])
    for i in range(3):
        z.tri(first+i,first+(i+1)%3,first+3,c)
        z.tri(first+(i+1)%3,first+i,first+4,c)
def hart():
    k=0
    begin(k,'body')
    body([(-94,0,-3,13,17),(-82,0,-1,26,26),(-63,0,0,31,31),(-38,0,1,23,24),
          (-19,0,-1,25,31),(5,0,0,34,40),(22,0,4,28,35),(35,0,11,19,18)],D,20)
    for j in range(9):
        x=-80+j*10
        r=(23,27,26,23,23,24,27,30,35)[j]
        body([(x-11,0,6,r-2,r-3),(x-3,0,7,r+2,r),(x+3,0,7,r-2,r-4)],(L,A,L,I)[j%4])
        for s in [-1,1]:
            gill((x,s*9,r),pi-s*.94,25,4,.89,I if j%3 else F)
            beam((x,s*(r*.96),-3),(x+7,s*(r-3),-14),1.18,G)
    for x in [-69,12]:
        for s in [-1,1]:
            ball((x,s*22,3),(21,13,28),I,12,6)
            ball((x,s*31,7),(13,6,18),L,10,5)
            for i in range(4):
                p=(x+4,s*(30+i),10-i*5)
                gill(p,pi-s*.41,31,-6,.99,C if i==2 else I)
    for j in range(4):
        gill((-80,0,12-j*3),pi+(.24*(j-1.5)),46-j*3,-19+7*j,1.3,F if j%2 else I)
    finish()
    begin(k,'collar')
    body([(2,0,-13,24,24),(5,0,8,28,27),(14,0,26,20,20),(20,0,45,14,14)],M,18,1)
    for j in range(5):
        x,h,r=j*4,j*9,25-j*2
        pipe((x,0,h),r,9,I if j%2 else L,14,r-1)
        pipe((x,0,h-3),r+2,2,G,14)
        for s in [-1,1]:
            gill((x,s*(r-7),h+6),pi-s*.24,47-j*2,13,1.6,F if j==2 else I)
            gill((x+11,s*(r-13),h+2),pi-s*1.24,31,-18,1.34,L if j%2 else I)
    for s in [-1,1]:
        fang((22,s*14,0),(35,s*3,-36),6.5,G)
    rondel(25,0,0,14.5)
    finish()
    begin(k,'head')
    body([(-24,0,3,5,9),(-16,0,4,17,21),(0,0,0,21,23),(15,0,-2,18,18),
          (27,0,-8,11,14),(46,0,-16,10,8)],I,18)
    body([(8,0,-2,16,11),(20,0,-5,16,14),(37,0,-12,10,9),(46,0,-15,11,7)],L,12)
    ball((46,0,-15),(7,11,5),D,12,5)
    for s in [-1,1]:
        ball((14,s*14,1),(12,7,8),D,12,5)
        ball((17,s*19,2),(8,3,3),Q,10,5)
        beam((5,s*17,10),(27,s*10,6),3,G,6,1.2)
        fang((-8,s*10,6),(-43,s*36,20),8,I)
        gill((-15,s*17,9),pi-s*.72,37,16,1.5,L)
        fang((20,s*10,-14),(28,s*15,-34),3.2,G)
        for j in range(4):gill((-2,s*19,3-5*j),pi-s*.38,24+j*2,-11,1,L if j%2 else I)
    rondel(13,0,12,10)
    beam((-3,0,18),(21,0,9),2.7,G)
    finish()
    begin(k,'antler')
    path=[(0,0,0),(-10,9,17),(-17,36,32),(-10,58,55),(-2,62,76),(10,57,89)]
    curve(path,[7,6,5,4,2.7,.46],G,10)
    for j,(start,end) in enumerate([(path[1],(15,18,55)),(path[2],(-8,28,75)),
                     (path[2],(-17,79,58)),(path[3],(19,44,78)),(path[3],(6,82,91))]):
        b=add(mul(add(start,end),.5),(-6,5,-4))
        curve([start,b,end],[4,3,.53],I,9)
        beam(b,add(b,(1,1,4)),3.6,G,8)
        ball(add(b,(0,0,4)),2.9,Q,8,4)
        gill(b,1.3+j*.26,12,19,1,F)
        if j in [2,3]:
            q=add(b,(3,6,-18))
            beam(b,q,.82,G,6)
            ball(q,(3.3,3.3,6.2),L,7,4)
            beam(q,add(q,(0,0,-12)),3,Q,5,.5)
    for j in range(3):
        pipe((-j*2,2*j,3*j),8-j*.34,1.8,L if j%2 else I,12)
    finish()
    begin(k,'haunch')
    ball((0,0,-6),(13,12,20),I,14,6)
    beam((0,0,0),(0,0,-34),11,M,12,7)
    beam((-1,0,-4),(-3,0,-27),11,L,10,7)
    for h,r in [(-15,11),(-27,8),(-31,8)]:
        pipe((0,0,h),r,2,G,12)
    pivot(0,5,0,9)
    for i in range(3):gill((3,5,-8*i),pi-.25,24,7,1,F if i==0 else I)
    finish()
    begin(k,'shin')
    pivot(0,0,0,8)
    beam((0,0,0),(3,0,-34),6.8,M,10,3.7)
    beam((3,0,-7),(6,0,-32),5,I,8,3)
    for i in range(4):pipe((3,0,-23-i*3),5.3,1.2,G,10)
    body([(2,0,-43,9,6),(3,0,-37,8,6),(2,0,-31,5,5)],D,12,1)
    for side in [-1,1]:beam((5,side*2,-36),(12,side*3,-42),3.5,G,8,4)
    finish()
    begin(k,'crown')
    for r,col in [(38,G),(34,L),(33,S)]:
        for a in spokes(4):band((0,0,0),r,a+.048,a+pi*.5-.048,1.85,2.1,col,15)
    for j,a in enumerate(spokes(16)):
        p=(0,37*cos(a),37*sin(a))
        end=(0,(51 if not j%4 else 44)*cos(a),(51 if not j%4 else 44)*sin(a))
        beam(p,end,3.7,I if j%2 else G,4,.55)
        ball(p,1.89,Q,6,3)
    finish()
    piece(k,'body',motion='Breath')
    piece(k,'collar',0,(8,0,11),motion='Neck')
    piece(k,'head',1,(23,0,43),motion='Gaze')
    for s in [1,-1]:piece(k,'antler',2,(-7,s*10,14),motion='Rake',index=s)
    piece(k,'crown',1,(-20,0,34),motion='Spin')
    for i in range(4):
        s=1 if i%2==0 else -1
        leg=piece(k,'haunch',0,(-68 if i<2 else 9,s*23,-4),(12 if i<2 else -9,0,0),'Trot',s*(1+i//2))
        piece(k,'shin',leg,(0,0,-34),(-11 if i<2 else 11,0,0),'Knee',s*(1+i//2))

def crab():
    k=1
    begin(k,'body')
    body([(0,0,-50,27,36),(0,0,-39,43,49),(0,0,-26,54,66),(0,0,-9,60,74),
          (0,0,5,56,62),(0,0,14,44,45)],M,24,1)
    for i in range(8):
        t=pi*.25*i
        p=tr((40,0,0),t)
        v=tr((61+14*abs(sin(t)),0,3),t)
        beam(p,v,22,A if i%2 else C,7,12)
        gill(add(p,(0,0,12)),t,37,11,1.72,G if not i%2 else C)
        for j in [-1,1]:
            u=add(tr((55,9*j,-5),t),(0,0,2))
            fang(u,add(u,polar(21,t+.13*j,4)),5,I)
        ball(add(v,(0,0,-6)),4.4,Q,7,4)
    for j in range(7):
        h=-11-j*4
        beam((53-j,(-1)**j*12,h),(54-j,(-1)**(j+1)*12,h),2.7,G if j in (0,6) else D,7)
    for s in (-1,1):
        fang((44,s*26,-17),(69,s*8,-48),8,I)
        for i in range(3):
            beam((32,s*(31+i*5),-19+i*5),(63,s*(24+i*7),-17+i*5),3.8,C,7,2.1)
            ball((63,s*(24+i*7),-17+i*5),3.65,Q,7,5)
    finish()
    begin(k,'furnace')
    for h,r,r2,w,t in [(4,42,54,15,D),(12,55,52,7,G),(18,49,40,10,L),(27,38,42,14,C),
                       (34,42,41,4,G),(38,35,33,6,D),(42,28,27,4,F)]:
        pipe((0,0,h),r,w,t,24,r2)
    for i,a in enumerate(spokes(12)):
        v=polar(51,a,12)
        q=polar(39,a,38)
        beam(v,q,6.3,A if i%2 else M,6,4.6)
        beam(add(v,polar(4,a+.16)),add(q,polar(3.7,a+.16,-7)),2,Q if i%2 else G,6)
        ball(add(q,(0,0,2)),3.5,G,8,3)
        p=polar(18,a,39)
        fang(p,add(p,(-15,0,21+12*(i%3))),7,F if i%2 else S)
    for s in [-1,1]:
        for j in range(3):
            x,y,v=-27+16*j,s*(29+6*j),2+j
            beam((x,y,8),(x-8,y*1.22,52+v*3),10,M,9,7)
            for h,r,c in [(46,9,G),(52,10,C),(57,8,D),(59,7,Q)]:
                pipe((x-8,y*1.22,h+v),r,5,c,10)
    finish()
    begin(k,'mask')
    ball((-9,0,1),(23,40,33),D,16,7)
    for s in [-1,1]:
        beam((-5,s*9,-18),(12,s*30,21),9,C,8,16)
        beam((0,s*17,7),(12,s*31,37),11,L,8,4)
        ball((15,s*31,24),(9,9,7),G,12,5)
        ball((21,s*31,24),(6,8,5),Q,12,5)
        fang((-3,s*28,8),(22,s*49,40),6,I)
        for j in range(4):
            gill((-3,s*26,13-j*7),s*1.58,28+j*4,-9,1.24,C if j%2 else I)
    rondel(13,0,0,23,Q,10)
    for i,a in enumerate(spokes(10)):
        band((16,0,0),24.4,a+.045,a+.45,5.5,4,C if i%2 else I,7)
    finish()
    begin(k,'arm')
    pivot(0,4,0,17,13)
    beam((0,0,0),(16,43,0),15,M,10,12)
    for i in range(5):
        beam((i*3,10+i*6,0),(3+i*3,15+i*6,1),16,C if i%2 else A,10,14)
        fang((i*3,i*7+12,9),(i*3-12,i*7+20,26),5,I)
    ball((17,44,0),15,G,12,5)
    finish()
    begin(k,'claw')
    body([(-15,1,0,12,16),(3,1,0,21,25),(24,0,0,24,30),(43,0,1,18,24),(55,0,5,14,21),
          (72,-3,15,12,14),(87,-8,17,9,10),(104,-12,-3,3,2)],C,16)
    for j in range(6):
        x=j*13
        gill((x,12,16),pi-.47,27-j,15,1.8,I if j%3==0 else A)
        p=(x,15+9*sin(j*.6),-4+3*j)
        beam(p,add(p,(8,1,4)),3.4,G)
        beam(add(p,(8,1,4)),add(p,(9,1,-6)),1.8,S,6)
    pivot(29,17,2,17,6)
    for x in range(58,90,8):
        fang((x,-2,11),(x+1,-3,-8+(x-58)*.24),4,I)
    finish()
    begin(k,'thumb')
    curve([(0,0,0),(19,0,-13),(34,-2,-15),(55,-10,-6),(65,-12,14)],[13,14,12,9,1.4],L,11)
    for j in range(4):
        fang((14+10*j,0,-10),(19+10*j,-3,6),5.5,I)
        beam((7+j*12,9,-15),(11+j*12,10,-15),3.6,G)
    pivot(0,5,0,11,8)
    finish()
    begin(k,'thigh')
    curve([(0,0,0),(0,17,9),(0,49,17)],[11,13,10],C,10)
    for j in range(4):
        p=(0,10+j*10,6+j*4)
        gill(p,pi*.5,9,20-j*2,1.03,G if j%2 else C)
        beam((8,p[1],p[2]),(9,p[1]+6,p[2]+2),1.7,F)
    pivot(0,44,17,9,5)
    finish()
    begin(k,'hook')
    curve([(0,0,0),(0,13,-26),(0,14,-43),(0,5,-65),(0,-6,-78)],[11,8,6,4,.92],A,10)
    beam((0,3,-7),(0,13,-29),11,C,8,7)
    beam((0,14,-40),(0,11,-49),7.5,G,8,7)
    fang((0,12,-51),(0,-6,-78),6.2,I)
    gill((0,20,-38),pi*.5,7,27,1.35,C)
    finish()
    piece(k,'body',motion='Bellow')
    piece(k,'furnace',0,(-10,0,6),motion='Spin')
    piece(k,'mask',0,(39,0,17),motion='Gaze')
    for s in [-1,1]:
        arm=piece(k,'arm',0,(16,s*44,-13),motion='Reach',index=s)
        claw=piece(k,'claw',arm,(20,42,0),(13,5,2),'Pinch',s)
        piece(k,'thumb',claw,(42,1,-16),motion='Snap',index=s)
    for j in range(4):
        for s in [-1,1]:
            thigh=piece(k,'thigh',0,(-45+j*20,s*(32+13*sin(j*pi/3)),-25),(0,44-26*j,0),'Scuttle',s*(j+1))
            piece(k,'hook',thigh,(0,48,17),motion='Hook',index=s*(j+1))

def dragon():
    k=2
    begin(k,'body')
    body([(-83,0,1,19,16),(-67,0,-2,25,26),(-28,0,-4,29,30),(-6,0,1,41,41),(18,0,8,32,36),(36,0,17,19,23)],M,20)
    for i in range(10):
        x=-72+10*i
        r=23+14*math.exp(-((x+10)**2)*.0007)
        body([(x-7,0,3,r,r),(x-4,0,3,r+2,r+3),(x+4,0,3,r-1,r-2)],A if i%2 else L)
        for s in [-1,1]:
            gill((x,s*14,r-4),pi-s*.61,31,9,1.26,F if i%2 else I)
            gill((x,s*11,-r+7),pi-s*.65,24,-11,.97,G if i%3==0 else B)
        gill((x,0,r-1),pi,22,21+i*1.5,1.55,C if i%3 else I)
    finish()
    begin(k,'neck')
    for j in range(5):
        p=(j*4,0,j*8)
        pipe(p,26-j*2,15,M,14,22-j*2)
        pipe(add(p,(0,0,4)),27-j*2,2.1,G,14)
        for s in (-1,1):
            gill(add(p,(-8,s*9,6)),pi-s*.9,36,-18+j*2,1.5,I if j%2 else F)
            gill(add(p,(1,s*14,6)),pi-s*.32,38,5,1.9,B if j%2 else A)
    rondel(28,0,11,17)
    finish()
    begin(k,'head')
    body([(-33,0,0,13,16),(-9,0,2,27,25),(6,0,1,29,22),(16,0,0,20,16),(31,0,-7,17,10),
          (44,0,-6,21,13),(52,0,-8,11,8)],I,18)
    ball((42,0,-6),(13,20,12),L,12,6)
    for s in [-1,1]:
        ball((45,s*10,3),(6,6,4),D,9,4)
        ball((13,s*19,5),(12,10,11),D,14,6)
        ball((20,s*22,6),(9,7,6),Q,12,5)
        beam((25,s*20,11),(28,s*23,3),1.24,D,6)
        for j in range(4):
            x,h=21-j*7,12+3*j
            gill((x,s*12,h),s*(2.22+j*.18),48+j*3,13-j,1.6,I if j%2 else F)
            gill((-4,s*22,h-24-j*3),s*(2.13+j*.1),38+j*3,5-j*3,1.8,I if j%2 else F)
        curve([(-11,s*13,15),(-36,s*23,29),(-54,s*32,30),(-75,s*46,58)],[8,6,5,.55],G,10)
        fang((-35,s*23,27),(-45,s*25,57),4,G)
        fang((41,s*13,-13),(39,s*15,-31),4.72,I)
        for j in range(4):fang((17+j*5,s*13,-12),(17+j*5,s*13,-22),2.7,G)
        curve([(42,s*13,-7),(54,s*22,-8),(58,s*50,-1),(21,s*65,-12),(-15,s*63,-16),
               (-42,s*55,-8)],[3.7,2.43,2.1,1.84,1.42,.48],G,7)
    rondel(14,0,16,12)
    finish()
    begin(k,'jaw')
    body([(0,0,0,9,5),(17,0,-2,16,5),(39,0,-2,15,5),(49,0,1,14,4)],C,12)
    beam((3,0,-2),(47,0,-2),7,I,9)
    ball((26,0,3),(18,9,5),Q,8,4)
    for s in [-1,1]:
        beam((6,s*10,-4),(46,s*12,0),5,I,7)
        for j in range(4):fang((24+j*6,s*12,1),(20+j*6,s*11,10),2,I)
        gill((45,s*9,-3),s*2.4,29,-24,1.3,I)
    finish()
    begin(k,'plume')
    body([(-31,0,1,18,16),(-28,0,1,22,20),(-15,0,0,23,22),(0,0,0,20,19),(7,0,0,17,16)],L)
    beam((-18,0,0),(-14,0,0),23,G,16)
    for j in range(7):
        a=2*pi*(j+.5)/7
        p=(-12,18*sin(a),18*cos(a))
        gill(p,pi-.48*sin(a),31,12*cos(a),1.49,F if j%2 else I)
        ball(p,3.9,Q if not j%3 else B,7,3)
    gill((-11,0,15),pi,36,23,2.4,C)
    finish()
    begin(k,'fin')
    for i in range(11):
        t=(i-5)*.16
        gill((0,0,0),pi+t,93-abs(i-5)*6,5+21*cos(4*t),2.54,[I,C,F][i%3])
    finish()
    begin(k,'spar')
    curve([(0,0,0),(-2,33,25),(9,64,33),(22,92,40)],[12,10,7,6],G,12)
    for j in range(7):
        v=j/7
        p=(-5+23*v*v,92*v,45*v)
        gill(p,pi-.4,74+j*4,-32+4*j,2.3,I if j%2 else F)
        beam(add(p,(1,0,5)),add(p,(-42,12,3)),3.54,M,7,1.36)
    ball((22,92,40),11,L,14,6)
    ball((29,92,44),6.6,Q,10,5)
    finish()
    begin(k,'wing')
    path=[(0,0,0),(-9,38,12),(-47,88,21),(-102,118,27)]
    curve(path,[8,7,5,.46],G,10)
    for i in range(14):
        t=i/13
        p=(-11*t-48*t*t,t*96,t*26)
        q=(-105-20*sin(t*4),104*t+36,-30+t*50)
        b=(-102-20*sin((t+.1)*4),104*(t+.112)+36,-30+(t+.1)*50)
        edge(p,q,b,.92,F if i%4 else L)
        gill(p,pi-.27-t*.4,159-t*61,-45+t*67,2.53,[I,B,A,F,L][i%5])
        gill(add(p,(3,0,5)),pi-.24-t*.42,113-t*53,-28+t*48,1.72,I if i%2 else A)
        if not i%2:ball(add(p,(3,0,8)),4,S,7,3)
    finish()
    begin(k,'talon')
    curve([(0,0,0),(-29,15,-24),(-6,22,-58),(14,22,-61)],[11,9,7,8],A,12)
    pivot(-27,17,-23,10)
    for i in [-1,0,1]:
        a=(12,23+i*6,-61)
        curve([a,add(a,(12,i*6,-5)),add(a,(9,i*6,-17))],[4,3,.56],I)
        gill((-25,17+i*4,-18),pi-i*.25,29,-21,1.2,G)
    finish()
    piece(k,'body',motion='Soar')
    piece(k,'neck',0,(10,0,16),motion='Neck')
    piece(k,'head',1,(16,0,34),motion='Gaze')
    piece(k,'jaw',2,(1,0,-12),motion='Roar')
    parent=0
    for i in range(7):
        parent=piece(k,'plume',parent,(-72 if not i else -27,0,1),motion='Tail',index=i)
    piece(k,'fin',parent,(-21,0,0),motion='Tail',index=7)
    for s in [-1,1]:
        wing=piece(k,'spar',0,(-17,s*21,11),motion='Fan',index=s)
        piece(k,'wing',wing,(22,92,40),motion='Feather',index=s)
        piece(k,'talon',0,(4,s*18,-15),motion='Grab',index=s)
        piece(k,'talon',0,(-66,s*15,-12),(-22,0,0),'Grab',s*2)

def specs(k):
    out=[]
    for j,(name,parent,p,r,m,i) in enumerate(parts[k]):
        flip=out[parent][6] if parent>=0 else False
        reflect=flip or (i<0 and m in ('Rake','Trot','Reach','Scuttle','Fan','Grab'))
        sign=-1 if reflect else 1
        scale=1-.082*i if m=='Tail' else 1.
        if flip:p=(p[0],-p[1],p[2])
        if m=='Tail' and i>0:p=mul(p,1-.082*(i-1))
        r=(r[0],sign*r[1],sign*r[2])
        out.append(('brassisl_'+names[k]+'_'+name,parent,p,r,m,i,reflect,scale))
    return out

def export():
    motions=sorted(set(t[4] for k in range(3) for t in specs(k)))
    code=['// Generated by Art/BrassIsles.py. Parent-before-child joint references.',
      '#pragma once','namespace BrassIsles {','enum class EDrive:int {'+', '.join(motions)+'};',
      'struct FSocket {const char* Model;int Parent;float X,Y,Z,Pitch,Yaw,Roll;EDrive Drive;int Index;bool Mirror;float Size;};']
    for k in range(3):
        code+=['constexpr FSocket Sockets%d[]={'%k]
        seen=set()
        for j,(name,parent,p,r,m,i,flip,scale) in enumerate(specs(k)):
            assert name in z.totals and parent<j
            seen.add(name)
            vals=','.join('%.4ff'%v for v in p+r)
            code.append(' {"%s",%d,%s,EDrive::%s,%d,%s,%.4ff},'%(name,parent,vals,m,i,str(flip).lower(),scale))
        code.append('};')
        n=sum(z.totals[e[0]] for e in specs(k))
        print('PASS',titles[k],len(specs(k)),'bones',len(seen),'exports',n,'assembled triangles',flush=True)
    code+=['constexpr int Sizes[]={int(sizeof(Sockets0)/sizeof(FSocket)),int(sizeof(Sockets1)/sizeof(FSocket)),int(sizeof(Sockets2)/sizeof(FSocket))};',
           'constexpr const FSocket* Parts[]={Sockets0,Sockets1,Sockets2};',
           'constexpr const char* Files[]={']+[' "'+n+'",' for n in sorted(z.totals)]+['};','}']
    footer='\n'.join(code)+'\n'
    target=z.root/'Source/Flux/IsleSockets.h'
    if not target.exists() or target.read_bytes()!=footer.encode():target.write_bytes(footer.encode())
    print('PASS',len(z.totals),'models',sum(z.totals.values()),'triangles',flush=True)

def pose(k,j,t):
    name,parent,p,r,m,i,flip,scale=specs(k)[j]
    side=-1 if flip else 1
    x,y,h=p;pitch,yaw,roll=r
    # The same motion groups are evaluated against actual gameplay speed,
    # wind-up progress, the attack cooldown and confirmed staggers in UE.
    cycle=(t-1)/30
    a=cycle*3.35
    take=max(0,min(1,(t-46)/42,(106-t)/18))
    flash=max(0,1-abs(t-97)/10)
    stun=max(0,1-abs(t-151)/17)
    gallop=sin(pi*min(1,(t-1)/58))**2
    bob=sin(2*a)
    if m=='Breath':h+=1.2*bob+7*gallop*abs(bob)+3*take-5*stun
    elif m=='Neck':pitch+=3*sin(a)+14*take-20*flash-15*stun;yaw+=5*cos(.46*a)
    elif m=='Gaze':pitch+=-4*sin(a)-17*take+19*flash-8*stun;yaw-=6*cos(.46*a)
    elif m=='Rake':roll+=side*(-3*sin(a)-12*take)
    elif m=='Spin':
        if k==0:roll+=cycle*34+take*47
        else:yaw+=cycle*10+take*40
    elif m in ('Trot','Knee'):
        q=side*(1 if abs(i)==1 else -1)*sin(3*a)
        pitch+=(q*19 if m=='Trot' else min(q,0)*16)*gallop+3*bob
    elif m=='Bellow':h+=bob*2+take*4-7*stun
    elif m=='Reach':pitch+=6*sin(a)-13*stun;roll+=-side*(6*sin(a)+take*29-flash*21-stun*16)
    elif m=='Pinch':pitch+=8*bob+take*31-45*flash
    elif m=='Snap':pitch+=-4-6*sin(a)-34*take+19*flash
    elif m in ('Scuttle','Hook'):
        q=sin(3*a+i*2.47)
        roll+=side*(4*sin(a)+q*gallop*12)*(1 if m=='Hook' else -1)
        yaw+=side*8*cos(3*a+i*2.47)*gallop
    elif m=='Soar':h+=9*bob+6*take-9*flash-24*stun
    elif m=='Roar':pitch+=-4+3*sin(a)-take*28-17*flash
    elif m=='Tail':pitch+=7*sin(a*.8-.46*i)+3;yaw+=10*cos(.44*a-.38*i)
    elif m=='Fan':roll+=-side*(13*sin(a)+13*take-28*flash-15*stun);yaw+=side*7*bob
    elif m=='Feather':roll+=-side*(18*sin(a-1)+19*take-33*flash)
    elif m=='Grab':pitch+=-9+9*sin(a+abs(i))+32*flash
    return (x,y,h),(radians(-roll),radians(-pitch),radians(yaw))

def bake(k):
    import bpy
    from mathutils import Vector,Matrix,Euler
    spec=specs(k)
    rigdata=bpy.data.armatures.new(titles[k])
    rig=bpy.data.objects.new(titles[k],rigdata)
    z.scene.collection.objects.link(rig)
    bpy.context.view_layer.objects.active=rig
    rig.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')
    ids=[];offsets=[];rest=[];items=[]
    for j,(name,parent,where,rotation,mot,i,flip,scale) in enumerate(spec):
        key='J%02d %s'%(j,name.rsplit('_',1)[-1].title())
        ids.append(key)
        bone=rigdata.edit_bones.new(key)
        if parent>=0:bone.parent=rigdata.edit_bones[ids[parent]]
        delta=Vector(where)+(offsets[parent] if parent>=0 else Vector((0,0,0)))
        offsets.append(delta)
        bone.head=delta;bone.tail=delta+Vector((0,10,0))
        bone.use_connect=False
    bpy.ops.object.mode_set(mode='OBJECT')
    for j,(name,parent,where,rotation,mot,i,flip,scale) in enumerate(spec):
        ref=bpy.data.objects[name]
        if ref.parent:
            ob=bpy.data.objects.new(name+'.pair',ref.data)
            z.scene.collection.objects.link(ob)
        else:ob=ref
        ob.parent=rig;ob.parent_type='BONE';ob.parent_bone=ids[j]
        ob.matrix_parent_inverse=Matrix.Identity(4)
        ob.location=(0,-10,0)
        ob.scale=(scale,-scale if flip else scale,scale)
        rest.append(rigdata.bones[ids[j]].matrix_local.copy())
        items.append(ob)
    last={}
    for frame in sorted(set(range(1,182,3))|{46,70,88,97,106,151}):
        for j,(name,parent,where,rotation,mot,i,flip,scale) in enumerate(spec):
            p,e=pose(k,j,frame)
            rel=Matrix.Translation(Vector(p))@Euler(e,'XYZ').to_matrix().to_4x4()
            local=rest[j].inverted()@(rest[parent] if parent>=0 else Matrix.Identity(4))@rel
            pb=rig.pose.bones[ids[j]]
            pb.rotation_mode='QUATERNION'
            q=local.to_quaternion()
            if j in last and last[j].dot(q)<0:q.negate()
            last[j]=q
            pb.rotation_quaternion=q;pb.location=local.translation
            pb.keyframe_insert(data_path='rotation_quaternion',frame=frame,group=ids[j])
            pb.keyframe_insert(data_path='location',frame=frame,group=ids[j])
    rig.animation_data.action.name=titles[k]+' / Patrol, tell, attack, interrupt'
    rig.location=(0,(k-1)*500,118 if k!=2 else 192)
    for t in [1,46,70,88,97,106,151]:
        z.scene.frame_set(t);final=[]
        for j,(name,parent,where,rotation,mot,i,flip,scale) in enumerate(spec):
            p,e=pose(k,j,t)
            v=Matrix.Translation(Vector(p))@Euler(e,'XYZ').to_matrix().to_4x4()
            final.append(final[parent]@v if parent>=0 else v)
            desired=final[j]@Matrix.Diagonal((scale,-scale if flip else scale,scale,1))
            actual=rig.matrix_world.inverted()@items[j].matrix_world
            assert max(abs(desired[r][c]-actual[r][c]) for r in range(4) for c in range(4))<.006,(t,j,ids[j],actual,desired)
    rig.select_set(False)
    return rig

def weathering():
    # A fine brushed surface aligned to each mesh. Material instances in
    # the game use local coordinates for the same reason on moving parts.
    for key,mat in z.mat.items():
        nodes=mat.node_tree.nodes;link=mat.node_tree.links.new
        p=nodes.get('Principled BSDF')
        if key in ('fff0ff','ff355c'):continue
        tc=nodes.new('ShaderNodeTexCoord')
        scale=nodes.new('ShaderNodeVectorMath');scale.operation='MULTIPLY'
        scale.inputs[1].default_value=(.42,1.25,2.6)
        link(tc.outputs['Object'],scale.inputs[0])
        pat=nodes.new('ShaderNodeTexNoise')
        pat.inputs['Detail'].default_value=3.42;pat.inputs['Scale'].default_value=1.18
        link(scale.outputs[0],pat.inputs[0])
        ramp=nodes.new('ShaderNodeValToRGB');base=mat.diffuse_color[:3]
        ramp.color_ramp.elements[0].color=tuple(.34*c for c in base)+(1.,)
        ramp.color_ramp.elements[1].color=tuple(min(1.,c*1.6+.019) for c in base)+(1.,)
        link(pat.outputs['Fac'],ramp.inputs[0]);link(ramp.outputs[0],p.inputs['Base Color'])
        bump=nodes.new('ShaderNodeBump')
        bump.inputs['Strength'].default_value=.25;bump.inputs['Distance'].default_value=.13
        link(pat.outputs['Fac'],bump.inputs['Height']);link(bump.outputs['Normal'],p.inputs['Normal'])
        rough=nodes.new('ShaderNodeMapRange')
        rough.inputs['To Min'].default_value=.14;rough.inputs['To Max'].default_value=.54
        link(pat.outputs['Fac'],rough.inputs[0]);link(rough.outputs[0],p.inputs['Roughness'])
    for k in range(3):
        glow=z.mat['ff355c'].copy()
        glow.name=titles[k]+' / uncharged'
        tint=[(.067,1.,.655,1.),(1.,.208,.027,1.),(.09,.73,1.,1.)][k]
        glow.diffuse_color=tint
        p=glow.node_tree.nodes.get('Principled BSDF')
        p.inputs['Base Color'].default_value=tint;p.inputs['Emission Color'].default_value=tint
        p.inputs['Emission Strength'].default_value=2.45
        for name in set(t[0] for t in specs(k)):
            mesh=z.bpy.data.objects[name].data
            for j,m in enumerate(mesh.materials):
                if m==z.mat['ff355c']:mesh.materials[j]=glow

def studio():
    import bpy
    from mathutils import Vector
    scene=z.scene
    scene.render.engine='CYCLES'
    scene.cycles.device='CPU';scene.cycles.samples=32;scene.cycles.use_denoising=True
    scene.cycles.max_bounces=6
    scene.render.resolution_x=1024;scene.render.resolution_y=896
    scene.render.resolution_percentage=100;scene.render.image_settings.file_format='PNG'
    scene.render.use_stamp=False;scene.render.image_settings.color_mode='RGB'
    scene.world=bpy.data.worlds.new('Isle dusk')
    scene.world.color=(.078,.126,.175)
    for pos,col,power,size in [((255,-196,344),(1,.85,.69),2540000,270),
                                 ((-149,211,225),(.44,.91,1),3550000,190),
                                 ((-161,-250,80),(.62,.38,.95),1270000,155),
                                 ((182,110,-98),(.93,.53,.27),475000,95)]:
        bpy.ops.object.light_add(type='AREA',location=pos)
        light=bpy.context.object
        light.data.color=col;light.data.energy=power;light.data.size=size
        light.rotation_euler=(-light.location).to_track_quat('-Z','Y').to_euler()
    bpy.ops.object.camera_add(location=(610,-277,220))
    cam=bpy.context.object;scene.camera=cam
    cam.data.type='ORTHO';cam.data.ortho_scale=450;cam.data.clip_end=4800
    cam.rotation_euler=(-cam.location).to_track_quat('-Z','Y').to_euler()
    bpy.ops.mesh.primitive_plane_add(size=2)
    flat=bpy.context.object;flat.name='Enamel backdrop'
    flat.parent=cam;flat.scale=(600,600,1);flat.location=(0,0,-1280)
    mat=bpy.data.materials.new('Tidal halo');mat.use_nodes=True
    n=mat.node_tree.nodes;link=mat.node_tree.links.new
    n.clear()
    tc=n.new('ShaderNodeTexCoord');d=n.new('ShaderNodeVectorMath');d.operation='DISTANCE'
    d.inputs[1].default_value=(.5,.52,0)
    link(tc.outputs['UV'],d.inputs[0])
    c=n.new('ShaderNodeValToRGB')
    ramp=c.color_ramp
    ramp.elements[0].color=(.11,.36,.45,1);ramp.elements[1].color=(.003,.009,.023,1);ramp.elements[1].position=.23
    for at,col in [(.092,(.017,.098,.169,1)),(.129,(.006,.036,.074,1)),(.130,(.34,.25,.11,1)),
                   (.131,(.007,.036,.071,1)),(.136,(.006,.032,.064,1)),(.137,(.047,.094,.107,1)),
                   (.139,(.005,.027,.051,1))]:
        ramp.elements.new(at).color=col
    link(d.outputs['Value'],c.inputs[0])
    emit=n.new('ShaderNodeEmission');emit.inputs['Strength'].default_value=.78
    link(c.outputs[0],emit.inputs[0]);link(emit.outputs[0],n.new('ShaderNodeOutputMaterial').inputs['Surface'])
    flat.data.materials.append(mat)
    return cam
def aim(k):
    from mathutils import Vector
    scene=z.bpy.context.scene
    cam=scene.camera
    for j,name in enumerate(titles):
        rig=z.bpy.data.objects[name]
        rig.location=(0,(0 if k==j else 2050*(j+1)),0)
    where,aimpoint,size,t=[((615,-459,174),(-3,0,35),326,39),
                             ((650,-302,232),(22,0,0),397,57),
                             ((313,-582,245),(-70,-36,13),491,69)][k]
    scene.frame_set(t);cam.location=where;cam.data.ortho_scale=size
    cam.rotation_euler=(Vector(aimpoint)-cam.location).to_track_quat('-Z','Y').to_euler()
    z.bpy.context.view_layer.update()
    coords=[cam.matrix_world.inverted()@ob.matrix_world@v.co for ob in z.bpy.data.objects[titles[k]].children for v in ob.data.vertices]
    box=[(min(pt[j] for pt in coords),max(pt[j] for pt in coords)) for j in range(2)]
    size=max(hi-lo if j==0 else (hi-lo)*8/7 for j,(lo,hi) in enumerate(box))*1.142
    cam.location+=cam.matrix_world.to_quaternion()@Vector([sum(b)/2 for b in box]+[0])
    cam.data.ortho_scale=size
    z.bpy.data.objects['Enamel backdrop'].scale=(size*1.5,size*1.5,1.)
def main():
    hart();crab();dragon();export()
    if not z.bpy:return
    import bpy
    for k in range(3):bake(k)
    scene=z.scene
    scene.render.threads=2;scene.frame_start=1;scene.frame_end=180;scene.render.fps=30
    for t,n in [(1,'Patrol'),(46,'Tell'),(88,'Charge'),(97,'Strike'),(106,'Recover'),(151,'Break')]:
        scene.timeline_markers.new(n,frame=t)
    weathering();studio();scene.frame_set(70)
    scene.camera.data.ortho_scale=1730
    scene.camera.location=(1790,-295,448)
    from mathutils import Vector
    scene.camera.rotation_euler=(Vector((0,0,130))-scene.camera.location).to_track_quat('-Z','Y').to_euler()
    bpy.data.objects['Enamel backdrop'].location=(0,0,-2800)
    bpy.data.objects['Enamel backdrop'].scale=(2400,2400,1)
    path=z.root/'Art/BrassIsles.blend'
    bpy.ops.wm.save_as_mainfile(filepath=str(path))
    bpy.ops.wm.open_mainfile(filepath=str(path))
    for k,name in enumerate(titles):
        rig=bpy.data.objects[name]
        assert rig.type=='ARMATURE' and len(rig.pose.bones)==len(specs(k))
        assert len(rig.children)==len(specs(k)) and rig.animation_data.action
    print('PASS reload and 7 pose checks for all rigs and mesh transforms',flush=True)
    if '--portraits' in sys.argv:
        for k in range(3):
            aim(k)
            s=bpy.context.scene
            bpy.data.objects['Enamel backdrop'].location=(0,0,-1280)
            s.render.filepath=str(z.root/'Content'/'Portraits'/f'BrassIsles{k}.png')
            bpy.ops.render.render(write_still=True)
if __name__=='__main__':main()
