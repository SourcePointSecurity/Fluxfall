"""Rear instrument textures cut as model-space geometry in the Glassworks set."""
from GlassParts import *
import GlassParts as kit
def touch(k):
    kit.active=library[k]
    kit.transform=lambda p:p
def scribe(m,p,q,r=.047):
    beam('Incision',m,p,q,r,r*.37,4)
def stamp(x,y,z,s,w,tag,m):
    normal=mul(Y,s)
    dpad('Tablet','black',(x,s*(y-.18),z),X,normal,w,1.23,.52,.21)
    for j in range(14):
        box('steel' if j<10 else m,x-.4*w+.129*j,s*(y+.09),z,.048 if j%3 else .096,.054,.69 if j%2 else .83,label='Barcode')
    for j,num in enumerate(tag):
        a=x+w*.39-(len(tag)-1-j if s>0 else j)*.72
        bits=[119,36,93,109,46,107,123,37,127,111][int(num)]
        for k,(u,v,h) in enumerate([(0,1,1),(-1,.5,0),(1,.5,0),(0,0,1),(-1,-.5,0),(1,-.5,0),(0,-1,1)]):
            if bits&(1<<k):
                box(m,a+u*.23*s,s*(y+.1),z+v*.4,.49 if h else .09,.063,.082 if h else .31,label='Serial')
def finish():
    touch('duet_frame')
    # Manufacturer's lozenge and lock teeth. Primarily seen in the left hand.
    for s in sides:
        stamp(-2.52,3.191,3.77,s,5.41,'808','silver')
        dpad('Bolt carrier','black',(9,s*2.898,4.196),X,mul(Y,s),14.33,.58,.14,.1)
        for j in range(9):
            box('silver' if j==7 else 'steel',2.91+j*.656,s*2.99,4.18,.33,.09,.34,rot=(14,0,0),label='Lock tooth')
        dpad('Wire','brass',(12.26,s*2.99,4.2),X,mul(Y,s),6.31,.14,.1,.05)
        # Forged palm shroud and overmold, grooved brass escutcheon.
        for j in range(2):
            a=-4.18+j*3.22
            beam('Undercut','steel',(a,s*2.173,-2.47),(a-1.87,s*2.173,-9.97),.088,.103,5)
        dpad('Lock-pin','black',(-3.12,s*2.21,-1.08),X,mul(Y,s),2.76,1.56,.44,.25)
        for j in range(3):
            box('brass',-3.82+j*.66,s*2.451,-1.1,.394,.07,.665,rot=(16,0,0))
        # A bowed, folding guard. Gentle scallops on the underframe.
        station('gun',[(.06,.45*s,-4.81,.41,.58,.093),(1.7,.54*s,-5.32,.48,.59,.114),(3.84,.61*s,-5.19,.44,.53,.11),(5.26,.51*s,-4.27,.39,.81,.1)],'Guard')
        for j in range(2):
            scribe('steel',(5.95+j*.31,s*3.354,.426),(6.811+j*.12,s*3.37,.489),.035)
        box('black',-4.81,.84*s,-11.62,3.14,.81,1.48,.19)
    # Rear lock bits and catch that frame the player's thumb.
    station('black',[(-8.05,0,.5,3.25,1.75,.28),(-7.31,0,.34,4.13,2,.41),(-5.24,0,-.83,4.15,3.21,.54)],'Web')
    for j in range(4):
        box('steel' if j else 'brass',-8.093,0,.11+.241*j, .146,2.13-j*.31,.103)
    touch('duet_action')
    for s in sides:
        # Rear sight windage cylinder, threaded steel and machined slot.
        p=(-5.14,2.89*s,9.1)
        tube('black',p,.59,.75,1,12)
        for j in range(3):
            tube('steel',add(p,(0,s*(.08+.112*j),0)),.616,.06,1,12)
        bolt(add(p,(0,s*.38,0)),mul(Y,s),.43,'brass')
        # Ribbed outer flange around the rear slide window.
        panel('Brace','cobalt',(-8.49,2.33*s,6.671),(.9,.5*s,0),Z,1.31,2.48,.61,.35)
        rivet=(-8.94,2.63*s,6.772)
        beam('Brace','gun',add(rivet,(.33,-s*.36,0)),rivet,.38,.32,8)
        beam('Brace','brass',rivet,add(rivet,(-.06,s*.06,0)),.198,.206,6)
        box('silver',-3.42,s*2.173,8.639,3.28,.13,.135,rot=(0,0,16),label='Glint')
        for j in range(2):
            scribe('silver',(-7.14+.26*j,s*3.388,7.16),(-6.29+j*.32,s*3.43,7.59))
        # Parallax lines extend toward the front sight.
        dpad('Glint','silver',(13.45,s*1.31,7.995),X,Z,6.45,.125,.11,.042)
        dpad('Lock','gun',(4.98,s*1.31,8.244),X,Z,4.25,.44,.22,.072)
    for j in range(10):
        x=3.314+j*.38
        box('brass' if j==2 else 'steel',x,0,8.658-.06*(x-3.314),.151,1.657,.184,rot=(-3,0,0))
    touch('hailstone_frame')
    # Angular depth arcs on the aft armor and a valved upper cylinder.
    for s in sides:
        box('black',-11.61,s*3.976,1.55,.92,1.54,1.89,.31)
        tube('brass',(-12.05,s*3.98,1.55),.58,.46,0,10)
        bolt((-12.28,s*3.98,1.55),(-1,0,0),.37)
        # Plate bevel climbs from bottom of jacket to the signal repeater.
        station('jade',[(-11.96,s*3.66,4.46,1.36,1.88,.36),(-10.87,s*3.82,4.51,2.24,3.26,.55),(-9.41,s*3.79,4.4,1.81,3.2,.45)],'Flank')
        for j in range(4):
            box('steel',-11.96,s*(3.246+.26*j),4.984-.35*j,.22,.29,.16,rot=(0,0,23*s))
        box('black',-10.77,s*4.723,3.81,1.11,.47,3.31,.17,rot=(11,0,0))
        for j in range(3):box('brass' if j==1 else 'silver',-10.76+j*.083,s*4.97,3.18+j*.49,.71,.143,.204,rot=(11,0,0))
        # Rear iron legs are divided by an index inlaid on the shoulder.
        dpad('Range','gun',(-6.174,s*3.37,8.26),Y,(-1,0,0),1.28,1.97,.53,.31)
        bolt((-6.46,s*3.41,8.419),(-1,0,0),.46,'brass')
        dpad('Leg','steel',(-1,s*3.15,6.61),X,mul(Y,s),4.77,.91,.47,.24)
        for j in range(4):
            box('black',-2.61+.91*j,s*3.42,6.6,.53,.11,.52,rot=(21,0,0))
        # Two conduits carry power from the drum to the feed throat.
        wire('brass',[(17.74,s*4.67,4.26),(19.01,s*4.92,4.43),(22.36,s*4.46,4.1),(24.81,s*4.39,3.94)],.273,7)
        tube('gun',(21.25,s*4.69,4.21),.48,1.17,0,8)
        # Milled light guide near the chamber.
        beam('Risk','gun',(40.67,s*4.16,4.33),(44.77,s*5.84,6.75),.62,.66,7)
        stamp(11.63,5.868,4.09,s,5.64,'036','brass')
        scribe('silver',(5.65,s*5.558,5.22),(6.93,s*5.532,5.453))
        scribe('silver',(5.91,s*5.477,5.47),(6.63,s*5.536,5.64))
    # A polished triangular badge under the peep. Blank inset ring to protect the aim ray.
    dpad('Patent','black',(-9.66,0,6.441),Y,(-1,0,0),5.19,1.41,.538,.276)
    for s in sides:
        for j in range(4):
            box('brass' if j==0 else 'steel',-9.951,(1.95-.35*j)*s,6.467,.126,.183,.738,rot=(0,0,s*18))
    number('silver',-9.938,0,6.439,'36',.452)
    for s in sides:
        box('brass',-11.82,s*2.54,4.732,.45,1.38,.408,.14,rot=(0,0,35*s))
    # Restrained vertical highlights around the visible rear dome.
    for j in range(12):
        a=j*30+15
        beam('Graver','brass',polar((-12.124,0,2.11),3.561,a),polar((-12.273,0,2.11),3.561,a),.108,.079,5)
    touch('hailstone_mag')
    # Caps are seen on the loaded weapon and during ejection.
    for s in sides:
        x=12+6.67*s
        tube('black',(x,0,-9.49),2.33,.37,0,10)
        tube('brass',(x+s*.18,0,-9.49),1.55,.38,0,8)
        arc('gun',(x+s*.36,0,-9.49),1.24,.86,.097,8)

