"""Canticles • Fluxfall 1.2.1 school releases.
Export centimeter-scale runtime meshes with Python or open CanticleStudio.py
in Blender for the animated display. All pivots match CanticleArt.cpp.
"""
import sys
sys.dont_write_bytecode=True
import Crown as C
from Crown import (part,loft,rim,beam,hub,jewel,polar,column,pipe,add,
                   lens,strap,plate,fit_after,X,Y,Z)
from math import tau,sin,cos,pi

# The first byte 255 is reserved for luminous inlays.
DYES={
    'relay':('172250','5262ae','8cddfb','ffbfff'),
    'skyfall':('371b38','802b2e','ed6737','ffbc49'),
    'frost':('1b3b6c','397bbf','9beaf6','ffdfff'),
    'starling':('103341','0c897a','60eec6','ffead3'),
    'surge':('113953','247fa0','99eadd','fff5ba'),
    'mirror':('241c3d','634daf','b4a0fa','ffd9fa'),
    'briar':('133a33','27864e','a8e74a','ffe892'),
    'sun':('432032','bb5c32','f6bd55','ffefa4')
}
def palette(key):
    tag=key.split('_')[1]
    row=DYES['starling' if tag=='wing' else tag]
    return dict(zip(('ink','enamel','pearl','spark','gold'),(*row,'efb968')))

def relay():
    part('canticle_relay')
    column('enamel',[(-46,1.),(-9,20),(13,17),(36,.7)],7)
    for j in range(5):
        a=j*tau/5
        pipe('gold',[polar(9,a,-22),polar(20,a,-7),polar(17,a,14),polar(9,a,26)],[1.4,2.4,2.,.8],5)
        beam('spark',polar(21,a,-5),polar(28,a,9),2.4,.8,5,'Lightning thorn')
    for j in range(3):
        a=j*tau/3
        rim('pearl',(0,0,4),37,4,4,9,2,(a,a+1.6),'Insulator')
        rim('spark',(0,0,5),38,1.6,1.8,9,2,(a+.11,a+1.35),'Current')
        beam('ink',polar(17,a,4),polar(36,a,4),3,2,5)
        beam('spark',polar(35,a,4),polar(50,a,11),5,.6,5,'Discharge')

def skyfall():
    part('canticle_skyfall')
    column('spark',[(-47,4),(-9,40),(10,38),(48,12),(79,3)],10)
    for j in range(8):
        a=j*tau/8
        end=66+18*cos(j*1.8)
        for material,base,r in [('enamel',34,15),('ink',42,12),('gold',47,5)]:
            beam(material,polar(base*.72,a,-26),polar(base,a,8),r*.51,r,5,'Magma keel')
            beam(material,polar(base,a,8),polar(base*.95,a+.31,end),r,r*.11,5,'Swept mantle')
        pipe('spark',[polar(44,a+.13,11),polar(47,a+.31,end*.86),polar(26,a+.5,end+29)],[3.1,2.9,.5],5)
        beam('pearl',polar(49,a,5),polar(60,a+.16,27),5,.6,4)
    rim('gold',(0,0,-7),48,4,3.7,24,2)
    rim('spark',(0,0,-4),48,2.4,2,24,2)

def frost():
    part('canticle_frost')
    # A leaning cluster with inset, luminous fishbone veins.
    column('enamel',[(0,20),(33,38),(131,21,-18,0,1),(173,.9,-22,0,1)],6)
    for s in (-1,1):
        beam('pearl',(1,10*s,12),(15,35*s,58),16,13,5)
        beam('pearl',(15,35*s,58),(29,43*s,99),13,.7,5)
        beam('spark',(17,32*s,47),(26,38*s,89),2.7,.46,4)
        for j in range(3):
            z=48+j*24
            beam('spark',(36-j*8,0,z),(22-j*6,19*s,z+19),2.4,.91,4)
    pipe('spark',[(32,0,16),(39,0,33),(2,0,131),(-19,0,168)],[2,3,2,.48],5)
    rim('gold',(0,0,11),34,4,4,12,2)
    rim('spark',(0,0,6),31,3,3,12,2)

def starling():
    part('canticle_starling')
    C.oculus('ink',(0,0,0),[(-24,2),(-12,7),(0,10),(9,8.5),(16,3)],10,'Keel')
    C.oculus('enamel',(0,0,5),[(-21,2),(-6,8),(7,8),(16,4)],10,'Back')
    C.oculus('pearl',(0,0,7),[(7,4),(12,7),(18,6),(21,3)],10,'Hood')
    beam('gold',(18,0,6),(25,0,4),3.4,1.9,6)
    beam('gold',(25,0,4),(24,0,.8),1.94,.23,6)
    for s in (-1,1):
        hub('ink',(17,s*5,7),2.5,3,8,Y)
        hub('spark',(17,s*6.5,7),1.3,.57,8,Y)
        beam('gold',(16,s*5.4,9),(5,s*8.5,13),1.8,.2,5,'Brow plume')
        pipe('gold',[(6,s*5,-6),(-6,s*6,-4),(-20,s*3,1)],[1.34,1.22,.48],5)
        hub('gold',(0,s*7.1,3),5,4,10,Y)
        beam('spark',(-6,s*5,11),(-26,s*3,7),1.37,.17,5)
    for j in range(-2,3):
        beam('pearl' if j%2 else 'enamel',(-13,j*1.64,3),(-36+abs(j)*3,j*5,6),3.58,.23,5)
        beam('spark',(-26,j*3.82,6),(-33+abs(j),j*4.8,6.5),.94,.15,4)
    for s in (-1,1):
        part('canticle_wing_l' if s<0 else 'canticle_wing_r')
        def p(x,y,z):return x,y*s,z
        pipe('gold',[p(0,0,0),p(9,16,4),p(5,29,8),p(-5,41,9)],[3,4,2.4,.32],6,'Leading spar')
        for j in range(7):
            root=(3.+5*sin(j*.59),3+j*4.3,.37+j*1.24)
            x,y,z=root
            q=p(x,y,z)
            a=p(x-10,y+5+j*1.14,z+2.1)
            b=p(-27+j*.54,y+6+j*2.91,z+6.-j*.7)
            beam('enamel' if j%2 else 'ink',q,a,3.44,4.12,5,'Covert')
            beam('pearl' if j%2 else 'enamel',a,b,4.13,.31,5,'Primary')
            beam('spark',add(a,p(-1,2.68,1)),b,1.04,.15,4,'Barb')
        pipe('spark',[p(2,2,2),p(11,16,6),p(6,28,10),p(-5,41,9)],[.72,1.28,.94,.26],5)

def surge():
    part('canticle_surge')
    for j in range(-4,5):
        a=j/4.
        y=j*22
        z=39.*(1.-a*a)-31.
        end=(-31+25*a*a,y*1.03,z+48)
        pipe('enamel',[(24,y,-47),(11,y,z+7),(-6,y,z+41),end],[12,19,15,1.4],6)
        pipe('pearl',[(31,y,-36),(26,y,z+11),(2,y,z+49),end],[3,8,6,.4],6)
        beam('spark',(30,y,z+8),(0,y,z+50),2,.47,5)
    pipe('gold',[(21,j*22,38.*(1.-(j/4.)**2)-6) for j in range(-4,5)],3.,5)
    pipe('spark',[(22,j*22,38.*(1.-(j/4.)**2)+1) for j in range(-4,5)],2.37,5)

def mirror():
    part('canticle_mirror')
    # Two-sided relief, visible from outside and from behind the shield.
    plate('ink',0,6,[(0,-42),(-26,-13),(-22,19),(0,32),(22,19),(26,-13)])
    for s in (-1,1):
        plate('enamel',s*3.3,2,[(0,-36),(-22,-12),(-17,17),(0,29),(17,17),(22,-12)])
        rim('gold',(s*5,0,0),18,3,3,18)
        rim('spark',(s*5.5,0,0),13,2,2,14)
        jewel('pearl',(s*6,0,0),8,14,6,5)
        jewel('spark',(s*9,0,0),4,9,3,5)
        for side in (-1,1):
            beam('gold',(s*6,0,-37),(s*6,side*23,-12),1.89,1.4,5)
            beam('spark',(s*6,0,27),(s*6,side*18,16),1.8,.7,5)

def briar():
    part('canticle_briar')
    knots=[(0,0,0),(-11,1,28),(6,0,71),(0,-3,107),(24,3,124)]
    pipe('ink',knots,[12,15,9,6,1.9],7,'Cane')
    pipe('spark',[(11,0,0),(6,1,30),(15,0,70),(6,-3,105),(24,3,124)],[2.24,3,2,1,.48],5)
    for j in range(5):
        a=j*tau/5
        tip=polar(47,a+.22,81+19*cos(a))
        root=polar(15,a,32)
        mid=polar(40,a,49)
        beam('enamel',root,mid,6,12,5,'Leaf')
        beam('pearl',mid,tip,12,.62,5,'Leaf tip')
        beam('spark',polar(49,a,48),tip,2.4,.28,4)
        beam('gold',mid,polar(58,a,46),4,.57,4)
    jewel('gold',(22,2,123),16,18,27,6)
    jewel('spark',(34,2,123),11,13,12,6)
    rim('enamel',(23,3,125),24,5,7,12)
    rim('spark',(27,3,125),24,1.6,2,12)

def sun():
    part('canticle_sun')
    rim('enamel',(0,0,0),51,3.75,6,36)
    rim('spark',(-3,0,0),47,1.55,2,36)
    rim('gold',(-1,0,0),54,2.25,3,36)
    for i in range(8):
        a=tau*i/8
        def face(r,t=0):return cos(a+t)*r,sin(a+t)*r
        plate('gold',0,6,[face(54),face(61,-.09),face(87 if i%2 else 72),face(61,.09)])
        plate('spark',-3,3,[face(45),face(55,-.055),face(66),face(55,.055)])
        rim('pearl',(0,0,0),61,2,2,5,0,(a+.15,a+.62))

def build():
    C.models.clear()
    for fn in (relay,skyfall,frost,starling,surge,mirror,briar,sun):fn()
    assert len(C.models)==10
    return C.models

if __name__=='__main__':
    build()
    C.themeof=lambda name:name
    C.colors=palette
    C.write()
