"""Flight tool studies. All shapes are procedural, authored in cm."""
from pathlib import Path
from math import sin,cos,pi,tau,radians,sqrt
import sys
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/"Content/Models"
X,Y,Z=(1,0,0),(0,1,0),(0,0,1)
def add(a,b):return tuple(x+y for x,y in zip(a,b))
def sub(a,b):return tuple(x-y for x,y in zip(a,b))
def mul(a,t):return tuple(t*x for x in a)
def dot(a,b):return sum(x*y for x,y in zip(a,b))
def cross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def unit(a):return mul(a,1/sqrt(dot(a,a)))
def mix(a,b,t):return add(a,mul(sub(b,a),t))
def spin(p,r):
    x,y,z=p
    pitch,yaw,roll=r
    for j,q in enumerate((-roll,-pitch,yaw)):
        if not q:continue
        s,c=sin(radians(q)),cos(radians(q))
        if j==0:y,z=y*c-z*s,y*s+z*c
        elif j==1:z,x=z*c-x*s,z*s+x*c
        else:x,y=x*c-y*s,x*s+y*c
    return x,y,z
def start(name,mapper=lambda p:p):
    global active,transform
    active=library[name]=[]
    transform=mapper
def shape(title,material,rings):
    n,m=len(rings[0]),len(rings)
    assert all(len(q)==n for q in rings)
    faces=[tuple(range(n-1,-1,-1)),tuple(range(n*(m-1),n*m))]
    for j in range(m-1):
        for i in range(n):
            a,b=j*n+i,j*n+(i+1)%n
            faces.append((a,b,b+n,a+n))
    pts=[transform(v) for ring in rings for v in ring]
    vol=sum(dot(pts[f[0]],cross(pts[f[k]],pts[f[k+1]])) for f in faces for k in range(1,len(f)-1))
    assert abs(vol)>1e-7,title
    active.append((title,material,pts,[f if vol>0 else f[::-1] for f in faces]))
def rounded(y,z,w,h,b):
    w*=.5;h*=.5
    return [(y+u,z+v) for u,v in [(-w+b,-h),(w-b,-h),(w,-h+b),(w,h-b),(w-b,h),(-w+b,h),(-w,h-b),(-w,-h+b)]]
def panel(name,mat,p,u,v,w,h,thick,bevel=.18,draft=.9):
    u=unit(u);n=unit(cross(u,v));v=cross(n,u)
    ring=rounded(0,0,w,h,min(bevel,min(w,h)*.45)) if bevel else [(-w/2,-h/2),(w/2,-h/2),(w/2,h/2),(-w/2,h/2)]
    shape(name,mat,[[add(add(p,mul(n,t)),add(mul(u,i*s),mul(v,j*s))) for i,j in ring] for t,s in [(-thick/2,1),(thick/2,draft)]])
def beam(name,mat,a,b,ra,rb=None,n=7,twist=0):
    d=unit(sub(b,a));u=unit(cross(d,Z if abs(d[2])<.87 else X));v=cross(d,u)
    shape(name,mat,[[add(p,add(mul(u,r*cos(i*tau/n+twist)),mul(v,r*sin(i*tau/n+twist)))) for i in range(n)] for p,r in [(a,ra),(b,rb or ra)]])
def line(mat,a,b,r,n=5):beam('Piping',mat,a,b,r,None,n)
def dpad(name,mat,p,axis,normal,w,h,d,bevel=.14):
    panel(name,mat,p,axis,cross(normal,axis),w,h,d,bevel)
library={}
sides=(-1,1)
def begin(name,suffix):start(name+'_'+suffix)
def station(mat,rows,label='Extrusion'):
    shape(label,mat,[[(x,y,z) for y,z in rounded(y0,z0,dy,dz,ch)] for x,y0,z0,dy,dz,ch in rows])
def box(mat,x,y,z,w,h,d,b=0,rot=(0,0,0),label='Block'):
    def point(v):return add((x,y,z),spin(v,rot))
    if b==0:
        shape(label,mat,[[point((p,t,u)) for t,u in [(-h/2,-d/2),(h/2,-d/2),(h/2,d/2),(-h/2,d/2)]] for p in [-w/2,w/2]])
    else:
        b=min(w*.39,h*.39,d*.39,b)
        shape(label,mat,[[point((p,t,u)) for t,u in rounded(0,0,h-k,d-k,b*.75)] for p,k in [(-w/2,b),(-w/2+b,0),(w/2-b,0),(w/2,b)]])
def cap(poly):
    # Concave profiles must not use naive fan triangles on the nose casting.
    def determinant(a,b,c):
        x,y=poly[a];u,v=poly[b];g,h=poly[c]
        return (u-x)*(h-y)-(v-y)*(g-x)
    ring=list(range(len(poly)))
    sign=1 if sum(determinant(0,i-1,i)for i in ring[2:])>0 else -1
    def side(a,b,c):return sign*determinant(a,b,c)
    if all(side(i-2,i-1,i)>1e-6 for i in ring):return None
    result=[]
    while len(ring)>3:
        for j,c in enumerate(ring):
            a,b=ring[j-2],ring[j-1]
            if side(a,b,c)<1.e-6:continue
            if any(min(side(a,b,q),side(b,c,q),side(c,a,q))>=-1.e-6 for q in ring if q not in (a,b,c)):continue
            result.append((a,b,c));ring.remove(b);break
        else:raise ValueError(poly)
    assert side(*ring)>1.e-6
    return result+[tuple(ring)]
def extrusion(mat,verts,a,width,axis=1,draft=1,label='Casting'):
    x0,y0=[sum(v)/len(v) for v in zip(*verts)]
    def p(x,y,q,f):
        x=x0+(x-x0)*f;y=y0+(y-y0)*f
        return [(q,x,y),(x,q,y),(x,y,q)][axis]
    shape(label,mat,[[p(x,y,q,f) for x,y in verts] for q,f in [(a-width/2,1),(a+width/2,draft)]])
    fan=cap(verts)
    if fan:
        faces=active[-1][3]
        n=len(verts)
        triangles=[]
        for f,offset in zip(faces[:2],(0,n)):
            for q in fan:
                triangles.append(tuple(i+offset for i in (q if f[0]<f[1]else q[::-1])))
        faces[:2]=triangles
def tube(mat,p,r,len_,axis=0,n=12,label='Sleeve'):
    v=mul((X,Y,Z)[axis],len_*.5)
    beam(label,mat,sub(p,v),add(p,v),r,None,n)
def wire(mat,path,r=.14,n=6):
    for a,b in zip(path,path[1:]):beam('Conduit',mat,a,b,r,None,n)
def polar(p,r,t,depth=0,axis=0):
    s,c=sin(radians(t)),cos(radians(t))
    return add(p,((depth,r*c,r*s),(r*c,depth,r*s),(r*c,r*s,depth))[axis])
def arc(mat,p,outer,inside,length,n=16,axis=0,a=0,b=360,lip=0,label='Bearing'):
    # True openings. Only close the two ends on incomplete arcs.
    assert 0<inside<outer and lip<length/2
    closed=b-a==360
    lo,hi=-length/2,length/2
    profile=[(lo,inside),(lo,outer),(hi,outer),(hi,inside)]
    if lip:profile=[(lo,inside),(lo,outer-lip),(lo+lip,outer),(hi-lip,outer),(hi,outer-lip),(hi,inside)]
    m=len(profile)
    pts=[transform(polar(p,r,a+(b-a)*i/n,x,axis)) for i in range(n+int(not closed)) for x,r in profile]
    faces=[]
    for i in range(n):
        j=(i+1)%n if closed else i+1
        for k in range(m):
            t=(k+1)%m
            faces.append((i*m+k,j*m+k,j*m+t,i*m+t))
    if not closed:faces.extend([tuple(range(m)),tuple(reversed(range(n*m,(n+1)*m)))])
    vol=sum(dot(pts[f[0]],cross(pts[f[j]],pts[f[j+1]])) for f in faces for j in range(1,len(f)-1))
    assert abs(vol)>1e-7
    active.append((label,mat,pts,[f if vol>0 else f[::-1] for f in faces]))
def triangles(parts):
    for label,material,pts,polys in parts:
        for f in polys:
            for j in range(1,len(f)-1):yield material,pts[f[0]],pts[f[j]],pts[f[j+1]]


PAINT=[
    dict(zip('pibwrgcesl','101f2d 29445a 6b8691 fcf2d6 e33d24 f7b446 8b1b27 36b6ba a9d1cf ff355c'.split())),
    dict(zip('pibwrgcesl','0a1723 17344d 547b8a bee6d7 244ab0 e2ab4d 116064 17a99f 93a0bc ff355c'.split()))]
NAMES=[('hull','iris','spar_l','spar_r','fan_l','fan_r','cowl','chin'),('hull','spool','winch_l','winch_r','jaw_l','jaw_r','screw_l','screw_r','trim_l','trim_r')]
def name(k,j):return 'tandem_'+('finch_' if k==0 else 'cradle_')+NAMES[k][j]
def part(k,j,s=1):start(name(k,j),lambda p:(p[0],p[1]*s,p[2]))
def sections(title,m,records,n=12):
    shape(title,m,[[(x,y+ry*cos((j+.5)*tau/n),z+rz*sin((j+.5)*tau/n))for j in range(n)]for x,y,z,ry,rz in records])
def sweep(title,m,records):
    shape(title,m,[[(x0+x,y,z0+z) for x,z in rounded(0,0,w,h,bevel)]for x0,y,z0,w,h,bevel in records])
def planar(m,path,z,h=.6,b=.94):extrusion(m,path,z,h,2,b,'Livery')
def flank(m,path,y,h,b=.94):extrusion(m,path,y,h,1,b,'Side casing')
def nose(m,path,x,h,b=.94):extrusion(m,path,x,h,0,b,'Bow')
def bolt(p,r=.82,axis=0,side=1):
    n=(X,Y,Z)[axis]
    tube('p',p,r,.36,axis,8)
    tube('g',add(p,mul(n,side*.23)),r*.61,.33,axis,6)
def chevron(x,y,z,w,d,mat='l',axis=0,sign=1):
    for s in sides:
        if not axis:nose(mat,[(y,z),(y+w*s,z+w*.5),(y+w*s,z+w*.5+d),(y,z+d)],x,.55)
        else:planar(mat,[(x,y),(x-w*.5*sign,y+w*s),(x+sign*(d-w*.5),y+w*s),(x+sign*d,y)],z,.54)
def hub(p,axis=1,r=3,side=1):
    for a,slot,s in [('i',0,1),('g',.5,.86),('p',1,.66),('l',1.41,.42)]:
        tube(a,add(p,mul((X,Y,Z)[axis],slot*side)),s*r,.72,axis,10)
def nextwing(s):return 0 if s<0 else 1
def finch():
    # Slender airframe, stretched neck containing a gimbal. Three color-coded exhausts.
    part(0,0)
    sections('Ceramic body','p',[(-37,0,1,4,4),(-25,0,1,10,8),(-7,0,-.4,13,13),(9,0,-1,13.6,14.1),(22,0,0,11.8,12),(25,0,0,10,10)])
    sections('Breastplate','w',[(-31,0,-2,4,5),(-15,0,-3,10,8),(0,0,-4.5,13,10.8),(12,0,-4,13,11.3),(20,0,-3,10,10)])
    sections('Dorsal red laminate','r',[(-34,0,4,4,3),(-23,0,5,9,6),(-4,0,6,13,9),(9,0,5,13.5,9.6),(20,0,5,10.1,6.5),(24.72,0,3,5,3)])
    station('c',[(-32,0,6,1,2,.3),(-17,0,11,6,3,.55),(-7,0,13.5,5,3.8,.64),(13,0,12,2,2.5,.41)],'Serrated crest')
    flank('w',[(-25,11),(-16,19),(-7,17),(-3,13),(-12,12)],0,2.2)
    flank('r',[(-20,15),(-15,20),(-7,17),(-12,16)],0,2.42)
    for j in range(4):box('i',-9+j*3.1,0,14.83,.98,5.1,1.15,rot=(-3,0,0))
    # Ceramic mail bands, small washout ports and a split herringbone on the breast.
    station('c',[(-21,0,5,19.4,9.1,3),(-17.5,0,5,20.6,11.4,4.1)],'Aft yoke')
    for s in sides:
        line('g',(-20,5*s,10),(-11,8.5*s,11),.7)
        line('w',(-18,5*s,-10.5),(-3,7*s,-14),1.71)
        line('g',(-3,7*s,-14),(9,6*s,-14.5),.97)
        for j in range(3):
            panel('Gills','c',(-6+j*4,8.4*s,11.91),X,(0,s,-.63),2.77,6.4,.72,.46)
            panel('Vent','p',(-6+j*4,8.64*s,12.25),X,(0,s,-.63),1.42,5,.56,.31)
        # Nonreflective registration plaque and externally countersunk rivets.
        panel('Plate','w',(8.5,7*s,12.47),X,(0,s,-.58),6.6,7.78,.88,1.03)
        panel('Rune','c',(8.7,7.24*s,12.98),X,(0,s,-.58),1.59,5.91,.68,.25)
        bolt((-12.6,5.47*s,12.49),1.18,2)
    chevron(7,0,-14.77,5,2.4,'c',2,-1)
    station('g',[(17,0,10,1,2.1,.36),(19,0,11,7,2.4,.35),(22,0,9,3,1,.32)],'Forehead inlay')
    for j in range(2):
        # Sloped red registration stripes over the wing root.
        for s in sides:line('c',(-9+j*2,4.7*s,14.12),(-8+j*2,7*s,12.72),.49)
    # Tail fork with visible root reinforcement, pale chevron against the dark exhaust.
    tube('i',(-32.11,0,0),7,10,n=12)
    arc('g',(-37,0,0),6.6,5.1,2.6,12,lip=.5)
    tube('e',(-36.9,0,0),5.1,1.08)
    tube('l',(-37.54,0,0),3.88,.6)
    for s in sides:
        # Cheek fairings and side optics looking past the tool.
        flank('r',[(1,-3),(7,-10),(17,-7),(24,.8),(23,6),(10,9)],11.85*s,5.5)
        flank('w',[(6,-3),(13,-7),(21,-4),(24,1),(14,3)],14.44*s,1.7)
        flank('p',[(12,2),(19,-1),(24,1),(24,5),(13,6)],14.74*s,2.12)
        tube('g',(20,s*15.8,2.4),3,.92,1,10)
        tube('p',(20,s*16.4,2.4),2.4,.49,1,10)
        tube('l',(20.5,s*16.7,2.4),1.44,.51,1,10)
        box('p',13,12.85*s,-7,6,1,1.7,rot=(19,0,0))
        for j in range(3):box('g',8+1.45*j,14.7*s,1,.72,.5,4,rot=(-27,0,0))
        bolt((13.2,15.42*s,-3),1,1,s)
        # Wing shoulder knuckle.
        tube('i',(-2,12*s,3),6,10,1,10)
        tube('g',(-2,15*s,3),6.2,2.5,1,10)
        # Steering exhausts
        tube('i',(-19,9*s,-1),4.3,12,n=10)
        tube('c',(-24,9*s,-1),4.6,5,n=10)
        tube('g',(-26.16,9*s,-1),4.8,1,n=10)
        tube('p',(-27,9*s,-1),4.1,1.4,n=10)
        tube('l',(-27.75,9*s,-1),2.7,.55,n=10)
        beam('Feather spine','c',(-23,6*s,1),(-53,19*s,-4),3,1.21,7)
        def tail(m,q,z,h):planar(m,[(x,s*y)for x,y in q],z,h)
        tail('r',[(-22,5),(-24,12),(-49,21),(-57,20),(-36,7)],-1,3.9)
        tail('w',[(-41,11),(-47,20),(-56,20),(-55,18)],1,1)
        tail('p',[(-27,8),(-29,11),(-45,17),(-39,12)],1,1.3)
        tail('l',[(-29,8),(-31,10),(-42,15),(-38,12)],1.85,.68)
        line('g',(-28,8*s,-2.9),(-48,18*s,-3.5),.61,5)
    # The central socket is dark to frame the small gold eye.
    arc('i',(23,0,0),11.7,7.68,6.5,16,lip=1)
    arc('g',(25,0,0),10.8,8.55,3.7,16)
    for s in sides:
        tube('i',(21,0,10*s),3.5,17,1,10)
        hub((21,9,10*s),1,2.8)
        hub((21,-9,10*s),1,2.8,-1)
    for y in (-1,1):
        box('w',-32,4.6*y,7.74,4.6,1.77,1.76,rot=(16,0,0))
    # Underslung status plinth hung above the mounting ring.
    for s in sides:
        line('g',(10,s*9.1,-10.64),(16,s*6.41,-10.8),1.07)
        plate_y=11.74*s
        panel('Identify','p',(9,plate_y,-8),X,Z,6.1,2.45,2.07,.31)
        panel('Strobe','l',(9,plate_y+s*1.06,-8),X,Z,4.56,.97,1.37,.31)
    part(0,1)
    # Precision optical barrel. Tip at local X=2.7.
    tube('p',(-10,0,0),6.4,20,n=14)
    for j in range(3):arc('b',(-4.5-3*j,0,0),7,6.2,.9,12)
    arc('g',(-2,0,0),7.4,5.7,3.4,16,lip=.6)
    arc('r',(-.38,0,0),6.5,5.17,1.7,16)
    arc('p',(.27,0,0),5.42,4.71,1,16)
    arc('e',(.67,0,0),4.76,3.1,.9,14)
    sections('Focusing gem','l',[(.3,0,0,3.8,3.8),(1.25,0,0,4.16,4.16),(2.25,0,0,2.65,2.65),(2.58,0,0,1,1)],14)
    for a in range(0,360,90):
        line('g',polar((-13,0,0),6.52,a),polar((-4,0,0),6.52,a),.62)
    tube('e',(2.47,0,0),1.97,.34,n=12)
    tube('p',(2.615,0,0),1.61,.155,n=12)
    tube('w',(2.635,0,0),.63,.13,n=8)
    for a in range(0,360,60):box('w',*polar((.49,0,0),5.93,a),.5,.87,.67,rot=(0,0,-a))
    for s in sides:
        # Two nested, different-length beak castings, local pivots at +21 X, ÃƒÆ’Ã†â€™Ãƒâ€ Ã¢â‚¬â„¢ÃƒÆ’Ã¢â‚¬Â ÃƒÂ¢Ã¢â€šÂ¬Ã¢â€žÂ¢ÃƒÆ’Ã†â€™Ãƒâ€šÃ‚Â¢ÃƒÆ’Ã‚Â¢ÃƒÂ¢Ã¢â€šÂ¬Ã…Â¡Ãƒâ€šÃ‚Â¬ÃƒÆ’Ã¢â‚¬Â¦Ãƒâ€šÃ‚Â¡ÃƒÆ’Ã†â€™Ãƒâ€ Ã¢â‚¬â„¢ÃƒÆ’Ã‚Â¢ÃƒÂ¢Ã¢â‚¬Å¡Ã‚Â¬Ãƒâ€¦Ã‚Â¡ÃƒÆ’Ã†â€™ÃƒÂ¢Ã¢â€šÂ¬Ã…Â¡ÃƒÆ’Ã¢â‚¬Å¡Ãƒâ€šÃ‚Â±10 Z.
        start(name(0,6 if s>0 else 7),lambda p:(p[0],p[1],s*p[2]))
        x=20 if s>0 else 16
        station('c',[(0,0,.25,13,5,1.5),(6,0,1.93,19,6,2),(13,0,.94,13.7,4.1,1.5),(x,0,-1.12,4,2.4,.72)],'Optical shutter')
        station('w' if s>0 else 'r',[(2,0,2.6,15,3,1),(7,0,3.64,18,5,1.8),(x-2,0,1.61,8,3.7,1.1),(x+1,0,-.72,2.4,1.95,.52)])
        station('g',[(5,0,5.97,4,1,.28),(9,0,5.62,4,1,.25),(x-.5,0,.16,1,1,.2)])
        for j in range(2):
            panel('Visor lip','i',(11.56+j*1.88,0,4.94-j*.65),Y,(1,0,-.39),8.91-j*1.4,1,1.3,.29)
        for side in sides:
            line('g',(5,7.2*side,4.67),(11,6.42*side,3.92),.85)
            line('i',(2,5*side,1.4),(x-1,2*side,-1.4),.82,6)
            line('l',(6,6*side,1.5),(x-1.9,2*side,-.15),.52,6)
            tube('g',(.4,6.92*side,.41),2.1,2.5,1,8)
    for s in sides:pinion(s)
def pinion(s):
    # Spar frame oriented toward Y+. The opposite side is mirrored at export.
    part(0,2+nextwing(s),s)
    sweep('Knuckle shells','c',[(0,-3,0,13,9,2),(0,4,2.5,22,10,2.5),(-1,14,5,19,9,2),(-4,22,4,14,6,2)])
    sweep('Wing jacket','r',[(1,-2,3,12,6,1.6),(1,5,6,20,7,1.5),(-2,15,8,18,6,2),(-4,22.19,6,14,4,1.2)])
    sweep('Sleeve','w',[(.6,8,6,20,9,1.3),(-.4,12,7,20,8.86,1.3)])
    # Distinct port and starboard bands and external inspection panels.
    panel('Stripe','g',(-.77,13.48,10.61),X,Y,16,1.52,1,.49)
    panel('Lock','p',(.4,4.62,9.83),X,Y,11.8,5.55,1.24,1.16)
    for j in range(3):
        box('g' if j!=0 else 'e',-2.76+3.14*j,4.7,10.55,1.72,3.84,.65,rot=(0,-18,0))
    panel('Spar','c',(-2.51,17,10.19),X,(0,1,-.41),10,5,1.23,.76)
    for j in (-1,1):
        bolt((-2.53+j*3.4,17,10.88),1.05,2)
    tube('p',(10,5.1,4.44),1.8,2.66,n=8)
    tube('w',(11.5,5.1,4.44),1.36,.73,n=8)
    for j in range(3):
        panel('Louvers','i',(10.74,j*1.72+1.8,.8),(-.3,1,.32),Z,1,3.2,1,.15)
    # Slotted front edge, trailing fin and paired hinge rods.
    for x in (-7,2):line('i',(x,-2,.5),(x-5,24,3.5),1.82,7)
    line('g',(4,2,4),(0,19,8),1.04)
    line('l',(10.5,4,4.5),(6.5,15,7),1.15)
    beam('Counterweight','i',(-6,2,0),(-24,11,0),3,1.48,6)
    planar('w',[(-6,3),(-7,13),(-27,17),(-22,10)],1.5,2.6)
    planar('r',[(-12,6),(-15,13),(-25,16),(-22,11)],3,.5)
    tube('i',(-4,22,4),4.42,15,n=10)
    hub((3.3,22,4),0,4)
    part(0,4+nextwing(s),s)
    tube('b',(-1,0,0),4.65,6,n=10)
    arc('g',(-3.45,0,0),4.97,4.11,1.5,10)
    sweep('Pinion','i',[(0,-2,0,8,4,1),(-5,7,0,17,4,1),(-14,12,0,16,2.4,1)])
    for j in range(4):
        # Individual quills fan out from a pin at the elbow.
        a=-1-4.3*j;b=25-7.9*j;c=-6-7.8*j;end=-17-6.7*j
        h=1.8-.65*j
        beam('Quill','i',(a,3,h),(end+2,b,h-1),1.64,.66,6)
        path=[(a+2.7,1+j*1.55),(a+4,6+j*1.1),(c,b+5),(end,b+8),(end-4,b+6.5),(c-7,b-1)]
        # Recessed leading edge and enamel cap.
        planar('r' if j!=1 else 'w',path,h,2.3,.83)
        line('g' if j%2 else 'w',(a,3+j*1.23,h+1.11),(c,b+4,h+1.1),.6)
        tip=[(c-1,b+5.4),(end,b+8),(end-4,b+6.5),(end+1,b+3.2)]
        planar('w' if j!=1 else 'r',tip,h+1.03,.57)
        line('l',(end-2.8,b+6.35,h+1.34),(end+1,b+6.77,h+1.46),.6)
        bolt((c,b+2.9,h+1.15),.93,2)
        line('i',(c-4,b+3.19,h+1.31),(c-2.55,b+1.63,h+1.31),.47)
        line('g',(c-2.55,b+1.63,h+1.31),(c,b+1.86,h+1.31),.47)
        beam('Tick','i',(c-5,b+3.04,h+1.19),(c-6,b+1.43,h+1.19),.34,.34,5)
        line('s',(end+1,b+6.7,h-1.05),(c,b+3.3,h-1.05),.55)
    hub((.12,.34,4.42),2,2.82)

def cradle():
    part(1,0)
    # Flood-resistant deck, an inverted hull with inspection windows below.
    station('p',[(-35,0,5,19,7,2),(-26,0,3,36,13,3),(-7,0,0,48,23,5),(15,0,0,45,23,5),(29,0,3,29,15,5)])
    station('r',[(-33,0,8,18,5,2),(-22,0,8,32,11,3),(1,0,9,41,14,3),(20,0,7,39,11,3),(30,0,6,22,6,2)],'Saddle')
    station('e',[(-31,0,11,13,3,1),(-14,0,15,20,6,2),(5,0,16,25,5,1.4),(18,0,13,19,4,1.8),(26,0,10,8,2.6,.95)],'Dorsal scute')
    station('g',[(-28,0,12,1,1,.3),(-8,0,18.2,3,2,.6),(6,0,18,3,2,.5),(21,0,12,1,1,.3)])
    panel('Inspection','i',(-4,0,19),X,Y,15,14,1.8,2.5)
    arc('g',(-4,0,20),6.38,5.28,1.48,12,2)
    # The twin pillar sign identifies an engineer from above and below.
    for s in sides:box('w',-4,s*1.8,20.27,6.7,1.96,1.15)
    station('c',[(-28,0,0,12,5,1),(-11,0,-7,27,16,4),(13,0,-8,28,15,4),(22,0,-7,20,8,2)])
    box('i',-13,0,-13,19,18,5.5,1.6)
    for j in range(4):box('g',-19+3.7*j,0,-16,1.8,14,.77)
    # Perspective-correct paired navigation lamps. Permanent dark brow preserves contrast.
    station('g',[(22,0,4,36,10,2),(28,0,4,33,11,3),(31,0,4,27,10,3)])
    station('p',[(26,0,3,39,9,3),(31,0,3,36,9,2),(34,0,3,29,7.56,2)],'Faceplate')
    station('e',[(18,0,9,39,3,1),(29,0,9,34,4,1),(34,0,8,27,2,.81)])
    for s in sides:
        nose('l',[(s*3,3),(s*11,1.1),(s*14,2.7),(s*12.4,5.13),(s*4,5.7)],34,.91)
        tube('b',(32,15*s,3),2.76,2,n=10)
        bolt((33.24,15*s,3),1.58)
        line('w',(27,12*s,10.74),(32,10*s,9.08),.68)
    # Salvage tally and heat sink on top of the bow. The central light carries II.
    panel('Log','p',(13,0,16.98),(1,0,-.227),Y,10.25,11.5,1.34,1.3)
    for j in range(3):panel('Fins','g',(10.31+j*2.59,0,18.28-j*.60),(1,0,-.24),Y,1.45,8.84,1.02,.28)
    for s in sides:
        panel('Inspection','g',(-13,13.5*s,14.56),(1,0,.09),(0,s,-.37),14,5.5,2.2,.8)
        for j in range(4):panel('Gills','i',(-17.2+j*2.74,13.98*s,15.44+j*.228),(1,0,.09),(0,s,-.37),1.29,3.86,.63,.21)
        panel('Slope','w',(6,14.82*s,15.35),(1,0,-.112),(0,s,-.39),16,5.5,2.77,.65)
        bolt((6,15.36*s,16.89),1.54,2)
        line('g',(22,9*s,12.21),(30,10.4*s,10.53),.61,6)
        box('g',34.1,s*1.1,3.8,.71,.95,4.54)
        tube('g',(22.73,s*22,3),3.61,11,n=10)
        tube('i',(28.53,s*22,3),2.64,1,n=10)
        tube('l',(29,s*22,3),1.38,.62,n=8)
        # Inset ID plates occupy the exposed shoulder shell above the claw hinges.
        panel('Counterbore','i',(28.4,19.1*s,7),Y,Z,6.4,3.29,1.8,.45)
        for u in (-1,1):box('w',29.33,s*(19.13+u*1.12),7,.51,1.17,2)
    # Forward spindle nested in the prow, tipped with a polished four-jaw ferrule.
    tube('p',(15,0,-9),8.64,16,n=16)
    arc('g',(22,0,-9),9.8,7.2,4,16,lip=.71)
    arc('i',(20.5,0,-9),10.2,9,2.25,14)
    for a in range(0,360,45):
        box('s',*polar((24.15,0,-9),8.3,a),.62,.97,1.71,rot=(0,0,-a))
    for s in sides:
        # Double stabilizing tail, narrow stripe light angled to be readable from the rear.
        beam('Tail','i',(-13,5*s,4),(-47,9*s,13),3,1.7,7)
        beam('Extension','g',(-34,7.5*s,10),(-52,11*s,15),1.37,.78,7)
        flank('e',[(-24,11),(-30,18),(-47,25),(-42,13)],8*s,3)
        flank('g',[(-31,18),(-46,25),(-47,23),(-34,17)],8*s,3.45)
        tube('l',(-51,11*s,15),1.27,4,n=8)
        p=(-2,37*s,2)
        # The shroud has sacrificial brass intake ribs and ceramic fleet stripes.
        arc('c',p,19.45,18.21,7.13,7,2,-27,28,.65)
        for a in (-20,-10,0,10,20):
            box('g',*polar(p,19.4,a,0,2),1.56,1.44,7.66,rot=(0,a,0))
        for a in (33,42,47):
            arc('w',p,19.14,17.8,8.8,2,2,a*s,a*s+3)
        for a in (0,120,240):
            box('g',*polar(p,14.72,a,-5.43,2),4,1.38,1.64,rot=(0,a,0))
            tube('p',polar(p,14.75,a,-6.34,2),1.49,1.4,2,8)
            tube('l',polar(p,14.75,a,-7.14,2),.86,.75,2,8)
        # Bridged shrouds and shoulder armor. The two rotors spin visibly through their bores.
        p=(-2,37*s,2)
        arc('i',p,18,12.6,9,18,2,lip=1.45)
        arc('r',add(p,(0,0,2)),18.8,16.5,6,18,2,lip=.84)
        arc('g',add(p,(0,0,5)),17.2,14.4,2.25,18,2)
        arc('e',add(p,(0,0,5.8)),14.5,12.5,1.5,18,2)
        arc('g',add(p,(0,0,-4.75)),16,13,1.5,18,2)
        for a in (0,60,120,180,240,300):
            bolt(polar(p,15.75,a,6.28,2),1.04,2)
        # Cantilevered service bridge
        line('b',(15,13*s,1),(21,35*s,2),4,7)
        line('i',(-20,11*s,-1),(-22,41*s,2),5,7)
        beam('Nozzle','e',(-16,29*s,1),(-31,29*s,0),6,4,8)
        tube('g',(-30,29*s,0),5,2.7,n=10)
        tube('p',(-31.9,29*s,0),4.75,2,n=10)
        tube('l',(-33.2,29*s,0),3.6,1.15,n=10)
        # Raised, terraced shoulders
        path=[(6,17),(12,13),(24,12),(29,21),(26,31),(19,41),(12,40)]
        path=path[:5]+[(19,41),(16,37),(13,25)]
        planar('r',[(x,y*s)for x,y in path],6,8)
        planar('w',[(x,y*s)for x,y in [(22,16),(26,16),(28,21),(24,30),(17,39),(17,30)]],10.08,1.24)
        planar('g',[(x,y*s)for x,y in [(18,18),(21,17),(20,26),(17,33),(16,30)]],10.1,1.35)
        for j in range(3):
            box('p',11+j*1.7,s*(17.6+j*3.38),10.2,5,1.68,1.19,rot=(0,-s*24,0))
        # Arm pivots are load-bearing, independent of the impeller.
        line('i',(9,15*s,-3),(17,25*s,-10),4,7)
        line('g',(16,14*s,-2),(14,26*s,-10),2,7)
        tube('i',(16,24*s,-10),5.41,11,1,10)
        hub((16,29.7*s,-10),1,4.87,s)
        line('i',(-3,52*s,2),(-1,57*s,2),3.2,7)
        # Static center axis under the rotating foils.
        line('b',(-2,21*s,-1),(-2,53*s,-1),1.34,6)
    part(1,1)
    # Exposed send-and-return lead screw flutes.
    for a in range(0,360,90):
        for u in range(3):
            beam('Helix','s',polar((-13+u*3,0,0),6.06,a+u*30),polar((-10+u*3,0,0),6.06,a+(u+1)*30),.42,None,5)
    tube('i',(-10,0,0),5.81,22,n=12)
    for i in range(4):tube('g',(-5-i*3.15,0,0),6.6,1.43,n=12)
    tube('e',(-.86,0,0),6.33,5.3,n=14)
    arc('g',(1.1,0,0),6.95,5.4,2,14)
    tube('p',(1.6,0,0),5.2,2,n=12)
    for a in range(0,360,90):
        box('w',*polar((2,0,0),4.5,a),2.64,3.01,2.82,rot=(0,0,-a))
    tube('l',(2.8,0,0),3.14,1.62,n=12)
    tube('w',(3.67,0,0),1.35,.51,n=8)
    for s in sides:claw(s)
def claw(s):
    i=nextwing(s)
    part(1,2+i,s)
    tube('b',(0,0,0),4.46,8,1,10)
    station('i',[(0,0,0,6,6,2),(10,0,1,8.3,9,2),(22,0,1,6.2,6,1.4)],'Towarm')
    station('e',[(3,0,2,7.2,6,2),(9,0,3,9,8,2),(17,0,1,7,7,2)])
    box('g',10,0,1.96,2.8,9.8,10.12,.62)
    line('s',(2,0,-2),(17,0,-3),1.8,7)
    line('p',(6,4.1,2),(17,3.4,1),1.39,7)
    line('l',(7,5.16,2),(16,4.44,1),.74,6)
    # Fluid line visibly ties the jaw bearing to the rotating winch.
    wire('c',[(6,-3.2,4),(8,-5,3),(14,-5.1,1),(20,-3.3,0)],.83)
    tube('g',(12,0,-1),2.76,7,0,6)
    for z in (-1,1):
        panel('Lock stripe','p',(9.92+z*.67,5.01,2),X,(.35,0,1),.77,6.2,.48,.13)
    tube('p',(21,0,0),5,9,1,10)
    hub((21,4.7,0),1,4.25)
    flank('i',[(20,1),(33,2),(36,7),(28,7),(19,4)],0,5)
    flank('g',[(27,7),(36,6),(34,9),(27,9)],0,5.75)
    flank('w',[(32,3),(36,1),(37,5),(35,6)],0,5.45)
    for j in range(2):bolt((23+j*4,2.5,4.13),1.04,1)
    flank('e',[(22,2.5),(32,3.8),(33,5.8),(27,6.6),(22,5)],2.67,.54)
    for j in range(3):box('p',33+j*1.22,0,2.13,.44,5.78,1.13,rot=(-6,0,0))
    part(1,4+i,s)
    tube('g',(0,0,0),4.1,7,1,10)
    flank('g',[(-2,0),(1,-5),(11,-9),(18,-6),(15,-3),(7,-3)],0,5.8)
    flank('i',[(3,-2),(9,-4),(15,-4),(12,-6),(7,-5)],0,6.17)
    flank('w',[(11,-5),(18,-1),(19,-4),(17,-7)],0,5.1)
    for j in range(3):
        box('p',14.17+j*1.41,0,-3.7+.82*j,.76,5.34,1.84,rot=(19,0,0))
    bolt((10.6,3.1,-5.8),1.12,1)
    box('l',12,0,-7,5,6.67,1.68,rot=(5,0,0))
    for j in range(3):box('p',5+j*1.5,3.29,-3.17-j*.58,.6,.62,2.04,rot=(26,0,0))
    part(1,6+i,s)
    tube('i',(0,0,0),4,5,2,10)
    tube('g',(0,0,2),3.25,2,2,10)
    tube('l',(0,0,3.26),1.92,.95,2,10)
    for j in range(6):
        p=polar((0,0,0),7.35,60*j,0,2)
        box('b',*p,8.91,3.3,1.28,rot=(9,60*j+17,0))
        box('e',p[0],p[1],p[2]+.78,7.2,2.75,.64,rot=(9,60*j+17,0))
    part(1,8+i,s)
    tube('i',(0,0,0),3.55,10,n=10)
    sweep('Manta ray','e',[(0,-1,0,15,6,1.5),(-2,6,2,29,8,2),(-7,10,3,31,6,1.5),(-18,13.45,6,13,3,1.23)])
    sweep('Tip armor','r',[(0,3,2,22,7,2),(-5,9,4,31,6.57,1.6),(-18,13.68,7,14,2.5,1)])
    sweep('White band','w',[(-6.8,10,5,28,7,1),(-11.3,12.5,6.4,22,5.5,1)])
    line('g',(8,3,2),(-17,13.45,7),.92)
    line('l',(11.5,6,3),(1,11,5.2),1.37)
    box('g',-20,12.96,8,6,2,.97,rot=(0,-19,0))
    hub((5,0,0),0,3.1)
    for j in range(3):
        box('g',-.5-3*j,7,7,1.5,4.48,1.2,rot=(0,-30,0))
    panel('Sideplate','i',(7.6,8.1,2),(-.88,1,.47),Z,8,4.53,2,1)
    line('l',(10,6.73,1.33),(5.3,9.39,3.17),.67)
def generate():
    finch()
    cradle()
def export():
    OUT.mkdir(parents=True,exist_ok=True)
    for k,keys in enumerate(NAMES):
        total=sections=0
        for j,_ in enumerate(keys):
            key=name(k,j)
            rows=[];colors=set()
            for m,v,a,b in triangles(library[key]):
                points=[tuple(round(t,3) for t in p) for p in (v,b,a)]
                normal=cross(sub(points[2],points[0]),sub(points[1],points[0]))
                assert dot(normal,normal)>1.e-8,(key,points)
                ink=tuple(bytes.fromhex(PAINT[k][m]))
                colors.add(ink)
                rows.append(' '.join(map(str,ink))+' '+' '.join(('%.3f'%t).rstrip('0').rstrip('.')for p in points for t in p)+'\n')
            p=OUT/(key+'.tri')
            p.write_bytes(''.join(rows).encode('ascii'))
            assert len(colors)<=10 and len(rows)<=9300 and p.stat().st_size<1048576
            assert (255,53,92) in colors,key
            print(key,len(rows),len(colors))
            total+=len(rows);sections+=len(colors)
        print(keys[1],total,sections)
if __name__=='__main__':
    generate()
    export()
