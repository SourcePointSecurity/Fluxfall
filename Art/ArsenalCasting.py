"""Stock silhouettes, handguard furniture and muzzle ornaments for the ateliers."""
import math
import AfterstormStudio as rig
from ArsenalForms import *
from ArsenalDesign import house
from AuroraForge import (shape,arc,add,mul,sub,beam,polar,wire,box,tube,station,wing,
                         panel,bolt,slant,extrusion,number,X,Y,Z,sides,scale)

def shoulder(frame,m,b,c,i):
    p=frame.port;f=FORMS[i]
    x=REAR[p];z=ZLIGHT[p];a=AXLE[p]
    width=2*(a-.364)
    station('black',[(x+.132,0,z,width-.03,5.67,.723),(x+1.04,0,z,width,6.08,.727),
        (-7.43,0,2.62,5.65,5.02,.63),(-4.71,0,2.61,5.514,4.67,.61)],'Rest cradle')
    # Every die has an independent hammer spring and cheek height.
    top=(6.46,6.72,6.54,6.647)[p]
    station(m,[(x+.312,0,top-.861,width-.37,1.67,.35),(x+1.38,0,top-.695,width-.35,1.49,.31),
        (-5.611,0,top-.663,5.94,1.347,.293),(-1.24,0,top-.618,5.68,1.371,.294),
        (2.81,0,top-.862,5.55,1.54,.312)],'Dorsal comb')
    for s in sides:
        box('gun',-.73,s*2.717,top-1.45,6.44,.433,1.299,.17,label='Cheek shoe')
        slant(b,-3.11,s*2.969,top-1.43,6,.739,.91,.33,-20)
        box(b,-1.01,s*2.34,top+.094,5.698,.377,.077)
        tube('gun',(x+.72,s*(a-.269),z),.83,.952,1,12,'Pivot seat')
    for j in range(2 if p==1 else 4):
        d=-2.41-j*1.45
        panel('Bridge slot','black',(d,0,top+.061),X,Y,1.097,3.782,.256,.281)
        for s in sides:box('steel',d,1.778*s,top+.198,.413,.256,.071)
    base=-f.heel
    length=(-8.12-x) if p!=1 else 2.56
    # Diagonal support tubes leave negative space under the comb.
    if p==1:
        for s in sides:
            beam('Grip stop',m,(x+.28,s*1.97,.93),(x+1.32,s*1.93,base),.461,.288,8)
            beam('Reinforcing shoe','gun',(x+1.17,s*1.913,base),(-6.42,s*1.491,-.35),.368,.481,7)
        box('black',x+1.02,0,base,1.05,4.45,.49,.104,label='Grip tongue')
        return
    box('black',x+.451,0,(base+.71)*.5,1.644,width-.22,.82-base,.41,label='Cushion')
    box(m,x+1.04,0,(base+1.58)*.49,1.313,width+.19,1.75-base,.32,label='Butt pad')
    for n in range(4):
        box('gun',x-.417,0,base+.571+n*(-base-.41)/4,.341,width-.815,.214,.062,label='Cushion channel')
    for s in sides:
        y=s*(width*.5-.6)
        start,end=(x+1.291,y,base+.64),(-8.16,s*1.634,.37)
        if f.cut in ('Bow','Ring','Lace','Reef'):
            # A curved frame sweeps into the rear receiver at its tangent.
            def spline(t):
                return (x+1.286+(length-1.13)*t,y*(1.-.313*t),base+.673+(-base-.35)*t*t)
            curve=[spline(v/8) for v in range(9)]
            for j,(u,v) in enumerate(zip(curve,curve[1:])):
                beam('Induction arc',m,u,v,.548-j*.019,.537-j*.019,8)
            wire(b,[add(q,(0,s*.478,.033)) for q in curve],.103)
            if f.cut in ('Ring','Reef'):
                o=(x+.37*length,y-s*.291,base*.36)
                rr=min(.265*length,-base*.315)
                arc(b,o,rr,rr*.746,.492,16,1,lip=.079)
                tube(c,o,.369,.721,1,8,'Core')
                for q in range(3):
                    ang=q*120
                    beam('Clock hand','gun',o,polar(o,rr*.77,ang,0,1),.125,.091)
            elif f.cut=='Lace':
                for j in range(4):
                    q=curve[1+j]
                    beam('Tension cable',c,q,(q[0]+.11*length,q[1],.67),.065,.083,6)
        elif f.cut in ('Ladder','Rail','Harp'):
            beam('Lower spar',m,start,end,.689,.381,8)
            for j in range(2 if f.cut=='Rail' else 4):
                t=.18+j*.153
                q=tuple(a0+t*(a1-a0) for a0,a1 in zip(start,end))
                beam('Strings',b if j%2==0 else c,q,(q[0]+.079*length,q[1],.851),.144,.097,7)
            if f.cut=='Harp':beam('Harp string',c,add(start,(0,s*.598,0)),add(end,(0,s*.351,0)),.093,.061,6)
        else:
            bend=.34 if f.cut=='Spur' else .66 if f.cut=='Kite' else .49
            out=x+bend*length
            low=base*(.89 if f.cut in ('Vee','Cup') else .685)
            wing('Stern',m,[(x+.323,1.7),(out,.97),(-8.22,.37),(out,low),(x+.912,base+.34)],abs(y),s,.49)
            wing('Stern inlay',b,[(x+.55,.54),(out+.424,.25),(out,low+.45),(x+.991,base+1.34)],abs(y)+.434,s,.19)
            slant('black',x+1.36,s*(abs(y)+.637),base*.273,3,(out-x)*.16,.91,.17,f.twist*.42)
            beam('Tail flash',c,(out,y+s*.668,low),(-8.335,s*1.836,.141),.123,.086,7)
        bolt((x+.763,s*(width*.5+.132),base+.54),mul(Y,s),.294)

def plaque(frame,m,b,c,i):
    """House ornaments nest on an equipment-free 66 mm side shelf."""
    p=frame.port;f=FORMS[i]
    for s in sides:
        if p==1:x,y,z,r=19.25,3.47*s,2.16,1.56
        else:x,y,z,r=21.81,3.611*s,2.74,2.271
        scale_x=(.81 if p==1 else 1.107)
        h=house(i)
        j=f.teeth
        o=(x,y,z)
        panel('Enamel mount',m,o,X,Z,r*2.86,r*2.44,.61,.621,.92)
        q=(x,y+s*.457,z)
        arc('black',q,r,r*.737,.324,20,1,lip=.073)
        arc(b,add(q,(0,s*.139,0)),r*.942,r*.861,.173,20,1)
        if h==0:
            for a in range(4):
                dx=(a-1.5)*.331*r
                tube(b,(x+dx,y+s*.478,z),.121,r*(1.23-.11*a),2,8,'Pipe')
                tube(c,(x+dx,y+s*.49,z+(.629-.057*a)*r),.132,.213,2,8,'Copper cap')
        elif h==1:
            for a in range(j):
                t=360*a/j
                beam('Leaf',b,polar(q,r*.18,t-33,0,1),polar(q,r*.73,t,0,1),.223,.091,7)
                tube(c,polar(q,r*.673,t,s*.113,1),.133,.32,1,8)
            bolt(add(q,(0,s*.251,0)),mul(Y,s),.377)
        elif h==2:
            for a in range(3):
                t=360*a/3+f.twist
                beam('Press',b,polar(q,r*.72,t,0,1),polar(q,r*.72,t+120,0,1),.146,.229,6)
            tube(c,q,r*.218,.57,1,9)
        elif h==3:
            for a in range(3):
                rr=r*(.743-.228*a)
                arc(c if a==1 else b,add(q,(0,s*.041*a,0)),rr,rr-.132,.189,13,1,a*31+12,a*31+264)
        elif h==5:
            for d in sides:
                center=add(q,(d*r*.298,s*.19,0))
                arc(c if d==1 else b,center,.413*r,.273*r,.178,14,1,label='Carrick link')
                beam('Splice',b,polar(q,r*.631,90*d-19,0,1),
                     polar(q,r*.651,90*d+171,0,1),.116,.073,6)
        elif h==6:
            for a in range(6):
                t=60*a+f.twist
                u=polar(q,r*.694,t,0,1)
                beam('Snow blade',b,q,u,.165,.068,4)
                beam('Branch',c,polar(q,r*.422,t,0,1),polar(q,r*.63,t+19,0,1),.089,.058,4)
            tube(c,q,.216,.462,1,6)
        else:
            for a in range(j):
                t=360*a/j
                u=polar(q,r*.466,t-118/j,0,1)
                v=polar(q,r*.761,t,0,1)
                beam('Comet',b,u,v,.139,.055,6)
                beam('Trail',c,v,polar(q,r*.224,t+118/j,0,1),.069,.113,6)
        bolt((x-r*1.086,y+s*.334,z-r*.683),mul(Y,s),.262)
        bolt((x+r*1.086,y+s*.334,z+r*.683),mul(Y,s),.262)

def forearm(frame,m,b,c,i):
    p=frame.port
    f=FORMS[i];k=f.teeth
    if p==1:
        station('gun',[(16.69,0,1.36,5.018,5.434,.662),(17.75,0,1.618,6.55,6.39,.834),
           (19.37,0,1.47,5.948,6.445,.862),(21.821,0,2.29,4.415,5.32,.55)],'Pressure block')
        tube('black',(25.52,0,2.5),1.411,10.71,0,14)
        box(m,24.84,0,5.458,14.21,4.01,1.329,.381,label='Index rib')
        box('black',25.36,0,6.19,12.42,2.846,.291,.064,label='Upper track')
        station('gun',[(19.73,0,-1.831,4.57,1.61,.42),(26.67,0,-1.21,4.62,1.84,.52),
                       (31.12,0,.44,3.742,2.39,.46)],'Lower shelf')
        for j in range(k):
            box(b,20.09+j*9.57/(k-1),0,6.349,.48,2.578,.133,label='Step')
        for s in sides:
            wing('Riser',m,[(28.75,-.413),(29.211,4.45),(31.638,4.914),(33.14,1.522),(31.32,-1.19)],2.096,s,.569)
            slant('black',29.721,2.719*s,2.091,4,.542,1.911,.312,f.twist*.695)
            slant(c,29.789,2.812*s,2.084,4,.542,1.293,.135,f.twist*.695)
            beam('Spring guide',b,(21.64,2.117*s,-1.49),(29.11,2.329*s,-.61),.199,.34,8)
            bolt((25.11,2.386*s,-1.52),mul(Y,s),.322)
        return
    rig.rails(p)
    for s in sides:
        beam('Shoulder pipe','steel',(17.63,s*2.723,5.684),(27.07,s*2.88,4.29),.286,.209,8)
        box(m,21.817,s*2.88,.29,7.07,.406,1.148,.123,label='Foot casing')
        slant('black',19.087,s*3.102,.242,k,5.68/(k-1),.773,.231,f.twist*.562)
        low=-2.69-f.heel*.21
        if f.cut in ('Vee','Spur','Kite','Cup'):
            wing('Counterweight',m,[(17.76,.213),(25.41,1.11),(24.19,low+.474),(20.74,low)],2.589,s,.431)
            beam('Counterweight edge',b,(17.828,3.057*s,.175),(20.61,3.078*s,low+.083),.161,.233,7)
            box(c,22.029,3.062*s,low+.782,2.87,.102,.357,rot=(7,0,0))
        else:
            arc(m,(21.41,s*2.77,.29),2.616,2.056,.63,12,1,184,354,lip=.085,label='Hand stop loop')
            arc(b,(21.41,s*3.102,.29),2.51,2.209,.126,8,1,213,296)
    # Fixed bridge across the rotating mechanism. The hands, iron post and
    # muzzle devices can remain seated under the entire discharge stroke.
    start=42.;tip=rig.B[p]
    tube('gun',((start+tip-3.53)*.5,0,2.5),.776,tip-start-3.441,0,16,'Core conduit')
    left=RIMS[p]-DEPTH[p]/2-.54;right=RIMS[p]+DEPTH[p]/2+.51
    for point in (left,right):
        tube('gun',(point,0,2.5),1.721,.637,0,17,'Core rest')
        arc(b,(point,0,2.5),1.861,1.676,.3,17)
    if p==0:
        station(m,[(41.28,0,2.65,4.37,5.19,.647),(43.28,0,2.62,5.014,5.45,.861),(45.29,0,2.541,4.33,4.479,.63)],'Nose bridge')
        for s in sides:
            beam('Upper spur',b,(42.22,s*2.254,4.65),(44.939,s*2.118,3.57),.233,.163)
            beam('Under fork',m,(40.693,s*1.729,-1.677),(44.87,s*1.451,1.303),.718,.423,7)
        return
    station(m,[(41.486,0,2.347,4.98,5.343,.761),(42.82,0,2.517,4.815,5.389,.729),
               (left-.15,0,2.657,4.159,4.241,.687)],'Jacket cradle')
    # A shaped cage protects the spinning sleeve. Negative space exposes its
    # moving ribs. The post sits over the fixed forward bearing on long arms.
    for s in sides:
        y=4.58*s if p==2 else 4.39*s
        if f.cut in ('Kite','Harp','Reef','Spur','Bow'):
            # Widen a folded bow around the forward axis.
            y=s*(5.57 if frame.arm=='Bow' else 4.87)
            tips=[(left-.57,2.041*s,3.38),(left+.87,y,4.11),
                  (RIMS[p]+.21*DEPTH[p],y*1.131,4.12+f.heel*.143),(right-.19,y*.93,3.57),(right+.748,1.871*s,2.86)]
            wire(m,tips,.417,8)
            wire(b,[add(q,(-.021,s*.371,.216)) for q in tips],.129)
            for t in tips[1:4]:
                tube('steel',t,.502,.643,1,8,'Lug')
                tube(c,add(t,(0,s*.338,0)),.266,.124,1,8,'Lug light')
            if frame.arm=='Bow':
                peak=(RIMS[p]+.074*DEPTH[p],s*(8.34+f.heel*.5),2.57)
                for q in (tips[1],tips[2],tips[3]):beam('Throwing limb',m,q,peak,.486,.231,7)
                beam('String',c,(left-.21,s*3.07,3.86),peak,.072,.058,6)
                tube('steel',peak,.533,.814,0,10,'Bow tip')
        else:
            bar=(.89*DEPTH[p])
            origin=(RIMS[p],y,1.416)
            panel('Glazed rail',m,origin,X,Z,bar,1.7,.465,.389)
            box(b,RIMS[p],y+s*.258,1.831,bar*.72,.179,.247,label='Button rail')
            slant('black',RIMS[p]-.317*bar,y+s*.27,1.13,k,bar*.635/(k-1),.663,.207,f.twist*.53)
            for side in sides:
                beam('Hook bracket','steel',(RIMS[p]+side*.406*DEPTH[p],y,1.48),
                     (RIMS[p]+side*(.55*DEPTH[p]+.14),s*1.721,2.53),.481,.375,8)
        if p==2:
            beam('Bridge chord',b,(right+.612,1.526*s,2.681),(74.661,2.391*s,3.159),.356,.247,7)
    if p==2:
        station('gun',[(right+.163,0,2.514,4.34,4.078,.718),(71.88,0,2.73,5.661,5.393,.584),
                       (76.948,0,2.516,4.244,4.484,.719),(83.781,0,2.5,3.216,3.404,.574)],'Telescope')
        for s in sides:
            wing('Telescope trim',m,[(71.626,1.303),(72.816,4.67),(77.819,4.17),(81.574,2.948),(75.462,1.422)],2.286,s,.544)
            slant(b,73.712,2.897*s,3.025,k,3.673/(k-1),1.29,.195,-f.twist*.62)
    else:
        tube(m,(62.181,0,2.5),2.121,4.091,0,16,'Pressure joint')
        arc(b,(61.73,0,2.5),2.335,2.051,.649,16,lip=.067)

def exit_port(frame,m,b,c,i):
    p=frame.port;f=FORMS[i];r=f.lip;k=f.teeth
    tip=rig.B[p];length=(4.62,5.62,7.116,5.826)[p]
    q=(tip-.5*length,0,2.5)
    hollow=.43+r*.161
    arc('black',q,r*.84,hollow,length,20,label='Black throat')
    arc('steel',add(q,(.5*length-.512,0,0)),r,hollow+.084,.984,20,lip=.18,label='Muzzle face')
    arc(m,add(q,(-.286,0,0)),r*.96,r*.79,length-.887,18,lip=.141,label='Kiln glaze')
    # The optical vents open on the bore axis, separate from the solid receiver.
    for j in range(k):
        t=360.*j/k+f.twist
        arc(b,add(q,(-.373,0,0)),r*1.069,r*.896,length*.573,4,0,
            t-126/k,t+126/k,.074,'Ceramic petals')
        arc(c,add(q,(.5*length-.748,0,0)),r*1.01,r*.968,.137,4,0,t-96/k,t+96/k)
        tube('black',polar(q,r*.726,t,.5*length-.057),r*.088,.126,0,7,'Exit baffle')
        tube(c,polar(q,r*.726,t,.5*length+.017),r*.052,.034,0,7,'Exit light')
    arc('gun',add(q,(-.427*length,0,0)),r*1.025,r*.812,.517,16,lip=.089,label='Clamp')
    if f.cut in ('Ladder','Rail','Spur'):
        for j in range(3):
            arc('steel',(tip-1.431-j*length*.15,0,2.5),r*1.124,r*1.04,.122,16,label='Air fin')
    elif f.cut in ('Vee','Kite','Harp'):
        for s in sides:
            for j in (-1,1):
                u,v=(tip-.836*length,r*.756*s,2.5+j*r*.76),(tip-.466,r*.936*s,2.5+j*r*.721)
                beam('Slot guide','gun',u,v,.246,.145,7)
                tube(c,v,.119,.089,0,7)
    else:
        for s in sides:
            arc('steel',(tip-.426*length,0,2.5),r*1.159,r*.966,.407,7,0,90*s-61,90*s+61,.077,'Lock keeper')
    if p==2:arc('gun',(84.15,0,2.5),1.871,.884,1.611,16,lip=.141)

def particulars(frame,m,b,c,i):
    p=frame.port
    f=FORMS[i]
    # Relief dots on the actual removable magazine register its matching house.
    rig.resume_part(p,'mag')
    for s in sides:
        for j in range(house(i)+1):
            if p==1:
                anchor=(-5.912+.721*j,2.391*s,-12.61)
                tube(c,anchor,.147,.109,1,8,'Charge window')
            else:
                step=1.77 if house(i)<5 else 7.08/house(i)
                anchor=(10.971+.217*j*step/1.77,2.339*s,-5.987-j*step)
                box('black',*anchor,1.254,.29,.729,.067,rot=(7,0,0),label='Feed channel')
                box(c,*add(anchor,(0,s*.167,0)),.919,.129,.34,.048,rot=(7,0,0),label='Charge window')
    rig.resume_part(p,'action')
    for s in sides:
        if p==1:box('black',26.77,s*2.819,3.676,2.577,.101,.261,rot=(1,0,0),label='Phase line')
        else:
            # Two independent indexing teeth on the moving shuttle.
            for j in range(2):
                box('brass',14.57+1.24*j,s*3.264,2.501,.207,.118,.667,
                    rot=(f.twist*.48,0,0),label='Index')
    rig.resume_part(p,'frame')
    # The maker's brass token is a real three-dimensional stamp.
    p0=(REAR[p]-.656,0,ZLIGHT[p]-1.491)
    if p!=1:number(b,p0[0],p0[1],p0[2]-2.037,str(67+i),.36)
