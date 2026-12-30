"""Closed-shell dies, joints, cuffs and blade sections for the twelve mechanisms.

World X is along a hand weapon. Y passes through the palm and Z is up.
Every link is forged in its own joint space, then mounted by ArmatureMotion.h.
"""
from ArmatureDesign import Spec
from math import tau,pi,sin,cos,radians,sqrt,hypot
from AuroraForge import (X,Y,Z,library,start,shape,rounded,beam,station,box,extrusion,arc,
                         panel,tube,wire,polar,spin,cross,unit,add,sub,mul,mix,dot)
SIDES=(-1,1)
def pin(x,y,z,r,axis=1,sign=1,lit=True):
    """Circular recessed socket with a turned rim, a dark well and a key face."""
    c=(x,y,z);at=lambda d:add(c,mul((X,Y,Z)[axis],d*sign))
    tube('iron',c,r,.25,axis,12,'Bearing seat')
    arc('gold',at(.15),r*.95,r*.68,.22,14,axis,0,360,.035,'Bearing rim')
    tube('shade',at(.18),r*.69,.28,axis,12,'Bearing well')
    tube('signal' if lit else 'band',at(.32),r*.52,.13,axis,8,'Status glass')
    tube('light',at(.42),r*.29,.112,axis,6,'Hex key')
def sockets(x,y,z,r,lit=True):
    for sign in SIDES:pin(x,y*sign,z,r,1,sign,lit)
def disk(m,x,r,w,n=16,name='Turned ferrule'):
    tube(m,(x,0.,0.),r,w,0,n,name)
def cone(m,x0,x1,r0,r1,n=14,name='Forged taper'):
    beam(name,m,(x0,0.,0.),(x1,0.,0.),r0,r1,n)
def shaft(a,b,d,r=1.74,heavy=False):
    if b-a<.65:return
    r*=1.08 if heavy else 1.
    length=b-a
    cone('iron',a,b,r*.93,r*.87,14,'Tempered core')
    # Two nested shells wrapped round each long part of the haft.
    n=max(1,round(length/14.))
    for j in range(n):
        lo=a+length*j/n;hi=a+length*(j+1)/n
        if hi-lo<3:
            cone('shade',lo,hi,r*1.17,r*1.1)
            continue
        m='shade' if (j+d.rank)%2 else 'shell'
        cone(m,lo+.18,hi-.11,r*1.17,r*1.12)
        disk('gold',lo+.12,1.26*r,.32,14)
        disk('band',hi-.25,1.23*r,.37,14)
        disk('signal',lo+.58,1.195*r,.22,14)
        if hi-lo<6:continue
        for angle in range(0,360,90):
            q=lambda x,a=angle:polar((x,0.,0.),r*1.12,a)
            beam('Axial key','gold',q(lo+1.38),q(hi-1.11,angle+13),.225,.125,5)
            if d.rank:
                beam('Conduit','band',q(lo+1.51,angle+15),q(hi-1.47,angle+28),.127,.116,5)
def handle(d):
    # Preserve the grip's swept 37 mm hand aperture while changing the heel,
    # ferrules, finger guards and spine with each forging process.
    disk('matt',0,1.7,16.3,16,'Contact shaft')
    for j in range(10):
        x=-6.57+1.46*j
        disk('strap',x,1.826,1.37,12,'Wrapped leather')
        for sign in SIDES:
            box('iron',x,sign*1.749,0,.992,.102,1.77,.074,(0,29*(-1)**j,0),'Herringbone')
    for side in SIDES:
        disk('band',side*7.46,1.91,.422)
        disk('gold',side*7.89,2.177,.391)
        disk('shell',side*8.52,2.363,1.042,12)
        disk('signal',side*9.134,2.28,.203)
        disk('iron',side*9.552,2.42,.622,12)
    if d.Die==5:
        cone('shade',-13.23,-9.6,1.96,2.32,12)
        for j in range(3):
            disk('gold' if j==0 else 'band',-12.78+j*.8,2.26+j*.078,.32,14)
        arc('band',(-14.81,0.,0.),2.04,.88,1.54,14,1,0,360,.12,'Oath loop')
        arc('gold',(-14.81,-.754,0.),1.63,1.28,.19,14,1)
    elif d.Die==6:
        cone('shell',-13.66,-9.6,1.795,2.76,8,'Striking cap')
        for angle in (0,60,120,180,240,300):
            q=lambda x,r:polar((x,0,0),r,angle)
            beam('Wear pad','gold',q(-13.3,1.78),q(-10.05,2.46),.31,.465,6)
        disk('blade',-13.7,1.94,.54,12)
        disk('iron',-14.1,1.46,.45,8)
        disk('signal',-14.41,.754,.28,8)
    else:
        cone('shell',-12.7,-9.7,2.56,2.32,8)
        cone('gold',-14.14,-12.6,.981,2.5,8)
        disk('signal',-12.57,2.62,.31,8)
        for n in SIDES:
            beam('Wing spur','band',(-11,.0,1.8*n),(-16,.0,3.1*n),.83,.17,7)
            beam('Wing spur','gold',(-11,-.52,1.8*n),(-15.83,-.42,2.98*n),.41,.092,6)
    # The guard sits outside the existing four closed fingers. It never
    # crosses the dorsal wrist bearing on +Y.
    if d.Family in (0,1,4,7,10,11):
        sag=5.51+.15*d.finish
        for top in SIDES:
            pts=[(-9.,-1.8,.51*top),(-8.04,-5.32,top*1.08),(-4.9,-sag-.77,top*1.32),
                 (3.17,-sag-1.13,top*1.43),(8.02,-5.72,top*1.7),(10.44,-1.73,top*1.1)]
            wire('shade',pts,.62,7)
            wire('gold',[add(t,(0.,-.41,0.)) for t in pts],.228,5)
        box('shell',-.06,-sag-.99,0.,6.57,.81,3.34,.32,(0.,0.,-2.2),'Finger guard')
        box('iron',-.06,-sag-1.44,0.,4.76,.25,1.82,.14,label='Guard channel')
        for j in (-1,0,1):
            box('signal' if j==0 else 'gold',-.06+1.27*j,-sag-1.591,0.,.75,.13,1.14,.066,(0.,18.,0.),'Guard tooth')
    shaft(9.81,d.Pole,d,1.76,d.Family in (2,3,8,9))
def contour(m,rows,name='Knife facet'):
    """Loft a symmetric diamond section along X. X, Z, half-span, half-width, Y."""
    bands=[]
    for row in rows:
        x,z,r,t,y=(*row,0.) if len(row)==4 else row
        assert r>.005 and t>.005
        bands.append([(x,y+a*t,z+b*r) for a,b in ((-.13,-1),(.61,-.71),(1,-.18),(1,.23),(.56,.78),(.13,1),(-.13,1),(-.56,.78),(-1,.23),(-1,-.18),(-.61,-.71))])
    shape(name,m,bands)
def leaf(m,a,b,r,t,y=0.,z=0.,curve=0.,sign=1,profile=0,name='Leaf'):
    def section(f,width,thickness):
        return (a+(b-a)*f,z+curve*sign*sin(f*pi),width*r,thickness*t,y)
    shoulders=((.23,.79,.47),(.15,.67,.51),(.4,.88,.35),(.57,.82,.58))
    x,p,q=shoulders[profile%4]
    contour(m,[section(0.,.38,.74),section(x,1.,1.),section(p,q,.69),section(1.,.027,.17)],name)
def streak(m,path,r=.135):
    wire(m,path,r,6)
def ribbon(m,rows,y=0.,depth=.18,name='Metal inlay'):
    """A true solid strip through arbitrary X/Z stations."""
    bands=[]
    for row in rows:
        x,z,r,offset=(*row,0.) if len(row)==3 else row
        bands.append([(x,y+offset+b*depth*.5,z+a*r) for a,b in ((-1,-1),(1,-1),(1,1),(-1,1))])
    shape(name,m,bands)
def shell(m,x,r,ratio=1.,n=16,bands=10,name='Sphere',y=0,z=0):
    stacks=[]
    for j in range(bands+1):
        a=radians(-85.+170.*j/bands)
        stacks.append([polar((x,y,z),r*cos(a),360*k/n,r*ratio*sin(a)) for k in range(n)])
    shape(name,m,stacks)
def lobe(m,x,y,z,r,span=.7,axis=1):
    tube(m,(x,y,z),r,span,axis,10,'Shoulder')
def mill(m,p,length,r0,r1,turns,phase,width=.28,thick=.6,n=42):
    """Rectangular helical flight with a sealed leading and trailing root."""
    rings=[]
    for k in range(n+1):
        a=k/n;theta=phase+turns*360.*a
        radius=r0+(r1-r0)*a
        depth=thick if not isinstance(thick,tuple) else thick[0]+(thick[1]-thick[0])*a
        rings.append([polar(add(p,(a*length,0.,0.)),radius+v*depth,theta,u*width)
                      for u,v in ((-1,-1),(-1,1),(1,1),(1,-1))])
    shape('Helical flight',m,rings)
def notches(x,y,z,count,step,angle=18.,h=1.85,width=.52):
    for side in SIDES:
        for j in range(count):
            X0=x+j*step
            box('matt',X0,y*side,z,width,.17,h,.048,(0.,angle,0.),'Recess')
            box('signal' if j==count-1 else 'band',X0,(y+.098)*side,z,width*.58,.09,h*.71,.028,(0.,angle,0.),'Index')
