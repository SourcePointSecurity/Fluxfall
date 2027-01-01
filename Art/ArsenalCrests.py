"""House-specific silhouette work. Distinct profiles are visible unpainted.

The service rails stay closed over the hands. Sculpted bell mouths, pods,
furnaces, tide organs and armillary mounts occupy the free space ahead of the
loading port. A connected outer yoke carries the high and low bow limbs.
"""
from math import tau,pi,sin,cos,sqrt
from ArsenalForms import *
from ArsenalDesign import house
from AuroraForge import (shape,arc,add,mul,sub,beam,polar,wire,box,tube,station,wing,
                         panel,bolt,slant,extrusion,number,X,Y,Z,sides,rounded)
import AfterstormStudio as rig
def lathe(title,mat,z0,profile,n=12):
    shape(title,mat,[[(z0[0]+r*cos(tau*j/n),z0[1]+r*sin(tau*j/n),z0[2]+z) for j in range(n)]
                      for z,r in profile])

def hood(frame,m,b,c,i):
    p=frame.port;k=FORMS[i].teeth;f=FORMS[i]
    # Each large magazine has a separate feed texture and curved heel.
    # Keep the sliding heel and release points invariant for the workshop.
    if p==1:return
    rig.resume_part(p,'mag')
    for sign in sides:
        y=2.33*sign
        if frame.arm in ('Heavy','Shotgun'):
            r=4.54 if frame.arm=='Heavy' else 3.62
            o=(11.843,y,-11.584)
            tube('gun',o,r+.33,1.369,1,20,'Lock drum')
            arc(m,add(o,(0,.744*sign,0)),r+.18,r-.74,.683,22,1,lip=.121,label='Circular shoe')
            arc('steel',add(o,(0,.890*sign,0)),r-.77,r-1.07,.31,20,1)
            for j in range(k):
                t=360*j/k
                span=129/k
                arc(c,add(o,(0,.923*sign,0)),r-.086,r-.369,.38,5,1,t-span,t+span)
                beam('Spoke','steel',polar(o,.754,t,sign*.772,1),polar(o,r-1.02,t+f.twist,sign*.766,1),.135,.296,7)
            tube('black',add(o,(0,.839*sign,0)),1.15,.661,1,11)
            tube(m,add(o,(0,1.187*sign,0)),.836,.152,1,8)
        elif frame.arm in ('Bow','Marksman'):
            h=frame.arm=='Bow'
            for j in range(3 if h else 2):
                x=9.94+1.69*j
                q=(x,2.36*sign,-5.386)
                z=-14.83-((j+int(h))%3)*.613
                beam('Spare shaft','steel',q,(x+1.638,y,z),.267,.294,8)
                beam('Feather',m,(x+1.025,2.611*sign,z+3.191),(x+1.72,2.793*sign,z),.616,.216,6)
                beam('Fletch line',c,(x+1.18,3.03*sign,z+2.783),(x+1.602,3.046*sign,z+.218),.091,.082)
            box(m,11.823,2.676*sign,-8.26,5.671,.619,1.346,.151,rot=(8,0,0),label='Quiver wrap')
        elif frame.arm in ('Energy','Oddity','Launcher'):
            tube(m,(12.801,sign*2.697,-10.804),1.34,9.511,2,13,'Removable cell')
            for j in range(4):
                zz=-7.459-2.073*j
                arc('black',(12.8,sign*2.695,zz),1.47,1.264,.812,14,2,lip=.112)
                arc(c,(12.8,sign*2.697,zz),1.49,1.404,.331,14,2)
            beam('Aperture','steel',(12.79,sign*3.813,-6.22),(12.79,sign*3.819,-15.58),.281,.267)
        else:
            poly=((8.37,-5.71),(12.73,-5.93),(14.62,-13.48),(12.18,-16.22),(10.43,-16.63))
            wing('Cover plate',m,poly,2.289,sign,.31)
            j=f.lift*.013
            for q in range(3):
                x=9.14+1.361*q;z=-7.78-j*q
                beam('Leaf spring','black',(x,2.661*sign,z),(x+1.73,2.672*sign,-14.773+.481*q),.261,.118)
                box(c,x,sign*2.881,z,.258,.077,.74,rot=(14,0,0))
    rig.resume_part(p,'frame')

def bow(frame,m,b,c,i):
    f=FORMS[i]
    if frame.arm!='Bow':return
    q=FAMILIES[i].name
    station_x=60.8 if q not in ('Petrel','Oarfish') else 56.7
    # Open a vertical silhouette under the bore. Offset high wings laterally
    # to leave the aperture free in both optical modes.
    for s in sides:
        x=station_x
        y=6.62*s
        reach={'Chancery':12.8,'Briar':14.36,'Petrel':10.91,'Nightshade':13.65,
               'Oarfish':12.66,'Serpentis':13.42,
               'Bowline':11.87,'Sailmaker':13.18,'Nunatak':12.25}[q]
        sign=-1 if f.twist<0 else 1
        for h in sides:
            path=[]
            for j in range(8):
                t=j/7
                px=x+9.3*t*(1-t)+sign*(5.62*t**2-2.55*t)
                py=s*(6.11+1.48*t+.21*cos(pi*t));pz=2.5+reach*h*t
                path.append((px,py,pz))
            for j,(a,v) in enumerate(zip(path,path[1:])):
                beam('Flexible limb',m,a,v,.911-.077*j,.928-.079*j,7)
            wire(b,[add(v,(0,s*(.89-.052*j),0)) for j,v in enumerate(path)],.099,6)
            tip=path[-1]
            tube(c,tip,.472,.871,1,9,'Limb tip')
            # Stationary bowstring remains outside the rotating front sleeve.
            beam('Light bow string',c,tip,(x-8.7,s*5.73,2.5),.062,.094)
            if q in ('Briar','Nightshade','Serpentis'):
                for n in (2,4,6):
                    u=path[n]
                    beam('Curved thorn',b,u,add(u,(-1.78,s*1.016,h*.92)),.448,.079)
        beam('Bow anchor','gun',(x-8.7,s*5.73,2.5),(RIMS[2]-DEPTH[2]*.5-.67,s*1.71,2.53),.376,.55)
        beam('Bow yoke','steel',(RIMS[2]+DEPTH[2]*.5+.479,s*1.82,2.5),(x,y,2.5),.549,.728,8)
        arc('steel',(x,y+s*.948,2.5),1.713,1.083,.82,15,1)
        tube(m,(x,y+s*.341,2.5),1.114,1.63,1,10,'Bow pin')
        tube(c,(x,y+s*1.251,2.5),.57,.22,1,8,'Pin light')
def gallery(frame,m,b,c,i):
    """A cavity, supported from the bridge, specific to each family."""
    p=frame.port;f=FORMS[i];n=frame.name;k=f.teeth
    short=p==1
    x=(19.52 if short else 21.38)
    z=(-1.15 if short else -.79)
    length=4.53 if short else 5.51
    def mount(zz,radius):
        for s in sides:
            v=(x,s*2.59,z-.11);tip=(x-.42,s*radius,zz+.392)
            beam('Suspension','gun',v,tip,.535,.321,7)
            beam('Gilded strut',b,add(v,(.87,0,0)),add(tip,(1.284,0,0)),.186,.158)
    def pendant(zz,radius,material,hole=.43,clockwise=1):
        mount(zz+radius*.77,1.761)
        for s in sides:
            center=(x,s*2.167,zz)
            arc(material,center,radius,radius*hole,1.063,22,1,lip=.102,label='Halo')
            arc(b,add(center,(0,.512*s,0)),radius*.91,radius*.806,.27,22,1)
            for j in range(k):
                a=clockwise*360*j/k
                tube(c,polar(center,radius*.68,a,.563*s,1),.171,.41,1,8)
        beam('Orbital axle','steel',(x,-2.078,zz+radius*.81),(x,2.078,zz+radius*.81),.427,.427,9)
    def plate(s,height,mat,frac=1.):
        dx=1.86 if short else 2.41
        wing('Scalloped blade',mat,[(x-dx,z+1.84),(x+dx+.26,z+.81),(x+dx*frac,z-height*.48),
            (x+dx*.28,z-height),(x-dx*.859,z-height*.749)],2.419,s,.463)
        beam('Front line',b,(x+dx+.16,s*2.827,z+.77),(x+dx*frac,s*2.843,z-height*.47),.176,.123)
    if house(i)==5:
        # Tackle hangs below the yoke. Offset pair, number of sheaves,
        # weighted tail and cable crossover are set by each physical rig.
        span=(2.37 if short else 3.54)+.143*f.heel
        r=(.78 if short else 1.03)+.053*k
        shift=.021*f.twist
        pair=f.cut in ('Ladder','Ring','Rail','Reef','Harp')
        for s in sides:
            y=s*(2.14 if short else 2.33)
            a=(x+shift,y,z-span)
            top=(x-1.12-shift,y,z+.13)
            other=(x+1.28-shift,y,z+.22)
            beam('Block hanger','gun',top,a,.62,.42,7)
            beam('Fore cheek',m,other,a,.49,.31,7)
            arc(b,a,r,.57*r,.77,16,1,lip=.066,label='Running sheave')
            tube('steel',a,r*.31,.94,1,10,'Tackle axle')
            tube(c,add(a,(0,s*.51,0)),r*.213,.15,1,10,'Bearing witness')
            arc(c,add(a,(0,s*.39,0)),r*.899,r*.806,.107,15,1,201,345,label='Haul line')
            for d in sides:
                start=(x-d*1.47,y+s*.43,z+.38)
                end=(a[0]+d*r*.846,y+s*.438,a[2]-.23)
                beam('Crossed shroud',b,start,end,.141,.136,6)
            if pair:
                at=(x-shift,y+s*.28,z-span*.27)
                arc(m,at,r*.662,r*.284,.52,12,1,label='Standing pulley')
                tube(c,at,.181,.69,1,8,'Upper axle')
            else:
                tip=(a[0]-.33*shift,y,a[2]-r-1.1)
                beam('Counterweight',m,add(a,(0,0,-r*.62)),tip,.191,.511,7)
                tube(c,tip,.422,.19,2,8,'Stop')
        beam('Drum',m,(x+shift,-2.14,z-span),(x+shift,2.14,z-span),.67*r,.67*r,12)
        for u in range(k):
            y=3.5*(u/(k-1)-.5)
            arc(b,(x+shift,y,z-span),r*.779,r*.593,.196,10,1,label='Hemp turn')
    elif house(i)==6:
        # Four-sided crystal sections have a separate bevel and luminous
        # fracture. Their root remains under the service plate for all poses.
        fins=2+int(k>5)+int(k>8)
        sign=1 if f.twist>0 else -1
        span=(3.19 if short else 4.83)+f.heel*.217
        for s in sides:
            for j in range(fins):
                a=j/(fins-1)
                dx=(a-.5)*(3.07 if short else 4.25)
                z1=span*(1.-.46*abs(a-((k%4)+.5)/4.))
                y=(2.359+.182*j)*s
                u=(x+dx,y,z+.53)
                v=(x+dx+sign*(.43+.17*a),y+.36*s,z-.28*z1)
                w=(x+dx+f.twist*.029+(a-.5)*1.56,y+.65*s,z-z1)
                beam('Facet socket','gun',u,v,.471,.681,6)
                beam('Ice wedge',m if j%2 else b,v,w,.737,.071,4)
                point=add(v,(0,.675*s,-.024))
                beam('Refraction',c,point,add(w,(0,.057*s,.07)),.142,.046,4)
                beam('Facet edge',b,add(v,(.534,0,0)),w,.085,.041,5)
            beam('Rail tie','steel',(x-1.96,2.43*s,z-.31),(x+2.05,2.43*s,z-.31),.293,.23,6)
    elif n in ('Tocsin','Caroler','Campana','Nectar','Morel','Cruet','Kettle','Orison','Murex'):
        q={'Tocsin':(5.34,2.19),'Caroler':(3.63,1.59),'Campana':(7.69,2.926),
           'Nectar':(4.72,1.649),'Morel':(5.867,2.527),'Cruet':(6.898,2.406),
           'Kettle':(6.071,2.311),'Orison':(5.893,2.138),'Murex':(4.85,1.811)}[n]
        l,r=q
        root=(x,0,z)
        bell=house(i)==0
        shape0=[(-1.06,r*.99),(-.93,r),(-.88,r*.86),(-.72,r*.625),(-.31,r*.55),(-.23,r*.457),(.03,.51)]
        flask=[(-1.07,.67),(-.913,r*.856),(-.669,r),(-.427,r*.89),(-.276,.971),(.023,.792)]
        lathe('Resonant bell' if bell else 'Flask',m,root,[(u*l,v) for u,v in (shape0 if bell else flask)],14)
        tube(b,(x,0,z-.918*l),r*.913,.224,2,15)
        tube(c,(x,0,z-.818*l),r*(.751 if bell else .961),.143,2,15)
        mount(z-.55*l,r*.59)
        if bell:beam('Clapper',b,(x,0,z-l),(x,0,z-1.31*l),.291,.586,9)
        else:
            for s in sides:
                wire(b,[(x-1.42,s*1.227,z),(x-2.59,s*1.65,z-l*.49),(x-.22,s*2.038,z-l*.861)],.203)
            if n=='Morel':
                lathe('Mushroom cap',b,(x,0,z-l*.66),[(-.623,2.672),(0,3.58),(.727,3.16),(1.48,1.74)],16)
    elif n in ('Calliope','Chorister','Dulcet','Octave','Tuyere','Riser','Bessemer','Pipefish','Obelisk','Meteora'):
        # Different lengths produce a staircase, a cathedral organ, a pair of
        # forks or a staggered skyline under the support.
        profile={'Calliope':[4,5,7,9,11],'Chorister':[3,6,4],'Dulcet':[8,2,8],'Octave':[4,6,8,10],
            'Tuyere':[8,7,4],'Riser':[5,8,11],'Bessemer':[4,9,9,4],'Pipefish':[6,8,3],
            'Obelisk':[5,9,13,9,5],'Meteora':[4,4,8,10]}[n]
        for s in sides:
            for q,amount in enumerate(profile):
                dx=(q/(len(profile)-1)-.5)*(3.11 if short else 5.267)
                start=(x+dx,s*2.638,z+.938)
                end=(x+dx+.285*amount/5,s*2.948,z-amount)
                thick=.428 if len(profile)>3 else .61
                beam('Organ pipe',m if (q%2)==0 else 'steel',start,end,thick,thick*.86,9)
                tube(b,end,thick*1.29,.591,2,9)
                tube(c,add(end,(0,0,-.351)),thick*.79,.166,2,9)
    elif n in ('Timbrel','Sundew','Quench','Hardpan','Cowrie','Scarab','Janus','Sundial','Khepri','Celestine','Nautilus'):
        r=1.89 if short else 2.75
        z1=z-r-.864
        pendant(z1,r,m,.51)
        if n in ('Nautilus','Celestine','Janus'):
            for s in sides:
                for j in (0,1):
                    arc(c if j else b,(x,s*2.817,z1),r*(.414-j*.18),r*(.329-j*.18),.326,15,1,j*125,284+j*125)
        if n in ('Khepri','Sundial','Scarab'):
            for j in range(5):
                a=216+j*27
                beam('Solar ray',b,polar((x,2.18,z1),r*.89,a,0,1),polar((x,2.18,z1),r*1.45,a,0,1),.182,.104)
    elif n in ('Sorrel','Briar','Kumquat','Hazel','Wisteria','Croton','Snappea','Nightshade','Remora','Nebula','Analemma'):
        count=3 if short else 4 if n in ('Hazel','Nightshade','Remora') else 5
        for s in sides:
            for j in range(count):
                start=(x+.61,s*2.474,z+1.03)
                t=j/(count-1)-.5
                end=(x+t*5.12,s*(2.723+.38*j),z-(4.12+f.heel*.41)+abs(t)*2.82)
                mid=tuple((a+b1)*.5 for a,b1 in zip(start,end))
                beam('Bud',m if j%2 else b,start,mid,.194,.609,7)
                beam('Bud tip',m if j%2 else b,mid,end,.602,.086,7)
                wire(c,[add(start,(0,.159*s,0)),add(mid,(0,.62*s,0)),add(end,(0,.152*s,0))],.068)
    elif n in ('Rattlepin','Bellowsong','Striker','Gritter','Swage','Dross','Ananke'):
        height=3.78 if short else 5.49+.32*f.heel
        for s in sides:
            plate(s,height,m,.85)
            for j in range(k):
                yy=2.978*s;zz=z-height*.63+height*.639*j/(k-1)
                box('black',x+.284,yy,zz,3.194,.317,.64*height/k,.058,label='Vented spacer')
                box(c if j in (0,k-1) else b,x+.269,3.19*s,zz,2.76,.132,.347*height/k,label='Fin')
        box('gun',x,0,z-height*.491,3.61,4.94,height*.747,.56,label='Cooling block')
    else:
        # Curved keels, split talons and canted meteoric fins.
        across=n in ('Clawfoot','Corsair','Skate','Barbel','Serpentis','Gemina','Paddle')
        for s in sides:
            for j in range(2 if across else 1):
                dx=1.7 if j else -1.084
                d=-1 if j else 1
                y=s*(2.938+.48*j)
                span=(4.962 if short else 6.68)+.37*f.heel
                points=[(x+dx,y,z+.711),(x+dx-1.347*d,y+.337*s,z-.388*span),
                        (x+dx-.448*d,y+1.143*s,z-.784*span),(x+dx+1.447*d,y+1.264*s,z-span)]
                for u,(v1,v2) in enumerate(zip(points,points[1:])):
                    beam('Keel',m,v1,v2,1.03-.208*u,.802-.216*u,8)
                wire(b,[add(pt,(0,s*.57,0)) for pt in points],.132)
                beam('Lumen',c,points[-1],add(points[-1],(.687*d,0,.069)),.389,.041,7)
            if not across:
                wing('Keel inset',b,[(x-.753,z+.741),(x+1.328,z+.376),(x+.247,z-span*.773),
                      (x-1.633,z-span*.726)],2.618,s,.53)
    bow(frame,m,b,c,i)
def assemble(*args):
    hood(*args)
    rig.resume_part(args[0].port,'frame')
    gallery(*args)
