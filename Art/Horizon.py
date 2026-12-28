"""Horizon. Four distinct customs posts. Run directly or via HorizonStudio.py."""
import os,sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from HorizonForms import *
themes=('orbit','forge','floe','bower')
pieces=('shoe','gate','finial','hearth','tread')
channels='tar ink iron steel edge copper trim enamel accent stripe lamp pulse glass cream gold dark'.split()
tar,ink,iron,steel,edge,copper,trim,enamel,accent,stripe,lamp,pulse,glass,cream,gold,dark=channels
# ff63ec signals an ice-blue ceramic emitter to the art loader.
palettes=[
'121626 202c49 33486c 4d6280 82a4c7 854329 dd8748 e6e6dc 355eb1 59bedc ff63ec ffd488 9bdcf8 ebd795 e3ab41 131b33',
'1c1921 30272b 464045 756057 a48c76 9e412b e5692d dcc1a0 336672 73baba ffb143 ffedb5 7dd7d6 f1deac d5a154 3c2424',
'162335 243857 385376 5b7d9c 95b9cb 763827 d96232 d9e9ef 29698a 66cbe1 ff63ec ffca73 a5eeed f6e6ba efb451 1a2e4c',
'101f27 14373e 27504e 547570 92aba0 85402f d8873c e5ddbd 6d9854 b8c66c ffd284 ffa597 81dcc2 f0de95 e6b14f 223233']
def index(i,key):
    return 'hzn_'+themes[i]+'_'+key
def color(i,m,display=False):
    s=palettes[i].split()[channels.index(m)]
    if display and s=='ff63ec':s='5eeaff'
    return s
def badge(m,x,y,z,w,h,d=1.5):
    box(m,x,y,z,d,w,h,'Stroke')
def stroke(m,x,a,b,w,d=1.32,lab='Brush'):
    u,v=b[0]-a[0],b[1]-a[1]
    q=w/(2*hypot(u,v))
    plate(m,x,d,[(y-t*q*v,z+t*q*u)for (y,z),t in ((a,-1),(b,-1),(b,1),(a,1))],lab)
def tick(x,y,z,r,n,a,b,m=cream):
    for k in range(n):
        t=a+k*(b-a)/(n-1)
        p=lambda h:(y+r*h*cos(t),z+r*h*sin(t))
        stroke(m,x,p(.61 if k%3 else .49),p(.88),r*.074)
def ring(m,x,y,z,r,b=3,d=4,n=12):
    rim(m,(x,y,z),r,b,d,n)
def nut(x,y,z,r,m=iron):
    hub(m,(x,y,z),r,2.75,6)
    badge(edge,x+(1.41 if x>0 else -1.41),y,z,r*.91,r*.37,.47)
def scars(x,y,z,r,s=1,m=ink):
    for i,j in enumerate((.84,1,.51)):
        z0=z+i*.21*r
        plate(m,x,.45,[(y,z0),(y+s*r*j,z0-.1*r),(y+s*r*j*.38,z0+.031*r)],'Scratch')
def warning(x,y,z,s,n,m=cream,d=1.25):
    for i in range(n):
        stroke(m,x,(y+i*8*s,z),(y+(i*8+5)*s,z+10*s),3.7*s,d)
def arcbeam(m,p,q,r,n=6):
    beam(m,p,q,r,n=n)
def curve(m,pts,r,n=6):
    for u,v in zip(pts,pts[1:]):beam(m,u,v,r,n=n)
def pad(m,x,y,z,t,w,d,b=5):
    crown(m,x,y,z,t,w,d,b)
def dust(m,x,y,z,t,w,b=4):
    v=[(a,c,z)for a,c in octo(x,y,t,w,b)]
    solidface(m,v)
def solidface(m,v,label='Surface'):
    assert len(v)>=3
    n=cross(sub(v[1],v[0]),sub(v[2],v[0]))
    if n[2]<0:v=v[::-1]
    models[next(reversed(models))].append((label,m,v,[tuple(range(len(v)))]))
def crest(i,x,y,z,r):
    # Distinct seal on the approach side of each pylon.
    if i==0:
        rim(stripe,(x,y,z),r*.91,r*.17,2.62,12)
        stroke(enamel,x+1,(y-r*.84,z-r*.84),(y+r*.84,z+r*.84),.15*r)
        hub(lamp,(x+2.61,y,z),.37*r,2.12,8)
    elif i==1:
        for s in sides:
            plate(trim,x,2.17,[(y+s*a*r,z+b*r) for a,b in ((.12,-.59),(.98,.25),(.95,.94),(.12,.2))])
        plate(pulse,x+1.1,2,[(y+a*r,z+b*r)for a,b in ((-.24,-.46),(0,-.94),(.24,-.46),(0,-.1))])
    elif i==2:
        for s in sides:
            stroke(enamel,x,(y+s*r*.94,z-r*.63),(y,z+r*.92),r*.2)
        stroke(stripe,x+.34,(y-.48*r,z-.88*r),(y,z-.03*r),r*.22)
        stroke(stripe,x+.35,(y+.48*r,z-.88*r),(y,z-.03*r),r*.22)
        hub(lamp,(x+1.17,y,z-.68*r),r*.17,2.24,6)
    else:
        for s in sides:
            plate(stripe if s==1 else enamel,x+.25*s,1.92,[(y+s*a*r,z+b*r)for a,b in ((.04,-.25),(.72,.03),(.85,.88),(.19,.48))])
        stroke(gold,x+.45,(y,z-.9*r),(y,z),r*.17)
        badge(lamp,x+1,y,z-.78*r,r*.61,r*.14)
def cabinet(x,y,z,w,h,i):
    face(iron,x,y,z,7,w,h,min(w,h)*.19)
    face(ink,x+3.1,y,z,5.8,w-6,h-7,min(w,h)*.14)
    crest(i,x+6.66,y,z,min(w,h)*.34)
def glacis(u,v,a,width,height,r,k):
    # Small prism fins rising from a dark pivot. Profile has real facets.
    profiles=[]
    for w,z,f,t in ((1,0,0,0),(.84,.6,.33,.15),(.45,.94,.82,.25)):
        loop=[]
        for j in range(6):
            angle=tau*j/6+.23*k+t
            loop.append((u+cos(angle)*w*width+r*f,v+sin(angle)*w*width*.83+f*r*k*.55,a+height*(z+.052*cos(angle*2+k))))
        profiles.append(loop)
    profiles.append([(u+r+cos(j*tau/6)*width*.087,v+r*k*.65+sin(j*tau/6)*width*.075,a+height) for j in range(6)])
    for idx,(p,q) in enumerate(zip(profiles,profiles[1:])):
        for j in range(6):
            f=(enamel,glass,edge,steel,stripe,edge)[(j+k+idx)%6]
            verts=[p[j-1],p[j],q[j],q[j-1]]
            models[next(reversed(models))].append(('Cleaved crystal',f,verts,[(0,1,2),(2,3,0)]))
    models[next(reversed(models))].append(('Tip',enamel,profiles[-1],[tuple(range(6))]))


def shoe(i):
    part(index(i,'shoe'))
    # Signature colliders remain underneath. Floor flanges tuck 1 cm into ground.
    if i in (0,1):
        r=(130,118)[i]
        hub(ink,(0,0,4.13),r+5,10.26,16,Z)
        rim(copper,(0,0,9.78),r+3,11,3.31,16,2)
        for k in range(4):
            a=k*tau/4
            rim(enamel,(0,0,11.48),r+4,5,2.17,4,2,(a-.5,a+.5))
        if i==0:
            # Ceramic landing spindle. Large orbital sights over the empty
            # middle band. Both native light hoops clear the painted returns.
            for z in [56.,84.,155.,299.,335.,373.]:
                rim(trim if z==84 else iron,(0,0,z),131 if z>=335 else 120,9,8,16,2)
            for s in sides:
                face(ink,s*115,0,226,10,84,151,13)
                box(iron,0,s*115,225,74,8,153)
                for z in (180.,271.):box(edge,0,s*119,z,60,4,13)
            # Four broad, exposed spring vanes.
            for k in range(4):
                a=tau*(k+.5)/4
                rim(accent,(0,0,225),122,16,132,3,2,(a-.23,a+.23))
                rim(cream,(0,0,225),124,6,90,2,2,(a-.08,a+.08))
            for j in range(4):
                y=63-42*j
                badge(iron,120.9,0,226+y,71,16,4.35)
            hub(tar,(122.9,0,225),45,6.74)
            ring(gold,127,0,225,41,5,5)
            crest(0,128,0,225,29)
            for z in (172,278):
                badge(gold,121.32,0,z,57,8)
                warning(122.77,-14,z-5,.89,4)
            for a in [0.,pi,pi/2,3*pi/2]:
                rim(ink,(0,0,397),133,14,33,3,2,(a-.38,a+.38))
                rim(pulse,(0,0,397),134,5,11,2,2,(a-.21,a+.21))
            for s in sides:
                box(accent,0,121*s,420,109,12,47)
                box(enamel,0,s*127,420,78,8,21)
        else:
            # Foundry. Ribbed copper tubes feed three floor compressors.
            for z in (21,235):
                rim(trim,(0,0,z),120,13,16,14,2)
                rim(cream,(0,0,z+4),121,7,5,14,2)
            for k in range(4):
                a=(k+.5)*tau/4
                uv=(cos(a),sin(a))
                for j in sides:
                    x,y=(108*uv[0]-uv[1]*8*j,108*uv[1]+uv[0]*8*j)
                    beam(copper,(x,y,26),(x,y,237),7.6,n=6)
                    for z in (65.,193.):
                        hub(edge,(x,y,z),9,12,6,Z)
            for j,(x,y) in enumerate([(107,0),(0,-107),(-107,0)]):
                box(ink,x,y,132,18 if x else 57,57 if x else 18,167)

            cabinet(115,0,151,53,62,1)
            for k in range(5):
                badge(lamp if k<3 else steel,116.6,0,71+9*k,33,5)
            arcbeam(iron,(0,0,264),(0,0,281),58,12)
            rim(gold,(0,0,283),54,14,5,12,2)
    elif i==2:
        # Frostline. Laced steel snow-retaining sledge with a blue crystal
        # comb, an unlatched clamp and a small pressure gauge.
        pad(ink,0,0,6,189,329,14,14)
        pad(iron,0,0,20,181,326,19,7)
        pad(edge,0,0,28.74,184,320,5.83,6)
        for s in sides:
            face(iron,s*80,0,74,7,307,93,10)
            face(accent,s*82,0,57,8,296,46,7)
            for z in (36,75):
                box(edge,0,s*157,z,154,6,6)
            box(ink,0,s*157.41,60,144,6.5,32)
            if s>0:
                for k in range(5):box(steel,-44+22*k,s*161,53,12,4,13)
            box(enamel,0,s*157.6,112,139,5,35)
            box(trim,-38,s*162,109,44,4,16)
            badge(steel,s*83.4,0,114,269,21,4.88)
            for y in (-125,-54,52,126):
                face(ink,86.3*s,y,76,9.1,26,116,6)
                face(trim,90.12*s,y,86,7,18,78,3)
                for z in [45,110]:nut(s*94.8,y,z,5,edge)
            for x in sides:
                box(ink,s*77,x*149,76,28,19,116)
                box(cream,s*77,x*155.1,107,22,14,19)
                box(trim,s*77,x*155.3,53,22,14,12)
        for s in sides:
            face(ink,87,s*89,61,5.35,48,43,6)
            for k in range(4):badge(stripe if k==3 else steel,90.11,s*89,49+k*8,35,4)
            badge(gold,86.32,s*89,115,39,9)
        cabinet(87.6,0,79,74,71,2)
        badge(ink,88,0,120,68,10.1,5.37)
        badge(lamp,91,0,120,60,5)
        warning(90,-22,34,1,6)
        for k,y in enumerate((-130,-78,-33,9,61,119)):
            glacis(64,y,107,18+k%3*2,(59,78,42,104,61,83)[k],-9,k-2)
    else:
        # Transit Ward. Enamel-edged ticket register with lever and tariff tabs.
        pad(ink,0,0,5,159,244,11,12)
        pad(copper,0,0,47,152,238,9,11)
        for s in sides:
            face(accent,s*69,0,85,8,185,59,10)
            face(iron,s*70,0,231,8,190,40,9)
            box(ink,0,s*108,78,110,15,61)
            box(ink,0,s*108,241,110,15,39)
            box(copper,0,s*108,272,112,9,7)
            for k in sides:
                face(ink,s*71,k*99,148,9,18,209,5)
                face(gold,s*76,k*99,146,4.36,7,163,2)
                hub(enamel,(s*77,k*99,58),6,4,6)
            for j in range(5):box(steel,-36+18*j,s*117,73,11,4,27)
        for j in range(11):
            badge(gold if j%4==0 else ink,74.3,-75+j*15,87,10,26,3)
        badge(dark,76.1,-32,85,98,21.53)
        warning(77.3,-67,78,1.3,7)
        cabinet(75.2,58,82,45,45,3)
        for s in sides:
            box(trim,0,s*117.37,251,75,4,11)
            for k in range(3):badge(glass,74.6,s*(42+15*k),231,9,18)
        badge(gold,74.42,0,232,57,25)
        for j in range(6):badge(ink,75.69,-19+7*j,232,3,17)
        pad(iron,0,0,306,152,227,9,14)
        pad(trim,0,0,310,142,205,6,11)
        for j in range(4):box(ink,0,-63+j*42,314,110,18,5)


    gear(i)

def gear(i):
    # The face seen obliquely from the start. Rotate the local drawing onto
    # the -Y side of the cradle. The paired instance reflects at the socket.
    items=models[index(i,'shoe')]
    start=len(items)
    if i==0:
        # Horizon line and rotary gimbal index.
        hub(tar,(120,0,225),37,5,12)
        ring(gold,123,0,225,35,5,5,12)
        hub(accent,(123,0,225),28,4,12)
        for k in range(6):
            a=k*pi/3
            stroke(cream,125.46,(20*cos(a),225+20*sin(a)),(26*cos(a),225+26*sin(a)),3.8)
        stroke(lamp,126,( -19,216),(19,234),6)
        hub(ink,(127,0,225),9,3,6)
        for j in sides:badge(trim,120.2,0,225+j*45,47,6,3)
    elif i==1:
        # Industrial temperature scale and heel cylinders.
        hub(copper,(115.1,0,160),34,6,10)
        hub(cream,(118.22,0,160),27,4,12)
        tick(120.65,0,160,26,7,-.29,pi+.29,ink)
        stroke(copper,121.08,(-6,154),(14,172),5)
        hub(dark,(121.62,0,160),6,3,6)
        for j in range(3):
            badge(trim,116.7,0,79+13*j,44,8,2.59)
            badge(edge,118.25,0,80+13*j,28,3,1.76)
    elif i==2:
        # Reinforced inner corners and metal identifying cuts in the ice box.
        badge(iron,160.4,0,60,115,25,3)
        for j in range(7):
            badge(accent if j<5 else stripe,162.57,-45+j*15,60,10,18)
        face(ink,159.4,13,109,4,87,39,6)
        face(iron,161.5,13,110,3.2,76,32,5)
        badge(lamp,163.65,37,113,10,17)
        warning(163.56,-9,102,1.27,4,cream)
        for j in sides:
            badge(trim,160.94,j*62,78,10,55,3.33)
            nut(162.76,j*62,88,4,steel)
        # The tall central edge of the laminated ice face protrudes above
        # the collision core. A short lip ties it back into the metal frame.
        plate(accent,158.45,5.29,[(17,125),(66,126),(57,143),(26,138)],'Frost cap')
        plate(enamel,161.1,1.43,[(19,127),(63,127),(57,137),(27,133)],'Frost cap')
    else:
        # Coloured punch cards, ribbed lockers and a night fare label.
        for j in range(5):
            x=-36+j*18
            badge(stripe if j<3 else trim,119.5,x,73,9,20,1.86)
            badge(cream,120.55,x,80,7,3)
        for j in sides:
            badge(iron,109.59,43*j,160,17,112,2.79)
            badge(gold,111.3,43*j,159,9,84)
            for h in (121,159,197):badge(ink,112.3,43*j,h,12,6)
        badge(enamel,116.75,0,234,69,21,4.4)
        warning(119.45,-22,227,1.33,5,dark)
    for j in range(start,len(items)):
        lab,m,v,f=items[j]
        items[j]=(lab,m,[(y,-x,z) for x,y,z in v],f)

def gate(i):
    part(index(i,'gate'))
    # H=715 reference. The long center shaft stretches but footings,
    # safety tape, crown and lantern mask are preserved by the host.
    pad(tar,0,0,4,222,209,10,19)
    pad(iron,0,0,15,204,198,18,11)
    pad(edge,0,0,26,208,195,9,13)
    for j in sides:
        face(ink,96*j,0,41,10,118,23,6)
        for k in range(5):badge(steel,j*101,-41+20*k,42,13,9)
        # Corner rails stand proud of the existing central carbon spine.
        for s in sides:
            x=86*j;y=s*71
            face(iron,x,y,365,13,24,456,7)
            face(edge,x+j*7,y,347,6,18,347,5)
            badge(copper,j*98,y,331,8,253,6)
            face(accent,j*96,s*78,87,14,29,123,6)
            badge(enamel,j*103.51,s*78,102,18,24)
            for z in (69,127):
                nut(104.2*j,78*s,z,6,iron)
            face(tar,x+j*8,y,549,15,29,56,6)
            badge(trim,j*102,y,551,13,29)
        for z in (145,601):
            face(ink,93*j,0,z,14.3,178,24,7)
            badge(trim,j*101,0,z,151,8,4.26)
        # Existing beacon y=0, z=.27H..75H, width=23 remains bright.
        for s in sides:
            for n in range(3):
                y=s*37
                badge(iron,100.14*j,y,248+n*121,27,102,5)
                badge(steel,103.34*j,y+s*6,250+n*121,6,94,1.92)
                badge(enamel,104.37*j,y,222+n*121,14,4)
            badge(edge,99.31*j,33*s,188,24,6,3)
        face(ink,j*94,0,650,15,188,74,9)
        for s in sides:
            for k in range(3):
                badge(trim if k==0 else steel,j*102,s*66,632+k*16,28,9)
        if j<0:
            face(iron,-104,0,650,7,85,55,8)
            badge(enamel,-108,0,650,64,9,3)
    # Riveted inward wall and exposed dampers seen when passing the arch.
    for s in sides:
        box(ink,0,83*s,374,107,8,401)
        for j in sides:
            beam(iron,(j*38,85*s,179),(j*38,85*s,577),8,n=6)
            box(gold,j*38,s*92,375,6,5,291)
        for z in (197.,357.,557.):
            box(accent,0,s*92,z,106,8,24)
            box(enamel,0,s*97,z,91,4,5)
        box(edge,0,s*92,85,122,6,47)
        box(steel,0,s*96,84,86,4,29)
    # Front enamel currency medallion.
    hub(tar,(102,0,652),58,12,12)
    ring(gold,108,0,652,55,8,7,12)
    ring(steel,109,0,652,40,4,6)
    crest(i,112,0,652,31)
    for s in sides:scars(103.11,s*78,139,12,-s)
def pinion(mat,x,y,z,w,h,d,shear,tip,hand=1):
    # Convex offset figure with a wide foot and a tapered beveled shoulder.
    q=[(-.52,0),(.47,0),(.52,.19),(.45*tip,.88),(.07*tip,1),(-.39*tip,.92),(-.52,.19)]
    plate(mat,x,d,[(y+hand*w*a+shear*b,z+h*b)for a,b in q],'Wind blade',.92)
def finial(i):
    part(index(i,'finial'))
    # Mount to the approach face of the existing steel lintel. All outer
    # ornaments clear the swept red pennant below and dial in the middle.
    face(ink,93,52,-37,24,70,59,11)
    stroke(iron,103,(58,-31),(133,24),38,22)
    stroke(enamel,116,(55,-33),(132,24),14,5)
    hub(tar,(114,133,23),37,24,12)
    ring(trim,127,133,23,33,7,5)
    hub(steel,(129,133,23),21,9,10)
    hub(enamel,(135,133,23),10,4,6)
    if i==0:
        # An eccentric armillary on a flared tuning post.
        stroke(ink,114,(133,23),(246,132),20,17)
        stroke(stripe,124,(152,39),(213,101),7)
        ring(ink,114,240,134,110,21,23,24)
        ring(gold,127,240,134,106,8,6,24)
        rim(pulse,(132,240,134),96,4,5,14,0,(-.44,2.47))
        rim(stripe,(131,240,134),96,4,6,12,0,(2.82,5.13))
        stroke(enamel,111.67,(138,39),(362,246),14,13)
        hub(accent,(122,240,134),44,26,16)
        ring(edge,137,240,134,42,7,8)
        hub(ink,(141,240,134),28,7,12)
        hub(lamp,(145,240,134),16,6,10)
        for k in range(5):
            a=k*pi*.38+.1
            y,z=240+106*cos(a),134+106*sin(a)
            stroke(steel,133,(y,z),(y+28*cos(a),z+28*sin(a)),15,9)
    elif i==1:
        # Split exhaust headers with ceramic thermal baffles.
        for n in range(2):
            y=177+n*89;h=249-n*71
            plate(copper,110,23,[(y-40,40),(y+31,41),(y+77,h-8),(y+16,h-8)],'Vent pipe')
            for j in range(3):
                z=h-j*36
                face(ink,113,y+47-j*9,z,38,89,33,6)
                badge(gold,133,y+47-j*9,z-5,73,7,3)
                for f in sides:badge(trim if j else pulse,132.51,y+47-j*9+f*17,z+6,23,9)
            stroke(steel,124,(y-18,42),(y+11,h-93),13,12)
        stroke(iron,104,(134,34),(298,61),32,30)
        stroke(enamel,121,(171,39),(287,58),10)
        warning(130,219,90,1.69,5)
    elif i==2:
        # Three long fins suggest the leading edge of a snowplough.
        for n in range(3):
            y=141+45*n;z=23+n*2;h=273-n*69
            x=109+n*7
            pinion(steel,x,y,z,59,h,22,61+n*38,.74)
            pinion(enamel,x+12,y-2,z+8,38,h-21,11,61+n*38,.86)
            stroke(accent,x+19,(y+4,z+24),(y+52+n*31,z+.83*h),12,4)
            stroke(lamp,x+22,(y+47+n*27,z+.74*h),(y+53+n*31,z+.84*h),8,3)
        stroke(ink,131.6,(141,33),(279,63),27,12)
        stroke(trim,138,(158,36),(270,61),11,4)
        for j in range(3):
            nut(139.47,180+j*35,42+j*8,6,iron)
    else:
        # A seed crown with an open tension bow and bronze fronds.
        stroke(copper,108,(131,17),(263,173),24,27)
        for j in range(3):
            y=149+j*33;z=37+j*39
            pinion(accent,118,y,z,58,142-j*14,20,4+j*5,.51)
            stroke(gold,128.32,(y,z+19),(y+j*4,z+107-j*13),6)
            plate(stripe,120,13,[(y,z),(y+64,z+30),(y+137,z+32),(y+99,z-2),(y+44,z-8)],'Laurel leaf')
            stroke(enamel,126.86,(y+22,z+6),(y+107,z+21),6)
        hub(ink,(115,283,190),46,29,10)
        ring(gold,129,283,190,43,8)
        hub(lamp,(136,283,190),28,12,10)
        stroke(cream,107,(294,199),(345,241),9,15)


def hearth(i):
    # Two raised braziers. Leave their continuous stripe and flame cage visible.
    part(index(i,'hearth'))
    pad(ink,0,0,3,194,197,8,16)
    pad(steel,0,0,9,189,189,9,16)
    pad(edge,0,0,15,181,181,6,14)
    for s in sides:
        box(iron,s*80.26,0,22,11,160,11)
        box(iron,0,s*80,22,159,11,11)
        face(dark,s*81,0,43,7,106,32,7)
        for j in (0,1,4,5):
            badge(stripe if j==i+1 else steel,85*s,-38+j*15,43,9,19)
        if s>0:
            badge(iron,85.2,0,43,28,28,2.15)
            crest(i,86.78,0,43,12)
        else:badge(trim,-85,0,43,26,13)
        box(ink,0,s*79,43,105,6,33)
        for j in range(3):
            box(steel,-33+j*33,s*83,43,27,4,16)
        face(accent,s*80,0,86,9,112,19,5)
        badge(cream,s*85,0,86,79,5)
        for t in sides:
            pad(ink,s*74,73*t,55,25,26,92,4)
            badge(trim,s*87,73*t,55,17,65)
            for z in (33,78):nut(88*s,73*t,z,5,steel)
def way(i):
    # Screen-facing shallow surface fillets and positive, broken low-contrast
    # traction flanges. All of these surfaces are below 3.3 cm.
    part(index(i,'tread'))
    rimpaint=steel if i==2 else ink
    facepaint=edge if i==2 else steel
    for j in range(4):
        x=-508-j*137;y=394
        pad(rimpaint,x,y,.54,132,106,1.48,16)
        dust(iron,x,y,1.54,124,99,13)
        dust(facepaint,x,y,1.79,109,87,8)
        dust(rimpaint,x,y,2.05,94,64,7)
        for k in range(4):
            dust(facepaint if k==j else iron,x-33+k*22,y,2.32,14,56,4)
        for s in sides:
            dust(edge,x,y+s*41,2.01,78,4,1)
            dust(copper,x+54*s,y,1.91,7,42,2)
            dust(tar,x+54*s,y,2.21,4,22,1)
    for j in range(5):
        x=-563-223*j
        pad(rimpaint,x,160,.6,201,48,1.62,8)
        dust(facepaint,x,160,1.67,193,41,7)
        dust(rimpaint,x+23,160,1.98,126,31,3)
        for k in range(5):
            dx=x-25+24*k
            dust(enamel if k==(i+j)%5 else facepaint,dx,160,2.25,14,23,3)
        dust(trim,x-67,160,2.02,39,32,5)
        dust(iron,x-67,160,2.24,21,10,3)
    # The east centerline, original runway stripes and bearing markers remain visible.
    for j in range(2):
        for a in range(5):
            x=-1096-j*308-a*41
            solidface(iron if a%2 else steel,[(x,326,1.86),(x+19,326,1.86),(x+3,381,1.86),(x-16,381,1.86)])
def build():
    models.clear()
    for i in range(4):
        for fn in (shoe,gate,finial,hearth,way):fn(i)
def gameparts(prims):
    for p in prims:
        x,y,z=zip(*p[2]);dx=max(x)-min(x);dy=max(y)-min(y)
        cx=(max(x)+min(x))*.5;cy=(max(y)+min(y))*.5
        # Thin paint, grilles and screw cuts sit on an obvious parent surface.
        # Keep just the visible stamped face. Real fittings retain their walls.
        shallow=p[0] in ('Stroke','Scratch','Brush','Bearing')
        nearx=shallow and dx<3.11 and dx<=dy and abs(cx)>38
        neary=shallow and dy<3.11 and dy<dx and abs(cy)>38
        for m,a,b,c in tris([p]):
            n=unit(cross(sub(c,a),sub(b,a)))
            if nearx and n[0]*cx<=.01:continue
            if neary and n[1]*cy<=.01:continue
            if n[2]<-.995 and max(z)<3:continue
            yield m,a,b,c
def write():
    from HorizonCompanions import exposed
    OUT.mkdir(exist_ok=True,parents=True)
    summary=[]
    for name,prims in models.items():
        i=themes.index(name.split('_')[1])
        rows=[]
        for m,a,b,c in exposed(i,name.split("_")[2]):
            rgb=' '.join(str(q)for q in bytes.fromhex(color(i,m)))
            vals=' '.join((f'{v:.3f}'.rstrip('0').rstrip('.')if abs(v)>=.0005 else '0')for v in a+b+c)
            rows.append(rgb+' '+vals+'\n')
        (OUT/(name+'.tri')).write_bytes(''.join(rows).encode('ascii'))
        summary.append(len(rows))
    for j in range(4):
        v=summary[5*j:5*j+5]
        print(themes[j],v,2*sum(v))
if __name__=='__main__':build();write()
