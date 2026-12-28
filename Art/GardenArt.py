"""Fluxfall • horticulture and solar magic. Coordinates use centimeters.
Run next to Crown.py. GardenStudio.py bakes these same meshes into Blender.
"""
import sys, math
sys.dont_write_bytecode=True
from pathlib import Path
import Crown as C
from Crown import (add,sub,mul,unit,cross,X,Y,Z,part,loft,beam,hub,rim,arc,
    column,jewel,pipe,plate,polar,lens,shine,fit_after,wrist)
from math import pi,tau,sin,cos,sqrt,radians

HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
GARDEN={'carbon':'102931','root':'513037','brass':'e68d46','gold':'fed984','celadon':'158759',
        'bud':'70c931','vein':'b9fd50','ivory':'f1f3b5','petal':'f78551','glow':'ffb66c'}
SOLAR={'carbon':'141831','root':'30264b','brass':'cc744d','gold':'fad477','celadon':'4884bc',
       'bud':'e06735','vein':'a8eaff','ivory':'fef2cd','petal':'e6b055','glow':'fff78a'}
def palette(k): return SOLAR if 'sun' in k or 'facet' in k or k=='focus8' else GARDEN
def rad(a,r,z):return (r*cos(a),r*sin(a),z)
def clock(r,a,x):return (x,r*cos(a),r*sin(a))

def bract(a,bend,r0,span,h,z,w,mat,detail=True):
    # A ridged leaf with leading and trailing edge bevels. 
    body=[];mid=[]
    for n in range(7):
        u=n/6;t=a+bend*u
        r=r0+span*(u+.13*sin(pi*u))
        p=rad(t,r,z+h*u+span*.18*sin(u*pi))
        v=rad(t+pi/2,w*(.062+.938*sin(pi*u)**.74),0)
        normal=unit(rad(t,-h,span))
        d=mul(normal,w*(.09+.25*sin(pi*u)))
        body.append([add(p,v),add(p,d),sub(p,v),sub(p,mul(d,.65))])
        mid.append(add(p,d))
    loft('Folded lance',mat,body)
    if detail:pipe('vein',mid[1:6],[.28,.35,.34,.25,.10],5,'Phloem')

def stem():
    part('garden_stem')
    column('carbon',[(1,14),(2,21),(4,21),(7,14),(11,12)],12)
    for z,r in ((6,17),(11,13),(74,13),(81,18)):
        rim('brass',(0,0,z),r,2.2,3,14,2)
    column('celadon',[(7,10),(19,9),(53,6),(68,10),(76,11),(87,7),(91,2)],9)
    for k in range(5):
        a=tau*k/5
        pipe('root',[rad(a+i*.21,11.5+2.5*cos(i*.4),7+8*i)for i in range(10)],
             [3.1,2.9,2.5,2.5,2.1,1.8,1.7,1.7,1.5,1.25],6,'Twining root')
        pipe('vein',[rad(a+i*.21,13+2.5*cos(i*.4),7+8*i)for i in range(10)],.52,5,'Sap')
        bract(a,.36,4,24,33+8*(k%2),5,7.6,'celadon' if k%2 else 'bud')
        bract(a+1.17,-.23,7,10,25,48,4.2,'brass',False)
        beam('gold',rad(a+1,10,44),rad(a+1.1,27,64),2.5,.22,5,'Thorn')
        for j in (0,1):
            p=rad(a+.5+j,12,26+j*35)
            hub('gold',p,2.,1.9,7,rad(a+.5+j,1,0))
    rim('glow',(0,0,12.5),13.2,1.,1.5,16,2)
    rim('glow',(0,0,77),14.8,1.4,2.1,16,2)

def flower():
    part('garden_crown')
    column('root',[(-8,8),(0,17),(6,17),(18,10)],10)
    for k in range(8):
        a=k*tau/8
        bract(a,.52,8,28+2*(k%2),23+10*(k%2),0,9.6,'bud' if k%2 else 'celadon')
        bract(a+.29,-.3,10,10,27,4,6.3,'petal' if k%2 else 'gold',False)
        beam('brass',rad(a,11,1),rad(a,18,-6),2.7,.6,6,'Husk')
        beam('vein',rad(a,10,11),rad(a+.26,17,34),.68,.48,5,'Filament')
        hub('glow',rad(a+.26,17,34),2.,2.7,7,Z,'Pollen')
    column('glow',[(4,5),(13,13),(23,10),(34,4),(36,1.1)],9)
    for k in range(5):
        a=k*tau/5
        bract(a,.22,9,2.6,22,11,6,'ivory',False)
    for z,r in ((-2,16),(1,18),(19,13)):
        rim('brass',(0,0,z),r,1.2,1.5,16,2)

def facet():
    part('garden_facet')
    plate('carbon',0,.86,[(-.36,0),(1.3,-4.2),(2.4,0),(1.3,4.2)],'Rear vane',.9)
    plate('brass',-.35,.76,[(-.86,0),(1.3,-3.85),(2.0,0),(1.3,3.85)],'Sun vane',.93)
    plate('glow',-.78,.30,[(-.54,0),(1.02,-3.05),(1.66,0),(1.02,3.05)],'Flash',.96)
    for s in (-1,1):
        beam('gold',(-.38,1.05,.64*s),(-.3,2.95,3.43*s),.28,.064,6,'Gnomon')
    jewel('vein',(-.66,.86,0),.54,.81,.9,6)
    jewel('ivory',(-1.1,.89,.19),.19,.34,.19,5)

def iris(solar):
    if solar:
        shine('brass',0,0,0,2.85,8,.0,.45)
        shine('glow',-.39,0,0,2.48,4,.0,.36)
        arc('gold',(-.25,0,0),1.29,.26,.63)
        jewel('vein',(-.7,0,0),.72,.72,.71,8)
    else:
        for k in range(3):
            a=tau*k/3
            v=lambda r,t: (r*cos(t+a),r*sin(t+a))
            plate('celadon',.1,.57,[v(.18,0),v(1.39,-.69),v(3.18,0),v(1.39,.57)],'Leaf')
            plate('vein',-.11,.32,[v(.49,.06),v(1.19,-.29),v(2.76,.06),v(1.42,.31)],'Keel')
            beam('gold',(-.37,*v(.63,0)),(-.48,*v(2.85,0)),.15,.044,5,'Nerve')
        jewel('glow',(-.35,0,0),.91,.91,.8,6)
def dial(solar):
    for k in range(3):
        a=k*120
        arc('gold',(0,0,0),4.2,.42,.54,14,a+6,a+103)
        arc('glow',(-.22,0,0),4.08,.21,.44,12,a+6,a+93)
        t=radians(a)
        jewel('vein',clock(3.95,t,0),.62,.66,.82,6)
        if solar:
            for i in range(6):
                p=t+.26+i*.22
                beam('ivory',clock(4.45,p,-.11),clock(5.09-(i%2)*.27,p,-.11),.10,.069,5)
        else:
            for i in range(3):
                p=t+.48+i*.29
                beam('bud',clock(4.06,p,-.19),clock(5.24,p+.23,-.36),.33,.038,6,'Leaf spine')
def charm(solar=False):
    part('focus8' if solar else 'focus7')
    hub('carbon',(.09,0,0),1.82,.72,20)
    hub('root',(.25,0,0),2.08,.44,24)
    arc('brass',(.36,0,0),2.18,.21,.35,32)
    arc('gold',(.48,0,0),2.12,.09,.13,36)
    hub('carbon',(.44,0,0),1.95,.21,24)
    arc('celadon',(.56,0,0),1.88,.08,.11,32)
    arc('ivory',(.58,0,0),1.70,.035,.09,40)
    for k in range(36):
        t=k*tau/36
        beam('gold' if k%3==0 else 'brass',clock(2.07,t,.55),clock(1.76 if k%3==0 else 1.89,t,.55),.033,.027,6,'Index')
        if not k%6:
            hub('carbon',clock(1.96,t,.59),.115,.12,7)
            hub('ivory',clock(1.96,t,.64),.078,.098,7)
    if solar:
        for i in range(12):
            t=i*pi/6
            def r(length,ang=0):return (length*cos(t+ang),length*sin(t+ang))
            plate('gold' if i%2 else 'brass',.66,.27,[r(.74,-.22),r(1.53,-.09),r(1.56,.13),r(1.03,.21)],'Aperture',.95)
            beam('glow',clock(.97,t,.77),clock(1.46,t,.77),.058,.03,6)
        arc('gold',(.82,0,0),.97,.13,.17)
        lens('celadon',(.78,0,0),.83,.54,14)
        shine('glow',1.08,0,0,.78,4,0,.1)
        jewel('ivory',(1.17,0,0),.22,.22,.16,6)
    else:
        for k in range(5):
            a=k*tau/5+pi/10
            v=lambda r,t:(r*cos(a+t),r*sin(a+t))
            plate('brass',.64,.23,[v(.09,.06),v(.89,-.55),v(1.63,0),v(.98,.53)],'Petal')
            plate('celadon',.78,.14,[v(.21,.02),v(.88,-.39),v(1.47,0),v(.96,.39)],'Enamel')
            plate('vein',.87,.12,[v(.56,.01),v(.91,-.18),v(1.34,0),v(.96,.16)],'Leaf')
            beam('ivory',clock(.36,a,.94),clock(1.34,a,.94),.041,.017,5)
            jewel('glow',clock(1.43,a+.56,.74),.10,.12,.28,7)
        arc('gold',(.89,0,0),.54,.108,.26)
        jewel('petal',(1.,0,0),.43,.46,.47,9)
        jewel('ivory',(1.19,.06,.11),.1,.10,.18,6)
def build(worn=True):
    C.models.clear()
    stem();flower();facet()
    for i in range(2):
        tag='sun' if i else 'seed'
        part('garden_'+tag+'_heart');iris(i)
        part('garden_'+tag+'_orbit');dial(i)
        charm(i)
        if worn:fit_after(0,lambda x,y,z:wrist((x,y,z)))
    return C.models
def main():
    build()
    C.colors=lambda k:palette(k)
    C.themeof=lambda k:k
    C.OUT=OUT
    C.write()
if __name__=='__main__':main()
