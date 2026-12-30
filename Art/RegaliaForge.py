"""Original second armory. Fit and rig with FieldSuit.py after generation."""
from pathlib import Path
from math import pi,cos,sin,sqrt,radians
import sys
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
root=next(p for p in here.parents if (p/'Flux.uproject').is_file())
sys.path.insert(0,str(root/'Art'))
import FieldSuitGeometry as g
import Zephyr as z
from Zephyr import D,M,A,I,C,G,L,F,B,S,Q,pipe,ball,cube,arc,beam,sub,add,mul,spokes
from FieldSuitGeometry import block,coin,spin,leaf,shield,trim,tracks,begin,save
sets='Ashcoil Rimeshell Sparkline Seabound Sunforge Nightjar Thornjaw Moonglass'.split()
finish=['ca7146','c5dbe2','998dcc','50bfaa','f1b751','ab956e','df716c','b597de']
thread=['faac5d','88dffd','dbb9fa','ceefde','fbeaab','a8df8b','efce8e','c7b7ed']
def seal(p,k,r=1.,axis='x'):
    # The same machined emblem appears in the embroidery and the jewellery.
    j=len(z.pts)
    def at(x,y,h):return add(p,(x*r,y*r,h*r))
    n=(10,6,9,16,12,8,7,14)[k]
    coin(p,1.21*r,.26*r,D,16)
    coin(at(.17,0,0),1.14*r,.19*r,G,n)
    coin(at(.3,0,0),.97*r,.15*r,A,n)
    coin(at(.38,0,0),.77*r,.13*r,D,n)
    for a in spokes(n):
        coin(at(.303,1.017*cos(a),1.017*sin(a)),.05*r,.17*r,I,4)
    # Spark, snowflake, lightning, wave, sun, pinion, fang, lunar eclipse.
    def stroke(seq,m=I,h=.071):
        for (y,a),(w,b) in zip(seq,seq[1:]):beam(at(.49,y,a),at(.49,w,b),h*r,m,6)
    if k==0:
        stroke([(-.07,.74),(-.15,.24),(-.47,-.19),(-.32,-.56),(.06,-.63),(.43,-.4),(.49,.08),(.21,-.12),(-.07,.74)])
    if k==1:
        for a in spokes(6):
            c,s=cos(a),sin(a)
            stroke([(.14*c,.14*s),(.7*c,.7*s)])
            stroke([(.49*c-.16*s,.49*s+.16*c),(.37*c,.37*s),(.49*c+.16*s,.49*s-.16*c)],G,.05)
    if k==2:
        stroke([(.31,.63),(-.48,.12),(.38,-.03),(-.33,-.61)],I,.097)
        stroke([(.31,.63),(.14,.22),(-.48,.12)],G)
    if k==3:
        for a in (-.36,.32):
            stroke([(.6*cos(t),a+.13*sin(t*3))for t in [i*pi/10 for i in range(11)]])
    if k==4:
        coin(at(.47,0,0),.4*r,.13*r,G,20)
        for a in spokes(8):stroke([(.48*cos(a),.48*sin(a)),(.72*cos(a),.72*sin(a))])
    if k==5:
        for d in (-1,1):
            for h in (-.29,0,.29):stroke([(.62*d,h+.14),(.27*d,h-.13),(.04*d,h-.16)])
    if k==6:
        for d in (-1,1):stroke([(.24*d,.52),(.57*d,.28),(.34*d,-.58),(.18*d,.22),(.24*d,.52)])
    if k==7:
        stroke([(.58*cos(a),.58*sin(a)) for a in [.95+i*.275 for i in range(17)]])
        stroke([(.39,-.44),(.07,-.29),(-.08,.06),(.05,.34),(.36,.5)],G)
    coin(at(.64,0,0),.195*r,.25*r,Q,9)
    if axis=='y':spin(j,90,p,'z')
    if axis=='z':spin(j,-90,p,'y')
    if axis=='back':spin(j,180,p,'z')

def prongs(p,k,s,scale=1.,angle=0.,direction=1.):
    # Three-dimensional sockets with separately machined sockets, crown
    # ridges, turbine inlets, fins, combs and half-chased flutes.
    x,y,h=p
    def pt(f,b,t):return add(p,(f*scale,b*scale*s,t*scale*direction))
    m=(3,4,2,3,5,4,3,2)[k]
    for t in range(m):
        q=t/(m-1)
        rise=([8,11,6,4,9,6,11,7][k]+1.42*cos(5*q))*scale*direction
        a=pt(3.-6*q,.8*q,0)
        b=pt(1.4-6*q,2.3*q+1.,1.6)
        tip=pt(-2.-q*(2.+k%3),1.+q*(3.+k%2),rise/scale/direction)
        beam(a,b,.78*scale,D,8,.64*scale)
        beam(b,tip,.58*scale,A if t%2 else G,7,.124*scale)
        beam(add(b,(.283*scale,s*.29*scale,.23*scale)),tip,.191*scale,I,5,.078*scale)
        coin(a,1.01*scale,.72*scale,M,9,'y')
        coin(add(a,(0,s*.42*scale,0)),.51*scale,.3*scale,I,6,'y')
        coin(add(a,(0,s*.64*scale,0)),.202*scale,.24*scale,Q,7,'y')

def micro(p,k,w,axis='x'):
    first=len(z.pts)
    def pt(x,y,h):return add(p,(w*x,w*y,w*h))
    coin(p,1.15*w,.72*w,D,14)
    coin(pt(.32,0,0),1.02*w,.5*w,M,16)
    for t in spokes(7+k%3):
        c,s=cos(t),sin(t)
        beam(pt(.48,.43*c,.43*s),pt(.57,.83*cos(t+.34),.83*sin(t+.34)),w*.112,G,5,w*.16)
    coin(pt(.53,0,0),.48*w,.2*w,A,14)
    coin(pt(.69,0,0),.22*w,.18*w,Q,10)
    if axis=='y':spin(first,90,p,'z')
    elif axis=='z':spin(first,-90,p,'y')
    elif axis=='back':spin(first,180,p,'z')
def etch(slot,k):
    q=k%8
    if slot==0:
        for s in (-1,1):
            prongs((-3,s*9.7,23.25),q,s,1.)
            micro((2.,s*13.16,20.16),q,2.53,'y')
            for j in range(3):
                beam((8.3,s*(6.2-j*1.5),23.9),(-4.,s*(7.8-j*1.4),25.7),.36,G if j==1 else I,6,.24)
    elif slot==1:
        h=12.75+q%3*.54
        for s in (-1,1):
            micro((.04,s*14.94,h),q,2.57,'y')
            # Aperture on the dominant side is a physical stacked loupe.
            scale=1.24 if s==(-1 if q%2 else 1)else .72
            eye=(17.7,s*6.14,h+.18)
            coin(eye,2.86*scale,3.1,D,16)
            for j in range(4):
                coin(add(eye,(1.58+j*.38,0,0)),(2.8-j*.266)*scale,.47,G if j%2==0 else M,14)
            coin(add(eye,(3.02,0,0)),1.84*scale,.28,A,19)
            coin(add(eye,(3.26,0,0)),1.19*scale,.26,Q,18)
            beam((12.2,s*9.82,h),(17.75,s*6.5,h+.14),.9,M,8)
    elif slot==2:
        for s in (-1,1):
            for j in range(4):
                p=(5.17-j*2.76,s*(12.64+j*.385),-.58)
                block(p,(2.,1.61,6.2+.4*j),M,.24,15*s)
                beam(add(p,(0,.8*s,1.87)),add(p,(0,.8*s,-1.5)),.29,G if j%2 else I,7)
            micro((7.38,s*9.5,.6),q,1.92)
    elif slot==3:
        micro((2.,16.37,-1.33),q,4.63,'y')
        prongs((-2,8,7.),q,1,1.34)
        for j in range(6):
            a=-1.7+j*.71
            p=(5.6*sin(a)+2,16.68,-1.33+5.33*cos(a))
            beam(p,add(p,(-1.,2.1,-1.2)),.58,G,9,.23)
    elif slot==4:
        for s in (-1,1):
            for j in range(7):
                p=(10.9+.21*j,s*(10+.313*j),-8.4+j*3.27)
                shield(p,4.68,4.3,1.36,A if j%2 else G,q,tilt=s*21.)
                beam(add(p,(.7,-1.15,-.12)),add(p,(.79,1.15,.26)),.16,I,6)
    elif slot==5:
        for s in (-1,1):
            micro((18.46,s*11.6,11.73),q,3.1)
            for j in range(4):
                a=(18.95-j*.19,s*(15.05-.4*j),7.02-2.75*j)
                b=(19.11-j*.21,s*(7.03+.35*j),3.54-2.7*j)
                beam(a,b,1.19,D,9,.73)
                beam(add(a,(1.14,0,.25)),add(b,(.74,0,.16)),.24,G if j%2 else I,7)
            beam((-9.,s*11.,14.),(6.,s*17.,21.),1.06,G,10)
            beam((6.,s*17.,21.),(16.,s*13.2,15.),1.06,G,10)
            prongs((1.,s*15.88,18.8),q,s,.64)
    elif slot==6:
        prongs((5.2,10.6,-6.),q,1,.78)
        for j in range(5):
            a=(9.1+.42*j,5.66,-6.43-j*3.22)
            shield(a,6.55,3.8,1.77,A if j%2 else G,q)
            trim(add(a,(1.1,0,.55)),'x',.47)
        micro((10.4,1.3,-13.6),q,1.93)
    elif slot==7:
        for j in range(4):
            p=(-1.92+j*2.31,4.57,-7.99)
            shield(p,2.35,2.17,1.54,G,q,0)
            micro(add(p,(0,1.02,0)),q,.535,'y')
        prongs((.2,4.97,-.42),q,1,.51)
    elif slot==8:
        for s in (-1,1):
            micro((13.04,s*12.71,.76),q,2.17)
            for j in range(4):
                a=(7.37-j*4.1,s*19.65,-.6)
                pipe(a,1.44,7.63,D,11)
                for dh in (-3,2.71):
                    pipe(add(a,(0,0,dh)),1.62,1.18,G,11)
                beam(add(a,(0,1.46*s,1.63)),add(a,(0,1.46*s,-1.68)),.32,I,6)
    elif slot==9:
        micro((4.,14.16,-14.5),q,3.31,'y')
        prongs((4,12.21,-19.5),q,1,1.28,direction=-1.)
        for j in range(5):
            beam((14.2,8.,-10-j*4.),(9.,12.,-8-j*4.),.57,I if j%2 else G,7)
    elif slot==10:
        micro((-1.,10.2,-6.48),q,2.21,'y')
        for s in (-1,1):
            for j in range(5):
                y=(6.-.36*j)*s
                a=(9.4-1.44*j,y,-6.8-j*5.01)
                beam(a,add(a,(-1.,s,-4.41)),1.12,M,8,.43)
                beam(add(a,(.88,0,0)),add(a,(-.38,s,-4.4)),.27,I if j%2 else G,6)
        prongs((-4.,8.2,-16.),q,1,.94,direction=-1.)
    elif slot==11:
        prongs((-4.38,5.04,-3.6),q,1,.72)
        for s in (-1,1):
            micro((-1.91,s*7.06,-2.1),q,2.14,'y')
            for j in range(4):
                a=(6.7+j*3.,s*7.25,-5.1)
                beam(a,add(a,(1.4,.935*s,3.82)),.52,G,7,.43)
                beam(add(a,(1.4,.935*s,3.82)),add(a,(2.35,0,5.2)),.36,I,7,.31)
    elif slot==13:
        for s in (-1,1):
            for j in range(3):
                p=(9.17,s*(3.84+.65*cos(j)), -9.01-j*2.57)
                coin(p,1.46,.92,D,9)
                coin(add(p,(.59,0,0)),1.16,.48,G,9)
                coin(add(p,(.93,0,0)),.52,.4,I,8)
                beam(add(p,(-.04,0,-.8)),add(p,(-.94,-s*1.35,-2.45)),.28,M,8)
        micro((8.87,0,-18.35),q,1.55)
    elif slot==14:
        h=-1.93 if k<8 else -2.45
        for s in (-1,1):
            a=(s*.88,1.72,h-.1)
            b=(s*1.36,.34,h)
            beam(a,b,.29,G,9,.23)
            for j in range(4):
                p=add(a,mul(sub(b,a),j*.24))
                coin(p,.21,.436,M,5,'z')
                coin(add(p,(0,0,.241)),.154,.25,I if j%2 else Q,5,'z')
            if k>=8:
                coin((s*1.11,1.97,h+.29),.413,.35,G,7,'y')
                coin((s*1.11,2.22,h+.29),.254,.23,I,6,'y')
        if k<8:coin((0,-1.51,h),.58,.27,G,6+q,'y')

def cloak(k):
    # A folded, closed pleated textile with embroidered hem and raised
    # central figure. Split tails on Seabound and Thornjaw are intentional.
    n,m=28,15
    length=[104.,93.,80.,97.,116.,69.,101.,108.][k]
    spread=[13.,10.,9.,14.,9.,17.,11.,12.][k]
    def at(u,v,outer=0.):
        edge=abs(u)
        y=u*(18.6+spread*v)
        pattern=[
            1.-.184*abs(u)+.06*cos(u*pi*4),
            .95-.10*(1-cos(u*pi*6))-.08*abs(u),
            .96-.11*abs(u)+.077*sin(u*pi*3)+.084*u,
            .94-.18*(1-abs(u))**3+.057*cos(u*pi*3),
            1.-.16*abs(u)**2-.042*cos(u*pi*4),
            .99-.23*abs(u)+.061*sin(abs(u)*pi*6.),
            .98-.20*abs(cos(u*pi*2.5))+.037*sin(u*pi*4.),
            .96-.17*(u+.11)**2+.048*sin(u*pi*2.1)
        ][k]
        x=-7.35-11.3*v-3.91*sin(pi*v)+5.4*u*u*(1.-v)
        x+=(.94+v*1.32)*sin(u*pi*(3+k%3)+.71*v+.25*k)
        x+=1.21*u*sin(5.9*v+k)-outer
        return x,y,-v*length*(1.+(pattern-1.)*v*v)
    for j in range(n):
        a,b=-1+2*j/n,-1+2*(j+1)/n
        band=min(j,n-j-1)
        pts=[]
        for t in range(m,-1,-1):
            v=t/m
            pts.extend([at(a,v),at(a,v,-.46),at(b,v,-.46),at(b,v)])
        z.extrusion(pts,m+1,4,G if band==1 else D if band in (0,3,4) else A)
        for t,r,col in ((1.,.53,G),(.94,.24,I)):
            beam(at(a,t,.32),at(b,t,.32),r,col,6)
        if band in (0,2):
            for t in range(m):
                y=a if j<n//2 else b
                beam(at(y,t/m,.59),at(y,(t+1)/m,.59),.34 if band else .49,G if band else I,5)
        if j%4==1:
            p=at(.5*(a+b),1.,.42)
            beam(p,add(p,(0,0,-2.7)),.54,G,7,.26)
            coin(add(p,(0,0,-2.89)),.52,.53,Q,6)
    for s in (-1,1):
        # Lamellar gorget clasp and twin shoulder rails.
        beam((-5.,s*16.3,-8.6),(-.52,s*12.5,1.7),1.72,G,10)
        beam((-5.,s*16.3,-8.6),(-10.,s*6.9,-16.),1.91,M,9,1.05)
        beam((-10.,s*6.9,-16.),(-11.63,0,-19.4),1.09,G,8,.73)
        micro((-6.4,s*15.2,-7.2),k,2.42,'back')
        for j in range(4):
            a=.067+j*.078
            b=.22+j*.118
            p=at(s*(.74-j*.07),a,1.54)
            q=at(s*(.53-j*.078),b,1.3)
            beam(p,q,1.24,M if j%2 else G,7,.41)
            beam(add(p,(-1,0,0)),add(q,(-.49,0,0)),.29,I,6)
        # A vow stitched in silver descends into its matching tail.
        for j in range(13):
            def threadpoint(t):
                u=.28+.19*cos((2+k%3)*pi*t+.44*k)
                return at(s*u,.31+t*.56,1.26)
            p,q=threadpoint(j/13),threadpoint((j+1)/13)
            beam(p,q,.536,G if j%3 else I,6,.41)
        for j in range(3):
            p=at(s*(.43+j*.14),.7+.05*j,1.44)
            beam(p,add(p,(-.93,1.2*s,-4.56)),.72,I,5,.19)
    shield((-12.31,0,-14.5),19.3,22.83,2.64,D,k,-1)
    seal((-13.94,0,-13.7),k,5.75,'back')
    tracks((-14.07,0,-22.2),1.64)
def build():
    z.out=here.parent/'Content/Models'
    z.out.mkdir(parents=True,exist_ok=True)
    inherited=g.crest
    palette=g.palette[:]
    g.crest=seal
    rows=(g.roof,g.shieldglass,g.gorget,g.pauldron,g.mail,g.cuirass,g.bracers,
           g.glove,g.belt,g.legs,g.greaves,g.boots,cloak,g.pendant,g.ring)
    try:
        for slot,make in enumerate(rows):
            for k in range(8 if slot<14 else 16):
                q=k%8
                g.palette[G]=finish[q]
                g.palette[I]=thread[q]
                begin(f'gear_{128+slot*8+k:03d}')
                make(k)
                etch(slot,k)
                # Legacy reader reserves ten material groups and 9,300 triangles.
                if len(set(z.groups))>10:
                    z.groups[:]=[M if c==C else c for c in z.groups]
                save()
        print('Regalia',len(g.counts),'parts',sum(g.counts.values()),'triangles',max(g.counts.items(),key=lambda p:p[1]))
    finally:
        g.crest=inherited;g.palette[:]=palette
if __name__=='__main__':build()
