"""Kerbworks. Low street fittings in cm. Original Fluxfall workshop source.
Positive Y is the main visible side, X is the rail and Z the height.
All contact stamps have a backing in Arena.cpp. One-sided shells omit buried caps.
"""
import math,sys
from pathlib import Path
from collections import defaultdict
from math import pi,cos,sin,hypot
sys.dont_write_bytecode=True
HOME=Path(__file__).resolve().parent
OUT=HOME.parent/'Content'/'Models'
Parts=('brake','cargo','drum','box','conduit','tray','bank','strut','coil','sled','desk')
# Each code identifies a tinted material slot or an oxidised bare surface.
colors=('121d27','233445','40576b','708699','9baeb7','d7d6be','653323','a96536',
        'a9baca','2a7086','e57426','f7ce68','dfded1','91c3d1','763835','637d83')
rubber,ink,iron,steel,nickel,sand,oxide,brass,paint,ceramic,band,tint,milk,glass,burn,under=range(16)
paintsets=(
 'b2cad7 2c5a7d e17a2c f0ba52 e3e5dd 95d2dd 723b2e 748492',
 'a38371 703328 e95d26 fcb245 edd2ab 94b7b1 62332e 72615b',
 'b7d1de 365976 e45a31 edab41 e5eff0 99d6eb 6c353a 738e9d',
 '93b1aa 236461 df9a42 e7c074 e1dec5 83c9bb 7a4152 608077'
)
def theme(i):return colors[:8]+tuple(paintsets[i].split())
sides=(-1,1)
models={}
def sub(a,b):return tuple(x-y for x,y in zip(a,b))
def add(a,b):return tuple(x+y for x,y in zip(a,b))
def mul(a,b):return tuple(x*b for x in a)
def dot(a,b):return sum(x*y for x,y in zip(a,b))
def cross(a,b):
    return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def unit(v):return mul(v,1/math.sqrt(dot(v,v)))
def item(k):
    global solids
    solids=models[Parts[k]]=[]
    axis()
def axis(x=0,y=0,z=0,angle=0):
    global C,S,P
    C=cos(angle);S=sin(angle);P=(x,y,z)
def xform(p):
    x,y,z=p;return add(P,(x*C-y*S,x*S+y*C,z))
def patch(m,v,label='Paint'):
    # A plane winding out of the wall, or one open end of a casting.
    q=[xform(p)for p in v]
    normal=cross(sub(q[1],q[0]),sub(q[2],q[0]))
    assert dot(normal,normal)>1.e-9,(m,q)
    solids.append((m,q,label))
def rect(x,z,w,h,r=0):
    a,b=w*.5,h*.5
    if r:
        assert min(a,b)>r>0,(x,z,w,h,r)
        return [(x+p,z+q)for p,q in ((-a+r,-b),(a-r,-b),(a,-b+r),(a,b-r),(a-r,b),(-a+r,b),(-a,b-r),(-a,-b+r))]
    return [(x-a,z-b),(x+a,z-b),(x+a,z+b),(x-a,z+b)]
def plate(m,d,coords,h=0,b=0,edge=None):
    # d is front relief. Positive h extrudes backwards into the support.
    if sum(u[0]*v[1]-u[1]*v[0] for u,v in zip(coords,coords[1:]+coords[:1]))>0:coords=list(reversed(coords))
    p=sum(x for x,z in coords)/len(coords);q=sum(z for x,z in coords)/len(coords)
    if b:
        xmin,xmax=min(x for x,z in coords),max(x for x,z in coords)
        zmin,zmax=min(z for x,z in coords),max(z for x,z in coords)
        tx=1-2*b/(xmax-xmin);tz=1-2*b/(zmax-zmin)
        assert min(tx,tz)>0
    else:tx=tz=1
    front=[(p+(x-p)*tx,d,q+(z-q)*tz)for x,z in coords]
    patch(m,front,'Face' if h else 'Paint')
    if h:
        back=[(x,d-h,z)for x,z in coords]
        for j in range(len(coords)):
            patch(edge if edge!=None else m,[front[j],front[j-1],back[j-1],back[j]],'Lip')
def face(m,x,d,z,w,h,depth=0,cut=0,bevel=0,ed=None):
    plate(m,d,rect(x,z,w,h,cut),depth,bevel,ed)
def screw(x,d,z,r=2,m=nickel,n=6,h=.82):
    plate(m,d,[(x+r*cos(j*2*pi/n),z+r*sin(j*2*pi/n))for j in range(n)],h,.24,iron)
def bar(m,d,a,b,w,depth=0,bevel=0):
    x,z=a;u,v=b;l=hypot(u-x,v-z)
    p,q=(v-z)*w*.5/l,(x-u)*w*.5/l
    plate(m,d,[(x+p,z+q),(u+p,v+q),(u-p,v-q),(x-p,z-q)],depth,bevel)
def strip(m,x,d,z,w,h,n,dx,dz=0,slope=0):
    for j in range(n):
        a=x+dx*j;b=z+dz*j
        plate(m,d,[(a,b),(a+w,b),(a+w+slope,b+h),(a+slope,b+h)])
def disc(m,x,d,z,r,n=12,h=0):
    plate(m,d,[(x+r*cos(j*2*pi/n),z+r*sin(j*2*pi/n))for j in range(n)],h,.41 if h else 0)
def wear(x,d,z,scale=1,m=steel):
    for a,b,w,h in [(0,0,12,.96),(7,-1.9,7,.69),(-4,-2.4,3,1.24)]:
        plate(m,d,[(x+(p+a)*scale,z+(q+b)*scale)for p,q in [(0,0),(w,h),(w*.29,h*1.32)]])
def badge(x,d,z,w,h,inkcolor=milk,mark=0):
    # Stamped parcel ownership and punched recording slots.
    face(rubber,x,d,z,w,h,1.17,2.3,.63,steel)
    face(inkcolor,x-w*.23,d+.27,z,w*.34,h*.65)
    strip(ink,x-w*.365,d+.49,z-h*.19,w*.04,h*.38,3,w*.089,slope=w*.031)
    face(nickel,x+w*.15,d+.26,z+h*.158,w*.26,h*.15)
    strip(steel,x+w*.025,d+.25,z-h*.225,w*.031,h*.14,4,w*.067)
    if mark:face(band,x+w*.328,d+.31,z+h*.158,w*.069,h*.15)
def warning(x,d,z,L,r=5,h=8):
    strip(ink,x,d,z,L*.53/r,h,r,L/r,slope=4.21)
def latch(x,d,z,w=22,h=34):
    face(iron,x,d,z,w,h,2.42,3.2,.91,rubber)
    face(rubber,x,d+.33,z,w*.61,h*.73)
    face(nickel,x,d+1.34,z+3,w*.51,h*.41,1.45,.0,1.0,steel)
    face(steel,x,d+.58,z-h*.266,w*.42,h*.082)
    face(band,x,d+1.57,z+2,w*.38,3.1)
def foil(m,x,y,z,w,d,lean=0):
    # Low-profile anti-skid enamel. Clockwise X/Y corners face the sky in game.
    patch(m,[(x,y,z),(x+w,y,z),(x+w+lean,y+d,z),(x+lean,y+d,z)],'Tread')
def grip_edge(x,y,z,num,step,accent):
    width=num*step+7
    foil(ink,x,y,z+.19,width,11)
    for j in range(num):
        foil(accent if j<num//2 else steel,x+3+j*step,y+2,z+.34,step*.57,7,4)
def brake():
    item(0)
    # Clamp shoes at both ends frame the five existing slotted steel vanes.
    # Central X=0..93 grille stays exposed, as do all three native light bands.
    grip_edge(-131,32,114.5,10,18,paint)
    foil(iron,62,32,114.69,62,11)
    foil(sand,67,35,114.84,41,4)
    axis(y=52)
    face(ink,0,2.42,28,234,12,2.74,2,.83,steel)
    face(steel,0,3.35,31,226,3,1.17,0,.65,nickel)
    face(iron,0,2.52,90,226,12,2.89,2,.77,ink)
    face(nickel,0,2.87,94,212,1.62)
    for s in sides:
        x=s*122
        face(ceramic,x,3.3,57.5,40,78,3.61,5.61,1.52,iron)
        face(ink,x,3.58,57.5,31,48)
        face(steel,x,4.13,55,25,33,1.07,2,.75,iron)
        face(rubber,x,4.46,56,16,23)
        strip(nickel,x-6,4.85,48,12,2.9,1,0)
        face(paint,x,5.37,58,15,11,1.23,1.8,.87)
        screw(x,4.32,88,3)
        face(band,x,3.72,28,30,6)
        x=s*188
        face(steel,x,2.67,58,28,68,3.1,3,1.4,ink)
        strip(ink,x-8.4,3,37,16.8,4,5,0,9,1.24)
        face(tint,x,3.12,82,17,4)
    face(band,-39,2.92,89,93,6)
    warning(-81,3.32,86,82,6,6)
    strip(nickel,18,2.91,86,7,5,6,11)
    wear(56,3.61,31)
    badge(64,3.16,26,39,10)
    axis(x=209,angle=-pi/2)
    face(ink,0,2,57,85,59,2.41,6,1.34)
    face(steel,0,3.25,56,76,46,1.56,4,.95)
    face(rubber,0,3.56,58,59,20)
    strip(under,-25,3.92,51,5,14,6,8.3,slope=2.3)
    strip(tint,-31,3.66,37,11,3,4,16)
def cargo():
    item(1)
    # Pneumatic door housing traversing corrugated ribs.
    axis(y=108.5)
    face(steel,0,2.73,129,398,43,3.2,6.3,1.21,iron)
    face(ink,7,3.1,131,364,29)
    face(paint,-12,3.61,131,223,20)
    strip(under,-115,3.92,127,3,8,13,16.74,slope=1.2)
    badge(148,4.72,131,65,25,band,1)
    for x in (-155,-22,89):
        latch(x,5.38,125,23,46)
    face(ink,0,1.5,29,396,17,2.13,3,.87)
    strip(nickel,-169,1.92,26,43,6,6,57.5)
    for x in (-167,167):
        wear(x-7,3.72,145)
        face(ink,x,2.62,225,56,17,3.05,3.4,1.04)
        strip(band,x-24,2.95,221,6.47,8,4,11,slope=4.74)
    axis(x=233.5,angle=-pi/2)
    for s in sides:
        face(iron,37*s,1.86,126,46,185,2.22,4.1,1.31,ink)
        face(steel,37*s,2.21,126,31,145)
        strip(ink,37*s-12,2.54,71,23,6.18,11,0,11,1.21)
        face(paint,37*s,2.76,188,30,4.2)
        face(band,37*s,2.68,60,30,5.9)
    face(oxide,0,3.21,125,32,156,4.61,4.7,1.31,ink)
    latch(0,5.4,122,23,60)
    face(tint,0,4,161,10,4)


def drum():
    item(2)
    # Three cassettes follow a cylindrical pressure vessel of radius 126.
    # The clamp ring and scanner band must remain continuous through both sides.
    for j in (-1,0,1):
        axis(angle=j*.504)
        x=0
        face(ink,x,126.64,166,51,148,5.83,5,1.14)
        face(ceramic if j else paint,x,127.9,163,46,121,1.98,4,1.11,iron)
        if j:
            face(iron,0,128.24,163,29,108)
            face(rubber,0,128.66,163,23,100)
            strip(steel,-9,129,119,16,9,7,0,13,2.41)
            face(band,0,128.92,211,23,4.42)
        else:
            badge(0,128.78,114,38,15,tint)
            disc(rubber,0,128.61,189,21,14)
            disc(steel,0,129.84,189,19.21,12,1.83)
            disc(ink,0,130.18,189,15.7)
            disc(glass,0,130.52,189,12.65)
            bar(rubber,130.86,(-3,186),(7,196),2.64)
            disc(iron,0,131.16,189,3.39,6)
            strip(band,-15,128.36,146,6,11,3,10,slope=4)
        strip(nickel,-17,127.19,229,14,4,2,18)
    axis()
def crate():
    item(3)
    # Leave air between the original slats. Cast four raised corner lock strips.
    for a in (0,-pi/2):
        axis(angle=a)
        face(iron,0,93.64,126,126,29,3.14,5,1.34,ink)
        face(steel,0,92.96,21,126,25,2.92,5,1.01,ink)
        for s in sides:
            face(ink,s*56,93.91,72,10,94,3.43,2,.67)
            face(band,s*56,94.22,72,5.22,55)
            face(nickel,s*56,94.68,101,5,4)
            screw(s*48,94.16,132,3.4)
        if a==0:
            badge(0,94.66,128,64,19,milk,1)
            face(band,0,93.39,21,62,12)
            warning(-29,93.74,15,54,4,12)
        else:
            face(steel,0,94.42,127,60,20,1.4,3,.88,ink)
            face(rubber,0,94.79,127,46,11)
            face(nickel,0,95.87,128,41,6,1.51,1.87,1.15,under)
            strip(ink,-33,93.32,16,9,10,5,14)
def conduit():
    item(4)
    # Through-street. Primary face at Y 0, back at -143. The five pilasters
    # stay intact. Fit between their returns, below the existing bright stripe.
    for j in (-2,-1,0,1):
        x=131.5+263*j
        face(under,x,3.42,73,204,85,3.85,8,1.86,ink)
        face(steel,x,3.72,101,185,11)
        face(iron,x,4.06,65,182,53,1.53,4,.73)
        if j in (-2,1):
            face(rubber,x,4.48,64,150,42)
            strip(paint,x-69,4.82,48,10,32,9,15.32,slope=8.06)
            face(ink,x,15.99,181,154,40,1.22,7,1.53)
            face(ceramic,x,16.46,181,122,26)
            strip(tint,x-53,16.93,176,14,10,5,22,slope=4)
        else:
            face(ceramic,x,4.38,66,127,29)
            face(nickel,x,4.73,66,101,5)
            for s in sides:face(rubber,x+s*73,4.55,66,14,30)
        # Top air-return slots. The original lamp is above the pilaster.
        face(ink,x,2.91,315,191,47,3.34,6.6,1.73)
        strip(steel,x-81,3.26,298,160,5.32,3,0,12)
    # Outer face with two broad maintenance panels and a cable duct.
    axis(y=-143,angle=pi)
    face(iron,0,3.93,286,1102,41,4.42,8.8,1.64)
    face(under,0,4.31,292,1083,5)
    face(ceramic,0,3.62,87,1102,51,4.05,6,1.74,ink)
    for s in sides:
        x=s*271
        face(steel,x,2.66,189,481,150,3.1,12,1.6,iron)
        face(ink,x,3.05,191,411,98)
        strip(under,x-174,3.42,156,31,69,8,43,slope=12)
        face(band,x,4.17,91,434,9)
        strip(ink,x-227,4.42,70,60,10,6,77)
    badge(0,5.2,286,78,25)
    for s in sides:
        axis(x=587*s,y=-71.5,angle=-s*pi/2)
        face(ink,0,2.26,191,104,316,2.66,8,1.57)
        face(under,0,2.6,146,86,195)
        face(iron,0,2.99,141,67,150)
        strip(ink,-27,3.35,80,52,10,7,0,19,2)
        face(steel,0,2.64,301,75,54)
        strip(paint,-32,3.04,285,12,31,3,19,slope=9)
        face(band,0,3.16,230,81,11)
        warning(-33,3.47,226,62,5,8)
def tray():
    item(5)
    # Sliding utility doors for tram bays and extended market cases.
    # Same socket for inside, curbside and across the hall.
    grip_edge(-201,-17,106.5,7,24,paint)
    foil(ink,98,-17,106.69,102,10)
    foil(tint,109,-15,106.84,76,6)
    face(ink,0,1.44,47,452,66,1.71,6,1.08)
    face(iron,0,2.1,47,438,57,1.13,3,.96,steel)
    for s in sides:
        x=s*124
        face(ceramic if s<0 else under,x,2.97,47,180,47,1.27,4.5,.89,ink)
        strip(iron,x-74,3.33,30,19,31,7,21,slope=3)
        face(ink,x+7,3.66,49,148,10)
        face(steel,x+8,4.22,51,142,4)
        face(band,x+54*s,3.48,64,35,5)
    face(paint,0,3.3,46,62,52,1.72,5,1.16,ink)
    badge(0,4.21,51,50,20,tint)
    strip(ink,-19,3.66,30,6,7,4,10.3,slope=2.21)
    wear(-21,4.06,66,1.2,milk)
def bank():
    item(6)
    # Vaultable step below Z104. The untouched center carries the native lamps.
    grip_edge(-303,-26,104,7,25,paint)
    foil(steel,-92,-26,104.19,358,10)
    for j in range(7):foil(iron,-81+j*49,-24,104.34,34,6,3)
    face(ink,0,2.23,28,613,38,2.52,6,1.15)
    face(under,0,3.06,22,564,11,1.22,2,1.17)
    for s in sides:
        face(ceramic,s*168,2.84,35,237,11)
        strip(steel,s*168-104,3.14,30,29,8,5,43)
        face(iron,s*230,2.71,88,131,16,3.1,2.51,1.22)
        strip(sand,s*230-48,3.14,84,19,7,4,23)
    badge(0,3.21,33,69,19,paint,1)

def strut():
    item(7)
    # Coolant intercooler and umbilical nameplate between illuminated couplings.
    for angle,y in [(0,118.5),(-pi*.5,113.5)]:
        axis(angle=angle)
        face(iron,0,y+2.71,228,75,147,3.24,6.4,1.41,ink)
        face(rubber,0,y+3.13,238,58,108)
        if not angle:
            strip(steel,-24,y+3.65,204,48,6,8,0,10)
            strip(tint,-19,y+3.7,191,8,5,3,14,slope=1)
            badge(0,y+4,172,53,14,band)
        else:
            for s in sides:
                face(nickel,19*s,y+4.32,234,8,80,1.38,2,.64)
                face(band,19*s,y+4.64,255,6,24)
            face(ceramic,0,y+4.17,225,22,62,1.18,4,.86)
            strip(ink,-7,y+4.52,211,14,6,4,0,10)
            face(band,0,y+3.11,170,60,11)
            warning(-25,y+3.42,165,48,5,10)
def coil():
    item(8)
    # Protective commutator guard on both uprights. Insulating ceramic bus strips
    # intersect the existing steel cooling fins, never crossing the lamp bands.
    for s in sides:
        x=s*74
        face(iron,x,91.32,130,24,185,3.23,3,.98,ink)
        face(rubber,x,91.69,137,14,133)
        face(brass,x,92.98,140,10,117,1.48,2.1,.68,oxide)
        strip(band,x-4,93.34,88,8,6,5,0,24)
        screw(x,92.01,53,4,m=paint)
        screw(x,92.37,213,3.54,m=sand)
    for k in range(7):
        z=48+28*k
        face(iron,0,108.84,z,56,12,7.78,1.17,.76,ink)
        face(ceramic,0,109.17,z,46,7)
        strip(tint if k%2 else milk,-16,109.52,z-2,7,4,k%4+1,8)
def sled():
    item(9)
    axis(x=-30,y=79)
    # Narrow anchor, avoiding the random oblique crystals on this face.
    face(ink,24,2.78,48,88,76,3.21,7,1.4)
    face(iron,24,4.21,48,76,65,1.81,4,1.3,steel)
    face(band,24,4.56,69,64,13)
    warning(-5,4.89,63,53,5,12)
    face(rubber,24,4.74,45,65,18)
    strip(nickel,-7,5.13,39,5,12,7,9.1,slope=2)
    strip(tint,2,4.64,23,11,5,3,14)
    axis(y=79)
    face(ink,-141,2.57,52,23,85,2.91,4,1.03)
    latch(-141,4.36,52,18,57)
    axis(x=-156.5,y=54,angle=pi/2)
    face(ink,0,2.91,67,36,87,3.23,3.2,1.14)
    face(under,0,3.19,67,26,68)
    strip(iron,-9,3.5,42,17,6,6,0,9,2)
    face(band,0,3.44,103,28,5)
def desk():
    item(10)
    axis(y=68)
    face(ink,0,3.7,74,188,45,4.12,5,1.23,iron)
    face(ceramic,-33,4.88,75,108,36,1.47,4.2,.98,steel)
    face(rubber,-33,5.24,74,92,20)
    strip(under,-75,5.57,66,8,16,7,12,slope=3)
    badge(55,4.72,75,56,23,tint,1)
    for s in sides:
        face(iron,s*99,2.4,174,10,129,2.89,2.1,.74)
        strip(nickel,s*99-3,2.74,132,6,12,5,0,19)
    axis(x=109,angle=-pi/2)
    face(ink,0,2.37,68,111,34,2.7,5,1.02)
    face(paint,0,3.21,68,100,21,1.09,2,.62)
    strip(ceramic,-40,3.48,62,8,12,7,12,slope=4)
def build():
    models.clear()
    for f in (brake,cargo,drum,crate,conduit,tray,bank,strut,coil,sled,desk):f()
    assert tuple(models)==Parts
    return models
def tris(prims):
    for m,vertices,label in prims:
        for j in range(1,len(vertices)-1):
            yield m,(vertices[0],vertices[j+1],vertices[j])
def faces(prims):
    for m,v in tris(prims):
        yield tuple(bytes.fromhex(colors[m]))+tuple(c for p in v for c in p)
def export():
    OUT.mkdir(exist_ok=True,parents=True)
    for k,v in build().items():
        s=['%d %d %d '+ ' '.join(['%.3f']*9)]
        rows=[s[0]%line+'\n' for line in faces(v)]
        (OUT/('kerb_'+k+'.tri')).write_bytes(''.join(rows).encode('ascii'))
        print('%-11s%4d faces'% (k,len(rows)))
if __name__=='__main__':export()
