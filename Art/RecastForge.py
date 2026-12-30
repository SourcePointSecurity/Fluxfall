"""Runtime geometry for the eight optional follow-up spells.
All authored as closed surfaces in centimeters. The positive X axis faces
downrange. RecastStage.py opens the same pivots and swatches in Blender.
"""
import sys
from math import sin,cos,tau,pi
sys.dont_write_bytecode=True
import Crown as C
from Crown import beam,pipe,oculus,rim,part,polar,column,lens,plate,band,hub,strap

DYES={
 'wire':('11192f','4843ab','b3dafe','ffccff'),
 'ember':('3a1533','b12d29','ee862d','fff181'),
 'frost':('163068','129ac4','91edfe','ffdfff'),
 'fang':('124451','11a886','aafaee','ffefbe'),
 'fount':('1c3554','25898c','80ece6','fffdfa'),
 'eclipse':('170e40','55358b','c591fa','ffddfa'),
 'nest':('153438','247335','c0ef68','ffdf80'),
 'mirror':('623533','ba6b2b','f9bf64','fff7ac')
}
def palette(key):
    return dict(zip(('ink','enamel','pearl','spark','gold'),(*DYES[key.split('_')[1]],'edaf68')))

def xpolar(x,r,a):
    return x,r*cos(a),r*sin(a)

def wire():
    part('recast_wire')
    # Broken ceramic corona. Leave the middle open so an aimed target is visible.
    for j in range(3):
        a=j*tau/3
        rim('enamel',(0,0,0),82,7,8,10,0,(a,a+1.56))
        rim('spark',(-4,0,0),80,3,2,10,0,(a+.08,a+1.48))
        rim('pearl',(4,0,0),67,3,3,9,0,(a+.5,a+1.95))
        for i in range(2):
            b=a+.6+i*.65
            beam('gold',xpolar(-6,66,b),xpolar(8,88,b),4,2,5)
        pipe('spark',[xpolar(-6,80,a+1.55),xpolar(9,87,a+1.88),xpolar(-4,62,a+1.76),xpolar(4,78,a+2.14)],[1.4,3,2,.6],5)

def ember():
    part('recast_ember')
    column('ink',[(-69,26),(-58,45),(-38,34),(-34,25)],7)
    rim('gold',(0,0,-41),38,5,4,10,2)
    # Tongues braid around a bright core rather than overlapping billboards.
    for j in range(4):
        a=j*tau/4
        h=82+31*cos(4*j)
        path=[polar(28,a,-49),polar(42,a+.35,-20),polar(27,a+.64,h*.37),polar(33,a+.81,h*.76),polar(46,a+.79,h)]
        pipe('enamel' if j%2 else 'pearl',path,[8,21,15,6,.6],6)
        pipe('spark',[polar(40,a,-44),polar(59,a+.35,-20),polar(38,a+.64,h*.4),polar(38,a+.83,h*.75)],[1.8,4,2,.5],4)
    column('spark',[(-57,19),(-12,32),(34,11,0,8,1),(89,2,7,15,1)],6)

def frost():
    part('recast_frost')
    for side in (-1,1):
        path=[(28,0,-5),(2,24*side,-19),(-26,37*side,-32),(-76,41*side,-28)]
        pipe('enamel',path,[8,15,8,.45],5)
        pipe('pearl',[(x,y,z+5) for x,y,z in path],[5,11,5,.42],4)
        beam('spark',(-6,27*side,-9),(-41,50*side,14),4,.46,5)
    # Long faceted keel with one luminous vein, swept like a skate blade.
    oculus('pearl',(0,0,0),[(-84,.5),(-28,22),(33,18),(59,.6)],5)
    pipe('spark',[(-80,0,1),(-28,0,20),(31,0,18),(62,0,0)],[1.7,6,4,.6],5)
    beam('enamel',(-9,0,1),(-74,0,64),15,.62,5)
    beam('spark',(-7,0,14),(-64,0,58),4,.46,4)

def fang():
    part('recast_fang')
    # A snarling spectral mask with a separated jaw and flared mane.
    oculus('enamel',(0,0,5),[(-67,8),(-35,37),(0,43),(22,33),(49,21)],8)
    oculus('pearl',(53,0,-3),[(-26,14),(14,19),(20,12)],7)
    oculus('ink',(71,0,4),[(-11,12),(6,9),(9,4)],6)
    oculus('ink',(33,0,-24),[(-23,18),(20,11),(29,9)],6)
    for s in (-1,1):
        pipe('ink',[(8,25*s,19),(-17,31*s,38),(-48,43*s,78)],[16,20,.7],5)
        beam('pearl',(0,32*s,30),(-44,44*s,74),11,.48,5)
        pipe('spark',[(21,28*s,23),(36,20*s,17),(42,15*s,13)],[2,7,1],5)
        beam('spark',(50,13*s,-14),(54,13*s,-41),6,.5,5)
        for j in range(4):
            p=(-4-j*5,(29-j*2)*s,24-j*16)
            tip=(-96-14*cos(j),s*(46-2*j),53-j*38)
            beam('pearl' if j%2 else 'enamel',p,tip,15,.8,5)
            beam('spark',(p[0],p[1]+12*s,p[2]),tip,3,.5,5)
    beam('gold',(34,0,23),(-11,0,50),7,2,5)
    beam('spark',(23,0,37),(-77,0,63),7,.7,5)

def fount():
    part('recast_fount')
    for j in range(3):
        a=j*tau/3
        path=[polar(12,a,-117),polar(29,a+.36,-32),polar(22,a+.75,19),polar(42,a+1,65),polar(67,a+1.15,82)]
        pipe('pearl' if j==0 else 'enamel',path,[1,14,17,9,1.3],6)
        pipe('spark',[polar(15,a,-89),polar(41,a+.36,-32),polar(37,a+.75,19),polar(47,a+1,65)],[1.4,4,2,.4],5)
        p=polar(65,a+1.29,101)
        beam('pearl',p,(p[0],p[1],127),7,.5,5)
    column('spark',[(-87,4),(-19,18),(40,11),(126,.9,13,-9,1)],6)

def eclipse():
    part('recast_eclipse')
    for m,x,r,w in [('ink',0,69,23),('enamel',-7,66,17),('pearl',-12,64,4),('spark',-14,49,4)]:
        rim(m,(x,0,0),r,w,9 if m=='ink' else 4,21,0,(.26*pi,1.74*pi))
    for s in (-1,1):
        beam('gold',(-6,31,s*51),(-4,67,28*s),10,.63,5)
        beam('spark',(-11,26,s*43),(-10,62,29*s),4,.45,5)
    lens('pearl',(0,14,0),18,19,8)
    lens('spark',(-9,14,0),13,7,8)
    rim('gold',(0,14,0),26,2,2,12,0)

def nest():
    part('recast_nest')
    for j in range(5):
        a=j*tau/5
        pipe('enamel',[polar(93,a,-151),polar(66,a+.6,-126),polar(24,a+.8,-119),polar(18,a+1.2,-44),polar(25,a+1.34,-12)],[2,8,9,7,16],6)
        beam('pearl',polar(17,a,-50),polar(51,a,-72),9,.8,5)
    oculus('ink',(0,0,0),[(-76,7),(-32,34),(22,44),(49,21)],9)
    for j in range(6):
        a=j*tau/6
        pipe('pearl' if j%2 else 'enamel',[xpolar(-69,43,a-.5),xpolar(-29,39,a-.4),xpolar(19,45,a),xpolar(70,53,a+.12)],[1.2,13,18,.81],6)
        beam('gold',xpolar(12,51,a),xpolar(3,73,a),6,.6,5)
        beam('spark',xpolar(34,36,a),xpolar(88,40,a),4,.5,5)
    lens('spark',(49,0,0),18,31,8)
    rim('gold',(53,0,0),24,4,6,12,0)

def mirror():
    part('recast_mirror')
    rim('gold',(0,0,0),57,9,8,32)
    rim('enamel',(0,0,0),43,4,12,24)
    for s in (-1,1):
        rim('spark',(5*s,0,0),54,2,3,24)
        lens('pearl',(3*s,0,0),27,12,10)
        lens('spark',(10*s,0,0),18,5,8)
    for j in range(8):
        a=j*tau/8
        def pt(r,t):return r*cos(a+t),r*sin(a+t)
        plate('pearl',0,5,[pt(42,.05),pt(67,.21),pt(92,.62),pt(55,.47)],'Mirror wing',.95)
        plate('spark',0,7,[pt(59,.30),pt(66,.30),pt(83,.53),pt(69,.45)],'Vein')
        beam('gold',xpolar(0,20,a),xpolar(0,50,a),5,2,5)
        hub('enamel',xpolar(0,48,a),5,16,7)

def build():
    C.models.clear()
    for fn in (wire,ember,frost,fang,fount,eclipse,nest,mirror):fn()
    assert list(C.models)==['recast_'+key for key in DYES]
    return C.models

if __name__=='__main__':
    build()
    C.themeof=lambda name:name
    C.colors=palette
    C.write()
