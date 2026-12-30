"""Bond Arts. Five mechanical signs authored in centimeters with +X forward.
Use the same recipes in the animation gallery and the runtime mesh export.
"""
import sys
sys.dont_write_bytecode=True
from math import sin,cos,pi,tau,isfinite
import Crown as C
from Crown import part,rim,jewel,hub,plate,beam,pipe,box,oculus,shine

DYES={
 'faro':('311d2d','923d31','f58d31','ffda73'),
 'gasket':('102842','096864','75ed68','ffe688'),
 'nori':('32193f','ac3c66','f992cd','ffe1df'),
 'cirrus':('112442','235bb2','67dcfe','ffe8bd'),
 'tock':('251449','673bb2','ba82fa','ffcdff')
}
titles=('Gatehouse','Clockfire','Springwell','High dive','Storm hop')
def palette(name):
    return dict(zip(('ink','enamel','pearl','spark','gold'),(*DYES[name.split('_')[1]],'e2a551')))

def face(k,coords,s=1,x=1.6,d=2.4,draft=.9):
    plate(k,x,d,[(y*s,z) for y,z in coords],shrink=draft)

def rivet(y,z,r):
    hub('ink',(2.7,y,z),r,1.5,8)
    jewel('spark',(3.55,y,z),r*.68,r*.68,1.3,6)
def arc(a,b):
    return a*cos(b),a*sin(b)
def faro():
    # Enameled shield with two coiled horns, a central boss and three gates.
    shape=[(-13,7),(0,12),(13,7),(10,-8),(0,-16),(-10,-8)]
    face('ink',shape,x=0,d=5)
    for k,x,w in [('gold',2.7,.92),('enamel',3.2,.81)]:
        face(k,[(y*w,z*w) for y,z in shape],x=x,d=1.6)
    for s in (-1,1):
        path=[(2,s*6,7),(2,s*13,14),(2,s*21,10),(3,s*20,0),(4,s*15,1),(4,s*16,6)]
        pipe('pearl',path,[3,4,3.6,2.45,1.56,.37],7,'Horn')
        pipe('spark',[(x+2.71,y,z+.5)for x,y,z in path[:4]],[.7,.76,.68,.19],5)
        face('gold',[(1,-12),(9,-4),(7,-7),(1,-14)],s,x=4.3,d=.97)
    for j in (-1,0,1):
        box('ink',4.1,j*5,1,2.3,4.25,10.2)
        box('spark',5.28,j*5,1,.75,1.95,8.73-abs(j)*2.)
    jewel('gold',(5.,0,-5.),3,3,2.6)
    jewel('spark',(6.23,0,-5.),1.81,1.81,1.34)

def gasket():
    # Two nested rings, ten castellations and three loaded chambers.
    hub('ink',(0,0,0),14.,5.4,20)
    rim('gold',(3.1,0,0),14.1,2.,1.6,20)
    rim('pearl',(3.6,0,0),12.7,.84,1.5,20)
    for i in range(10):
        a=i*tau/10.
        def p(r,t):return arc(r,a+t)
        face('enamel',[p(12,-.245),p(17.7,-.121),p(17.7,.121),p(12,.245)],x=0,d=5)
        face('spark',[p(15,-.085),p(16.2,-.077),p(16.2,.077),p(15,.085)],x=2.7,d=.7)
    for i in range(3):
        a=i*tau/3+pi/2
        y,z=arc(7.27,a)
        hub('enamel',(3.7,y,z),4.67,3.8,10)
        rim('gold',(5.71,y,z),4.82,.95,1.4,10)
        jewel('pearl',(5.56,y,z),3.58,3.58,4.3,10)
        jewel('spark',(7.46,y,z),1.91,1.91,1.7,8)
    rivet(0,0,2.36)

def nori():
    # A refill bulb nested in a pink water lily. The cross is legible
    # even when the sign is only 26 pixels across.
    for s in (-1,1):
        for j in range(3):
            q=10.-j*1.6
            stem=[(0,0,-9),(0,s*q,-5+j*5.),(-1,s*(18-j*2),-6+j*8.)]
            pipe('enamel',stem,[3.,5.,.51],6,'Lotus')
            pipe('pearl',[(x+1.9,y,z+2.2) for x,y,z in stem],[1.85,2.9,.22],5)
            rivet(s*(15-j*1.9),-6+j*7.,1.65)
    face('gold',[(0,-13),(9,-7),(11,2),(0,17),(-11,2),(-9,-7)],x=1.74,d=4)
    face('ink',[(0,-11),(8,-6),(9,2),(0,14),(-9,2),(-8,-6)],x=4.2,d=2.65)
    box('spark',5.91,0,0,2.1,4.,14.)
    box('spark',6.12,0,0,2.1,13.,4.)
    jewel('pearl',(1.5,0,-14),4.24,3.64,5.,8)

def cirrus():
    # A split falcon sight pointing toward the exposed target.
    rim('ink',(0,0,3),9.6,5.2,6.,12)
    rim('pearl',(2.2,0,3),8.17,2.1,2.54,12)
    rim('spark',(3.48,0,3),6.6,1.37,1.45,12)
    for s in (-1,1):
        for j in range(3):
            q=16.-j*4.5
            shape=[(4.,7.-4.*j),(14.,q-1.),(25.-j*2.32,q+1.45),(15.,q-5.),(4.,3.-4.*j)]
            face('enamel' if j==1 else 'gold',shape,s,x=-1.4+j,d=3.)
            face('pearl',[(5.,6.-4.*j),(15.,q-2.),(22.-j*2.32,q+.16),(14.,q-3.6)],s,x=.42+j,d=1.44)
        face('gold',[(0,-18),(11,-4),(0,-7)],s,x=1.3,d=4.7)
        face('spark',[(0,-15),(8,-6),(0,-9)],s,x=4.25,d=1.6)
        rivet(s*9.6,4.7,1.38)
    jewel('spark',(0,0,3),3.1,3.1,5.)
def tock():
    # Long split ears brace a crooked discharge rail.
    for s in (-1,1):
        face('ink',[(3,0),(6,17),(13,23),(14,11),(9,-2)],s,x=0,d=5.)
        face('enamel',[(5,2),(8,16),(12,20),(12,11),(8,0)],s,x=2.7,d=1.84)
        face('pearl',[(7,5),(9,15),(11,17),(10,10)],s,x=4.1,d=1.1)
        rim('gold',(0,0,-4),13.7,2.2,3.8,11,0,
            (-.71,1.06)if s==1 else(pi-1.06,pi+.71))
        rivet(s*12.62,-4,2.64)
    for k,x,d,m in [('ink',0.,5.,1.2),('pearl',3.,2.,1.),('spark',4.3,1.,.69)]:
        for shape in [[(-9,-5),(-1,10),(6,9),(1.,-5)],[(9,0),(-.25,-17),(-5,-16),(-1,0)]]:
            face(k,[(y*m,z*m) for y,z in shape],x=x,d=d)
    for s in (-1,1):shine('spark',4.4,s*16.5,1.6,3.4,4,.26)
def build():
    C.models.clear()
    for tag,shape in zip(DYES,(faro,gasket,nori,cirrus,tock)):
        part('bond_'+tag)
        shape()
    return C.models

if __name__=='__main__':
    build()
    C.themeof=lambda name:name
    C.colors=palette
    C.write()
    for key in C.models:
        path=C.OUT/(key+'.tri')
        values=[list(map(float,line.split())) for line in path.read_text().splitlines()]
        assert 140<len(values)<2400
        assert len(set(tuple(row[:3]) for row in values))==5
        for row in values:
            assert len(row)==12 and all(isfinite(x) and abs(x)<30 for x in row[3:])
            a,b,c=(row[h:h+3] for h in (3,6,9))
            area=C.cross(C.sub(b,a),C.sub(c,a))
            assert C.dot(area,area)>1.e-8,key
    print('Bond Arts geometry PASS')
