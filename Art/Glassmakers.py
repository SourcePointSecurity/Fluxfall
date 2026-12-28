"""Glassmakers • a linked pair of cobalt sidearms and open siege cradle. Centimeters."""
from GlassParts import *
from GlassFiligree import finish
from functools import lru_cache
A=(0,0,0)
RIGS=('duet','hailstone')
TIPS=[(30,0,2.5),(68,0,1)]
PIN=[(0,-2,0),(0,-3.15,0)]
SUPPORT=[('pair',(-5.88,-7.18,-7.93)),('cradle',(31.75,-8.69,-10.2))]
LOADS=[('load',(-4.8,-5.8,-15.31)),('box',(12,-14.4,-21.5))]
LAMP=('ice','mint')
PALETTE.update({k:tuple(bytes.fromhex(v)) for k,v in dict(
    cobalt='2152ad',brass='de9b4a',gun='213248',steel='76869f',silver='cedee7',
    smoke='0b2637',ice='50d7ff',jade='087362',mint='3df9e8',crown='fcdeab').items()})
def rivet(p,n,m='silver',r=.23):
    beam('Brilliant',m,add(p,mul(n,-.08)),add(p,mul(n,.09)),r,r*.76,7)
def sweep(title,m,path,width,axis=Y):
    # Chamfer and roll a convex profile, in the local XZ plane, about its centroid.
    center=tuple(sum(a)/len(path) for a in zip(*path))
    shape(title,m,[[add(add(center,mul(sub(v,center),k)),mul(axis,d)) for v in path] for d,k in width])
def wing(title,m,poly,y,s,w=.33,d=.94):
    sweep(title,m,[(x,s*y,z) for x,z in poly],[(-.18,1),(w*.75,1),(w,d)],mul(Y,s))
def trimline(name,m,p,q,r=.07,n=6):
    beam(name,m,p,q,r,r,n)
def backlogo(x,z,clr,scale):
    # Two elliptical magneto-optic resonators. Gear motif repeated on the backs and flats.
    for s in sides:
        p=(x-.04*s,s*.51*scale,z)
        arc(clr,p,.72*scale,.52*scale,.31,18)
def slot(x,y,z,r,s,primary='brass'):
    tube('void',(x,s*y,z),r,.23,1,12)
    tube(primary,(x,s*(y+.123),z),r*.75,.08,1,8)
    box('black',x,s*(y+.178),z,r*1.01,.061,r*.27,rot=(-32,0,0))
def louver(x,y,z,s,m,span=.7):
    # Oval vent with narrow burnished edges set into the side fairings.
    dpad('Air intake','void',(x,s*y,z),(-.37,0,.92),mul(Y,s),span,.43,.1,.136)
    box(m,x-.18,s*(y+.05),z-.089,.083,.055,span*.75,rot=(21,0,0),label='Chisel')
def bridge(i,clr):
    # Operator badge is a separate mesh. Only the near mounting points actually touch.
    p=abs(PIN[i][1])
    box('black',-6.15,0,2.59,3.1,4.41,4.16,.37,label='Lock')
    panel('Ensign',clr,(-7,-p-1.05,2.79),X,Z,3.58,4.44,.65,.48)
    box('black',-7.06,-p-1.14,3.12,2.44,.89,3.11,.19)
    if i:
        for z in [1.76,4.31]:
            box('gun',-6.27,-3.22,z,2.17,2.35,.81,.21,label='Badge standoff')
            box('brass',-6.63,-3.48,z,1.76,.28,.83,.103,label='Insulator')
    for s in sides:
        box('steel',-5.76,-p-.47,3+.85*s,1.57,1.49,.65,.14)
def bracket(s,p,clr='cobalt'):
    # Replaceable hood at the corners of the eyepiece.
    x,y,z=p
    wing('Brow',clr,[(x-1,z-.57),(x+.92,z-.57),(x+.9,z+.72),(x-.64,z+.77)],y,s,.34)
    slot(x,y+.36,z,.41,s)
def duet():
    n=RIGS[0];blue='cobalt';glow='ice';gold='brass'
    begin(n,'frame');spine(blue,gold,2.49);bridge(0,'steel')
    station('gun',[(-7.67,0,2.46,4.25,4.3,.91),(-4.76,0,2.14,5.6,4.93,1),(4,0,1.95,5.8,5.3,.72),(15,0,1.87,5.43,5.46,.74),(23.33,0,1.8,4.16,4.81,.71),(24.1,0,2.15,4.1,3.95,.63)],'Monocoque')
    # Long twin side plates with a negative gap between the split tips.
    for s in sides:
        wing('Plastron',blue,[(2.38,1.83),(4,3.69),(14.68,3.69),(17.33,1.59),(10.32,-.61),(3.81,-.5)],2.75,s,.58)
        wing('Bird',gold,[(3.55,1.4),(5,2.84),(12.81,2.85),(13.1,2.55),(9.4,1.98)],3.33,s,.082)
        wing('Flight','silver',[(4.2,1.18),(10.56,1.82),(10.05,1.49),(7.02,.7)],3.33,s,.085)
        slot(5,3.36,.56,.41,s)
        for j in range(3):louver(11.06+j*.82,3.35,1.09+j*.19,s,gold,1.19)
        wing('Bow',blue,[(14.62,.02),(17.46,1.42),(18.71,3.31),(21.75,3.72),(22.12,1.68),(21.17,-.08)],2.44,s,.53)
        for j in range(3):rivet((18.4+.81*j,s*3,1.13),mul(Y,s),r=.19)
        beam('Spool','void',(16.91,s*2.39,3.62),(24.97,s*2.39,3.62),.76,.53,10)
        for j in range(5):tube(gold if j==2 else 'steel',(18.52+.92*j,s*2.39,3.62),.76-.017*j,.45,0,10)
        box('black',9.84,s*2.12,-.64,8.74,.79,.88,.16)
        for j in range(6):box('steel',6.37+j*1.35,s*2.31,-.81,.72,.77,.74,rot=(-12,0,0))
        # Deep grip scallops run under each hand, exposed on the armory bench.
        for j in range(6):
            x,z=-2.66-j*.32,-3.12-1.09*j
            box(blue,x,s*2.325,z,1.83,.058,.39,rot=(9,0,0))
            box(gold if j==1 else 'gun',x-.71,s*2.37,z-.095,.16,.037,.34,rot=(9,0,0))
        # Structural slide track. Uppers are set on these rails.
        station('steel',[(-6,s*1.67,4.69,.68,.61,.1),(21.11,s*1.67,4.69,.68,.61,.1)],'Fixed dovetail')
    box('black',6.77,0,4.78,25.08,2.67,1.08,.214,label='Guide')
    # Fixed front sight and ventilated brake.
    arc('void',(26.1,0,2.5),1.83,1.27,7.48,20)
    arc('steel',(28.35,0,2.5),2.35,1.72,3.30,20,lip=.27)
    arc(gold,(29.67,0,2.5),1.75,1.37,.61,20)
    arc(blue,(24.98,0,2.5),2.51,1.71,3.33,16,lip=.24)
    for j in range(8):
        a=45*j
        box('black',*polar((28.3,0,2.5),2.362,a),1.97,.17,.48,rot=(0,0,-a),label='Brake vent')
        box(gold,*polar((27.57,0,2.5),2.44,a),.31,.12,.43,rot=(0,0,-a))
    station(blue,[(23.51,0,5.16,3.81,4.85,.63),(26.63,0,5.93,3.7,3.59,.61),(28.2,0,5.29,2.71,2.8,.58)],'Fly')
    for s in sides:
        wing('Fly cap','steel',[(24.26,5.12),(26.6,5.08),(26.84,5.61),(26.23,7.14),(24.31,7.09)],1.86,s,.27)
        slot(25.48,2.15,6.19,.47,s)
    box('black',25.24,0,7.77,2.83,2.42,.72,.21)
    bead(25,8.1,glow)
    # Hammer plunger in a contrasting horseshoe.
    p=(-7.75,0,2.35)
    arc(gold,p,1.94,1.59,.41,16,lip=.08)
    tube('void',p,1.69,.54,0,16)
    tube('steel',(-8.035,0,2.35),1.33,.25,0,12)
    tube('black',(-8.243,0,2.35),1.09,.24,0,12)
    for s in sides:
        # Mirror-safe split diamond, shared by both hands.
        for v in sides:
            beam('Monogram','silver',(-8.431,s*.161,2.35+v*.79),(-8.431,s*.76,2.35),.106,.143,5)
    tube('brass',(-8.42,0,2.35),.248,.15,0,6)
    for j in range(18):
        a=j*20
        box('silver',*polar((-8.031,0,2.35),1.46,a),.181,.29 if j%3==0 else .13,.089,rot=(0,0,-a))
    for s in sides:
        bullet=(-8.074,s*1.55,1.37)
        rivet(bullet,(-1,0,0),r=.158)
    begin(n,'action')
    station('gun',[(-8.84,0,6.5,4.03,2.54,.56),(-7.56,0,6.83,5.88,3.61,.7),(1.77,0,6.83,5.88,3.61,.67),(7,0,6.71,4.94,3.37,.61),(21.99,0,6.41,4.89,2.78,.66),(23,0,6.18,3.83,2.31,.51)],'Upper shuttle')
    for s in sides:
        wing('Rear flange',blue,[(-7.63,5.73),(-6.72,5.31),(.67,5.31),(1.77,7.66),(.98,8.01),(-6.62,8.01)],2.9,s,.51)
        for j in range(7):louver(-5.68+j*.83,3.413,6.64,s,'silver',1.94)
        slot(-6.7,3.432,6.18,.36,s)
        wing('Ejection gate',blue,[(1.46,5.52),(2.56,7.82),(7.03,7.82),(8.66,6.35),(7.3,5.52)],2.71,s,.38)
        dpad('Inspection','black',(4.95,s*3.12,6.62),X,mul(Y,s),4.06,1.59,.15,.36)
        for j in range(7):box(glow if j<3 else gold,3.44+j*.49,s*3.21,6.67,.22,.084,.87,rot=(21,0,0))
        wing('Inlay',blue,[(7.15,7.63),(8.89,6.22),(9.12,5.55),(20.28,5.47),(22,6.43),(21.61,7.61)],2.38,s,.55)
        dpad('Waveguide','void',(15,s*2.94,6.53),X,mul(Y,s),11.95,1.58,.21,.42)
        dpad('Link',glow,(14.28,s*3.06,6.53),X,mul(Y,s),9.41,.27,.12,.1)
        slot(20.1,3.07,6.54,.41,s)
        box(gold,13.22,s*2.07,7.8,14,.38,.22)
    # Smoked sapphire back window and a raised cyan Lissajous figure.
    dpad('Lens block','steel',(-8.76,0,6.68),Y,(-1,0,0),5.25,2.69,.66,.6)
    dpad('Lens block','black',(-9.06,0,6.68),Y,(-1,0,0),4.79,2.26,.32,.52)
    for s in sides:
        for j in range(3):
            box('brass',-9.248,s*(2.04-.119*j),6.701+.38*(j-1),.19,.42,.16,rot=(0,0,22*s),label='Taps')
        beam('Fork',blue,(-4.97,s*2.39,8.04),(-5.68,s*1.65,11.6),.67,.48,8)
        beam('Facing','silver',(-5.44,s*2.42,8.21),(-6.03,s*1.66,11.56),.29,.22,6)
        box(glow,-6.19,s*1.81,10.91,.25,.43,.52,.08,rot=(0,0,11*s))
        bracket(s,(-4.99,2.46,9.1))
        slot(-4.99,2.44,9.1,.58,s,'steel')
    # A continuous light pipe crosses over itself once with true clearance.
    points=[];faces=[]
    import GlassParts
    for j in range(40):
        t=tau*j/40
        center=(-9.348-.118*cos(t),1.57*sin(t),6.67+.63*sin(2*t))
        axis=unit((.118*sin(t),1.57*cos(t),1.26*cos(2*t)))
        u=unit(cross(axis,X));v=cross(axis,u)
        for k in range(6):
            points.append(add(center,add(mul(v,.111*sin(tau*k/6)),mul(u,.111*cos(tau*k/6)))))
            a=j*6+k;b=j*6+(k+1)%6
            faces.append((a,b,(b+6)%240,(a+6)%240))
    GlassParts.active.append(('Phase',glow,points,faces))
    for s in sides:
        dpad('Rim','brass',(-9.168,0,6.69+s*1.069),Y,(-1,0,0),3.47,.17,.14,.06)
    box('black',-5,0,8.67,3.57,5.53,1,.23)
    box('steel',-6.87,0,8.58,.65,4.16,.59,.13)
    scale('void',-7.233,-1.39,8.37,11,.276)
    # Optical comb along the top, visible in first-person.
    box('black',.23,0,8.62,5.11,4.13,.53,.12)
    for j in range(4):box(gold if j==1 else 'steel',-1.33+j*.95,0,8.94,.47,3.7,.28)
    for s in sides:
        beam('Spline','steel',(2,s*1.13,8.13),(21.43,s*1.13,7.7),.28,.22,8)
    station('black',[(2.9,0,8.26,2.24,.8,.19),(9,0,7.87,2.28,.81,.2),(20.8,0,7.69,2.2,.73,.19)],'Top comb')
    for j in range(10):
        x=8.54+j*1.18
        box(glow if j>7 else blue,x,0,8.294-.015*(x-8),.78,1.2,.18,rot=(-.9,0,0))
    begin(n,'mag')
    extrusion('steel',[(-5.82,-10.43),(-2.73,-10.67),(-3.51,-15),(-7.83,-14.6)],0,3.12)
    box(blue,-5.1,0,-13.43,5.49,4.01,2.32,.39,(5,0,0))
    box(gold,-5.56,0,-14.68,5.66,4.36,.51,.21)
    box('black',-5.86,0,-15.3,5.83,4.57,.85,.21)
    for s in sides:
        for j in range(5):box('black',-6.96+j*.87,s*2.013,-13.42+j*.067,.46,.085,1.13,rot=(17,0,0))
        box('silver',-6.96,s*2.061,-13.42,.16,.059,.99,rot=(17,0,0))
    box('black',-8.07,0,-13.56,.73,2.36,1.66,.19,rot=(5,0,0))
    backlogo(-8.381,-13.58,gold,.75)


def weight():
    # Two coaxial half-shells. A solid riveted latitude seam with paired pulse windows.
    begin('hailstone','round')
    profile=[(0,-11.52),(2.1,-11.67),(3.32,-11.4),(3.76,-10.99),(4.76,-10.99),
        (6.5,-9.91),(8.78,-8),(10.67,-5.17),(11.62,-2.79),(11.83,-1.15),(11.28,-.85)]
    profile=profile+[(r,-y) for r,y in profile[:0:-1]]+[(0,11.52)]
    # Shared cap vertices. Sixteen stations keep the realtime payload inexpensive.
    n=16;verts=[(0,profile[0][1],0)]
    for r,y in profile[1:-1]:
        for j in range(n):verts.append(polar((0,y,0),r,360*j/n,0,1))
    verts.append((0,profile[-1][1],0))
    def v(i,j):
        if not i:return 0
        if i==len(profile)-1:return len(verts)-1
        return 1+(i-1)*n+j%n
    import GlassParts as kit
    for i in range(len(profile)-1):
        for j in range(n):
            level=min(i,len(profile)-2-i)
            m=['mint','black','brass','black','brass','jade','jade','jade','brass','black','mint'][level]
            if level in [5,6,7] and j%4==0:m=('black','mint','black')[level-5]
            if level==10 and j%4==0:m='black'
            pts=[verts[a] for a in dict.fromkeys([v(i,j),v(i+1,j),v(i+1,j+1),v(i,j+1)])]
            if dot(pts[0],cross(pts[1],pts[2]))<0:pts.reverse()
            kit.active.append(('Capacitor',m,pts,[tuple(range(len(pts)))]))
def bed():
    # Spring-mounted insulated palm bed, exact Highline cradle cross-section.
    box('gun',34,0,-4.39,16,7,3.51,.75,label='Pad')
    for j in range(7):
        x=34+2.04*j-6.2
        box('black',x,0,-4.73,1.29,7.39,3.13,.29,label='Overmold')
        box('gun',x,0,-6.29,.88,4.73,.13,label='Rib')
    for s in sides:
        box('jade',34,s*3.61,-3.78,15.52,.39,1.52,.18)
        bolt((27.44,s*3.79,-3.78),mul(Y,s),.44)
        bolt((40.56,s*3.79,-3.78),mul(Y,s),.44)
def rail(s):
    # Upper and lower rails route the magnetic circuit around the projectile.
    # The return ties overhead to leave the flank clear of the recoiling pawl.
    for v in sides:
        zr=1+v*5.58
        station('gun',[(39.25,4.5*s,1+v*4.56,1.7,2,.38),(43.47,5.87*s,zr,2.19,2.31,.43),(63.5,5.87*s,zr,2.19,2.31,.49),(67.86,5.76*s,1+v*5.35,1.73,1.91,.35)],'Inductor')
        station('jade',[(42.6,6.75*s,zr,1,1.8,.18),(45,7.22*s,zr,1,2.08,.25),(61.3,7.22*s,zr,1,2.08,.22),(65.66,6.53*s,1+v*5.39,.85,1.87,.24)],'Magnet stave')
        box('black',53.3,7.74*s,zr,15.78,.18,1.19,.066)
        box('mint',51.5,7.834*s,zr,11.14,.11,.35,.037)
        for j in range(3):box('brass',58.39+.91*j,7.84*s,zr,.43,.12,.93,rot=(27*v,0,0))
        for x in [44.63,62.31]:
            bolt((x,7.63*s,zr),mul(Y,s),.47)
        box('steel',65.59,5.92*s,1+v*5.55,4.48,2.32,2.06,.49,label='Crown')
        box('brass',66.69,5.92*s,1+v*5.55,.47,2.45,2.19,.16)
        tube('black',(67.84,5.92*s,1+v*5.55),.62,.22,0,8)
        tube('mint',(67.96,5.92*s,1+v*5.55),.32,.08,0,8)
        # Four exposed fan coils on each banking rail.
        for j in range(4):
            box('brass',46.8+4.28*j,s*5.86,zr+1.13*v,.97,2.4,.29)
            box('black',46.8+4.28*j,s*5.86,zr+1.23*v,.31,2.41,.21)
    # Piggyback elevation marks sit above the near rail, visible inside the sight picture.
    box('black',52.81,7.15*s,7.58,17.11,1.2,.32,.11)
    scale('silver',45,s*7.14-.18,7.772,18,.846,2,.12)
def catch(s):
    begin('hailstone','pawl_l' if s<0 else 'pawl_r')
    # Infinity-shaped spring hook. The full opening sweeps outside the track.
    x,y,z=42,s*7,1
    tube('steel',(x,y,z),1.39,5.16,2,12)
    tube('brass',(x,y,z),1.55,2.79,2,12)
    station('gun',[(41,s*7,1,2.56,3.16,.62),(44,s*7.57,1,2.17,3.8,.52),(46.83,s*7.62,1,1.92,3.3,.52)],'Catch')
    station('gun',[(51.17,s*7.62,1,1.62,3.45,.52),(52.86,s*7.62,1,1.62,3.3,.52),(56.23,s*5.98,1,1.78,2.89,.5),(56.99,s*5.7,1,1.67,2.11,.41)],'Catch')
    station('jade',[(42.11,s*8.13,1,.54,2.83,.14),(44.32,s*8.72,1,.88,3.4,.21),(46.44,s*8.54,1,.81,2.84,.22)],'Pressure lock')
    # The moving lock has a true round opening over the jade core.
    arc('jade',(49,7.72*s,1),2.97,2.05,2.15,16,1,lip=.21,label='Oculus')
    arc('brass',(49,8.68*s,1),2.41,2.03,.46,16,1,label='Oculus')
    for j in range(3):louver(43.93+.79*j,9.13-.045*j,1,s,'brass',1.47-j*.08)
    slot(52.86,8.39,1,.71,s)
    tube('black',(55.12,s*5.26,1),.79,3.03,2,10)
    for v in sides:tube('brass',(55.12,s*5.26,1+v*1.27),.85,.42,2,10)
    tube('steel',(55.12,s*5.26,1),.47,3.6,2,8)
    box('brass',56.52,s*5.71,1,.73,2.25,2.81,.22)
    # Two-tone enamel arrow on the top.
    box('black',44.72,s*7.54,2.83,3.55,.82,.24,.073)
    box('brass',44.62,s*7.54,2.97,2.77,.4,.08)
def ram():
    begin('hailstone','action')
    # A real sliding cup with stepped, outward-opening jaws. Sphere radius 6.36 in carriage.
    tube('black',(34,0,1),1.61,14,0,16)
    for j in range(6):tube('brass' if j==4 else 'steel',(33.1+j*1.51,0,1),1.81,.81,0,14)
    tube('steel',(41.41,0,1),2.33,2.13,0,16)
    tube('gun',(41.85,0,1),2.71,1.76,0,16)
    arc('brass',(42.76,0,1),2.91,2.27,.68,20,lip=.13)
    for j in range(6):
        a=j*60
        p,q=polar((41.4,0,1),2.4,a),polar((43.03,0,1),3.26,a)
        beam('Cup','steel',p,q,.54,.46,7)
        box('black',*q,.69,.93,.92,.18,(0,0,-a),'Damper')
    # Traveller indicates the remaining stroke by compressing the two brass bands.
    for s in sides:
        station('black',[(23,s*1.76,3,.89,1.16,.22),(33,s*1.76,3,1,1.51,.25),(41.31,s*1.76,2.21,1.12,1.62,.31)],'Dashpot')
        station('brass',[(32.5,s*1.76,3.46,1.38,.94,.21),(34.4,s*1.76,3.46,1.38,.94,.21),(35.12,s*1.76,3.35,1,.88,.16)],'Pointer')
def dialface():
    # Airspeed-instrument style floating scale, luminous drop compensator, and simulated cut crystal.
    p=(-11.72,0,2.11)
    arc('gun',p,3.67,3.24,.97,24,lip=.2)
    arc('brass',add(p,(-.38,0,0)),3.44,3.11,.53,24,lip=.09)
    tube('black',p,3.18,1.044,0,24)
    for j in range(31):
        a=235-9.6*j
        box('mint' if j in [0,5,10,15,20,25,30] else 'silver',*polar(p,2.77,a,-.541),.11,.45 if j%5==0 else .24,.085,rot=(0,0,-a),label='Scale')
    for a in [0,120,240]:
        arc('jade',add(p,(-.57,0,.04)),2.25,2.04,.19,8,0,a+5,a+114)
    arc('steel',add(p,(-.61,0,0)),1.78,1.29,.412,16,lip=.095)
    tube('jade',add(p,(-.69,0,0)),1.36,.43,0,12)
    # Eight triangular facets meet in an off-center point.
    x,y,z=p
    beam('Cabochon','mint',(x-.91,y,z),(x-1.38,y,z+.17),.9,.24,8)
    for s in sides:
        a=(x-.73,s*1.53,z+.1);b=(x-.69,s*2.19,z+.82)
        beam('Hand','brass',a,b,.19,.044,5)
        bolt((x-.231,s*3.99,1.55),(-1,0,0),.38)
    # low shield and relief stripe around the rear aperture
    box('black',-10.77,0,-1.8,2.52,6.91,1.47,.34)
    for j in range(9):box('brass' if j==4 else 'steel',-12.09,-2.84+.71*j,-1.79,.21,.35,.91,rot=(0,0,-17))
def hailstone():
    n='hailstone'
    begin(n,'frame');spine('jade','brass',3.62);bridge(1,'brass')
    # The receiver terminates in an exposed magnetic bridge, with paired outriggers.
    station('gun',[(-11.78,0,1.91,8.49,7.16,1.41),(-10.1,0,2,9.45,8.63,1.51),(-9.1,0,2.23,9.45,8.33,1.66),(-8.78,0,2.34,5.43,7.99,1.36),(-4.49,0,2.42,5.43,7.99,1.35),(-3.44,0,2.23,7.2,7.99,1.54),(4.8,0,2.15,8.11,7.56,1.73),(18,0,1.64,10.4,8.67,2.13),(25.18,0,1,9.46,7.24,2.17),(26,0,1,8.11,6.86,1.73)],'Water jacket')
    dialface()
    bed()
    box('black',22.7,0,-2.17,9.77,6.61,2.18,.49)
    # A forked rear peep. Its top is open so the ball is visible over the bridge.
    station('jade',[(-9.56,0,5.74,6.42,2.42,.57),(-7.47,0,6.19,7.12,2.97,.61),(-3,0,6.14,7.51,3,.5),(5,0,5.81,6.32,2.76,.6),(9.41,0,5.61,5.89,1.83,.54)],'Backstrap')
    box('steel',-4.61,0,7.53,5.67,6.18,1.23,.28)
    box('black',-5.11,0,8.31,3.4,6.41,.83,.19)
    scale('brass',-6.84,-1.38,8.02,13,.23)
    for s in sides:
        beam('Protractor','jade',(-5.12,3.02*s,7.44),(-5.88,2.44*s,11.68),.95,.61,8)
        arc('brass',(-5.72,0,11),2.88,2.07,1.18,7,0,151 if s<0 else -50,230 if s<0 else 29,.21)
        arc('mint',(-6.39,0,11),2.55,2.32,.18,5,0,170 if s<0 else -31,211 if s<0 else 10)
        box('black',-5.03,3.47*s,8.18,2.51,1.51,2.44,.29)
        slot(-5.13,4.25,8.24,.81,s)
        # Side batteries carried above the badge.
        tube('steel',(-5.86,3.18*s,6.61),.79,7.41,0,12)
        for x in [-9.35,-2.68]:
            tube('brass',(x,3.18*s,6.61),.86,.66,0,12)
        tube('void',(-9.63,3.18*s,6.61),.62,.43,0,10)
        rivet((-9.86,3.18*s,6.61),(-1,0,0),'mint',.41)
        # Flanged carriage rails and hingepins project radially outside the sphere.
        station('gun',[(16,4*s,1,3,4,1.12),(24.23,s*4.11,1.36,2.6,5.51,.86),(35.46,s*4.43,1,2.26,5.26,.92),(38.84,s*5.12,1,2.21,5.36,.9),(40.13,s*5.12,1,2.05,6.67,.93)],'Action side')
        box('jade',30.04,5.38*s,1.34,15.92,1.26,3.47,.43)
        box('black',30.31,6.03*s,1.34,12.22,.37,2.42,.12)
        for j in range(9):box('steel' if j%4 else 'brass',25.38+j*1.21,6.22*s,1.3,.52,.26,1.89,rot=(23,0,0))
        beam('Pulse','mint',(23,4.14*s,4.11),(38.46,4.81*s,3.56),.19,.19,6)
        for v in sides:
            box('steel',41.35,s*6.15,1+v*3.54,4.26,4.76,2.18,.47)
            tube('gun',(42,7*s,1+v*3.68),1.64,2.37,2,12)
            tube('brass',(42,7*s,1+v*4.64),1.17,.84,2,10)
            tube('black',(42,7*s,1+v*5.05),.7,.24,2,8)
        rail(s)
    # The front lifting yoke leaves 7 cm of free bore at the rail end.
    arc('steel',(62,0,1),8.49,7.03,1.88,16,0,39,141,.24)
    arc('brass',(62.58,0,1),8.68,8.01,.47,16,0,42,138)
    bead(62.09,9.25,'mint')
    arc('steel',(62,0,1),8.35,7.04,1.88,16,0,219,321,.24)
    # Rear feed sleeve.
    for j in range(4):
        x=18.32+j*2.01
        arc('black',(x,0,1.43),5.28-.27*j,4.09-.27*j,.72,20)
    for s in sides:
        wing('Sponson','jade',[(1.36,4.98),(5.67,6.25),(17.36,5.41),(20.13,3.91),(20.41,-.36),(17.75,-1.35),(6.91,-1.45),(2.31,1.84)],4.1,s,1.45)
        wing('Cartouche','brass',[(6.6,4.38),(15.51,4.3),(16.63,3.26),(6.2,3.61)],5.57,s,.17)
        dpad('Inventory','black',(11.63,s*5.64,1.31),X,mul(Y,s),11.06,3.32,.33,.43)
        for j in range(6):
            x=7.63+1.58*j
            tube('steel',(x,s*5.88,1.34),.61,.31,1,10)
            tube('mint' if j<3 else 'gun',(x,s*6.08,1.34),.41,.21,1,10)
        slot(18.62,5.56,2.36,.82,s)
    box('black',11.22,0,6.08,12.01,4.54,1.2,.34)
    for j in range(7):
        box('jade' if j!=1 else 'brass',6.61+j*1.49,0,6.64,.92,4.97,.68,.17)
    begin(n,'mag')
    # The rotary store feeds compressed cores into a solid refill sleeve.
    p=(12,0,-9.49)
    tube('gun',p,8.78,11.53,0,24)
    for j in range(12):
        a=j*30
        box('jade',*polar(p,8.75,a),10.71,1.04,3.54,.34,(0,0,-a),'Tablet')
        box('black',*polar(p,9.29,a),6.41,.15,1.7,rot=(0,0,-a))
        for k in [-1,1]:
            box('brass',*polar(p,9.35,a,k*2.76),.31,.16,1.74,rot=(0,0,-a))
    box('gun',12,0,-2.11,11.1,15.16,5.69,.61)
    for s in sides:
        x=12+5.89*s
        arc('steel',(x,0,-9.49),9.42,8.38,1.01,20,lip=.16)
        tube('black',(x,0,-9.49),8.48,.81,0,20)
        arc('jade',(x+s*.37,0,-9.49),7.72,5.41,.34,20)
        arc('brass',(x+s*.41,0,-9.49),4.62,4.01,.47,16)
        tube('steel',(x+s*.51,0,-9.49),2.81,.47,0,10)
        for j in range(10):
            a=36*j
            box('brass' if j%5 else 'black',*polar((x+s*.53,0,-9.49),6.65,a),.16,1.21,.54,rot=(0,0,-a))
        for j in range(4):box('brass',8.52+2.31*j,s*7.61,-2.79,1.11,.39,2.44,.16)
    ram()
    for s in sides:catch(s)
    weight()

PALETTE['pulse']=(255,52,115)
def build():
    library.clear()
    duet();hailstone();finish()
    library['hailstone_round']=[(label,'pulse' if mat=='mint' else mat,v,f) for label,mat,v,f in library['hailstone_round']]
def magazine(t,i=1):
    d=smooth(.16,.4,t)*(1-smooth(.46,.7,t));h=sin(pi*d)
    p=(-4*d-4*h,2*d+(3 if t<.43 else -4)*h,-32*d)
    if i==0:
        dip=smooth(0,.2,t)*(1-smooth(.7,1,t))
        q=radians(2*dip);r=radians(45*dip)
        p=add(p,mul((-sin(q),cos(q)*sin(r),1-cos(q)*cos(r)),max(0,32*d-6)))
    return p,(-20*d,(16 if t<.43 else -19)*h,5*d-14*h),d<.96
def locations(i,kick=0,t=0,full=True):
    n=RIGS[i]
    yield n+'_frame',A,A,1
    p,r,show=magazine(t,i)
    yield n+'_mag',p,r,1 if show else 0
    yield n+'_action',(-(4.2 if i else 3.8)*kick,0,0),A,1
    if i:
        for s in sides:
            q=42,s*7,1
            rot=(0,24*s*kick,0)
            yield n+('_pawl_l' if s<0 else '_pawl_r'),sub(q,spin(q,rot)),rot,1
        yield n+'_round',(49,0,1-11*kick),A,.53*(1-.68*smooth(.04,.48,kick)) if kick<.48 and full else 0
def serialized(tris):
    for c,a,b,d in tris:
        color=' '.join(str(i) for i in c)
        coords=' '.join(f'{v:.4f}'.rstrip('0').rstrip('.') if abs(v)>=.00005 else '0' for v in a+d+b)
        yield color+' '+coords+'\n'
@lru_cache(None)
def read(k):return list(deserialize(data(k,OUT)))
def assembled(i,kick=0,t=0,full=True):
    for k,p,r,s in locations(i,kick,t,full):
        if s:
            for c,a,b,d in read(k):
                yield (PALETTE['mint'] if c==PALETTE['pulse'] else c),*(add(p,spin(mul(v,s),r)) for v in (a,b,d))
def export():
    OUT.mkdir(parents=True,exist_ok=True);read.cache_clear()
    for name,parts in library.items():
        (OUT/(name+'.tri')).write_bytes(''.join(serialized((PALETTE[m],a,b,c) for m,a,b,c in triangles(parts))).encode())
        print(name,len(read(name)),len({m for m,*_ in read(name)}))
    for i,n in enumerate(RIGS):
        rows=list(serialized(assembled(i)))
        (OUT/(n+'_preview.tri')).write_bytes(''.join(rows).encode())
        print(n,len(rows),'active',sum(len(set(m for _,m,*_ in library[k])) for k,*_ in locations(i)),'sections')
if __name__=='__main__':build();export()

