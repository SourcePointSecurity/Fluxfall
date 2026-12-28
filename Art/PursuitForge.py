"""Pursuit. Short-reach VANGUARD and paired-sabre REAPER.
Original geometry. Shares elementary casting tools with the earlier Sightline foundry.
"""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'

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
    global current,offset,spin
    current=models[name]=[]
    offset=pivot;spin=0
def solid(label,mat,verts,faces):
    pts=[sub(rot(p,0,spin),offset) for p in verts]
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
        return add(p,q if axis==0 else (q[1],q[0],q[2]))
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
def band(m,y,d,coords,title='Inset',shrink=1):
    x0,z0=map(lambda a:sum(a)/len(a),zip(*coords))
    loft(title,m,[[(x0+(x-x0)*s,k,z0+(z-z0)*s) for x,z in coords] for s,k in [(1,y-d/2),(shrink,y+d/2)]])
def box(m,x,y,z,l,w,h,title='Inset'):
    band(m,y,w,[(x-l/2,z-h/2),(x+l/2,z-h/2),(x+l/2,z+h/2),(x-l/2,z+h/2)],title)

def octo(u,v,w,h,r):
    a=w*.5;b=h*.5
    assert 0<r<min(a,b)
    return [(u+x,v+y) for x,y in [(-a+r,-b),(a-r,-b),(a,-b+r),(a,b-r),(a-r,b),(-a+r,b),(-a,b-r),(-a,-b+r)]]
def side(m,x,y,z,w,d,h,r=0,label='Door casting'):
    if not r:box(m,x,y,z,w,d,h,label)
    else:band(m,y,d,octo(x,z,w,h,r),label)
def face(m,x,y,z,d,w,h,r=0,label='End cap'):
    if not r:box(m,x,y,z,d,w,h,label)
    else:plate(m,x,d,octo(y,z,w,h,r),label)
def crown(m,x,y,z,w,d,h,r,label='Roof insert'):
    loft(label,m,[[(a,b,z+i*h*.5) for a,b in octo(x,y,w,d,r)] for i in sides])
def spine(m,profile,label,y=0):
    # x, half beam, lower Z, upper Z, bottom bevel and roof bevel
    rings=[]
    for x,w,lo,hi,a,b in profile:
        assert a+b<hi-lo and w>max(a,b),label
        rings.append([(x,y+t,z) for t,z in
          [(-w+a,lo),(w-a,lo),(w,lo+a),(w,hi-b),(w-b,hi),(-w+b,hi),(-w,hi-b),(-w,lo+a)]])
    loft(label,m,rings)

A=(0,0,0)
ONE=(1,1,1)
def spin_euler(p,r):
    return rot(rot(rot(p,0,-radians(r[2])),1,-radians(r[0])),2,radians(r[1]))
def posed(parts,location=A,angles=A,scale=ONE):
    def p(v):return add(location,spin_euler(tuple(q*w for q,w in zip(v,scale)),angles))
    return [(k,m,[p(v) for v in vertices],polys) for k,m,vertices,polys in parts]
def stack(m,profile,label='Carapace'):
    loft(label,m,[[(a,b,z) for a,b in octo(x,y,w,d,r)] for z,x,y,w,d,r in profile])
def screw(p,r,axis=X):
    hub('ink',p,r,r*.49,8,axis,'Captive flange')
    hub('steel',add(p,mul(axis,.25*r)),r*.61,r*.34,6,axis,'Hex socket')
def bridge(mat,s,x,d,p,label='Yoke',shrink=.91):
    plate(mat,x,d,[(s*a,b) for a,b in p],label,shrink)
def skew(mat,x,y,z,w,h,d,a,label='Cut'):
    loft(label,mat,[[(x+i*d/2,y+u*cos(a)-v*sin(a),z+v*cos(a)+u*sin(a)) for u,v in
          [(-w/2,-h/2),(w/2,-h/2),(w/2,h/2),(-w/2,h/2)]] for i in sides])

NAMES=('ram','razor')
KEY=('thigh','upper','torso','head','shin','shoe','fist')
TIER=('near','mid','far')
PART=(0,0,1,1,2,3,4,4,5,5,6,6)
def asset(t,l,k):return 'pursuit_'+NAMES[t]+'_'+TIER[l]+'_'+KEY[k]
def palette(t):
    return dict(ink='101529',sole='171F2C',carbon=('303C4B','2B2451')[t],steel='7890AB',silver='C3D0DB',
            bone=('F6DEBE','F4F1FD')[t],gold=('EEA347','EBA659')[t],paint=('E74C1C','9D2448')[t],
            light=('FC8332','EB4F8A')[t],wine=('861F18','471944')[t],
            eye='FF355C',gasket='101017',glass=('461C22','251429')[t],marine=('318495','366E83')[t])
def collar(p,axis,r,w,tier):
    hub('ink',p,r,w,12 if tier==0 else 7,axis,'Sleeve')
    if tier:return
    for s in sides:
        hub('steel',add(p,mul(axis,s*w*.48)),r*.82,1.45,10,axis,'Double shoulder')
        hub('carbon',add(p,mul(axis,s*(w*.5+.57))),r*.583,1.26,8,axis,'Bearing')
        hub('gold',add(p,mul(axis,s*(w*.5+1.12))),r*.26,1.11,6,axis,'Grease cup')
def pipe(m,r,seq,n=6,label='Service line'):
    for a,b in zip(seq,seq[1:]):beam(m,a,b,r,n=n,label=label)
def angular(m,x,y,z,d,w,h,b,label):
    p=octo(y,z,w,h,b)
    loft(label,m,[[(x+dx,y+(u-y)*k,z+(v-z)*k) for u,v in p] for dx,k in
         [(-.5*d,.938),(-.24*d,1),(.31*d,1),(.5*d,.885)]])
def emblem(m,x,y,z,d,w,h,label):
    plate(m,x,d,[(y-w,z),(y,z+h),(y+w,z),(y,z-h)],label,.79)
def head(t,n):
    # The neck starts at Z152, optical pivot is Z164. Lamps are kept
    # strictly inside a 28 cm sphere across movement, warning and contact.
    close=n==0
    if n<2:hub('ink',(0,0,0),10.24,25.1,12 if close else 6,Z,'Ball neck')
    if close:
        for j in range(3):
            hub('steel' if j!=1 else 'gold',(0,0,-3.7-j*3.54),11.8,1.78,12,Z,'Gimbal')
            hub('carbon',(0,0,-5.44-j*3.54),11.19,1.52,12,Z,'Boot')
        for s in sides:
            beam('wine',(-5,6*s,-1),(-6,12*s,-16),2.86,2.1,7,'Carotid')
            beam('gold',(-5,9*s,-8),(-6,12*s,-14),1.24,1.68,7,'Ferrule')
            side('steel',-6,9.21*s,-3,9,3.11,5.33,1.55,'Clevis')
    if t==0:
        stack('carbon',[(0,1,0,18,21,4),(10,0,0,29,34,7),(21,-2,0,26,32,5),(27,-3,0,18,23,4)],'Hardened cabin')
        plate('ink',12.6,7.5,[(-17,19),(-15,11),(0,3),(15,11),(17,19)],'Rubber brow')
        for s in sides:
            bridge('eye',s,16.98,2.57,[(.21,11.13),(11.77,13.8),(11.7,16.67),(.21,14.57)],'Running light',.975)
            band('paint',s*13.7,6,[(-22,28),(-8,27),(10,17),(-4,9),(-21,17)],'Horn tip')
            if n==2:
                bridge('bone',s,13.6,8.3,[(0,15),(15,17.5),(15,21),(0,19)],'Brow')
                continue
            bridge('bone',s,13.6,8.3,[(0,15),(15,17.5),(16,21),(7,22),(0,19)],'White brow')
            bridge('paint',s,11.6,8.38,[(4,-1),(13,3),(15,9),(5,6)],'Chin plates')
            if close:
                band('gold',s*16.81,1.2,[(-19,25),(-8,24),(6,17),(-2,16)],'Bevel stripe')
                hub('ink',(-3,17*s,9),6,3,12,Y,'Hearing relay')
                hub('gold',(-3,18.7*s,9),4.47,2.15,12,Y,'Crown ring')
                hub('carbon',(-3,19.9*s,9),3.22,1.01,10,Y,'Dust membrane')
                box('silver',-3,s*20.57,9,1.33,1.1,4,'Screw head')
                screw((15.91,10*s,5.08),1.07)
                skew('light',18.23,s*7.46,19.01,7.15,.96,1.24,s*.195,'Eyebrow cut')
                bridge('glass',s,18.31,.64,[(.1,9.8),(4.33,11.14),(.1,12.74)],'Core stop')
        plate('paint',1,18,[(-11.32,19),(-7,27),(6,27),(11.32,19),(0,16)],'Hard hat')
        if n==0:
            angular('ink',14.08,0,2.8,6.25,11.6,11.4,2.7,'Snout')
            for i in range(3):face('steel',17.34,0,.65+2.33*i,1.3,7+i*.33,1.21,.35,'Vent')
            for i in range(4):box('ink',-7+i*3.77,0,26.74,1.4,11,1.41,'Crown slot')
            face('bone',10.41,0,23,2,6.75,5.7,1.22,'Cap')
            emblem('paint',11.62,0,23.09,.75,2.17,2.02,'Overpressure')
    else:
        stack('ink',[(-2,1,0,13,12,3),(10,0,0,27,26,6),(21,-1,0,24,27,5),(27,-4,0,17,16,4)],'Wraith mask')
        for s in sides:
            # Lacquered ear spurs with distinct swallow tails
            band('paint',s*12,6,[(-27,32 if close else 29.66),(-6,26),(9,13),(-11,8),(-19,14)],'Tall temple')
            bridge('bone',s,10.46,8.9,[(1,-3),(11,5),(15,19),(6.34,14)],'Half moon mask')
            bridge('eye',s,15.17,2.26,[(.32,11.97), (11.89,14.6),(12.1,18),(.32,15.69)],'Downswept iris')
            if n==2:continue
            band('gold',s*15,1.44,[(-22,30 if close else 28.89),(-8,23),(2,15),(-7,17)],'Ear edge')
            bridge('wine',s,12.1,7.5,[(.28,16),(13.2,19.2),(8.6,24),(.28,26)],'Visor')
            if close:
                band('carbon',s*13.1,3,[(-23,5),(-14,17),(4,13),(-5,8)],'Secondary vane')
                hub('ink',(-2,s*14.2,10),5.12,3.22,10,Y,'Audio disc')
                hub('silver',(-2,s*16,10),4.19,1.6,10,Y,'Ceramic cover')
                hub('wine',(-2,s*17,10),3.05,1.3,10,Y,'Damper')
                side('light',-2,s*17.76,10,4,1.6,.97,0,'Rose vent')
                bridge('carbon',s,15.42,1.09,[(3,3),(11,8),(12,11),(6,7)],'Gouge')
                screw((15.66,8.5*s,20.5),1.13)
                skew('gold',16.04,6.26*s,18.7,7.26,1.3,.87,.227*s,'Ridge trim')
        emblem('eye',15.47,0,15.44,2.66,4.65,4.35,'Rose')
        if n<2:
            emblem('ink',17.11,0,15.44,1.42,2.34,3.38,'Intake')
            emblem('eye',17.93,0,15.44,1.43,1.26,2.37,'Focus')
        if close:
            angular('carbon',12.6,0,2.02,5.75,7.52,8.39,2.21,'Jaw hinge')
            for j in range(3):box('steel',15.68,0,.51+j*1.85,1.44,4.84,.73,'Mouth vent')
            band('bone',0,5.65,[(-19,29),(-8,31),(10,24),(12,20),(-11,24)],'Central fin')
            emblem('gold',15.95,0,22.3,1.58,2.67,3.74,'Challenge')

def torso(t,n):
    close=n==0;far=n==2
    if t:
        stack('carbon',[(-5,0,0,23,36,6),(17,-1,0,24,30,7),(46,-1,0,36,50,10),(59,-4,0,25,31,5)],'Hourglass frame')
    else:
        stack('carbon',[(-5,0,0,26,38,6),(15,0,0,30,36,5),(39,0,0,43,54,9),(57,-1,0,31,47,6)],'Reactor block')
    box('ink',0,0,1,25,43,12,'Belt')
    if close:
        for s in sides:
            # Tall yoke around the gimballed sight and pressure feed into the jacket.
            side('carbon',-4,s*13,55,24,9,9,3,'Spine anchor')
            pipe('steel',2.41,[(-8,14*s,52),(4,15*s,54),(11,10*s,52),(12,5*s,47)],9,'Yoke')
            beam('gold',(4,s*15,54),(8,s*12,53),3.32,n=9,label='Coupler')
            for j in range(3):
                z=1+4*j
                side('steel',-11.48,s*17.43,z,9.14,4.1,2.83,1.1,'Piston saddle')
                box('gold',-16.12,s*17.43,z,1.18,3.12,1.41,'Latch')
    for s in sides:
        if t:
            beam('carbon',(0,s*13,51),(0,s*39,53),8,5,5 if n else 10,'Shoulder axle')
            if close:
                hub('steel',(0,s*27,52),8.27,4.22,10,Y,'Sliding collar')
                hub('gold',(0,s*30.37,52),6.84,2.81,10,Y,'Index ring')
            bridge('bone',s,13.6,10.7,[(1,25),(24,42),(29,52),(13,49),(1,43)],'Glissade ribs')
            bridge('paint',s,17.7,7.29,[(2,37),(24,46),(28,57),(9,52),(2,48)],'Feather')
            band('wine',s*16.9,8.6,[(-44,78),(-17,59),(-9,42),(-16,29),(-33,52)],'Long dorsal fin')
            if far:continue
            band('light',s*21.4,1.75,[(-40,73),(-21,59),(-15,49),(-26,54)],'Dorsal edge')
            band('paint',s*15,5,[(-41,29),(-16,48),(-13,18),(-20,11)],'Counter fin')
            band('ink',s*18.8,7.1,[(-23,2),(-7,10),(11,9),(3,-4),(-17,-12)],'Hip clasp')
            bridge('silver',s,14,5.23,[(2,11),(13,21),(14,27),(1,22)],'Abdominal flange')
            if close:
                for k in range(3):
                    bridge('steel',s,17.01+k*.5,4.25,[(1,13+k*5),(10,19+k*5),(12,23+k*5),(1,16+k*5)],'Articulated breast')
                    skew('gold',21.6,s*(10.8+4.42*k),46.22+1.91*k,2.58,6.31,2.28,-.59*s,'Racing chevron')
                bridge('gold',s,19.23,1.37,[(6,31),(22,41),(24,44),(7,35)],'Cuirass border')
                pipe('marine',1.71,[(-10,s*15,-2),(-19,s*22,14),(-23,s*17,38)])
                pipe('steel',1.04,[(-15,s*17,47),(-32,s*17,59),(-34,s*17,68)])
                face('carbon',2,s*23,1,15.25,6,14.62,2.24,'Hip sheath')
                box('gold',10,s*23,2,1.62,3.83,5.4,'Hip tag')
                # Backplane heatsinks and secondary fins splay in the other axis.
                for j in range(3):
                    band('steel',s*21.61,1.56,[(-30+j*4,54+j*3),(-24+j*4,62+j*3),(-22+j*4,61+j*3),(-25+j*4,56+j*3)],'Joiner')
                    bridge('gold',s,-17.81,2.27,[(7,40-j*6),(13,45-j*6),(14,43-j*6),(8,38-j*6)],'Gilt spine')
                pipe('carbon',2.3,[(-19,s*16,14),(-29,s*16,35),(-30,s*16,54)],8,'Outer harness')
                hub('ink',(-25,s*18,37),7.61,11.1,12,Y,'Flight governor')
                hub('gold',(-25,s*23.54,37),6.62,1.64,12,Y,'Rim')
                hub('wine',(-25,s*24.61,37),5.54,1.41,10,Y,'Pinion')
                hub('light',(-25,s*25.37,37),2.14,1.23,8,Y,'Porthole')
                for j in range(3):
                    skew('wine',18.83,s*(12.36+j*3.1),36.72+j*2.01,1.24,4.67,1.68,-.53*s,'Embroidered stripe')
                screw((21.86,6.88*s,45.02),1.7)
                screw((19.27,10.81*s,21.31),1.21)
                bridge('paint',s,-13.77,6.86,[(1,15),(16,38),(15,51),(1,47)],'Back cover')
        else:
            beam('ink',(0,s*15,50),(0,s*36,53),7.9,5,5 if n else 10,'Shoulder axle')
            if close:
                hub('steel',(0,s*25,52),8.45,3.85,10,Y,'Collar')
            bridge('paint',s,15,15,[(2,19),(23,31),(30,51),(17,56),(0,48)],'Radiator')
            # Exhausts emerge high around the neck. Far outlines stay separate.
            beam('ink',(-15,s*17,30),(-24,s*20,66),7.74,6,6,'Pressure stack')
            hub('gold',(-24,s*20,65),6.84,5,7,Z,'Exhaust band')
            if far:
                bridge('bone',s,22.83,1.91,[(2,22),(20,31),(20,34),(3,27)],'Intake stripe')
                continue
            bridge('light',s,22.19,3.51,[(9,43),(25,52),(26,47),(10,37)],'Warning panel')
            bridge('bone',s,22.83,1.91,[(2,22),(20,31),(20,34),(3,27)],'Intake stripe')
            bridge('paint',s,13.53,8.13,[(2,3),(19,3),(17,15),(7,18),(1,14)],'Belt wing')
            if close:
                for j in range(3):
                    skew('ink',24.24,s*(12.47+j*4.51),41.15+j*2.73,2.62,4.2,1.13,-.4*s,'Slope')
                    hub('steel',(-23+j*1.8,s*(20-.64*j),60-j*7),7.8,2,10,Z,'Heat sink')
                    face('ink',17,s*(7+j*4.1),9,1.43,1.59,6.83,0,'Belt grill')
                hub('ink',(-24,s*20,67.16),5.18,1.14,12,Z,'Chimney throat')
                hub('wine',(-24,s*20,67.92),3.6,.77,12,Z,'Kiln throat')
                for j in range(4):
                    pipe('steel' if j%2 else 'gold',1.15,[(5-j*3,s*16,7),(-5-j*3,s*23,18),(-6-j*3,s*23,33)])
                bridge('wine',s,-17.33,7,[(0,16),(16,31),(15,52),(1,54)],'Cooling fins')
                face('light',-21.09,s*10,39,1.72,6.22,19.6,1.22,'Exhaust plate')
                for j in range(3):box('ink',-22,s*10,33+j*5,1.52,5,2,'Baffle')
                for z in [8,30,47]:
                    screw((23.57 if z>10 else 17.52,5.73*s,z),1.57)
    if t:
        emblem('wine',19.82,0,42,10.68,10.45,15.13,'Link')
        emblem('gold',25.66,0,42,3.56,7.56,10.93,'Brooch')
        if not far:
            emblem('glass',27.54,0,42,2.04,5.31,8.29,'Lens')
            emblem('light',28.59,0,42,1.61,3.14,5.94,'Garnet')
        if close:
            for i in range(5):
                angular('steel',-15-i*1.04,0,18+6.93*i,8,11.1,5.68,1.53,'Spine')
                box('light',-19.39-i*1.04,0,18+6.93*i,1.11,6.72,1.22,'Window')
            face('carbon',12,0,3,8,14,10,2,'Lock')
            emblem('gold',16,0,3,2,4.45,4.03,'Brooch')
    else:
        hub('ink',(20,0,38),13.6,11,12 if close else 7,X,'Pressure bell')
        hub('gold',(26,0,38),10.92,4.29,14 if close else 7,X,'Flange')
        if not far:
            hub('carbon',(28,0,38),8.63,3.25,12 if close else 7,X,'Guard')
            plate('light',29.83,1.63,[(-7,42),(7,42),(0,31)],'Wedge')
        if close:
            rim('silver',(26.86,0,38),11.58,1.91,1.58,16)
            for j in range(8):
                a=(j+.5)*pi*.25
                screw((28.14,9.65*cos(a),38+9.65*sin(a)),1.12)
            angular('ink',17.81,0,8.4,6.48,14.16,12.14,3,'Forelock')
            for i in range(3):box('gold',21.06,0,5.74+2.64*i,1.23,8.32,1.09,'Latch')
            face('steel',-20.07,0,28,6.82,13.72,38.1,2.72,'Radiator')
            for j in range(7):box('ink',-23.84,0,15+j*4.5,1.1,9.1,2.16,'Grid')

def legs(t,n):
    close=n==0;far=n==2
    part('thigh')
    if far:
        stack('carbon',[(-80,-1,0,16,16,3),(-42,7,0,19,15,3),(3,0,0,19,19,4)],'Link')
        box('bone' if t else 'paint',12,0,-57,9,16,29,'Greave')
        box('paint',15,0,-41,5,16,9,'Knee')
        box('bone' if t else 'paint',12,0,-76,14,16,8,'Toe')
    else:
        stack('ink',[(-38,0,0,14,12,3),(-11,0,0,20,20,5),(2,0,0,13,15,3)],'Upper link')
        stack('wine' if t else 'carbon',[(-30,2,0,20,15,4),(-22,1,0,23,21,6),(-7,0,0,22,21,4)],'Hip case')
        if close:
            collar((0,0,0),Y,9.3,18.6,n)
            angular('carbon' if t else 'paint',10.5,0,-17,6.42,15.6,19.1,3.33,'Thigh armour')
            for j in range(2):box('bone',13.94,0,-12-j*4,1,9.45,1.35,'Division')
            for s in sides:
                beam('steel',(-2,s*7.67,-36),(-4,s*8.29,-18),2.61,n=6)
                beam('ink',(-4,s*8.29,-25),(-8,s*7.29,-11),3.56,n=7)
                hub('steel',(0,s*10.24,-17.43),3.47,1.91,8,Y,'Roller')
            side('steel',-10.22,0,-15,4.66,9.51,14.8,1.41,'Hamstring')
    part('shin')
    if not far:
        stack('carbon', [(-43,0,0,13,15,3),(-18,0,0,22,18,5),(-2,0,0,20,17,4)],'Greave')
        side('bone' if t else 'paint',9.1,0,-18.44,10,16.43,29.41,4,'Grille')
        if close:
            collar((0,0,0),Y,9.44,17.23,n)
            angular('paint',10.23,0,-2,10.78,18.05,17.8,4.93,'Knee cap')
            plate('ink',15.94,2.13,[(-6.9,1.52),(0,-7.72),(6.9,1.52)],'Knee key')
            if t:emblem('gold',17,0,-1.53,.84,2.47,3.45,'Pin')
            else:box('light',17.13,0,-1,1.12,6.87,1.53,'Flag')
            for i in range(4):
                box('ink',14.48,0,-13-i*4.07,1.14,10.94,1.8,'Vent')
            for s in sides:
                beam('steel',(-3,s*7.73,-36),(-5,s*8.61,-12),2.43,n=7)
                hub('gold',(-5,s*8.4,-20),2.98,3.72,8,Z,'Band')
            hub('ink',(0,0,-37),9.1,7.41,9,Z,'Boot coupling')
            hub('steel',(0,0,-36),9.4,2.32,9,Z,'Boot seal')
            if t:band('light',0,10,[(-21,-6),(-7,-13),(-6,-28),(-15,-19)],'Spur')
    part('shoe')
    crown('sole',5.5,0,-7.27,35,21,5.46,4,'Contact sole')
    if not far:
        stack('ink',[(-5.7,4,0,28,19,3),(6,-1,0,19,19,4)],'Boot')
        box('bone' if t else 'paint',14,0,-2,14,19,7,'Toe')
        if close:
            collar((0,0,0),Y,6.85,18.49,n)
            face('carbon',20,0,-2.6,5.17,18,7,2.39,'Toe guard')
            for k in range(3):
                side('silver',15,6.28*(k-1),.41,13.48,4,4.96,1.25,'Cleat')
            for j in range(5):
                for s in sides:box('steel',-5.78+5.36*j,s*10.27,-6.3,2.93,1.03,2.58,'Tread')
    if n:
        if not far:models['thigh']+=posed(models['shin'],(0,0,-40))
        models['thigh']+=posed(models['shoe'],(0,0,-75))
def upper(t,n):
    close=n==0;far=n==2
    beam('carbon',(0,0,-29),(0,0,1),7.3,10.4,6 if n else 10,'Bicep')
    if t:
        band('paint',0,21.1,[(-14,17),(2,12),(13,2),(5,-12),(-10,-5)],'Sabre pauldrons')
        if not far or t:
            band('bone',0,19,[(-31,28),(-11,19),(8,7),(-12,9)],'Wing')
            band('gold',0,22,[(-13,8),(10,3),(8,-1),(-7,2)],'Shoulder stripe')
        if close:
            for s in sides:
                band('wine',s*9.8,3,[(-28,16),(-14,5),(-10,-1),(-19,4)],'Barb')
                hub('ink',(-3,s*11,1),6,3.22,11,Y,'Shoulder bearing')
                hub('gold',(-3,s*12.9,1),4.19,1.6,10,Y,'Shoulder ring')
                hub('wine',(-3,s*14,1),3.06,1.4,9,Y,'Pawl')
                # Serrated pinion and paired bearings. A recessed red ceramic tongue
                # on the leading edge catches a side light when the elbow lifts.
                band('carbon',s*9.51,1.51,[(-26,24),(-11,17),(2,10),(-17,15)],'Quill')
                band('light',s*10.24,.82,[(-22,21.4),(-14,18.4),(-6,14),(-15,16.3)],'Rose gold')
                for j in range(5):
                    a=tau*j/5
                    hub('silver',(-3+5.12*cos(a),s*12.62,1+5.12*sin(a)),.61,1.34,6,Y,'Pin')
                side('steel',-3,14.76*s,1,2.12,1.6,2.23,.4,'Bearing cap')
                skew('gold',9,s*7,5.62,1.21,7.3,1.67,.24*s,'Wing clasp')
            angular('glass',9.91,0,2.17,6.81,12.6,11.76,3,'Shoulder buckle')
            emblem('gold',13.45,0,2.16,2.17,4.11,4.06,'Buckle')
            emblem('light',14.5,0,2.17,1.24,2.22,2.38,'Inset')
            for j in range(3):
                box('wine',-16+j*4.7,0,19.49-j*2.14,2.55,16.59,3.39,'Folded stripe')
            # inner pivot
            emblem('light',10.43,0,1,5.13,4.26,6.5,'Briar')
    else:
        stack('paint',[(-13,1,0,23,24,5),(-3,0,0,31,30,6),(10,-1,0,32,31,6),(15,-3,0,20,20,5)],'Hammer guard')
        if far:
            box('gold',15,0,2,4,20,7,'Caution')
        if not far:
            face('ink',14.16,0,2,5.6,22,12.18,2,'Crash bezel')
            plate('gold',17.11,1.49,[(-10.6,-1.11),(10.6,-1.11),(10.6,5.83),(-10.6,5.83)],'Hazard band')
        if close:
            crown('carbon',-2,0,14.37,22.6,23.1,5.32,5.32,'Canopy')
            crown('light',-2,0,17.23,18.12,16.44,1.5,3.53,'Jacket')
            for j in range(4):
                skew('ink',18.14,-7.52+j*5,2.38,2.4,6.89,1.04,-.46,'Caution')
                box('ink',-9+j*4.25,0,18.02,2.27,13.16,1.72,'Stack vent')
            for s in sides:
                screw((15.28,s*12.5,4.26),1.67)
                hub('ink',(0,s*14.3,1.48),11,4.84,14,Y,'Pin')
                hub('steel',(0,s*17.16,1.48),8.92,2.44,12,Y,'Bearing')
                hub('carbon',(0,s*18.25,1.48),7.54,2.17,8,Y,'Shutter')
                hub('gold',(0,s*19.59,1.48),4.41,1.49,6,Y,'Socket')
    if close:
        for s in sides:
            beam('steel',(-3,6.75*s,-26),(-2,7.03*s,-9),2.61,n=7)
            beam('ink',(-4,6.76*s,-22),(-4,7.33*s,-7),3.31,n=7)
            hub('gold',(-4,s*7,-20),3.51,2.6,8,Z,'Collar')
        angular('wine' if t else 'steel',6.31,0,-17.18,7.78,12.41,11.2,3.56,'Bicep armour')

def fist(t,n):
    close=n==0;far=n==2
    if close:collar((0,0,0),Y,9.03,19.54,n)
    if t:
        stack('carbon',[(-36,0,0,14,12,3),(-14,1,0,19,17,6),(1,0,0,15,15,4)],'Sabre grip')
        # Wing-back talon. Sweep is cast as a stepped blade with a luminous
        # bevel and dark hollow, rather than an opaque triangular card.
        band('bone',0,8,[(6,-12),(18,-23),(22,-43),(5,-75),(-1,-53)],'Razor')
        band('paint',0,9.34,[(10,-21),(16,-29),(18,-43),(5,-70),(3,-54)],'Fuller')
        band('eye',0,10.16,[(12,-28),(15,-37),(14,-47),(6,-63)],'Cutting edge')
        if not far:
            band('wine',0,16,[(-18,11),(7,-4),(13,-21),(4,-27),(-5,-18)],'Counterweight')
            band('gold',0,17.21,[(-17,8),(8,-9),(10,-15),(1,-12)],'Edge')
            band('silver',0,8,[(-12,-22),(-4,-13),(-5,-23),(-15,-47)],'Thumb')
            if close:
                side('ink',0,0,-36,16.81,15.66,14.71,2.86,'Gauntlet')
                for j in range(3):
                    side('steel',-4,0,-32-j*3.9,12.43,17.25,3.37,1.29,'Fingers')
                for s in sides:
                    hub('ink',(5,s*8,-14),6.32,4.61,10,Y,'Mount')
                    hub('silver',(5,s*10.21,-14),4.61,1.9,9,Y,'Button')
                    hub('paint',(5,s*11.28,-14),3.42,1.78,8,Y,'Lock')
                    for j in range(3):
                        hub('ink',(7.39-.38*j,s*4.86,-28-j*4.41),1.68,1.3,7,Y,'Piercing')
                    band('gold',s*4.33,1,[(.08,-53),(3.8,-39),(6.2,-53),(4.18,-67)],'Bevel')
                beam('steel',(-5,0,-2),(-8,0,-28),3.48,n=9,label='Outer tendon')
                box('gold',21,0,-43.39,3,7.1,3.8,'Tip catch')
                # Etched flat and serrated heel. Channel continues around
                # the blade and over the scabbard at the cutting shoulder.
                for s in sides:
                    rim('carbon',(5,s*11.81,-14),3.7,1.36,1.28,10,1,label='Eccentric')
                    hub('gold',(5,s*12.61,-14),1.66,1.13,6,Y,'Keyway')
                    pipe('steel',1.07,[(-4,8.14*s,-7),(-11,8.06*s,-18),(-9,7.47*s,-31)],7,'Wrist return')
                    for j in range(3):
                        side('gold',-5,8.77*s,-32-j*3.9,7,1.32,1.54,.51,'Finger strip')
                        band('carbon',s*4.18,1.29,[(14-j,-49-4*j),(17-j,-45-4*j),(16-j,-49-4*j)],'Notch')
                    for j in range(2):
                        hub('steel',(-6-j*6,8.53*s,-6+j*6),1.14,1.32,7,Y,'Counter pin')
                    band('gold',s*4,1.83,[(13,-19),(18,-23),(22,-41),(20,-38)],'Outer bevel')
                    band('light',s*5.22,1.22,[(10,-36),(11,-40),(7,-54)],'Vein')
                angular('paint',10.15,0,-14.15,5.24,13.26,16.23,3,'Switch')
                plate('eye',11.39,5.43,[(-4.3,-14),(0,-21),(4.3,-14),(0,-11)],'Index')
    else:
        stack('ink',[(-36,0,0,17,16,3),(-22,2,0,28,24,6),(-5,1,0,19,18,4)],'Hydraulic knuckle')
        hub('steel',(1,0,-40),11.2,27,10 if close else 6,Z,'Ram')
        hub('paint',(1,0,-40),15.35,17,12 if close else 7,Z,'Impact guard')
        hub('ink',(1,0,-51),14.21,7.33,12 if close else 6,Z,'Punch face')
        hub('eye',(1,0,-55.1),10.41,3.8,14 if close else 6,Z,'Charging annulus')
        if not far:
            hub('ink',(1,0,-56.3),6.22,3.9,12 if close else 6,Z,'Valve')
            angular('paint',11.93,0,-16,8.63,21.66,24.77,5.02,'Shell')
            face('eye',16.13,0,-16.34,2.33,12.8,4.25,1.64,'Pressure line')
            if close:
                for z in [-25,-29,-33]:hub('steel',(1,0,z),14.11,2.48,12,Z,'Expansion')
                hub('gold',(1,0,-48),15.43,2.74,12,Z,'Collar')
                hub('gold',(1,0,-58.7),4.37,2.91,8,Z,'Valve hex')
                for i in range(8):
                    a=(i+.5)*tau/8
                    hub('silver',(1+12.12*cos(a),12.12*sin(a),-54.52),1.02,1.53,6,Z,'Contact')
                for s in sides:
                    pipe('wine',2.05,[(-6,s*6,1),(-17,s*9,-16),(-15,s*8,-36),(-8,s*9,-40)])
                    beam('gold',(-4,s*11,-5),(-6,s*11,-42),2.41,n=6)
                    hub('steel',(-5,s*11,-18),3.22,14.11,8,Z,'Tendon clamp')
                    screw((16.14,s*6.12,-8.47),1.48)
                    screw((16.14,s*6.12,-24.61),1.48)
                for i in range(4):
                    angular('steel',14.44,-8.67+5.72*i,-39.41,9.95,5.34,13.72,1.27,'Finger')
                    face('ink',19.23,-8.67+5.72*i,-41,1.85,3.86,4.53,.66,'Finger pad')
def build():
    models.clear()
    for t in (0,1):
        for n in range(3):
            legs(t,n)
            part('torso');torso(t,n)
            part('head');head(t,n)
            part('upper');upper(t,n)
            part('fist');fist(t,n)
            if n:
                models['torso']+=posed(models['head'],(-1.25,0,70.25))
                models['upper']+=posed(models['fist'],(0,0,-29),(55 if t else 31,0,0))
            for j in range(3 if n else 7):models[asset(t,n,j)]=models[KEY[j]]
            for key in KEY:models.pop(key)
def write():
    OUT.mkdir(exist_ok=True,parents=True)
    out=HERE.parent/'Source/Flux/PursuitParts.inl'
    inc=['// Generated by Art/PursuitForge.py. Near, medium and distant parts per silhouette.',
        'static constexpr VanguardVisual::Batch::FEntry Catalog[2][13]={']
    for t in (0,1):
        inc.append('    {')
        colors=palette(t)
        for n in range(3):
            groups=[];cost=sections=0
            for j in range(3 if n else 7):
                key=asset(t,n,j);lines=[]
                light=False
                for mat,a,b,c in tris(models[key]):
                    color=' '.join(map(str,bytes.fromhex(colors[mat])))
                    light|=mat=='eye'
                    text=' '.join('0' if abs(q)<.0005 else f'{q:.3f}'.rstrip('0').rstrip('.') for q in a+b+c)
                    lines.append(f'{color} {text}\n')
                    assert max(map(abs,a+b+c))<=100,(key,max(map(abs,a+b+c)))
                assert light==(j in ((1,2) if n else (3,6)))
                (OUT/(key+'.tri')).write_bytes(''.join(lines).encode('ascii'))
                multi=1 if j in [2,3] else 2
                cost+=len(lines)*multi;sections+=multi*(1+light)
                groups.append(len(lines))
                inc.append(f'        {{TEXT("{key}"),{len(lines)}}},')
            print(NAMES[t],TIER[n],cost,sections,groups)
        inc.append('    },')
    inc.append('};')
    out.write_bytes(('\n'.join(inc)+'\n').encode('ascii'))
if __name__=='__main__':build();write()
