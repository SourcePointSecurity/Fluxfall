"""Additional fittings for the seven Battalion roles. All units are centimetres.
Each relief is authored around the original floating joints and optical signals."""
from PursuitForge import plate,bridge,hub,side,octo,sides
roles=(7,9,10,15,16,18,19)
labels=('sentinel','harvester','mender','bastion','scorpion','sapper','monk')
def jitters(t):
    return {7:6,9:20,10:16,15:12,16:11,18:5,19:4}[t]
def shoulder(r,t):
    large=t in (7,15)
    # Left and right registers have deliberately different paint orders.
    y=9.5 if large else 7.3
    plate('raised',14.,3.8,[(-y,-5.25),(y,-5.25),(y*.65,-11.1),(-y*.68,-11.1)],'Folded shoulder tag',.96)
    r.stripe('left',16.01,-.47*y,-7.83,.54*y,2.8,1.31)
    r.vent('right',16.01,.32*y,-7.83,.67*y,2.8,3,1.3)
    if t in (9,10,15,16):
        # Articulation stops under the main cap and a visible service pin.
        for s in sides:
            y=s*(14.92 if large else 11.86)
            side('raised',.2,y,-3.3,16,3.32,9.7,2.14,'Knuckle stop')
            hub('link',(.2,y+1.7*s,-3.3),3.47,1.71,8,(0,1,0),'Hinge')
            hub('badge',(.2,y+2.58*s,-3.3),2.33,.63,6,(0,1,0),'Key')
def head(r,t):
    if t==7:
        for s in sides:
            bridge('raised',s,15.95,5.7,[(8,3),(11,16),(17,13),(18,4),(14,-3)],'Sentinel cheek')
            bridge('badge',s,18.97,.42,[(11,6),(16,10),(14,5),(11,3)],'Guard notch')
        plate('link',17.5,3,[(-7,3),(7,3),(5,-3),(-5,-3)],'Mouth seal')
        r.vent('scratch',19.14,0,.1,9,3.8,5,0)
    elif t==9:
        for s in sides:
            bridge('raised',s,17.58,3.89,[(4,5),(15,9),(14,2),(7,-6)],'Scythe socket')
            bridge('badge',s,19.64,.5,[(6,4),(14,8),(10,4),(6,2)],'Crossing line')
            r.bolt(19.8,9*s,.3)
            bridge('raised',s,16.67,3.32,[(6,22),(9,20),(21,27),(24,33),(11,25)],'Night crest')
            bridge('tape',s,18.54,.7,[(8,22),(11,21.7),(20,27),(19,28)],'Ridge')
            r.bolt(18.51,13*s,23.82,.97)
        plate('link',21.23,3.82,[(-2,8),(2,8),(3,1),(0,-6),(-3,1)],'Muzzle')
        r.vent('scratch',23.24,0,3.,4.42,5.25,3,.27)
    elif t==10:
        for s in sides:
            bridge('raised',s,14.32,5.36,[(5,6),(10,9),(16,5),(17,-2),(6,-1)],'Steri filter')
            bridge('link',s,17.,1.29,[(8,5),(11,6.7),(15,4),(15,1),(9,1)],'Steri seal')
            r.vent('tape',17.76,11.73*s,3.62,5,2.97,3,.41*s)
            r.bolt(17.3,8.14*s,1.68,.82)
        plate('raised',16.32,4.1,[(-10,18),(10,18),(13,24),(8,27),(-8,27),(-13,24)],'Air curtain')
        plate('link',18.39,1.6,octo(0,22.3,16.4,6.2,.9),'Dosimeter')
        for s in sides:
            r.triangle('scratch',19.34,[(s*3.4,24),(s*7.2,24),(s*5.6,21)])
        plate('badge',19.24,.75,[(0,24.75),(2.93,22.25),(0,19.63),(-2.93,22.25)],'Dosimeter pin')
    elif t==15:
        for s in sides:
            bridge('raised',s,16.45,4.76,[(15,2),(22,1),(24,24),(20,31),(15,27)],'Guard tower panel')
            bridge('link',s,18.96,1.25,[(16,7),(21,6),(22,22),(19.5,25),(16,22)],'Hinge track')
            for j in range(3):
                a=9+j*4.45
                bridge('scratch',s,19.73,.55,[(17,a),(20.17,a),(20.52,a+2.15),(17,a+2.15)],'Tower bar')
            r.bolt(19.02,18.85*s,4.6,1.31)
            r.bolt(19.02,19.46*s,26.9,1.31)
        plate('raised',17.27,4.42,[(-12,19),(12,19),(9,25),(-9,25)],'Tower parapet')
        r.vent('tape',19.6,0,22,17.2,3.6,5,1.5)
    elif t==16:
        for s in sides:
            bridge('raised',s,17.12,6,[(6,5),(16,8),(17,3),(14,-4),(8,-3)],'Tusk root')
            bridge('badge',s,20.21,.63,[(7,5),(15,7),(12,4),(8,2)],'Fang register')
            r.bolt(20.5,15*s,2,1.17)
            bridge('raised',s,15.63,4.8,[(10,20),(15,17),(23,26),(17,29)],'Echo horn')
            bridge('tape',s,18.03,.53,[(13,21),(15,19),(22,26),(19,26)],'Horn stripe')
            r.bolt(18.29,16*s,23,1)
        plate('link',18.12,2.87,octo(0,.45,14.12,7,.8),'Intake')
        r.vent('scratch',19.74,0,.48,11.,4.3,6,.77)
    elif t==18:
        plate('raised',16.89,4.06,[(-14,18),(14,18),(11,27),(-11,27)],'Blast brow')
        plate('link',19.32,1.31,[(-13,19),(13,19),(9.5,25.5),(-9.5,25.5)],'Blast register')
        r.vent('tape',20.09,0,22.3,19,4.66,5,1.71)
        for s in sides:
            hub('raised',(21.45,s*12.52,4),3.45,1.6,6,label='Combustion valve')
            r.stripe('badge',22.34,12.15*s,4,1.45,4.6,.63)
    else:
        for s in sides:
            bridge('raised',s,16.16,3.84,[(8,2),(11,17),(15,13),(16,4),(11,-5)],'Temple veil')
            r.triangle('tape',18.19,[(s*10,5),(s*14,12),(s*11,-1)])
        r.triangle('badge',19.44,[(0,27),(-5,23),(5,23)],'Sunlet')
def chest(r,t):
    for s in sides:
        if t==7:
            bridge('raised',s,23.05,5.6,[(13,39),(31,51),(27,37),(14,30)],'Ridge plate')
            bridge('badge',s,26.08,.61,[(14,38),(28,48),(24,42),(14,35)],'Shield band')
            r.bolt(26.24,17*s,34,1.1)
        elif t==9:
            bridge('raised',s,23.76,5.42,[(9,47),(23,57),(25,50),(17,40),(12,39)],'Reaping flange')
            bridge('link',s,26.68,1.5,[(11,47),(22,54),(22,50),(17,43),(13,42)],'Stair recess')
            for j in range(3):
                h=44.1+2.29*j;y=13.4+1.76*j
                bridge('tape',s,27.49,.61,[(y,h),(y+3,h+1),(y+5,h+4)],'Stair tooth')
            r.bolt(26.76,22*s,55.04,1)
            bridge('raised',s,19.17,7.34,[(4,21),(22,34),(20,26),(11,17)],'Cutter')
            bridge('scratch',s,22.97,.56,[(9,23),(18,29),(14,24)],'Sickle cut')
        elif t==10:
            bridge('raised',s,23.61,5.66,[(12,32),(20,31),(24,42),(20,52),(13,48)],'Injector rack')
            bridge('link',s,26.51,1.51,[(14,34),(19,34),(21,42),(19,48),(14,47)],'Ampoule rail')
            for j in range(3):
                h=35.82+j*4.6
                bridge('tape',s,27.44,.57,[(14.6,h),(18.65,h),(19,h+1.84),(15,h+1.84)],'Ampoule')
            r.bolt(26.77,19*s,49.63)
        elif t==15:
            bridge('raised',s,23.6,6.1,[(14,28),(28,38),(31,52),(17,46),(12,38)],'Citadel plate')
            bridge('link',s,26.99,1.29,[(15,32),(25,40),(26,47),(17,43),(14,38)],'Chevron bed')
            bridge('badge',s,27.88,.69,[(15,36),(25,44),(25,41),(15,33)],'Chevron')
            bridge('tape',s,27.88,.69,[(15,40),(22,44),(21,42),(15,38)],'Pinstripe')
            r.bolt(26.88,18*s,44.32,1.1)
            r.bolt(26.88,26.22*s,48.44,1.1)
        elif t==16:
            bridge('raised',s,23.6,5.68,[(10,34),(21,42),(27,45),(24,30),(13,24)],'Serrated apron')
            for j in range(3):
                y=12+4.3*j;h=29+j*2.3
                bridge('tape',s,26.66,.67,[(y,h+4),(y+4,h+5),(y+2,h-2)],'Barb')
            r.bolt(26.79,22*s,31.,1.29)
            bridge('raised',s,22.13,5.5,[(9,47),(25,55),(24,49),(12,43)],'Throat blade')
            r.triangle('badge',24.98,[(s*12,47),(s*24,54),(s*17,47)])
        elif t==18:
            bridge('raised',s,22.95,6.5,[(11,47),(25,54),(25,44),(13,36)],'Heat screen')
            bridge('link',s,26.45,.98,[(13,46),(23,51),(23,45),(14,40)],'Heat guard')
            for j in range(3):
                y=14.6+j*2.6
                r.stripe('tape',27.06,y*s,44+j*1.45,1.37,4.82,-s*.98)
        else:
            bridge('raised',s,23.42,6,[(10,36),(24,48),(20,36),(13,30)],'Arch rib')
            r.triangle('badge',26.56,[(s*13,36),(s*21,43),(s*14,32)])
            r.triangle('tape',26.56,[(s*11,36),(s*17,41),(s*13,36)])

