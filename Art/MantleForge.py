"""Victory Mantles. Fitted shells and articulated trophies in socket centimetres.

Run python -B Art/MantleForge.py [--check]. MantleStudio.py consumes the exact
published triangles, so a render never needs to bake or modify the old rack.
"""
from pathlib import Path
from math import cos, sin, pi, radians, hypot
import sys
import tempfile

HERE=Path(__file__).resolve().parent
ROOT=HERE.parent
sys.path.insert(0,str(HERE))
import FieldSuitGeometry as f
import Zephyr as z
from Zephyr import D,M,A,I,C,G,L,F,B,S,Q,beam,pipe,ball,arc,add,mul,sub,spokes
from FieldSuitGeometry import shield,spin,block,coin

NAMES=['Ember Crown','Hartguard','Tideclaw','Rainkite','Starwarden']
TINT=['af4231','167865','c84937','554db1','193850']
# Galleria uses the blue enamel, three rank tracks and lamp as reserved swatches.
# Two independently plated metals, cloth, leather, ceramic and shadow remain
# visible even with full-custom dyes on all worn pieces.
SURFACE=[
 '241f27 77453a 1655dd feebbc 5b2a29 efa75a 372735',
 '102f35 77afa6 1655dd ecf3d4 614839 d0c585 1f4441',
 '291a2e 815376 1655dd fef1dc 743b2f f9bb7c 45243b',
 '141a40 6d78bb 1655dd b9f1ff 684576 90ced9 302d63',
 '101629 56668c 1655dd f1f8fa 58416d f1c780 262f4a']
STONES=['ffaf5a','5fffda','ff7057','7ecffa','ffe987']
WORN=[f.roof,f.shieldglass,f.gorget,f.pauldron,f.mail,f.cuirass,f.bracers,
      f.glove,f.belt,f.legs,f.greaves,f.boots,f.cape,f.pendant]
# Mechanical foundations inherited from the 8 ordinary armor cuts. Geometry
# above the mating surfaces is authored in this file. Rings retain their art.
BASE=[
 (3,3,3,0,3,3,3,3,0,3,3,3,3,3),
 (1,1,1,1,1,1,1,1,1,1,1,1,1,1),
 (0,0,4,3,4,4,0,0,4,4,4,4,0,4),
 (7,7,7,7,7,7,7,7,7,7,7,7,7,7),
 (5,5,5,5,5,5,5,5,5,5,5,5,5,5)]

def radial(x,r,a):
    return (x,r*cos(a),r*sin(a))

def curve(points,r,col,n=6):
    for a,b in zip(points,points[1:]): beam(a,b,r,col,n)

def hoop(c,r,tint,depth=.28,width=.28,count=32,start=0.,end=2*pi):
    # Seamless planar escutcheon ring and true hollow center.
    pts=[]
    if end-start>=2*pi-.00001:end-=.019
    for n in range(count+1):
        a=start+(end-start)*n/count
        for x,dr in ((-depth,-width),(depth,-width),(depth,width),(-depth,width)):
            pts.append(add(c,radial(x,r+dr,a)))
    z.extrusion(pts,count+1,4,tint)

def wedge(c,y,h,width,thickness,color,bend=0.,rise=0.,line=-1):
    # Forged acute spear, radial flare or feather. A central ridge and
    # swept barbs cast different reflections on the four facets.
    length=hypot(y,h)
    assert length>.01
    pts=[]
    rails=[]
    for t,w in [(0,.29),(.24,.96),(.54,1.),(.77,.6),(1,.046)]:
        offset=4*bend*t*(1-t)
        a,b=y*t-h*offset/length,h*t+y*offset/length
        spread=max(.06,w*width)
        d=max(.052,w*thickness)
        x=rise*t
        for u,v in ((spread,0),(0,-d*.63),(-spread,0),(0,d)):
            pts.append(add(c,(v+x,a-h*u/length,b+y*u/length)))
        rails.append(add(c,(x+d,a,b)))
    z.extrusion(pts,5,4,color,flip=True)
    if line>=0:curve(rails,max(.072,min(.23,width*.115)),line,5)

def rosette(c,k,r=1.,axis='x'):
    """Repeated heraldic punches on every fitted shell. Raised shoulders
    use a side-facing version of the same stamp as the knee guards."""
    t=style
    first=len(z.pts)
    coin(c,1.19*r,.29*r,D,12)
    coin(add(c,(.17*r,0,0)),1.06*r,.21*r,G,5+t)
    coin(add(c,(.29*r,0,0)),.9*r,.15*r,A,8+t)
    front=add(c,(r*.43,0,0))
    if t==1:
        for i in [-1,0,1]:
            wedge(add(front,(0,.39*i*r,-.55*r)),.14*i*r,(1.21-.36*abs(i))*r,
                  .235*r,.106*r,I if not i else G,-i*.14*r)
    elif t==2:
        for s in (-1,1):
            curve([add(front,(0,r*y*s,r*h)) for y,h in [(0,-.51),(.47,-.11),(.59,.4)]],r*.106,I)
            wedge(add(front,(0,.45*s*r,-.1*r)),-.24*s*r,.73*r,.144*r,.11*r,G)
    elif t==3:
        for s in (-1,1):
            wedge(add(front,(0,.22*r*s,-.6*r)),.2*s*r,1.18*r,.25*r,.21*r,I,-s*.26*r)
            wedge(add(front,(0,.55*r*s,-.14*r)),-.33*s*r,.4*r,.11*r,.067*r,G)
    elif t==4:
        for s in (-1,1):
            for i in (0,1):
                wedge(add(front,(0,.04*s*r,(-.34*i-.05)*r)),(.55+.18*(1-i))*r*s,
                      (.63-.1*i)*r,.15*r,.1*r,I if not i else M)
    else:
        hoop(front,.67*r,I,.093*r,.068*r,18)
        for a in spokes(4,pi*.125):coin(add(front,radial(.07*r,.81*r,a)),.15*r,.18*r,G,6)
    coin(add(c,(.65*r,0,-.08*r)),.236*r,.2*r,Q,5+t)
    if axis=='y': spin(first,90,c,'z')
    if axis=='z': spin(first,-90,c,'y')
    if axis=='back': spin(first,180,c,'z')

def flutes(c,w,h,k):
    # Each pair forms a raised chevron on a curved plate. Keep the center
    # clear for the articulated gem and avoid covering advancement strips.
    x,y,height=c
    for j in range(3):
        for s in (-1,1):
            base=(x,y+.11*s*w,height+h*(.15-.24*j))
            wedge(base,s*.28*w,(.145 if style!=2 else .23)*h,
                  .049*h,.034*h,G if j==0 else M,s*.27*(style-3),.26,I if j==1 else -1)

def locket(k):
    # The chain halves meet in one shared clasp, each link is cast once.
    for side in (-1,1):
        prev=(-11.,side*9.2,7.36)
        for j in range(1,19):
            t=j/18.
            p=(-11.+19.28*(1.-(1.-t)**2.7),side*(9.2*(1.-t)+1.08*sin(t*pi)),7.36-16.45*t*t)
            beam(prev,p,.36,G,6)
            if j<18:ball(p,.49 if j%3 else .65,I if j%3 else M,7,4)
            prev=p
    coin((8.28,0,-9.09),1.35,1.62,G,9)
    shield((8.74,0,-12.21),8.4,10.16,2.78,M,k)
    rosette((10.44,0,-12.41),k,3.13)
    f.tracks((10.61,0,-16.26),.87)
WORN[-1]=locket

def detail(i,k):
    t=style
    if i==0:
        for side in (-1,1):
            # Riveted brow caps turn into ribbed cheek vent covers.
            wedge((12.9,side*2.,22.),side*7.7,2.+t*.3,1.57,.86,G,side*.54,-2.,I)
            for j in range(3):
                start=(-4.2+2.44*j,side*14.56,14.67)
                beam(start,add(start,(.7,0.,3.12+j*.44)),.51,G,6)
                ball(add(start,(.7,0.,3.12+j*.44)),.57,I,6,3)
            coin((6.64,side*12.,18.),1.97,2.53,M,9,'y')
            coin((6.64,side*13.46,18.),1.21,1.12,G,8,'y')
        pipe((-.7,0,25.7),4.57,1.62,M,16)
        pipe((-.7,0,26.64),3.8,.91,G,16)
    elif i==1:
        h=12.75+(k%3)*.54
        for s in (-1,1):
            # A slotted visor extension tapers below the temple hinge.
            wedge((15.3,8.66*s,h+.34),2.44*s,-3.71,.89,1.01,M,-s*.43,-1.62,G)
            for j in range(3):
                x,y=15.03-.38*j,(8.83+j*.96)*s
                beam((x,y,h-1.),(x,y+.41*s,h+1.16),.22,I if j==0 else G,5)
    elif i==2:
        for side in (-1,1):
            wedge((10.61,side*3.06,-.94),6.22*side,4.,1.6,.93,M,side*.4,-3.1,G)
    elif i==3:
        for j in (0,1,2):
            a=1.-abs(j-1)*.16
            start=(6.-6.*j,7.9,5.72)
            if t==1:
                block(add(start,(0,1.5,3.94)),(3.8,7.5,6.4*a),M,.57)
                for n in range(3):
                    beam(add(start,(1.98,n*1.72-.84,2.8)),add(start,(1.98,n*1.72+.1,5.96)),.21,G)
            elif t==2:
                wedge(start,7.*a,11.*a,2.69,1.7,I,-1.67,-2.3,G)
            elif t==3:
                wedge(start,10.9,9.3*a,3.15,2.75,A,-1.65,0.,G)
                ball(add(start,(0,4.1,4.43)),1.96,M,8,4)
            elif t==4:
                wedge(start,12.,7.5*a,2.27,1.7,A,1.05,-4.,I)
            else:
                wedge(start,6.13,6.8*a,2.8,1.91,I,.84,0.,G)
        for j in range(3):
            block((8.65,12.72+j*.42,-6.9-j*1.83),(1.91,5.24,.84),I if j==1 else G)
    elif i==4:
        rosette((15.68,0,5.73),k,2.64)
        for side in (-1,1):
            for j in range(3):
                y=1.9+3.15*j
                wedge((14.52-.3*j,side*y,-6.79),2.9*side,4.3,1.56,.81,M,.49*side,-2.1,G)
    elif i==5:
        # Broad winged breastplate. Leaves the pendant socket exposed.
        for side in (-1,1):
            for j in range(3):
                wedge((19.6,side*(3.7+j*.2),9.47-4.25*j),
                    side*(13.38-j*1.5),8.7,2.4,1.96,M if j==1 else A,
                    side*(1.11 if t in (2,4) else -.6),-3.11,G if j else I)
            for j in range(4):
                block((18.15-j*.48,(10.9+.85*j)*side,12.38-1.52*j),
                      (1.42,3.81,.88),I if j==0 else G,.22,side*23.)
            # Bearings for the two mobile fins.
            coin((-16.,side*14.,15.),4.5,6.2,M,12)
            coin((-18.67,side*14.,15.),3.7,1.9,G,12)
            coin((-19.9,side*14.,15.),2.5,1.1,D,8)
    elif i==6:
        for j in range(4):
            wedge((9.36,5.45,-6.-j*4.78),6.86,2.72,1.63,1.11,G if j==0 else M,.76,-3.,I)
    elif i==7:
        for j in range(4):
            coin((-2.37+j*2.6,5.04,-8.41),.75,.9,I if j in (0,3) else G,8,'y')
    elif i==8:
        for s in (-1,1):
            for j in range(3):
                wedge((14.47-j*.4,7.2*s,-3.4+j*2.1),6.11*s,1.62,.77,.77,M,.21,-3.33,G)
        hoop((19.,0,1.69),4.99,M,.38,.48,24)
        hoop((19.3,0,1.69),5.28,G,.22,.172,24)
    elif i==9:
        for j in range(4):
            k0=(17.14,5.73,-11.31-4.85*j)
            wedge(k0,2.78,3.44,1.68,1.,M,-.31,-1.06,I if j==0 else G)
            coin((17.32,-4.2,-9.12-5.34*j),.66,1.08,G,8)
    elif i==10:
        for s in (-1,1):
            wedge((9.44,2.86*s,-25.64),1.61*s,15.,1.,.96,M,-.7*s,.3,I)
            for j in range(3):
                wedge((10.61,4.41*s,-4.62+2.21*j),4.8*s,3.36,1.02,.98,M,.55*s,-1.66,G)
    elif i==11:
        for j in range(3):
            block((11.2+2.31*j,0,1.3),(1.65,11.81-j*1.06,.9),M if j else G,.32)
        for s in (-1,1):
            beam((11.,s*6.4,-5.61),(18.81,s*6.4,-5.61),.49,I)
    elif i==12:
        # Embroidered back panel. Narrow ribs form two mirrored tails.
        length=(104,88,85,74,62,94,93,116)[k]
        def seam(u,v):
            notch=(.01,.16,.07,.01,.1,.02,.02,.11)[k]
            z0=1.-notch*abs(u)+(.047 if k%2 else .014)*sin(u*pi*2.4+k)
            x=-7.2-8.8*v+5.8*u*u*(1.-v)+(.65+v*1.35)*cos(u*pi*(3+k%4)+.4*v)
            return (x-.34,u*(17.4+v*(6.8+k*.67)),-v*length*z0)
        for s in (-1,1):
            path=[seam(s*(4./9.),.23+.073*j) for j in range(10)]
            curve(path,.46,G)
            for j,point in enumerate(path):
                if j%2:
                    wedge(point,-s*4.,-7.,1.53,1.21,M,-s*1.13,-.48,I)
        for j in range(4):
            coin(seam(0,.34+j*.14),1.88-j*.3,1.32,G,5+t)
    elif i==13:
        for s in (-1,1):
            wedge((9.17,s*2.69,-11.41),1.6*s,4.31,1.,.79,I,-s*.61,-1.12,G)

def crown(t):
    # Crown socket centered at the cap bearing (-.7,0,26.7).
    pipe((0,0,0),3.41,1.78,D,16)
    pipe((0,0,.9),2.81,1.23,G,16)
    if t==1:
        for j in range(-3,4):
            h=12.1-abs(j)*2.26
            a=abs(j)/3.
            base=(3.72-a*4.2,j*3.17,-.94-a*2.)
            block(base,(5.85,3.4,3.6),D,.41)
            wedge(base,j*1.65,h,2.74,1.92,M if j%2 else A,-j*.19,-4.2,G)
            wedge(add(base,(1.84,0,1.)),j*1.07,h*.52,.79,.63,I if j%2 else Q,0.,-1.7)
            coin(add(base,(3.,0,0)),.62,.71,G,6)
    elif t==2:
        for side in (-1,1):
            path=[(2.2,side*3.,0.),(3.8,side*9.,-1.),(.8,side*14.,3.13),
                  (-1.5,side*18.,9.87),(-5.8,side*17.,15.2),(-9.8,side*14.3,18.1)]
            for j,(a,b) in enumerate(zip(path,path[1:])):
                beam(a,b,2.12-.32*j,I,9,1.85-.35*j)
                ball(a,2.08-.33*j,G if j==1 else I,8,4)
                if j in (2,3):
                    c=add(a,(4.,-side*3.17,4.32))
                    beam(a,c,1.25,I,8,.9)
                    beam(c,add(c,(-1.,-1.22*side,4.2)),.95,I,8,.181)
            for j in range(3):
                wedge((1.4,side*(.18+j*2.2),.07),side*(3.8+1.81*j),8.3-1.25*j,
                      1.87,.94,A if j!=1 else M,-1.4*side,-3.8,G)
        ball((1.8,0,3.4),2.37,Q,10,6)
    elif t==3:
        for s in (-1,1):
            wedge((1.,s*5.,-1.),s*11.,11.9,5.45,2.7,A,-1.7*s,-5.6,G)
            wedge((2.6,s*8.9,4.7),-s*1.84,5.49,1.9,2.27,G,1.12*s,-1.)
            for j in range(3):
                ball((3.65-j*.51,s*(6.61+1.69*j),1.21+2.67*j),1.34,M if j<2 else I,8,4)
        wedge((2.,0,0),.02,8.41,3.85,2.1,M,0.,.82,I)
        coin((4.6,0,3.65),1.44,1.61,Q,8)
    elif t==4:
        for s in (-1,1):
            for j in range(5):
                base=(2.6-2.8*j,s*(2.21+1.75*j),-.46-j*.61)
                wedge(base,s*(7.7+1.64*j),14.1-1.08*j,2.24,1.32,
                      A if j%2 else M,s*1.03,-10.71,I)
                wedge(add(base,(1.21,0,.74)),s*(4.41+j),6.2,.63,.52,
                      G if j%2 else Q,s*1.19,-4.42)
    else:
        for j in range(2):
            center=(-8.4-j*1.9,0,-4.91)
            hoop(center,18.8+j*3.12,M if j else G,.72,.46,56)
            for a in spokes(12 if j else 24):
                p=add(center,radial(0.,18.8+j*3.12,a))
                coin(p,1.16 if j else .67,1.76,I if j else G,7)
                if j and abs(sin(a))>.34:coin(add(p,(1.,0,0)),.65,.65,Q,7)
        for s in (-1,1):
            beam((-2.,2.26*s,.57),(-8.5,14.77*s,6.),1.16,M,8)
            wedge((3.,s*3.,-.66),s*3.4,6.6,2.21,1.01,G,-s*.51,-2.,I)
        ball((1.,0,3.12),1.83,Q,9,5)

def fin(t):
    # Root at the rear cuirass. Right authored, left mirrored in engine.
    coin((0,0,0),3.11,3.8,M,16)
    coin((-2.17,0,0),2.11,1.6,G,12)
    coin((-3.23,0,0),1.34,1.08,Q,8)
    if t==1:
        # Coupled furnace exhaust, forked and heat-shielded.
        for j in range(3):
            base=(-2.2,3.1+j*4.09,-1.)
            end=(-7.41,7.2+j*6.18,24.5-j*4.3)
            diff=sub(end,base)
            beam((0.,0.,0.),base,2.56,M,9)
            beam(base,end,2.21,M,9)
            for pos in (.2,.38,.56,.83):
                a=add(base,mul(diff,pos))
                beam(a,add(a,mul(diff,.074)),2.82,A if pos<.8 else G,10)
            beam(end,add(end,mul(diff,.096)),2.55,D,11)
            beam(add(end,mul(diff,.095)),add(end,mul(diff,.114)),1.65,Q,10)
            wedge(add(base,(1.86,.27,3.)),7.+1.2*j,15.-j*2.,3.54,1.77,A,-1.13,-1.76,G)
            for k in range(3):
                a=add(base,(-1.92,k*.6+j,3.2+k*3.71))
                beam(a,add(a,(-2.1,.76,2.66)),.54,I,6)
    elif t==2:
        # Vine and five overlapping serrated leaves. Gilded petioles.
        path=[(0,0,0),(-3.1,5.91,3.),(-5.2,9.18,11.),(-8.4,11.91,21.),(-11.2,15.6,29.)]
        curve(path,1.28,G)
        for j,base in enumerate(path):
            p=add(base,(-1.1,0.,-.22))
            wedge(p,(10.5 if j!=4 else 5.4),9.4-j*1.25,3.28,1.88,A if j%2 else M,-1.68,-3.77,I)
            wedge(add(p,(0,2.1,0.)),5.,-5.1,2.12,1.1,M if j%2 else A,-1.68,-2.23,G)
            ball(base,1.89,I,9,4)
            ball(add(base,(-1.77,.2,0)),.76,Q,8,4)
    elif t==3:
        # Split pincer. Hinge, teeth, stop rivets, pearl rivet lines.
        beam((0,0,0),(-4.6,9.,8.),2.87,M,10)
        coin((-4.6,10.1,7.55),6.4,6.,D,10)
        for s in (-1,1):
            coin((-4.6+s*3.34,10.1,7.55),5.15,1.8,A,10)
            coin((-4.6+s*4.33,10.1,7.55),2.55,1.4,G,8)
            coin((-4.6+s*5.2,10.1,7.55),1.63,.9,Q,8)
            wedge((-4.6,10.+s*3.,8.45),12.91-4.8*s,18.76+1.65*s,
                  4.79,3.49,A if s==1 else M,-7.82*s,-2.61,G)
            for j in range(4):
                wedge((-5.46,11.6+s*5.12+2.33*j,14.3+j*2.36),
                      -3.85*s,2.64*s,1.14,.84,I,0.,.63)
                ball((-8.2,11.87+s*5.+2.33*j,14.21+j*2.44),1.36,G,7,4)
    elif t==4:
        # Flight feathers splay from a swept leading edge.
        for j in range(7):
            p=(-1.46*j,3.2,1.+j*.79)
            wedge(p,30.-j*1.63,3.8+4.13*j,3.29,1.64,A if j%2 else M,2.1,-6.1,I)
            beam(p,(-1.21-j*1.6,8.35,2.37+2.21*j),1.52,G,8)
            ball((-1.22-j*1.61,8.34,2.37+2.23*j),.97,Q,8,4)
            wedge(add(p,(.41,.37,-1.)),14.-j*.92,2.46+j*1.81,
                  1.21,.83,I if j%2 else G,1.1,-2.7)
        beam((0,1,0),(-10.4,8.4,15.5),2.5,M,9)
    else:
        c=(-5.5,9.7,10.5)
        beam((0.,0.,0.),c,1.63,I,7)
        for r,n in ((9.,7),(12.,13),(14.,24)):
            hoop(c,r,G if n!=13 else M,.46,.43,38)
            for j,a in enumerate(spokes(n)):
                p=add(c,radial(0,r,a))
                coin(p,1.16 if n!=24 else .78,1.47,I if j%2 else G,6)
                if j%3==0:coin(add(p,(-.79,0.,0)),.62,.54,Q,6)
        for a in spokes(6):beam(c,add(c,radial(0,9.16,a)),.52,M,6)
        ball(c,4.91,A,12,6)
        coin(add(c,(-4.21,0,0)),3.47,1.86,G,10)
        ball(add(c,(-5.13,0.,0)),2.37,Q,9,4)

def dial(t):
    # Pinion rings have an open center to frame the earned belt's tier lens.
    hoop((0,0,0),3.96,G,.28,.26,28)
    for j,a in enumerate(spokes(t+4)):
        c=radial(0.,3.86,a)
        wedge(c,2.27*cos(a),2.27*sin(a),.95,.31,I if j else Q,
              .52 if t in (1,3,4) else 0.)
        coin(add(c,(.21,0,0)),.61,.65,M,7)
    if t==5:
        for a in spokes(18):
            coin(radial(.28,4.69,a),.24,.54,G,6)

def catalog():
    return [f'victor_{s:02}_{part}' for s in range(1,6)
            for part in [f'{i:02}' for i in range(14)]+['crown','fin','dial']]

def generate(out):
    global style
    old=(z.out,f.crest,f.scallop)
    z.out=out
    f.crest=rosette
    f.scallop=flutes
    total=0
    try:
        for style in range(1,6):
            for i,fn in enumerate([*WORN,crown,fin,dial]):
                part=f'{i:02}' if i<14 else fn.__name__
                f.begin('');z.stem=f'victor_{style:02}_{part}'
                z.colors=SURFACE[style-1].split()+f.palette[7:]
                if i<14:
                    k=BASE[style-1][i]
                    fn(k)
                    detail(i,k)
                    assert {F,B,S,A}<=set(z.groups),(z.stem,'missing rank or enamel')
                else:
                    fn(style)
                    # Articulated parts have independent medals. Their enamel
                    # is cast in the house color instead of a player's dye.
                    z.colors[A]=TINT[style-1]
                assert Q in z.groups,z.stem
                f.save()
                total+=len(z.faces)
    finally:
        z.out,f.crest,f.scallop=old
    return total

def validate():
    import numpy as np
    models=ROOT/'Content/Models'
    hashes=set()
    for name in catalog():
        mesh=(models/(name+'.tri')).read_bytes()
        assert mesh not in hashes,name
        hashes.add(mesh)
        a=np.fromstring(mesh,sep=' ').reshape(-1,12)
        assert np.isfinite(a).all() and 64<len(a)<9300,name
        colors=a[:,:3].astype(int)@[65536,256,1]
        assert 0xff355c in colors and len(set(colors))<=10,name
        # RailArt reserves R=255 for two exact lamp markers.
        assert all(c<0xff0000 or c in (0xff355c,0xfff0ff) for c in set(colors)),(name,'reserved pigment')
        v=a[:,3:].reshape(-1,3,3)
        area=np.linalg.norm(np.cross(v[:,1]-v[:,0],v[:,2]-v[:,0]),axis=1)
        assert area.min()>.0001 and np.abs(v).max()<141.,(name,area.min(),np.abs(v).max())
        assert np.max(np.ptp(v,axis=1))<44.,(name,'spike')
    assert len(hashes)==85
    print('Victory Mantles geometry PASS 85 distinct, bounded, nondegenerate, exact colors and lamps')

if __name__=='__main__':
    folder=ROOT/'Content/Models'
    if '--check' in sys.argv:
        scratch=ROOT/'Saved/Release13'
        with tempfile.TemporaryDirectory(dir=scratch) as temp:
            count=generate(Path(temp))
            for name in catalog():
                assert (folder/(name+'.tri')).read_bytes()==(Path(temp)/(name+'.tri')).read_bytes(),name
    else:
        count=generate(folder)
    validate()
    print('Triangles',count,'peak',max(f.counts.values()))
