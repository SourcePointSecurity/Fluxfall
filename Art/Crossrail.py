"""Fluxfall Crossrail. Work in cm with the matching pivots from FExchange.
Blender 5.3 --background --factory-startup --threads 1 --python Art/Crossrail.py
"""
from pathlib import Path
from math import pi, sin, cos
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Zephyr as geo
from Zephyr import beam,cube,arc,pipe,ball,leaf,spokes,add,polar,D,M,A,I,C,G,L,F,B,S,Q

names=['tram','fen','cliff']
swatches=[
    '131f2d 384451 cf5433 f4ebc8 eaa634 ebbf6a 136071 78b9cf c03514',
    '0b2931 13625d a55d37 dcedbe f16276 f2a35e 308443 93bc38 68d9b9',
    '162137 415683 c34231 e4edda e89226 f1c165 28758c 88a9da 305780']
def start(n,kind):
    geo.setup(n,kind)
    geo.stem='crossrail_'+(names[n]+'_'+kind if kind!='pad' else kind)
    geo.colors=(swatches[n]+' fff0ff ff355c').split()

def gate(n):
    start(n,'gate')
    for s in (-1,1):
        base=(0,831*s,0)
        for z,r,h,c in [(24,93,48,D),(68,84,42,M),(103,81,25,G),(123,72,18,D),
                        (279,77,291,A if n==0 else M),(442,79,36,I),(537,74,153,M),
                        (644,86,75,A),(695,92,31,D),(721,81,21,I)]:
            pipe(add(base,(0,0,z)),r,h,c,8)
        for t in spokes(8,pi*.125):
            beam(add(base,polar(73,t,151)),add(base,polar(74,t,427)),7,G if n==0 else D,6)
            cube(add(base,polar(70,t,511)),(10,19,87),S,t)
        for x in (-1,1):
            cube((x*78,s*831,294),(12,67,239),D)
            for j in range(3):
                cube((x*86,s*831,234+j*64),(8,54,31),I if j%2 else S)
            beam((x*73,s*831,455),(x*129,s*653,632),17,M,7)
            beam((x*73,s*831,498),(x*129,s*583,640),9,G,7)
        if n==0:
            # Paired red gantries and suspended catenary lines.
            cube((0,s*831,836),(211,104,217),M)
            for k in range(4):
                cube((0,s*831,781+k*43),(220,115,17),A if k%2 else G)
            for x in (-112,112):
                beam((x,s*868,701),(x,s*577,936),22,C,5)
                beam((x,s*741,811),(x,s*692,692),7,I,6)
                beam((x,s*684,850),(x,s*620,773),7,I,6)
            cube((0,s*832,964),(263,198,56),A)
            for x in (-1,1):
                for k in range(3):
                    cube((x*136,s*(791+42*k),964),(12,27,32),S)
        elif n==1:
            # A gothic fan roof with a hanging crest of leaves.
            for x in (-123,123):
                pts=[(x,s*(844-104*j),703+233*sin(j*pi/16)) for j in range(9)]
                for j in range(8):
                    beam(pts[j],pts[j+1],18,I,8)
                    beam(add(pts[j],(0,0,41)),add(pts[j+1],(0,0,41)),8,G,6)
                    if j<6:
                        beam(pts[j],add(pts[j+1],(0,0,41)),6,A,5)
                        beam(pts[j],add(pts[j],(0,0,-98-j*14)),4,M,4)
                        ball(add(pts[j],(0,0,-122-j*14)),(17,17,28),S,6,3)
            for j in range(8):
                z=703+233*sin(j*pi/16)
                beam((-121,s*(844-104*j),z),(121,s*(844-104*j),z),10,M,7)
            for j in range(14):
                t=j*2.398
                leaf((0,813*s,699),t,151,64,151+76*(j%3),79,L if j%2 else F)
            for k in range(3):
                x=141*(-1 if k%2 else 1)
                a=(x,s*(820-k*117),682)
                b=add(a,(0,0,-193+k*37))
                beam(a,b,4,M,5)
                ball(b,(25,25,54),C)
                pipe(b,30,9,G,8)
        else:
            # Slotted broadcast mast with copper braces and grouped aerials.
            for x in (-88,88):
                beam((x,827*s,686),(x,722*s,892),22,M,7)
                beam((x,755*s,838),(x,715*s,933),6,I,6)
                for j in range(6):
                    beam((x,(657+j*18)*s,833+j*16),(x,(860-j*9)*s,833+j*16),5,A,5)
            for j in range(3):
                h=227-37*j
                y=s*(911-j*46)
                pipe((0,y,740+h*.5),16,h,D,8)
                pipe((0,y,767+h),12,44,S,8)
                for k in range(4):pipe((0,y,810+k*23),21,11,G if k%2 else A,8)
            cube((0,s*835,774),(222,313,37),I)
            for j in range(7):
                cube((0,s*(731+34*j),771),(231,11,24),D if j%2 else A)
    if n==0:
        cube((0,0,946),(275,1934,36),D)
        for s in (-1,1):
            cube((s*102,0,920),(44,1541,22),M)
            cube((s*128,0,923),(11,1535,9),S)
            for j in range(-7,8):
                cube((s*141,j*111,947),(16,70,24),G if j%2 else A)
        for k in range(-6,7):
            cube((0,k*119,977),(257,33,22),C)
    else:
        h=575 if n==2 else 619
        for x in (-84,84):
            beam((x,-791,h),(x,791,h),24,M,8)
            for j in range(16):
                a=j*96-768
                beam((x,a,h),(x,a+96,h-52),9,G if n==1 else I,6)
                beam((x,a,h-52),(x,a+96,h),9,G if n==1 else I,6)
            beam((x,-791,h-52),(x,791,h-52),14,D,8)
        if n==2:
            for k in range(3):
                pipe((0,0,598+32*k),122-12*k,41,A if k==1 else D,14)
        else:
            for j in range(3):
                pipe((0,0,h+27*j),145-j*24,25,L if j%2 else G,14)
            pipe((0,0,708),54,97,M)
    geo.write((n*2930,0,0))

def tram():
    start(0,'motion')
    # Passenger car. Rounded roof corners, split windows, center doors,
    # trailing brake hoses and insulated contact shoes.
    cube((0,0,-3),(203,497,186),A)
    for z,dx,dy,h,c in [(99,225,525,26,I),(117,204,493,18,G),(-97,237,514,23,D),(-81,213,512,24,M)]:
        cube((0,0,z),(dx,dy,h),c)
    for s in (-1,1):
        for j in range(-3,4):
            y=j*68
            cube((104*s,y,21),(8,64,119),I)
            cube((111*s,y,20),(8,55,86),D)
            cube((116*s,y,29),(4,45,54),L if j%2 else F)
            cube((119*s,y,43),(4,42,24),F if j%2 else I)
            cube((118*s,y,64),(5,54,6),S)
            cube((110*s,y,-34),(10,63,8),G)
            cube((110*s,y,-61),(6,62,18),C)
        cube((119*s,0,-17),(11,57,153),D)
        for j in (-1,1):
            cube((127*s,15*j,-17),(8,26,149),A)
            cube((133*s,15*j,27),(7,19,54),F)
            cube((136*s,15*j,-39),(7,18,35),I)
            cube((139*s,15*j,-40),(3,7,17),D)
        cube((0,255*s,28),(192,11,97),D)
        for k in (-1,1):
            cube((43*k,264*s,36),(70,12,66),L)
            beam((74*k,245*s,-37),(74*k,261*s,-37),16,G,10)
            beam((74*k,261*s,-37),(74*k,265*s,-37),12,S,10)
            for j in (-1,1):
                y=s*196+j*35
                beam((k*92,y,142),(k*109,y,142),31,D,12)
                beam((k*104,y,142),(k*112,y,142),18,G,12)
            cube((81*k,197*s,131),(57,147,22),M)
            cube((75*k,199*s,176),(79,127,9),D)
        for k in range(4):
            cube((33*s,242*s,-94-11*k),(35,29,7),G if k==3 else D)
        for k in range(-4,5):cube((112*s,k*49,-105),(11,26,11),S if k%3 else C)
    for j in range(-3,4):
        cube((0,47*j,-116),(188,31,22),M)
    geo.write((0,0,740))

def lotus():
    start(1,'motion')
    for j in range(3):
        pipe((0,0,33*j),117-31*j,33,G if j==1 else M,16)
    for t in spokes(12):
        leaf((0,0,-11),t,315,83,131,-29,L)
        leaf((0,0,15),t+.28,288,56,107,-36,C)
        leaf((0,0,15),t+.28,241,58,121,-29,I)
        leaf((0,0,26),t,180,49,147,-18,C)
        leaf((0,0,26),t,152,47,141,-21,G)
        a=polar(64,t,65)
        b=polar(84,t,171)
        beam(a,b,5,G,5)
        ball(b,(11,11,18),Q,6,4)
        ball(polar(241,t,-8),(10,10,18),S,6,4)
        beam(polar(264,t,71),polar(241,t,1),3,L,5)
    ball((0,0,122),(62,62,73),Q,12,8)
    geo.write((2930,0,740))

def dish():
    start(2,'motion')
    # Open trussed reflector. Each segment has its own angled profile.
    for x,r,c in [(32,87,D),(41,73,A),(82,53,M)]:
        beam((x-20,0,0),(x,0,0),r,c,13)
    def point(t,x,r):return (x,r*cos(t),r*sin(t))
    for i,t in enumerate(spokes(28)):
        pts=[(12,35),(9,81),(-15,132),(-56,178),(-117,216)]
        for j in range(4):
            a=point(t,*pts[j])
            b=point(t,*pts[j+1])
            beam(a,b,7,A if i%7==0 else I,5,13)
            beam(b,point(t+pi/14,*pts[j+1]),8,G if i%4==0 else M,5)
        if i%7==0:
            beam(point(t,-63,179),point(t,-237,15),6,A,6)
            ball(point(t,-117,216),12,S)
    for x,r,c in [(-268,24,Q),(-249,32,A),(-224,19,I)]:
        beam((x,0,0),(x+20,0,0),r,c,12)
    geo.write((5860,0,740))

def pad():
    start(0,'pad')
    # A chamfered footplate less than 4 cm tall. Intentionally flush for
    # clear foot movement, dodge, projectiles and wheeled companions.
    pipe((0,0,1.74),194,1.52,D,36)
    for i,t in enumerate(spokes(10)):
        for r,h,c in [(61,.39,G),(87,.63,M),(159,.42,I),(179,.57,A)]:
            arc((0,0,2.86),r,t+.012,t+.595,7,h,c,6)
        cube(polar(131,t+.304,3.13),(42,15,.41),G,t+.304)
        for k in (-1,1):
            cube(polar(123,t+.304+.157*k,3.04),(31,6,.34),M,t+.304)
        pipe(polar(181,t,3.18),6.1,.63,G,6)
    pipe((0,0,2.78),44,.53,M,10)
    pipe((0,0,3.22),27,.44,I,8)
    geo.write((0,-707,0))

if __name__=='__main__':
    for i in range(3):gate(i)
    tram();lotus();dish();pad()
    print('Crossrail',geo.totals,sum(geo.totals.values()))
    if geo.bpy:
        scene=geo.scene
        scene.frame_start=1;scene.frame_end=360;scene.render.fps=30
        for n,key in enumerate(names):
            part=geo.bpy.data.objects['crossrail_'+key+'_motion']
            for j in range(25):
                t=j*.5
                if n==0:part.location[1]=462*sin(t*.51)
                elif n==1:part.rotation_euler[2]=t*pi*29/180
                else:part.rotation_euler[1:]=(-sin(t*.71)*pi*9/180,sin(t*.41)*pi*73/180)
                part.keyframe_insert('rotation_euler' if n else 'location',frame=1+j*15)
        scene.frame_set(1)
        geo.bpy.ops.wm.save_as_mainfile(filepath=str(geo.root/'Art/Crossrail.blend'))
