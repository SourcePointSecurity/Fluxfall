"""Six folding instruments built around the game's measured hand and contact axis."""
from ArmatureTools import *

def shunt(d,begin):
    p,s,w=d.Pole,d.span,d.Width
    # Pressure canister, manifold and locking race stay in the hand.
    cone('shade',p-10,p-.6,2.6,w*.88,14)
    disk('shell',p-.75,w,1.6,16)
    for i in range(d.Work):
        a=360*i/d.Work
        beam('Hydraulic feed','band',polar((p-9,0,0),3.,a),polar((p-.7,0,0),w*.83,a),.48,.77,6)
        beam('Live line','signal',polar((p-6,0,0),4.6,a),polar((p-.8,0,0),w*.91,a),.15,.22,6)
    for j in range(3):
        begin(j)
        a=s*j*.284-2.3;b=s*(j+1)*.292
        r=w*(.86-j*.174)
        cone(('shell','blade','iron')[j],a,b,r*.93,r,14)
        disk('gold',b-.75,r*1.06,1.15)
        disk('signal',b-1.7,r*1.03,.46)
        for k in range(4+d.rank):
            phase=360*k/(4+d.rank)+j*23.
            beam('Pressure rail','band',polar((a+.4,0,0),r*.91,phase),polar((b-1.9,0,0),r*.95,phase),.4,.57)
        if j<2:continue
        cone('shell',s*.79,s-.83,r,w*(.73+.05*d.finish),8+d.finish)
        disk('blade',s-.65,w*.87,.96,8+d.finish)
        disk('signal',s-.13,w*.65,.23,12)
        disk('light',s-.08,w*.29,.16,9)
        for k in range(d.Work):
            a=360*k/d.Work
            p0=polar((s-1.,0,0),w*.79,a)
            beam('Pile tooth','gold',p0,add(p0,(.98,0.,0.)),.58,.21,6)

def harrow(d,begin):
    p,s,w=d.Pole,d.span,d.Width
    # Five pivots ride a common truss. The outer teeth fan away from the spine.
    box('shade',p-1.8,0,0,4.4,4.2,w*3.7,.41,label='Comb bridge')
    for side in SIDES:
        beam('Side brace','shell',(p-13,0,0),(p-2,0,side*w*1.65),1.72,1.15,8)
        beam('Gold fillet','gold',(p-12,-1.36,0),(p-2,-1.18,side*w*1.65),.33,.27,6)
    for j in range(5):
        f=(j-2)*.5
        sockets(p,2.1,1.54*w*f,1.94)
    for j in range(5):
        begin(j)
        f=(j-2)*.5;r=s*(1.-(.06+.012*d.finish)*abs(f))
        lobe('iron',0,0,0,1.85,3.9)
        leaf('blade',0,r,2.3,1.18,curve=f*2.,profile=(j+d.finish)%4,name='Rake tooth')
        for side in SIDES:
            path=[(.12*r,0.,1.22),(.4*r,f*1.31,1.41),(.66*r,f*1.63,.71),(.94*r,f*.45,.14)]
            ribbon('shell' if j%2==0 else 'shade',path,side*.93,.45,'Spine')
            ribbon('signal',[(x,z,r0*.21) for x,z,r0 in path],side*1.18,.16)
        for k in range(d.rank+1):
            x=r*(.55+k*.12)
            beam('Back tine','gold',(x,0,f*1.41),(x-2,0,f*1.41+(-2.45 if f<0 else 2.45)),.89,.14,6)
        disk('gold',2.,1.78,.67,9)
        disk('signal',2.6,1.67,.32,9)

def gaff(d,begin):
    p,s,w=d.Pole,d.span,d.Width
    cone('shade',p-8,p,2.37,3.34)
    for i in range(4):
        disk(('gold','band','signal','iron')[i],p-3.42+i*.9,3.38,.6,14)
    begin(0)
    shaft(-1.7,.65*s,d,1.88)
    leaf('blade',s*.49,s,3.46,1.41,profile=d.finish,name='Pilot point')
    for side in SIDES:
        ribbon('shell',[(.5*s,0,1.15),(.71*s,0,1.73),(.96*s,0,.16)],side*.98,.54)
        ribbon('signal',[(.5*s,0,.31),(.71*s,0,.41),(.89*s,0,.13)],side*1.27,.21)
    sockets(.67*s,2.01,0.,2.55)
    begin(1)
    # A forged hook traces an asymmetric return curve round the guide pin.
    path=[(-s*.54,-w*.89),(-s*.42,-w*1.35),(-s*.25,-w*1.52),(-s*.09,-w*1.38),
          (.04*s,-w*.87),(.08*s,-w*.29),(.06*s,0)]
    for j,(a,b) in enumerate(zip(path,path[1:])):
        beam('Forged hook','blade', (a[0],0,a[1]),(b[0],0,b[1]),.14 if not j else 2.23,2.35,9)
    for side in SIDES:
        streak('shell',[(x,side*1.87,z) for x,z in path[1:]],.71)
        streak('signal',[(x,side*2.51,z) for x,z in path[1:]],.19)
    for k in range(1+d.rank):
        x=-s*(.16+k*.107)
        beam('Reverse barb','gold',(x,0,-1.39*w),(x+1.15,0,-.86*w),1.07,.14,6)
    lobe('iron',0,0,0,2.33,3.98)
    begin(2)
    disk('shell',1.,4.3,3.8,12)
    disk('gold',3.,4.65,.52,12)
    disk('signal',3.44,4.38,.38,12)
    for k in range(d.Work):
        t=k*360/d.Work
        a=polar((.2,0,0),4.,t);b=polar((3.1,0,0),6.,t+16)
        beam('Locking vane','band',a,b,.95,.51,6)

def orrery(d,begin):
    p,s,w=d.Pole,d.span,d.Width
    cone('shell',p-9,p,2.51,3.38)
    for side in SIDES:
        beam('Balance bow','band',(p-9,0,0),(p-3,0,side*w*1.67),1.21,.98)
        beam('Balance bow','gold',(p-3,0,side*w*1.67),(p+2,0,side*w*1.53),.93,.31)
    begin(0)
    shaft(-1.2,s*.72,d,1.84)
    for j in range(2):
        arc('gold' if not j else 'shell',(.36*s,0.,0.),w*(2.1+j*.4),w*(1.94+j*.4),1.,26,1+j,0,360,.1,'Meridian')
    shell('shell',s*.79,w*.92,1.05)
    cone('blade',s*.77,s,w*.73,.081,10)
    disk('signal',s*.82,w*.91,.81,14)
    disk('gold',s*.84,w*.85,.48,14)
    for j in range(4):
        begin(j+1)
        x,z=((-1.4,w*2.66) if j<2 else (4.51,w*1.83))
        r=w*(.58 if j<2 else .46)
        if j<2:r*=1.+.035*d.finish
        disk('iron',x,2.75,1.52)
        beam('Tether','gold',(x,0.,0.),(x,.01,z),.67,.37,8)
        beam('Glow line','signal',(x,.53,0.),(x,.32,z),.21,.11,6)
        shell('shell' if j<2 else 'band',x,r,.94,12,7,'Satellite',z=z)
        arc('gold',(x,0,z),r*1.22,r*.87,.67,15,0,0,360,.09,'Equator')
        sockets(x,r*.95,z,r*.44)
        if d.rank:
            beam('Pole needle','blade',(x,0,z+.85*r),(x,0,z+1.7*r),.57,.13,6)

def rotor(d,begin):
    p,s,w=d.Pole,d.span,d.Width
    cone('shade',p-4,p,2.21,3.36)
    disk('gold',p,3.71,1.2)
    begin(0)
    shaft(0,s*.53,d,1.89)
    disk('shell',s*.45,4.46,4.1)
    disk('gold',s*.37,4.79,.72)
    disk('signal',s*.53,4.62,.49)
    cone('shell',s*.45,s*.83,4.72,2.53,12)
    cone('light',s*.81,s,2.73,.13,9)
    for k in range(d.Work):
        x=360.*k/d.Work
        beam('Spindle','signal',polar((s*.54,0.,0.),4.26,x),polar((s*.81,0.,0.),2.69,x+27),.27,.17,6)
    for j in range(3):
        begin(j+1)
        # Swept turbine blades are nine-sided solids, with the leading edge twisted in Y.
        u=w*(2.65+.06*d.finish)
        track=[(-2.7,3.2,1.43,1.5),(-1.8,.48*u,2.26,1.1),(.57,.82*u,3.09,0.),
               (3.2,.91*u,2.3,-1.6),(6.2,u,.156,-3.)]
        contour('blade',[(x,z,r,.82,y) for x,z,r,y in track],'Curved flight')
        for side in SIDES:
            ribbon('shell' if j!=1 else 'shade',[(x,z,r*.74,y) for x,z,r,y in track],side*.73,.41)
            ribbon('signal',[(x,z,r*.22,y) for x,z,r,y in track],side*.95,.11)
        for a,b in zip(track,track[1:]):
            beam('Spin vane','gold',(a[0],a[3],a[1]+a[2]*.7),(b[0],b[3],b[1]+b[2]*.7),.36,.27,6)
        sockets(-1.44,1.81,5.32,.97)
        lobe('gold',-.86,.56,4.22,1.91,3.2)
        box('signal',-.57,-1.,3.72,2.88,.41,.88,.09,label='Spin mark')

def reaper(d,begin):
    p,s,w=d.Pole,d.span,d.Width
    for i in range(3):
        disk(('gold','signal','shell')[i],p-i*1.51,3.29-i*.18,1.1)
    begin(0)
    shaft(-1.,s*.74,d,2.06,True)
    sockets(.62*s,3.11,0,3.04)
    leaf('blade',.62*s,s,2.57,1.22,profile=d.finish,name='Spike')
    disk('signal',.8*s,2.19,.53,11)
    for j in range(2):
        begin(j+1)
        # Unequal crescents fold toward the hand on recovery.
        h=w*((3.98+.126*d.finish) if j==0 else 1.74)
        a=-1. if j==0 else 1.
        span=s*(.68 if j==0 else .37)
        path=[(-1.,1.,.035),(-.64,.97,.44),(-.27,.86,.74),(-.04,.63,.87),(.05,.38,.72),(.08,0.,.59)]
        shape=[(x*span,z*h*a,r*w*.61) for x,z,r in path]
        contour('blade',[(x,z,r,1.19 if k else .2) for k,(x,z,r) in enumerate(shape)],'Concave cutting edge')
        for side in SIDES:
            ribbon('shade',[(x,z+a*.28*r,r*.67) for x,z,r in shape],side*.8,.74)
            ribbon('shell',[(x,z+a*.42*r,r*.38) for x,z,r in shape],side*1.12,.43)
            ribbon('signal',[(x,z+a*.11*r,r*.108) for x,z,r in shape[1:]],side*1.36,.12)
        for k in range(d.Work//2):
            t=.26+.4*k/max(1,d.Work//2-1)
            beam('Gilt rib','gold',(-span*t,-.08,a*h*.92),(-span*(t-.093),-.09,a*h*1.04),.74,.14,6)
        lobe('shell',0.,0.,0.,3.52,5.72 if not j else 5.24)
        sockets(0.,2.83,0.,2.24)

HEADS=(shunt,harrow,gaff,orrery,rotor,reaper)
