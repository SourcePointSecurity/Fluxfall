"""Twelve individually tooled hand-weapon mechanisms.

Each function adds the family upper to a fitted handle, then calls begin
exactly once per animated part to change to that part's local pivot.
"""
from ArmatureTools import *

def fan(d,begin):
    pole,span,W=d.Pole,d.span,d.Width
    axis=(pole,0.,0.)
    lobe('iron',*axis,3.34,5.22)
    sockets(pole,2.79,0.,3.01)
    for side in SIDES:
        arc('gold',(pole,side*2.34,0.),4.12,3.24,.63,18,1,-d.Arc-12,d.Arc+12,.1,'Fan race')
        arc('shell',(pole,side*2.34,0.),4.23,3.27,.87,14,1,132,228,.13,'Fan stop')
    mid=d.Links//2
    for j in range(d.Links):
        begin(j)
        f=(j-mid)/mid
        reach=span*(1.-(.085 if d.finish!=2 else .019)*abs(f))
        width=reach*sin(radians(d.Arc/mid*.55))
        # Each leaf can close independently without crossing its neighbours.
        # A small overlap forms an unbroken crescent when the pivot opens.
        idx=(j+d.finish)%3
        alpha=(.70,.79,.86,.76)[d.finish]
        m='shell' if j%2 else 'shade'
        rows=[(.13,.095),(.38,.40),(alpha,.85),(.88,.9),(.946,.74),(1.,.026)]
        body=[(reach*x,(.58 if idx==1 else -.53 if idx==0 else 0.)*sin(x*pi),width*w) for x,w in rows]
        ribbon(m,body,0.,.189,'Silk steel')
        ribbon('blade',[(reach*.785,0.,width*.78),(reach*.899,0.,width*.93),
                        (reach*.967,0.,width*(.81 if d.finish==2 else .51)),(reach,0.,.089)],0,.253,'Sharp fold')
        for side in SIDES:
            y=side*.133
            ribbon('gold',[(.69*reach,0.,width*.737),(.73*reach,0.,width*.775),(.76*reach,0.,width*.79)],y,.049,'Fold inlay')
            ribbon('band',[(.834*reach,0.,width*.72),(.88*reach,0.,width*.77),(.935*reach,0.,width*.31)],y,.047,'Lacquer crest')
            ribbon('signal',[(.79*reach,0.,.087),(.84*reach,0.,width*.34),(.886*reach,0.,.103)],side*.18,.04,'Lit leaf')
        beam('Metal rib','band',(.1,0.,0.),(.807*reach,0.,0.),.65,.181,8)
        beam('Thread','gold',(1.7,-.336,0.),(.764*reach,-.19,0.),.248,.091,5)
        for k in range(2+d.rank):
            frac=.39+.079*k
            s=1 if j%2 else -1
            ribbon('light' if k==1 else 'band',
                   [(frac*reach,s*.4,.066),((frac+.068)*reach,s*.32*width,.26),
                    ((frac+.091)*reach,s*.42*width,.045)],-.144,.065,'Engraved plume')
        if abs(f)>.99:
            for s in SIDES:
                beam('Cover rib','gold',(1.1,s*.32,0.),(reach*.87,s*.18,.0),.58,.16,8)
            for k in range(3+d.finish):
                x=reach*(.254+k*.049)
                tube('shell',(x,0.,0.),.67,.94,1,8,'Rib jewel')
                tube('signal',(x,-.5,0.),.331,.13,1,6,'Rib jewel')
        if d.finish==3:
            ribbon('gold',[(.53*reach,0.,.19),(.563*reach,0.,width*.52),(.615*reach,0.,.065)],-.209,.079,'Crest')

def shears(d,begin):
    x,W,S=d.Pole,d.Width,d.span
    # Both blade tangs pivot through a pair of nested marine-brass eyelets.
    lobe('shade',x,0.,0.,4.61,4.05)
    sockets(x,2.12,0.,4.17)
    for sign in SIDES:
        arc('shell',(x-8.21,1.83*sign,sign*4.83),5.23,3.61,1.21,20,1,0,360,.21,'Cutting eye')
        arc('gold',(x-8.21,2.44*sign,sign*4.83),4.79,4.27,.15,24,1)
        beam('Spur','band',(x-2.,1.83*sign,.0),(x-4.82,1.83*sign,4.73*sign),1.4,.88,8)
        tube('signal',(x-8.06,1.83*sign,sign*9.76),.61,1.48,1,8,'Finger jewel')
    for j,sign in enumerate((1,-1)):
        begin(j)
        def z(n):return n*sign
        def panel(m,pairs,y,width,label='Shear'):
            ribbon(m,[(u*S,z(v*W),r*W) for u,v,r in pairs],y,width,label)
        # Edge and blind spine are separate bevels. The inner rails meet at
        # Z zero, then travel past one another in two lateral planes.
        panel('shell',[(0.,.07,.51),(.22,.51,.64),(.44,.59,.58),
                    (.76,.42,.45),(.95,.16,.12),(1.,.04,.027)],0.,.865)
        panel('blade',[(.06,.01,.16),(.31,.13,.27),(.54,.175,.23),(.86,.111,.14),(1.,0.,.018)],0.,.99)
        panel('gold',[(.04,.51,.073),(.21,1.,.13),(.43,1.09,.078),
                      (.75,.799,.067),(.946,.22,.05)],0.,.981,'Gold spine')
        for side in SIDES:
            panel('shade',[(.08,.46,.159),(.25,.67,.311),(.51,.66,.204),(.814,.39,.03)],.49*side,.106)
            panel('signal',[(.15,.55,.043),(.31,.617,.091),(.71,.44,.025)],.56*side,.071)
            panel('light',[(.21,.057,.019),(.54,.11,.061),(.89,.063,.013)],.518*side,.061)
        for k in range(d.Work):
            u=.12+k*.058
            side=-1 if j==0 else 1
            box('gold' if k%2 else 'band',u*S,side*.614,z((.7+u*.29)*W),.63,.197,.81,.061,
                (0.,-28.*sign,0.),'Seam gauge')
        if d.finish in (1,3):
            for k in range(4+d.rank):
                u=.215+k*.084
                panel('light',[(u,.954,.142),(u+.069,.982,.104),(u+.105,1.27,.014)],0.,.31,'Toothed back')

def auger(d,begin):
    x,W,S=d.Pole,d.Width,d.span
    disk('iron',x-6.,W*.69,15.,12,'Drive motor')
    cone('shade',x-14.,x-11.,W*.35,W*.9)
    disk('gold',x-12.17,W*.81,.53)
    for k in range(6):
        t=60.*k
        beam('Drive key','shell',polar((x-10.,0.,0.),W*.75,t),polar((x-3.,0.,0.),W*.69,t),.94,.82,7)
    begin(0)
    cone('iron',-4.,S*.69,W*.69,W*.37)
    cone('blade',S*.67,S,W*.38,.095,12,'Pilot bit')
    for side in (0.,180.):
        turns=1.98+d.rank*.22+d.finish*.104
        # The wide root carries torsion. A bright, thinner leading edge
        # follows the exact pitch, falling toward the sharpened tip.
        mill('shell',(1.2,0.,0.),S*.834,W*.89,W*.37,turns,side,.86,(W*.386,W*.216),64)
        mill('blade',(1.2,0.,0.),S*.834,W*1.245,W*.567,turns,side,.66,.312,64)
        mill('gold',(.72,0.,0.),S*.834,W*1.151,W*.486,turns,side,.892,.174,64)
        mill('signal',(1.35,0.,0.),S*.82,W*.675,W*.29,turns,side+84.,.198,.114,52)
        for j in range(d.rank+1):
            a=side+32*j
            beam('Flute','light',polar((S*.74,0.,0.),W*.29,a),polar((S*.978,0.,0.),.13,a+65.),.289,.061,6)
    begin(1)
    disk('shade',0.,W*1.17,4.47)
    disk('gold',2.21,W*1.19,.51)
    disk('band',-2.12,W*1.31,.78)
    disk('signal',-1.37,W*1.22,.58)
    for j in range(d.Work):
        theta=360*j/d.Work
        p=polar((.61,0.,0.),W*1.235,theta)
        box('shell',*p,2.92,W*.267,W*.324,.151,(0.,0.,-theta),'Ring gear')
        box('gold',*polar((.74,0.,0.),W*1.368,theta),1.72,.17,.84,.047,(0.,0.,-theta),'Setting mark')
    begin(2)
    disk('shell',0.,W*.93,3.63)
    arc('gold',(0,0,0),W*1.17,W*.92,2.97,20,0,0,360,.21)
    for angle in range(0,360,45):
        arc('signal' if angle%90==0 else 'blade',(0.,0.,0.),W*1.236,W*1.16,1.63,4,0,angle+2.,angle+22.,.12)
HEADS=[fan,shears,auger]

def flail(d,begin):
    x,W,S=d.Pole,d.Width,d.span
    n=d.Links-1
    spacing=(S-W)/n
    # Leather-bound socket at the shoulder, with a broad lantern hook.
    disk('shade',x-5.,3.4,7.4,12)
    for i,r in enumerate((3.63,3.85,3.78,4.03)):
        disk(('gold','band','signal','blade')[i],x-7.1+i*1.71,r,.46,12)
    arc('shell',(x-1.,0.,0.),3.65,1.92,2.15,18,2,0,360,.22,'Hook')
    for j in range(n):
        begin(j)
        a=spacing*.623
        b=spacing*.255+.45
        r=.514+d.rank*.061
        # Elliptical interlocking links. Alternate links rotate by ninety
        # degrees about X. Their pin spacing stays constant during a swing.
        def oval(m,side,thickness,depth):
            c=spacing*.5
            # Continuous ring, with the hole left clear.
            arc(m,(0.,0.,0.),1.,1.-thickness,depth,22,1,0,360,.053,'Drop-forged link')
            import AuroraForge as G
            name,mat,p,f=G.active[-1]
            G.active[-1]=(name,mat,[(c+u*a,side+y,v*b) for u,y,v in p],f)
        oval('iron',0.,.43,2.*r)
        for side in SIDES:
            oval('band' if j%2 else 'gold',side*r,.18,.135)
            p=(spacing*.5,0.,side*b*.79)
            tube('shell',p,r*1.67,1.31,1,8,'Collar')
            tube('signal',(p[0],-.72,p[2]),r*.82,.176,1,6,'Witness')
    begin(n)
    shell('iron',0.,W*.76,.995,20,12,'Ballast')
    for k in range(3):
        disk('shell',W*.25*(k-1),W*(.812-.054*abs(k-1)),W*.249,20)
    for s in SIDES:
        disk('gold',s*W*.133,W*.837,W*.043,20)
        disk('signal',s*W*.37,W*.712,W*.056,20)
        disk('shade',s*W*.501,W*.647,W*.168,16)
    for row in (-1,0,1):
        for j in range(d.Work):
            angle=360.*(j+(.5 if row else 0.))/d.Work
            z=.434*row
            origin=polar((z*W,0.,0.),W*(.737 if not row else .61),angle)
            crown=mul(origin,1.18)
            tip=mul(origin,(1.42 if row else 1.52)+.043*d.rank)
            beam('Beak root','gold',origin,crown,W*.154,W*.138,6)
            beam('Ballast spike','blade',crown,tip,W*.142,W*.018,6)
    cone('gold',W*.59,W*.79,W*.39,W*.267,10)
    cone('blade',W*.76,W,W*.278,.23,9,'Forward point')
    disk('signal',W*.789,W*.266,.289,9)
    disk('gold',-W*.737,W*.37,.92,14)

def tonfa(d,begin):
    x,S,W=d.Pole,d.span,d.Width
    tube('iron',(x,-1.86,0.),3.12,4.88,1,14,'Knuckle pivot')
    pin(x,.62,0.,3.36)
    pin(x,-7.21,0.,3.33,1,-1)
    arc('gold',(x,-6.78,0.),4.33,3.36,.64,18,1,0,360,.094,'Elbow clutch')
    for k in range(3):
        arc('signal',(x,-7.11,.0),4.061,3.66,.23,4,1,k*120+9,k*120+81,.051,'Spindle index')
    begin(0)
    disk('iron',.36*S,2.13,S*.86,12,'Recoil spring housing')
    station('shell',[(-3.,0.,0.,4.33,5.21,.74),(0.,0.,0.,4.6,5.95,.79),
                     (S*.59,0.,0.,4.42,4.93,.59),(S*.76,0.,0.,4.26,4.43,.6)],'Turn block')
    for side in SIDES:
        ribbon('shade',[(1.9,.1,1.419),(.38*S,.0,1.873),(.69*S,.18,1.28)],2.23*side,.31,'Black inlay')
        ribbon('gold',[(1.9,1.78,.26),(.43*S,1.68,.166),(.68*S,1.51,.093)],2.35*side,.29,'Hammer rail')
    notches(6.,2.49,-.32,d.Work,1.28,-24.,1.83,.771)
    for j in (0,1,2):
        disk('signal' if j==1 else 'gold',S*.693+j*.957,2.86,.347,12,'Bolt ring')
    begin(1)
    cone('blade',-11.,-1.,1.8,1.98,12)
    station('shell',[(-6.,0.,0.,4.32,5.41,.77),(-3.9,1.57,0.,8.67,6.9,1.35),
                     (-1.13,1.57,0.,8.37,6.62,.99)],'Contact block')
    for j in range(3):
        box(('gold','iron','light')[j],-1.39+.54*j,1.57,.0,.61,8.11-.67*j,6.31-.61*j,.23,label='Impact pad')
    for j in range(3+d.rank):
        box('shade',-.023,-.64+j*1.15,0.,.13,.43,3.71,.041,label='Face flute')
    for side in SIDES:pin(-3.51,1.57+4.3*side,.0,1.043,1,side)
    begin(2)
    disk('iron',2.1,2.23,4.29,12)
    cone('shell',-.53,1.96,1.81,2.64,12)
    disk('gold',1.6,2.72,.43,12)
    disk('signal',1.038,2.533,.367,12)
    disk('blade',-.56,1.81,.28,10)

def saw(d,begin):
    x,W=d.Pole,d.span
    # Shrouded arc fixed to the hand. Each of two cutters travels beneath it.
    tube('iron',(x,0.,0.),W*.34,5.41,1,18,'Drive spindle')
    sockets(x,2.816,0.,W*.318)
    for side in SIDES:
        arc('shade',(x,side*2.54,0.),W*.945,W*.813,.89,16,1,124,237,.176,'Fixed guard')
        arc('gold',(x,side*3.03,0.),W*.933,W*.86,.17,16,1,137,228)
        for t in (147,216):
            startp=polar((x,side*2.45,.0),W*.19,t,0,1)
            end=polar((x,side*2.45,.0),W*.925,t,0,1)
            beam('Fixed guard rib','shell',startp,end,.95,.71,8)
            beam('Lit guard rib','signal',add(startp,(0.,side*.665,0.)),add(end,(0.,side*.674,0.)),.236,.129,6)
    for j,side in enumerate(SIDES):
        begin(j)
        rot=lambda r,a:(r*cos(radians(a)),r*sin(radians(a)))
        arm=d.Work-j*3
        ring=W*(1.-j*.09)
        arc('shell',(0,0,0),ring*.834,ring*.596,1.04,arm*2,1,0,360,.148,'Toothed rim')
        arc('iron',(0,0,0),ring*.443,ring*.189,1.47,22,1,0,360,.123,'Ball race')
        for face in SIDES:
            arc('gold',(0,.579*face,0),ring*.796,ring*.733,.18,arm*2,1)
            arc('signal',(0,.628*face,0),ring*.667,ring*.619,.14,arm*2,1)
        for k in range(5+d.rank):
            a=k*360/(5+d.rank)
            p=polar((0.,0.,0.),ring*.37,a,0.,1)
            q=polar((0.,0.,0.),ring*.675,a+22.*side,0.,1)
            beam('Curved spoke','band',p,q,1.43,1.07,8)
            beam('Spoke vane','gold',add(p,(0,.78*side,0.)),add(q,(0,.77*side,0.)),.46,.332,6)
            tube('shade',q,.613,1.91,1,8,'Dial pin')
        for k in range(arm):
            a=k*360./arm
            step=360./arm*side
            radius=ring*(1.-(.074 if k%2 and d.finish==1 else 0.))
            teeth=[rot(ring*.78,a-step*.76),rot(radius*.928,a-step*.41),rot(radius,a),
                   rot(ring*.813,a-step*.04)]
            extrusion('blade',teeth,0.,.773,1,.994,'Carbide tooth')
            bevel=[rot(ring*.824,a-step*.62),rot(radius*.929,a-step*.412),rot(radius,a),rot(ring*.87,a-step*.37)]
            extrusion('light',bevel,.448*side,.138,1,1,'Bright edge')
            if k%2==0:
                point=polar((0.,0.,0.),ring*.736,a,.67*side,1)
                tube('shade',point,.47,.307,1,7,'Pawl')
HEADS.extend((flail,tonfa,saw))

def trident(d,begin):
    x,W,S=d.Pole,d.Width,d.span
    # A wire-wound ferrule supports the extension tube and two splayed
    # auxiliary tines. The exact centre point remains on the camera line.
    cone('shade',x-18.,x-10.,2.22,3.6)
    disk('gold',x-16.1,2.88,.42)
    disk('band',x-11.5,3.62,.72)
    for side in SIDES:
        beam('Prong support','shell',(x-8.91,0.,0.),(x-3.4,0.,side*3.8),2.63,1.75,9)
        sockets(x-4.02,1.702,3.57*side,1.48)
        arc('gold',(x-7.,0.,3.43*side),2.51,1.93,1.39,12,1,42 if side>0 else 200,147 if side>0 else 328,.08,'Lash loop')
    begin(0)
    disk('blade',-7.,1.367,22.,14,'Telescoping ram')
    cone('shell',-.16,7.11,2.56,2.21)
    for j in range(3):disk(('gold','signal','band')[j],.42+j*1.3,2.73-.084*j,.58)
    leaf('blade',3.1,S,W*.834,1.42,profile=d.finish,name='Central tine')
    leaf('shell',4.4,S-5.,W*.417,1.54,profile=d.finish,name='Guide face')
    leaf('signal',5.,S-7.18,W*.139,1.61,profile=d.finish,name='Live point')
    for side in SIDES:
        beam('Pilot groove','gold',(5.46,side*1.31,0.),(S*.72,side*.84,0.),.395,.132,5)
    for j,sign in enumerate((1,-1),1):
        begin(j)
        span=S*(.918 if d.finish!=1 else 1.017)
        dome=W*.642
        lobe('iron',0.,0.,0.,1.84,2.88)
        ribbon('shell',[(-1.,0.,1.23),(.23*span,sign*2.37,2.02),(.49*span,sign*2.75,1.68),
                   (.65*span,sign*1.96,1.22),(.93*span,.54*sign,.3)],0.,2.11,'Side tine')
        leaf('blade',span*.46,span,dome,1.337,z=.99*sign,curve=.74,sign=sign,profile=d.finish,name='Harpoon')
        for k in range(1+d.rank):
            f=.462+.147*k
            b=(f*span,0.,1.903*sign)
            beam('Return barb','gold',b,add(b,(-3.2,0.,-3.93*sign)),1.07,.12,6)
        for side in SIDES:
            ribbon('band',[(.32,.17*sign,.414),(.21*span,sign*2.18,.61),(.44*span,sign*2.93,.39),
                           (.69*span,sign*1.97,.232)],side*1.064,.166)
            ribbon('signal',[(.13*span,sign*1.33,.245),(.22*span,sign*2.36,.29),
                             (.446*span,sign*2.93,.104)],side*1.166,.103)
        if d.finish==3:
            for side in SIDES:pin(.35*span,1.03*side,2.58*sign,1.06,1,side)
    begin(3)
    disk('iron',0.,3.827,5.61,14)
    for k in range(3):disk(('gold','shell','signal')[k],-2.22+1.48*k,4.08,.71,16)
    for k in range(d.Work):
        angle=360*k/d.Work
        beam('Sliding clutch','band',polar((-2.5,0.,0.),4.,angle),
             polar((2.74,0.,0.),4.2,angle+18.),.39,.586,7)

def claw(d,begin):
    x,W,S=d.Pole,d.Width,d.span
    # Palm socket carried on three independent double hinges.
    station('shell',[(9.18,0.,0.,4.52,4.42,.91),(10.8,0.,0.,10.32,6.25,1.24),
                     (x-.31,0.,0.,14.01,6.97,1.08)],'Claw bridge')
    tube('gold',(x-.31,.0,.0),1.15,15.41,1,12,'Main axle')
    sockets(x-.31,7.8,0.,1.71)
    for k in range(3):
        y=(k-1)*4.72
        box('shade',x-1.03,y,2.71,2.02,3.79,1.66,.39,(11,0,0),'Index well')
        box('gold',x-1.06,y,3.48,1.46,3.21,.36,.14,(11,0,0),'Index rim')
        box('signal',x-1.03,y,3.73,.85,1.9,.19,.077,(11,0,0),'Index lamp')
    length=S*.49
    for k in range(3):
        y=(k-1)
        begin(k)
        # First phalanx. The hinge centres coincide with the source sockets
        # at every frame, including the compressed first contact.
        lobe('iron',.0,0.,0.,2.19,3.84)
        station('shade',[(0.,0.,0.,3.88,3.76,.673),(length*.31,0.,.25,4.03,4.76,.746),
                         (length-.46,0.,0.,3.81,3.52,.63)],'Proximal link')
        for side in SIDES:
            ribbon('shell',[(.32,.0,1.21),(.35*length,.27,1.98),(.92*length,-.21,.94)],1.92*side,.29,'Link cap')
            ribbon('signal',[(1.16,.0,.25),(.35*length,.27,.44),(.83*length,-.11,.117)],2.108*side,.17,'Clutch trace')
        for j in range(2+d.rank):
            box('gold' if j==0 else 'band',length*.261+j*1.06,.0,2.274,.74,3.48,.438,.152,(-4,0,0),'Carpal stop')
        lobe('iron',length,0.,0.,1.76,4.12)
        sockets(length,2.043,0.,1.32)
        begin(k+3)
        end=(S-length)*(1.-.082*abs(y))
        leaf('blade',-.27,end,2.165,1.559,curve=2.28,profile=d.finish,name='Curved talon')
        leaf('shell',-.16,end*.844,1.192,1.698,curve=2.59,profile=d.finish,name='Claw spine')
        for side in SIDES:
            streak('gold',[(.68,side*1.55,.76),(.37*end,side*1.57,2.28),(.62*end,side*1.148,2.36),
                           (.76*end,side*.83,1.84)],.275)
            streak('signal',[(end*.11,side*1.7,1.14),(end*.37,side*1.74,2.37),(.56*end,side*1.29,2.696)],.149)
        if d.finish in (2,3):
            beam('Heel hook','gold',(.27*end,.0,.57),(.07*end,.0,-2.36),.691,.117,7)

def bell(d,begin):
    x,W,S=d.Pole,d.Width,d.span
    # Hollow tulip shell with a free central clapper and opposed hammers.
    cone('shade',x-9.,x-1.,2.51,W*.54)
    disk('band',x-7.51,W*.375,.97)
    disk('gold',x-6.18,W*.422,.36)
    for sign in SIDES:
        beam('Yoke','shell',(x-6.03,.0,sign*1.61),(x+1.,0.,sign*W*.76),1.67,1.19,8)
        beam('Yoke pin','gold',(x+1.,-1.8,sign*W*.76),(x+1.,1.8,sign*W*.76),.92,.92,8)
        sockets(x+.88,1.8,W*.76*sign,1.79)
    begin(0)
    # Build the wall as a closed revolution of the inner and outer profile.
    # Every face has an opposing edge. The mouth stays completely open.
    import AuroraForge as G
    profile=[(-.024,.195),(-.029,.421),(.043,.561),(.14,.638),
             (.31,.703),(.45,.743),(.62,.815),(.69,.916),(.75,1.04),
             (.793,1.072),(.834,1.046),(.834,.934),(.783,.91),(.688,.82),
             (.556,.701),(.311,.589),(.135,.461),(.105,.213)]
    width=24+d.finish*2;h=len(profile)
    pts=[polar((a*S,.0,.0),r*W,i*360./width) for i in range(width) for a,r in profile]
    polys=[(i*h+j,((i+1)%width)*h+j,((i+1)%width)*h+(j+1)%h,i*h+(j+1)%h)
           for i in range(width) for j in range(h)]
    vol=sum(dot(pts[f[0]],cross(pts[f[j]],pts[f[j+1]])) for f in polys for j in (1,2))
    G.active.append(('Cast bell','shell',pts,[f if vol>0 else f[::-1] for f in polys]))
    for t,r,w,m in ((.171,.72,.073,'gold'),(.233,.718,.037,'signal'),(.496,.812,.073,'band'),
                    (.574,.839,.026,'signal'),(.782,1.106,.082,'gold')):
        arc(m,(t*S,0.,0.),W*r,W*(r-.112),S*w,28,0,0,360,.093,'Turned detail')
    for k in range(d.Work):
        a=360*k/d.Work
        p=polar((S*.26,0.,0.),W*.676,a)
        e=polar((S*.715,0.,0.),W*.975,a+11.)
        beam('Chased fillet','band',p,e,.53,.277,7)
        b=polar((S*.31,0.,0.),W*.707,a+180./d.Work)
        c=polar((S*.453,0.,0.),W*.753,a+180./d.Work)
        beam('Enamel slit','shade',b,c,.778,.673,8)
        beam('Lamp','signal',add(b,mul((0.,b[1],b[2]),.088)),add(c,mul((0.,c[1],c[2]),.088)),.262,.181,5)
    begin(1)
    cone('iron',-.71,S*.882,1.11,1.35,12,'Clapper stem')
    r=S*.109
    shell('gold',S-r,r,1.,14,9,'Clapper ball')
    disk('signal',S-r,r*1.021,.513,14)
    disk('band',S-r*.71,r*.992,.567,14)
    for k,sign in enumerate(SIDES,2):
        sign=-sign
        begin(k)
        r=W*.256
        p=lambda t,h:(t*S,0.,h*W*sign)
        for a,b in (((.0,.0),(.31,.298)),((.31,.298),(.671,.524))):
            beam('Striker lever','shade',p(*a),p(*b),.95,.84,8)
            beam('Striker inlay','gold',add(p(*a),(0.,-.84,.0)),add(p(*b),(0.,-.74,.0)),.23,.19,6)
        lobe('gold',*p(.673,.523),r,3.29)
        sockets(.673*S,1.688,.523*W*sign,r*.892)
        arc('signal',p(.68,.524),r*1.023,r*.72,.674,14,1)
HEADS.extend((trident,claw,bell))

def pick(d,begin):
    x,W,S=d.Pole,d.Width,d.span
    # The shaft forks at a shock mount. The forward spike and the two
    # splitting picks are three separately sprung castings.
    rad=W*.72
    cone('shade',x-12.,x-4.,2.63,rad)
    for j in range(4):
        r=3.12+j*(rad-2.64)*.235
        disk(('gold','signal','band','shell')[j],x-11.18+j*1.61,r,.86)
    station('iron',[(x-5.12,0.,0.,W*1.27,9.78,1.65),
                     (x-.84,0.,0.,W*1.29,14.2,1.5),(x+.77,0.,0.,W*1.221,13.33,1.48)],'Forged cheeks')
    for side in SIDES:
        sockets(x,W*.644,3.31*side,2.38)
    notches(x-4.62,W*.665,0.,4,.917,29.,1.31,.51)
    begin(0)
    disk('blade',-.38*S,1.78,.947*S,12,'Breaker shaft')
    leaf('shell',-1.74,S,W*.541,2.54,profile=d.finish,name='Meteor beak')
    leaf('blade',S*.161,S,W*.407,2.76,profile=d.finish,name='Flint edge')
    for side in SIDES:
        ribbon('gold',[(.117*S,.0,.31),(.272*S,.0,.669),(.674*S,.0,.16)],
               2.43*side,.21,'Beak inlay')
        ribbon('signal',[(.135*S,.0,.11),(.292*S,.0,.232),(.45*S,.0,.06)],
               2.56*side,.15,'Charged inlay')
    for k,sgn in ((1,1.),(2,-1.)):
        begin(k)
        span=S*(.91 if k==1 else .96)
        bulge=(.32+.09*d.finish)*W*sgn
        rows=[(-.38,0.,2.92,2.84),(.27*span,.71*bulge,W*.537,2.94),
              (.52*span,bulge,W*.43,2.23),(.71*span,bulge*.67,W*.289,1.57),
              (.89*span,bulge*.12,1.19,.76),(span,-bulge*.294,.19,.22)]
        contour('shell',rows,'Splitting pick')
        for side in SIDES:
            ribbon('blade',[(a,b+c*.681*sgn,c*.386,side*q*.4) for a,b,c,q in rows],0.,.49,'Cut face')
            ribbon('band',[(a,b,c*.31,side*q*.99) for a,b,c,q in rows],0.,.16,'Spine channel')
            ribbon('signal',[(a,b,c*.108,side*q*1.05) for a,b,c,q in rows[1:4]],0.,.145,'Mineral vein')
            for j in range(d.rank+2):
                p=rows[1+j%2]
                tube('gold',(p[0]+.83*(j//2),p[3]*side,p[1]),.39,.38,1,6,'Steel stud')
        beam('Shard','gold',(span*.27,0.,bulge),(span*.351,0.,bulge+sgn*(4.12+d.rank*.93)),1.33,.17,7)
        if d.finish in (1,3):
            beam('Shard','blade',(span*.52,0.,bulge*.83),(span*.616,0.,bulge+sgn*4.62),1.43,.21,6)

def vise(d,begin):
    x,W,S=d.Pole,d.Width,d.span
    # The polished guides stay fixed. A worm moves the two complete jaws
    # toward one another in equal and opposite displacements.
    reach=W*.8+d.Stroke
    box('iron',x-5.1,0.,0.,6.74,5.91,7.72,1.17,label='Jaw saddle')
    for sign in SIDES:
        tube('blade',(x-1.82,sign*2.79,0.),.89,2.*(reach+1.04),2,10,'Piston rail')
        for z in SIDES:
            tube('gold',(x-1.82,sign*2.79,z*reach),1.17,1.24,2,10,'Travel stop')
            tube('signal',(x-1.82,sign*2.79,z*(reach+.554)),.764,.33,2,8,'Limit lamp')
    for k,sgn in ((0,1.),(1,-1.)):
        begin(k)
        def bar(m,rows,y,h,label):
            ribbon(m,[(a,b*sgn,c) for a,b,c in rows],y,h,label)
        guide=[(-4.13,W*.583,2.11),(-2.53,W*.659,3.21),(1.46,W*.794,3.14),
               (.62*S,W*.924,3.61),(.813*S,W*.792,3.62),(.96*S,W*.54,2.16)]
        bar('shell',guide,0.,5.37,'Moving jaw')
        for side in SIDES:
            bar('band',[(a,b+.15,c*.74) for a,b,c in guide],side*2.697,.277,'Jaw inlay')
            bar('gold',[(a,b+c*.376,c*.149) for a,b,c in guide],side*2.86,.161,'Raised bead')
            bar('signal',[(a,b-.24,c*.134) for a,b,c in guide[1:-1]],side*2.883,.222,'Power vane')
            pin(.687*S,side*2.81,W*.919*sgn,1.81,1,side)
        bar('iron',[(S*.735,W*.553,2.1),(S*.871,W*.344,W*.333),
                    (S*.979,W*.32,W*.32)],0.,6.06,'Compression pad')
        bar('blade',[(.88*S,W*.192,W*.181),(.976*S,W*.286,W*.286),(S,W*.162,W*.162)],
            0.,5.51,'Pearl edge')
        for j in range(d.Work):
            a=S*(.081+.615*j/d.Work)
            z=(.449+.127*j/d.Work)*W
            beam('Clutch tooth','gold' if j%3==0 else 'blade',(a,0.,z*sgn),
                 (a-.49,0.,(z-2.13)*sgn),.93,.162,6)
    begin(2)
    tube('shade',(0.,0.,0.),1.89,reach*2.16,2,14,'Lead screw')
    for k in range(8):
        z=reach*((k+.5)/4.-1.)
        tube('gold' if k%2 else 'band',(0.,0.,z),2.017,.923,2,10,'Screw thread')
    for side in SIDES:
        tube('shell',(0.,0.,reach*side),2.64,2.4,2,8,'Socket')
        tube('signal',(0.,0.,(reach+1.29)*side),2.172,.566,2,10,'Worm witness')
        tube('iron',(0.,0.,(reach+1.81)*side),1.865,.722,2,6,'Cap')

def rapier(d,begin):
    x,W,S=d.Pole,d.Width,d.span
    # A light telescopic foil guarded by a working three-axis compass.
    for k in range(3):
        disk(('gold','shell','signal')[k],x-8.14+k*.723,2.81-k*.069,.535,12)
    disk('iron',x-.64,2.99,4.73)
    cone('gold',x-.134,x+2.53,3.34,1.67,14)
    for side in SIDES:
        a=(x-1.25,.0,W*side)
        b=(x-7.,0.,1.79*side)
        beam('Compass post','band',b,a,.96,.73,7)
        sockets(x-1.25,.713,W*side,1.22)
    begin(0)
    cone('blade',0.,S,1.61,.137,6,'Tempered foil')
    for k in range(4):
        theta=90.*k
        startp=polar((S*.095,0.,0.),1.426,theta)
        end=polar((S*.816,0.,0.),.369,theta+18.)
        beam('Live fuller','signal' if k%2 else 'gold',startp,end,.274,.096,5)
    leaf('shell',.3,S*.32,2.37,1.43,profile=d.finish,name='Ricasso')
    for k in range(4):
        disk(('shell','gold','signal','gold')[k],4.+k*1.27,2.53-k*.12,.58,12)
    cone('light',S*.87,S,.43,.082,6,'Point')
    for k,axis in ((1,0),(2,1),(3,2)):
        begin(k)
        radius=W*(1.202 if k==1 else .896 if k==2 else .636)
        inside=radius*(.808 if k<3 else .747)
        arc('shell',(0.,0.,0.),radius,inside,1.437,30,axis,0,360,.204,'Compass gimbal')
        for side in SIDES:
            p=mul((X,Y,Z)[axis],side*.73)
            arc('gold',p,radius*.966,radius*.897,.217,28,axis)
        for j in range(4):
            t=90.*j
            p=polar((0.,0.,0.),radius*.907,t,0.,axis)
            q=polar((0.,0.,0.),radius*1.263,t,0.,axis)
            beam('Cardinal point','blade',p,q,.828,.102,6)
            arc('signal',(0.,0.,0.),radius*1.032,radius*.982,.792,6,axis,t+12.,t+56.)
        if k==1:
            for j in range(4+d.rank*2):
                t=j*360./(4+d.rank*2)+21.
                p=polar((0.,0.,0.),radius*.945,t,.91,axis)
                tube('band',p,.457,.752,axis,6,'Compass pin')
HEADS.extend((pick,vise,rapier))
