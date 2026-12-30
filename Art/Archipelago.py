"""Fluxfall • Archipelago. Six made-to-fit, moving naval instruments.

python -B Art/Archipelago.py --export
python -B Art/Archipelago.py --check
blender -b --factory-startup -t 1 --disable-autoexec --python-exit-code 1 -P Art/Archipelago.py -- --studio [--plate]

The handle, trigger, sights, magwell and service rail conform to Afterstorm.
The receiver, breech furniture, dial, rotor, cam, pawls, muzzle and plating
are built here in cm around those interfaces. The entire set uses one rig per
receiver and the same nine-piece assembly in Blender and in gameplay.
"""
from pathlib import Path
from collections import Counter
import sys,math
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
BASE=HERE.parent
sys.path.insert(0,str(HERE))
import AfterstormStudio as rig
from AuroraForge import (PALETTE, X,Y,Z, sides,add,mul,sub,cross,dot,polar,arc,beam,
    box,tube,panel,wing,bolt,wire,slant,number,triangles,serialized,deserialize,library,
    station,extrusion,dpad,scale,slot,rounded)
NAMES='fulmar catspaw polestar cutwater helmsman shearwater'.split()
SOCKETS=(0,1,2,3,0,2)
COATS='soundblue bitters starwhite coralshell ochre reefgreen'.split()
TRIMS='gullbone foliogold irisblue biscayne fireveil shellwhite'.split()
LAMPS='splash coin moonrise dawn chimney seafoam'.split()
PIGMENTS=('165b8a','542336','e4edf8','bc3249','cf7423','087564',
          'dcebee','e0b973','3953b8','f8d699','334151','d3ede1',
          '57efff','ffc55e','aeb1ff','ff5b79','ff8830','75feae')
PALETTE.update({k:tuple(bytes.fromhex(v)) for k,v in zip(COATS+TRIMS+LAMPS,PIGMENTS)})
TRI=BASE/'Content'/'Models'

def keys(n):
    i=SOCKETS[n]
    def local(values,slot):
        a=['']*4
        a[slot]=values[n]
        return a
    rig.NAMES=local(NAMES,i)
    rig.CAST=local(COATS,i)
    rig.LIGHT=local(LAMPS,i)
    rig.MARK=local(TRIMS,i)
    return i,COATS[n],TRIMS[n],LAMPS[n]

def dial(i,d,r,marks):
    m,c,b=rig.CAST[i],rig.LIGHT[i],rig.MARK[i]
    x,z=rig.REAR[i],rig.ZLIGHT[i]
    rig.instrument(i,r)
    for j in range(marks):
        a=360/marks*j
        arc(c if j==0 else 'steel',(x-.79,0,z),r+.21,r+.059,.142,3,0,
            a-90/marks,a+90/marks,label='Raised chapter ring')
    # Two polished rails cradle the dial. A status spine is visible in first person.
    for s in sides:
        y=(3.51,2.94,3.26,4.00)[i]
        x1=x+(min(9.4,-x-5.4))
        wing('Stern cheek',m,[(x-.18,z-1.72),(x+.15,z+2.68),(x1-.31,z+2.16),
                              (x1,z+.52),(x+1.08,z-2.21)],y,s,.431)
        beam('Quarter line',b,(x+.54,s*(y+.472),z+2.11),(x1-.65,s*(y+.47),z+1.74),.12,.084,7)
        for j in range(3 if i==1 else 5):
            t=x+.68+j*.667
            box('black',t,s*(y+.48),z+.86,.456,.17,1.54-.079*j,rot=(14,0,0))
            box(c if j<d%3+2 else b,t,s*(y+.591),z+.84,.21,.069,1.02-.07*j,rot=(14,0,0))
        bolt((x+.83,s*(y+.457),z-.611),mul(Y,s),.323)
        p=(x-.025,y*s,z+2.0)
        tube('gun',p,.648,1.125,0,10,'Twin tell')
        arc('steel',add(p,(-.608,0,0)),.657,.481,.172,10)
        tube(c,add(p,(-.656,0,0)),.421,.178,0,9,'Bridge light')
    number(b,x-.568,0,z-.71,str(61+d),.39)

def crown(i,x,r,bore=.69):
    """Ceramic muzzle, open bore, recessed flash grooves and tie bolts."""
    m,c,b=rig.CAST[i],rig.LIGHT[i],rig.MARK[i]
    p=(x-2.88,0,2.5)
    arc('black',p,r,bore,5.74,18)
    arc('steel',add(p,(2.415,0,0)),r+.127,bore+.095,.86,18,lip=.17)
    arc(m,add(p,(-.316,0,0)),r+.214,r-.166,3.91,12,lip=.24)
    for j in range(6):
        a=60*j+30
        arc('gun',add(p,(-.67,0,0)),r+.269,r+.136,2.52,3,a=a-14,b=a+14)
        arc(c,add(p,(1.82,0,0)),r+.166,r-.024,.264,3,a=a-21,b=a+21)
        tube(b,polar((x-.044,0,2.5),.5*(r+bore),a),.136,.069,0,7,'Face rivet')

def rollers(n):
    i,m,b,c=keys(n)
    # A common linear interface accepts the light ratchet and the heavier boiler.
    hot=n==4
    xx=18.42
    p=(xx,-3.979,2.5)
    tube('black',add(p,(0,.669,0)),2.21,.78,1,20)
    tube('brass',add(p,(0,.41,0)),.497,1.5,1,10)
    for s in sides:
        box('steel',xx,-3.55,2.5+s*2.36,17.52,.76,.57,.111,label='Index track')
    for t in [10.10,26.17]:
        box(m,t,-4.05,2.53,1.316,1.38,6.23,.368,label='Side retainer')
        for z in (.25,4.81):bolt((t,-4.74,z),mul(Y,-1),.308)
    # Downward-facing selector plate and different markings on the ejection side.
    wing('Regulator',m,[(17.61,.61),(18.69,5.24),(23.47,5.29),(26.28,3.74),
                        (24.63,-.13),(19.1,-.24)],3.23,1,.398)
    box('black',21.68,3.64,2.62,6.01,.278,2.98,.34,label='Oil sight')
    for j in range(7 if hot else 3):
        k=7 if hot else 3
        x=21.71+(j-(k-1)*.5)*5.01/k
        box(c if j==k-1 or hot else b,x,3.827,2.36+.099*j,.48 if hot else 1.17,.152,
            1.24+.13*j,rot=(12,0,0),label='Pressure windows')
    for j in range(5):
        box('gun',19.22+j*1.42,0,5.82,1.13,4.88,.84,.145,label='Skylight')
        box(b,19.22+j*1.42,0,6.24,.49,4.41,.104,label='Heat tape')
    rig.part(i,'rotor')
    tube('black',p,1.644,.635,1,24,'Valve backing')
    arc('brass',add(p,(0,-.305,0)),1.71,1.388,.325,20,1,lip=.082)
    for j in range(12):
        a=j*30
        box('steel',*polar(p,1.777,a,0,1),.233,.43,.36,rot=(a-90,0,0),label='Ratchet tooth')
    for j in range(5 if hot else 3):
        a=360*j/(5 if hot else 3)
        q=polar(p,1.315,a,-.397,1)
        beam('Governor',m,add(p,(0,-.375,0)),q,.157,.275,6)
        tube(c,q,.241,.216,1,10,'Lobe')
    tube('steel',add(p,(0,-.432,0)),.51,.286,1,10,'Pivot')
    tube(c,add(p,(0,-.594,0)),.276,.077,1,8,'Gimbal')
    for s,key in zip(sides,('pawl_l','pawl_r')):
        rig.part(i,key)
        z=2.5+s*2.13
        box('black',xx,-4.08,z,11.778,.63,.53,.112,label='Crank')
        for j in range(-6,7):
            box('steel',xx+j*.783,-4.133,z-.348*s,.252,.48,.231,label='Dog')
        box(m,xx-s*1.22,-4.439,z,7.43,.529,.798,.139,label='Counterweight')
        slant(c,xx-s*1.22-2.56,-4.726,z,7 if hot else 3,.76,.518,.29,21*s)
    rig.part(i,'cam')
    p=(rig.REAR[i]-.986,0,rig.ZLIGHT[i])
    arc('brass',p,1.984,1.652,.341,18,lip=.079)
    a=64 if hot else 38
    arc(c,add(p,(-.224,0,0)),1.965,1.322,.194,7,a=210-a,b=210+a)
    tube('steel',p,.48,.521,0,12)
    beam('Manometer needle',c,add(p,(-.28,0,0)),polar(p,1.689,210,-.21),.193,.063,8)

def rotor_rifle(n):
    i,m,b,c=keys(n)
    rig.rails(i)
    dial(i,n,2.38,7 if n==4 else 3)
    # Port keeps the established bayonet and muzzle device envelope.
    tube('gun',(46.17,0,2.5),1.62,10.09,0,14)
    crown(i,53.8,2.08 if n==0 else 2.34)
    if n==0:
        # Fulmar. Paired swept fins meet a three-station ratchet.
        for s in sides:
            wing('Flight cheek',m,[(41.12,-.33),(41.42,4.91),(44.48,6.31),
                (51.34,4.43),(52.01,2.35),(46.24,.11)],2.747,s,.792)
            wing('Spar',b,[(42.37,4.89),(44.65,5.71),(50.53,4.16),
                (50.98,3.43),(44.11,4.61)],3.54,s,.189)
            for j in range(3):
                x=44.48+j*1.72
                box('black',x,3.642*s,2.39+.254*j,1.173,.185,2.52-.63*j,.061,rot=(21,0,0))
                box(c,x,3.754*s,2.39+.254*j,.544,.113,1.94-.63*j,rot=(21,0,0),label='Time gate')
            beam('Tension stay','brass',(41.82,s*3.114,-.312),(50.34,s*3.069,1.863),.177,.112,8)
            for j in range(4):
                x=42.66+j*1.16
                box(b,x,1.21*s,5.636,.499,2.19,.139,rot=(0,-16*s,0))
        for j in range(3):
            arc('steel' if j>0 else c,(44.62+j*1.09,0,2.5),2.58,1.68,.41,14,a=180,b=360,lip=.08)
    else:
        # Helmsman. External coolant drums and a banded copper return.
        station('gun',[(40.9,0,2.55,4.91,5.52,.679),(42.49,0,2.6,7.42,6.31,1.255),
                       (46.16,0,2.4,7.17,6.33,1.41),(47.94,0,2.51,4.78,5.51,.88)],'Burner')
        for s in sides:
            p=(45.3,s*3.51,1.78)
            tube('black',p,1.517,7.01,0,14)
            for j in range(5):
                arc(m if j in (0,4) else 'brass',add(p,(-2.66+j*1.33,0,0)),1.701,1.36,.791,14,lip=.173)
                arc(c,add(p,(-2.066+j*1.33,0,0)),1.555,1.281,.21,14)
            tube('steel',add(p,(3.615,0,0)),1.18,.414,0,12)
            tube(c,add(p,(-3.56,0,0)),.844,.25,0,12)
            wire('brass',[(42.31,3.16*s,2.7),(43.88,4.17*s,4.31),(47.51,4.17*s,4.31),(49.21,1.8*s,3.4)],.22,8)
            box(b,45.53,2.31*s,5.31,6.281,1.29,1.573,.255,rot=(-8,0,0))
        for j in range(7):box('steel',42.49+j*.74,0,5.74,.37,3.02,.81,.118,label='Vent stack')
        tube('gun',(45.129,0,-1.28),1.245,6.575,0,12,'Blowoff tank')
        for x in (42.97,46.94):arc(m,(x,0,-1.28),1.377,1.091,.646,12,lip=.157)
    rollers(n)

def catspaw(n):
    i,m,b,c=keys(n)
    dial(i,n,2.179,6)
    # Open-sided bridge with a floating underlug and numbered jewel caps.
    station('gun',[(16.71,0,1.16,4.28,5.84,.68),(17.61,0,1.63,6.71,6.31,.91),
                   (19.07,0,1.33,6.04,6.52,.83),(21.88,0,2.16,4.83,5.31,.54)],'Heel plate')
    tube('gun',(25.36,0,2.5),1.478,10.81,0,14)
    crown(i,35.6,2.139,.86)
    box(m,25.02,0,5.459,13.62,4.18,1.323,.38,label='Sight rib')
    box('black',25.81,0,6.17,12.24,2.78,.286,.064,label='Dorsal strip')
    for j in range(7):box('steel',21.69+j*1.367,0,6.367,.418,2.44,.204)
    for s in sides:
        wing('Cat ear',m,[(16.95,1.29),(17.21,4.24),(19.78,6.01),(22.14,4.59),(20.14,.18)],3.21,s,.557)
        bolt((19.26,3.758*s,3.18),mul(Y,s),.667)
        slant(b,18.51,s*3.797,4.486,3,.6,.934,.33,-22)
        wire('brass',[(17.12,s*1.99,.69),(18.39,s*2.21,-1.51),(23.06,s*2.27,-1.985)],.212,8)
        wing('Bow fang',m,[(28.95,-.74),(30.22,4.64),(32.59,4.766),(34.48,1.23),(31.11,-1.81)],2.159,s,.661)
        slant('black',30.33,2.797*s,1.95,4,.776,2.04,.555,-18)
        slant(c,30.366,2.873*s,1.956,4,.776,1.534,.23,-18)
    rig.part(i,'rotor')
    p=(12.36,0,.78)
    tube('black',p,1.231,8.391,0,16,'Cylinder axle')
    for j in range(6):
        a=90+60*j
        q=polar(p,1.72,a)
        tube('steel',q,.94,8.319,0,12,'Sleeve wall')
        arc(m,q,1.017,.841,5.88,12,lip=.241)
        for d in (-3.52,3.52):
            arc('brass',add(q,(d,0,0)),.994,.758,.374,12)
            tube(c,polar(q,.997,a,d),.166,.341,0,8,'Primer')
        for k in (-1,1):
            box(c if j%2 else b,*polar(q,.988,a,k*1.156),1.721,.173,.35,rot=(0,0,-a),label='Cylinder jewel')
    rig.part(i,'pawl_l')
    p=(rig.REAR[i]-.916,0,rig.ZLIGHT[i])
    arc('steel',p,1.871,1.473,.273,24)
    for j in range(6):
        a=90+j*60
        arc(c if j==0 else m,add(p,(-.184,0,0)),1.812,1.356,.207,5,a=a-19,b=a+19)
        tube('brass',polar(p,1.621,a,-.307),.124,.148,0,7)
    beam('Compass hand',c,p,polar(p,1.32,90),.226,.054,8)
    tube('black',p,.482,.416,0,12)
    tube(c,add(p,(-.22,0,0)),.244,.097,0,10)
    rig.part(i,'pawl_r')
    p=(-10.22,0,-.29)
    tube('steel',p,.56,2.315,1,10)
    for s in sides:
        beam('Hammer tine','steel',p,(-12.33,.934*s,1.37),.346,.263,7)
        tube(m,(-12.31,.958*s,1.35),.645,.587,1,10)
    box(m,-12.45,0,1.721,1.452,2.24,.639,.187,rot=(-27,0,0),label='Hammer spur')
    for j in range(3):box('brass',-12.941+.353*j,0,2.21-j*.169,.184,2.195,.176,rot=(-27,0,0))
    rig.part(i,'cam')
    tube('black',(25.31,0,-1.791),1.098,8.72,0,12)
    for s in sides:
        wing('Balance hook',m,[(20.51,-1.11),(21.34,.237),(27.41,-.36),
                (30.51,-1.38),(29.12,-3.73),(22.54,-3.15)],1.059,s,.825)
        beam('Lanyard',b,(22.09,1.958*s,-1.318),(28.43,1.96*s,-2.001),.15,.167,8)
        arc('brass',(28.35,1.811*s,-2.66),1.029,.641,.433,12,1)
        tube(c,(28.35,1.841*s,-2.66),.475,.559,1,10)

def longarm(n):
    i,m,b,c=keys(n)
    rig.rails(i)
    pole=n==2
    dial(i,n,2.47,8 if pole else 3)
    for s in sides:
        wing('Sled',m,[(17.91,.36),(19.14,5.03),(21.34,5.91),(26.74,4.487),
             (24.74,-.347),(20.38,-.64)],3.129,s,.544)
        wing('Plumb line',b,[(19.44,.94),(20.65,5.13),(21.54,5.05),(20.354,.704)],3.64,s,.171)
        box('black',23.55,3.75*s,2.71,3.974,.355,2.74,.141,label='Sight glass')
        for j in range(5):
            x=22.17+j*.673
            box(c if j<3 else b,x,3.997*s,2.66,.314,.104,1.086+(j%3)*.355,rot=(14,0,0))
    box('gun',21.72,0,5.61,7.87,5.64,1.14,.23,label='Carriage')
    for j in range(7):box('steel',18.91+j*.94,0,6.25,.357,4.78,.468)
    tube('gun',(63.373,0,2.5),1.538,44.37,0,16,'Barrel')
    crown(i,90.6,2.412,.777 if pole else .96)
    for x in (43.321,70.95,77.28):
        box(m,x,0,2.34,2.62,6.41,6.38,.772,label='Bulkhead')
        for s in sides:
            bolt((x,s*3.243,2.48),mul(Y,s),.648)
            box(b,x,s*3.23,4.53,1.61,.172,.411)
    for s in sides:
        tube('steel',(57.38,s*2.58,2.47),.392,27.92,0,10,'Slide rail')
        wire('brass',[(43.65,2.46*s,1.593),(45.55,2.21*s,.39),(68.533,s*2.21,.39),
                      (70.35,s*2.46,1.593)],.181,8)
    if pole:
        # Polestar. A sequence of open octagonal flux gates over the barrel.
        for j in range(4):
            x=45.29+1.78*j
            arc(b if j%2 else m,(x,0,2.5),3.454,2.114,.853,8,lip=.141)
            arc(c,(x+.525,0,2.5),3.116,2.853,.166,8)
        for j in range(5):
            x=72.844+2.31*j
            arc('steel' if j%2 else b,(x,0,2.5),3.089,1.923,.675,8,lip=.13)
            arc(c,(x+.398,0,2.5),2.696,2.254,.268,8)
        for s in sides:
            beam('Keel',m,(43.61,s*1.73,-.047),(76.9,s*1.78,-.693),.472,.663,8)
            wire('brass',[(78.23,2.22*s,4.257),(83.87,1.68*s,4.23),(87.19,1.46*s,3.711)],.19,8)
    else:
        # Shearwater. Forked prow, external drawcords, and a three-tine head.
        for s in sides:
            wing('Barb root',m,[(70.13,2.563),(74.16,5.641),(84.55,4.374),
                       (87.352,2.423),(81.64,.025),(73.083,.067)],3.012,s,.69)
            wing('Nacre insert',b,[(74.164,4.93),(83.327,3.95),(85.23,3.01),
                       (75.98,3.524)],3.737,s,.183)
            beam('Lance tine','steel',(74.203,3.962*s,2.645),(88.57,3.179*s,2.51),.378,.126,10)
            beam('Tip',c,(85.66,3.37*s,2.635),(88.991,3.1*s,2.53),.281,.041,8)
            for j in range(4):box(c,74.09+j*1.469,s*3.814,1.572,.412,.19,1.35,rot=(37,0,0))
            wire('brass',[(43.814,2.858*s,2.548),(45.61,3.64*s,1.517),
                 (51.074,3.12*s,.296),(72.49,s*2.879,.344)],.216,8)
        for x in [45.441,47.262,49.083]:
            arc(m,(x,0,2.5),2.471,1.31,.831,14,lip=.16)
            arc(c,(x+.614,0,2.5),2.29,1.614,.192,14)
    rig.part(i,'rotor')
    p=(-23.08,0,2.75)
    arc('brass',p,2.209,1.843,.376,24,lip=.071)
    for j in range(8 if pole else 3):
        a=360*j/(8 if pole else 3)+(0 if pole else 90)
        t=polar(p,1.829,a,-.343)
        beam('Compass rose' if pole else 'Prong',c if j%2==0 else 'steel',p,t,.186,.052,7)
        tube(c,t,.206,.249,0,10)
    tube(b,p,.497,.575,0,12)
    tube(c,add(p,(-.352,0,0)),.291,.355,0,10)
    for s,key in zip(sides,('pawl_l','pawl_r')):
        rig.part(i,key)
        tube('gun',(62.684,s*2.58,2.47),.854,12.57,0,12,'Rolling sleeve')
        for j in range(4):arc('brass',(57.154+j*.788,s*2.58,2.47),.952,.761,.4,10)
        if pole:
            wing('Chamber blade',m,[(59.21,2.29),(60.24,4.79),(66.41,5.51),
                              (68.46,4.691),(67.834,1.4),(60.93,1.554)],3.01,s,.957)
            for j in range(5):
                box('black',61.247+j*1.329,3.987*s,3.435,.91,.255,2.169,.061,rot=(19,0,0))
                box(c,61.247+j*1.329,4.138*s,3.435,.357,.109,1.779,rot=(19,0,0))
        else:
            beam('Harpoon rack',m,(56.48,s*2.68,2.77),(66.73,3.46*s,4.471),.485,.886,8)
            wing('Retracting barb',m,[(57.151,3.89),(63.27,5.482),(68.822,3.411),
                        (66.71,1.219),(60.67,1.203)],2.936,s,1.183)
            wing('Spar',c,[(58.14,3.79),(63.65,4.463),(68.358,3.339),
                         (63.13,3.078)],4.137,s,.174)
            slant('steel',61.24,4.192*s,2.152,5,1.139,.962,.272,-35)
    rig.part(i,'cam')
    p=(20.32,-3.51,.07)
    tube('black',p,.849,1.339,1,12)
    beam('Crank','brass',p,(16.39,-4.66,-1.071),.416,.596,10)
    tube('steel',(16.41,-4.772,-1.114),.832,1.89,1,10)
    tube(c,(16.41,-5.76,-1.114),.519,.283,1,10)
    bolt((20.32,-4.22,.07),mul(Y,-1),.495)

def cutwater(n):
    i,m,b,c=keys(n)
    rig.rails(i)
    dial(i,n,2.839,7)
    # Pressure turbine. Each outer tube carries three ports around a central slug bore.
    for s in sides:
        wing('Lock cheek',m,[(17.575,.13),(18.28,4.89),(20.38,6.058),
             (26.47,4.311),(24.97,-.279)],3.248,s,.663)
        arc('gun',(21.571,3.927*s,2.68),2.293,1.529,.334,16,1,lip=.059)
        tube('black',(21.571,4.032*s,2.68),1.559,.275,1,16)
        for j in range(7):
            a=j*360/7
            q=polar((21.571,4.261*s,2.68),1.076,a,0,1)
            tube(c,q,.272,.17,1,8,'Port light')
        tube('steel',(21.571,4.282*s,2.68),.585,.2,1,10)
    box('black',21.36,0,5.81,6.11,5.561,1.429,.36)
    for j in range(5):box(m,18.77+1.248*j,0,6.517,.841,4.046,.513,.113,label='Cover rib')
    station('gun',[(41.02,0,2.18,4.936,5.52,.75),(43.92,0,2.461,8.782,8.082,1.426),
            (45.58,0,2.5,9.563,8.986,1.881)],'Turret bearing')
    tube('black',(46.36,0,2.5),3.19,1.61,0,20)
    arc(m,(45.641,0,2.5),4.643,3.442,1.279,18,lip=.225)
    arc(c,(46.423,0,2.5),4.169,3.754,.193,18)
    for s in sides:bolt((44.27,s*4.613,2.381),mul(Y,s),.745)
    rig.part(i,'rotor')
    tube('gun',(56.66,0,2.5),1.567,19.131,0,16,'Slug barrel')
    crown(i,68.2,1.517,1.127)
    for s in sides:
        p=(56.761,3.03*s,2.5)
        tube('black',p,1.444,18.226,0,14,'Outer bore')
        for j in range(4):arc('steel',add(p,(-6.531+1.213*j,0,0)),1.554,1.313,.484,14)
        for j in range(3):
            a=120*j
            q=polar(p,.782,a)
            arc('steel',add(q,(8.52,0,0)),.563,.361,4.597,10)
            arc(c,add(q,(9.975,0,0)),.683,.516,.319,10)
        box(m,58.413,3.03*s,2.5,8.318,2.77,3.287,.661,label='Piston jacket')
        slant(c,55.81,s*4.451,2.5,5,1.267,2.257,.452,-24)
    for x in (48.11,61.42):
        box('gun',x,0,2.5,1.54,9.224,3.73,.472,label='Crossbrace')
        for s in sides:bolt((x,4.625*s,2.5),mul(Y,s),.493)
    rig.part(i,'cam')
    box('black',-18.32,0,2.5,.678,4.55,1.794,.297,label='Aperture monitor')
    for s in (-1,0,1):
        p=(-18.763,1.433*s,2.5)
        arc('brass',p,.69,.482,.348,12)
        if s==0:tube(c,p,.41,.382,0,10,'Slug indicator')
        else:
            for j in range(3):tube(c,polar(p,.265,120*j),.152,.38,0,8,'Fan indicator')
    for s,k in zip(sides,('pawl_l','pawl_r')):
        rig.part(i,k)
        p=(-15.82,3.78*s,3.14)
        tube('black',p,.742,1.39,1,10)
        beam('Gate lift','brass',p,(-12.969,4.892*s,4.653),.28,.478,10)
        wing('Pressure vane',m,[(-14.211,3.76),(-13.91,5.61),(-9.96,5.556),(-10.77,3.692)],4.389,s,.661)
        slant(c,-13.221,5.132*s,4.697,4,.771,1.23,.356,-13)
        bolt((-15.82,4.49*s,3.14),mul(Y,s),.555)

def assemble():
    library.clear()
    for n,fn in enumerate((rotor_rifle,catspaw,longarm,cutwater,rotor_rifle,longarm)):
        i,m,b,c=keys(n)
        rig.grip(i);rig.reservoir(i);rig.drive(i);rig.sight(i)
        rig.resume_part(i,'frame');rig.yoke(i);rig.butt(i);fn(n)
        rig.pack(i)
        # Keep a single compact emitter section per part. Restrict service
        # parts to the same draw-call budget as the production receiver.
        for key in rig.SLOTS:
            pieces=library[NAMES[n]+'_'+key]
            mapping={'marigold':'brass','glass':'gun','mirror':'steel'}
            if key!='frame':
                mapping.update({b:'steel'})
                if key in ('pawl_l','pawl_r','cam','trigger','iron'):mapping.update({'gun':'black'})
            pieces[:]=[(title,mapping.get(mat,mat),v,f) for title,mat,v,f in pieces]
    rig.NAMES=NAMES

def check():
    unique=set()
    for n,name in enumerate(NAMES):
        whole=b'';total=0;sections=0
        for slot in rig.SLOTS:
            k=name+'_'+slot
            mesh=library[k]
            expected=''.join(serialized((PALETTE[m],a,b,c) for m,a,b,c in triangles(mesh))).encode('ascii')
            raw=(TRI/(k+'.tri')).read_bytes()
            assert raw==expected and raw.endswith(b'\n'),k
            whole+=raw
            faces=list(deserialize(raw.splitlines()))
            edges=Counter();vol=0.;colors=set()
            for color,a,b,c in faces:
                normal=cross(sub(b,a),sub(c,a))
                assert dot(normal,normal)>1.e-11,(k,a,b,c)
                vol+=dot(normal,a)
                edges.update(((a,b),(b,c),(c,a)))
                colors.add(color)
            assert vol>0 and all(v==edges[b,a] for (a,b),v in edges.items()),k
            if slot=='frame':
                assert PALETTE[LAMPS[n]] in colors,k
                assert PALETTE[COATS[n]] in colors,k
            assert 1<=len(colors)<=9,(k,colors)
            total+=len(faces);sections+=len(colors)
        assert whole==(TRI/(name+'_preview.tri')).read_bytes() and len(whole)<8*1024*1024
        # Distinct geometry, independent of color and identity strings.
        code=tuple(sum(len(item[2]) for item in library[name+'_'+slot]) for slot in rig.SLOTS)
        assert code not in unique,(name,code)
        unique.add(code)
        print(name,total,'triangles',sections,'material sections',flush=True)
        assert 12000<total<26000 and sections<=46,(name,total,sections)
    print('PASS · six original receivers, 54 manifold part meshes, six exact previews')

def exhibition(g):
    import bpy
    create=g.create
    sc=bpy.data.scenes.new('Archipelago   /   field atlas')
    bpy.context.window.scene=sc
    sc.render.engine='CYCLES';sc.cycles.samples=8;sc.cycles.use_denoising=True;sc.cycles.device='CPU'
    sc.render.threads_mode='FIXED';sc.render.threads=1
    sc.render.resolution_x=1752;sc.render.resolution_y=1296;sc.render.resolution_percentage=100
    sc.view_settings.view_transform='AgX';sc.view_settings.look='AgX - Medium High Contrast'
    sc.render.image_settings.file_format='PNG';sc.render.image_settings.color_mode='RGB'
    sc.render.use_stamp=False
    sc.world=bpy.data.worlds.new('Underwater light');sc.world.use_nodes=True
    sc.world.node_tree.nodes.get('Background').inputs[0].default_value=(.28,.36,.47,1)
    sc.camera=g.camera(sc,'Front',(0,-348,0),(0,0,0),39)
    sc.camera.data.type='ORTHO';sc.camera.data.ortho_scale=292
    mats={}
    def ink(c):
        if c in mats:return mats[c]
        m=bpy.data.materials.new('Ink '+c);m.use_nodes=True
        nodes=m.node_tree.nodes
        n=nodes.new('ShaderNodeEmission')
        n.inputs['Color'].default_value=g.staging.color(tuple(bytes.fromhex(c)))
        n.inputs['Strength'].default_value=1.36 if int(c[:2],16)>55 else .83
        m.node_tree.links.new(n.outputs[0],nodes.get('Material Output').inputs[0])
        mats[c]=m
        return m
    def rectangle(x,z,w,h,c,y=42):
        mesh=bpy.data.meshes.new('Rect')
        v=[(x,y,z),(x+w,y,z),(x+w,y,z+h),(x,y,z+h)]
        mesh.from_pydata(v,[],[(0,1,2,3)]);mesh.materials.append(ink(c))
        obj=create(sc,'Inset',mesh);obj.visible_shadow=False;obj.visible_diffuse=False
    def label(text,x,z,size,c='f3f9fb',right=False):
        curve=bpy.data.curves.new(text,'FONT')
        curve.body=text;curve.size=size;curve.space_character=1.04
        if right:curve.align_x='RIGHT'
        curve.materials.append(ink(c))
        obj=create(sc,text,curve)
        obj.rotation_euler=(math.pi/2,0,0);obj.location=(x,-61,z)
        obj.visible_shadow=False;obj.visible_diffuse=False
    rectangle(-160,-120,320,240,'081125',49)
    label('FLUXFALL',-136,95,5.5,'85d9ee')
    label('ARCHIPELAGO',-136,81.5,14.5)
    label('FIELD ATLAS   /   61 - 66',135,95,4.15,'b4d5e8',True)
    label('SIX RECEIVERS     /     48 WEAPONS',135,82.6,5.4,'edf5d8',True)
    for n,name in enumerate(NAMES):
        i=SOCKETS[n]
        x=(-70.7,70.7)[n%2];z=47.1-60.53*(n//2)
        shade=PIGMENTS[12+n]
        rectangle(x-68.34,z-28.7,136.68,57.4,'16293d' if n%3 else '183146')
        rectangle(x-68.34,z-28.64,136.68,11.11,'0d1d2d',40)
        rectangle(x-68.31,z-28.63,.9,11.1,shade,39)
        rectangle(x-63.54,z+23.39,9.71,.51,shade,39)
        label(str(n+61),x-63.51,z+17.79,4.99,shade)
        label(name.upper(),x-63.51,z-25.48,6.95)
        role=('BURST RIFLE','HAND CANNON','RAIL RIFLE','SCATTERGUN','SUPPORT GUN','HARPOON')[n]
        label(role,x+63.65,z-24.75,4.31,shade,True)
        p=create(sc,name.title())
        c=(rig.B[i]+rig.REAR[i])/2
        s=(1.33,1.36,.983,1.211,1.33,.989)[n]
        p.location=(x+(.0 if i==2 else 2.5),0,z+7.54)
        p.rotation_euler=(math.radians(15),math.radians(-8.1),math.radians(16 if n%2 else 19))
        p.scale=(s,s,s)
        for slot in rig.SLOTS:
            obj=create(sc,name+' '+slot,g.staging.make(name+'_'+slot)[0],p)
            obj.location=(-c,0,0)
    for x in (-72,72):
        for z in (64.,-3.,-72.):
            g.light(sc,(x-41,-58,z+46),(x,0,z),45651,45,(.89,.96,1),'Port softbox')
            g.light(sc,(x+26,25,z+32),(x,0,z),42441,37,(.45,.75,1),'Rim')
            g.light(sc,(x+47,-28,z-34),(x,0,z),19220,28,(1,.664,.317),'Copper bounce')
    sc.render.filepath='//../Previews/Archipelago.png'
    return sc

def studio():
    # Replay nine moving service parts with hand, trigger and withdrawal
    # animation from the same socket motion used by the shipping gun rig.
    import bpy
    import AfterstormGallery as gallery
    gallery.staging.COAT=tuple(COATS+TRIMS)
    gallery.staging.LAMP=tuple(LAMPS)
    assemble()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.edit.use_global_undo=False
    for hands in (False,True):
        for n,name in enumerate(NAMES):
            i=SOCKETS[n]
            keys(n);gallery.NAMES=rig.NAMES
            scene=bpy.context.scene if not n and not hands else bpy.data.scenes.new(name)
            gallery.prepare(scene,i,hands)
            scene.name=str(61+n)+' '+name.title()+(' Field' if hands else ' Bench')
            scene['family']=61+n;scene['socket']=53+i
            scene['catalog_start']=512+8*n
            scene.render.threads=1
            scene.render.use_stamp=False
            scene.render.filepath='//../Saved/Release13/Archipelago/'+name
    front=exhibition(gallery)
    bpy.context.window.scene=front
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            area.spaces.active.region_3d.view_perspective='CAMERA'
            area.spaces.active.shading.color_type='MATERIAL'
            area.spaces.active.overlay.show_overlays=False
    output=HERE/'Archipelago.blend'
    bpy.ops.wm.save_as_mainfile(filepath=str(output),compress=True)
    bpy.ops.wm.open_mainfile(filepath=str(output))
    assert len(bpy.data.scenes)==13
    shots=0
    for scene in bpy.data.scenes:
        if 'family' not in scene:continue
        n=NAMES[scene['family']-61]
        assert scene.frame_end==180 and scene.render.fps==30 and scene.camera
        nodes={}
        for slot in rig.SLOTS:
            if scene.name.endswith('Field') and slot=='iron':continue
            obj=next(o for o in scene.objects if o.get('part')==n+'_'+slot)
            assert len(obj.data.polygons)>0 and (slot=='iron' or obj.animation_data)
            nodes[slot]=obj
        samples={k:set() for k in nodes}
        bpy.context.window.scene=scene
        for frame in range(1,181,3):
            scene.frame_set(frame)
            for k,node in nodes.items():
                pose=tuple(node.location)+tuple(node.rotation_euler)
                assert all(math.isfinite(x) for x in pose)
                samples[k].add(tuple(round(v,3) for v in pose))
            shots+=1
        for k in ('rotor','action','pawl_l','pawl_r','mag','trigger','cam'):
            assert len(samples[k])>=2,(n,k,len(samples[k]))
        scene.frame_set(1)
    print('PASS Archipelago.blend 12 six-second native motion scenes plus plate, poses',shots,flush=True)
    if '--plate' in sys.argv:
        front=next(s for s in bpy.data.scenes if 'family' not in s)
        bpy.context.window.scene=front
        bpy.ops.render.render(scene=front.name,write_still=True)

if __name__=='__main__':
    if '--studio' in sys.argv:studio()
    else:
        assemble()
        if '--export' in sys.argv:rig.export()
        check()
