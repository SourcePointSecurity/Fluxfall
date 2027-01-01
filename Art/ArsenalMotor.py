"""Spinning local parts for the ateliers. Dimensions are receiver-space cm."""
from math import pi,cos,sin,tau,atan2,degrees
from ArsenalForms import *
from ArsenalDesign import house
from AuroraForge import (shape,arc,add,mul,sub,beam,polar,wire,box,tube,station,wing,
                         panel,bolt,slant,extrusion,number,X,Y,Z,sides)

def ribbon(name,material,path,angle,width,height):
    # Sweep a rounded-corner rail through a loft in cylindrical coordinates.
    # Every cross section stays in the local YZ plane, so no twist can turn
    # the beam inside out while a broad spring curls around its central axis.
    rings=[]
    for j,(x,r,yaw,scale) in enumerate(path):
        ring=[];th=angle+yaw
        for u,v in ((-.35,-.5),(.35,-.5),(.5,-.35),(.5,.35),(.35,.5),(-.35,.5),(-.5,.35),(-.5,-.35)):
            a=r+v*height*scale;side=u*width*scale
            ring.append((x,a*cos(th)-side*sin(th),HUB+a*sin(th)+side*cos(th)))
        rings.append(ring)
    shape(name,material,rings)

def rotary(frame,skin,trim,light,i):
    import AfterstormStudio as rig
    global HUB
    p=frame.port
    f=FORMS[i]
    rig.part(p,'rotor')
    x=RIMS[p];w=DEPTH[p];k=f.teeth
    HUB=HUBZ[p]
    o=(x,0,HUB)
    r=RADII[p]*f.fill*.01
    half=w*.5
    a,b=x-half,x+half
    depth=max(1.11,w*.21)
    core=.83 if p==1 else 1.03
    # The central bush spins around a stationary covered conduit.
    arc('black',o,core+.26,core-.16,w-.11,18,label='Sealed carrier')
    for sign in sides:
        at=(x+sign*(half-.184),0,HUB)
        arc('steel',at,1.68 if p!=1 else 1.31,.91 if p!=1 else .72,.348,16,lip=.058,label='End cheek')
        arc(light,(x+sign*(half-.15),0,HUB),1.72 if p!=1 else 1.34,1.58 if p!=1 else 1.17,.152,16,label='Ruby race')
    primary=skin if p!=3 else trim
    # Axial length, radius and angular travel follow one of twelve distinct
    # machining operations. Each form has a different hollow silhouette.
    h=frame.motion
    if h=='Lyre':
        for sign in sides:
            origin=(x+sign*.35*w,0,HUB)
            arc(primary,origin,r*.94,r*.71,.36,20,lip=.077,label='Tuning hoop')
            arc(light,add(origin,(-.18,0,0)),r*.89,r*.79,.074,20)
        for j in range(k):
            t=360.*j/k
            u=polar((a+.08,0,HUB),r*.76,t)
            v=polar((b-.08,0,HUB),r*.76,t+f.twist*.57)
            beam('Tension post','steel',u,v,.207,.119,7)
            beam('Tuned fiber',light,polar(o,1.3,t,-.37*w),polar(o,r*.785,t+.31*f.twist,.308*w),.076,.064,6)
        arc('steel',o,core+.37,core+.14,.39,14,lip=.098)
    elif h=='Gong':
        for j in range(k):
            th=j*360./k
            for s in sides:
                pt=polar(o,.034,th,s*(.28*w))
                arc(primary,pt,r*.97,r*.62,.268*w,5,0,th-149/k,th+149/k,.089,'Split bowl')
                arc(light,add(pt,(s*.087*w,0,0)),r*1.012,r*.95,.116,4,0,th-85/k,th+85/k)
            beam('Hammer','steel',polar(o,r*.85,th),polar(o,1.19,th),.23,.129,7)
            tube(light,polar(o,1.47,th),.211,w*.72,0,8)
        arc('steel',o,r*.68,r*.53,w*.91,20,lip=.084)
    elif h=='Piston':
        arc(primary,o,r*.77,core+.11,w*.61,24,lip=.17,label='Ram')
        for j in range(k):
            th=360*j/k
            for shift,material,width,offset in ((0,'steel',.22,.92),(.06*w,'black',.39,.44),(-.13*w,light,.423,.071)):
                tube(material,polar(o,r*.83,th,shift),width,w*offset,0,9,'Telescopic rod')
            if w>5:
                tube(primary,polar(o,r*.83,th,.33*w),.335,w*.154,0,9)
        for s in sides:arc('steel',add(o,(s*.435*w,0,0)),r*.87,r*.679,.236,18,lip=.068)
    elif h=='Cage':
        for s in sides:
            arc('steel',add(o,(s*.406*w,0,0)),r*.955,r*.6,.298,18,lip=.045,label='Birdcage rim')
        for j in range(k):
            start=360*j/k;end=start+f.twist
            beam('Diagonal cage',primary,polar(o,r*.82,start,-.43*w),polar(o,r*.82,end,.45*w),.29,.19,6)
            beam('Crossing cage','steel',polar(o,r*.72,end,-.40*w),polar(o,r*.76,start,.394*w),.11,.11,6)
        arc(light,o,r*.571,r*.481,w*.78,18,label='Fluorescent spindle')
        arc(primary,o,r*.804,r*.587,w*.119,18,lip=.074,label='Diagonal belt')
    elif h=='Iris':
        for j in range(k):
            th=360*j/k
            hs=(j%2)*.051*w
            for sign in sides:
                pt=add(o,((.18*w+hs)*sign,0,0))
                arc(primary,pt,r*.994,r*.71,.306*w,5,0,th-165/k,th+81/k,.123,'Iris')
                beam('Sliding cheek','steel',polar(pt,r*.71,th-127/k),polar(pt,1.20,th+31/k),.206,.157,6)
            arc(light,o,r*.738,r*.69,.77*w,3,0,th-105/k,th+145/k)
            tube('steel',polar(o,r*.768,th+110/k),.174,w*.87,0,7)
        arc('black',o,r*.711,1.04,w*.244,22,lip=.123)
    elif h=='Spire':
        # Chiral stepped cones. Reversing the exposed torsion reverses the
        # optical screw as it recoils. A narrow annular gap remains visible.
        for j in range(k):
            t=360*j/k
            for n in range(3):
                at=(x+(-.31+.31*n)*w,0,HUB);rad=r*(1.-.105*n)
                arc(primary if n!=1 else 'steel',at,rad,rad*.702,.198*w,5,0,t-110/k+n*f.twist*.36,t+142/k+n*f.twist*.36,.061)
            wire(light,[polar(o,r*.834,t,-.441*w),polar(o,r*.799,t+.31*f.twist),polar(o,r*.699,t+.84*f.twist,.415*w)],.106,6)
    else:
        for j in range(k):
            path=[]
            for q in range(10):
                t=q/9
                bell=sin(pi*t)
                spread=1.
                if h=='Globe':dist=.44+.52*bell**.64;spin=.31*bell;spread=.38+.65*bell
                elif h=='Wreath':dist=.73+.217*bell;spin=-.22*cos(t*tau);spread=.67+.41*bell
                elif h=='Talon':dist=.50+.49*t**.73;spin=.17*sin(t*pi*1.19);spread=1.08-.85*t*t
                elif h=='Crook':dist=.804+.126*sin(2*pi*t);spin=.48*sin(pi*t);spread=.66+.46*t
                elif h=='Palm':dist=.955-.453*t+.108*bell;spin=.255*bell;spread=.33+.93*bell
                elif h=='Fin':dist=.65+.31*bell;spin=-.18*bell;spread=.63+.42*sin(tau*t-.29)
                else:raise ValueError(h)
                path.append((a+.059+(w-.118)*t,r*dist,spin+t*f.twist*pi/180,spread))
            th=tau*j/k
            width=min(1.71,r*2.94/k)
            ribbon(h,primary if j%2==0 or h!='Globe' else 'steel',path,th,width,.49 if h!='Fin' else .69)
            ribbon('Glow rib',light,[(z,d+.247*s,turn,s) for z,d,turn,s in path[1:-1:2]],th,width*.27,.109)
        if h=='Globe':arc(light,o,r*.719,r*.61,w*.273,18,lip=.137,label='Core')
        else:
            arc('steel',add(o,((.33 if h=='Talon' else -.33)*w,0,0)),r*.813,core+.054,.209,18)
            arc('steel',add(o,(.021*w,0,0)),1.633,core+.084,.379,14)
    # Embedded glass cylinder on the pistol. Its six locking dimples face the
    # shooter during the lateral swing. These do not define the hit count.
    if p==1:
        for j in range(k):
            a0=j*360/k
            tube(light,polar(o,1.224,a0,-half+.043),.139,.108,0,7)
            tube('steel',polar(o,1.215,a0,half-.114),.191,.23,0,7)

def clockwork(frame,skin,trim,light,i):
    import AfterstormStudio as rig
    p=frame.port;f=FORMS[i]
    x=REAR[p];z=ZLIGHT[p];k=f.teeth
    radius=(2.52,2.16,2.53,2.86)[p]
    # A fixed chapter ring surrounds the spinning cam. The rear window
    # remains below the aperture and above the shoulder isolator.
    rig.resume_part(p,'frame')
    rig.instrument(p,radius)
    tip=radius-.423
    for j in range(k):
        alpha=360*j/k
        arc(trim if j else light,(x-.64,0,z),radius+.35,radius+.11,.146,3,0,
            alpha-92/k,alpha+92/k,label='Chapter mark')
    rig.part(p,'cam')
    o=(x-.89,0,z)
    arc('black',o,tip,tip-.316,.29,19,lip=.077,label='Meter rotor')
    for j in range(k):
        t=360*j/k
        q=polar(o,tip-.183,t,-.133)
        if house(i)==0:
            beam('Striker','steel',polar(o,.279,t+f.twist,-.141),q,.107,.158,6)
            tube(light,q,.165,.13,0,7)
        elif house(i)==1:
            beam('Stamen','steel',polar(o,.255,t,-.161),q,.069,.111,6)
            beam('Leaf',light,polar(o,.67*tip,t,-.25),q,.205,.082,7)
        elif house(i)==2:
            beam('Lever','steel',polar(o,.313,t,-.197),q,.219,.105,6)
            arc(light,add(o,(-.165,0,0)),tip+.102,tip-.289,.156,3,0,t-42/k,t+74/k)
        elif house(i)==3:
            arc('steel',o,tip-.11,tip-.386,.311,4,0,t-174/k,t+121/k)
            beam('Current vane',light,polar(o,.27,t+57,-.21),q,.056,.123,6)
        elif house(i)==5:
            beam('Rope race','steel',polar(o,.31,t+91,-.144),q,.121,.089,6)
            beam('Tension latch',light,polar(o,.49*tip,t-34,-.19),q,.131,.052,5)
        elif house(i)==6:
            beam('Ice tooth','steel',polar(o,.34,t,-.174),q,.183,.046,4)
            beam('Crystal point',light,polar(o,.49*tip,t+118/k,-.227),q,.171,.039,4)
        else:
            beam('Star','steel',polar(o,.61*tip,t+137/k),q,.115,.072,6)
            beam('Orbit fiber',light,polar(o,.49,t),q,.073,.121,6)
    tube('steel',o,.496,.465,0,10,'Dial pivot')
    tube(light,add(o,(-.231,0,0)),.264,.168,0,9,'Status lamp')
    beam('Witness arm',light,add(o,(-.33,0,0)),polar(o,tip-.036,90,-.32),.126,.066,7)

def wings(frame,skin,trim,light,i):
    import AfterstormStudio as rig
    p=frame.port;f=FORMS[i];k=f.teeth
    x=REAR[p]+.72;z=ZLIGHT[p]
    length=(5.113,3.16,10.928,7.595)[p]
    for s,key in zip(sides,('pawl_l','pawl_r')):
        rig.part(p,key)
        y=AXLE[p]*s
        fill=(.997 if p==1 else 1.22)*f.fill*.01
        h=fill*(1.61+.068*k)
        # The gusset is fixed to a pin in the rear plate, with a machined
        # underside to stop the hinge dipping into the moving bolt.
        wing('Gusset','black',[(x-.341,z-.479),(x+.09,z-h*.67),
            (x+length*.884,z-.65*h),(x+length,z+.38*h),(x+.17*length,z+.65*h),(x-.409,z+.49)],
            abs(y),s,.37)
        material='steel' if p==3 else skin
        hi=z+h*.619
        if frame.motion in ('Talon','Fin','Palm'):
            for j in range(3):
                dx=length*(.08+.18*j)
                beam('Split comb',material,(x+dx,y+s*.468,z+.891),(x+length*(.651+.138*j),y+s*.477,z-1.429+j*.404),
                    .29,.123,7)
                beam('Comb edge',light,(x+dx,y+s*.722,z+.75),(x+length*(.652+.14*j),y+s*.628,z-1.327+j*.4),.08,.052,6)
        elif frame.motion in ('Iris','Wreath','Crook'):
            for j in range(2):
                rx=length*(.344+j*.42)
                origin=(x+rx,y+s*.419,z)
                r=min(1.155,length*.188)
                arc(material,origin,r,r*.628,.4,14,1,lip=.07)
                arc(light,add(origin,(0,s*.208,0)),r*.877,r*.69,.16,10,1,18,248)
                tube('steel',origin,.19,.71,1,8)
        elif frame.motion in ('Gong','Lyre','Spire'):
            for j in range(4):
                xx=x+length*(.212+.183*j)
                h1=fill*(1.97-.23*j)
                box(material,xx,y+s*.417,z,.117*length,.33,h1,.084,rot=(f.twist*.71,0,0),label='Valve')
                box(light,xx,y+s*.613,z,.071*length,.12,h1*.69,rot=(f.twist*.71,0,0),label='Valve tick')
        else:
            wing('Silencer',material,[(x+.44,z-.31*h),(x+.85,z+.47*h),
                 (x+length-.34,z+.35*h),(x+length,z-.09*h),(x+length*.64,z-.36*h)],abs(y)+.38,s,.28)
            slant(light,x+length*.248,y+s*.694,z,3,length*.19,.983,.06*length,f.twist)
        beam('Upper hem','steel',(x+.11,y+s*.34,hi-.03),(x+length-.212,y+s*.39,hi-.441),.182,.088,7)
        tube('steel',(x,y,z),.59,1.76,1,10,'Axle')
        tube('black',(x,y+1.027*s,z),.406,.515,1,9,'Axle cap')
        tube(light,(x,y+1.291*s,z),.227,.077,1,8,'Pin')
