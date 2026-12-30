"""Cut four original side seals, each authored in receiver-local coordinates.

Run with --write to publish new meshes, or without switches to verify. The model
is defined on the X/Z face, with +Y outward. A negative Y is an embedded rivet
or socket wall and is scaled by the inset of the receiver instead of the radius.
"""
from pathlib import Path
from math import sin,cos,pi,hypot
import sys

ROOT=Path(__file__).resolve().parents[1]
CRESTS=['Hart','Crab','Drake','Chart']
LABELS=['Crownstone','Kiln Bloom','Tempest Tail','North Rose']
# Swatches mark shadow, hull coating, polished gold, wire, foil and a lit pin.
PIGMENT=['263040','246c80','d9a35e','f4e6c1','77b9ca','ff355c']
DARK,BODY,GILT,BRIGHT,FOIL,GEM=range(6)
OUT=[]
def band(n,r,turn=0,y=1,x0=0,z0=0):
    return [(x0+r*cos(turn+i*2*pi/n),z0+r*y*sin(turn+i*2*pi/n)) for i in range(n)]
def scaled(shape,k):
    cx=sum(p[0] for p in shape)/len(shape)
    cz=sum(p[1] for p in shape)/len(shape)
    return [(cx+k*(x-cx),cz+k*(z-cz)) for x,z in shape]
def orient(shape):
    if sum(a*d-b*c for (a,b),(c,d) in zip(shape,shape[1:]+shape[:1]))<0:return shape[::-1]
    return shape
def loop(at,face):
    return [(x,at,z) for x,z in face]
def wall(a,b,c):
    n=len(a)
    for i,v in enumerate(a):
        j=(i+1)%n
        OUT.extend([(c,v,a[j],b[j]),(c,v,b[j],b[i])])
def cap(a,c):
    OUT.extend((c,a[0],a[i],a[i+1]) for i in range(1,len(a)-1))
def block(shape,bottom,top,face,edge=DARK,bevel=.88,lip=None):
    # All polygons used for a solid are convex.
    s=orient(shape)
    h=top-min(.015,(top-bottom)*.45)
    a,b,c=loop(bottom,s),loop(h,s),loop(top,scaled(s,bevel))
    wall(a,b,edge)
    wall(b,c,face if lip is None else lip)
    cap(c,face)
    if bottom<0:cap(a[::-1],DARK)
def ring(n,r,t,face,h,y=1,turn=0,x0=0,z0=0):
    out=band(n,r,turn,y,x0,z0)
    inn=band(n,r-t,turn,y,x0,z0)
    arc=loop(h,out);inside=loop(h,inn)
    wall(loop(h-.023,out),arc,DARK)
    wall(arc,inside,face)
    wall(inside,loop(h-.023,inn),DARK)
def path(points,t,face,h):
    for (x,z),(v,w) in zip(points,points[1:]):
        dx,dz=v-x,w-z
        dist=hypot(dx,dz)
        a,b=t*dz/(dist*2),t*dx/(dist*2)
        block([(x+a,z-b),(v+a,w-b),(v-a,w+b),(x-a,z+b)],h-.031,h,face,face,.954)
def gem(x,z,r,n,h,c=GEM,ratio=1):
    a=band(n,r,pi/n,ratio,x,z)
    b=loop(h-.027,a);t=loop(h,scaled(a,.67))
    wall(loop(h-.049,a),b,DARK)
    wall(b,t,GILT);cap(t,c)
def base(style):
    if style==0:
        shape=[(-1.23,.03),(-.99,-.39),(0,-.874),(.99,-.39),(1.23,.03),(.76,.58),(0,.81),(-.76,.58)]
    elif style==1:
        shape=[(-1.21,-.3),(-.72,-.645),(-.38,-.791),(.38,-.791),(.72,-.645),(1.21,-.3),(1.21,.3),(.64,.72),(.31,.83),(-.31,.83),(-.64,.72),(-1.21,.3)]
    elif style==2:
        shape=[(-1.208,.154),(-.92,-.34),(-.38,-.74),(0,-.864),(.38,-.74),(.92,-.34),(1.208,.154),(.89,.57),(0,.77),(-.89,.57)]
    else:shape=band(16,1.21,pi/16,.715)
    block(shape,-1,.002,DARK,DARK,.957,GILT)
    block(scaled(shape,.966),-.016,.038,GILT,DARK,.948,BRIGHT)
    block(scaled(shape,.875),.014,.062,BODY,DARK,.945,GILT)
    for side in (-1,1):
        x=.996*side
        gem(x,0,.105,8,.073,BRIGHT)
        path([(x-.043,-.018),(x+.043,.018)],.022,DARK,.079)
        gem(side*.826,.22,.029,6,.085,FOIL)
        gem(side*.826,-.22,.029,6,.085,FOIL)

def hart():
    ring(18,.503,.031,GILT,.094,1.045)
    for s in (-1,1):
        def branch(points,t=.055,c=BRIGHT,high=.129):
            path([(s*x,z) for x,z in points],t,c,high)
        branch([(.028,-.537),(.2,-.22),(.135,.017),(.42,.25),(.503,.474)],.065)
        branch([(.369,.2),(.65,.22),(.744,.35)],.055,GILT)
        branch([(.47,.35),(.32,.435),(.282,.586)],.052,FOIL)
        branch([(.183,.071),(.223,.324),(.143,.532)],.05,FOIL)
        branch([(.152,-.244),(.43,-.136),(.61,.023)],.055,GILT)
        block([(s*.31,-.22),(s*.67,-.1),(s*.51,-.252),(s*.364,-.286)],.071,.104,BRIGHT,DARK)
        gem(.09*s,-.151,.041,6,.147)
    gem(0,.29,.096,4,.147,GEM,1.66)
    gem(0,-.316,.086,4,.14,FOIL,1.35)
    gem(0,-.647,.057,6,.088,BRIGHT)

def crab():
    ring(16,.452,.051,GILT,.097,1,pi/16)
    ring(14,.288,.024,BRIGHT,.104)
    for i in range(10):
        a=i*pi/5
        x,z=.363*cos(a),.363*sin(a)
        gem(x,z,.031,5,.114,FOIL if i%2 else GEM)
    for s in (-1,1):
        claw=[(.39,-.378),(.64,-.24),(.788,.033),(.578,.295),(.434,.346)]
        path([(s*x,z) for x,z in claw],.12,GILT,.157)
        path([(s*x,z) for x,z in claw[1:]],.043,GEM,.168)
        path([(s*.607,-.198),(s*.555,.012),(s*.488,.111)],.074,BRIGHT,.15)
        gem(.524*s,-.252,.104,8,.17,FOIL)
        gem(.266*s,.517,.055,6,.107)
        gem(.266*s,-.517,.055,6,.107)
    block(band(8,.228,pi/8),.068,.126,GILT,DARK,.81,BRIGHT)
    gem(0,0,.132,8,.158)
    for t in (-1,1):path([(-.213,.553*t),(.213,.553*t)],.048,FOIL,.095)

def drake():
    for side in (-1,1):
        for j in range(3):
            z=.368-.207*j
            x=.188+.019*j
            b=.79-j*.086
            block([(side*x,z-.21),(side*b,z-.076),(side*(b-.131),z+.079),(side*(x+.032),z-.011)],
                  .07,.116,FOIL if j%2 else BRIGHT,GILT,.91)
            path([(side*(x+.108),z-.093),(side*(b-.124),z-.025)],.031,GEM,.133)
        path([(side*.55,-.322),(side*.243,-.457),(0,-.667)],.048,GILT,.088)
        gem(.424*side,.42,.051,5,.098)
    for u,v in ((1,1),(-1,-1)):
        block([(-.224*u,-.049*v),(.064*u,.061*v),(.112*u,.539*v)],.107,.166,GILT,DARK,.88,BRIGHT)
    path([(.079,.498),(-.128,.004),(.128,.004),(-.079,-.498)],.052,GEM,.182)

def chart():
    ring(36,.598,.04,GILT,.091)
    ring(24,.525,.022,FOIL,.101)
    for j in range(8):
        a=pi*j/4
        r=.458 if j%2 else .68
        def p(x,z):return (x*cos(a)-z*sin(a),x*sin(a)+z*cos(a))
        block([p(.096,-.094),p(r,0),p(.096,0)],.088,.153,BRIGHT,DARK,.95)
        block([p(.096,0),p(r,0),p(.096,.094)],.086,.14,FOIL,GILT,.97)
        at=a+pi/8
        gem(.418*cos(at),.418*sin(at),.041,6,.108)
    gem(0,0,.156,12,.184,GEM)
    for s in (-1,1):gem(.761*s,0,.068,4,.11,FOIL)

def build(style):
    OUT.clear()
    base(style)
    [hart,crab,drake,chart][style]()
    records=[]
    for swatch,*face in OUT:
        rgb=bytes.fromhex(PIGMENT[swatch])
        coords=[str(round(v,3)) for p in face for v in p]
        records.append(' '.join([*map(str,rgb),*coords]))
    lines=('\n'.join(records)+'\n').encode('ascii')
    return lines
def check(style,raw):
    import numpy as np
    mesh=np.fromstring(raw,sep=' ').reshape(-1,12)
    assert np.isfinite(mesh).all()
    assert 515<=len(mesh)<=2400,(style,len(mesh))
    colors=mesh[:,:3].astype(int)@[65536,256,1]
    assert set(colors)=={int(col,16) for col in PIGMENT},style
    p=mesh[:,3:].reshape(-1,3,3)
    normals=np.cross(p[:,2]-p[:,0],p[:,1]-p[:,0])
    assert np.linalg.norm(normals,axis=1).min()>1.e-5
    assert np.abs(p[:,:,0]).max()<=1.245 and np.abs(p[:,:,2]).max()<=.887
    assert p[:,:,1].min()==-1 and p[:,:,1].max()<.2
    assert normals[colors==0xff355c,1].sum()>.02
    print(LABELS[style],len(mesh),'triangles, lamp area',round(normals[colors==0xff355c,1].sum()*.5,3))
if __name__=='__main__':
    for i,stem in enumerate(CRESTS):
        raw=build(i);check(i,raw)
        output=ROOT/'Content'/'Models'/('tideplate_'+stem.lower()+'.tri')
        if '--write' in sys.argv:output.write_bytes(raw)
        assert output.read_bytes()==raw,stem
    print('Tideplate seals PASS 4 stamps, all swatches, boundaries, orientation and geometry')
