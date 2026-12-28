"""Wall-mounted environment modules. X wall normal, Z up. One unit = one cm."""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians,hypot
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
names=('zenith','kiln','haven','arbour')
titles=('Zenith Exchange','Forge Union','Haven Institute','Arbour Quarter')
theme=(
    '101c31 203457 315883 5c8ab9 684452 bf8340 ffe6ac fffaff ffb84a',
    '231d23 423440 b14725 e97a36 713228 7f9aa8 e5dcc8 fffaff ffb84a',
    '102239 233e56 1d8092 51bccc 385975 83adc2 d8e7df fffaff ffb84a',
    '191832 403153 236357 549869 933859 cd9756 ffe1bc fffaff ffb84a')
glows=('ffcb72','ff8648','6dfbff','ff8eaa')
tags=('ink','deep','paint','edge','clay','metal','glint','lit','key')
def colors(i,preview=False):
    c=dict(zip(tags,theme[i].split()))
    if preview:c.update(lit=glows[i],key='eee6d1')
    return c
def themeof(name):return names.index(name.split('_')[1])
def filename(i,asset):return 'gall_'+names[i]+'_'+asset
def stage(i,asset):part(filename(i,asset))

# Shared polygon and winding conventions inherited from the Undertow export library.
low=False
def add(a,b):return tuple(i+j for i,j in zip(a,b))
def sub(a,b):return tuple(i-j for i,j in zip(a,b))
def mul(a,s):return tuple(i*s for i in a)
def dot(a,b):return sum(i*j for i,j in zip(a,b))
def unit(v):return mul(v,1/sqrt(dot(v,v)))
def cross(a,b):
    x,y,z=a;u,v,w=b
    return y*w-z*v,z*u-x*w,x*v-y*u
def rot(v,axis,t):
    a,b,c=v
    if axis==0:return a,b*cos(t)-c*sin(t),b*sin(t)+c*cos(t)
    if axis==1:return a*cos(t)+c*sin(t),b,c*cos(t)-a*sin(t)
    return a*cos(t)-b*sin(t),a*sin(t)+b*cos(t),c
X,Y,Z=(1,0,0),(0,1,0),(0,0,1)
sides=(-1,1)
models={}
def part(name,pivot=(0,0,0)):
    global current,offset,spin,basis
    current=models[name]=[]
    offset=pivot;spin=0;basis=0
def solid(label,mat,verts,faces):
    pts=[sub(rot(rot(p,0,spin),2,basis),offset) for p in verts]
    # Orient each closed primitive by signed volume. Caps and sides use matching edge winding.
    vol=sum(dot(pts[f[0]],cross(pts[f[i]],pts[f[i+1]])) for f in faces for i in range(1,len(f)-1))
    assert abs(vol)>1e-6,(label,mat,vol)
    current.append((label,mat,pts,faces if vol>0 else [f[::-1] for f in faces]))
def loft(label,mat,rings,closed=False):
    n=len(rings[0]);m=len(rings)
    assert all(len(r)==n for r in rings)
    faces=[]
    if not closed:faces=[tuple(reversed(range(n))),tuple(range(n*(m-1),m*n))]
    for k in range(m if closed else m-1):
        a,b=n*k,n*((k+1)%m)
        faces.extend((a+i,a+(i+1)%n,b+(i+1)%n,b+i) for i in range(n))
    solid(label,mat,[v for r in rings for v in r],faces)
def beam(mat,a,b,r,end=None,n=8,label='Strut',twist=0):
    d=unit(sub(b,a));u=unit(cross(d,Z if abs(d[2])<.9 else X));v=cross(d,u)
    def loop(p,r):
        return [add(p,add(mul(u,r*cos(k*tau/n+twist)),mul(v,r*sin(k*tau/n+twist)))) for k in range(n)]
    loft(label,mat,[loop(a,r),loop(b,r if end is None else end)])
def hub(mat,p,r,l,n=12,axis=X,label='Bearing'):
    d=mul(axis,l/2);beam(mat,sub(p,d),add(p,d),r,n=n,label=label)
def rim(mat,p,r,w,depth,n=20,axis=0,arc=(0,tau),label='Race'):
    sealed=arc==(0,tau)
    def v(a,t,rad):
        q=(t,rad*cos(a),rad*sin(a))
        return add(p,q if axis==0 else (q[1],q[0],q[2]) if axis==1 else (q[1],q[2],q[0]))
    loft(label,mat,[[v(arc[0]+(arc[1]-arc[0])*i/n,t,rad) for t,rad in
        [(-depth/2,r-w),(depth/2,r-w),(depth/2,r),(-depth/2,r)]] for i in range(n+int(not sealed))],sealed)
def plate(mat,x,depth,coords,label='Inlay',shrink=1):
    # Convex outlines in the YZ plane, cast with a slight draft towards the front.
    y0,z0=map(lambda a:sum(a)/len(a),zip(*coords))
    loft(label,mat,[[(x+dx,y0+(y-y0)*s,z0+(z-z0)*s) for y,z in coords] for dx,s in [(-depth/2,1),(depth/2,shrink)]])
def tris(prims):
    for label,m,verts,faces in prims:
        for face in faces:
            for j in range(1,len(face)-1):
                yield m,verts[face[0]],verts[face[j+1]],verts[face[j]]
def relief(prims):
    # Wall-facing castings. Remove buried backs, retain thick silhouette edges.
    # Thin decoration is printed onto the faces below it.
    for item in prims:
        dx=max(p[0] for p in item[2])-min(p[0] for p in item[2])
        for m,a,b,c in tris([item]):
            n=unit(cross(sub(c,a),sub(b,a)))
            if n[0]<-.97:continue
            if dx<=5.05 and n[0]<.01:continue
            yield m,a,b,c
def write():
    OUT.mkdir(exist_ok=True,parents=True)
    for key,prims in models.items():
        palette=colors(themeof(key))
        lines=[]
        for mat,a,b,c in relief(prims):
            color=' '.join(str(v) for v in bytes.fromhex(palette[mat]))
            coords=' '.join(f'{v:.3f}'.rstrip('0').rstrip('.') if abs(v)>=.0005 else '0' for v in a+b+c)
            lines.append(f'{color} {coords}\n')
        (OUT/(key+'.tri')).write_bytes(''.join(lines).encode('ascii'))
        print(key,len(lines),len(set(m for _,m,*_ in prims)))

def band(m,y,d,coords,title='Inset',shrink=1):
    x0,z0=map(lambda a:sum(a)/len(a),zip(*coords))
    loft(title,m,[[(x0+(x-x0)*s,k,z0+(z-z0)*s) for x,z in coords] for s,k in [(1,y-d/2),(shrink,y+d/2)]])
def box(m,x,y,z,l,w,h,title='Inset'):
    band(m,y,w,[(x-l/2,z-h/2),(x+l/2,z-h/2),(x+l/2,z+h/2),(x-l/2,z+h/2)],title)

def octo(u,v,w,h,r):
    a=w*.5;b=h*.5
    assert 0<r<min(a,b)
    return [(u+x,v+y) for x,y in [(-a+r,-b),(a-r,-b),(a,-b+r),(a,b-r),(a-r,b),(-a+r,b),(-a,b-r),(-a,-b+r)]]
def side(m,x,y,z,w,d,h,r=0,label='Casting'):
    if not r or low:box(m,x,y,z,w,d,h,label)
    else:band(m,y,d,octo(x,z,w,h,r),label)
def face(m,x,y,z,d,w,h,r=0,label='Cap'):
    if not r or low:box(m,x,y,z,d,w,h,label)
    else:plate(m,x,d,octo(y,z,w,h,r),label)
def deck(m,x,y,z,w,d,h,r,label='Insert'):
    if low:return box(m,x,y,z,w,d,h,label)
    loft(label,m,[[(a,b,z+i*h*.5) for a,b in octo(x,y,w,d,r)] for i in sides])

def line(mat,x,a,b,width,depth,label='Stripe'):
    u,v=b[0]-a[0],b[1]-a[1];d=hypot(u,v)
    n=(v*width/(2*d),-u*width/(2*d))
    plate(mat,x,depth,[add(a,n),add(b,n),sub(b,n),sub(a,n)],label)
def route(m,x,path,w,d):
    for a,b in zip(path,path[1:]):line(m,x,a,b,w,d,'Conduit')
def bolt(x,y,z,r=6):
    hub('metal',(x,y,z),r,2.7,6)
    box('ink',x+1.4,y,z,.7,r*.46,r*1.3)
def petal(m,x,y,z,a,length,r,d):
    def p(s,t):return (y+length*s*cos(a)-r*t*sin(a),z+length*s*sin(a)+r*t*cos(a))
    plate(m,x,d,[p(0,0),p(.3,-1),p(.71,-.81),p(1,0),p(.55,.98),p(.24,.79)],'Leaf',.85)
def pier(i):
    # 300 x 400 panel, face shell of 9 cm and appliques to 18.
    stage(i,'pier')
    face('deep',3,0,200,10,300,400,14,'Back')
    face('paint',7,0,202,5,285,364,15,'Case')
    box('ink',8.7,0,39,5,291,52)
    for s in sides:
        box('metal',9,141*s,204,6,11,351)
        box('edge',12,105*s,46,4,56,7)
    if i==0:
        # Celestial observatory glass backed by concentric orbital louvers.
        face('ink',9,0,214,4,224,310,21)
        face('deep',11,0,201,4,192,248,14)
        for j in range(3):
            rim('metal' if j!=1 else 'edge',(13,0,217),99-j*24,7,4,11,arc=(0,pi))
        for j in range(-3,4):
            a=pi*.5+j*.39
            line('glint',15,(0,217),(95*cos(a),217+95*sin(a)),4,3)
            y=27*j
            box('metal',13.72,y,145,3.1,4,144)
        hub('metal',(15.24,0,217),31,3,12)
        hub('lit',(16.7,0,217),21,1.6,12)
        for s in sides:
            for j in range(3):
                z=174+29*j
                box('glint' if j==0 else 'edge',12.38,s*(121-11*j),z,4.4,7,226)
            line('metal',14,(112*s,307),(39*s,379),11,4)
        plate('lit',14,4,[(-21,342),(0,313),(21,342),(0,384)])
        box('glint',15,0,207,4,216,7)
    if i==1:
        # Exposed switchgear and double-canted vents.
        for s in sides:
            face('ink',10,s*79,211,4,86,271,14)
            for j in range(7):
                z=102+34*j
                line('metal',13.23,(s*47,z),(s*112,z+17),18,5)
                line('edge',15.81,(s*44,z+5),(s*109,z+22),4,1.2)
            route('clay',12.9,[(s*131,82),(s*131,320),(s*83,373),(s*7,373)],10,5)
            for z in (101,190,289):box('glint',15,s*132,z,5,19,8)
        face('deep',12,0,186,4,65,268,15)
        face('lit',14,0,197,4,18,172,8)
        for z in (113,154,191,228,270):box('paint',15.4,0,z,4,48,8)
        for j in range(-3,4):line('glint',12.2,(-12+j*19,21),(4+j*19,53),10,3)
    if i==2:
        # Soft gasket and visible fluid level on emergency cylinders.
        face('glint',9,0,224,4,248,326,42)
        face('clay',10.82,0,225,5,220,307,47)
        for s in sides:
            y=s*54
            face('deep',13,y,227,3,93,262,23)
            face('paint',14.42,y,227,3,71,239,29)
            box('edge',16,y+s*12,229,2.6,8,187)
            for z in (147,300):
                box('glint',16,y,z,3,94,18)
                bolt(17,y,z)
            face('lit',16.11,y-11*s,227,2.6,11,84+32*s,4)
            for j in range(5):box('ink',16.98,y-11*s,192+j*17,2.41,17,3)
            bolt(12,s*95,102)
        box('glint',12.5,0,55,3,125,16)
    if i==3:
        # Trellised canopy and curling vine detail.
        face('ink',10,0,204,4,243,319,32)
        for s in sides:
            for j in range(5):
                line('deep',12.1,(s*105,63+43*j),(0,151+j*43),12,2.8)
            line('metal',13.76,(s*108,92),(s*108,315),8,3.4)
            route('clay',14,[(s*124,47),(s*124,318),(s*66,378),(s*9,378)],12,4)
            for j in range(4):
                y,z=4*s,74+j*54
                petal('edge' if (j+(s>0))%2 else 'paint',14.8,y,z,.65 if s>0 else pi-.65,105,22,3)
                line('glint',16.21,(y,z+2),(80*s,z+58),3,2.1)
            for k in range(3):hub('lit',(14.9,s*(25+27*k),334-10*k),8.4,6.3,7)
        box('metal',15.84,0,174,3,8,274)
        plate('lit',16,3,[(-13,313),(0,291),(13,313),(0,354)])
def crown(i):
    # Framed crown 600 x 100. Relief faces outward above head height.
    stage(i,'crown')
    box('deep',2,0,49,11,600,81)
    box('metal',9.1,0,17,9,597,11)
    box('paint',7,0,79,14,595,32)
    box('edge',14,0,88,6,599,9)
    for s in sides:
        if i==0:
            for j in range(4):
                y=s*(49+71*j)
                plate('metal',13,13,[(y-31,28),(y+31,28),(y+25,68),(y,91),(y-25,68)],'Crest',.81)
                plate('deep',19,3,[(y-23,38),(y+23,38),(y,73)])
                box('lit',19.5,y,31,4,41,5)
        if i==1:
            line('edge',11.38,(s*23,32),(s*289,32),11,8)
            for j in range(6):
                y=s*(35+43*j)
                line('ink',13,(y,17),(y+22*s,79),23,12)
                line('paint' if j%3 else 'glint',17,(y+9*s,39),(y+21*s,73),14,9)
            box('lit',19,s*148,77,4,195,7)
        if i==2:
            face('glint',12,s*147,51,18,271,73,26)
            face('clay',19,s*147,51,9,230,44,17)
            face('lit',22,s*147,51,6,175,17,7)
            for z in (38,63):bolt(22.9,246*s,z,5)
        if i==3:
            for j in range(4):
                y=s*(43+71*j)
                plate('clay' if j%2 else 'paint',13,11,[(y-32,82),(y-27,34),(y,10),(y+27,34),(y+32,82)],'Swag',.88)
                hub('metal',(19,y,38),11,4,7)
                hub('lit',(21,y,38),6,4,7)
            box('glint',17,s*152,84,6,286,9)
    face('ink',16,0,51,15,42,82,12)
    face('key',23,0,51,4,12,35,5)



def interior(i):
    # Optical installation above the low bench. No projecting furniture.
    # A 360x245 service panel with a 2.1 m sight-line datum.
    stage(i,'inside')
    face('deep',1.6,0,122,8,360,244,17)
    face('metal',6,-20,122,6,294,222,16)
    face('ink',9,-20,121,3,280,212,12)
    box('paint',8,156,126,8,31,204)
    for j in range(5):
        box('lit' if j==i else 'metal',12.3,157,92+j*25,3,20,11)
    for s in sides:
        bolt(10,105*s,18,5)
        bolt(10,105*s,222,5)
    if i==0:
        # Three nested altitude scales, traverse hand and punching tape.
        hub('deep',(11,-58,121),91,4,20)
        rim('metal',(13,-58,121),81,5,4,20)
        for a in range(12):
            angle=a*pi/6
            beam('glint',(15,-58+72*cos(angle),121+72*sin(angle)),(15,-58+81*cos(angle),121+81*sin(angle)),2.8,n=4)
        rim('edge',(14,-58,121),52,6,4,14,arc=(-2.7,1.4))
        line('lit',16,(-99,90),(-6,154),5,3)
        for j in range(3):
            y,z,r=[(-58,121,18),(-94,97,7),(-13,150,9)][j]
            hub('glint',(16,y,z),r,5,9)
        for j in range(7):
            y,z=71,44+j*24
            box('edge',11.8,y,z,4,67,12)
            width=(35,57,12,23,44,37,19)[j]
            box('lit',14,y-34+width*.5,z,1.8,width,8)
    if i==1:
        # A compressor manifold with two high return pipes and three transformers.
        for j in range(3):
            y=-94+75*j
            route('clay',11.2,[(y,132),(y,180+j*10),(y+24,201),(85,201)],8,5)
            face('paint',12.2,y,108,5,62,111,11)
            box('deep',14.8,y,99,2.1,50,48)
            for k in range(3):box('edge',16.1,y,84+k*14,2,37,5)
            hub('metal',(15,y,142),17,4,10)
            hub('lit',(17,y,142),9,2,8)
            line('glint',16.82,(y-11,127),(y+6,141),4,2)
            box('metal',11,y,41,4,17,40)
        box('clay',13.4,-29,38,5,221,16)
        line('glint',16,(-109,39),(-38,39),3,2)
        route('lit',15.12,[(13,180),(88,180),(100,168),(100,145)],4,3)
    if i==2:
        # Sealable medkit with removable vial rail and heartbeat trace.
        face('glint',11.91,-82,118,6.7,132,172,21)
        hub('paint',(14,-82,133),54,5,16)
        box('key',16.5,-82,133,1.5,65,19)
        box('key',16.69,-82,133,1.5,19,65)
        for j in range(3):box('deep',15.3,-107+25*j,58,2,14,10)
        for j in range(4):
            y=8+26*j
            face('metal',11.91,y,88,5,18,99,7)
            face('edge' if j==3 else 'lit',14.32,y,81,3,12,62,4)
            box('clay',14.8,y,128,2,21,13)
        route('key',12.1,[(-8,172),(18,172),(31,196),(43,154),(59,182),(65,172),(102,172)],4,4)
    if i==3:
        # Pollination cabinet with hanging harvest bags and a sapling.
        for j in range(3):
            y=-125+43*j
            box('clay',12,y,86,6,37,91)
            box('metal',15,y,114,2,26,13)
            line('glint',13.3,(y,124),(y-9,192),5,4)
            hub('lit',(16,y,81),9,4,6)
        box('edge',13,-78,199,5,145,13)
        for j in range(4):
            y,z=39,70+j*31
            for s in sides:
                petal('edge' if s>0 else 'paint',13.1,y,z,.59 if s>0 else pi-.59,66,17,4)
        face('clay',14.7,39,52,5,106,44,12)
        box('metal',15,39,130,3,6,118)
        box('glint',17.2,39,63,2,115,8)
def wing(i):
    # Outdoor service bay. Alternate the hand of each building using this 300 x 400 side panel.
    stage(i,'bay')
    face('deep',3,0,200,10,300,400,14)
    face('paint',8.1,0,260,5,279,252,16)
    face('ink',10.7,0,268,4,243,201,20)
    face('deep',12.2,0,273,4,224,175,17)
    for s in sides:
        route('metal',11.28,[(s*106,24),(s*131,49),(s*131,303)],5,5)
        for z in (103,216):box('edge',14,s*131,z,4.4,17,15)
    # Pictogram legible across the alley. Own a shape as well as a color.
    if i==0:
        for j in range(-2,3):
            h=(46,94,128,72,56)[j+2]
            box('metal',14.9,j*35,202+h*.5,3,25,h)
            box('lit',16.2,j*35,201+h,2,26,8)
        line('glint',16.4,(-82,283),(29,337),5,2)
    if i==1:
        for s in sides:route('glint',15.5,[(s*35,335),(s*75,275),(s*35,215)],24,4)
        for z in (256,299):box('lit',15,0,z,3,25,25)
    if i==2:
        box('key',14.66,0,273,3,141,37)
        box('key',15.07,0,273,3,37,141)
        for s in sides:box('edge',13.99,s*93,272,3,9,107)
    if i==3:
        for j in range(3):
            y=52*(j-1)
            face('clay',14.7,y,273,3.9,44,109,7)
            box('glint',17.11,y,302,2.5,23,8)
            box('metal',17.11,y,241,2.5,34,9)
        box('lit',15.3,0,207,3,177,9)
    for j in range(4):
        line('metal',9.7,(-89,36+23*j),(91,36+23*j),14,5)
        box('ink',12.05,0,33+23*j,2,161,4)
    box('glint',10.3,-66,135,5,121,13)
    box('lit',10.4,101,135,5,48,13)
def rail(i):
    # Glazed return above a firing lane and the lower footguard stay outside the shot corridor.
    stage(i,'rail')
    box('deep',2,0,37,8,600,74)
    box('metal',6,0,9,8,596,14)
    box('paint',7.6,0,48,6,576,51)
    for j in range(5):
        y=(j-2)*111
        face('ink',10,y,43,5,102,39,8)
        if i==0:line('edge',13,(y-38,30),(y+38,57),6,2)
        if i==1:line('metal',13,(y-21,57),(y+10,31),9,2)
        if i==2:box('glint',13,y,42,3,68,9)
        if i==3:petal('edge',13,y-38,51,-.18,75,11,3)
    box('lit',10.5,0,16.3,4,162,6)
def way(i):
    # Numbered exit key. 100 x 130 plaque. Differentiate thresholds by one or two lights.
    stage(i,'way')
    face('metal',2,0,65,9,100,130,9)
    face('ink',7,0,65,5,89,117,9)
    for k in range(i+1):box('lit',10,16*(k-i*.5),24,3,10,11)
    route('glint',10.5,[(-26,62),(0,94),(26,62)],12,4)
    box('key',11.1,0,65,3,11,61)
    for s in sides:box('edge',9,s*39,76,5,6,64)
def loftwindow(i):
    stage(i,'clerestory')
    box('ink',3,0,74,8,600,145)
    for j in range(4):
        y=-219+j*146
        face('deep',7.7,y,75,5,137,125,9)
        face('edge' if j==(3-i) else 'paint',10.3,y,83,3.3,119,87,11)
        line('metal',13.8,(y-29,41),(y-29,124),7,4)
        box('key' if j==(3-i) else 'clay',12.84,y,27,5.85,98,9)
    box('glint',12.2,0,132,4.4,594,8)
def build():
    models.clear()
    for i in range(4):
        pier(i);crown(i);wing(i);interior(i);rail(i);way(i);loftwindow(i)
if __name__=='__main__':build();write()

