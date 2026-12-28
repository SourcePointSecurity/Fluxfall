"""Tandem raid marks. Mechanical cuff jewelry in centimeters."""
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



NORMAL=[dict(p='122137',b='246d75',t='bdcfdb',w='f6f2d6',g='e49a4d',l='54efff'),dict(p='201525',b='873128',t='728391',w='efe5d0',g='ef893a',l='54efff'),dict(p='120f2d',b='423e91',t='bcc1df',w='dcb6ed',g='cc9370',l='54efff')]
def palette(k):
    c=NORMAL[k%3].copy()
    if k>=3:c.update(t='efbf4d',g='aa561f',w='fff2c8')
    return {name:tuple(bytes.fromhex(code)) for name,code in c.items()}
def name(k,part):return 'raidmark_'+('nacre','anvil','weaver')[k%3]+'_'+part+('_aureate' if k>=3 else '')
def at(r,t,z):return polar((0,0,0),r,t,z,2)
def plate(mat,t,points,z,h,title):
    extrusion(mat,[spin((x,y,0),(0,t,0))[:2] for x,y in points],z,h,2,.89,title)
def disc(mat,r,z,h,n=16,title='Hub'):
    tube(mat,(0,0,z),r,h,2,n,title)
def jewel(mat,r,z,h,n=10,title='Gem'):
    shape(title,mat,[[at(r*s,i*360/n,z+h*u)for i in range(n)] for s,u in [(.55,-.48),(1,-.08),(.87,.26),(.44,.48)]])
def jewelat(m,r,t,z,d,h,n=7):
    beam('Stud',m,at(r,t,z-.03),at(r,t,z+h),d,d*.69,n)
def make(k):
    j=k%3
    start(name(k,'base'))
    # Vertical ferrule in the wrist frame. The canted bezel faces the eye.
    def stem(z):
        return tuple(dot(spin(axis,(18,0,24)),(0,0,z)) for axis in (X,Y,Z))
    beam('Shoe','p',stem(-4.32),stem(-1.02),1.12,1.51,12)
    beam('Ferrule','b',stem(-1.78),stem(-1.1),1.42,1.69,12)
    beam('Trim','t',stem(-1.41),stem(-1.22),1.574,1.596,12)
    disc('b',1.62,-.71,.54)
    disc('p',1.94,-.37,.51,16,'Housing')
    disc('g',2.02,-.14,.25,24 if j!=1 else 8)
    disc('b',1.69,.04,.14,16,'Underlay')
    disc('t',.33,.38,.67,10,'Axle')
    if j==0:
        arc('t',(0,0,.07),2.13,1.67,.41,24,2,lip=.063,label='Tidal bezel')
        for i in range(12):
            t=30*i
            box('l' if i%3==0 else 'b',*at(1.88,t,.292),.26,.18 if i%3==0 else .068,.058,rot=(0,t,0),label='Hour')
        for t in range(0,360,120):
            arc('w',(0,0,-.12),2.26,2,.2,7,2,t+6,t+114,.05,'Wave')
    if j==1:
        arc('p',(0,0,.09),2.02,1.66,.32,16,2,lip=.064)
        for t in range(0,360,45):
            box('t' if t%90 else 'g',*at(1.97,t,.05),.51,.97,.61,.12,(0,t,0),'Jaw')
            box('l' if t%90==0 else 'p',*at(1.95,t,.366),.21,.57,.06,rot=(0,t,0),label='Thermometer')
    if j==2:
        arc('p',(0,0,.04),2.05,1.59,.32,20,2)
        for t in range(0,360,90):
            arc('t',(0,0,.15),2.1,1.75,.37,5,2,t+11,t+79,.07,'Meridian')
            arc('l',(0,0,.33),1.966,1.855,.06,4,2,t+20,t+70,label='Thread')
            plate('w',t,[(1.62,0),(1.93,-.26),(2.38,0),(1.93,.26)],.21,.35,'Lug')
            jewelat('g',1.96,t,.382,.121,.05,4)
    if k>=3:
        for t in range(0,360,60):
            a=t+15
            plate('t',a,[(1.8,-.185),(2.23,-.2),(2.42,0),(2.23,.2),(1.8,.185)],.155,.49,'Crown')
            jewelat('l',2.151,a,.391,.132,.082,4)
    start(name(k,'dial'))
    if j==0:
        for t in range(0,360,60):
            plate('w',t,[(.31,0),(1,-.44),(1.45,-.28),(1.55,0),(1.45,.28),(1,.44)],.09,.24,'Scallop')
            plate('g',t,[(.52,0),(1.23,-.144),(1.41,0),(1.23,.144)],.242,.12,'Rib')
            jewelat('b',1.21,t,.302,.11,.07)
        disc('t',.79,.205,.29)
        jewel('l',.666,.446,.79,14,'Dawn pearl')
        jewelat('w',.26,147,.767,.105,.061,7)
    if j==1:
        for t in range(0,360,120):
            plate('g',t,[(.11,-.18),(.87,-1.12),(1.39,-.52),(1.42,.27),(.62,.16)],.057,.306,'Impeller')
            plate('b',t,[(.5,-.32),(.883,-.921),(1.282,-.5),(1.306,.144),(.74,.04)],.225,.12,'Enamel')
            for i in range(2):
                box('t',*at(.994+i*.19,t-17,.297),.089,.571,.057,rot=(0,t,0),label='Vent')
            jewelat('l',1.09,t-39,.295,.101,.054,6)
        disc('p',.695,.167,.336,6)
        disc('t',.554,.371,.197,6)
        disc('l',.355,.486,.133,6)
        box('w',0,0,.561,.437,.09,.06)
    if j==2:
        arc('w',(0,0,.144),1.24,1.101,.172,20,2,label='Halo')
        for t in range(0,360,90):
            plate('t',t,[(.03,-.372),(1.516,0),(.03,.372)],.225,.27,'Compass')
            plate('l',t,[(.32,-.171),(1.309,0),(.32,.171)],.364,.047,'Filament')
            jewelat('w',1.17,t+45,.196,.165,.216,7)
        disc('g',.542,.318,.26,8)
        jewel('l',.384,.564,.59)
def export():
    OUT.mkdir(parents=True,exist_ok=True)
    for k in range(6):
        make(k)
        for part in ('base','dial'):
            key=name(k,part)
            lines=[' '.join(map(str,palette(k)[m]))+' '+' '.join(format(v,'.3f') for v in a+c+b)for m,a,b,c in triangles(library[key])]
            print(key,len(lines))
            (OUT/(key+'.tri')).write_bytes(('\n'.join(lines)+'\n').encode())
if __name__=='__main__':export()
