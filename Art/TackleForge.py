"""Fluxfall 1.2.1 close-combat fittings, in centimetres.
python -B Art/TackleForge.py --export --check
blender -b -t 2 --factory-startup -P Art/TackleForge.py -- --studio --portraits
Axis +X runs along the shaft toward the striking head. -Z is the cutting side.
The fist centres at the origin. Edges and boots are closed geometry.
"""
from pathlib import Path
import sys
from math import radians,sin,cos,pi
from collections import Counter
ROOT=Path(__file__).resolve().parent
sys.path.insert(0,str(ROOT))
from AuroraForge import (library,start,shape,station,extrusion,box,arc,tube,beam,
    wire,polar,add,mul,sub,dot,cross,triangles,serialized,deserialize,spin,Y,Z,X)
OUT=ROOT.parent/'Content'/'Models'
CARDS=ROOT.parent/'Content'/'Portraits'
NAMES=['Cutlass','Hammer','Shock baton','Crescent axe','Twin spear','Hook sickle','Pile glove','Greatsword']
KEYS=['matt','strap','iron','shade','shell','band','blade','light','gold','signal']
FINISH=[
 '101524 21283b 3b4759 19365f 3473ad 98b5d0 c9d6e1 f4faff dda854 59eaff',
 '16101a 30212a 51444a 652722 c25821 dd8d56 e4ae82 fff4d3 eabb61 ff8937',
 '0a1721 1a3338 345258 12555a 248673 71c8ac b8ded4 eaffee e6be77 62ffcf',
 '100e22 29233e 454260 513174 8c53bf b499f1 c3c6eb f9edff f2b67d ec84ff']
PAL=[{k:tuple(bytes.fromhex(v)) for k,v in zip(KEYS,row.split())} for row in FINISH]
def taper(m,a,b,r,q,n=12):beam('Ferrule',m,a,b,r,q,n)
def cylinder(m,x,r,w,n=16):tube(m,(x,0,0),r,w,0,n)
def ring(m,x,r,ri,w,n=16):arc(m,(x,0,0),r,ri,w,n)
def bead(m,p,r,w,y=1):
    tube(m,p,r,w,y,12)
def rivet(x,y,z,r=.4,m='gold'):
    for side in (-1,1):
        for inset,k,radius,d in ((.00,'matt',r,.16),(.12,m,r*.71,.16),(.22,'shade',r*.29,.1)):
            tube(k,(x,side*(y+inset),z),radius,d,1,6)
def gill(x,y,z,n,s=.8,h=1.3,angle=20):
    for side in (-1,1):
        for j in range(n):
            box('matt',x+j*s,side*y,z,s*.52,.16,h,.05,(0,angle,0),'Radiator')
            box('signal' if j==n-1 else 'band',x+j*s,side*(y+.12),z,s*.19,.1,h*.54,.03,(0,angle,0),'Vent')
def bearing(x,y,z,r,sides=(-1,1),seated=False):
    for side in sides:
        p=(x,side*y,z)
        def at(d):return add(p,(0,d*side,0))
        tube('matt',p,r,.32,1,18)
        arc('band',at(.18),r*.93,r*.73,.28,18,1)
        arc('signal',at(.25),r*.69,r*.54,.22,18,1)
        tube('shade',at(.31),r*.51,.39 if seated else .24,1,8)
        tube('gold',at(.45),r*.34,.14,1,6)
        tube('light',at(.54),r*.18,.08,1,6)
        for theta in (30,150,270):
            tube('iron',polar(at(.32),r*.84,theta,0,1),r*.105,.15,1,6)
def spindle(x,y,z,r):
    for sign in (-1,1):
        beam('Seat','iron',(x,sign*(y-.68),z),(x,sign*(y-.13),z),r*.92,r*.96,16)
    bearing(x,y,z,r,seated=True)
def grip(t,end=-9):
    # Hand contact cylinder with two interlaced strips, faceted end cap and lanyard.
    cylinder('matt',0,1.69,15.8)
    for i in range(10):
        x=-6.72+i*1.49
        cylinder('strap',x,1.83,1.35,12)
        for side in (-1,1):
            box('iron',x,side*1.76,0,1.03,.11,2,.08,(0,(-1)**i*29,0),'Wrap')
    for side in (-1,1):
        cylinder('gold',side*7.35,1.95,.35)
        cylinder('shade',side*8.02,2.12,.96)
        cylinder('band',side*8.63,2.26,.31)
        cylinder('signal',side*8.93,2.16,.32)
    cylinder('iron',-9.64,2.15,1.16,12)
    taper('shell',(-11.69,0,0),(-10,0,0),1.13,2.38,8)
    cylinder('gold',-11.92,1.22,.52,8)
    arc('band',(-13.31,0,0),1.48,.76,1.15,14,1,0,360,.1)
    if end<-10:shaft(-11,end,t)
    cylinder('iron',9.4,2.14,.8,12)
def shaft(a,b,t):
    x=(a+b)/2
    d=abs(b-a)
    cylinder('iron',x,1.76,d)
    for z in (-1,1):
        box('shade',x,0,z*1.62,d,.98,.54,.21)
        box('band',x,0,z*1.93,d*.93,.62,.29,.09)
    for y in (-1,1):
        box('shell',x,y*1.7,0,d*.94,.56,1.88,.11)
        box('matt',x,y*2,0,d*.75,.21,.64,.08)
        for j in range(3):
            box('signal',x+(j-1)*d*.206,y*2.13,0,d*.183,.11,.33,.06)
    for f in (.07,.18,.77,.94):
        p=a+(b-a)*f
        cylinder('band',p,2.30,.73)
        cylinder('gold' if f==.18 else 'strap',p-.47,2.24,.26)
    for i in range(3+t):cylinder('strap',a+(b-a)*.53+i*.84,2.15,.53)
def profile(m,points,width,y=0,bevel=.085):
    # Convex polygon in xz. Inset the silhouette at each face to catch highlights.
    x0,z0=[sum(v)/len(v) for v in zip(*points)]
    def rim(h,k):return [(x0+(x-x0)*k,y+h,z0+(z-z0)*k) for x,z in points]
    a=width*.5
    b=min(a*.79,bevel*1.7)
    shape('Stamped plate',m,[rim(-a,1-bevel),rim(-a+b,1),rim(a-b,1),rim(a,1-bevel)])
def edge(m,path,y=0):
    # Each (x,z) pair describes the spine and the honed edge. Increasing x
    # is not required: the sections may turn around a sickle or axe crescent.
    rings=[]
    for x,z,a,b,r in path:
        def q(t,k):return (x+(a-x)*t,y+k*r,z+(b-z)*t)
        rings.append([q(0,.59),q(.11,1),q(.63,.80),q(1,.035),q(1,-.035),q(.63,-.80),q(.11,-1),q(0,-.59)])
    shape('Honed facets',m,rings)
def streak(path,t,m='signal',r=.18):
    for side in (-1,1):
        rail=[(x+(a-x)*t,side*(w*(1.04-(t-.1)*.39)+(.36 if m=='signal' else 0.)),z+(b-z)*t) for x,z,a,b,w in path]
        wire(m,rail,r,5)
def sabre(t):
    # Recurved, clip point and serrated broadside.
    grip(t)
    path=[
      [(11,2,11,-2.8,1.28),(28,2.3,27,-3.7,1.24),(45,3.8,44,-3.1,1.05),(57,6.5,56,-.9,.84),(65,9.8,64,3.1,.60),(73,14.3,72.8,14,.065)],
      [(11,2,11,-3,1.28),(32,2.1,32,-4.05,1.18),(49,3,49,-5.0,1.02),(57,5.5,57,-5.4,.9),(66,4,64,-3.41,.7),(73,1.5,72.99,1.25,.11)],
      [(11,2.8,11,-3,1.49),(23,3.87,24,-5,1.36),(37,4.1,38,-4.4,1.25),(54,4.82,54,-5.05,1.04),(66,8.47,66,-2.63,.86),(75,10.3,74.88,10,.12)]][t]
    edge('blade',path)
    streak(path[:-1],.26,'shade',.44)
    streak(path[:-1],.27,'signal',.245)
    streak(path[:-1],.47,'gold',.097)
    if t==1:
        for i in range(6):
            x=27+i*4
            profile('iron',[(x,1.2),(x+.8,3.9+i*.12),(x+4.2,2.7),(x+4,1.2)],1.2)
    if t==2:
        for i in range(4):
            x=25+6*i
            profile('shell',[(x,3.4),(x+3,6.1),(x+5,5.7),(x+6,3.3)],1.7)
            rivet(x+3,.855,4.5,.46)
    profile('shade',[(7.9,2.4),(10,6.9),(11.5,6.7),(17,1.4),(16,-3.5),(12,-6),(8.4,-5.2)],4.18)
    profile('shell',[(9.5,-2),(11.2,2.8),(21,2.4),(25,-.45),(18.2,-3.7),(11,-4.1)],3.61)
    profile('gold',[(10.1,6.7),(11.2,7.5),(13.3,5.4),(11.7,4.85)],4.45)
    gill(16.3,1.85,-.23,4,1.16,2.35)
    spindle(11.4,2.16,-.35,2.46)
    # Bow guard with contrasting centre wire.
    for side in (-1,1):
        rail=[(-9,0,-1.3),(-7,.2,-4),(-4,.6,-5.7),(4,1,-6.5-t*.47),(8.8,.33,-5.1)]
        rail=[(x,y*side,z) for x,y,z in rail]
        wire('shell',rail,.77,8)
        wire('gold',[(x,y+.65*side,z) for x,y,z in rail],.17)
    box('band',.1,0,-6.4-t*.29,4.4,3.9,.92,.42,(0,5,0))
    for s in (-1,1):box('signal',0,s*1.98,-6.44-t*.29,2.93,.31,.34,.10,(0,5,0))

def hammer(t):
    grip(t)
    shaft(9,46,t)
    c=44
    # Flat shock face, fluted ram, and piston hammer.
    w=(11.4,10.2,14.6)[t]
    h=(13,12,14)[t]
    box('matt',c,0,0,w,10,h,.98)
    for side in (-1,1):
        y=side*4.57
        profile('shell',[(c-w*.53,-4.8),(c-3,-7),(c+w*.5,-5),(c+w*.53,4.6),(c+2,6),(c-w*.53,4.6)],2.4,y)
        box('shade',c,y*1.21,.1,w*.52,1.34,h*.95,.47)
        box('gold',c,y*1.26,5.36,w*.54,.64,.73,.21)
        box('band',c,y*1.26,-5.36,w*.54,.67,.84,.21)
    spindle(c,6.27,.4,2.92)
    for j in (-1,1):
        for k in (-1,1):
            rivet(c+j*w*.39,5.8,k*3.86,.52)
        gill(c+(w*.4)*j-.42,5.71,.31,2,.82,3.62,0)
    box('iron',c,0,-7,w+1.44,11.3,1.6,.61)
    box('signal',c,0,-7.93,w+1.2,11.14,.62,.2)
    box('shade',c,0,-8.79,w+1.33,11.3,1.15,.44)
    if t==0:
        box('blade',c,0,-10.9,16.81,13.8,3.62,1.2)
        for j in range(5):
            for k in range(4):
                box('iron',c+3.02*(j-2),2.92*(k-1.5),-12.74,2.8,2.65,.8,.31)
        gill(c-3.4,6.9,-10.9,5,1.7,1.55,18)
    elif t==1:
        bead('blade',(c,0,-10),7.6,2.54,2)
        bead('gold',(c,0,-11.33),7.14,.54,2)
        for j in range(8):
            a=polar((c,0,-11.54),4.76,j*45,0,2)
            taper('band',a,add(a,(0,0,-3.7)),1.91,.28,7)
        taper('blade',(c,0,-11),(c,0,-17),3.24,.28,8)
    else:
        for j in (-1,0,1):
            p=(c+j*6.,0,-10.87)
            bead('band',p,2.68,3.68,2)
            bead('gold',add(p,(0,0,-1.65)),2.91,.81,2)
            box('blade',p[0],0,-13.95,5.89,11.14,2.88,.65)
            box('iron',p[0],0,-15.69,5.78,10.67,1.25,.44)
            rivet(p[0],5.58,-14,.51)
        for j in (-1,1):
            box('iron',c,j*3.06,-10.32,w*.82,1.49,1.44,.19)
            box('signal',c,j*3.62,-10.32,w*.8,.84,1.31,.23)
    if t==0:
        taper('shade',(c,0,5.8),(c,0,9.4),5.58,4.19,10)
        bead('gold',(c,0,9.54),4.3,.8,2)
        taper('blade',(c,0,9.88),(c,0,17.7),4.02,.24,8)
    elif t==1:
        for d in (-1,1):
            edge('blade',[(c+d,6,c+d*6,5,3.74),(c+d*2,10,c+d*6.5,10.4,2.98),(c+d*5.4,18.2,c+d*5.56,18.2,.11)])
            for s in (-1,1):box('iron',c+d*3.96,2.67*s,8,2.22,.74,2.41,.17)
            gill(c+d*3.96-.5,3.07,8,2,.88,1.92,0)
        bead('signal',(c,0,7),2.68,1.28,2)
    else:
        for z,r,m,d in ((6.94,6.4,'iron',1.44),(8.24,5.96,'band',1.34),(9.61,5.24,'matt',2.21),(10.7,5.46,'signal',1.08),(12.1,6.53,'shell',1.84),(13.66,5.42,'blade',1.64)):
            bead(m,(c,0,z),r,d,2)
        for j in range(8):
            tube('gold',polar((c,0,14.57),4.07,j*45,0,2),.58,.49,2,6)
def baton(t):
    grip(t)
    # Cable conduits terminate in separate, ceramic-insulated live prongs.
    shaft(9,27,t)
    for x,r,w,m in ((20,3.16,2,'shell'),(21.5,3.44,.47,'gold'),(23.42,3.26,3.13,'matt'),(23.4,3.33,1.75,'signal'),(25.76,3.73,2.51,'iron')):
        cylinder(m,x,r,w)
    for j in range(8):
        k=45*j
        beam('Grounding strap','band',polar((21,0,0),3.34,k),polar((26,0,0),3.52,k),.34,None,6)
    profile('shell',[(25,-1.6),(28,-5.3),(33,-5.7),(36,-3.4),(36,3.4),(33,5.7),(28,5.3),(25,1.6)],6.14)
    spindle(30,3.12,0,2.68)
    for sign in (-1,1):
        z=sign*(3.43+t*.28)
        rivet(30,3.1,sign*4,.57)
        beam('Core','shade',(32,0,z),(50+t,0,z),1.87,1.18,10)
        for x in range(35,48,2):
            r=1.82-(x-35)*.035
            p=(x,0,z)
            bead('signal',p,r+.14,1.47,0)
            bead('band',(x-.85,0,z),r+.51,.72,0)
        for s in (-1,1):box('shell',40.17,s*1.97,z,13.13,.94,1.71,.33)
        if t==0:
            taper('blade',(48,0,z),(59,0,z*.61),2.19,.24,9)
            for y in (-1,1):
                beam('Trace','signal',(47,y*1.68,z*.94),(56,y*.74,z*.65),.28,.08,6)
        elif t==1:
            edge('blade',[(47,z-sign,47,z+3.28*sign,1.92),(51,z-sign,51,z+3.8*sign,1.55),(56,z-sign,56,z+2*sign,1.34),(62,z-sign*2.91,62,z-sign*2.6,.16)])
            for j in range(3):
                beam('Hook','gold',(41+2*j,0,z+sign*1.72),(43+2*j,0,z+sign*4.43),.74,.16,6)
        else:
            for x,r,w,m in ((48.3,2.74,1.1,'gold'),(50,2.41,2.8,'shade'),(52.1,2.46,.96,'signal'),(53,2.79,1.26,'blade')):
                tube(m,(x,0,z),r,w)
            taper('iron',(53,0,z),(57,0,z),2.53,1.83,10)
            taper('light',(56.84,0,z),(60,0,z),1.77,.47,7)
            for a in (-1,1):
                wire('gold',[(24,0,sign*2.8),(29,a*2.2,sign*7.6),(36,a*2.5,sign*7),(48,a*1.8,sign*5.13)],.41,7)
    wire('signal',[(50,0,-3.24),(52,0,-1.04),(50.53,0,.14),(52.28,0,.74),(51,0,3.22)],.22)
def moonblade(x,z,sign=1,t=0,ry=22):
    q=[]
    for j in range(13):
        u=(j-6)/6
        width=(10+2*t)*(1-u*u)+.56
        depth=(5+8*t/3)*u*u
        q.append((x+ry*u,z+sign*depth,x+ry*u,z+sign*(depth+width),.29+1.56*(1-u*u)))
    edge('blade',q)
    streak(q,.24,'shade',.52)
    streak(q,.26,'signal',.24)
    for u in (-1,1):
        profile('gold',[(x+u*3,z+sign*2),(x+u*10,z+sign*4),(x+u*12,z+sign*5.6),(x+u*4,z+sign*4)],3.18)
def axe(t):
    grip(t)
    shaft(9,54,t)
    c=51
    box('iron',50,0,0,9.8,6.5,13,.93)
    for side in (-1,1):
        cylinder('band',c+side*5.04,3.74,1.16)
        cylinder('signal',c+side*5.95,3.42,.95)
    moonblade(c,-6,-1,t,20+t*1.36)
    for s in (-1,1):
        profile('shade',[(c-14,-9),(c-4,-2),(c+4,-2),(c+14,-9),(c+12,-10.41),(c-12,-10.41)],1.22,s*1.72)
        profile('shell',[(c-8,-7),(c-4,3),(c+4,3),(c+8,-7),(c+6,-9),(c-6,-9)],1.42,s*2.69)
        rivet(c+5.04*s,3.4,-6.9,.61)
    gill(49,3.35,-7,4,1.31,2.44,12)
    if t==0:
        edge('band',[(47,4,55,4,2.8),(48,9,55,9,2.1),(53,17.8,53.23,17.8,.12)])
    elif t==1:
        bead('shade',(c,0,6.3),4.46,3.57,2)
        bead('gold',(c,0,8.1),4.74,1.04,2)
        box('blade',c,0,10,12,10,3.2,.84)
        for k in range(3):
            box('iron',c+3.7*(k-1),0,11.88,3.11,8.71,1,.35)
    else:
        moonblade(c,6,1,0,14)
        profile('shell',[(c-8,7),(c-4,-.2),(c+4,-.2),(c+8,7),(c+5,8.41),(c-5,8.41)],5.91)
        for j in (-1,1):rivet(c+j*4.12,2.95,6,.63)
    spindle(c,3.66,-.31,3.11)
    taper('blade',(57.31,0,0),(66,0,0),2.91,.33,7)

def spear(t):
    grip(t,-23)
    shaft(9,61,t)
    taper('band',(-22.83,0,0),(-30,0,0),2.52,.11,9)
    profile('shell',[(54.2,0),(59,4),(66,3),(72,0),(66,-3),(59,-4)],4.7)
    for sign in (-1,1):
        path=[
            [(60,.48,60,2.71,1.51),(69,1.21,69,5.43,1.47),(74,1.14,74,5.74,1.37),(89,.62,89,3.39,.96),(101,.31,101,.54,.11)],
            [(61,.55,61,3.35,1.72),(72,1.33,72,4.81,1.49),(79,1.28,79,7.82,1.35),(88,.93,88,7.63,1.08),(97,.63,97,.86,.12)],
            [(60,.86,60,2.95,1.78),(69,1.9,69,4.32,1.61),(75,2.83,75,6.97,1.53),(88,1.72,88,5.21,1.27),(103,1.65,103,1.93,.11)]][t]
        q=[(x,z*sign,a,b*sign,r) for x,z,a,b,r in path]
        edge('blade',q)
        streak(q[:-1],.24,'shade',.29)
        streak(q[:-1],.24,'signal',.16)
        if t==0:
            profile('band',[(62,sign*2),(60,sign*5.8),(54,sign*10),(60,sign*3.15)],2.5)
        elif t==1:
            edge('shell',[(73,sign*4,73,sign*2,1.1),(68,sign*7,68,sign*4,1),(60,sign*9.93,60,sign*9.5,.15)])
            for j in (77,80,83):
                rivet(j,1.18-(j-77)*.022,sign*4.2,.45)
        else:
            beam('Transfer','gold',(53,0,0),(68,0,sign*7.17),1.48,.72,8)
            taper('iron',(68,0,sign*7.17),(82,0,sign*10.13),1.12,.11,7)
            wire('signal',[(62,.95,sign*2.92),(68,.84,sign*7.32),(79,.25,sign*9.48)],.18)
    taper('signal',(66,0,0),(80+5*t,0,0),1.04,.2,7)
    gill(63,2.31,0,4,.92,2.12)
    spindle(59.91,2.52,0,2.19)
def sickle(t):
    grip(t)
    shaft(9,39,t)
    c=37
    # Curved continuous hook with profiles normal to its local radius.
    path=[]
    radius=17+1.33*t
    for j in range(19):
        u=j/18
        q=radians(96-u*(213,226,246)[t])
        r=radius-.84*t+sin(pi*u)*2.24
        w=(1-u**4)*(7.51+t*.62)+.26
        def p(v):return c+cos(q)*v,sin(q)*v-radius+4
        path.append((*p(r+2.36),*p(r+2.36-w),.24+1.55*(1-u**3)))
    edge('blade',path)
    streak(path,.19,'shade',.39)
    streak(path,.22,'signal',.22)
    streak(path[1:12],.44,'gold',.14)
    if t==1:
        for j in range(4,15,2):
            x,z,a,b,w=path[j]
            taper('shell',(x+(a-x)*.14,0,z+(b-z)*.14),(x+(x-a)*.83,0,z+(z-b)*.83),1.12,.18,7)
    elif t==2:
        for side in (-1,1):
            wire('gold',[(x,y+side*1.58,z) for x,y,z in ((41,0,5),(47,0,8),(57,0,1),(60,0,-9),(57,0,-17))],.47)
            beam('Hook brace','shell',(53,0,-2),(58,side*1.51,3),2.16,.66,7)
        edge('band',[(31,-3,36,-3,1.81),(30,-8,36,-8,1.01),(32,-12.22,32.34,-12.22,.15)])
    profile('shell',[(29,-1.21),(30,3),(34,6.73),(42,5.99),(45,2.26),(44,-1.74),(35,-4.39)],5.64)
    gill(39,2.82,1.91,3,1.32,2.61,18)
    spindle(34,2.91,.57,2.71)
    rivet(38,2.89,-1.2,.53)
    arc('gold',(27,0,-3.51),1.64,.84,1.03,12,1)
    for j in range(4):
        arc('iron' if j%2 else 'band',(27-j*.85,0,-5.32-j*1.64),1.41,.88,1.12,11,1 if j%2 else 0)
    taper('gold',(24.4,0,-10.97),(22.3,0,-15.24),1.6,.29,8)
def pile(t):
    # Integral closed fist housing. The shared hand seats between rails.
    x=-.2
    cylinder('strap',0,1.61,15,12)
    cylinder('iron',8.31,1.94,2.71,12)
    for sign in (-1,1):
        a=sign*6.2
        profile('shade',[(-8,-3),(-8,3.41),(-4,6.5),(13,6.5),(18,2.9),(17,-4),(3,-6.24),(-6,-5.85)],2.3,a)
        profile('shell',[(-7.2,-2.06),(-6.4,2.8),(-1,5.46),(13,5.37),(15.87,1.2),(10.4,-3.86),(1.2,-5)],1.53,sign*7.6)
        box('iron',1.7,a*.82,6.27,18,5.21,2.06,.83)
        box('band',.48,a*.82,7.24,13.89,3.44,.78,.33)
        for j in range(4):
            box('shade',-4.6+j*3.2,a*.82,7.95,1.87,3.58,1.1,.31)
        taper('blade',(-9.,a*.79,5.1),(-14.,a*.79,4.17),2.29,1.3,10)
        if t!=1:
            wire('gold',[(-13,a*.74,4.5),(-15.,a*.9,1.9),(-13,a*1.13,-1.36),(-7.13,a,-.34)],.63)
        for z in (-1,1):
            p=(-4,sign*6.47,3.62*z)
            box('band',6.12,p[1],p[2],13.84,1.16,.8,.38)
    gill(3,8.37,1.47,5,1.46,3.21,18)
    for j in range(3):rivet(4.1+j*3.4,8.29,-1.98,.62)
    spindle(-2.66,8.44,.16,3.24)
    for j in (-1,0,1):
        box('shell',6.54,j*3.41,6.64,7,3.31,2.62,.68)
        box('signal',6.21,j*3.41,7.98,5.1,1.12,.57,.25)
    for x,r,w,m in ((12.23,6.84,5.6,'matt'),(14.31,7.29,1.57,'band'),(16.02,7.12,1.68,'signal'),(17.6,7.47,1.43,'shade'),(19.5,6.9,2.81,'blade')):
        cylinder(m,x,r,w,12)
    if t==0:
        cylinder('iron',21.14,6.33,1.44,12)
        for k in range(6):
            p=polar((21.7,0,0),4.13,k*60)
            taper('gold',p,add(p,(1.82,0,0)),1.42,.73,8)
        taper('blade',(21,0,0),(34,0,0),3.76,.21,8)
        for k in range(3):cylinder('shade',22+k*1.63,3.61-k*.51,.43,10)
    elif t==1:
        for j in range(4):
            y=(j-1.5)*3.11
            profile('iron',[(17,0),(18,3.81),(22,4.5),(25,1.51),(24,-4.54),(18,-4)],2.81,y)
            edge('blade',[(21,5,21,-.33,1.01),(29,5.1,29,.61,.93),(38-abs(y)*1.11,2.0,38-abs(y)*1.11,1.72,.11)],y)
            box('signal',24,y,5.07,7.61,.46,.41,.14)
        for k in (-1,1):
            wire('band',[(-12,k*5,4),(-10,k*7,7),(13,k*7,8),(19,k*5,4)],.65,7)
    else:
        cylinder('shade',22,5.79,4.24,12)
        cylinder('signal',24,6.62,1.34,12)
        cylinder('blade',26.28,7.62,3.39,12)
        cylinder('iron',28.42,6.73,1.27,12)
        cylinder('gold',29,4.73,1.14,10)
        for j in range(8):
            p=polar((20.5,0,0),6.23,j*45)
            beam('Ram','gold',p,add(p,(4.46,0,0)),.81,None,8)
            p=polar((29,0,0),5.54,j*45)
            taper('band',p,add(p,(3.16,0,0)),1.47,.49,7)
        taper('blade',(29.49,0,0),(32.4,0,0),3.22,2.58,8)
def great(t):
    grip(t,-20)
    cylinder('band',-20.54,2.32,1.44)
    taper('blade',(-20.89,0,0),(-27.83,0,0),2.86,.13,8)
    shapes=[
        [(10,6.3),(21,6.7),(41,6.5),(62,5.34),(82,4.43),(102,.16)],
        [(10,6.3),(24,7.17),(47,5.54),(73,6.9),(82,7.89),(98,.16)],
        [(10,6.3),(24,6.67),(53,7.06),(71,9.59),(83,7.18),(104,.16)]][t]
    for sign in (-1,1):
        p=[]
        for j,(x,w) in enumerate(shapes):
            p.append((x,sign*(.47 if j<5 else .04),x,w*sign,(2.62,2.37,2.1,1.77,1.04,.072)[j]))
        edge('blade',p)
        streak(p[:-1],.26,'shade',.72)
        streak(p[:-1],.27,'signal',.54)
        streak(p[1:-1],.44,'gold',.16)
        if t:
            for k in range(5):
                x=27+6.4*k
                profile('shell',[(x,sign*5.1),(x+.2,sign*6.86),(x+4.67,sign*(9 if t==2 else 7.51)),(x+5.83,sign*5.18)],1.74)
        profile('shell',[(8.19,sign*2),(10,sign*11.8),(17,sign*16.11),(17.23,sign*11.7),(14.21,sign*4.51)],5.93)
        profile('gold',[(9.8,sign*10),(11.3,sign*13.89),(19.73,sign*17.32),(15.23,sign*12)],6.11)
        rivet(13.24,3.13,sign*10.67,.79)
        if t==2:
            for j in range(2):
                taper('band',(13,0,sign*(8+j*3)),(28-j*3,0,sign*(10+j*5)),2.11,.16,7)
    taper('signal',(18,0,0),(98,0,0),1.44,.14,6)
    profile('shade',[(8,-3.59),(9,3.89),(14,7),(23,5.55),(33,0),(23,-5.55),(14,-7)],5.77)
    spindle(14.81,3.36,0,4.36)
    gill(21,2.91,0,5,1.43,4.26,16)
    for j in range(3):
        x=35+j*18
        tube('shell',(x,0,0),2.55,4.86-j*.54,1,4)
        rivet(x,2.45-j*.27,0,1.53,'light')

def gauntlet(finish,cuff):
    return ('tackle_cuff' if cuff else 'tackle_fist')+('_%d'%finish if finish else '')

def knuckle(x,j,finish):
    # Palm (-Y). Slightly inset dark enamel on a protective stamped rim.
    box('shell',x,-4.015,.18,1.75,.43,1.56,.16)
    box('matt',x,-4.231,.18,1.29,.095,1.16,.07)
    if finish==0:
        # Double chevrons.
        for sign in (-1,1):
            box('gold' if j%2 else 'band',x+.22*sign,-4.284,.17,.56,.13,.23,.035,(21*sign,0,0))
        box('signal',x,-4.287,-.16,.48,.084,.14,.022)
    elif finish==1:
        # Copper piston caps and a heated centre.
        tube('gold',(x,-4.291,.18),.539,.16,1,8)
        tube('shade',(x,-4.403,.18),.412,.135,1,8)
        tube('signal',(x,-4.484,.18),.249,.105,1,6)
    elif finish==2:
        # Luminous striped laminate.
        for k in range(-1,2):
            box('signal' if k==0 else 'band',x+k*.35,-4.303,.19,.159,.144,.861,.047,(17,0,0))
    else:
        # Stepped gem bezels.
        box('gold',x,-4.303,.18,.824,.142,.824,.052,(45,0,0))
        box('shade',x,-4.402,.18,.622,.108,.622,.042,(45,0,0))
        box('signal',x,-4.473,.18,.362,.111,.362,.026,(45,0,0))
    # Dorsal metacarpal tabs. Face the camera on the return stroke.
    box('shell',x,3.38,4.146,1.76,.52,.427,.134,(-17,0,0))
    box('gold' if j==0 else 'band',x,3.388,4.375,1.15,.383,.174,.069,(-17,0,0))

def bracer(theta,finish):
    # Independent faceted sockets follow the radius of the cuff.
    def rib(m,x,r,length,depth,width,offset=0,bevel=.075):
        p=polar((x,0,0),r,theta)
        p=add(p,spin((0,0,offset),(0,0,-theta)))
        box(m,*p,length,depth,width,bevel,(0,0,-theta))
    def stud(m,x,r,radius,length,n=8):
        beam('Gauge',m,polar((x,0,0),r,theta),polar((x,0,0),r+length,theta),radius,radius,n)
    rib('matt',6,5.22,3.22,.32,2.94,bevel=.12)
    if finish==0:
        rib('shade',6,5.414,2.75,.22,2.68)
        for offset in (-.76,0,.76):
            rib('signal' if offset==0 else 'gold',6,5.535,1.91,.15,.334,offset)
    elif finish==1:
        stud('gold',6,5.29,1.339,.32,12)
        stud('shade',6,5.55,1.106,.205,10)
        stud('iron',6,5.72,.872,.205,6)
        stud('signal',6,5.896,.419,.127,8)
    elif finish==2:
        for k in (-1,0,1):
            rib('shell',6+.886*k,5.446,.669,.33,2.62,bevel=.123)
            rib('signal' if k==1 else 'blade',6+.886*k,5.675,.305,.194,1.91)
    else:
        for k in (-1,1):
            rib('gold',6,5.421,2.62,.273,.453,k*.964)
        stud('band',6,5.269,.845,.367,4)
        stud('signal',6,5.596,.596,.193,4)
    for k in (-1,1):
        # Recessed vents and fasteners on each forearm plate.
        rib('matt',14.1,6.03,8.92,.15,.46,k*.945)
        for j in range(3):
            rib('band',10.95+1.28*j,6.129,.498,.128,.286,k*.945)
    stud('matt',19.44,6.18,.528,.19)
    stud('light',19.44,6.314,.347,.177,6)

def hand(finish=0):
    # Four articulated finger wraps around the 3.7 cm handle. The outside of
    # the palm faces +Y. The forearm is drawn separately to follow the wrist.
    start(gauntlet(finish,False))
    box('strap',-.21,3.22,-.11,8.83,3.02,6.53,1.24)
    profile('iron',[(-4.73,-2.52),(-4.43,1.51),(-2.6,3.72),(3.3,3.61),(4.17,.4),(3.83,-3.11),(-2.7,-3.64)],2.84,4.33)
    profile('shade',[(-3.7,-1.5),(-2.8,2.58),(3.3,2.71),(3.31,-1.98),(0,-2.74)],1.29,5.56)
    # One dorsal bearing. A mirrored copy at -Y would float in the palm.
    bearing(-.66,6.17,1.51,1.34,(1,),True)
    for j in range(4):
        x=(j-1.5)*2.21
        bend=.14*abs(j-1.5)
        pivots=[(x,3.64,1.56),(x,2.26,2.87),(x,.34,3.12-bend),(x,-1.7,2.43-bend),(x,-2.76,.85),(x,-2.63,-.64),(x,-1.84,-1.97+bend)]
        for k,(a,b) in enumerate(zip(pivots,pivots[1:])):
            d=sub(b,a)
            beam('Flexor','strap',add(a,mul(d,-.16)),add(b,mul(d,.16)),1.1,1.02,8)
            if k in (1,2,4):
                panel=add(a,mul(d,.47))
                box('iron' if k==4 else 'shade',panel[0],panel[1]-(.83 if k==4 else 0),panel[2]+(.85 if k!=4 else 0),1.88,.91 if k==4 else 1.94,1.77 if k==4 else .89,.28,(0 if k==4 else (18 if k==2 else -6),0,0))
        box('shell',x,3.21,3.41,1.93,2.39,1.44,.46,(-17,0,0))
        knuckle(x,j,finish)
        box('iron',x,1.31,-3.41,1.65,2.44,.81,.33,(8,0,0))
    wire('strap',[(3.8,3.86,.32),(5.3,2.87,-1.24),(5.39,1.21,-2.91),(4.81,-1.07,-3.11),(3.22,-2.38,-2.15)],1.34,10)
    box('iron',4.97,1.53,-3.83,2.27,3.62,1.17,.43,(9,-9,23))
    box('shade',3.82,-2,-3.12,2.11,2.35,1.13,.44,(-21,9,-21))
    # Ball joint meets the cuff's x=0 origin even on overarm swings.
    beam('Wrist','matt',(-.3,3.26,-1.63),(-.42,6.27,-2.42),3.47,3.67,14)
    shape('Gimbal','strap',[[polar((-.42,6.27,-2.42),3.72*cos(radians(a)),k*22.5,3.72*sin(radians(a)),1)
                             for k in range(16)] for a in range(-84,85,14)])
    start(gauntlet(finish,True))
    taper('strap',(0,0,0),(42,0,0),3.67,6.57,16)
    for x,r,w,m in ((1.24,4.12,1.48,'iron'),(2.35,4.24,.71,'signal'),(3.15,4.34,.87,'band'),(6.25,4.53,5,'shade'),(9.15,4.73,.99,'iron'),(21.64,5.65,1.95,'matt'),(24,5.73,.87,'iron'),(28.12,6.07,1.28,'strap'),(30.03,6.17,1.1,'iron')):
        cylinder(m,x,r,w,16)
    for theta in range(0,360,60):
        for x,r,l,w,m in ((16,5.08,14.56,4.83,'shell'),(14.11,5.57,9.68,3.01,'shade'),(13.8,6.01,7.81,.54,'signal'),(19.47,5.73,1.31,3.21,'gold')):
            p=polar((x,0,0),r,theta)
            box(m,*p,l,1.05 if m!='signal' else .29,w,.14 if m=='signal' else .31,(0,0,-theta))
        p=polar((6,0,0),4.72,theta)
        box('band',*p,3.83,1.02,3.41,.37,(0,0,-theta))
        bracer(theta,finish)
def hands():
    for k in range(4):hand(k)

FAMILIES=[sabre,hammer,baton,axe,spear,sickle,pile,great]
from Runearms import register
register(sys.modules[__name__])
def identifier(i):return 'tackle%02d'%i
def assemble(ids):
    for i in ids:
        start(identifier(i))
        FAMILIES[i//3](i%3)
def check(name,write=False):
    faces=library[name]
    raw=''.join(serialized((PAL[0][m],a,b,c) for m,a,b,c in triangles(faces))).encode('ascii')
    rows=list(deserialize(raw.splitlines()))
    xyz=Counter()
    v=0
    colors=set()
    for color,a,b,c in rows:
        n=cross(sub(b,a),sub(c,a))
        assert dot(n,n)>1.e-11,(name,a,b,c)
        v+=dot(n,a)
        xyz.update([(a,b),(b,c),(c,a)])
        colors.add(color)
    assert v>0 and all(ct==xyz[(b,a)] for (a,b),ct in xyz.items()),name
    assert len(rows)<24000 and len(raw)<2_400_000 and len(colors)<=10,name
    if name[6:8].isdigit():assert PAL[0]['signal'] in colors,name
    print(name,len(rows),len(raw),len(colors),'front',round(max(a[0] for _,a,*_ in rows),1),flush=True)
    path=OUT/(name+'.tri')
    if write:path.write_bytes(raw)
    assert path.read_bytes()==raw,name
def swatch(m,j):
    import bpy
    def lin(c):return (c/255/12.92 if c<11 else ((c/255+.055)/1.055)**2.4)
    color=tuple(lin(c) for c in PAL[j][m])+(1,)
    name='Tackle %d %s'%(j,m)
    mat=bpy.data.materials.get(name)
    if mat:return mat
    mat=bpy.data.materials.new(name)
    if bpy.app.version<(5,0,0):mat.use_nodes=True
    mat.diffuse_color=color
    bs=mat.node_tree.nodes.get('Principled BSDF')
    bs.inputs['Base Color'].default_value=color
    bs.inputs['Roughness'].default_value=.33 if m in ('blade','gold','band') else .47 if m!='strap' else .84
    bs.inputs['Metallic'].default_value=.73 if m in ('blade','gold','band','iron','light') else .23 if m in ('shell','shade','strap') else .06
    if m=='signal':
        bs.inputs['Emission Color'].default_value=color
        bs.inputs['Emission Strength'].default_value=2.7
    return mat
def build(scene,name):
    import bpy
    mesh=bpy.data.meshes.new(name)
    verts=[]; polys=[]; labels=[]
    for title,material,pts,index in library[name]:
        offset=len(verts)
        verts.extend(pts)
        for f in index:
            polys.append(tuple(i+offset for i in f));labels.append(KEYS.index(material))
    mesh.from_pydata(verts,[],polys)
    for m in KEYS:mesh.materials.append(swatch(m,0))
    for poly,m in zip(mesh.polygons,labels):poly.material_index=m
    mesh.update()
    obj=bpy.data.objects.new(name,mesh)
    scene.collection.objects.link(obj)
    bevel=obj.modifiers.new('Edge glint','BEVEL')
    bevel.width=.038
    bevel.segments=2
    bevel.angle_limit=.43
    return obj
def studio(ids):
    import bpy
    from mathutils import Vector,Matrix,Quaternion
    from bpy_extras.object_utils import world_to_camera_view
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.edit.use_global_undo=False
    CARDS.mkdir(exist_ok=True)
    for pos,i in enumerate(ids):
        label='%02d %s %d'%(i,NAMES[i//3],1+i%3)
        scene=bpy.context.scene if not pos else bpy.data.scenes.new(label)
        bpy.context.window.scene=scene
        scene.name=label
        scene.unit_settings.system='METRIC'
        scene.unit_settings.scale_length=.01
        scene.render.resolution_x=720;scene.render.resolution_y=360
        scene.render.resolution_percentage=100
        scene.render.engine='CYCLES';scene.cycles.device='CPU';scene.cycles.samples=6
        scene.cycles.max_bounces=2
        scene.cycles.use_denoising=True
        scene.render.threads_mode='FIXED';scene.render.threads=2
        scene.render.film_transparent=True
        scene.render.image_settings.file_format='PNG'
        scene.render.image_settings.color_mode='RGBA'
        scene.view_settings.view_transform='AgX'
        scene.view_settings.look='AgX - Medium High Contrast'
        scene.world=bpy.data.worlds.new('Sea haze')
        scene.world.color=(.38,.44,.50)
        item=build(scene,identifier(i))
        item['catalog_first']=i*4
        item['catalog_last']=i*4+3
        item['grip_cm']=[0.,0.,0.]
        angles=[9,5,12,4,12,2,4,9,5,5,12,7]
        roll=radians(angles[i//3])
        elevated=Vector((1.41 if i//3==10 else .21,-1,.218)).normalized()
        rot=elevated.to_track_quat('Z','Y')@Quaternion((0,0,1),-roll)
        data=bpy.data.cameras.new('Tackle lens')
        data.lens=94.;data.clip_start=.2;data.clip_end=1000.
        cam=bpy.data.objects.new('Card',data)
        scene.collection.objects.link(cam);scene.camera=cam
        v=[rot.inverted()@p.co.copy() for p in item.data.vertices]
        middle=Vector((0.,0.,0.))
        distance=250.
        for step in range(8):
            xy=[((p.x-middle.x)/(distance-p.z),(p.y-middle.y)/(distance-p.z)) for p in v]
            a,b=zip(*xy)
            midu=(max(a)+min(a))*.5;midv=(max(b)+min(b))*.5
            middle+=Vector((midu*distance,midv*distance,0))
            target=max((max(a)-min(a))/.89,(max(b)-min(b))/.85*2)
            distance*=target*94/36
        center=rot@middle
        cam.location=center+elevated*distance
        cam.rotation_euler=rot.to_euler()
        scale=max(x.x for x in v)-min(x.x for x in v)
        def light(label,direction,clr,energy,size):
            data=bpy.data.lights.new(label,'AREA')
            data.color=clr;data.energy=energy*scale*scale;data.shape='RECTANGLE'
            data.size=scale*size;data.size_y=scale*size*.6
            ob=bpy.data.objects.new(label,data)
            scene.collection.objects.link(ob)
            v=rot@Vector(direction)*scale
            ob.location=center+v;ob.rotation_euler=v.to_track_quat('Z','Y').to_euler()
        light('Key',(-.45,.58,.8),(1,.92,.84),14.,.87)
        light('Horizon',(.57,-.44,.42),(.55,.76,1),8.,.84)
        light('Rim',(.03,.36,-.52),(.68,.85,1),10.,.64)
        light('Edge',(-.37,-.11,-.49),(1,.57,.24),7.,.66)
        for style in range(4):
            if '--sample' in sys.argv and style:continue
            if '--portraits' in sys.argv or '--sample' in sys.argv:
                for j,m in enumerate(KEYS):item.data.materials[j]=swatch(m,style)
                scene.render.filepath=str(CARDS/('Tackle%02d.png'%(i*4+style)))
                bpy.ops.render.render(write_still=True,scene=scene.name)
        for j,m in enumerate(KEYS):item.data.materials[j]=swatch(m,0)
        if '--studio' in sys.argv:
            # Grouped at the same grip origin as the first-person rig.
            item.rotation_mode='XYZ'
            samples={
                8:((1,0,0,0),(22,0,0,0),(32,-25,-12,-33),(42,-12,-22,-8),(48,18,8,46),(57,9,22,21),(69,0,0,0),(84,0,0,0)),
                9:((1,0,0,0),(17,0,0,0),(30,-21,-29,3),(36,-36,-34,4),(48,24,18,-13),(56,12,7,9),(67,-4,-4,1),(75,0,0,0),(84,0,0,0)),
                10:((1,0,0,0),(20,0,0,0),(27,-14,12,10),(33,-32,-6,8),(38,-35,-13,-8),(45,-11,6,0),(51,16,6,-26),(67,0,0,0),(84,0,0,0)),
                11:((1,0,0,0),(21,0,0,0),(30,-12,-22,17),(37,-26,-33,13),(43,-12,-10,2),(52,28,37,-23),(58,20,25,-19),(67,-11,10,5),(77,0,0,0),(84,0,0,0))
            }
            for fr,a,b,c in samples.get(i//3,((1,0,0,0),(25,0,0,0),(38,-19,-31,7),(45,3,2,0),(54,16,38,-9),(69,0,0,0),(84,0,0,0))):
                item.rotation_euler=tuple(radians(x) for x in (a,b,c))
                item.keyframe_insert(data_path='rotation_euler',frame=fr)
            scene.frame_end=84;scene.frame_set(1)
    if '--studio' in sys.argv:
        for style in range(4):
            for m in KEYS:swatch(m,style).use_fake_user=True
        bpy.context.window.scene=bpy.data.scenes[0]
        for style,cuff in [(k,c) for k in range(4) for c in (False,True)]:
            name=gauntlet(style,cuff)
            handpiece=build(bpy.context.scene,name)
            for j,m in enumerate(KEYS):handpiece.data.materials[j]=swatch(m,style)
            handpiece.hide_render=True
            handpiece.hide_set(True)
            handpiece['purpose']='Enable for grip fitting'
            if cuff:
                handpiece.location=(-.42,6.27,-2.42)
                handpiece.rotation_euler=(0,.5,1.64)
        bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'Tackle.blend'),compress=True)
if __name__=='__main__':
    ids=[0] if '--sample' in sys.argv else range(3*len(FAMILIES))
    if '--span' in sys.argv:
        first=sys.argv.index('--span')+1
        ids=range(int(sys.argv[first]),int(sys.argv[first+1]))
    assemble(ids)
    hands()
    if '--export' in sys.argv or '--check' in sys.argv:
        for i in ids:check(identifier(i),'--export' in sys.argv)
        for k in range(4):
            for cuff in (False,True):check(gauntlet(k,cuff),'--export' in sys.argv)
    if any(x in sys.argv for x in ('--studio','--portraits','--sample')):studio(ids)
