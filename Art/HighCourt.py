"""HighCourt. Imperial workshops for three of the original encounter frames.
Standalone Python 3.10+ or Blender 5.3. Character space faces +X, Z up, cm.
All joints use the six original gameplay transforms. Study helpers import this file.
"""
import sys
sys.dont_write_bytecode=True
from HighCourtForms import *
import HighCourtForms as F
names=('sol','anvil','seer')
roles=('body','leg','arm','off','core')
aliases=('pharaoh','forge','oracle')
titles=('Sun King','Forgeheart','Oracle')
scales=(1.8,2,1.65)
parts=('leg','leg','off','arm','body','core')
joints=((0,-17,0),(0,17,0),(0,-36,53),(0,36,53),(0,0,0),(30,0,45))
base={
 'ink':'101423','dark':'1c2332','soot':'272e3f','link':'3b4251','steel':'657180','nickel':'99acb2',
 'edge':'c2d7d6','milk':'f1ead3','bone':'d1bb93','brass':'ac6731','gold':'edaf51','leaf':'fbe398',
 'burn':'6e352e','shade':'372531','black':'0d101b','dynamic':'ff355c','light':'fff0ff','ember':'ff9042'}
tones=[
 dict(dye='233f91',shade='172953',trim='3d6bc4',accent='11a7b9',gilt='cf8a3a',line='99ebe4',foil='f9cc6a',clay='c44830'),
 dict(dye='9d2a22',shade='531e28',trim='e34d27',accent='e99828',gilt='c98243',line='f6c86b',foil='fabe78',clay='80351f'),
 dict(dye='56328e',shade='302155',trim='9562cf',accent='3289ad',gilt='c48958',line='d7b4eb',foil='eed594',clay='ad467f')]
glow=('56f1fb','fe802f','db99fc')
warn=('6fefff','fd782e','bf9afe')
def hexof(i,m,look=False):
    if look:
        if m=='light':return glow[i]
        if m=='ember':return 'ffb34e'
        if m=='dynamic':return warn[i]
    return (base|tones[i])[m]
def filename(i,p):return 'reg_'+names[i]+'_'+p
def stage(i,p):part(filename(i,p))
def sym(r,q):return [(s*r,z)for s,z in q]
def pol(radius,angle,z=0,y=0):return y+radius*cos(angle),z+radius*sin(angle)
def lens_at(x,y,z,r,a):return (x,*pol(r,a,z,y))
def jewel(m,x,y,z,w,h,d,b=.68):
    plate(m,x,d,[(y-w,z),(y,z+h),(y+w,z),(y,z-h)],'Inlay',b)
def link(m,x,a,b,w,d=1.1,label='Grave'):
    # Straight engraved channel with bevel, YZ endpoints.
    y,z=a;p,q=b
    l=hypot(q-z,p-y)
    u,v=(q-z)*w*.5/l,(y-p)*w*.5/l
    plate(m,x,d,[(y+u,z+v),(p+u,q+v),(p-u,q-v),(y-u,z-v)],label)
def cut(m,x,a,b,w,d=.7):link(m,x,a,b,w,d)
def cutout(m,x0,x1,q,r=1.2,lip=.89,label='Guard'):
    y,z=[sum(a)/len(a)for a in zip(*q)]
    loft(label,m,[[(x,y+(p-y)*w,z+(s-z)*w)for p,s in q]for x,w in ((x0,.92),(x1-r,1),(x1,lip))])
def shell(m,data,lab='Shell'):
    # Elliptic octagonal forged segment lofted along +Z.
    loft(lab,m,[[(u,v,z)for u,v in octo(x,0,a,b,c)]for z,x,a,b,c in data])
def tether(m,pts,r=1.3,n=6):pipe(m,pts,r,n,'Cable')
def pad(m,p,r=2,h=1.6,axis=X):
    hub(m,p,r,h,6,axis,'Stud')
def bars(m,x,y,z,n,d,w,h,step=0):
    for j in range(n):
        box(m,x,y+j*step,z-j*(h+1),d,w,h,'Grave')
def taper(x,y,z,r1,r2,h,m):
    beam(m,(x,y,z),(x,y,z+h),r1,r2,8)
def rimx(m,x,y,z,r,w,d,n=20):rim(m,(x,y,z),r,w,d,n)
def arc(m,x,y,z,r,w,d,a,b,n=7):
    rim(m,(x,y,z),r,w,d,n,0,(a,b))
def pin(x,y,z,r=1.75,metal='steel'):
    pad('ink',(x,y,z),r*1.17,1.06)
    pad(metal,(x+.52,y,z),r*.78,.91)
def arcstrip(m,x,y,z,r,a,l,w,d=1):
    cut(m,x,pol(r,a-l*.5,z,y),pol(r,a+l*.5,z,y),w,d)
def spoke(m,x,y,z,a,r,l,w,d=1):
    cut(m,x,pol(r,a,z,y),pol(r+l,a,z,y),w,d)
def glyph(m,x,y,z,k,scale=1):
    # House seals. A rising scarab, a smelting bridge, and a divided eye.
    def line(a,b,c,d,w=1.15):cut(m,x,(y+a*scale,z+b*scale),(y+c*scale,z+d*scale),w*scale,.58)
    if k==0:
        for s in sides:
            line(0,1,4*s,4)
            line(4*s,4,5*s,0)
            line(0,-3,4*s,0)
        jewel(m,x,y,z,1.4*scale,2.1*scale,.78)
    elif k==1:
        line(0,-4,0,1,1.9)
        for s in sides:
            line(1*s,1,5*s,4,1.8)
            line(s,-4,4*s,-4,1.4)
    else:
        for s in sides:
            line(-5,0,0,3*s)
            line(5,0,0,3*s)
        jewel(m,x,y,z,scale,1.7*scale,.96)
def joined(i):
    # Keep a dark setback around the 30,0,45 receiver for the animated critical optic.
    hub('black',(15,0,45),23,19,16)
    rimx('steel' if i==1 else 'brass',22.6,0,45,23.6,3.1,6,20)
    rimx('gilt',25.4,0,45,23.5,1.5,1.6,20)
    for s in sides:
        hub('link',(0,29*s,53),13,20,10,Y)
        hub('ink',(0,17*s,0),10,16,10,Y)
def core(i):
    stage(i,'core')
    # Local X=0 is the moving weak-point center. Neutral flame red is consistent
    # across all three. Shield lugs animate the roll even at combat distance.
    oculus('black',(0,0,0),[(-6,13),(-3,17.9),(0,17.9),(2.3,16.2)],24)
    rimx('gilt' if i!=1 else 'nickel',2,0,0,16.9,1.1,1.6,24)
    rimx('dynamic',2.44,0,0,14.6,3.2,1,24)
    rimx('burn',2.72,0,0,10.8,1.6,1.93,20)
    lens('dynamic',(3.41,0,0),7.8,4.5,20)
    lens('ember',(5.33,0,0),4.2,1.21,12)
    for j in range((6,4,7)[i]):
        a=tau*j/(6,4,7)[i]
        arc('ink',3.43,0,0,17.7,4.4,1.9,a-.124,a+.124,3)
        spoke('foil',4.52,0,0,a,14.15,3,1.78,.59)
def belt(i):
    shell('ink',[(-4,0,25,32,6),(4,0,27,46,9),(13,-2,27,36,7),(31,-3,31,43,6),(62,-3,36,52,9),(72,0,22,31,6)])
    for z in (6,13,20):
        crown('link',-2,0,z,36,40+z*.3,3.9,7)
        face('gilt' if i==0 else 'steel',16,0,z,2.4,19,2.26,.73)
    for s in sides:
        tether('brass' if i==0 else 'steel',[(5,s*14,1),(9,s*23,9),(10,s*22,19),(6,s*19,31)],2.55)
        beam('shade',(-2,12*s,31),(-1,31*s,56),12,18,8)
        beam('steel',(-14,13*s,24),(-22,15*s,63),5,4,8)
    joined(i)


def sun_body():
    stage(0,'body')
    belt(0)
    # Six granulated windows around an eclipsed noon. Negative space above the hood.
    hub('ink',(-29,0,88),47,6,24)
    hub('burn',(-25,0,88),43,3,24)
    hub('clay',(-23,0,88),35,3,24)
    rimx('gold',-25,0,88,50,3.5,5,32)
    rimx('brass',-24,0,88,43.2,3,6,28)
    for j in range(6):
        a=(j+.5)*tau/6
        arc('foil',-21.2,0,88,45,3,1.6,a-.43,a+.43,6)
        arc('ember',-20.9,0,88,38.5,1.7,1.8,a-.45,a+.45,6)
        spoke('gold',-19.42,0,88,a,33,17,3,2.1)
        for t in (-.18,.18):
            spoke('gold',-20.34,0,88,a+t,43,6,1.8,1.2)
    for s in sides:
        # Gilded jackal ears, with narrow reveal separating inner and outer vane.
        q=[(6,87),(13,83),(27,102),(36,150),(17,130)]
        cutout('ink',-10,5,sym(s,q),2.4,.91)
        plate('gold',5,2,sym(s,[(12,101),(25,109),(34,145),(20,127)]),'Plate',.97)
        plate('shade',6.14,1.4,sym(s,[(15,104),(23,111),(31,139),(20,124)]))
        cut('line',7,(22*s,115),(28*s,134),1.8)
        # Stepped cobalt lames down the sides of the mask.
        q=[(14,96),(25,104),(41,92),(55,64),(48,22),(27,31),(18,63)]
        cutout('shade',-19,3.25,sym(s,q),3,.92)
        for j in range(6):
            y=21+min(j,3)*2;z=97-j*10
            t=min(50,32+6*j)
            plate('dye',4.1,3.1,sym(s,[(y,z),(t,z-6),(t+.2,z-14),(y,z-8)]),'Lame',.96)
            cut('gold',5.83,(s*y,z),(s*t,z-6),3.1,.95)
            cut('foil',6.25,(s*y,z+.42),(s*t,z-5.58),.72,.38)
        cut('gold',4.43,(s*40,90),(s*54,64),3,4.25)
        # Pectoral with recessed glass and curved breast protection.
        cutout('gilt',-1,18,sym(s,[(11,68),(24,81),(39,67),(30,35),(21,26),(14,34)]),4,.86)
        cutout('dye',15,19.1,sym(s,[(15,68),(24,77),(34,66),(26,41),(18,35),(17,44)]),1.5)
        cut('light',19.37,(s*23,69),(s*31,65),1.8,1.12)
        for j in range(3):
            cut('foil',19.4,(s*22,63-j*5),(s*(31-j),60-j*5),1.74,.9)
        cut('gold',20.4,(s*18,21),(s*30,39),4.4,7.39)
        # Waist shields float behind the leg path.
        band('brass',s*18,6,[(-33,-29),(-32,10),(-10,11),(-12,-22)])
        beam('dye',(-17,13*s,8),(-27,31*s,-32),13,7,5)
        beam('gold',(-15,23*s,5),(-23,37*s,-30),4,2,5)
    # Facial arch. Distinct ivory muzzle, cyan eye cuts and lapis false beard.
    shell('ink',[(67,6,20,24,6),(76,12,27,35,8),(93,6,35,42,8),(103,2,32,31,7),(109,2,20,16,6)])
    for s in sides:
        cutout('gilt',13,26,sym(s,[(1.9,93),(16,100),(22,100),(15,92),(2,88)]),1)
        cut('foil',26,(s*4,91),(s*17,97),1.2)
        cut('ink',24.8,(s*4,85),(s*17,91),6.5,3.7)
        cut('light',26.9,(s*4,86),(s*17,91),4.1,1.5)
        cut('accent',25.5,(s*11,85),(s*13,74),2.1,1.78)
        cut('gold',24.66,(s*16,87),(s*18,86),1.84,2)
        beam('gold',(21,s*15,80),(37,s*7,76),2.55,1.62,6)
        beam('milk',(32,s*7,74),(32,s*7,67),1.82,.34,5)
    spine('dark',[(16,9,70,91,3,3),(29,10,70,84,2,3),(39,8,71,80,2,1),(42,6,73,78,1,2)],'Muzzle')
    face('ink',41.55,0,77,2.8,14,6,1.6)
    for s in sides:
        cut('gilt',43.06,(s*1,75),(s*5,77),1.62)
        cut('gold',32.2,(s*7,71),(s*2,69),1.44,2.37)
    jewel('gilt',19.4,0,101,9,15,10,.86)
    jewel('shade',24.45,0,101,6,11,2.12)
    jewel('light',25.4,0,101,4,7.4,1.38)
    face('ink',14.82,0,0,7.82,15,22,2)
    for j in range(3):
        plate('gilt' if j==2 else 'dye',18.1+j*.73,6,[(-10+j*2,10-j*7),(10-j*2,10-j*7),(8-j*2,4-j*7),(-8+j*2,4-j*7)])
        cut('foil',21.12+j*.73,(-8+j*2,8-j*7),(8-j*2,8-j*7),1.03)
    core(0)
def boot(i):
    stage(i,'leg')
    sunny=i==0
    w=12.9 if sunny else 15.65
    # Readable negative space at ankles. Foot extents terminate at local -85.
    beam('ink',(0,0,0),(3,0,-39),9,10.2,8)
    hub('steel',(1,0,-4),9.4,22,10,Y)
    shell('shade', [(-34,4,18,w*1.44,5),(-28,2,23,2*w-1,5),(-10,0,26,2*w,7),(-6,0,19,17,4)])
    for j in range(3):
        face('gold' if sunny else 'steel',12.94,0,-13-j*6,3.6,16,2.3,.85)
    hub('dark',(2,0,-38),12.4,w*2,12,Y)
    for s in sides:
        hub('brass' if sunny else 'burn',(2,s*w,-38),9,2.3,10,Y)
        pad('gold' if sunny else 'nickel',(2,s*(w+1.2),-38),5.7,2.6,Y)
        beam('nickel',(-7,s*6,-38),(-9,s*7,-73),3.4,2.7,6)
    shell('dark',[(-75,1,20,17,4),(-63,-2,25,2*w-4,5),(-45,0,22,2*w-2,6),(-39,2,16,14,3)])
    shell('black',[(-85,8,45,w*2,4),(-80,8,47,2*w,4),(-78,7,42,2*w-.2,4)])
    shell('gilt' if sunny else 'steel',[(-80,9,45,2*w-.55,5),(-74,9,44,w*2,5),(-70,6,32,w*2-3,6),(-63,2,21,17,4)])
    cutout('dye',5,16,[(-w,-43),(-w*.78,-31),(w*.78,-31),(w,-43),(w*.58,-66),(-w*.58,-66)],2)
    for j in range(3):
        if sunny:
            for s in sides:cut('foil',16.31,(s*7,-50-5*j),(0,-53-5*j),1.87,1.23)
        else:face('ink',16.46,0,-49-j*6,1.58,16,3,1)
    face('ink',16,0,-39,5,w*1.75,12,3)
    if sunny:
        jewel('gold',19,0,-39,8.5,9,2.4)
        jewel('line',20.35,0,-39,4.7,5.7,1.14)
    else:
        face('ember',18.68,0,-39,1.3,17,2.9,.81)
        for s in sides:pin(18.8,s*11,-39,1.63)
    for y in (-6,0,6):face('ink',30.88,y,-77,2.3,2.1,4.3,.59)
    face('dye',21,0,-70,9,w*1.64,6,2)
    face('foil' if sunny else 'clay',25.68,0,-70,1.5,w*1.4,2)
def sun_arm(off):
    stage(0,'off' if off else 'arm')
    hub('brass',(0,0,0),13.56,23,12,Y)
    beam('ink',(0,0,0),(-10,0,-25),10.7,8,8)
    hub('gilt',(-9,0,-24),8.5,19,10,Y)
    beam('dye',(-10,0,-25),(16,0,-43),10.1,8.3,8)
    for j in range(3):
        x=-9+j*7
        beam('gold',(x,0,-25-j*5),(x+4,0,-28-j*5),10.75-.57*j,10.6-.57*j,10)
    cutout('dye',3,13,[(-12,5),(-6,13),(6,13),(13,5),(10,-9),(0,-18),(-10,-9)],2.2)
    glyph('foil',13.3,0,1,0,1.75)
    # Grip fingers wrap the existing shaft. The off-hand carries a knife, the other a key.
    face('ink',19,0,-46,16,15,16,3)
    for j in range(3):face('gilt',27.55,0,-41-j*4.6,4.3,12,3.82,1)
    hub('dark',(25,0,-41),3.8,69,10,Z)
    for z in (-57,-34,-28,-13):hub('gold',(25,0,z),4.74,3.5,10,Z)
    hub('steel',(25,0,-21),4.18,9,10,Z)
    jewel('gilt',25,0,-7,7,9,10)
    jewel('line',30,0,-7,4,5,2)
    if off:
        # Broad khopesh crescent and narrow luminous cutting edge.
        arc('gilt',25,0,-76,18,7,7.2,-pi*.52,pi*.52,14)
        arc('dynamic',28.6,0,-76,18.7,1.53,1.1,-pi*.49,pi*.49,14)
        arc('foil',25,0,-76,18,7,7.2,pi*.57,pi*.88,5)
        arc('dynamic',28.6,0,-76,18.7,1.53,1.1,pi*.581,pi*.87,5)
        jewel('gilt',25,0,-77,7.7,21,8.84)
        jewel('dynamic',29.31,0,-79,4.5,10,2.3)
        beam('gold',(25,0,-92),(25,-8,-107),4,.68,5)
    else:
        rimx('gold',25,0,-77,16,4,7,16)
        rimx('dynamic',28.4,0,-77,13,1.9,1,16)
        face('gilt',25,0,-60,9,39,5,1.7)
        for s in sides:pad('line',(29.75,s*14,-60),1.76,1.46)
        jewel('dynamic',25,0,-76,5,10,8)
        beam('foil',(25,0,-91),(25,0,-108),5,.68,6)


def forge_body():
    stage(1,'body')
    belt(1)
    # Ceramic flues, each with an actual sleeve, glowing pressure slots and serrated lips.
    for s in sides:
        for j in range(3):
            y=(22+16*j)*s;x=-27-j*2
            high=126-j*12
            lo=43
            beam('link',(x,y,lo),(x,y,high),8.3,7.3,9)
            hub('brass',(x,y,high-29),8.7,17,10,Z)
            hub('dark',(x,y,high-21),9.1,5,10,Z)
            hub('ember',(x,y,high-7),8.2,8,10,Z)
            hub('ink',(x,y,high-2),10.15,4.3,10,Z)
            hub('dye',(x,y,high),10.74,4.5,10,Z)
            rim('steel',(x,y,high+2.93),9.97,2.1,1.6,10,2)
            hub('black',(x,y,high+3.24),7.98,.84,10,Z)
            # Spark guards stand proud around the open mouth.
            for k in range(3):
                a=tau*k/3
                beam('steel',(x+8*cos(a),y+8*sin(a),high-13),(x+11*cos(a),y+11*sin(a),high+7),1.82,1.36,5)
            hub('soot',(x,y,high+8),11.12,3.2,10,Z)
            hub('steel',(x,y,high+9.83),9.41,1.42,10,Z)
            beam('burn',(x,y,high-6),(x-2,y+4*s,high+11),6,7.25,9)
            rim('ink',(x-2,y+4*s,high+12.02),7.98,1.74,2.95,10,2)
            hub('ember',(x-2,y+4*s,high+11.39),5.98,1.23,10,Z)
            hub('shade',(x,y,60),9.7,11,10,Z)
        tether('nickel',[(-28,s*53,57),(-29,s*52,35),(-23,s*40,26),(-11,s*21,30)],3.67)
        # Banded shoulders and a reverse angled breastplate broken into overlapping lames.
        beam('soot',(-15,s*14,44),(-12,s*45,72),22,18,8)
        cutout('shade',-17,4,sym(s,[(17,61),(32,82),(60,77),(70,59),(60,28),(32,29)]),4)
        q=[(17,53),(31,76),(50,72),(64,61),(58,44),(32,26),(23,32)]
        cutout('dye',3,21,sym(s,q),3.6,.86)
        q=[(21,53),(31,73),(49,69),(59,61),(57,53),(25,36)]
        plate('clay',21,1.94,sym(s,q),'Forge shield',.93)
        cut('accent',22.43,(s*26,39),(s*57,56),4,1.55)
        cut('line',22.51,(s*26,42),(s*54,57.5),.85,1.1)
        cut('steel',21.52,(s*31,35),(s*54,47.5),1.68,1.34)
        for j in range(5):
            y=31+j*4.5
            cut('black',22.68,(s*y,42+(y-26)*.55),(s*(y+2),38.1+(y-26)*.55),1.22,.86)
        for y,z in ((31,65),(51,60),(28,51)):
            pin(22.19,s*y,z)
        glyph('foil',22.18,s*40,57,1,1.55)
        cut('trim',21,(s*33,73),(s*48,70),1.63,3.2)
        beam('shade',(2,s*15,6),(0,s*38,-20),14,7,7)
        beam('dye',(-5,s*18,8),(-12,s*39,-22),13,6,6)
        tether('clay',[(10,s*22,8),(10,s*34,3),(9,s*37,16),(7,s*36,28)],2.86)
    # Furnace pilot with a heavy rolling-mill brow and two bevels of reflected heat.
    shell('ink',[(59,1,25,22,4),(69,1,38,38,7),(86,-1,46,53,7),(100,-4,46,59,6)])
    crown('shade',0,0,97,52,60,16,8)
    crown('trim',0,0,93,53,61,3.2,7)
    crown('steel',-1,0,98,57,67,8.5,7)
    crown('soot',-1,0,102,56,66,5,7)
    face('ink',25,0,100,8,51,8,2)
    for s in sides:
        hub('dark',(0,29*s,87),10,10.4,10,Y)
        hub('brass',(0,34*s,87),6.5,2.3,8,Y)
        cut('ink',22.47,(s*2.2,81.1),(s*20.8,88.3),9,8)
        cut('light',26.8,(s*3,81.4),(s*20,88),4.62,1.8)
        cut('trim',24,(s*16,81),(s*16,75),1.7,15.1)
        pin(29.25,s*22,100,1.57,'gilt')
        for j in range(3):cut('clay',29.18,(s*(10+j*3),98.3),(s*(12+j*3),102.2),1.84,.9)
    glyph('edge',29.18,0,100,1,.82)
    face('burn',19,0,70,13,30,16,3)
    face('ink',25,0,70,4,27,13,2)
    for j in range(-2,3):
        face('ember',27.39,j*4.91,70,1.47,2.61,9.24,.66)
        box('trim',27.72,j*4.91,74.91,1.74,2.61,.64)
    face('steel',17.66,0,5,9,26,12,2)
    face('black',22.4,0,5,2.74,21,10.4,2)
    for j in range(4):
        cut('accent',23.76,(-8+j*4,2),(-5+j*4,8),2.9,.69)
    core(1)
def forge_arm(off):
    stage(1,'off' if off else 'arm')
    hub('ink',(0,0,0),13,29,12,Y)
    beam('steel',(0,0,0),(-14,0,-34),10,13,8)
    beam('dye',(-14,0,-33),(8,0,-51),12,13,8)
    hub('dark',(-14,0,-32),13,31,10,Y)
    for s in sides:
        hub('nickel',(-14,s*16,-32),9,3,10,Y)
        pad('burn',(-14,s*18,-32),5.2,2.2,Y)
        beam('edge',(2,s*9,-5),(7,s*9,-40),2.3,2.1,7)
        beam('dark',(7,s*9,-33),(5,s*9,-24),3.82,3.78,7)
        tether('brass',[(-7,s*10,-10),(-21,s*11,-13),(-34,s*13,-24),(-36,s*13,-43),(-21,s*12,-57),(-3,s*12,-57)],2.7,7)
    # A pair of matched rotary hammers. The left has an impact shoe and the right a pilot bit.
    spine('soot',[(-8,12,-62,-47,3,5),(2,17,-74,-36,4,4),(42,18,-74,-36,6,6),(55,15,-72,-38,4,6)],'Sleeve')
    for j in range(4):
        face('clay' if j==0 else 'gilt',4+10*j,0,-55,5.5,39,42,6.5)
        face('shade',5.2+10*j,0,-55,1.9,40.3,43.2,6.5)
    # Twin conduits visible overhead and just above the pavement when the arm rises.
    for s in sides:
        for z in (-73,-37):
            beam('ink',(-1,s*8,z),(43,s*8,z),3.83,3.8,7)
            beam('steel',(7,s*8,z),(30,s*8,z),4.21,4.1,7)
    p=(46,0,-55)
    oculus('ink',p,[(-8,17),(-1,24),(5,24),(12,21)],16,'Cam shell')
    rimx('trim',49,0,-55,24.8,2.53,5.36,16)
    rimx('steel',54,0,-55,24.49,2.98,4.36,16)
    rimx('dynamic',58.19,0,-55,21.6,3.6,2.23,20)
    rimx('dark',59.53,0,-55,17.04,2.23,4.17,20)
    for j in range(8):
        a=j*tau/8
        beam('steel',lens_at(53,0,-55,21,a),lens_at(73,0,-55,20,a+.21),4.37,1.82,5)
        pad('nickel',lens_at(57,0,-55,23,a+.37),1.6,2.56)
    if off:
        oculus('link',(60,0,-55),[(-6,14),(5,14),(9,12),(16,15),(22,13)],12)
        rimx('dynamic',74,0,-55,15.2,3,2.55,16)
        rimx('nickel',81.85,0,-55,13.46,4,2.5,16)
        hub('dynamic',(82,0,-55),7,2.22,12)
        for j in range(6):pad('ink',lens_at(83.04,0,-55,11.5,j*tau/6),1.68,1.3)
    else:
        beam('gilt',(58,0,-55),(91,0,-55),15.7,.82,13)
        for j in range(4):hub('ink',(61+6.83*j,0,-55),15.18-j*3.03,3.61,12)
        for j in range(3):
            a=j*tau/3
            pipe('dynamic',[lens_at(60+t*1.43,0,-55,15.86-.673*t,a+t*.39)for t in range(19)],.92,4)


def halo():
    # Oracular sidereal clock, 12 meridians and 7 spokes. Eclipse crescent
    # segments lift clear of the dark enamel armature for distant recognition.
    for x,r,d,w,m in [(-30,81,8,6,'gold'),(-26,78,8,4,'shade'),(-23,69,6,1.9,'nickel'),(-18,51,5,3.7,'brass')]:
        rimx(m,x,0,45,r,w,d,44)
    for j in range(12):
        a=tau*(.25+j/12)
        def point(r,offset=0):return pol(r,a+offset,45)
        # Deep stepped bezel with elongated tips at the cardinal points.
        plate('gilt',-26,6,[point(70),point(80,-.064),point(106 if j%3==0 else 96),point(80,.064)],'Star',.77)
        plate('dye',-21,8,[point(63),point(77,-.118),point(91),point(77,.118)],'Eye',.85)
        plate('foil',-17,2,[point(67),point(77,-.081),point(86),point(77,.081)])
        plate('light' if j%3==0 else 'line',-15.93,1.43,[point(71),point(77,-.047),point(83),point(77,.047)])
        arc('trim',-24.33,0,45,79.61,2.08,4.68,a+.1,a+pi/6-.1,4)
        for l in (-1,0,1):
            spoke('foil',-25.88,0,45,a+pi/12+l*pi/33,76.55,4.51,1.37,2.32)
    for j in range(7):
        a=pi/2+tau*j/7
        # Two opposite boomerangs embrace each step on the inner dial.
        beam('gilt',lens_at(-17,0,45,30,a-.46),lens_at(-22,0,45,70,a),2.67,4.85,5)
        beam('dye',lens_at(-17,0,45,30,a+.46),lens_at(-22,0,45,71,a),4.89,2.33,5)
        arc('dye',-12,0,45,56,10,9,a-.28,a+.28,7)
        arc('line',-7.4,0,45,54,1.9,1.48,a-.269,a+.269,7)
        arc('light',-7.74,0,45,49,1.7,2.23,a-.151,a+.151,4)
        pad('foil',lens_at(-7.13,0,45,51,a),3.11,3.87)
def oracle_body():
    stage(2,'body')
    halo()
    shell('ink',[(-3,0,27,46,5),(24,0,39,62,12),(55,1,44,68,11),(72,-1,34,47,11),(98,-6,17,12,4)])
    joined(2)
    # A single central floating eye, bracketed by porcelain lids and an
    # iridescent tent of prisms that repeats the 7-point fan.
    for s in sides:
        cutout('dye',0,16,sym(s,[(6,77),(26,84),(50,67),(33,40),(28,34),(17,37)]),2.5)
        cutout('gilt',14,22,sym(s,[(11,58),(29,72),(60,80),(32,57),(14,51)]),2.4)
        cut('milk',22.32,(s*24,62),(s*44,70),2.3,.97)
        cutout('shade',4,19,sym(s,[(12,18),(29,14),(46,25),(30,44),(13,38)]),2.2)
        cutout('foil',16,22.5,sym(s,[(8,28),(33,27),(55,12),(27,17)]),1.41)
        cut('trim',22.8,(s*20,24),(s*42,19),1.61,.86)
        for j in range(3):
            p=18+j*6
            cut('gilt',14,(s*p,20),(s*(p-7),2-j*3),3.2,6)
            jewel('line',14.64,s*(p-7),2-j*3,3,4.2,6)
        # Vanes taper to inverted talons behind the gun mounts.
        strap('trim',[((-10,s*18,86),(-13,s*11,79)),((-14,s*37,99),(-15,s*28,78)),((-16,s*51,115),(-17,s*49,108))],(3,0,0))
        beam('foil',(-6,s*22,85),(-15,s*52,116),4,.41,5)
    jewel('brass',11,0,82,17,29,14,.81)
    jewel('shade',18.81,0,83,13,23,5)
    jewel('trim',22.83,0,84,10.5,17.5,6.11)
    jewel('light',26.57,0,84,6.6,12,5.55)
    jewel('shade',28.9,0,83,2.89,7.8,2.97)
    for j in range(7):
        a=pi*1.5+(j-3)*.297
        spoke('gold',22.76,0,45,a,22.79,10 if j%2==0 else 7,2,3.23)
        pad('line',lens_at(24.75,0,45,26.54,a),1.38,1.48)
    cutout('gilt',8,18,[(-14,16),(14,16),(12,2),(0,-13),(-12,2)],3)
    jewel('shade',18.65,0,5,10,12,2.47)
    glyph('light',20,0,6,2,1.45)
    core(2)
def oracle_leg():
    stage(2,'leg')
    beam('shade',(0,0,5),(0,0,-33),10,5,7)
    for j in range(3):
        z=2-j*9
        hub('gilt',(0,0,z),13-j*1.75,4.8,10,Z)
        hub('light',(0,0,z-3.2),11-j*1.75,2.1,10,Z)
    for s in sides:
        cutout('dye',5,11,sym(s,[(2,-8),(14,-15),(10,-33),(1,-45)]),2.11)
        cut('foil',11.31,(s*11,-17),(s*5,-34),1.63,.97)
    jewel('gilt',10,0,-16,6.45,12.34,5.29)
    jewel('light',12.85,0,-16,4,8,1.38)
    beam('foil',(0,0,-22),(-7,0,-54),7,1,5)
    beam('light',(1.6,0,-30),(-9,0,-61),3,.32,6)
def oracle_arm(off):
    stage(2,'off' if off else 'arm')
    hub('gilt',(0,0,0),10.57,17,10,Y)
    beam('ink',(0,0,0),(15,0,-27),9.3,6.1,7)
    tether('trim',[(6,0,3),(17,0,-4),(19,0,-14)],3.37)
    x,z=19,-30
    oculus('shade',(x,0,z),[(-12,8),(-5,17),(4,17),(7,15)],14)
    rimx('foil',x,0,z,20,3.12,8,21)
    rimx('line',x+4.72,0,z,19,1.33,2.53,21)
    rimx('dynamic',x+6.22,0,z,14,4.25,3.23,21)
    lens('accent',(x+9,0,z),8,6.6,14)
    hub('ink',(x+12.05,0,z),8.63,.95,14)
    glyph('dynamic',x+12.6,0,z,2,1.61)
    for j in range(7):
        a=tau*j/7+pi/2
        def p(r,t):return pol(r,a+t,z)
        q=[p(13,-.1),p(21,-.24),p(34,.21),p(22,.19)]
        cutout('dye',12,25,q,4,.83)
        plate('gilt',25.2,1.35,[p(16,-.09),p(22,-.15),p(31,.17),p(22,.105)])
        cut('dynamic' if j%2==(0 if off else 1)else 'line',26,p(19,-.04),p(28,.11),1.83,.87)

def mantle():
    # The falcon collar spreads six golden primaries over each shoulder.
    for s in sides:
        for j in range(5):
            y=27+j*2;z=86-j*7
            w=29+j*2
            edge=1.8-.44*j
            cutout('brass',-14,edge,sym(s,[(y,z-8),(y,z),(y+w,z+8),(y+w-5,z-2)]),1.8,.87)
            cut('foil',edge+.37,(s*(y+3),z-2),(s*(y+w-5),z+4),2.67,1.24)
            cut('dye',edge+.23,(s*(y+3),z-5.3),(s*(y+w-7),z+.42),2.74,1.34)
            pad('accent',(edge+.88,s*(y+w-10),z+2.28),1.34,1.15)
        # Raised enamel behind the exposed neck ornament, visible from the back.
        beam('gold',(-18,s*23,76),(-10,s*26,40),6.2,4,10)
        beam('gilt',(-15,s*21,74),(-16,s*46,58),8.1,4,8)
        tether('line',[(-17,9*s,51),(-19,17*s,30),(-16,17*s,15),(-2,20*s,4)],1.32)
        for j in range(4):
            cut('gilt',7.21,(s*(18+j*2),112+4.51*j),(s*(24+j*1.32),116+4.51*j),.89,1.2)
        # Front beard and side vents.
        for j in range(4):
            y=s*(34+j*4)
            cut('accent',6.1,(y,61-1.66*j),(y+.3*s,58-1.66*j),1.54,1.05)
        jewel('gold',4.76,49*s,30,4.16,9.34,5.61)
        jewel('accent',7.65,49*s,30,2.11,5.44,1.27)
        for j in range(5):
            spoke('foil',-31.84,0,88,(j+1)*pi/6*s,34,11,2.2,1.65)
    rimx('gold',-32.46,0,88,29,2.16,1.64,26)
    hub('gilt',(-32.44,0,88),17,3.81,16)
    glyph('ink',-34.39,0,88,0,2.5)
    # Necklace suspended from both shoulder braces.
    for j in range(9):
        y=(j-4)*3.25
        z=21.31+.011*y*y
        pad('gold' if j%2 else 'accent',(16.43,y,z),1.72,6.31)
def wings():
    # Stack a six-spoke vane cassette across the longitudinal axis. Seen end on
    # during Solar Cage when a planar staff tip would disappear.
    hub('ink',(25,0,-76),7.67,18,12,Y)
    hub('gilt',(25,0,-76),7.31,21,12,Y)
    hub('dynamic',(25,10.76,-76),6.4,2.16,12,Y)
    pad('dark',(25,12.09,-76),3.31,1.6,Y)
    for j in range(6):
        a=(j+.5)*tau/6
        x=25+9.54*cos(a);z=-76+9.54*sin(a)
        beam('gilt',(25+6*cos(a),8,-76+6*sin(a)),(x,10,z),2.42,2.81,5)
        pad('dynamic',(x,11.69,z),2.37,1.95,Y)
    beam('gilt',(25,0,-84),(25,0,-94),5.33,4.5,8)
    hub('dynamic',(25,0,-94),4.61,4.31,8,Z)
    # Wrist articulation over a padded glove.
    for j in range(3):
        pad('gold',(26.55,6.24,-41.22-4.46*j),2.24,1.99,Y)
    hub('shade',(-9,9,-24),8.87,3.67,10,Y)
    hub('gilt',(-9,11.6,-24),7.62,2.28,10,Y)
    pad('dynamic',(-9,13.19,-24),4.12,1.4,Y)
    for j in range(3):
        a=j*tau/3
        pad('brass',(-9+6.23*cos(a),12.88,-24+6.23*sin(a)),1.12,1.17,Y)
    # Inside of the crossheads rotates into the sightline as the caster raises
    # the key. Use a broad annular light so a tip stays visible edge-on.
    hub('gilt',(25,-10.82,-76),9.63,3.6,12,Y)
    hub('dynamic',(25,-13,-76),8.3,2.1,12,Y)
    pad('shade',(25,-14.2,-76),4.21,1.31,Y)
    pad('dynamic',(25,-14.95,-76),2.39,1.13,Y)
    beam('dynamic',(25,-4,-57.5),(25,-3,-35),3.4,3.5,7)
    # Tapered split fins close around the bicep.
    for s in sides:
        band('brass',s*10.28,4.6,[(-13,-14),(-2,-10),(-1,5),(-6,17),(-16,5)])
        band('dye',s*12.52,1.37,[(-13,-11),(-5,-9),(-3,5),(-7,12),(-13,4)])
        pad('foil',(-8,s*13.63,2),3.31,1.73,Y)
def brakes():
    for s in sides:
        # Central yoke carrying all three vent stacks.
        tether('burn',[(-17,17*s,12),(-38,18*s,20),(-39,47*s,44),(-34,55*s,63)],4.6,7)
        beam('shade',(-30,12*s,73),(-31,59*s,73),10,8,8)
        for j in range(2):
            face('nickel',-41,30*s+j*11*s,73,3.61,5,25,1.8)
            pad('gilt',(-43,30*s+j*11*s,80),1.71,1.33)
        # Counterweights bolted to the upper apron.
        for j in range(4):
            y=(31+j*8)*s
            cut('trim',6.36,(y,73-j*1.04),(y+s*2.63,76-j*1.04),2.63,8.16)
        beam('dark',(0,s*51,40),(-13,s*61,67),8,11,6)
        beam('dye',(-11,s*61,65),(-13,s*64,76),11.64,8,7)
        pin(22.63,49*s,61,1.14)
        # Burnished lip and number strokes.
        for j in range(3):
            cut('nickel',21.46,((44+2*j)*s,39+1.32*j),((46+1.8*j)*s,41+1.21*j),.82,1.48)
        face('shade',21.25,16*s,69,11,5.74,10,1.53)
        for j in range(4):
            cut('gilt',26.74,(s*(16-j*2),67.2),(s*(17-j*2),65.8),1.41,1.91)
        pad('gold',(27.21,16*s,69.25),1.46,2.32)
    face('ink',-30,0,52,22,36,58,7)
    for j in range(6):
        face('steel',-41.12,0,34+j*7.1,3.66,31,4,1.2)
    for j in range(-3,4):
        box('steel',-2,j*5,104.72,26,2.2,1.63)
def safety():
    # Exposed bottom of the return rack. Two teeth, three releases.
    face('ink',21,0,-74,34,28,7.28,3.21)
    face('clay',21,0,-77,36,25,3.88,1.64)
    for j in range(3):
        for s in sides:
            beam('dynamic',(6+j*10,0,-79.3),(11+j*10,s*9,-79.3),1.71,n=5)
    for s in sides:
        beam('link',(2,s*12,-78.17),(39.52,s*12,-78.17),2,1.91,6)
    # Numbered hose cladding.
    side('soot',18,20.57,-55,36,3.44,22,3)
    side('steel',18,22.12,-55,34,1.9,17,2)
    side('ink',18,23.11,-55,28,1.2,12,1.66)
    for j in range(4):
        x=9+j*5.78
        beam('dynamic' if j!=3 else 'gilt',(x,23.88,-59),(x+2,23.88,-51),1.45,n=5)
    for x in (1.35,34.58):pad('gilt',(x,22,-54.9),1.84,3.1,Y)
    # Upper torque links.
    beam('burn',(-14,0,-30),(-2,0,-46),7,9,7)
    hub('steel',(0,15.11,0),10.44,4.7,10,Y)
    pad('shade',(0,17.55,0),8.62,3.8,Y)
    pad('brass',(0,19.76,0),5.27,2.33,Y)
def celestial():
    # Deeper eclipse crescent, separated open sections for a strong distant read.
    for s in sides:
        for j in range(3):
            a=pi*.5+(j+.5)*pi/3*s
            arc('brass',-29,0,45,96,6.33,7,a-.31,a+.31,9)
            arc('foil',-25.13,0,45,95.27,2.18,2.12,a-.283,a+.283,9)
            arc('light',-25.46,0,45,91.5,2.11,1.71,a-.204,a+.204,8)
            for d in sides:
                beam('gold',lens_at(-26,0,45,78,a+.31*d),lens_at(-28,0,45,95,a+.312*d),4.44,1.28,5)
            diamond=pol(93.4,a,45)
            jewel('shade',-23,*diamond,5.8,7.19,5)
            jewel('foil',-20.47,*diamond,2.7,3.27,1.21)
        for j in range(4):
            y=s*(26+4.39*j)
            cut('brass',18.6,(y,65+2.1*j),(y+.2,75+1.9*j),2,3.4)
            cut('light',20.3,(y,71+1.93*j),(y,74+1.94*j),1.64,1.1)
        arc('accent',-36,0,45,80,3.5,4.54,pi*.5+s*.13,pi*.5+s*3,20)
    # Rear pressure equalizer.
    rimx('gilt',-34,0,45,33,4.2,8,20)
    for j in range(7):
        spoke('steel',-32,0,45,j*tau/7,21,11,6.4,5.3)
    hub('shade',(-26,0,45),25,16,16)
    jewel('gilt',-35,0,45,18,20,3)
    jewel('trim',-36.8,0,45,12,15,2.6)
def spheres():
    # Tall lectern and a transverse stream lens for the fan attack.
    hub('dark',(14,0,-32),10,37,10,Y)
    hub('gilt',(14,18.17,-32),12.34,4.81,14,Y)
    hub('dynamic',(14,21.1,-32),8.78,2.5,14,Y)
    rim('shade',(14,22.21,-32),7.2,2.5,3.11,14,1)
    for j in range(4):
        a=tau*j/4+.53
        pad('line',(14+cos(a)*10.26,20.84,-32+sin(a)*10.26),1.39,1.82,Y)
    for s in sides:
        band('brass',s*6.5,4.1,[(-7,-5),(6,-13),(8,0),(1,14),(-6,22)])
        band('trim',s*8.31,2.8,[(-3,-5),(6,-9),(6,1),(-4,18)])
    # Second face points toward the player at the peak of Foresight.
    hub('gilt',(14,-18.45,-32),12.63,5.61,14,Y)
    hub('dynamic',(14,-21.24,-32),11.25,2.81,14,Y)
    rim('shade',(14,-22.45,-32),7.31,2.22,3.27,14,1)
    for s in sides:
        beam('dynamic',(14,-18.23,-32+8*s),(16,-11,-32+22*s),2.81,1.73,6)
    # Crown crystals on the seven channels.
    for j in range(7):
        a=tau*j/7+pi/2+.17
        beam('dye',lens_at(17,0,-30,21,a-.14),lens_at(17,0,-30,38,a),3.7,.39,5)
        beam('dynamic',lens_at(20,0,-30,22,a-.1),lens_at(18,0,-30,34,a),1.68,.64,5)
def tread(i):
    for s in sides:
        beam('shade',(2,10*s,-51),(-3,s*9,-67),3,2,6)
        y=s*(12 if i==0 else 14.7)
        for j in range(4):
            band('soot',y,2.31,[(-11+j*10,-84.4),(-5+j*10,-84.4),(-3+j*10,-81),(-9+j*10,-81)])
        for j in range(3):
            band('brass' if not i else 'burn',y*.91,3.27,[(0,-14-j*5),(9,-11-j*5),(10,-14-j*5),(-1,-17-j*5)])
        for j in range(2):
            pad('nickel',(20+j*4.1,y*.865,-76),1.34,3.96,Y)
    for j in range(-1,2):
        x=13+j*6
        beam('soot',(x,-8,-66+j*-1),(x,8,-66+j*-1),1.56,n=5)
    if i:
        for s in sides:pad('gilt',(15.72,8.34*s,-55),1.57,2.9)
def relief(i,slot,fn):
    F.current=models[filename(i,slot)]
    fn()
def build():
    models.clear()
    sun_body();forge_body();oracle_body()
    boot(0);boot(1);oracle_leg()
    for off in [False,True]:
        sun_arm(off);forge_arm(off);oracle_arm(off)
    relief(0,'body',mantle)
    relief(1,'body',brakes)
    relief(2,'body',celestial)
    for i,fn in enumerate((wings,safety,spheres)):
        for slot in ('arm','off'):relief(i,slot,fn)
    for i in range(2):relief(i,'leg',lambda:tread(i))
    # Cant the two breakers outward from the shoulder axle to preserve a clear
    # view of the critical lens at oblique aiming angles during a cast.
    for slot in ('arm','off'):
        v=models[filename(1,slot)]
        def seat(p):return add(rot(rot(p,1,radians(9)),2,radians(15)),(-6,9,0))
        v[:]=[(lab,m,[seat(p) for p in vv],ff)for lab,m,vv,ff in v]
    for i in range(3):
        # For left arm, reverse both geometry and triangle order.
        a=models[filename(i,'off')]
        a[:]=[(lab,m,[(x,-y,z)for x,y,z in v],[f[::-1]for f in ff]) for lab,m,v,ff in a]
def exported(i,p):
    for lab,m,pts,ff in models[filename(i,p)]:
        for face in ff:
            for j in range(1,len(face)-1):
                a,b,c=(pts[k]for k in (face[0],face[j+1],face[j]))
                if lab=='Grave' and max(u[0]for u in pts)-min(u[0]for u in pts)<.91 and abs(unit(cross(sub(c,a),sub(b,a)))[0])<.01:continue
                yield m,a,b,c
def write():
    OUT.mkdir(exist_ok=True,parents=True)
    for i in range(3):
        stats={}
        for p in roles:
            rows=[]
            for m,a,b,c in exported(i,p):
                rgb=' '.join(str(u) for u in bytes.fromhex(hexof(i,m)))
                q=' '.join(('%.3f'%u).rstrip('0').rstrip('.') if abs(u)>=.0005 else '0' for u in a+b+c)
                rows.append(rgb+' '+q+'\n')
            (OUT/(filename(i,p)+'.tri')).write_bytes(''.join(rows).encode('ascii'))
            stats[p]=len(rows)
        print(titles[i],stats,'assembled',sum(stats[k]for k in parts))
if __name__=='__main__':build();write()

