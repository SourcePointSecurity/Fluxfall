"""The three challenge standards. Authored near the original torso pivots."""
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
def extrusion(mat,verts,a,width,axis=1,draft=1,label='Casting'):
    x0,y0=[sum(v)/len(v) for v in zip(*verts)]
    def p(x,y,q,f):
        x=x0+(x-x0)*f;y=y0+(y-y0)*f
        return [(q,x,y),(x,q,y),(x,y,q)][axis]
    shape(label,mat,[[p(x,y,q,f) for x,y in verts] for q,f in [(a-width/2,1),(a+width/2,draft)]])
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

PALETTES=[dict(zip('piskegl',s.split())) for s in (
 '152334 3e3541 b57629 f8ca65 982f30 f2e2b4 ff355c',
 '131427 282953 5c62ba afc2ea 923ed2 b2d6fb ff355c',
 '10212b 1e464d c56035 f9a567 148589 c5efd3 ff355c')]
LIGHT=['ffb331','b977ff','37ffe2']
FAMILIES=['orbit','relay','thurible']
def name(k,j):return 'zenith_'+FAMILIES[k]+('_pack','_port','_star')[j]
def plate(m,poly,x,d):extrusion(m,poly,x,d,axis=0,draft=.92,label='Plating')
def tack(x,y,z,r=2.1):
    tube('p',(x,y,z),r,.8,n=8)
    tube('k',(x+.47,y,z),r*.61,1,n=6)
def base(k):
    start(name(k,0))
    box('p',-32,0,49,21,20 if k==1 else 32,39,3.2,label='Spine mount')
    if k!=0:box('p',-20,0,39,20,14,21,1.4,label='Mounting cleat')
    box('i',-42,0,50,9,42,33,2.4,label='Load balancer')
    for s in sides:
        line('s',(-40,9*s,34),(-40,36*s,79),5,7)
        line('k',(-40,27*s,64),(-40,30*s,69),5.5,7)
        line('i',(-41,0,64),(-41,35*s,79),4,6)
        box('s',-37,13*s,38,6,5,32,1)
        for j in range(3):box('k',-47.4,13*s,46+j*6,1.6,10,2)
    tube('s',(-48,0,49),12,5)
    arc('l',(-50.5,0,49),10,7.5,1.4,12)
    tube('p',(-51.5,0,49),6,2,n=6)
    if k==0:
        for s in sides:
            line('i',(-41,32*s,76),(-41,50*s,82),6,7)
            tube('s',(-41,50*s,82),10,10,n=8)
    elif k==1:
        for s in sides:
            line('i',(-41,35*s,78),(-41,38*s,92),4.5,6)
            line('s',(-41,35*s,81),(-41,13*s,117),3.7,6)
        arc('p',(-42,0,129),18,10,8,16)
        arc('s',(-37,0,129),17,11,4,16,lip=.8)
        arc('l',(-34,0,129),15,12,2,16)
        for a in (0,90,180,270):
            box('g',*polar((-33,0,129),11,a),2,5,1.9,rot=(0,0,-a))
    else:
        beam('Funnel','p',(-50,0,60),(-50,0,121),9,13,8)
        for i in range(4):
            tube('s',(-50,0,86+10*i),13+i,4,2,8)
            tube('e',(-50,0,82+10*i),12+i*.58,4.8,2,8)
        tube('l',(-50,0,122),10,9,2,8)
        tube('k',(-50,0,127),13,3,2,8)
        beam('Crystal','l',(-50,0,128),(-50,0,139),3,8,6)
        beam('Crystal','g',(-50,0,139),(-50,0,155),8,.55,6)
def wings(k,s):
    origin=[(0,-50,-12),(0,-38,37),(0,0,0)][k]
    # Mirror vertices in the generator so both Unreal components use positive scale.
    start(name(k,1 if s<0 else 2),lambda v:(v[0],s*v[1],v[2]))
    if k==0:
        arc('p',origin,66,45,9,11,a=6,b=84,lip=1.4)
        arc('s',add(origin,(1,0,0)),66.4,46,10,11,a=8,b=82,lip=1.5)
        arc('k',add(origin,(5.7,0,0)),64.5,62,2,11,a=9,b=82)
        arc('e',add(origin,(6.2,0,0)),60.5,48,1.5,10,a=13,b=81)
        arc('l',add(origin,(7.2,0,0)),56.3,51.6,1.5,10,a=13,b=81)
        for a in (23,44,65):
            box('k',*polar(origin,55,a,7),4,18,3,rot=(0,0,-a))
            tack(*polar(origin,56,a,9.25),1.6)
        plate('k',[(-43,53),(-34,43),(-35,31),(-45,23)],0,8)
        tube('i',(2,0,0),9,12,n=10)
        tube('k',(8,0,0),7,2.2,n=10)
        tube('l',(9,0,0),4,2.6,n=8)
    elif k==1:
        p=origin
        line('i',(0,0,0),(0,-16,37),5,6)
        arc('p',p,31,20,9,11,a=-67,b=82,lip=1)
        arc('s',add(p,(4,0,0)),30,21,4,11,a=-65,b=81)
        arc('l',add(p,(6,0,0)),26.5,22,2.2,11,a=-49,b=81)
        for a in (-30,0,30,60):
            box('k',*polar(p,27,a,7),2,10,2.4,rot=(0,0,-a))
        beam('Aerial','s',(0,0,-4),(0,4,61),4.6,1.6,6)
        beam('Rod','l',(0,4,59),(0,5,70),2,1.2,6)
        plate('s',[(-4,4),(3,-4),(7,19),(5,47),(-2,37)],1,7)
        plate('l',[(-1,8),(3,14),(4,34),(1,30)],5,1.6)
        tube('e',(1,0,0),7.2,10,n=8)
        tack(6.3,0,0,4.8)
    else:
        for j in range(3):
            y=j*13;rise=17-j*9
            def blade(material,poly,x,d):
                plate(material,[(y+t,rise+h)for t,h in poly],x,d)
            blade('i',[(-8,-20),(3,-10),(8,13),(-1,32),(-8,16)],0,9)
            blade('s',[(-6,-14),(2,-8),(7,14),(-1,30),(-7,14)],4.8,4)
            blade('k',[(-5,15),(-1,25),(4,14),(2,10)],7,1)
            blade('l',[(-3,-7),(2,0),(3,14),(-1,19),(-4,10)],7.4,1.8)
            for i in range(2):
                box('p',8.8,y-1,rise+i*4,1.3,9,1.7,rot=(0,0,-20))
            tack(7.7,y-2,rise-6,2.6)
        beam('Flux bridge','e',(-5,-4,18),(-5,25,-3),3.4,3,6)
def generate():
    for k in range(3):
        base(k)
        for s in sides:wings(k,s)
def export():
    OUT.mkdir(exist_ok=True,parents=True)
    for k in range(3):
        count=0
        for j in range(3):
            key=name(k,j)
            rows=[]
            for m,v,a,b in triangles(library[key]):
                points=[tuple(round(t,3) for t in p) for p in (v,b,a)]
                normal=cross(sub(points[2],points[0]),sub(points[1],points[0]))
                assert dot(normal,normal)>1e-8
                ink=tuple(bytes.fromhex(PALETTES[k][m]))
                r=' '.join(map(str,ink))+' '+' '.join(('%.3f'%t).rstrip('0').rstrip('.')for p in points for t in p)
                rows.append(r+'\n')
            f=OUT/(key+'.tri');f.write_bytes(''.join(rows).encode('ascii'))
            assert f.stat().st_size<1048576 and len(rows)<9300
            count+=len(rows)
        print(FAMILIES[k],count)
if __name__=='__main__':
    generate()
    export()
