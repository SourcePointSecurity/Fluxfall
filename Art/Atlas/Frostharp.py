"""Frostharp. Three cable-linked helical wind towers and a cliffside funitel."""
from Sculpt import *
import random
name='Frostharp'
title='Frostharp · crest turbines'
lamps=('FEE098','76F7EE')
palette={
    'slate':('243C5C','slate'),'iron':('3B506C','metal'),'steel':('75889C','metal'),
    'carbon':('15293F','slate'),'haze':('6389AC','slate'),'glacier':('2981B1','ice'),
    'rifle':('315376','slate'),'blue':('277498','ice'),'opal':('60BCC6','ice'),
    'rind':('B2E3E8','ice'),'sea':('488CB1','ice'),'face':('75B1D1','ice'),
    'cap':('EFF6F6','snow'),'lip':('CCE6EF','snow'),'firn':('AECEDF','snow'),
    'edge':('83D6D9','ice'),'deep':('2F648A','ice'),'cold':('5584AA','ice'),
    'white':('EBE5D0','paint'),'arctic':('CCDADC','paint'),'tape':('F1A541','paint'),
    'orange':('E4632D','paint'),'fire':('B23729','paint'),'trim':('D89957','metal'),
    'glass':('173851','glass'),'lens':('408899','glass'),'mooring':('24516C','paint'),
    'black':('142337','metal'),'turquoise':('16858C','paint'),'surf':('5BD6CB','paint'),
    'aquamarine':('36B9BB','paint'),'ultra':('224967','metal')
}
# x, y, rotor centre, half-height and radius. The cable is on the viewer side.
crowns=[(33.,-77.,144.,21.,16.4),(44.,0.,162.,27.2,21.4),(25.,87.,145.,21.7,17.1)]
def make():
    g=Hull('frostharp',palette);rng=random.Random(623)
    cliff(g,rng)
    for t in crowns:pylon(g,*t)
    line(g)
    parts=[g]
    for i,(_,_,_,h,r) in enumerate(crowns):
        obj=Hull('frostharp_'+('west','summit','east')[i],palette)
        rotor(obj,h,r,i)
        parts.append(obj)
    car=Hull('frostharp_lift',palette)
    gondola(car)
    parts.append(car)
    return parts,polar()

def cliff(g,rng):
    # A stepped central icefall, with natural laminated pressure fractures.
    sections=[]
    for j in range(35):
        y=(j-17)*11.7
        edge=abs(y)/199.
        height=97.-24.*edge+8.2*sin(y*.089)+3.8*cos(y*.19)
        r=75.-edge*24.+6.8*cos(.137*y)
        points=[(-62.,-28.),(r+16.,-23.),(r+20.,12.),(r+14.,height*.57),
                (r+8.,height*.64),(r+8.,height*.88),(r+4.,height*.95),
                (r+.2,height),(.3,height+7.7),(-39.,height+16.),(-77.,35.)]
        sections.append([(x+rng.uniform(-2.,2.),y+rng.uniform(-.8,.8),z+rng.uniform(-2.,2.)) for x,z in points])
    def strat(i,k):
        if i<0 or i==34:return 'cold'
        if k in (6,7,8):return rng.choice(('cap','lip','cap'))
        if k==5:return rng.choice(('edge','firn','lip','rind'))
        if k in (3,4):return rng.choice(('deep','blue','opal','sea','face'))
        return rng.choice(('slate','iron','haze','rifle'))
    g.loft(strat,sections)
    def pinnacle(x,y,w,base,h,n,bright):
        a=rng.uniform(-1.,1.)
        rows=[]
        head=[rng.uniform(.84,1.16) for _ in range(n)]
        for t,scale,lip in [(0.,1.,0.),(.52,.91,0.),(.84,.58,0.),(.89,.64,.2),(1.,.24,.9)]:
            ring=[]
            for k in range(n):
                angle=tau*k/n+a
                u=w*scale*head[k]
                ring.append((x+1.45*u*cos(angle)-w*t*.42,y+u*sin(angle)+.14*w*t,
                             base+h*(t+.072*sin(angle+2.1*a)*(.18+lip))))
            rows.append(ring)
        def shard(i,k):
            if i==4:return 'cap'
            if i==3:return rng.choice(('lip','firn','cap'))
            if i==2:return rng.choice(('edge','rind','opal','lip') if bright else ('glacier','sea','face','cold'))
            if bright:return rng.choice(('sea','glacier','opal','blue','edge'))
            return rng.choice(('iron','rifle','cold','haze','deep','slate'))
        g.loft(shard,rows)
    # Rear cirques frame the swept rotors without filling the skyline.
    for j in range(14):
        y=-185.+28.4*j
        z=121.+57.*(abs(y)/190.)**2+22.*cos(j*2.11+.4)
        pinnacle(rng.uniform(-61.,-27.),y,rng.uniform(25.,39.),-18.,z+18.,7,False)
    for j in range(24):
        y=-179.+j*15.45+rng.uniform(-2.,2.)
        x=79.-.09*abs(y)+rng.uniform(1.,9.)
        z=83.-.11*abs(y)+rng.uniform(-18.,13.)
        pinnacle(x,y,rng.uniform(7.,14.),-17.,z+17.,rng.randint(4,6),True)

def pylon(g,x,y,z,h,r):
    foot=z-h
    axis=(0,0,1)
    g.disk('slate',(x,y,foot),axis,[(-67.,16.),(-22.,12.),(-12.,8.9),(-2.,7.9)],9)
    g.seal('white',(x,y,foot-17.),axis,12.65,11.,9)
    g.seal('mooring',(x,y,foot-8.4),axis,10.66,7.,10)
    g.seal('orange',(x,y,foot-5.1),axis,10.89,2.89,10)
    g.seal('black',(x,y,foot-2.3),axis,8.89,3.3,10)
    g.seal('pulse',(x,y,foot-1.54),axis,9.11,.85,10)
    g.seal('steel',(x,y,foot),axis,4.5,5.4,10)
    for j in range(5):
        a=tau*j/5
        d=V((cos(a),sin(a),0.))
        Q=V((x,y,foot))
        g.beam('slate',Q+d*20.-V((0,0,44)),Q+d*10.-V((0,0,9)),2.55,3.09)
        g.box('tape',Q+d*12.54-V((0,0,17)),(1.89,2.74,11.81),Matrix.Rotation(a,3,'Z'))
        g.box('lamp',Q+d*10.66-V((0,0,8.64)),(1.1,4.38,1.71),Matrix.Rotation(a,3,'Z'))
    # Service hut to one side of the insulated lower hub.
    g.hull('mooring',[(x+7.,y,foot-23.,8.1,5.7),(x+15.,y,foot-23.,8.14,5.7),
                     (x+17.1,y,foot-23.,6.74,3.7)])
    g.box('black',(x+17.,y,foot-22.9),(1.35,12.7,6.7))
    g.box('cap',(x+13.2,y,foot-17.),(7.3,17.9,1.48),taper=.91)
    for s in (-1,0,1):g.box('steel',(x+17.84,y,foot-22.66+2.23*s),(.69,12.21,.88))
    g.box('lamp',(x+18.12,y,foot-19.9),(.41,10.21,.74))
    for s in (-1,1):
        g.pipe('trim',[(x+8.4,y+s*7.67,foot-12.),(x+13.,y+s*9.25,foot-16.),
                       (x+15.,y+s*9.65,foot-26.),(x+5.,y+s*10.62,foot-30.)],.96,5)

def rotor(g,h,r,i):
    axis=(0,0,1)
    g.seal('iron',(0,0,0),axis,1.82,2.*h+1.4,9)
    g.seal('arctic',(0,0,0),axis,2.11,1.64*h,8)
    for s in (-1,1):
        g.seal('black',(0,0,s*(h-1.94)),axis,3.4,3.62,8)
        g.seal('trim',(0,0,s*(h-2.56)),axis,3.71,1.42,8)
        g.seal('orange',(0,0,s*h),axis,2.62,2.76,8)
    g.disk('slate',(0,0,h),axis,[(.8,2.67),(6.3,.42)],7)
    g.seal('lamp',(0,0,h+6.47),axis,1.07,1.72,7)
    # An aerodynamically curved blade twists as it rises. The thicker
    # leading edge keeps the edge-on silhouette at a distance.
    n=11
    for blade in range(3):
        rings=[];outer=[]
        for j in range(n):
            t=j/(n-1)
            a=tau*blade/3+(t-.5)*2.21*(1 if i!=1 else -1)
            forward=V((cos(a),sin(a),0))
            tangent=V((-sin(a),cos(a),0))
            d=sin(t*pi)**.59
            mid=V((0.,0.,(h-1.8)*(t*2.-1.)))+forward*(2.+(r-2.)*d)
            w=r*(.085+.22*d)
            ring=[mid+forward*(q*w)+tangent*(p*w) for p,q in [
                  (-1.,-.09),(-.54,.228),(.56,.302),(1.,.04),(.29,-.115),(-.62,-.14)]]
            rings.append(ring)
            outer.append(ring[2])
            if j==5:g.beam('trim',(0,0,0),mid,1.21,1.21)
        def foil(k,p):
            if k in (-1,n-1):return 'white'
            if k in (0,9):return 'ultra'
            if k in (1,8):return 'orange' if i==1 else 'tape'
            if p==1:return 'white' if blade else 'surf'
            if p==0 and k in (4,5):return 'lamp'
            if p==2:return 'trim'
            if p in (3,4):return 'turquoise'
            return 'aquamarine'
        g.loft(foil,rings)
        g.pipe('cap',outer,.4,4)

def line(g):
    # A parallel pair of cable tracks lowered below the turbine clearance.
    def at(t):return V((79.-11.*t,-98.+199.*t,144.+8.*t-88.*t*(1.-t)))
    for x,r in [(-3.2,.34),(0.,.56)]:
        g.pipe('black',[at(i/28)+V((x,0,0)) for i in range(29)],r,5)
    for s,t in [(-1,0),(1,1)]:
        p=at(t)
        pylon=p-V((10.2,-s*8.,0))
        for i in (-1,1):
            foot=pylon+V((0.,i*9.,-94.))
            g.beam('iron',foot,pylon+V((0.,1.5*i,-2.)),3.32,3.54)
            g.beam('arctic',foot+V((1.,0.,4.)),pylon+V((1.45,1.5*i,-14.)),2.29,2.56)
            for j in range(4):
                gap=3.+j*1.62
                a=pylon+V((0,gap*i,-11.1-j*19))
                b=pylon+V((0.,-(gap+1.62)*i,-30.1-j*19))
                g.beam('mooring',a,b,1.26,1.77)
        g.box('mooring',pylon-V((0,0,6.4)),(8.31,11.63,11.4),taper=.82)
        g.box('black',pylon+V((0,0,-.94)),(10.,12.,2.6))
        g.box('cap',pylon+V((0,0,.75)),(10.8,12.,1.3),taper=.87)
        g.beam('white',pylon,p,2.63,3.11)
        g.beam('steel',pylon-V((0,0,10.)),p,1.99,2.03)
        g.seal('slate',p,(1,0,0),3.46,7.44,10)
        g.seal('tape',p+V((3.74,0.,0.)),(1,0,0),3.1,1.41,10)
        g.seal('lamp',p+V((4.5,0.,0.)),(1,0,0),1.38,.66,10)
        for k in (-1,1):
            g.box('tape',pylon+V((4.2,0,k*2.-6.)),(1.39,11.55,1.24))
        g.pipe('iron',[pylon,pylon+V((.69,2.*s,7.3)),pylon+V((1.23,3.*s,14.65))],(1.61,.93,.34),6)
        g.seal('lamp',pylon+V((1.23,3.*s,14.65)),(0,0,1),1.02,1.31,6)
        g.pipe('black',cable(tuple(pylon),tuple(pylon+V((-8.,s*48.,-110.))),7.51,5),.43,4)

def gondola(g):
    g.seal('iron',(0,0,0),(1,0,0),1.69,4.7,8)
    g.seal('lamp',(2.43,0,0),(1,0,0),.89,.56,8)
    for s in (-1,1):
        g.beam('black',(0,0,-.41),(0,s*4.38,-5.86),.86,1.44)
    g.hull('orange',[(-4.68,0,-10.,5.61,3.7),(-3.2,0,-10.,7.91,4.74),
                     (3.1,0,-10.,7.91,4.74),(4.88,0,-10.,6.41,3.82)])
    g.box('slate',(0,0,-5.3),(9.,13.6,1.44),taper=.83)
    g.box('white',(0,0,-5.01),(8.5,13.,.91),taper=.91)
    g.box('tape',(0,0,-11.38),(9.96,15.5,1.49))
    g.box('carbon',(0,0,-14.57),(5.9,12.,1.57))
    g.box('lamp',(0,0,-15.47),(2.96,6.1,.42))
    for i in (-1,1):
        g.beam('white',(4.88,4.32*i,-13.82),(5.,.68*i,-11.72),.61,.84)
        g.box('glass',(4.64,i*3.39,-8.9),(1.04,5.8,3.7))
        g.box('lamp',(5.14,i*3.39,-8.72),(.37,4.78,2.88))
        g.box('carbon',(0,i*7.75,-9.14),(6.7,.87,3.85))
        g.box('lens',(0,i*8.33,-9.),(5.19,.4,3.12))

def polar():
    out=[]
    # A folded curtain bends both laterally and in depth. Runs from
    # left to right across four-thirds of the rear cirque.
    for j in range(2):
        rows=[]
        for k in range(39):
            t=k/38
            a=9.43*t+1.71*j
            x=-107.+43.*j+32.*sin(a)+25.*sin(2.*a+.55)
            y=541.*(t-.5)+22.*sin(2.11*a)
            z=248.-18.*j+23.*cos(a)+11.*sin(2.68*a)
            lift=72.+17.*cos(2.*a)
            rows.append(((x,y,z),(15.*cos(a),11.*sin(a),lift),
                         (-14.+11.*cos(2.1*a),7.*sin(2.*a),-7.)))
        out.append(Ribbon(4,2.71*j,'5963E1' if j==0 else '13FE9B',.96 if not j else 1.,
                          rows,cols=8,transpose=True))
    for j,(x,y,z,h,r) in enumerate(crowns):
        rows=[]
        for i in range(7):
            t=i/6.
            rows.append(((x+14.+11.*t,y-14.-46.*t,z-h-16.-3.*t+5.*sin(5.04*t)),
                         (2.+6.*t,-1.,3.+11.*t),(-4.,-2.,.87)))
        out.append(Ribbon(1,j*2.64,'DEEDF6',.46,rows))
    return out
