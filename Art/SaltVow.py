"""Fluxfall • Salt Vow. Four original rigged warrior suits for the Highwater expedition.

Rebuild SaltVowCycle.z from the C++20 SaltVowStudy.cpp output with zlib.compress(data,9).
Run Blender in background with --factory-startup --disable-autoexec -t 1 --python SaltVow.py
and optionally -- --inspect. Running in stock Python exports just the runtime triangles.
Everything is in centimeters. +X is forward. Armatures are keyed at 30 Hz.
"""
from math import pi,cos,sin,radians,sqrt,atan2
from pathlib import Path
import sys,zlib
sys.dont_write_bytecode=True
ART=Path(__file__).resolve().parent
ROOT=ART.parent
PROJECT=ROOT if (ART/'Zephyr.py').exists() else ROOT.parents[2]
sys.path.insert(0,str(PROJECT/'Art'))
import Zephyr as z
from Zephyr import add,sub,mul,unit,beam,ball,pipe,band,arc,polar,cube,strip,spokes,leaf,extrusion,D,M,A,I,C,G,L,F,B,S,Q

z.root=ROOT
z.out=ROOT/'Content/Models'
z.out.mkdir(parents=True,exist_ok=True)
z.sets=['lance','vane','halo','mason']
titles=['Tide Lancer','Ember Vane','Halo Cantor','Quay Mason']
lights=['36f5f2','ff603b','fcdc74','67b5ff']
z.palette=[
    '101e30 214462 238691 e2f7ed d37151 f3c478 166374 45ccbe 511e40',
    '1b1127 532138 c63b37 fcf3cb fa7c35 f8c274 8f2045 ec6a30 251532',
    '181a31 422969 7450a1 faead4 b96a54 f9bc58 412d6e b39ad8 8f3746',
    '0f1a28 35435d 526886 d8deec d3532e efaa59 853b32 f28836 631f22'
]
pieces='oyster mask belt shell port starboard fin sash thigh shin boot upper vambrace fist'.split()
layout='oyster mask belt shell shell port starboard fin fin sash thigh thigh shin shin boot boot upper upper vambrace vambrace fist fist'.split()
labels='Breastplate Mask Hip Guard.L Guard.R Weapon.L Weapon.R Pennon.L Pennon.R Tabard Thigh.L Thigh.R Shin.L Shin.R Boot.L Boot.R Upper.L Upper.R Cuff.L Cuff.R Palm.L Palm.R'.split()
parents=[2,0,-1,16,17,20,21,0,0,2,2,2,10,11,12,13,0,0,16,17,18,19]

def shell(sections,c,n=10,t=0):
    """Closed armor loft. Each section is a front offset, z, x and y radius."""
    extrusion([(x+rx*cos(a),ry*sin(a),h) for x,h,rx,ry in sections for a in spokes(n,t)],len(sections),n,c)
def line(a,b,w,c,n=6):
    beam(a,b,w,c,n)
def polis(x,y,h,r,w,c,n=8):
    line((x,y-w/2,h),(x,y+w/2,h),r,c,n)
def rivet(x,y,h,r,c,n=8,depth=1.15):
    line((x-depth*.5,y,h),(x+depth*.5,y,h),r,c,n)
def bevel(center,dims,cut,co):
    x,y,h=center
    u,v,w=[q*.5 for q in dims]
    def ring(k,centerh):
        a,b=u-k,v-k
        m=min(a*.6,b*.6,cut)
        return [(x+dx,y+dy,h+centerh) for dx,dy in
                [(a-m,b),(-a+m,b),(-a,b-m),(-a,-b+m),(-a+m,-b),(a-m,-b),(a,-b+m),(a,b-m)]]
    trim=min(cut,w*.57,u*.42,v*.42)
    extrusion(ring(trim,-w)+ring(0.,-w+trim)+ring(0.,w-trim)+ring(trim,w),4,8,co)
def tick(c,r,a):
    return add(c,(0,r*cos(a),r*sin(a)))
def medallion(c,r,k,core=Q,lite=False):
    x,y,h=c
    rivet(x,y,h,r, D,12,2.2)
    band((x+1.1,y,h),r*.82,0.,2*pi,r*.17,.98,G,16 if not lite else 10)
    for u in spokes(k+3,pi/2):
        p=tick((x+1.55,y,h),r*.59,u)
        q=tick((x+1.6,y,h),r*.87,u)
        line(p,q,.095*r,I,4)
    rivet(x+1.5,y,h,r*.43,core,k+3,1.42)
def blade(a,b,w,d,color,ridge=I,n=0):
    """A fluted pressed blade with a blunt, closed point and inset ridge."""
    axis=unit(sub(b,a))
    ux=unit(z.cross((0,1,0) if n==0 else (1,0,0),axis))
    uy=unit(z.cross(axis,ux))
    q=[]
    for t,r in ((0.,.62),(.20,1.),(.63,.75),(.88,.32),(1.,.034)):
        m=add(a,mul(sub(b,a),t))
        for dx,dy in ((1.,0.),(0.,1.),(-1.,0.),(0.,-1.)):
            q.append(add(m,add(mul(ux,dx*r*w),mul(uy,dy*r*d))))
    extrusion(q,5,4,color)
    if ridge is not None:
        p=add(add(a,mul(sub(b,a),.21)),mul(ux,w*.91))
        q=add(add(a,mul(sub(b,a),.80)),mul(ux,w*.48))
        beam(p,q,min(.71,w*.16),ridge,5,min(.21,w*.045))
def face(c,r,x,h,y,co):
    # Radiating visor vents slotted into both sides of the jaw.
    for s in (-1,1):
        for t in range(c):
            line((x-1.1*t,s*(y+1.47*t),h+.5*t),(x-1.15*t-r,s*(y+1.47*t),h+5.+.36*t),.49,co,5)

def oyster(k):
    # Waist bellows, nested keel plates, clavicle ridges, articulated back vents.
    m=[.99,.93,1.,1.18][k]
    shell([(0,-39,11,13*m),(0,-32,12,18*m),(0,-8,15,21*m),(0,5,18,25*m),
           (0,17,14,20*m),(0,21,11,11*m)],D)
    for j in range(4):
        t=j*6-33
        shell([(1,t,11+j,14*m+j),(1,t+2,14+j,17*m+j),(1,t+6,13+j,16*m+j)],M if j%2 else L)
        for s in (-1,1):
            line((16+j,0,t+1.),(11+j,s*(12.+j),t+4.8),.76,A,5)
    shell([(2,-14,14,19*m),(1,-5,19,25*m),(2,8,18,29*m),(2,16,15,23*m),(1,20,12,15*m)],A if k!=2 else I,12)
    shell([(0,12,15,18*m),(0,15,18,22*m),(1,20,16,17*m),(1,22,12,13*m)],M)
    shell([(1,18,15,19*m),(1,20,16,18*m),(1,22,12,14*m)],G)
    pipe((2,0,24),11,15,D,10)
    for s in (-1,1):
        # Layered chevrons in silhouette. Narrow contrasting stitches on the edges.
        for j in range(3):
            x=20.-j*.44
            pts=[(x,0,-10.+j*5.),(x-1,s*10.,-6.+j*5.),(x-5,s*20.*m,-1.+j*5.),
                 (x-11,s*24.*m,2.+j*5.)]
            strip(pts,2.8,1.35,(M,A,I if k!=2 else L)[j])
            strip([add(q,(1.4,0,-2.2)) for q in pts],.54,.6,G)
        line((13,s*17.*m,16.),(8,s*28.*m,9.),2.3,D)
        for j in range(3):
            rivet(16-j*1.6,s*(16.*m+j*2.),13.-2.9*j,1.07,G,6)
        # Functional vent pack with brushed brass cross rails.
        bevel((-15,s*12.,4.),(12,12,27),2.3,M)
        for j in range(5):
            cube((-21.1,s*12.,-5+j*4.),(2.,11.4,1.55),G if j in (0,4) else L)
        beam((-12,s*11.,15),(-18,s*20.,28),3.6,D,8,4.2)
        beam((-17,s*18.5,26),(-19,s*21.,30),4.6,G,8,3.2)
    bevel((-17,0,3),(14,15,34),3,D)
    for j in range(5):cube((-24,0,-8+j*5),(1.4,12,2.2),S if j in (2,3) else A)
    medallion((22,0,5),9.9,k)
    blade((21,0,-1),(18,0,-21),1.6,4.6,G,None)
    if k==2:
        for s in (-1,1):
            for j in range(3):
                ball((20-j,s*(8.+3*j),8.+2.*j),1.5,G,6,2)
    if k==3:
        for s in (-1,1):
            bevel((13,s*24,1),(11,11,24),2.,C)
            for j in range(3):cube((18.7,s*24,-5+j*5),(2,7,2.5),D)

def mask(k):
    shell([(-.8,-15.,8,8),(-1,-10,12,12),(-1,3,14,14),(-1,12,11.5,12),(-1,16,7,8)],M,12)
    shell([(2,-12.,9,9),(2,-6,14,12),(2,2,15,13),(2,7,12,12)],D,12)
    shell([(-1,4.,15.,15.),(-1,7.,16,16),(-2,13.,13,13.),(-3,18,6,7)],A if k!=2 else I,12)
    for s in (-1,1):
        polis(-2,s*13.5,0,7.,4.4,G,10)
        polis(-2,s*16,0,5.65,2.,M,10)
        polis(-2,s*17,0,2.5,1.4,S,7)
        blade((7,s*10,8),(13,s*7,-15),3.7,3.4,G if k!=3 else C,I)
        beam((16,s*.85,1.),(13.7,s*9.2,2.8),1.91,Q,6,1.26)
        beam((16,s*1.2,4.65),(10.8,s*13.,7.2),1.71,I if k!=2 else G,6,2.8)
    bevel((14,0,-7.),(7,11,11),1.8,I if k!=3 else A)
    face(3,1.,18.,-11.,1.1,D)
    beam((17,0,-1.),(15,0,8.),1.7,G,5,2.)
    rivet(14.8,0,9.,2.1,Q,4)
    if k==0:
        # Profile like a breaking wave, with a split narwhal brow.
        for s in (-1,1):
            blade((0,s*10.,10.),(-10,s*27.,26.),3.1,5.3,I,G,1)
            blade((-1,s*12.,9.),(-17,s*23.,15.),2.1,4.3,F,None,1)
        blade((4,0,15),(-12,0,43),6.,2.9,A,I)
        blade((6,0,14),(-6,0,36),5.,3.4,G,None)
    elif k==1:
        for s in (-1,1):
            for j in range(3):
                blade((0,s*(10.-j*3.),12.),(-19.-j*3.,s*(28.-j*6.),19.+j*8.),4.,4.,[A,C,G][j],I,1)
        blade((4,0,9),(16,0,30),3.9,3.7,G,F)
    elif k==2:
        for s in (-1,1):
            for j in range(2):
                p=(-2.-j*4,s*(16.+j*1.5),-16.-j*4)
                line((-2,s*16.,-1.),p,.55,G)
                ball(p,(2.,2.,3.2),I,6,2)
        for a in spokes(5,pi/2):
            p=(cos(a)*8.,sin(a)*8.,14.)
            blade(p,add(p,(cos(a)*5.,sin(a)*5.,16.)),2.6,2.,G,None)
        ball((0,0,27.),4.,S,8,3)
    else:
        # Flat, work-hardened brow, three copper deflector runners.
        bevel((4,0,13),(23,29,8.5),2.7,C)
        for j in (-1,0,1):bevel((-1,j*8.,17.),(24,4.,5.2),1.4,M)
        for s in (-1,1):bevel((3,s*14.,-3.),(14,7.4,16.),1.5,A)

def belt(k):
    shell([(0,-15.,13.,17.),(0,-6,18,23.),(0,5,17,22.),(0,9,14,17)],D,12)
    shell([(0,-4,19,23),(0,2,20,24),(0,6,17,22)],M,12)
    for s in (-1,1):
        bevel((7,s*20,-2),(14,10,14),2,L if k!=3 else C)
        cube((14.45,s*20.,-.6),(1.8,7.,2.8),G)
        for j in range(2):bevel((-4.-j*8,s*21.,-6.),(7.,8.,15.),1.5,A)
    bevel((19,0,0),(5,15,12),1.4,G)
    medallion((22,0,0),5.3,k,S,True)

def shellcap(k):
    # Central socket, three nesting lamellae and contrasting rolled collars.
    w=[15.,14.,15.,19.][k]
    ball((0,0,-4),(w,w,w),D,10,4)
    for j in range(3):
        a=w+4.-j*1.4;h=-13.+j*7.
        shell([(0,h,a-3,a-3),(0,h+2,a,a),(0,h+5,a-.4,a-.4),(0,h+9,a-2,a-2)],
              [M,A,I if k==2 else A][j],10)
        pipe((0,0,h+2.2),a+.45,1.84,G if j!=1 else I,10)
    shell([(0,8,w,w),(0,13,w*.64,w*.64),(0,15,w*.29,w*.29)],M if k!=2 else I,10)
    medallion((w+2.,0,.2),6.7,k,S,True)
    if k==3:
        bevel((0,0,13.),(26,28,11),2.6,C)
        for j in (-1,0,1):bevel((0,j*9.,18.),(25,4,5),1.,I if j==0 else M)
    elif k==1:
        for j in (-1,1):blade((-3,j*6.,8.),(-22,j*15.,24.),4.,4.,C,G)
    elif k==0:
        blade((-6.,0,9),(-22,0,25.),6.,4.,I,G)
    else:
        pipe((0,0,15.),7.,4.,G,8,5.)
        ball((0,0,18.),3.1,S,7,3)

def sash(k):
    h=[45,53,60,37][k];w=[9.,7.5,10.,12.][k]
    def stitch(dy,X):
        return [(X+3.*sin(a*pi),dy*w*(1.-.47*a**3),-h*a+2.4*abs(dy)*a*a)
                for a in (0.,.20,.42,.64,.83,1.)]
    strip(stitch(0,2.),w,.9,L if k==0 else B)
    for s in (-1,1):
        strip(stitch(s*.89,3.2),1.,.45,G)
        for j in range(3):
            line((6.,0,-h*(.39+j*.13)),(5.6,s*6.,-h*(.27+j*.13)),.81,I if j==1 else A)
    line((2.,-w,-h),(2.,w,-h),1.24,G)
    for j in (-1,0,1):
        beam((2.,w*j*.67,-h),(2.,w*j*.67,-h-5.+abs(j)*2.),1.46,A,6,.58)

def fin(k):
    # A pair of counter-rotating back mechanisms. Motion follows the charge.
    polis(0,0,0,6.,8.,M)
    polis(0,0,0,3.,9.5,G)
    if k==0:
        blade((0.,0.,1.),(-27.,0.,66.),8.,4.8,I,G)
        blade((2.,0.,2.),(-16.,0.,55.),5.,5.1,A,S)
        blade((-3.,0.,2.),(-41.,0.,45.),6.,3.5,F,G)
        for j in range(4):
            polis(-5.-3.5*j,0,14.+8.*j,1.5,9.43,G,6)
    elif k==1:
        for j in range(4):
            p=(-14.-j*11.,0.,62.-j*11.)
            blade((2.,0.,2.),p,6.3,3.1,[G,C,A,I][j],S if j==1 else G)
            beam((-9.,0,7.),mul(p,.52),1.4,M,5,.9)
        polis(-7.,0.,10.,7.,9.,G,8)
        polis(-7.,0.,10.,4.9,10.,Q,8)
    elif k==2:
        # Two instrument wheels sit like an astrolabe behind the mask.
        c=(-6.,0.,25.)
        line((0.,0.,0.),c,2.5,M)
        for r,w,co in ((25.,3.7,G),(21.,1.25,S),(14.,1.6,I)):
            band(c,r,0.,2*pi,w,3.,co,24)
        medallion(c,8.,k)
        for i,t in enumerate(spokes(10,pi/2)):
            line(tick(c,5.,t),tick(c,23.,t),.83,M if i%2 else G)
            blade(tick(c,23.,t),tick(c,38. if i%2==0 else 32.,t),3.,2.,G if i%2 else I,None,1)
    else:
        for x,h,r in ((0.,38.,7.),(-14.,28.,5.)):
            pipe((x,0,h*.5),r,h,M,9)
            for j in range(5):pipe((x,0,h-2.-4.*j),r+1.2,2.,G if j%2 else C,9)
            pipe((x,0,h),r-1.,2.,D,9)
            pipe((x,0,h+1),r-2.2,1.,Q,9)
        bevel((-5.,0.,8.),(25.,16.,12.),2.,A)

def limb(k,part):
    leg=part in ('thigh','shin')
    lower=part in ('shin','vambrace')
    r=(12. if leg else 9.6)+(1.6 if k==3 else -.6 if k==1 else 0.)
    h=48 if leg else 37 if k==3 else 34
    ball((0,0,-2.),(r*.95,r*.93,r*.91),D,9,4)
    pipe((0,0,-h*.53),r*.72,h*.82,D,9)
    shell([(0,-h+3,r*.71,r*.77),(0,-h+9,r*.88,r*.87),
           (1,-h*.42,r*1.04,r),(0,-6,r,r),(0,-3,r*.8,r*.8)],M if not lower else A,9)
    for u in (.23,.78):
        pipe((0,0,-h*u),r*(1.065 if u<.5 else .93),2.2,G if u<.5 else L,9)
    if lower:
        blade((r*.94,0,-1.),(r*.85,0,-h+1.),3.,r*.73,I if k==2 else M,G)
        for j in range(3):
            cube((r+2.-j*.34,0.,-h*.24-4.*j),(1.12,r,2.07),I if j==0 else C)
        if leg:
            bevel((r*.9,0.,-3.),(9,19.,18.),2.6,C if k==3 else I)
            rivet(r*.9+4.8,0.,-3.,5.7,M,7)
            rivet(r*.9+5.5,0.,-3.,3.1,G,6)
    else:
        for s in (-1,1):
            line((.5,s*(r-1.),-h+8.),(1.,s*r,-7.),1.3,G if leg else I)
        if leg:
            for j in range(3):
                bevel((r+2.-j*.98,0.,-8.-j*7.),(6.,20.-j*2.,10.),1.6,(A,M,A)[j])
    polis(0,0,-2.,r*.5,2*r+.68,G,8)
    polis(0,0,-2.,r*.29,2*r+1.9,D,8)
def boot(k):
    w=20. if k==3 else 18.
    bevel((5.,0,-8.),(34,w+3.,6.),1.75,D)
    bevel((4.,0.,-3.),(32,w+2.,10.),2.,M)
    bevel((14.,0.,.5),(18,w+2.,10.),2.,A if k!=2 else I)
    for j in range(3):bevel((5.+j*4.,0.,6.-j*.82),(5,w+1.,3.),.8,G if j==1 else L)
    pipe((0,0,4.),10.,10.,D,9)
    for s in (-1,1):polis(-3.,s*w*.5,.25,4.,3.,C,8)
def fist(k):
    bevel((0.,0.,0.),(18.,15.,17.),2.8,D)
    for j in range(4):
        bevel((6.-abs(j-1.5),0.,5.8-j*3.9),(8.,15.8,3.5),.84,M if j%2 else A)
        cube((10.-abs(j-1.5),0.,5.8-j*3.9),(1.6,5.,1.3),G)
    for s in (-1,1):polis(-1.,s*7.6,.6,5.6,2.,I if k==2 else C,7)

def weapon(k,right):
    s=1 if right else -1
    if k==0 and right:
        # Telescopic tide lance and the twin outriggers around its tip.
        line((-46,0,0),(70,0,0),2.9,M,9)
        for j in range(5):line((-39+j*9,0,0),(-36+j*9,0,0),3.66,L,9)
        for x in (-45,-16,13,54,66):rivet(x,0.,0.,4.7,G,9,3.)
        for t in spokes(3):
            p=tick((13,0,0),4.,t)
            line(p,add(p,(43.,0.,0.)),1.3,I)
        blade((57.,0.,0.),(135.,0.,0.),8.1,5.6,I,G)
        blade((64.,0.,0.),(126.,0.,0.),8.85,3.7,Q,None)
        for t in (-1,1):blade((54,0,0),(93.,0.,t*15.),4.9,3.5,A,G)
        band((61,0,0),10.,0.,2*pi,3.7,7.,G,12)
        blade((-43.,0.,0.),(-58.,0.,0.),4.,3.,G,None)
    elif k==0:
        # A buckler cut like a ship's prow.
        rivet(11,0,0,20.,M,8,8.)
        for h,w in ((6.,19.),(-13.,13.)):
            bevel((14.,0,h),(6.,w*2.,22.),2.3,A)
        for t in (-1,1):
            blade((15.,t*16.,12.),(15.,t*1.,-33.),3.,5.,I,G,1)
            beam((17,t*16,12),(17,t*7,25),2.,G,6,1.2)
        medallion((18.,0,1.),11.4,k)
    elif k==1:
        line((-10.,0.,0.),(28.,0.,0.),3.4,D)
        p=(10.,0.,0.)
        for j in range(5):
            a=(j-2)*.228
            r=78.-4.5*abs(j-2)
            target=add(p,(r*cos(a),s*2.*abs(j-2),r*sin(a)))
            blade(p,target,5.5,2.4,[I,C,G,A,I][j],Q if j==2 else G)
            line(add(p,(1.,0.,0.)),add(p,mul(sub(target,p),.39)),1.26,M)
        polis(17.,0.,0.,11.,8.,G,9)
        polis(17.,0.,0.,7.6,10.,C,9)
        polis(17.,0.,0.,4.5,12.,Q,7)
    elif k==2:
        c=(24.,0.,0.)
        line((-5.,0.,0.),c,3.,M,9)
        medallion(c,8.,k)
        for r,co in ((18.,I),(24.,G)):
            for a in spokes(4,s*.3):band(c,r,a+.05,a+pi/2-.05,3.5,4.,co,7)
        for i,a in enumerate(spokes(8,s*.3)):
            p=tick(c,18.,a)
            line(tick(c,6.,a),p,1.25,L if i%2 else G)
            blade(p,tick(c,32. if i%2 else 38.,a),3.4,2.3,I if i%2 else G,None,1)
            rivet(26.,p[1],p[2],2.14,Q if i%2 else A,6,3.)
    else:
        # Piston head, pin cages, alternating blue teeth and pressed hot enamel.
        rivet(12.,0.,0.,11.,M,9,26.)
        bevel((32.,0.,0.),(28,31,47),4.,A)
        for t in (-1,1):
            bevel((33.,0.,t*19.),(33,34,13),3.,C)
            for j in range(3):bevel((40.,-11.+j*11.,t*25.),(24,7.,6.),1.6,G if j==1 else M)
        for t in (-1,1):
            line((19.,t*16.,-15.),(19.,t*16.,15.),2.78,G)
            for j in (-1,1):polis(30.,t*16.,j*6.,4.9,4.,D,8)
        medallion((46.,0.,0.),11.1,k)

def generate():
    for k,name in enumerate(z.sets):
        for piece in pieces:
            z.setup(k,piece)
            z.stem=f'saltvow_{name}_{piece}'
            if piece in ('port','starboard'):weapon(k,piece=='starboard')
            elif piece in ('thigh','shin','upper','vambrace'):limb(k,piece)
            elif piece=='shell':shellcap(k)
            else:globals()[piece](k)
            z.write((0,0,0))
            if z.bpy:
                mesh=z.bpy.data.objects[z.stem]
                for slot in mesh.material_slots:
                    if slot.material.name not in ('Enamel FFF0FF','Enamel FF355C'):continue
                    tag='Glow '+lights[k]
                    glow=z.bpy.data.materials.get(tag)
                    if not glow:
                        glow=slot.material.copy();glow.name=tag
                        pigment=tuple((b/255.)**2.2 for b in bytes.fromhex(lights[k]))+(1.,)
                        glow.diffuse_color=pigment
                        m=glow.node_tree.nodes.get('Principled BSDF')
                        for pin in ('Base Color','Emission Color'):m.inputs[pin].default_value=pigment
                        m.inputs['Emission Strength'].default_value=1.85
                    slot.material=glow
        total=sum(z.totals[f'saltvow_{name}_{part}'] for part in layout)
        print(f'{titles[k]} / {total:,} triangles across {len(layout)} moving parts')

def studio():
    import bpy
    from mathutils import Vector,Matrix,Euler
    scene=z.scene
    if hasattr(bpy.context.preferences.filepaths,'file_preview_type'):
        bpy.context.preferences.filepaths.file_preview_type='NONE'
    scene.render.engine='CYCLES'
    scene.cycles.samples=5
    scene.cycles.max_bounces=3
    scene.cycles.use_denoising=True
    scene.cycles.device='CPU'
    scene.frame_start=1;scene.frame_end=120
    scene.render.fps=30
    scene.render.resolution_x=1610;scene.render.resolution_y=530
    scene.render.resolution_percentage=100
    scene.world=bpy.data.worlds.new('Overcast harbor')
    scene.world.color=(.061,.094,.132)
    for title,frame in [('March',1),('Plant',30),('Anticipate',50),('Release',76),('Impact',82),('Interrupted',93),('Rise',109)]:
        scene.timeline_markers.new(title,frame=frame)
    data=zlib.decompress((ART/'SaltVowCycle.z').read_bytes()).decode('ascii')
    poses={}
    for row in data.splitlines():
        name,frame,bone,piece,*floats=row.split('\t')
        i=int(bone)
        assert layout[i]==piece
        x,y,h,pitch,yaw,roll=map(float,floats)
        mat=Euler((-radians(roll),-radians(pitch),radians(yaw)),'XYZ').to_matrix().to_4x4()
        mat.translation=(x,y,h)
        poses[name,int(frame),i]=mat
    assert len(poses)==4*22*121
    live=[]
    for k,name in enumerate(z.sets):
        group=bpy.data.collections.new('%02d   %s'%(k+1,titles[k]))
        scene.collection.children.link(group)
        desc=bpy.data.armatures.new(titles[k]+' • 22 pivots')
        body=bpy.data.objects.new(titles[k],desc)
        body.location=(0.,(k-1.5)*228.,0.)
        body.rotation_euler.z=radians([-24,-21,-17,-25][k])
        group.objects.link(body)
        body.show_in_front=False
        desc.display_type='STICK'
        bpy.context.view_layer.objects.active=body
        body.select_set(True)
        bpy.ops.object.mode_set(mode='EDIT')
        for i,label in enumerate(labels):
            bone=desc.edit_bones.new(label)
            bone.head=poses[name,32,i].translation
            child=next((j for j,v in enumerate(parents) if v==i and j not in (3,4,5,6)),None)
            if child is None or (poses[name,32,child].translation-bone.head).length<2.:
                bone.tail=bone.head+Vector((0,0,8))
            else:bone.tail=poses[name,32,child].translation
        for i,parent in enumerate(parents):
            if parent>=0:
                desc.edit_bones[labels[i]].parent=desc.edit_bones[labels[parent]]
                desc.edit_bones[labels[i]].use_connect=False
        bpy.ops.object.mode_set(mode='OBJECT')
        bind=[desc.bones[label].matrix_local.copy() for label in labels]
        pivots=[body.pose.bones[label] for label in labels]
        for p in pivots:p.rotation_mode='QUATERNION'
        prior={}
        for frame in range(121):
            world=[poses[name,frame,i] for i in range(len(labels))]
            for i,p in enumerate(pivots):
                parent=parents[i]
                basis=bind[i].inverted()@world[i] if parent<0 else bind[i].inverted()@bind[parent]@world[parent].inverted()@world[i]
                q=basis.to_quaternion()
                if i in prior and q.dot(prior[i])<0:q.negate()
                prior[i]=q.copy()
                p.location=basis.to_translation()
                p.rotation_quaternion=q
                p.keyframe_insert('location',frame=frame+1,group=p.name)
                p.keyframe_insert('rotation_quaternion',frame=frame+1,group=p.name)
        body.animation_data.action.name=titles[k]+' • First watch'
        body['Runtime']='SaltVowPose.h / Pose'
        body['Units']='centimeters'
        body['Cadence']='120 frames at 30 fps with final seam at 121'
        body.select_set(False)
        seen=set()
        for i,label in enumerate(labels):
            stem='saltvow_'+name+'_'+layout[i]
            part=bpy.data.objects[stem]
            if stem in seen:part=part.copy()
            else:scene.collection.objects.unlink(part)
            seen.add(stem)
            group.objects.link(part)
            part.parent=body
            part.parent_type='BONE'
            part.parent_bone=label
            part.matrix_parent_inverse=Matrix.Identity(4)
            part.matrix_basis=Matrix.Translation((0.,-desc.bones[label].length,0.))
            part['Runtime mesh']=stem+'.tri'
            part['Socket']=i
            live.append((body,part,name,i))
    worst=0.
    for frame in range(121):
        scene.frame_set(frame+1)
        for body,part,name,i in live:
            expected=body.matrix_world@poses[name,frame,i]
            rel=expected.inverted()@part.matrix_world
            err=max(rel.translation.length,rel.to_quaternion().angle*.1 if rel.to_quaternion().w>=0. else 0.)
            worst=max(err,worst)
            assert err<.005,(frame,name,i,err,rel)
    print(f'Salt Vow / {len(live)*121:,} world transform checks, largest drift {worst:.6f} cm')
    group=bpy.data.collections.new('05   Quiet dock')
    scene.collection.children.link(group)
    def record(label,obj):
        item=bpy.data.objects.new(label,obj)
        group.objects.link(item)
        return item
    deck=bpy.data.meshes.new('Slate')
    deck.from_pydata([(i*4000.,j*4000.,-.05) for i,j in [(-1,-1),(1,-1),(1,1),(-1,1)]],[],[(0,1,2,3)])
    plate=record('Slate',deck)
    stone=bpy.data.materials.new('Slate')
    stone.diffuse_color=(.021,.036,.069,1.)
    stone.use_nodes=True
    p=stone.node_tree.nodes.get('Principled BSDF')
    p.inputs['Base Color'].default_value=stone.diffuse_color
    p.inputs['Roughness'].default_value=.65
    plate.data.materials.append(stone)
    def orient(obj,src,dst):
        obj.location=src;obj.rotation_euler=(Vector(dst)-Vector(src)).to_track_quat('-Z','Y').to_euler()
    def area(label,src,dst,hue,size,power):
        light=bpy.data.lights.new(label,'AREA')
        light.energy=power
        light.shape='DISK'
        light.size=size
        light.color=hue
        item=record(label,light)
        orient(item,src,dst)
    area('Canvas',(456,-301,596),(0,0,90),(1.,.85,.7),521.,6800000.)
    area('Sky',(206,510,336),(0,0,90),(.71,.82,1.),405.,4200000.)
    area('Breakwater',(-312,22,413),(0,0,126),(.38,.65,1.),429.,7400000.)
    camera=bpy.data.cameras.new('The watch')
    camera.type='ORTHO';camera.ortho_scale=926.;camera.clip_end=6000.
    target=record('Lineup',camera)
    orient(target,(1250.,8.,389.),(0.,8.,111.))
    scene.camera=target
    scene.frame_set(40)
    scene.render.filepath='//SaltVowPreview.png'
    bpy.ops.wm.save_as_mainfile(filepath=str(ART/'SaltVow.blend'),compress=True)
    if '--inspect' in sys.argv:
        folder=PROJECT/'Saved/Release13/SaltVowProbe'
        folder.mkdir(exist_ok=True,parents=True)
        for frame in (40,69,82):
            scene.frame_set(frame)
            scene.render.filepath=str(folder/f'Watch{frame}.png')
            bpy.ops.render.render(write_still=True)

if __name__=='__main__':
    generate()
    if z.bpy:studio()
