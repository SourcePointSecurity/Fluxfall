"""Landscape silhouettes and moving-setting props."""
from Craft import *

def highland():
    d=0
    open_set(d,'range',1)
    # Fold ridges around a snow cap with independent, broken cornices.
    peaks=[(0,0,256,389,940,2),(-513,-263,290,363,749,3),(496,-141,379,268,630,7),(-186,484,323,411,577,5)]
    for x,y,w,l,h,k in peaks:
        a=k*.91
        def profile(z,f):return (x+z*68*cos(a),y+z*31*sin(a),h*z,w*f,l*f)
        contour((0,0,0),[profile(z,f) for z,f in [(0,1.),(.36,.89),(.56,.65),(.87,.28),(.997,.07)]],7,M if k%2 else L,.078,a)
        contour((0,0,0),[profile(z,f) for z,f in [(.71,.54),(.86,.315),(1.016,.066)]],7,I,.082,a+.14)
        for i,t in enumerate(spokes(7,a)):
            def u(q,s,r):
                m,n,b,W,H=profile(q,s)
                return (m+W*cos(t+r),n+H*sin(t+r),b)
            triangular([u(.73,.56,-.28),u(.74,.55,.39),u(.52+.036*(i%3),.81,.04)],6,I if i%2 else F)
    done()
    open_set(d,'needle',1)
    for j in range(3):
        x,y=(190*j-201,172*(j%2))
        contour((x,y,0),[(0,0,0,301,320),(31,-12,288,234,244),(62,41,565+79*j,119,86),(53,-8,653+79*j,39,41)],6,L if j==1 else A,.123)
        contour((x,y,0),[(47,24,530+j*79,155,132),(52,36,607+79*j,89,95),(55,-9,736+79*j,8,11)],6,F,.12)
    done()
    open_set(d,'skirt',1)
    for x,y,z,r,c in [(0,-241,57,395,I),(-340,68,25,386,F),(315,42,20,447,I),(0,337,21,396,I)]:
        ball((x,y,z),(r,r*.83,r*.31),c,8,3)
    done()
    open_set(d,'cliff',1)
    for i in range(-2,3):
        x,y=73*cos(i*4),320*i
        h=[770,810,640,904,799][i+2]
        contour((x,y,0),[(0,20,0,520,262),(-71,-51,h*.55,405,281),(21,7,h-34,383,220)],6,M if i%2 else L,.12)
        contour((x,y,0),[(21,6,h-67,391,239),(19,7,h+13,415,232),(-5,27,h+67,277,191)],6,I,.07,.14)
    done()
    open_set(d,'tree')
    pipe((0,0,305),48,610,M,8,11)
    # Mountain fir; lower limbs leave the sightline open beneath a
    # threshold, tips carry broken snow instead of a plain cone.
    for k in range(5):
        z=310+k*91.;w=215-k*27.
        pipe((0,0,z+61),.64*w,172,L,7,25)
        for j,a in enumerate(spokes(7,.71*k)):
            leaf((0,0,z+101),a,w*(.96+.1*cos(j*6.57)),w*.32,-147,-11,L,False)
            if (j+2*k)%3:
                leaf((0,0,z+119.),a-.06,w*.88,w*.26,-117,-8,I if j%2 else F,False)
    pipe((0,0,815),69,188,I,6,2)
    done()
    open_set(d,'shrub')
    for j,a in enumerate(spokes(9)):
        leaf((0,0,8.),a,190.-14*(j%4),44.,55.+91.*(j%3),66,L if j%3 else F,False)
    for j,a in enumerate(spokes(6)):
        ball(polar(84,a,65.+j*11),34,C if j%2 else B,5,2)
    done()
    open_set(d,'stone',1)
    for i in range(3):
        x,y=(91*i-112,82*cos(i*3.1))
        v=106.+i*54.
        ball((x,y,12.),(181,247.,v),L,6,3)
        ball((x,y,v*.69),(169,202.,v*.46),I,7,3)
    done()

def desert():
    d=1
    for key,N,xpitch,u in [('range',4,346,.74),('cliff',3,472,1.)]:
        open_set(d,key)
        for j in range(N):
            h=758.+143*sin(j*7.21)
            x,y=(121*cos(j*4),xpitch*(j-.5*(N-1)))
            for i,(lo,hi,v1,v2,c) in enumerate([(0,.33,1.,.79,M),(.322,.42,.86,.71,C),(.413,.47,.75,.74,G),(.46,.68,.74,.62,A),(.67,.813,.66,.48,M),(.81,.93,.54,.46,A),(.922,1.,.56,.48,I)]):
                contour((x,y,0),[(161*lo,0,h*lo,562*u*v1,486*u*v1),(161*hi,23,h*hi,562*u*v2,486*u*v2)],7,c,.019,j*.31+i*.03)
        done()
    open_set(d,'skirt')
    for j in [-1,0,1]:
        contour((0,j*364.,0),[(-75,0,-176,910,502),(30,0,-35,838,472),(141,-33,52,591,371),(330,-71,136+37*j,216,88)],9,G if j!=1 else A,.05)
    done()
    open_set(d,'needle')
    # Broken shaft of an astronomical alignment array.
    contour((0,0,0),[(0,0,0,371,352),(0,0,468,271,246),(20,0,626,206,205)],8,A,.06)
    for i in [-1,1]:
        cornice((135*i,0,0),218,319,565,411-(i+1)*68,88,179,L)
        cube((208*i,0,706),(44,298,222),G)
        cube((227*i,0,713),(48,101,189),F)
    done()
    open_set(d,'tree',1)
    # A ring of cropped fronds at the bend in the trunk.
    for j in range(9):
        x=22*cos(j/2);y=28*sin(j/2)
        pipe((x,y,28.+64*j),60-j*2,75,A if j%2 else M,7,52-j*2)
    for i,a in enumerate(spokes(11,.35)):
        reach=243+81*(i%2)
        leaf((0,-19,540.),a,reach,56,-68-51*(i%3),139.,L)
        for j in range(2):
            leaf((0,-19,562.),a+(j-.5)*.14,reach*.84,29.,-91-51*(i%3),120.,F if i%3 else L,False)
    for j,a in enumerate(spokes(7)):
        leaf((0,-17,573),a,159,45,154+69*sin(j),43,L if j%2 else G,False)
        ball(polar(81,a,533),(28,29,48),G,5,2)
    done()
    open_set(d,'shrub')
    for i,a in enumerate(spokes(14)):
        leaf((0,0,-31),a,58+64*(i%2),33,217+94*sin(i*7),18,F if i%3 else L,False)
    for i,a in enumerate(spokes(5)):
        t=polar(48,a,356-31*i)
        beam((0,0,0),t,4,G,5)
        ball(t,(19,19,35),C,5,2)
    done()
    open_set(d,'stone')
    for j in range(4):
        t=j*3.63
        c=polar(124,t,0)
        contour(c,[(0,0,0,134,90),(47,37,129,109,86),(76,41,190+62*cos(j),74,59)],6,A if j%2 else C,-.09,t)
    done()

def rain():
    d=2
    # Adjacent finance district. Arrayed lighted floors wrapping a pair
    # of tapered office towers. Tapered roof fins hold winking aerials.
    open_set(d,'range',1)
    for i,h in enumerate([692,933,544]):
        x,y=166*sin(i*5.57),571*(i-1)
        cube((x,y,h*.5),(903,521,h),D)
        for z in range(53,h-62,121):
            cube((x+452,y,z),(9,442,32),F if z%3==1 else M)
            cube((x+433,y+42,z-22),(47,451,9),A)
        cube((x,y,h+31),(477,465,65),M)
        cube((x+209,y,h+36),(69,479,28),B if i%2 else F)
    done()
    open_set(d,'needle',1)
    cornice((0,0,0),702,692,0,881,408,411,D)
    pipe((0,0,871),282,123,A,7)
    pipe((0,0,951),163,94,M,7)
    for j in range(7):
        z=172.+97*j
        r=418.-20.*j
        hoop((0,0,z),r,42,16,B if j%3==2 else L,7)
    for a in spokes(3):
        pipe(polar(133,a,925.),12,179,A,5,5)
        ball(polar(133,a,1013.),7,S,5,2)
    done()
    open_set(d,'skirt',1)
    for j in range(-3,4):
        h=[259,452,527,419,292,410,321][j+3]
        cube((195.*sin(j),247.*j,h*.5),(965,233,h),L if j%2 else M)
        for i in range(3):
            cube((195.*sin(j)+484,247.*j,h*(.27*i+.19)),(9,197,45),A)
    done()
    open_set(d,'cliff')
    cube((0,0,482),(1112,1121,962),M)
    for i in range(8):
        z=71.+108.*i
        cube((557,0,z),(38,1100,62),D)
        for y in [-451,-230,-9,212,433]:
            cube((580,y,z),(14,194,46),F if i%4==0 else L if (i+y)%5 else B)
    for i in [-1,1]:cube((565,i*551,480),(96,81,962),A)
    done()
    open_set(d,'tree')
    pipe((0,0,172),67,343,M,8)
    for j,a in enumerate(spokes(5,.2)):
        q=polar(121,a,418.+j*55)
        beam((0,0,269),q,17,C,5)
        for i in range(4):
            t=a+.57*i
            leaf(q,t,173.,51.,109.*cos(t),108.,B if i%2 else F,False)
            if i==0:
                end=add(q,polar(89,t,-73))
                beam(q,end,4,I,5)
                ball(end,(16,16,41),S,6,3)
    done()
    open_set(d,'stone')
    cube((0,0,423),(713,518,845),D)
    for j in range(-2,3):
        cube((80*j,257,384),(46,74,768),B if j%2 else L)
        cube((80*j,-257,446),(46,74,768),A if j%2 else F)
    done()
    open_set(d,'shrub')
    cube((0,0,38),(722,148,76),A)
    for i in range(-4,5):
        z=372.+127*cos(i*3.57)
        pipe((85.*i,0,z*.5),13,z,F if i%2 else B,5)
        for j in [-1,1]:
            leaf((85.*i,0,z*.77),.5+j*1.57,74.,24.,31.,66.,L if j==1 else F,False)
    done()

