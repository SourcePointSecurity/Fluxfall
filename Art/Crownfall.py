"""Fluxfall Crownfall. +X forward, +Y right, centimeters.

Use Blender 5.3 in background, --factory-startup --disable-autoexec -t 1 --python
Crownfall.py [-- --inspect]. Running stock Python writes the runtime meshes only.
The native C++20 CrownfallStudy writes the uncompressed pose table for these rigs.
"""
from pathlib import Path
from math import pi,cos,sin,radians,sqrt,atan2
import sys,zlib
sys.dont_write_bytecode=True
ART=Path(__file__).resolve().parent
ROOT=ART.parent
PROJECT=ROOT if (ART/'Zephyr.py').exists() else ROOT.parents[2]
sys.path.insert(0,str(PROJECT/'Art'))
import Zephyr as z
from Zephyr import add,sub,mul,unit,beam,ball,pipe,band,arc,polar,cube,strip,spokes,leaf,extrusion,panel,D,M,A,I,C,G,L,F,B,S,Q
z.root=ROOT
z.out=ROOT/'Content/Models'
z.out.mkdir(parents=True,exist_ok=True)
z.sets=['regent','furnace','toll']
titles=['Ray Regent','Ash Locomotive','Tide Bell']
z.palette=[
 '09182d 1f4262 1d749a e6f9ec bf743f f2c473 273671 6ec9cd d45e76',
 '151326 442c3c 993631 fdf0bb d46533 f7c15f 562540 f59f60 293856',
 '181134 4a3372 386686 fee9d5 c57b64 f0c578 42273d 64ecd4 a93f77',
]
layout=('hull heart diadem ring tail aft rivet sail shoulder_l shoulder_r wrist_l wrist_r '
        'wing_l wing_r spar_l spar_r horn_l horn_r sash_l sash_r').split()
labels=('Carapace Heart Crown Dial Spine Rudder Jaw Crest Shoulder.L Shoulder.R Elbow.L Elbow.R '
        'Tip.L Tip.R Yoke.L Yoke.R Horn.L Horn.R Pennon.L Pennon.R').split()
sites='prism shoal coal ember garden lantern'.split()
stations='salvo arc lance'.split()
lights=['42f5fe','9c90ff','ff9144','ff5347','57ffc8','ff7fb6']
gates=['ffc149','47e9ff','ff7698']
parents=[-1,0,0,1,0,4,0,0,0,0,8,9,10,11,0,0,14,15,0,0]
unit3=(0.,0.,1.)

def shell(sections,c,n=12,t=0):
    """Vertical carapace, stations carry X, height, X radius and Y radius."""
    extrusion([(x+rx*cos(a),ry*sin(a),h) for x,h,rx,ry in sections for a in spokes(n,t)],len(sections),n,c)
def pod(sections,c,n=12,t=0):
    """Keel loft. Stations carry X, height, Y radius and Z radius."""
    extrusion([(x,w*cos(a),h+r*sin(a)) for x,h,w,r in sections for a in spokes(n,t)],len(sections),n,c)
def disk(p,r,d,c,n=12):
    beam(add(p,(-d*.5,0,0)),add(p,(d*.5,0,0)),r,c,n)
def rim(p,r,w,d,c,n=24):
    band(p,r,0,2*pi,w,d,c,n)
def pin(p,r,d,c,n=12):
    beam(add(p,(0,-d*.5,0)),add(p,(0,d*.5,0)),r,c,n)
def engrave(p,points,width,co,start=0,end=0):
    strip([add(p,v) for v in points],width,.54*width,co,(start,end,1.))
def scrim(Y,C0,H0,C1,H1,W0,W1,M0,M1,co):
    """Sectioned wing membrane. Long axis is local +Y."""
    array=[]
    for f in [0.,.25,.5,.75,1.]:
        x=(1-f)*C0+f*C1+9.*sin(pi*f)
        a=(1-f)*W0+f*W1
        b=(1-f)*M0+f*M1
        k=(1-f)*H0+f*H1
        for angle in spokes(10,pi/10.):array.append((x+a*cos(angle),Y*f,k-b*sin(angle)))
    extrusion(array,5,10,co)
def bell(p,h,r,c):
    x,y,k=p
    pipe(p,r,h,c,12,r*.43)
    pipe((x,y,k-h*.37),r*1.03,h*.09,G,12)
    pipe((x,y,k-h*.52),r*.8,h*.14,D,12)
    ball((x,y,k-h*.69),r*.34,Q,8,3)
def bevel(center,dims,cut,co):
    x,y,h=center
    u,v,w=[q*.5 for q in dims]
    def ring(k,z0):
        a,b=u-k,v-k
        m=min(a*.6,b*.6,cut)
        return [(x+dx,y+dy,h+z0) for dx,dy in
                [(a-m,b),(-a+m,b),(-a,b-m),(-a,-b+m),(-a+m,-b),(a-m,-b),(a,-b+m),(a,b-m)]]
    trim=min(cut,w*.56,u*.4,v*.4)
    extrusion(ring(trim,-w)+ring(0.,-w+trim)+ring(0.,w-trim)+ring(trim,w),4,8,co)
def cardinal(p,r,t):
    return add(p,(0.,r*cos(t),r*sin(t)))
def jewel(p,r):
    disk(p,r*1.21,r*.48,D)
    rim(add(p,(r*.24,0,0)),r,r*.29,r*.33,G,10)
    ball(add(p,(r*.37,0,0)),(r*.53,r*.78,r*.78),Q,10,4)
def iris(k):
    # The damage sphere follows this socket, radius 32 at unit scale.
    disk((-18,0,0),43,13,D,24)
    rim((-10,0,0),38,6,7,G)
    ball((2,0,0),(25,32,32),Q,22,11)
    disk((27,0,0),13.,2.8,G,10)
    disk((29,0,0),9.,2.3,D,10)
    rays=(3,4,5)[k]
    for t in spokes(rays,pi/2):
        a=cardinal((31,0,0),2.,t)
        b=cardinal((31,0,0),7.,t)
        beam(a,b,1.7,I,5,.89)
    for t in spokes(2*rays):
        beam(cardinal((18,0,0),24,t),cardinal((6,0,0),33,t),1.62,G,6,.92)
        beam(cardinal((26,0,0),15,t),cardinal((18,0,0),24,t),1.11,G)
def dial(k):
    rim((0,0,0),45.,6,12,D,28)
    rim((6.5,0,0),45.,3.1,3,G,28)
    count=(6,8,5)[k]
    for a in spokes(count,pi*.5):
        da=.76*pi/count
        band((2,0,0),50,a-da,a+da,4.,9.,(A,C,M)[k],5)
        band((7,0,0),50,a-da*.8,a+da*.8,1.7,3,Q,5)
        disk(cardinal((9,0,0),44,a),3.2,3.4,G,6)
        disk(cardinal((11.4,0,0),44,a),1.6,2.3,D,6)
        if k==0:
            beam(cardinal((3,0,0),50,a),cardinal((4,0,0),63,a),4.7,I,5,.4)
        elif k==1:
            disk(cardinal((4,0,0),54,a),4.6,8,C,6)
        else:
            ball(cardinal((2,0,0),56,a),4,G,8,4)
            ball(cardinal((6,0,0),57,a),2.2,Q,6,4)
def quill(a,b,r,c,ridge=G):
    d=sub(b,a)
    m=add(a,mul(d,.31))
    beam(a,m,r*.68,c,6,r)
    beam(m,b,r,c,6,.24)
    beam(add(a,mul(d,.10)),add(a,mul(d,.17)),r*.88,ridge,6,r*.92)
def guard(p,d=0):
    x,y,h=p
    pin(p,12,13,M,14);pin((x,y+5,h),11.5,5,G,12)
    pin((x,y+7,h),8,4,D,12)
    pin((x,y+9,h),5,2.8,Q,8)
    for a in spokes(6,d):
        pin((x+9.5*cos(a),y+8,h+9.5*sin(a)),1.15,2.6,I,6)
def ray(piece):
    if piece=='hull':
        pod([(-158,5,9,8),(-116,7,45,27),(-51,5,77,42),(20,10,85,48),(76,4,71,44),(104,-6,48,45)],D,18)
        pod([(-151,14,10,5),(-106,25,42,12),(-21,29,76,24),(43,30,77,21),(85,22,60,15),(98,20,46,8)],A,18)
        pod([(-146,11,14,4),(-90,18,66,6),(30,13,90,6),(87,7,69,6)],G,18)
        for s in (-1,1):
            # Three engraved layers of protective nacre along each gill.
            for i in range(7):
                x=62-i*25
                y=s*(66.+11*cos((i-2)*.53))
                p=(x,y,-3);q=(x-31,y+s*13,-19+2*i)
                beam(p,q,8.6,(M,L)[i%2],5,3.)
                beam((x+3.,y,-4.),(x-10,y+s*8,-15+2*i),3.2,I,5,.82)
                beam((x-1,y,-11.),(x-24,y+s*1.5,-23+2*i),1.6,Q,5)
            for j in range(3):
                strip([(88,s*(46-j*9),29+j*2),(44,s*(57-j*12),40+j*4),
                    (-27,s*(54-j*12),43+j*4),(-104,s*(24-j*7),34-j*1.8)],3.-.45*j,1.28,(G,I,M)[j])
            ball((88,55*s,13),(20,14,14),M,12,7)
            jewel((106,56*s,13),8.2)
            quill((30,57*s,29),(-114,129*s,43),14,I)
            quill((55,54*s,28),(18,98*s,72),9,A)
            for n in range(5):disk((75.,s*(48+n*5.4),26.-n*3.1),2,7,Q,6)
        disk((77,0,-13),60,31,L,16)
        rim((96,0,-13),56,5,13,G,20)
    elif piece=='diadem':
        shell([(0,2,39,44),(0,16,46,51),(-2,26,34,32)],M,10)
        pipe((0,0,22),42,4.,G,10)
        pipe((0,0,28),39,7,A,10,29)
        for t in spokes(7,pi/2):
            edge=add((0.,0.,25),polar(30,t))
            fin=add((-22.,0.,86.+27.*sin(t)**2),polar(74,t))
            quill(edge,fin,10,I)
            quill(add(edge,(8,0,-1)),add(fin,(8,0,-13)),4,G)
            ball(edge,6.,Q)
        jewel((44,0,39),18.)
        for s in (-1,1):beam((27,18*s,30),(18,31*s,62),4,G,6,.72)
    elif piece=='tail':
        pod([(-138,0,7,6),(-122,0,12,13),(-74,3,15,13),(-11,1,26,21),(8,0,16,14)],M,12)
        for i in range(5):
            x=-17-i*21.
            disk((x,0,2),21-i*2,5,G,10)
            disk((x-4,0,2),19-i*2,3,A,10)
            beam((x,0,12),(x-17,0,30-i*2),6,I,5,.3)
        for s in (-1,1):
            strip([(-17,17*s,2),(-66,15*s,4),(-125,10*s,2)],1.8,1.9,Q)
    elif piece=='aft':
        disk((0,0,0),12,12,G)
        for s in (-1,1):
            quill((0.,0.,0.),(-94.,57*s,3.),12,A)
            quill((-5.,0.,0.),(-131.,28*s,14.),10,I)
            strip([(-8,0,7),(-38,13*s,9),(-100,23*s,14)],1.6,1.8,Q)
            leaf((0,0,0),pi+s*.2,134.,8,19,15,G)
        quill((-8,0.,0.),(-169.,0.,-9.),7,G)
    elif piece=='rivet':
        pod([(-68,11,20,17),(-30,-1,42,13),(8,-2,39,10),(45,2,27,6)],I)
        for i in range(4):
            disk((-3.+11*i,0,-3.),14-i,5,A,10)
        for s in (-1,1):
            quill((1.,28*s,1.),(57.,53*s,-23.),10,G)
            beam((0.,19*s,-13.),(20.,24*s,-11.),3,Q)
    elif piece=='sail':
        for i in range(6):
            quill((-8-i*17.,0,2),(-74.-14*i,0,85-9*i),16.-i,(A,I)[i%2])
            beam((-23-i*17.,-6,12),(-67-14*i,-6,69-8*i),2.2,Q,6,.6)
    elif piece in ('shoulder','wrist','wing'):
        j=['shoulder','wrist','wing'].index(piece)
        x0=(0,-1,-2)[j];x1=(-25,-52,-121)[j]
        length=(126,102,126)[j]
        w0=(96,73,40)[j];w1=(72,41,2)[j]
        scrim(length,x0,0,x1,0,w0,w1,16-4*j,10-3*j,M)
        for r in (-1,1):
            p=[((1-f)*(x0+r*w0)+f*(x1+r*w1)+9*sin(f*pi),f*length,0.) for f in [0,.25,.5,.75,1.]]
            for a,b in zip(p,p[1:]):beam(a,b,4-j*.53,I if r==1 else G,6)
        for i in range(6):
            f=(i+.2)/6
            y=f*length
            x=x0*(1-f)+x1*f+9*sin(pi*f);w=w0*(1-f)+w1*f
            for s in (-1,1):
                leaf((x+.66*w,y,s*(11.-3*j)),pi-.19,w*1.42,10.,s*2.,s*4.,(A,L)[i%2])
                quill((x+w*.09,y+3,s*(13.-3*j)),(x+w*.67,y+2,s*(10.-2*j)),3.6,Q)
            quill((x-w*.64,y,0.),(x-w-43.,y+21,6.),10.-j,(I,A)[i%2])
        guard((x0+4,0.,0.))
        beam((x0,0.,-6.),(x1,length,-5.),4.,G)
    elif piece=='spar':
        scrim(87,0,0,34,6,24,13,12,9,I)
        quill((17,0,11),(54,83,8),8,G)
        quill((-8,0,-8),(30,86,-6),5,Q)
        for i in range(4):
            ball((20.+10*i,18.+16*i,7.+i),3,A)
    elif piece=='horn':
        ball((0,0,0),13.,G)
        for i in range(3):
            tip=(94.-i*23,64.+i*24,26-i*17)
            quill((2.,0.,0.),tip,10-i,(I,A,Q)[i])
        jewel((10,0,0),7.4)
    elif piece=='sash':
        for j in range(3):
            strip([(0,j*7,0),(-52,j*10+5,-12+j*2),(-95,j*14-7,-19+j*3),(-180.,j*19+8,-26.+j*3)],7-j,.9,(I,G,Q)[j],(0,0,1))
            for i in range(5):
                disk((-11-i*24,j*6+4,-i*4),5.5,2.8,A,6)

def boiler(p,tall,r):
    x,y,h=p
    pipe((x,y,h+tall*.37),r*.64,tall*.74,D,12,r*.76)
    pipe((x,y,h+tall*.69),r*.77,tall*.29,A,12,r)
    for i in range(5):pipe((x,y,h+tall*.18+i*tall*.08),r*.77,1.6,G,12)
    pipe((x,y,h+tall*.92),r,tall*.16,M,12)
    pipe((x,y,h+tall),r*1.11,tall*.1,G,12)
    pipe((x,y,h+tall*1.05),r*.94,2.,D,12)
    pipe((x,y,h+tall*1.08),r*.73,1.5,Q,12)
def wheel(k):
    pin((0,0,0),43,14,D,24)
    pin((0,7,0),40,6,A,24)
    pin((0,11,0),32,4,M,16)
    for t in spokes(10,pi*.2*k):
        c,s=cos(t),sin(t)
        beam((10*c,15,10*s),(34*c,15,34*s),4,A,5,2.8)
        pin((36*c,12,36*s),2.,3,G,6)
        pin((38*c,-8,38*s),3.,3.,G,6)
        if c>0:pin((29*c,13,29*s),2.9,2,Q,6)
    pin((0,14,0),16,8,D,12)
    pin((0,18,0),12,6,G,12)
    pin((0,22,0),6,4,M,8)
    pin((0,25,0),3,2.9,Q,8)
    pin((26,21,0),7,10,C,10)
    pin((26,25,0),4,6,I,8)
def engine(piece):
    if piece=='hull':
        bevel((-37,0,-32),(268,120,68),16,D)
        bevel((-34,0,-64),(266,124,10),4,C)
        disk((-22,0,10),57.,196,M,20)
        pod([(-123,10,48,42),(-95,17,62,49),(75,7,65,64),(92,4,51,49)],A,20)
        disk((75,0,-12),66,26,D,20)
        rim((93,0,-12),58,9,15,G,24)
        for i in range(5):
            x=-108+i*38
            disk((x,0,14-i*1.3),56+2.3*i,8,M,20)
            disk((x+5,0,14-i*1.3),56+2.3*i,2.4,C,20)
            for t in spokes(11):disk(cardinal((x+8,0,14-i*1.3),54+2.*i,t),2.6,3,G,6)
        for s in (-1,1):
            for n in range(3):
                beam((84,s*(59+n*5),-12+n*11),(-136,s*(58+n*5),-12+n*11),3,(G,M,C)[n],7)
            for j in range(8):
                x=64-j*30
                bevel((x,58*s,2),(25,14,36),4,M)
                for r in range(3):
                    cube((x,66*s,-2+r*7),(19,3,4),Q if j%3==1 else C)
                ball((x-10,64*s,-12),2.4,G,6,3)
            disk((72,59*s,26),17,31,M)
            jewel((88,59*s,26),13)
            quill((43,36*s,37),(111,59*s,68),11,C)
            quill((-9,46*s,32),(78,68*s,73),11,G)
        bevel((-146,0,26),(53,119,95),12,M)
        bevel((-148,0,78),(71,136,12),5,C)
        bevel((-148,0,85),(56,130,5),4,G)
        for s in (-1,1):
            for i in range(3):cube((-162+i*16,60*s,54),(11,3,24),Q)
            boiler((-152,32*s,80),36,11)
    elif piece=='diadem':
        bevel((0,0,1),(108,71,12),4,M)
        boiler((18,0,4),83.,29.)
        for s in (-1,1):boiler((-24.,29.*s,4),52.,14.)
        jewel((47,0,18),11.)
    elif piece=='tail':
        bevel((-55,0,-18),(124,102,76),12,D)
        bevel((-52,0,3),(118,107,53),7,A)
        bevel((-60,0,31),(112,115,7),3,C)
        for j in range(6):
            x=-17-j*16
            bevel((x,0,34.),(8,112,5),2,G)
            for s in (-1,1):
                bevel((x,55*s,4),(9.,4.,26),1.7,M)
                cube((x,58*s,6),(4.,2.,17.),Q)
        for s in (-1,1):
            for i in range(2):
                pin((-27-54*i,47*s,-42),24,20,D,16)
                pin((-27-54*i,58*s,-42),19,4,G,12)
                pin((-27-54*i,61*s,-42),12,4,A)
            beam((-109,22*s,41),(-1,22*s,41),3,G)
    elif piece=='aft':
        bevel((-54,0,-18),(117,91,65),15,M)
        for i in range(3):
            x=-34-i*25
            disk((x,0,0),39,5,C)
            disk((x-4,0,0),36,4,G)
        disk((-107,0,0),46,27,D)
        disk((-122,0,0),43,8,C)
        disk((-127,0,0),34,4,Q)
        disk((-130,0,0),24,5,G)
        for s in (-1,1):
            quill((-30.,31.*s,-14),(-175.,49.*s,8.),8.,A)
            quill((-52.,16.*s,24),(-150.,32.*s,78.),12.,C)
    elif piece=='rivet':
        # Converging cowcatcher rails, pierced rather than solid.
        for s in (-1,1):
            beam((52,0,-28),(0,95*s,-28),6,G)
            beam((6,0,6),(-23,71*s,11),6,C)
            for i in range(7):
                f=(.5+i)/7
                a=(6-29*f,71*s*f,6+5*f)
                b=(52-52*f,95*s*f,-28)
                beam(a,b,4.4,M if i%2 else I,6,5.)
                beam(add(a,(3.,0.,0.)),add(b,(5.,0.,0.)),1.7,Q if i%2 else C)
            jewel((2,81*s,-23),9.)
        quill((3,0,7),(69,0,-32),12,G)
    elif piece=='sail':
        boiler((0,0,1),49,27)
        for s in (-1,1):
            bevel((-8.,34.*s,19.),(32,27,49),5,C)
            bevel((-5.,34.*s,43.),(29,22,11),3,G)
            for i in range(3):cube((10.,34.*s,15.+i*7),(5.,18.,4.),Q)
    elif piece in ('shoulder','wrist','wing'):
        wheel(['shoulder','wrist','wing'].index(piece))
    elif piece=='spar':
        for i in range(2):
            beam((-i*95,6,0.),(-(i+1)*95,6,0.),5.,G,8)
            beam((-i*95-8,10,0.),(-(i+1)*95+8,10,0.),2.2,I,6)
        for i in range(3):
            p=-95*i
            pin((p,9.,0.),11.,11.,M,10)
            pin((p,15.,0.),9.2,6.,G,10)
            pin((p,18.,0.),6.,5.,A,10)
            pin((p,22.,0.),3.,4.,Q,6)
    elif piece=='horn':
        guard((0,13,0))
        horn=[(0.,0.,0.),(13.,34.,-8.),(54.,74.,7.),(78.,91.,39.),(91.,79.,72.)]
        for j,(a,b) in enumerate(zip(horn,horn[1:])):
            beam(a,b,19.-4*j,(M,C,G,I)[j],10,15.-4*j)
            beam(a,add(a,mul(sub(b,a),.17)),21.-4*j,G,10,19.-4*j)
            if j<3:ball(b,15.-4*j,(A,G,I)[j],10,4)
        jewel((43,39,-3),9.)
        strip([(15.,9.,1.),(23.,34.,0.),(60.,69.,19.),(78.,83.,47.)],2.,2.,Q)
    elif piece=='sash':
        for i in range(3):
            p=(-19*i,24+i*12,i*8)
            bevel(p,(97-12*i,20.,18.),5,A if i<2 else G)
            for n in range(4):pin(add(p,(-24.+n*16.,10.,0.)),3.,6.,Q,6)
            quill(add(p,(1.,0.,0.)),add(p,(-111.-9*i,51.,19)),9.,I if i<2 else M)
        guard((2.,42.,7.))

def tide(piece):
    if piece=='hull':
        shell([(0,-61,68,69),(0,-36,94,94),(0,8,108,108),(0,49,93,93),
               (0,76,58,58),(0,88,23,23)],M,24,pi/24)
        # Enamel vaults are separated by raised, gilded ribs. Narrow slits
        # in the crown show the light from the bell within.
        for j,t in enumerate(spokes(12,pi/12)):
            a=pi/12-.014
            stations=[(111.,-4.),(102.,37.),(79.,66.),(21.,94.)]
            e=[(polar(r,t-a,h),polar(r,t+a,h)) for r,h in stations]
            panel(e,A if j%2 else L)
            for (p,_),(q,_) in zip(e,e[1:]):
                beam(p,q,3.4,G,7,2.4)
            for offset in (-.09,.09):
                strip([polar(111.,t+offset,8.),polar(107.,t+offset*.6,30.),polar(95.,t,49.)],1.9,1.7,Q)
            p=polar(104.,t,-15.)
            ball(p,(8.,8.,11.),G,7,3)
            ball(add(p,polar(6.,t)),6.,Q,7,3)
            for i in (0,1):ball(polar(96.+5*i,t+.21,-25.-i*6),4.-.9*i,I,6,2)
        pipe((0,0,-33),98.,11.,G,24,104)
        pipe((0,0,-43),94.,14.,D,24,100)
        pipe((0,0,-48),96.,7.,I,24)
        for t in spokes(16,pi/16):
            ball(polar(96.,t,-48.),(6.,6.,7.),C,7,3)
            ball(polar(86.,t,-57.),(5.,5.,6.),Q,6,3)
        disk((81.,0.,-15),52.,36.,D,24)
        rim((96.,0.,-15),50.,8.,13.,G)
        for s in (-1.,1.):
            for i in range(3):
                x=91.-21*i
                p=(x,57*s+i*21*s,10.+4*i)
                ball(p,(15.,12.,11.),D)
                jewel(add(p,(10,0,0)),8.)
    elif piece=='diadem':
        pipe((0,0,7),56,23,M,12,26)
        pipe((0,0,15),39,4,G,12)
        for t in spokes(5):
            a=polar(18.,t,13.)
            b=polar(80.,t+.33,45.)
            c=polar(93.,t+.48,83.)
            d=polar(63.,t+.6,116.)
            for n,(u,v) in enumerate(((a,b),(b,c),(c,d))):
                beam(u,v,9.-n*2,(G,M,I)[n],8,7.-n*2)
                ball(u,9.-n*2,G if n!=1 else Q)
            quill(c,polar(119.,t+.4,98.),7.,G)
            ball(d,6.,Q)
        pipe((0,0,39),8,41,G)
        ball((0,0,67),(20,20,31),Q,12,7)
        arc((0,0,66),28,0,pi*2,5.,8.,G,18)
        pipe((0,0,102),5.,14.,I,8,.5)
    elif piece=='tail':
        ball((0,0,0),21,D)
        for i in range(4):
            j=-4*i
            beam((j,0,-22*i),(j-4,0,-22*i-22),14.-i,M,10,12.-i)
            pipe((j,0,-22*i),16-i,5.,G,10,14-i)
            for t in spokes(3):
                ball(add((j,0,-22*i-5),polar(13-i,t)),4.,Q,8,4)
    elif piece=='aft':
        ball((0,0,0),11.,G)
        for i in range(4):
            t=pi*.5*i
            p=polar(30.,t,-53.-i*9.)
            beam((0.,0.,0.),p,4.,I,6,2.)
            bell(p,34.+i,15.,A if i<2 else M)
    elif piece=='rivet':
        beam((0.,0.,0.),(8.,0.,-54.),8.,G,10,5.)
        bell((8,0,-72),46.,27.,L)
        for t in spokes(4):
            p=polar(34.,t,-43.)
            beam((0.,0.,0.),p,3.5,I)
            ball(p,5.,G)
            beam(p,add((8,0,-70),polar(17.,t)),2.7,M)
            ball(add((8,0,-70),polar(16.,t)),3.4,Q)
    elif piece=='sail':
        arc((0,0,0),121.,0.,pi*2,6.,11.,G,32)
        arc((0,0,-6),119.,0.,pi*2,3.,4.,Q,32)
        for t in spokes(12):
            a=polar(119.,t,-9.);b=polar(126.,t+.08,-43.)
            beam(a,b,2.8,G,6)
            ball(a,6.,I,8,4)
            ball(b,5.4,A,8,4)
            ball(add(b,(0.,0.,-8.)),3.4,Q,7,3)
    elif piece in ('shoulder','wrist','wing'):
        i=('shoulder','wrist','wing').index(piece)
        length=(87.,81.,93.)[i]
        r=(15.,11.,9.)[i]
        ball((0,0,0),r*1.18,M,10,6)
        beam((0,0,0),(0,0,-length),r,L,10,r*.56)
        for j in range(5):
            h=-j*length/5.
            if j==4 and i==2:continue
            pipe((0.,0.,h-3.),r*(1.1-j*.076),6.,(G,I)[j%2],10)
            for t in (pi/4,pi*1.25):
                p=polar(r*(1.07-j*.076),t+.41*j,h)
                ball(p,r*.29,Q,6,3)
                quill(p,add(p,polar(24-i*4,t+.41*j,h*.09-12)),4.,(M,G)[j%2])
        if i==2:
            bell((0.,0.,-89.),35.,15.,G)
            ball((0.,0.,-125.),7.,Q)
    elif piece=='spar':
        scrim(86,0.,0.,-31.,17.,31.,18.,8.,5.,A)
        quill((21,4,1.),(1,91,21.),9.,I)
        for i in range(5):
            x=3.-i*6
            quill((x,i*16.,3.),(x-27.,i*16.+28.,36.+i*3),10.,G if i%2 else M)
            ball((x,i*16.,8.+i*3.),4.,Q)
    elif piece=='horn':
        for i in range(5):
            t=i*pi/5.
            p=(44*cos(t),74.+26.*i,63.-i*19.)
            quill((0,0,0),p,12.-i,A if i%2 else I)
            ball(p,7.-.6*i,G,8,4)
            ball(add(p,(4,0,0)),4.-.3*i,Q,8,4)
        guard((0,7,0))
    elif piece=='sash':
        p=(0.,0.,0.)
        for i in range(7):
            q=(23*sin((i+1)*.91),23.+i*4.,-21.-i*23.)
            beam(p,q,9.-i,(M,I)[i%2],7,8.-i)
            ball(q,9.-i,G,9,4)
            ball(add(q,(6.,0.,0.)),5.-i*.4,Q,8,4)
            p=q
        bell(p,24.,11.,I)

def glyph(k):
    """Double-sided crest, suspended clear of the player's eye line."""
    rim((0,0,0),39.,4.,7.,D,24)
    for i,t in enumerate(spokes((8,6,4)[k])):
        u=(.91,.81,.84)[k]*pi/(8,6,4)[k]
        band((0.,0.,0.),41.,t-u,t+u,4.,9.,Q,6)
        disk(cardinal((0.,0.,0.),36.,t),3.,10.,G,6)
    if k==0:
        rim((0.,0.,0.),19.,5.,6.,I,18)
        for t in spokes(4):
            beam(cardinal((0.,0.,0.),12.,t),cardinal((0.,0.,0.),32.,t),3.,Q,6)
        ball((0.,0.,0.),6.,Q,10,4)
    elif k==1:
        strip([(0.,19.,28.),(0.,-14.,-1.),(0.,7.,-1.),(0.,-18.,-31.)],5.,4.,I)
        band((0,0,0),27.,.03*pi,.47*pi,4.,6.,Q,9)
        band((0,0,0),27.,1.03*pi,1.47*pi,4.,6.,Q,9)
    else:
        for i in (-1,1):
            a=(0.,i*18.,-24.);b=(0.,i*-17.,23.)
            beam(a,b,3.6,I,6,5.)
            beam(b,add(b,(0.,-6.*i,8.)),5.,I,6,.5)
            beam((0.,i*17.,-7.),(0.,i*1.,-19.),3.5,Q,6)
            ball(a,5.,G)
    for i in (-1,1):quill((0.,i*40.,0.),(0.,i*63.,12.),5.,G)

def portal(k):
    # Broken arches read as usable holograms. Only low trim meets the floor.
    for u in spokes(6):
        arc((0,0,3.),135.,u-.485,u+.485,7.5,3.5,D,8)
        arc((0,0,5.),135.,u-.46,u+.46,4.25,2.5,Q,8)
        arc((0,0,3.),120.,u-.38,u+.38,2.5,2.5,G,7)
        for r in (123.,134.):pipe(polar(r,u,4.),4.,5.,G,6)
    for s in (-1.,1.):
        y=147.*s
        pipe((0,y,6.),17.,12.,D,8)
        pipe((0,y,16.),14.,13.,A,8,10.)
        pipe((0,y,26.),11.,9.,G,8)
        p=(0.,y,29.)
        if k==0:
            beam(p,(0,y,164.),5.,M,8,3.)
            quill(p,(0.,s*172.,156.),9.,I)
            blade=(0.,s*153.,211.)
            quill((0,y,105.),blade,9.,A)
            quill(blade,(0.,s*52.,269.),8.,G)
            quill((0.,s*157.,169.),(0.,s*113.,275.),8.,I)
            beam((0,y,160.),(0.,s*65.,245.),2.,Q)
        if k==1:
            for i in range(3):
                p=(0.,s*(143.+i*7),28.+59*i)
                beam(p,add(p,(0.,s*6,47.)),6.,A if i!=1 else I,6,3.)
                ball(add(p,(0.,s*6,47.)),6.,Q)
            for i in range(4):
                t=.15+i*.31
                a=(0.,s*160*cos(t),156.+112.*sin(t))
                b=(0.,s*160*cos(t+.25),156.+112.*sin(t+.25))
                beam(a,b,4.,G,5)
                beam(add(a,(0,0,-8)),add(b,(0,0,-8)),1.5,Q,5)
        if k==2:
            for j in range(2):
                h=100.+j*94.
                beam((0,y,h-70.),(0,y,h+14.),6.,M)
                bevel((0,y,h-12.),(14.,26.,12.),4,C)
                bevel((0,y,h+6.),(10.,16.,13.),4,G)
            for j in range(4):cube((0,y+s*6,113.+j*21.),(7.,13.,10.),Q if j%2==0 else G)
            beam((0,y,206.),(0,y*.65,252.),6.,G,6)
            beam((0,y*.66,252.),(0.,s*51.,252.),5.,A,6)
        if k==3:
            for j in range(3):
                p=(0.,y,22.+j*57)
                quill(p,add(p,(0.,s*12.,75.)),8.,I if j==0 else M)
                beam(add(p,(0.,-4*s,0.)),add(p,(0.,8*s,64.)),2.7,Q)
            for j in range(2):
                a=(0,y+11.*s,193.+j*19.);b=(0.,s*51.,245.+j*14.)
                beam(a,b,6.-j,C if j==0 else G,6,3.)
                for m in range(4):cube(add(a,mul(sub(b,a),.14+.22*m)),(9.,7.,11.),Q)
        if k==4:
            x=(0.,s*141.,176.)
            beam(p,x,6.,A,8,3.)
            for j in range(4):
                a=(0.,s*146.,46.+j*36.)
                quill(a,add(a,(s*8.,s*26.,46.+j*5.)),8.,I if j%2 else G)
                ball(add(a,(0.,0.,11.)),4.,Q)
            quill(x,(0.,s*103.,251.),10.,I)
            beam((0.,s*118.,220.),(0.,s*51.,273.),4.,G)
            bell((0.,s*91.,228.),23.,9.,M)
        if k==5:
            for n in range(2):
                strip([(6.*n,147.*s,31.),(0.,(152.-n*15)*s,107.),
                    (7.*n,(139.+n*14)*s,185.),(0.,(98.+n*12)*s,219.),
                    (0.,(48.+n*7)*s,245.+19*n)],4.,2.,I if n else G)
            for j in range(3):
                p=(0.,s*147,74.+42.*j)
                ball(p,10.,M,8,4)
                ball((7.,p[1],p[2]),7.,Q,7,4)
                ball((-7.,p[1],p[2]),7.,Q,7,4)
            bell((0.,s*112.,200.),31.,12.,G)
        beam((0.,s*136.,29.),(0.,s*136.,180.),1.8,Q)
        for x in (-1.,1.):
            disk((x*9.,y,25.),6.,5.,Q,8)

def landmark(k):
    """Court-specific floating landmarks, well beyond the play boundary."""
    def strut(a,b,n=11.):beam(a,b,n,G,6)
    if k==0:
        # A high seaward arch carries six prismatic breakwaters.
        rim((0.,0.,390.),298.,22.,35.,D,32)
        rim((12.,0.,390.),283.,7.,40.,Q,32)
        for t in spokes(8,pi/8):
            p=cardinal((0.,0.,390.),322.,t)
            q=cardinal((0.,0.,390.),434.,t)
            quill(p,q,35.,I)
            disk(p,38.,64.,A,8)
            disk(add(p,(30.,0.,0.)),27.,12.,G,8)
            disk(add(p,(37.,0.,0.)),18.,9.,Q,8)
        for s in (-1.,1.):
            for i in range(3):
                p=(0.,s*(155.+i*105),55.+i*84)
                quill(p,(96.,s*(147.+i*129),599.+i*126),74.-i*14.,A if i%2 else I)
                quill((104.,p[1],p[2]),(109.,p[1]+s*20.,438.+117*i),18.,Q)
        beam((0.,0.,146.),(0.,0.,579.),58.,G,6,2.)
    if k==1:
        for s in (-1.,1.):
            for i in range(4):
                j=s*(110+i*119)
                p=(0.,j,124.+i*66)
                q=(25.,j*.64,773.-i*66)
                quill(p,q,76.-11*i,M if i%2 else I)
                beam(add(p,(50.,0.,0.)),add(q,(37.,0.,-51.)),9.,Q,5,2.)
            quill((0.,0.,400.),(-95.,s*606.,591.),71.,G)
            strut((0.,0.,447.),(-41.,s*567.,633.),5.)
        disk((0.,0.,473.),131.,65.,M,10)
        jewel((41.,0.,473.),72.)
        rim((31.,0.,473.),219.,9.,31.,G,26)
        for t in spokes(9):disk(cardinal((31.,0.,473.),219.,t),21.,47.,Q,7)
    if k==2:
        for i in range(3):
            j=(i-1)*351.
            p=(0.,j,319.+91.*(i%2))
            rim(p,201.,29.,51.,M,24);rim(add(p,(26.,0.,0.)),198.,7.,18.,G,24)
            for t in spokes(9,i*.12):
                beam(cardinal(p,22.,t),cardinal(p,203.,t+.25),14.,C,5,8.)
                disk(cardinal(p,217.,t),24.,68.,I,6)
            jewel(add(p,(18.,0.,0.)),61.)
            for s in (-1.,1.):
                boiler((-121.,j+s*54.,341.),325.+135.*(i%2),51.)
        bevel((0.,0.,122.),(312.,985.,78.),24.,D)
        for i in range(13):cube((159.,(i-6)*71.,122.),(19.,31.,34.),Q)
    if k==3:
        for s in (-1.,1.):
            for i in range(4):
                p=(0.,s*(84.+i*127.),80.)
                h=569.-i*111.
                bevel(add(p,(0.,0.,h*.5)),(163.,96.,h),18.,D if i%2 else A)
                boiler(add(p,(0.,0.,h)),210.-24*i,53.)
                for j in range(4):cube(add(p,(84.,0.,h-52.-j*31.)),(21.,57.,14.),Q if j%2 else G)
                strut(add(p,(89.,0.,h*.17)),add(p,(89.,0.,h*.62)),9.)
            strut((0.,s*488.,265.),(0.,s*69.,808.),15.)
            strut((0.,s*488.,282.),(0.,s*69.,825.),6.)
        bevel((99.,0.,116.),(131.,962.,57.),14.,M)
        rim((147.,0.,531.),144.,23.,22.,G,18)
        jewel((183.,0.,531.),91.)
    if k==4:
        for t in spokes(9):
            p=polar(44.,t,270.);q=polar(361.,t,618.+166.*sin(t))
            beam(p,q,18.,G,7,6.)
            leaf(p,t+.2,294.,42.,370.+166.*sin(t),96.,I)
            ball(q,21.,Q)
            bell(add(q,(0.,0.,-66.)),95.,55.,M)
        for i in range(3):arc((0.,0.,360.+i*47.),133.+35*i,0.,2*pi,16.,23.,G if i%2 else Q,24)
        bell((0.,0.,304.),353.,184.,A)
        pipe((0.,0.,594.),35.,311.,G,9,5.)
        ball((0.,0.,778.),47.,Q)
    if k==5:
        for i in range(9):
            f=i-4
            p=(22.*cos(f*.3),131.*f,544.+129.*sin(f*.78))
            j=182.-18.*abs(f)
            ball(p,(j*.45,j*.4,j*.72),Q if i%2==0 else I,10,6)
            for h in (-1.,1.):pipe(add(p,(0.,0.,j*.59*h)),j*.36,j*.18,G,10)
            for t in spokes(4):
                strip([add(p,polar(j*.31,t,j*.59)),add(p,polar(j*.51,t)),add(p,polar(j*.31,t,-j*.59))],4.,7.,M)
            beam(add(p,(0.,0.,-j*.66)),(0.,p[1],p[2]-257.),7.,G)
            bell(add(p,(0.,0.,-269.)),52.,26.,A)
            if i>0:strut(previous,p,6.)
            previous=p
    for r in range(3):
        arc((0.,0.,62.+r*19.),221.+r*52.,0.,2*pi,12.,14.,G if r==1 else M,22)
    pipe((0.,0.,-26.),39.,182.,D,12,221.)
    pipe((0.,0.,-118.),42.,17.,Q,9)

def emit(tag,hue,mirror=False):
    z.stem='cfall_'+tag
    if mirror:
        z.pts=[(x,-y,h) for x,y,h in z.pts]
        z.faces=[(a,c,b) for a,b,c in z.faces]
    assert len(z.pts)>10,(tag,len(z.pts))
    z.write((0,0,0))
    if not z.bpy:return
    mesh=z.bpy.data.objects[z.stem]
    for slot in mesh.material_slots:
        if slot.material.name not in ('Enamel FFF0FF','Enamel FF355C'):continue
        name='Aurora '+hue
        glow=z.bpy.data.materials.get(name)
        if not glow:
            glow=slot.material.copy();glow.name=name
            pigment=tuple((b/255.)**2.2 for b in bytes.fromhex(hue))+(1.,)
            glow.diffuse_color=pigment
            m=glow.node_tree.nodes.get('Principled BSDF')
            for pin in ('Base Color','Emission Color'):m.inputs[pin].default_value=pigment
            m.inputs['Emission Strength'].default_value=1.68
        slot.material=glow
    mesh['Runtime mesh']=z.stem+'.tri'

def generate():
    for k,name in enumerate(z.sets):
        for part in layout:
            z.setup(k,part)
            piece=part.removesuffix('_l').removesuffix('_r')
            if piece=='heart':iris(k)
            elif piece=='ring':dial(k)
            else:(ray,engine,tide)[k](piece)
            emit(name+'_'+part,lights[k*2],part.endswith('_l'))
        total=sum(z.totals[f'cfall_{name}_{part}'] for part in layout)
        print(f'{titles[k]} / {total:,} triangles across {len(layout)} moving parts')
    for k,name in enumerate(sites):
        for suffix,maker in (('gate',portal),('sky',landmark)):
            z.setup(k//2,suffix)
            maker(k)
            emit(name+'_'+suffix,lights[k])
    for k,name in enumerate(stations):
        z.setup(k,name)
        glyph(k)
        emit('key_'+name,gates[k])
    assert len(z.totals)==75
    print(f'Crownfall / {len(z.totals)} meshes, {sum(z.totals.values()):,} source triangles')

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
    scene.frame_start=1;scene.frame_end=180
    scene.render.fps=30
    scene.render.resolution_x=1810;scene.render.resolution_y=695
    scene.render.resolution_percentage=100
    scene.world=bpy.data.worlds.new('Overcast harbor')
    scene.world.color=(.061,.094,.132)
    for title,frame in [('Summons',1),('First signal',11),('Open',50),('First blast',61),('Flinch',68),('Second signal',101),('Split',138),('Finale',151),('Recover',169)]:
        scene.timeline_markers.new(title,frame=frame)
    data=zlib.decompress((ART/'CrownfallCycle.z').read_bytes()).decode('ascii')
    poses={}
    for row in data.splitlines():
        name,frame,bone,piece,*floats=row.split('\t')
        i=int(bone)
        assert layout[i]==piece
        x,y,h,pitch,yaw,roll=map(float,floats)
        mat=Euler((-radians(roll),-radians(pitch),radians(yaw)),'XYZ').to_matrix().to_4x4()
        mat.translation=(x,y,h)
        poses[name,int(frame),i]=mat
    assert len(poses)==3*20*181
    live=[]
    for k,name in enumerate(z.sets):
        group=bpy.data.collections.new('%02d   %s'%(k+1,titles[k]))
        scene.collection.children.link(group)
        desc=bpy.data.armatures.new(titles[k]+' / 20 pivots')
        body=bpy.data.objects.new(titles[k],desc)
        body.location=(0.,[-658.,60.,644.][k],[258.,242.,295.][k])
        body.rotation_euler.z=radians([-19,-37,-26][k])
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
        for frame in range(181):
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
        body.animation_data.action.name=titles[k]+' / Twin warning'
        body['Runtime']='CrownfallPose.h / Pose'
        body['Units']='centimeters'
        body['Cadence']='180 frames at 30 fps with final seam at 181'
        body.select_set(False)
        seen=set()
        for i,label in enumerate(labels):
            stem='cfall_'+name+'_'+layout[i]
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
    for frame in range(181):
        scene.frame_set(frame+1)
        for body,part,name,i in live:
            expected=body.matrix_world@poses[name,frame,i]
            rel=expected.inverted()@part.matrix_world
            err=max(rel.translation.length,rel.to_quaternion().angle*.1 if rel.to_quaternion().w>=0. else 0.)
            worst=max(err,worst)
            assert err<.005,(frame,name,i,err,rel)
    print(f'Crownfall / {len(live)*181:,} world transform checks, largest drift {worst:.6f} cm')
    group=bpy.data.collections.new('05   Atrium')
    scene.collection.children.link(group)
    def record(label,obj):
        item=bpy.data.objects.new(label,obj)
        group.objects.link(item)
        return item
    deck=bpy.data.meshes.new('Slate')
    deck.from_pydata([(i*14000.,j*14000.,-.05) for i,j in [(-1,-1),(1,-1),(1,1),(-1,1)]],[],[(0,1,2,3)])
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
    area('Canvas',(1063,-628,1210),(0,0,250),(1.,.81,.62),1230.,38000000.)
    area('Sky',(673,1430,764),(0,0,228),(.57,.79,1.),836.,19000000.)
    area('Breakwater',(-823,22,1073),(0,0,340),(.47,.72,1.),917.,36000000.)
    camera=bpy.data.cameras.new('The watch')
    camera.type='ORTHO';camera.ortho_scale=2210.;camera.clip_end=20000.
    target=record('Lineup',camera)
    orient(target,(2670.,-50.,618.),(0.,-50.,263.))
    scene.camera=target
    scene.frame_set(44)
    scenery=bpy.data.collections.new('04   Crownfall architecture')
    scene.collection.children.link(scenery)
    for k,name in enumerate(sites):
        for suffix,x,h,scale in [('gate',0.,0.,1.),('sky',-550.,101.,.44)]:
            prop=bpy.data.objects['cfall_'+name+'_'+suffix]
            scene.collection.objects.unlink(prop)
            scenery.objects.link(prop)
            prop.location=(x,(k-2.5)*586.,h)
            prop.scale=(scale,)*3
    for k,name in enumerate(stations):
        prop=bpy.data.objects['cfall_key_'+name]
        scene.collection.objects.unlink(prop)
        scenery.objects.link(prop)
        prop.location=(0.,(k-2.5)*586.,251.)
    scenery.hide_render=True
    scenery.hide_viewport=True
    scene.render.filepath='//CrownfallPreview.png'
    bpy.ops.wm.save_as_mainfile(filepath=str(ART/'Crownfall.blend'),compress=True)
    if '--inspect' in sys.argv:
        folder=PROJECT/'Saved/Release13/CrownfallProbe'
        folder.mkdir(exist_ok=True,parents=True)
        for frame in (44,65,147):
            scene.frame_set(frame)
            scene.render.filepath=str(folder/f'Watch{frame}.png')
            bpy.ops.render.render(write_still=True)

        for group in scene.collection.children:
            if group.name.startswith(('01','02','03')):group.hide_render=True
        scenery.hide_render=False
        scenery.hide_viewport=False
        scene.render.resolution_x=1980
        scene.render.resolution_y=510
        camera.ortho_scale=3560.
        orient(target,(2850.,0.,882.),(0.,0.,261.))
        scene.render.filepath=str(folder/'Landmarks.png')
        bpy.ops.render.render(write_still=True)

if __name__=='__main__':
    generate()
    if z.bpy:studio()
