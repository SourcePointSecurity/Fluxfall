"""Fluxfall • eight optional optic housings at game scale.
The common foot meets the receiver saddle at -3.33 cm. All lenses stay open.
Run with Python 3 and then run LensQA.py against the emitted geometry.
"""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
from math import pi,sin,cos,radians
import OculusGlass as G
from OculusGlass import (box,prism,stamp,stud,screw,band,sash,radial,selector,squareframe,
    axes,shell,mul,signs,gasket,black,hard,steel,alloy,bone,bronze,brass,red,redlite,
    teal,blue,pearl,cool,amber,cyan,jade,X,Y,Z)
labels=('iron','reflex','point','scout','range','nocturne','marksman','sniper')
signals=(amber,jade,amber,cyan,amber,jade,cyan,amber)
coats=(bronze,teal,red,cool,brass,blue,cool,black)
source=Path(__file__).resolve().parents[1]/'Source'/'Flux'/'LensParts.inl'
# The face toward the operator carries a live, mechanical power index. On
# open sights it slides vertically. On round sights it turns about the bore.
# Measurements are in local receiver cm. The last group of faces in each
# file is reserved for the index, in its low-power pose.
scales={
 0:(-2.038,2.743,-1.069,.556,.22),
 1:(-1.643,3.219,-1.643,.684,.227),
 3:(-2.895,2.495,-.521,1.042,.117)
}
wheels={
 2:(-1.873,2.516),
 4:(-3.473,2.614),
 5:(-2.478,2.566),
 6:(-4.206,2.664),
 7:(-5.516,2.664)
}
arc_start=10.
arc_travel=20.
partition={}
def track(i):
    if i in scales:
        x,y,z,d,w=scales[i]
        box(gasket,(x+.018,y,z+.5*d),(.082,2.21*w,d+.274),.061,.016,alloy)
        box(hard,(x-.025,y,z+.5*d),(.041,1.83*w,d+.157),.038,.013,steel)
        for j in range(7):
            major=j%3==0
            stamp(brass if major else alloy,x-.05,y+w*.38,z+d*j/6,
                w*(.88 if major else .5),.043 if major else .029)
        return
    x,r=wheels[i]
    # A dark bed with raised edges. Keep the entire moving tongue clear of
    # the sight picture, even where its tip is between graduation marks.
    for j in range(13):
        a=arc_start-3+j*2.
        radial(a+1,r,x)
        box(gasket,(.032,0,0),(.086,.242,.0351*r),.007)
        for s in signs:stamp(steel,-.014,s*.108,0,.019,.035*r)
    axes()
    for k in range(9):
        a=arc_start+arc_travel*k/8
        strong=(k%4)==0
        sash(brass if strong else alloy,x-.021,r+.01 if strong else r+.037,r+.091,a,.037 if strong else .017)
    axes()
def index(i):
    if i in scales:
        x,y,z,d,w=scales[i]
        box(brass,(x-.077,y,z),(.049,2.12*w,.168),.035,.013,bone)
        box(black,(x-.111,y,z),(.035,1.93*w,.119),.023,.009,steel)
        stamp(signals[i],x-.133,y,z,1.62*w,.066,.016)
        return d
    x,r=wheels[i]
    radial(arc_start,r,x)
    box(brass,(-.041,-.033,0),(.072,.183,.169),.033,.011,bone)
    box(gasket,(-.079,-.024,0),(.029,.159,.14),.032,.009,alloy)
    G.poly(signals[i],[(-.098,-.058,-.055),(-.098,-.058,.055),(-.098,.056,0)])
    axes()
    return -arc_travel
def register(x,r,n):
    # Short, tapered machining marks on the near edge. Fasteners and
    # registration bars leave the open center completely unobstructed.
    for a in (57,123,237,303):
        radial(a,r,x)
        screw(.026,0,0,.072,brass)
        for s in signs:stamp(steel,-.028,0,.147*s,.089,.041,.011)
    axes()
    for k in range(n):
        a=(k+.5)*360/n
        if 4<a<36 or any(abs(a-b)<6 for b in (57,123,237,303)):continue
        sash(steel if k%3 else alloy,x-.012,r+.055,r+.10,a,.036)
def heel(i):
    # One central bridge plus two capped screws. A narrow illuminated row
    # indicates the specific profile even when the model is far away.
    box(black,(0,0,-3.12),(2.83,2.62,.42),.084,.041,steel)
    box(hard,(0,0,-2.79),(3.58,4.14,.77),.18,.064,steel)
    box(gasket,(-1.84,0,-2.79),(.25,2.16,.51),.08,.048,steel)
    for s in signs:
        screw(-1.79,1.63*s,-2.79,.149)
    for j in range(5):
        stamp(signals[i] if (i+1)&(1<<j) else steel,-1.972,(j-2)*.326,-2.79,.239,.126,.037)

def knurl(x,d,y,color,n):
    for j in range(n):
        radial(360*j/n,y,x)
        box(color,(0,0,0),(d,.142,.295),.041,.019,alloy)
    axes()
def marks(x,bar,ink,n=32):
    for j in range(n):
        major=j%(n//4)==0
        sash(ink if major else alloy if j%2==0 else steel,x,bar,bar+(.225 if major else .124 if not j%2 else .081),
             j*360/n,.108 if major else .058)
def dial(x,z,r,color):
    axes((x,0,z),mul(Z,-1),Y,X)
    stud(black,.28,0,0,r,.58,20,.046,steel)
    stud(color,-.24,0,0,r*.86,.47,20,.037,alloy)
    stud(black,-.674,0,0,r*.71,.113,16,.022,steel)
    stamp(bone,-.796,0,.08,.15,.96*r)
    for n in range(16):sash(brass if not n%4 else pearl,-.79,.57*r,.67*r,n*22.5,.043)
    axes()
def cheek(x,y,material,l=2.03):
    for s in signs:
        box(black,(x,y*s,0),(l,.71,1.47),.16,.081,hard)
        box(material,(x,y*s,.06),(l*.68,.83,1.01),.14,.062,steel)
        screw(x-l*.51,y*s,0,.154)
def iron():
    # Paired protective wings with amber wire on the rear, single high
    # bead in front. No pane or overhanging bar.
    box(black,(-1.01,0,-2.61),(1.94,6.31,.73),.16,.064,steel)
    for s in signs:
        box(hard,(-.87,s*2.78,-1.34),(1.78,.87,3.4),.19,.06,alloy)
        box(black,(-1.42,s*2.74,-.96),(1.16,.94,2.84),.14,.08,steel)
        box(bronze,(-1.26,s*2.76,.24),(1.31,1.04,1.36),.24,.091,brass)
        box(gasket,(-1.96,s*2.74,.12),(.26,.79,.51),.09,.043,steel)
        stamp(amber,-2.096,s*2.74,.14,.49,.24,.075)
        screw(-2.011,s*2.75,-1.41,.206)
        if s<0:
            for j in range(4):stamp(brass,-2.012,s*2.75,-.52-.13*j,.48,.048)
        for j in range(3):stamp(steel,-2.015,s*2.75,-1.83-.103*j,.49,.044)
        box(hard,(1.39,s*1.23,-2.58),(.9,.64,.62),.107,.053,alloy)
    box(steel,(1.43,0,-2.55),(.63,.74,.65),.10,.055,alloy)
    stud(amber,1.17,0,-2.43,.139,.089,10)
    selector(-1,3.306,-1.42,.58,bronze,1,8)
def reflex():
    # Wide swept parallelogram with a green emitter and two cross braces.
    squareframe([(-1.04,3.31,2.54,.83,alloy),(-.89,3.45,2.68,.92,hard),
         (.32,3.45,2.68,.92,steel),(.48,3.29,2.54,.83,black),
         (.48,3.06,2.26,.72,gasket),(-.94,3.06,2.26,.72,teal),
         (-1.04,3.15,2.36,.73,black)])
    squareframe([(-1.069,3.23,2.45,.78,teal),(-1.03,3.23,2.45,.78,teal),
        (-1.03,3.18,2.4,.74,teal),(-1.069,3.18,2.4,.74,teal)])
    for s in signs:
        box(black,(-.08,s*3.06,-1.66),(2.83,.82,2.66),.19,.076,steel)
        box(teal,(-.77,s*3.25,-1.67),(1.69,.72,2.13),.14,.09,cool)
        box(hard,(0,s*2.18,-2.67),(2.72,1.74,.67),.18,.077,steel)
        if s<0:
            for j in range(4):stamp(jade,-1.623,s*3.20,-.925-.211*j,.245,.139,.027)
        screw(-1.65,s*3.22,-2.21,.169)
        for j in range(3):stamp(bone,-1.071,s*(2.13+j*.26),2.408,.077,.14)
    selector(-.15,-3.51,-1.41,.57,teal,-1,8)
def point():
    shell([(-1.82,2.65,steel),(-1.64,2.88,hard),(-.7,2.88,steel),(-.52,2.74,black),
           (1.29,2.74,steel),(1.55,2.83,hard),(1.75,2.68,hard),
           (1.75,2.36,black),(1.46,2.28,gasket),(-1.6,2.23,redlite),(-1.74,2.314,bronze),
           (-1.82,2.38,black)],56)
    band(-1.27,.32,2.74,2.93,red,28,.04,redlite)
    band(.92,.37,2.66,2.825,gasket,28,.042,red)
    marks(-1.843,2.401,amber,20)
    register(-1.845,2.529,20)
    cheek(-.025,2.84,red,1.38)
    dial(.21,2.78,.74,red)
def scout():
    # An octagonal, narrow rim and a sighting ear on each side.
    squareframe([(-2.86,2.56,2.53,1.44,steel),(-2.71,2.7,2.68,1.51,hard),
        (2.12,2.7,2.68,1.51,cool),(2.5,2.78,2.76,1.53,steel),
        (2.72,2.62,2.61,1.49,black),(2.72,2.37,2.37,1.31,gasket),
        (-2.74,2.33,2.33,1.32,black),(-2.86,2.41,2.4,1.35,cool)])
    for x in (-1.92,1.63):
        squareframe([(x-.17,2.81,2.8,1.55,steel),(x+.17,2.81,2.8,1.55,black),
            (x+.17,2.64,2.64,1.46,black),(x-.17,2.64,2.64,1.46,cool)])
    cheek(0,2.76,cool,2.89)
    for s in signs:
        if s<0:
            for j in range(5):stamp(cyan,-2.867,2.48*s,.176*(j-2),.105,.119,.017)
        for a in signs:
            for j in range(4):
                # Engraved hash marks around each cut corner.
                radial(90*((a<0)*2)+(45 if a==s else 135),2.565,-2.884)
                stamp(steel if j%2 else pearl,0,-.027,(j-1.5)*.137,.123,.046)
                axes()
        stamp(pearl,-2.867,0,2.46*s,.48,.08)
        for j in range(5):stamp(brass,-2.87,s*(.545+.122*j),2.458,.07,.094)
        screw(-1.21,s*2.81,.41,.139)
    selector(.28,-3.20,.1,.8,cool,-1)
def rangefinder():
    shell([(-3.42,2.74,alloy),(-3.25,2.95,steel),(-2.61,2.95,black),(-2.44,2.69,hard),
        (2.35,2.69,steel),(2.73,2.87,hard),(3.31,2.86,steel),(3.42,2.66,black),
        (3.42,2.4,black),(.95,2.32,gasket),(-3.27,2.30,bronze),(-3.31,2.348,black),
        (-3.334,2.375,brass),(-3.363,2.412,bronze),(-3.42,2.49,gasket)],72)
    band(-2.89,.16,2.83,3.02,brass,32,.028,bronze)
    marks(-3.432,2.492,amber,32)
    register(-3.438,2.623,32)
    cheek(0,2.81,bronze,3.68)
    box(hard,(-.28,-3.16,.13),(4.79,1.29,1.98),.28,.078,alloy)
    for j in (-1,1):
        stud(bronze,-2.63,-3.13,.13+j*.42,.381,.21,12,.061,brass)
        stud(black,-2.82,-3.13,.13+j*.42,.263,.08,12)
        stud(amber if j>0 else teal,-2.905,-3.13,.13+j*.42,.144,.03,10)
    dial(.4,2.77,.79,brass)
    selector(-.42,3.21,0,.85,black,1)
def nocturne():
    shell([(-2.45,2.99,alloy),(-2.25,3.18,blue),(-1.06,3.18,steel),(-.85,2.96,hard),
       (1.07,2.96,steel),(1.28,3.09,blue),(2.31,3.09,steel),(2.46,2.91,black),
       (2.46,2.62,gasket),(-2.34,2.58,teal),(-2.45,2.71,black)],8)
    band(-2.342,.12,2.404,2.73,teal,24,.028,blue)
    marks(-2.41,2.442,jade,16)
    register(-2.457,2.566,16)
    for s in signs:
        box(hard,(-.11,s*3.1,-.37),(3.98,1.43,1.94),.38,.082,steel)
        box(blue,(-.41,s*3.5,-.45),(3.58,1.38,1.67),.32,.091,cool)
        stud(hard,-2.15,s*3.44,-.4,.563,.32,12,.047,alloy)
        stud(black,-2.47,s*3.44,-.4,.443,.08,12)
        stud(jade,-2.56,s*3.44,-.4,.26,.045,12)
        for j in range(4):stamp(cyan,-2.47,s*(1.92-.129*j),2.125+.06*j,.061,.111)
    dial(.16,2.97,.77,teal)
def long_body(sniper):
    length=5.47 if sniper else 4.16
    tint=brass if sniper else cool
    glow=amber if sniper else cyan
    x=length
    shell([(-x,2.84,steel),(-x+.15,3.02,hard),(-x+1.63,3.02,steel),(-x+2.06,2.81,gasket),
         (x-2.4,2.81,steel),(x-1.65,3.14,hard),(x-.13,3.14,steel),(x,3.01,black),
         (x,2.57,black),(x-.41,2.50,gasket),(-x+.48,2.34,bronze),(-x+.315,2.37,black),
         (-x+.247,2.398,tint),(-x+.174,2.425,bronze),(-x+.069,2.451,hard),(-x,2.49,black)],84)
    band(-x+.13,.14,2.82,3.041,tint,36,.029,steel)
    band(-x+1.06,.84,2.94,3.137,black,32,.045,hard)
    band(x-1.29,.26,3.021,3.219,tint,32,.041,steel)
    marks(-x-.005,2.511,glow,40)
    register(-x-.015,2.665,40)
    knurl(-x+1.03,.68,3.154,hard if sniper else cool,24 if sniper else 16)
    cheek(.35,2.89,tint,2.55)
    selector(.35,3.26,.1,1.07 if sniper else .81,tint,1,16)
    if sniper:
        selector(.35,-3.21,.1,1.24,hard,-1,20)
        dial(.52,2.95,1.23,brass)
        band(-2.01,.48,2.74,2.945,cool,30,.052,steel)
        for j in range(-5,6):
            radial(90+10*j,3.094,.36)
            box(steel,(0,0,0),(.63,.13,.21),.023)
        axes()
    else:
        for s in signs:
            box(cool,(.62,1.77*s,2.19),(1.917,.51,.55),.086,.058,alloy)
            screw(-.35,1.77*s,2.19,.117)
        dial(.29,2.8,.82,blue)
def build():
    rows={}
    for i,fn in enumerate((iron,reflex,point,scout,rangefinder,nocturne,lambda:long_body(False),lambda:long_body(True))):
        G.axes();G.objects=rows[labels[i]]=[]
        heel(i);fn();track(i)
        fixed=len(G.objects)
        travel=index(i)
        partition[labels[i]]=(fixed,travel)
    return rows

def manifest(rows):
    result='// Generated by Art/LensMill.py. Total triangles, fixed triangles, lift (cm) or roll (negative degrees).\n'
    for name,panels in rows.items():
        fixed,travel=partition[name]
        total,static=(sum(len(poly)-2 for _,poly in p) for p in (panels,panels[:fixed]))
        result+=' {%d, %d, %.4f}, // %s\n'%(total,static,travel,name)
    return result

def main():
    rows=build()
    for name,panels in rows.items():
        text=[]
        for ink,triangle in G.faces(panels):
            coords=tuple(w for point in triangle for w in point)
            text.append(('%d %d %d '+' '.join(['%.5f']*9))%(tuple(bytes.fromhex(G.palette[ink]))+coords))
        path=G.target/('optic_'+name+'.tri')
        path.write_bytes(('\n'.join(text)+'\n').encode('ascii'))
        print(name,len(text),path.stat().st_size)
    source.write_bytes(manifest(rows).encode('ascii'))
if __name__=='__main__':main()
