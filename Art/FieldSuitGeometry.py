"""Modular fitted armor for Fluxfall. Centimeter bone-local source meshes.
Run with Python 3 before Art/FieldSuit.py in Blender 5.3. Each role uses
the same origins as Source/Flux/FieldSuitPose.h. +X forward, +Y starboard.
"""
from pathlib import Path
from math import cos,sin,pi,radians,sqrt
import sys
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here))
import Zephyr as z
from Zephyr import D,M,A,I,C,G,L,F,B,S,Q,pipe,ball,cube,arc,beam,sub,add,mul,tr,cross,dot,unit,polar,spokes

names='hips spine chest neck upper fore palm thigh calf foot digit tip stage'.split()
pilots='vega moss lux flint nyx sol rook iris tern briar lyra beryl echo ferris kora vale juno cairn rill orris suri kest'.split()
sets='Breakwater Heartroot Starweave Firewatch Quickdraw Hourglass Deepwell Highcall'.split()
slots='Helmet Visor Gorget Pauldrons Mail Cuirass Bracers Gauntlets Belt Legplates Greaves Boots Cloak Amulet Ring'.split()
# Three hidden track swatches are remapped to the fitted rank in engine.
# Preserve dyable shell and jewel as distinct materials throughout.
palette='141c29 647b93 1655dd dce5e4 664335 d3a264 293544 e61933 21ef4a bd25eb ff355c'.split()
counts={}
def begin(stem):
    z.setup(0,'')
    z.stem='suit_'+stem;z.colors=palette[:]
def save():
    # The reader caps the ordinary and fallback paths to ten materials.
    if len(set(z.groups))>10:z.groups[:]=[D if k==L else k for k in z.groups]
    z.write((0,0,0))
    counts[z.stem]=len(z.faces)
def spin(start,angle,origin=(0,0,0),axis='x'):
    c,s=cos(radians(angle)),sin(radians(angle))
    def rotate(p):
        x,y,h=sub(p,origin)
        if axis=='x':return add(origin,(x,y*c-h*s,y*s+h*c))
        if axis=='y':return add(origin,(x*c+h*s,y,-x*s+h*c))
        return add(origin,(x*c-y*s,y*c+x*s,h))
    z.pts[start:]=[rotate(p) for p in z.pts[start:]]
def block(p,d,m,r=.14,turn=0):
    # Bevelled face with a small bevel along each vertical corner.
    x,y,h=(v*.5 for v in d)
    a=min(x*.47,y*.47,h*.48,r)
    profile=[]
    for dh,off in ((-h,a*.5),(-h+a,0),(h-a,0),(h,a*.5)):
        X,Y=x-off,y-off
        for i,j in [(X-a,-Y),(X,-Y+a),(X,Y-a),(X-a,Y),(-X+a,Y),(-X,Y-a),(-X,-Y+a),(-X+a,-Y)]:
            profile.append(add(p,tr((i,j,dh),radians(turn))))
    z.extrusion(profile,4,8,m)
def skin(stations,m,n=16,shape=1.0):
    # Piecewise superellipse. Distinct profiles across each joint leave room
    # for the collared bearing and the corresponding fitted outer shell.
    def powr(t):return (1 if t>=0 else -1)*abs(t)**shape
    z.extrusion([(x+rx*powr(cos(a)),y+ry*powr(sin(a)),h)
        for h,x,y,rx,ry in stations for a in spokes(n)],len(stations),n,m)
def shield(p,w,h,d,m,kind=0,direction=1,tilt=0):
    # Beveled broad plates. Front is +X by default, sides use a Y normal.
    outline=[
      [(-.94,.77),(-.69,1),(.69,1),(.94,.77),(.92,-.46),(.71,-.8),(0,-1),(-.71,-.8),(-.92,-.46)],
      [(-.98,.51),(-.61,.98),(0,.87),(.61,.98),(.98,.51),(.7,-.57),(0,-1.2),(-.7,-.57)],
      [(-1,.47),(-.51,.9),(0,1.1),(.51,.9),(1,.47),(.98,-.39),(0,-1.19),(-.98,-.39)],
      [(-1,.81),(-.46,.99),(.46,.99),(1,.81),(.85,-.97),(.47,-.82),(-.47,-.82),(-.85,-.97)],
      [(-1,.59),(-.7,1),(.7,1),(1,.59),(.79,-.84),(.61,-1),(-.61,-1),(-.79,-.84)],
      [(-1,.94),(.99,.94),(.68,.34),(.78,-.38),(.96,-.94),(-.96,-.94),(-.78,-.38),(-.68,.34)],
      [(-1,.29),(-.72,.83),(-.41,1),(.41,1),(.72,.83),(1,.29),(.93,-.27),(.52,-.86),(0,-1.04),(-.52,-.86),(-.93,-.27)],
      [(-1,.95),(0,.77),(1,.95),(.76,-.48),(0,-1.11),(-.76,-.48)]
    ][kind%8]
    # Universal outer ring orientation, +X. Mirroring is done after winding.
    outline=list(reversed(outline))
    pts=[]
    for scale,depth in ((.87,-.5),(1,-.16),(.96,.22),(.81,.5)):
        for a,b in outline:
            pts.append(add(p,tr((d*depth,a*w*.5*scale,b*h*.5*scale),radians(tilt))))
    # A star-shaped cap must fan out from its center. Fans anchored on a
    # shoulder of the plate would bridge the notch in the cut profiles.
    k=len(z.pts);n=len(outline)
    z.pts.extend(pts)
    z.pts.extend(add(p,tr((d*q,0,0),radians(tilt))) for q in (-.5,.5))
    for a in range(n):
        b=(a+1)%n
        z.tri(k+4*n,k+b,k+a,m)
        z.tri(k+4*n+1,k+3*n+a,k+3*n+b,m)
        for j in range(3):z.poly(k+j*n,[a,b,b+n,a+n],m)
    if direction!=1:spin(k,180 if direction==-1 else 90,p,'z')
def coin(p,r,d,m,n=16,axis='x'):
    a=(d/2,0,0) if axis=='x' else (0,d/2,0) if axis=='y' else (0,0,d/2)
    beam(sub(p,a),add(p,a),r,m,n)
def trim(p,axis='x',r=1.):
    coin(p,r,.45*r,D,8,axis)
    a=(.26*r,0,0) if axis=='x' else (0,.26*r,0) if axis=='y' else (0,0,.26*r)
    coin(add(p,a),r*.59,.16*r,M,6,axis)
def tracks(p,s=1.,axis='x'):
    for j,m in enumerate((F,B,S)):
        if axis=='x':cube(add(p,(0,1.55*s*(j-1),0)),(.31*s,1.14*s,.62*s),m)
        elif axis=='y':cube(add(p,(1.55*s*(j-1),0,0)),(1.14*s,.31*s,.62*s),m)
        else:cube(add(p,(1.55*s*(j-1),0,0)),(1.14*s,.62*s,.31*s),m)
def crest(p,k,r=1.,axis='x'):
    # Family-specific sculpted seal with a separate rarity lens.
    j=len(z.pts)
    def t(a,b,c):return add(p,(a*r,b*r,c*r))
    coin(p,1.23*r,.25*r,D,8)
    coin(t(.2,0,0),1.14*r,.15*r,G if k in (1,4,5) else M,6+k)
    coin(t(.29,0,0),.93*r,.11*r,A,6+k)
    def line(y,h,v,w,mat=I):
        beam(t(.42,y,h),t(.42,v,w),.087*r,mat,5)
    if k==0:
        for h in [-.28,.25]:line(-.66,h,0,h-.26);line(0,h-.26,.66,h)
    elif k==1:
        for d in (-1,1):line(0,-.5,.56*d,.09);line(.56*d,.09,0,.59)
        line(0,-.5,0,.5)
    elif k==2:
        for a in spokes(6):line(.32*cos(a),.32*sin(a),.78*cos(a),.78*sin(a))
    elif k==3:
        for d in (-1,1):line(0,-.57,.44*d,.21);line(.44*d,.21,.25*d,.51)
    elif k==4:
        for d in (-1,1):line(-.56,.35*d,.49,.42*d);line(.49,.42*d,.26,0)
    elif k==5:
        line(-.4,-.5,.4,.5);line(.4,-.5,-.4,.5)
        for d in (-1,1):line(-.4,.5*d,.4,.5*d)
    elif k==6:
        coin(t(.41,0,0),.64*r,.1*r,M,12);coin(t(.51,0,0),.41*r,.12*r,D,12)
    else:
        for d in (-1,1):line(.04*d,-.2,.6*d,.51);line(.06*d,-.5,.51*d,.08)
    coin(t(.61,0,0),.23*r,.16*r,Q,5+k%4)
    if axis=='y':spin(j,90,p,'z')
    if axis=='z':spin(j,-90,p,'y')
    if axis=='back':spin(j,180,p,'z')
def leaf(c,t,r,w,h,d,col,detail=True):
    path=[]
    stations=[(0,.22),(.36,.77),(.62,1.),(.85,.57),(1,.145)] if detail else [(0,.22),(.47,1.),(1,.19)]
    for u,k in stations:
        rise=h*u+4*d*u*(1-u)
        a=max(.136,w*k)
        path.extend(add(c,tr((r*u,y,rise+e),t)) for y,e in ((a,0),(0,.41*a),(-a,0),(0,-.3*a)))
    z.extrusion(path,len(stations),4,col)

def body():
    begin('hips')
    skin([(-11,-1,0,8,13),(-5,0,0,11,16),(2,0,0,12,17),(8,0,0,10.5,15)],D,18,.78)
    for s in [-1,1]:
        block((4,14.2*s,-.7),(12,6,13),L,1.5,s*7)
        trim((10.2,13*s,.5),'x',1.4)
        shield((9.5,6*s,-2),9,13,2.5,C,4,tilt=12*s)
        for k in range(4):
            cube((11,6*s,-4+1.5*k),(.71,7,1.),L,s*.05)
    save()
    begin('spine')
    skin([(-11,0,0,10.3,15),(-4,0,0,10,14),(5,0,0,11,15.2),(13,0,0,13,17.5)],L,20,.84)
    for h in (-6,-2,2,6):
        trimmer(h,11.45+.1*h,15.1+.12*h,1.9,D)
        shield((11+.08*h,0,h+.5),16,4.5,2.1,M if h==-6 else L)
        for s in [-1,1]:beam((8.3,s*11,h+1),(10.6,s*7,h-1),.75,M,6)
    save()
    begin('chest')
    skin([(-8,0,0,12,14.9),(-1,0,0,13,18),(9,0,0,13.8,19.4),(17,0,0,13,20.5),(21,0,0,11,18),(24,0,0,7,11)],D,24,.82)
    for s in [-1,1]:
        shield((11.98,7.15*s,11),14.5,17,4.4,L,0,tilt=s*14)
        shield((14.2,6.7*s,11.1),12,14,1.4,A,0,tilt=s*14)
        for j in range(3):
            beam((14.3,4*s,5.+j*2.),(12.1,13*s,7.+j*2.),.45,M,6)
        beam((.8,10*s,22),(-7,18*s,13),3.8,L,10)
        trim((14.7,3.6*s,14.8),'x',1.1)
        block((-12,7.8*s,8),(6,5.2,14),L,1.6)
    shield((-13.6,0,8),12,23,3.3,M,4,-1)
    for j in range(7):cube((-15.5,0,-.2+2.4*j),(.7,8,1.1),D)
    block((14.1,0,10),(3.1,3.3,13),D,.6)
    cube((15.75,0,10),(.45,.77,8),Q)
    save()
    begin('neck')
    pipe((.5,0,2),8.5,16,D,18,7.9)
    for j in range(6):pipe((.5,0,-2+j*2.1),8.9-.11*j,.9,M if j in [0,5] else L,18)
    # Bellows seat and overlapping fabric fold, underneath the gorget.
    skin([(-5.5,0,0,10.1,13.1),(-3.8,0,0,10.4,12.51),(-1.3,0,0,9.88,11.3),
          (.45,0,0,9.67,10.87),(2.47,.2,0,9.11,9.75)],L,19,.88)
    trimmer(-3.09,10.58,12.7,1.14,D)
    trimmer(.55,9.96,10.91,1.67,M)
    for side in (-1,1):
        block((8.72,side*4.95,-.95),(1.34,4.35,3.54),L,.32,side*23)
        trim((9.46,side*4.54,-.83),'x',.62)
        block((.33,side*10.71,1.19),(4.98,1.02,3.18),D,.45)
        coin((.44,side*11.24,1.24),1.,.56,A,7,'y')
    shield((9.75,0,-.73),5.2,4.63,1.29,D,2)
    cube((10.44,0,-.54),(.28,3.45,.61),A)
    save()
    begin('upper')
    ball((0,0,-2),(7.5,8,8.8),D,14,6)
    skin([(-29,0,7.7,5.4,5.5),(-22,0,5.7,6.2,6.3),(-13,1.4,3.7,7.65,6.5),(-7,.45,1.75,7.6,7.2),(1,0,0,7.1,7.1)],L,14,.87)
    ball((0,2.3,-6.2),(8.5,8.4,9.4),A,14,6)
    block((1.1,10.5,-11),(9,2.3,9.8),M,1)
    for j in [-1,1]:trim((j*2.7+1.1,11.8,-11),'y',.8)
    for j in range(3):pipe((.65,6.2+j*.4,-22-j*1.6),6.63-.2*j,.9,D,14)
    save()
    begin('fore')
    ball((0,0,0),5.45,D,12,6)
    skin([(-25,7,5,4.8,4.4),(-19,5,4,5.1,4.55),(-10,2.8,2.6,6.8,5.9),(-5,.8,1.2,6.85,6.7),(0,0,0,4.8,5.)],L,14,.78)
    beam((-4,2,2),(-4,3,-8),3,M)
    # Shallow bearing at the elbow, clear of the bracer.
    coin((.15,4.91,-.79),3.91,1.71,M,12,'y')
    coin((.15,5.72,-.79),2.98,.47,D,10,'y')
    coin((.15,5.97,-.79),1.67,.49,A,8,'y')
    cube((.15,6.23,-.79),(2.21,.22,.63),D)
    for j in range(3):
        block((9.8,3.6,-10-3*j),(2,7,2.7),D,.32)
    block((4,8.66,-15),(8,1.5,12),A,.51)
    for j in range(2):
        cube((4,9.57,-16+2*j),(5,.52,.53),I)
    pipe((7,5,-23),5.38,2.1,D,14)
    save()
    begin('palm')
    ball((0,0,0),4.1,D,12,6)
    skin([(-10,1.76,1,5.94,2.4),(-7,1.8,.85,6.13,3),(-4,.8,.4,5.22,3.9),(0,0,0,4.55,3.57)],L,12,.77)
    # Cast knuckle frame, recessed enamel chevrons and four staggered
    # knuckles. A plain hand is a frequent close-up in the jewelry shop.
    shield((1.61,3.42,-5.64),10.8,6.08,1.45,D,4,0)
    shield((1.61,3.92,-5.52),10.31,5.61,.69,M,4,0)
    shield((1.61,4.25,-5.41),8.65,4.77,.34,L,7,0)
    for side in (-1,1):
        trim((1.61+side*3.79,4.42,-4.36),'y',.46)
        for j in (0,1):
            h=-4.29-1.17*j
            beam((1.61+side*(2.48-.32*j),4.54,h),(1.61,4.54,h-.91),.186,A if j==0 else M,6)
    for j in range(4):
        x=6.-j*2.87
        h=-8.26 if j==3 else -8.97
        ball((x,2.2,h),(1.35,1.52,1.43),D,8,4)
        block((x,3.61,h+.78),(2.05,.51,1.34),L,.2)
        cube((x,3.94,h+.81),(1.32,.17,.32),M)
    ball((5,-1.4,-4),(2.6,2.3,3.18),L,10,4)
    save()
    begin('digit')
    pipe((0,0,-1.7),1.14,4.12,D,10,1.24)
    ball((0,0,-3.64),(1.13,1.12,1.2),L,9,4)
    block((0,.98,-1.85),(1.67,.56,2.5),M,.16)
    save()
    begin('tip')
    skin([(-4.51,0,-.4,.67,.7),(-3.78,0,-.17,1.,1.03),(-1.61,0,0,1.07,1.12),(.56,0,0,1.1,1.)],D,10,.92)
    block((0,1,-2.07),(1.55,.73,2.6),L,.2)
    pipe((0,0,-1),1.2,.6,M,9)
    save()
    begin('thigh')
    ball((0,0,0),8.53,L,13,5)
    skin([(-42,4,2,6.6,6.75),(-34,3.7,1.8,7.1,7.1),(-23,2.2,.82,9.2,8.56),(-12,.9,.68,9.8,9.01),(-5,0,0,9.95,9.04),(1,0,0,8.5,8.5)],D,16,.89)
    for h in (-12,-26):
        pipe((2,1,h),9.6 if h>-20 else 8.65,3.45,L,15)
        block((8,7,h),(5.5,5,4),M,.75)
    shield((11.7,.9,-20),12,19,3,L,5)
    for j in range(3):beam((13,-3,-16-3*j),(13,5,-18-3*j),.6,M,7)
    save()
    begin('calf')
    ball((0,0,0),6.7,L,14,6)
    shield((5.7,0,0),13.5,12.5,4.3,M,2)
    shield((7.61,0,.29),10.9,9.88,1.24,D,2)
    shield((8.21,0,.39),9.4,8.04,.7,L,2)
    for side in (-1,1):
        trim((8.54,3.83*side,.88),'x',.65)
        beam((8.66,2.83*side,1.06),(8.66,0,-.34),.41,A,6)
    skin([(-42,-5,2,5.1,4.7),(-34,-4.6,1.75,5.5,5.1),(-23,-3.45,.9,6.57,6.7),(-13,-2.4,.7,7.5,7.1),(-6,-.5,0,6.2,6.3),(0,0,0,5,5)],L,14,.86)
    for j in range(5):pipe((-3.43-.42*j,1,-22-2.72*j),6.9-.23*j,1.3,D,14)
    shield((4,0,-17),8.45,21,3.35,A,4)
    beam((5.6,0,-9),(4,1,-25),1.04,M)
    for side in (-1,1):
        beam((5.28,3.84*side,-10.7),(4.74,3.19*side,-24.83),.51,D,6)
        trim((5.59,3.34*side,-14.47),'x',.57)
    save()
    begin('foot')
    ball((0,0,0),5.2,D,12,5)
    block((5.4,0,-4.87),(23.3,12.04,6.4),L,1.4)
    block((5.6,0,-7.77),(24.5,12.8,2.4),D,.55)
    block((.5,0,-.96),(13.48,11.6,8.9),D,1.44)
    block((13,0,-3.2),(9.3,12,4.2),M,.75)
    for j in range(3):block((7.+2*j,0,-.05-j*.56),(1.33,10.3,2.1),C,.36)
    save()
    begin('stage')
    pipe((0,0,-2.8),41,4.8,D,44,38)
    pipe((0,0,-.55),37.7,1,L,48)
    for turn in spokes(4):
        arc((0,0,.04),34.5,turn+.04,turn+1.51,.52,.19,M,20)
        arc((0,0,.05),36.5,turn+.04,turn+.66,.82,.2,Q,11)
    for turn in spokes(48):
        beam(polar(31.8,turn,.11),polar(32.78,turn,.11),.12,G,6)
    save()
def trimmer(h,w,b,t,m):
    skin([(h-t*.5,0,0,w*.94,b*.94),(h-.35*t,0,0,w,b),(h+.35*t,0,0,w,b),(h+t*.5,0,0,w*.94,b*.94)],m,18,.82)
def insignia():
    for i in range(22):
        begin(f'pilot_{i:02d}')
        # Small aeronautical identification plaques, on the unarmored collar.
        shield((10.1,11.,14.6),5.8,6.9,1.8,D,i%8,tilt=19)
        crest((11.23,11.,15.5),i%8,1.61)
        for n in range(1+(i//8)):block((11.81,11.+(n-(i//8)*.5)*1.29,13.1),(.48,.77,1.15),Q,.09)
        # Case and cable loops routed over the rear shoulder blade.
        for n in range(1+i%3):
            beam((-10.5,10.-1.8*n,9),(-10.5,8.-1.8*n,24+i%7),.71,M,7)
            ball((-10.5,8.-1.8*n,24+i%7),.98,Q,8,4)
        save()

def palette_info(k):
    return (G if k in (1,4,5,7) else M,I if k in (0,1,2,6) else G)
def scallop(p,w,h,k):
    # Shared motifs are deliberately geometry, even if all dyes match.
    edge,line=palette_info(k)
    x,y,t=p
    if k==0:
        for j in range(3):
            for s in (-1,1):
                beam((x,y+.36*w*s,t+(.32-j*.22)*h),(x+.17,y,t+(.16-j*.22)*h),max(.12,.023*h),edge,6)
    elif k==1:
        for s in (-1,1):
            for j in range(3):
                leaf((x,y,t+(-.36+j*.21)*h),s*pi*.5,.37*w,.089*w,.31*h,.07*h,line,False)
        beam((x,y,t-.28*h),(x,y,t+.29*h),.03*w,G,6)
    elif k==2:
        for t0 in spokes(8,pi/8):
            t1=1 if sin(t0)>.3 else .6
            beam((x,y+cos(t0)*.11*w,t+sin(t0)*.15*h),
                 (x+.17,y+cos(t0)*.42*w,t+sin(t0)*.39*h*t1),.031*w,line,6,.011*w)
    elif k==3:
        for j in range(4):
            block((x,y,t+(.3-j*.2)*h),(.66,.72*w,.14*h),D,.2)
            cube((x+.4,y,t+(.3-j*.2)*h),(.17,.52*w,.045*h),Q if j%2 else G)
    elif k==4:
        for j in (-1,0,1):
            block((x,y+j*.22*w,t),(.96,.165*w,.65*h),C,.33)
            block((x+.28,y+j*.22*w,t+.26*h),(.73,.12*w,.11*h),G,.24)
    elif k==5:
        for s in (-1,1):
            beam((x,y-s*.28*w,t+.35*h),(x,y+s*.28*w,t-.35*h),.031*w,G,6)
            beam((x,y-.33*w,t+.35*h*s),(x,y+.33*w,t+.35*h*s),.032*w,G,6)
    elif k==6:
        r=min(w,h)
        coin(p,r*.33,.9,D,14)
        coin((x+.55,y,t),r*.26,.38,M)
        coin((x+.8,y,t),r*.218,.25,A)
        for a in spokes(6):coin((x+.7,y+r*.31*cos(a),t+r*.31*sin(a)),.045*r,.33,I,6)
    else:
        for s in (-1,1):
            for j in range(3):
                beam((x,y+s*.04*w,t-(.1+.12*j)*h),(x+.1,y+s*(.45-.055*j)*w,t+(.37-.13*j)*h),.026*w,line,5)
def roof(k):
    edge,line=palette_info(k)
    # Pilot's original face remains visible below this removable crown.
    skin([(19.4,-1.2,0,11.5,11.4),(20.8,-.9,0,13.3,12.8),(23.1,-1.1,0,13,11.9),
          (24.8,-1.75,0,10.1,9),(25.8,-1.8,0,5,4.95)],A,14+k,.82)
    block((8.5,0,21.5),(10,15,2.8),D,.7)
    block((12.55,0,21.79),(2,14.8,2),edge,.52)
    if k==4:
        skin([(19.6,.2,0,18.,16.5),(20.32,.1,0,17.,15.6),(20.74,.1,0,14.7,14.4)],C,20,.94)
        trimmer(19.57,18.2,16.65,.49,G)
    if k==5:
        for n in range(4):arc((-1.7,0,27.4),10.4,n*pi/2+.12,(n+1)*pi/2-.12,.57,.77,G,10)
    for s in [-1,1]:
        r=13.26*s
        beam((-8,9*s,19.76),(-13,7*s,14),1.94,D,8)
        block((-3,12.4*s,17.6),(11.7,3.7,8.3),edge,1.12)
        block((-2.5,14.1*s,17.6),(9.5,1.38,7.26),A,.58)
        if k==0:
            for j in range(3):block((-5+j*3,13.8*s,20),(2,3.5,8.35-j*.95),M,.5)
        elif k==1:
            for j in range(3):leaf((-.75,r,19+j*1.6),pi+s*.23,13-j*1.3,1.82,6+j*1.47,1.7,A)
        elif k==2:
            beam((-6,r,16),(-8,18*s,27),.77,I)
            ball((-8,18*s,27),1.8,Q,9,5)
            beam((-5,r,20),(-15,15*s,24),.64,M)
        elif k==3:
            for j in range(4):block((-7+j*3,13*s,21.3),(2.1,4.6,3.2),D,.6)
            block((-3.1,15.56*s,21.5),(9.25,.38,.61),Q,.17)
        elif k==4:
            coin((-4.61,14.5*s,16.2),4.3,1.8,C,12,'y')
        elif k==5:
            coin((-4.2,14.8*s,17.7),3.44,1.45,G,16,'y')
            coin((-4.2,15.8*s,17.7),2.42,.55,D,10,'y')
        elif k==6:
            for j in range(2):pipe((-8.8-3.85*j,10.2*s,15.44),2.35,11,M,11)
            beam((-4,r,14),(2,r,6),1.14,D,7)
        else:
            for j in range(3):leaf((-2.5,r,15.8+j*2.4),pi+s*.12,10.2,1.75,10+j*1.25,1.3,I if j==2 else A)
        trim((1.35,14.9*s,17.48),'y',.92)
        beam((-7,7.7*s,23.6),(9,4.8*s,23.5),.57,line)
    crest((12.27,0,22.9),k,1.85)
    tracks((13.86,0,20.69),1.02)
def shieldglass(k):
    edge,line=palette_info(k)
    h=12.75+(k%3)*.54
    for s in [-1,1]:
        beam((-1,s*14,h),(7,s*13.3,h+1.1),1.29,D,7)
        beam((7,s*13.3,h+1.1),(14.6,s*8.4,h+.23),.99,A,7)
        beam((7,s*13.3,h+2.),(14.3,s*8.35,h+1.1),.33,line)
        coin((.05,14*s,h),2.3,1.28,edge,11,'y')
        coin((.05,14.81*s,h),1.4,.62,Q,9,'y')
        if k in [0,3,6] or s==1:
            p=(15.4,5.8*s,h)
            if k in [0,2,4,5,7]:
                coin(p,4.27,1.4,D,6+k%4)
                coin(add(p,(.88,0,0)),3.77,1.,edge,6+k%4)
                coin(add(p,(1.55,0,0)),3.24,.5,A,6+k%4)
                coin(add(p,(1.95,0,0)),2.44,.44,D,9)
                if k==4:
                    block(add(p,(2.26,0,0)),(.45,3.63,.87),Q,.13)
                else:coin(add(p,(2.25,0,0)),.81,.41,Q,7)
            else:
                shield(p,11,5.1,2.47,D,k)
                shield(add(p,(1.29,0,0)),10.77,4.16,1.42,A,k)
                for j in range(3):
                    block(add(p,(2.04,0,.91*(j-1))),(.51,7.8-j*.96,.37),Q if j==1 else line,.17)
        else:
            beam((14.4,s*8.3,h+.44),(15.44,0,h+.57),1.12,A,7)
            if k==7:
                block((15.77,5.6*s,h+.67),(.53,5.71,.48),Q,.15)
    block((14.64,0,h+.21),(2.7,6.08,2.8),A,.5)
    tracks((16.21,0,h+.35),.87)
def gorget(k):
    edge,line=palette_info(k)
    trimmer(.2,10.9,12.2,5.7,D)
    trimmer(-1.6,11.6,13.37,2.,edge)
    for s in [-1,1]:
        block((-.15,11.6*s,.24),(11,4.7,8.2+k%3),A,.98,-s*16)
        trim((4.,13.5*s,.52),'y',1.05)
        block((-6.02,9.8*s,1.27),(6.6,4.2,10.7+k%3),edge,.92,s*23)
        for j in range(2+k%3):
            t=.36+j*.18
            beam((11.13*cos(t),s*12.86*sin(t),1.8),(11.94*cos(t),s*13.76*sin(t),-2.2),.52,line)
    shield((10.4,0,0),10.6,8.07,3.52,A,k)
    crest((12.14,0,.48),k,2.21)
    tracks((12.55,0,-2.42),.87)
def pauldron(k):
    edge,line=palette_info(k)
    high=11.32+(k%3)*1.43
    skin([(-10,0,5.8,8.6,8.88),(-7,0,5.,10.15,10.47),(1,0,4.1,11.34,11.42),
         (6,0,2,10.53,10.08),(high*.88,-1,0,7.91,8.46),(high,-1,-1,4.61,5.1)],A,12+k,.74)
    for j in range(2):
        block((0,12.94+j*.8,-7.33-j*3.7),(17.24-j*2.94,5.18,5.24),edge if j==0 else D,1.09)
    if k in [0,3,4]:
        for j in range(3):
            block((-5.14+5.41*j,5,high-3),(3.88,15.71,4.56),edge if k!=3 else D,.84)
            cube((-5.14+5.41*j,5,high-.61),(1.84,11.2,.5),G if k==4 else A)
    if k in [1,2,7]:
        for j in range(4):
            leaf((.37,7,5.-j*2.26),pi*.82-.13*j,11.52+j,2.15,8.3-j,2.5,line if j==0 else A)
    if k==5:
        coin((-.9,5.,10.),7.26,1.64,G,20,'z')
        coin((-.9,5.,11.1),6.2,1.12,A,20,'z')
        crest((-.9,5.,12.1),k,4.11,'z')
    if k==6:
        beam((-11,7.8,5),(10,7.8,5),5.13,M,12)
        for j in [-1,0,1]:coin((j*7,7.8,5),5.61,1.44,D)
    shield((10.83,4.26,-.36),13.2,12.3,2.14,D,k)
    crest((12.12,4.26,.3),k,3.87)
    tracks((12.26,4.26,-4.34),1.2)
    shield((0,15.41,-.56),15.1,12.65,2.4,D,k,0)
    crest((0,16.87,-.31),k,4.55,'y')
def mail(k):
    edge,line=palette_info(k)
    skin([(-10,0,0,11.8,15.7),(0,0,0,12,16.23),(9,0,0,14.47,18.95),(13,0,0,14.7,18.75)],D,18,.82)
    for j in range(4):
        height=-6+j*4.72
        for n in range(11):
            a=(n-5)*.267+(j%2)*.083
            p=((13.57+j*.42)*cos(a),(16.85+j*.7)*sin(a),height)
            blade=math_angle(a)
            shield(p,5.22,6.56,1.68,edge if (n+j+k)%4==0 else A,k,tilt=blade)
            if (n+j+k)%3!=2:beam(add(p,tr((.9,-1.5,-.9),a)),add(p,tr((.9,1.5,-.9),a)),.17,line,5)
    for s in [-1,1]:beam((-3,s*16.1,-8),(-2,s*18.33,12),1.12,edge)
    tracks((15.51,0,-.91),1.)
    cube((14.95,0,3.3),(.68,2.86,.82),Q)
def math_angle(a):return a*180/pi
def cuirass(k):
    edge,line=palette_info(k)
    skin([(-8.6,0,0,12,15.34),(-3.4,0,0,15.6,18.4),(10,0,0,16.17,20.09),(18,0,0,14.5,20.1),(21,0,0,12,16.4)],D,18,.77)
    for s in (-1,1):
        shield((14.26,s*9.85,8.1),19.17,24.5,5.85,A,k,tilt=s*17.)
        shield((15.98,s*9.46,9.02),16.7,20.04,3.32,edge,k,tilt=s*17.)
        shield((17.21,s*9.2,9.14),14.24,17.3,2.53,A,k,tilt=s*17.)
        beam((17,4*s,16.3),(14.62,16*s,18),.91,line)
        beam((13,14*s,17.53),(4.89,16*s,23.6),1.58,A)
        beam((4.89,16*s,23.6),(-9.12,12*s,21.9),1.69,edge)
        for j in range(3):trim((19.63-j*.81,s*(8.6+j*2.5),2.36+.77*j),'x',.86)
        block((-12,9*s,8),(6.43,5.32,17.5),edge,1.14)
    shield((18.27,0,6.1),14.6,23.7,4.2,D,k)
    shield((20.12,0,6.7),12.35,20.36,2.3,A,k)
    scallop((21.36,0,6.33),11.56,18.14,k)
    crest((22.33,0,9.94),k,3.11)
    tracks((21.67,0,-.43),1.57)
    block((-16.4,0,9),(4.44,13.88,23.44),M,1.46)
    for j in range(4):block((-18.66,0,2+j*4.6),(2.02,10.6,3.5),D,.72)

def bracers(k):
    edge,line=palette_info(k)
    skin([(-23.7,6.5,5,5.6,5.03),(-20,5.6,4.4,6.56,5.93),(-8,2,2,8,7.71),(-4,.92,1.18,7.92,8.08)],A,14+k,.77)
    for j in range(2+k%3):
        h=-6-14*j/(1+k%3)
        pipe((-h*.27,-h*.21,h),8.4+(h+6)*.119,1.29,edge,16)
    pos=(3.84,10.91,-13.3)
    shield(pos,13.4,18.7,3.4,D,k,0)
    shield(add(pos,(0,1.51,0)),11.36,17.19,2.03,A,k,0)
    crest((3.74,13.6,-11.1),k,3.31,'y')
    tracks((3.74,13.97,-17.03),1.18,'y')
    for j in range(2):
        beam((9.1,1.2+3.9*j,-5.2),(11.9,2.8+j*3.27,-21.2),1.03,edge,8)
    if k in (1,7):
        for i in range(2):leaf((1,8.7,-19.),2.35+.4*i,9.41,1.21,12.97+i*2.,1.46,line)
    elif k in (3,6):
        for j in [-1,1]:beam((-5.2,3.*j,-4.),(-2.7,3.6+1.9*j,-19.),1.14,edge,10)
    elif k==2:
        ball((1,12.8,-4),1.74,Q,8,5)
def glove(k):
    edge,line=palette_info(k)
    pipe((.1,.4,-.8),5.35,2.7,D,15)
    pipe((.1,.4,-.16),5.5,.75,edge,15)
    shield((1.5,4.02,-4.97),10.96,7.83,2.7,edge,k,0)
    shield((1.45,5.09,-4.87),10.06,7.45,1.45,A,k,0)
    for j in range(4):
        x=6.-2.87*j
        h=-7.34 if j==3 else -7.88
        block((x,3.72,h),(2.57,1.79,1.89),line if j==k%4 else edge,.45)
        cube((x,4.71,h+.06),(1.21,.28,.65),D)
    if k in (2,3,7):
        for j in range(3):
            beam((-3.+j*3.68,5.29,-6.43),(-2.+3*j,5.35,-1.46),.43,line,6)
    if k in (4,5):
        block((-2.21,4.3,-2.26),(3.77,2.1,4.45),C,.35)
    crest((1.65,5.86,-4.1),k,1.77,'y')
    tracks((1.74,6.04,-6.79),.9,'y')
def belt(k):
    edge,line=palette_info(k)
    trimmer(.4,14.3,18.63,9.37,D)
    for h in [-3.52,4.38]:trimmer(h,14.78,19.1,1.01,C if k in [1,4] else edge)
    for j,a in enumerate(spokes(14,pi/14)):
        c=(14.54*cos(a),18.97*sin(a),.57)
        block(c,(2.65,5.12,7.95),M if j%3 else A,.58,math_angle(a))
        block(add(c,tr((1.6,0,-.33),a)),(.6,2.69,4.14),D,.16,math_angle(a))
    for s in (-1,1):
        block((8.2,s*17.6,-3.39),(9.17,5.09,13.74),C if k in (1,4,5) else L,1.13,s*26)
        block((9.17,s*19.6,-1.75),(7.6,3.51,6.88),A,.84,s*26)
        coin((7.9,s*21.3,-1.9),1.37,.77,edge,8,'y')
        if k in [2,6,7]:
            for j in (0,1):pipe((-4.-j*5.74,s*18.7,-2.4),2.63,11.4,edge,10)
        if k==3:
            for j in range(3):pipe((-2.-j*4.1,s*19,-2.26),1.82,10.3,G,10)
    shield((15.27,0,.83),14.8,10.82,4.72,edge,k)
    shield((17.1,0,.83),13.2,9.12,2.34,A,k)
    crest((18.41,0,1.52),k,2.66)
    tracks((18.57,0,-2.13),1.15)
def legs(k):
    edge,line=palette_info(k)
    for j in range(2):
        h=-12-j*16.
        pipe((1.21+1.8*j,1,h),10.61-1.44*j,3.77,D,16)
        pipe((1.21+1.8*j,1,h+.34),10.83-1.44*j,1.77,edge,16)
    block((3.5,9.34,-20.14),(12.93,4.55,21.2),L,1.48)
    shield((4,11.53,-18.8),14.22,24,4.73,A,k,0)
    n=len(z.pts)
    shield((13.22,1.34,-19.18),16.39,30.12,5.14,D,k)
    shield((15.13,1.37,-18.58),15.47,28.92,3.62,A,k)
    scallop((17.16,1.16,-18.2),13.67,23.13,k)
    crest((17.56,1.27,-15.94),k,3.5)
    tracks((17.29,1.21,-27.78),1.31)
    spin(n,-3.8,(13.22,1.34,-19.18),'y')
    for j in range(2+k%3):
        block((4.27,14.02,-11.6-4.23*j),(9.65,1.09,1.93),edge,.48)
    if k in [1,4,6]:
        block((-3.87,10.61,-18.4),(5.4,6.71,14.2),C,.84)
        trim((-1.51,14.87,-14.5),'y',1.01)
def greaves(k):
    edge,line=palette_info(k)
    skin([(-35.1,-4.6,1.8,6.1,6.1),(-33.1,-4.6,1.74,6.81,6.61),(-13,-2.5,.7,8.31,7.77),(-7,-1.1,.2,7.71,7.6)],D,15,.77)
    for j in range(3):
        h=-14-j*9.41
        pipe((h*.155,1.4,h),8.41-j*.56,2.14,edge,16)
    shield((6.4,.5,-19.9),12.37,26.11,4.26,A,k)
    shield((8.21,.5,-19.6),8.86,23.25,2.02,edge,k)
    for d in (-1,1):beam((8.01,5.13*d+.7,-13.8),(6.6,4.2*d+1.41,-30.82),.65,line,7)
    shield((7.7,0,.2),19.12,16.17,5.21,D,k)
    shield((9.5,0,.3),17.19,15.33,4.23,A,k)
    crest((12.06,0,.13),k,4.11)
    tracks((9.44,.66,-19.91),1.33)
    for d in (-1,1):trim((0,6.83*d,0),'y',1.88)
    if k in (0,4,6):beam((-10.25,3.5,-10),(-10.25,4.33,-31.7),1.87,edge,9)
    if k in (1,3,7):leaf((0,6.13,-12),2.12,8.5,1.68,14.67,2.52,line)
def boots(k):
    edge,line=palette_info(k)
    block((5.2,0,-7.3),(26.32,14.31,2.84),D,.93)
    for j in range(5):block((-5.1+j*5.15,0,-8.3),(3.26,14.95,1.29),M,.28)
    block((13.82,0,-2.7),(10.24,14.4,7.06),edge,1.14)
    block((14.47,0,-1.83),(9.59,13.4,6.76),A,1.)
    for j in (-1,1):block((8.92,6.35*j,-2.76),(13.32,2.38,6.28),A,1.06)
    shield((6.7,0,2.03),11.36,9.9,3.56,A,k)
    crest((9.12,0,2.13),k,2.34)
    tracks((19.36,0,-1.86),1.5)
    block((-5.3,0,-1),(5.7,13.8,11.39),D,.98)
    pipe((-1.6,1.,5.88),7.26,6.16,A,13+k)
    pipe((-1.6,1.,8.21),7.61,1.,edge,13+k)
    for j in range(2+k%3):
        block((1.7+j*2.4,7.3,-1.6),(1.39,.76,4.1),line,.19)
    for j in (-1,1):coin((-3.44,7.17*j,1.76),2.4,1.6,edge,8,'y')
def cape(k):
    edge,line=palette_info(k)
    long=(104,88,85,74,62,94,93,116)[k]
    rows=9;cols=18
    def at(u,v):
        # Curved folds travel away from the rear of the wearer's legs.
        notch=(.01,.16,.07,.01,.1,.02,.02,.11)[k]
        profile=1.-notch*abs(u)+(.047 if k%2 else .014)*sin(u*pi*2.4+k)
        x=-7.2-8.8*v+5.8*u*u*(1.-v)+(.65+v*1.35)*cos(u*pi*(3+k%4)+.4*v)
        y=u*(17.4+v*(6.8+k*.67))
        return x,y,-v*long*profile
    for j in range(cols):
        # Fully closed silk pleats with raised metallic hems.
        a,b=-1.+j*2./cols,-1.+(j+1)*2./cols
        points=[]
        for n in range(rows+1):
            v=1.-n/rows
            A0,A1=at(a,v),at(b,v)
            points.extend([A0,add(A0,(.64,0,0)),add(A1,(.64,0,0)),A1])
        z.extrusion(points,rows+1,4,A if j%4 else D)
        beam(at(a,1.),at(b,1.),.65,edge,6)
        if j in (0,2,cols-3,cols-1):
            for n in range(rows):
                c=lambda t:add(at(a if j<cols/2 else b,t),(-.48,0,0))
                beam(c(n/rows),c((n+1)/rows),.56,line,6)
    for s in (-1,1):
        beam((-6,s*15,-7),(-1.32,s*12.4,1),2.3,edge)
        trim((-4,s*15,-5),'y',1.31)
    shield((-9.1,0,-14.),19.1,23.6,2.12,D,k,-1)
    crest((-10.5,0,-12.6),k,5.33,'back')
    tracks((-10.64,0,-21.),1.68)
def pendant(k):
    edge,line=palette_info(k)
    for s in (-1,1):
        old=(-11.,s*9.2,7.36)
        for j in range(1,19):
            t=j/18.
            p=(-11.+19.28*(1.-(1.-t)**2.7),s*(9.2*(1.-t)+1.08*sin(t*pi)),7.36-16.45*t*t)
            beam(old,p,.36,edge,6)
            ball(p,.55 if j%3 else .7,line if j%3 else edge,7,4)
            old=p
    size=(3.15,2.96,3.49,3.88,3.53,3.22,3.06,3.39)[k]
    shield((8.74,0,-12.21),8.4,10.16,2.78,edge,k)
    crest((10.44,0,-12.41),k,size)
    tracks((10.61,0,-16.26),.87)
def ring(k):
    family=k%8
    edge,line=palette_info(family)
    high=1.93 if k<8 else 2.45
    phase=(k%4)*pi/12.
    for n in range(6):
        r=1.365+(0.071 if k>=8 and n%2==0 else 0.)
        arc((0,0,-high),r,phase+pi/3*n,phase+pi/3*(n+1),.284,1.35,edge if n%3==0 else A,6)
    for s in (-1,1):
        arc((0,0,-high+s*.63),1.39,0,2*pi,.253,.24,line,32)
    coin((0,1.41,-high),1.395,.71,edge,6+k%5,'y')
    crest((0,1.79,-high),family,.963,'y')
    if k>=8:
        for s in (-1,1):
            coin((s*.72,1.79,-high+.94),.326,.45,line,7,'y')
            coin((s*.72,2.08,-high+.94),.158,.18,Q,7,'y')
    tracks((0,2.28,-high-.98),.37,'y')
def build():
    body();insignia()
    pieces=[roof,shieldglass,gorget,pauldron,mail,cuirass,bracers,glove,belt,legs,greaves,boots,cape,pendant,ring]
    for i,make in enumerate(pieces):
        for k in range(8 if i<14 else 16):
            begin(f'gear_{i*8+k:03d}')
            make(k)
            save()
    print('FieldSuit geometry',len(counts),'parts',sum(counts.values()),'triangles',max(counts.items(),key=lambda q:q[1]))
if __name__=='__main__':
    build()
    import RegaliaForge
    RegaliaForge.build()
