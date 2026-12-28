"""Foundation receiver retrofit. Local mesh helpers adapted from our Highline and Vector libraries."""
from pathlib import Path
from collections import Counter,defaultdict
import math,sys
from math import sin,cos,pi,tau,radians,sqrt
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
ROOT=next(q for q in (HERE,*HERE.parents) if (q/'Content'/'Models'/'rifle_mag.tri').exists())
LEGACY=ROOT/'Content'/'Models'
STAGED=ROOT/'Saved'/'Highline'/'Runtime'/'Content'/'Models'
GLOVE=LEGACY if (LEGACY/'rifle_frame.tri').exists() else STAGED
PHOTOS=HERE
SRC=LEGACY
PALETTE=dict(black='171f2a',void='0b111a',steel='a9b7bf',gun='374658',gray='607183',white='e4dfcb',orange='ff6532',gold='ffb739',ice='37faff',red='ff252e',brass='c38140')
PALETTE={name:tuple(bytes.fromhex(code)) for name,code in PALETTE.items()}
PALETTE.update(graph=PALETTE['gun'],silver=PALETTE['steel'])

RIGHT=(-6.,4.,-9.)
TRIGGER=(7.,-.55,3.2)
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
def smooth(a,b,t):
    t=max(0,min(1,(t-a)/(b-a)))
    return t*t*(3-2*t)
def data(name,folder=SRC):
    path=folder/(name+'.tri')
    if not path.exists():return []
    return path.read_bytes().splitlines()
def deserialize(rows):
    for row in rows:
        v=row.split()
        yield (tuple(map(int,v[:3])),*(tuple(map(float,v[i:i+3])) for i in (3,9,6)))
def key(row):
    t=row.split()
    return tuple(map(int,t[:3]))+tuple(map(float,t[3:]))
def bounds(rows):
    return [(min(values),max(values)) for values in zip(*(v for _,*tri in rows for v in tri))]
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
    pts=[polar(p,r,a+(b-a)*i/n,x,axis) for i in range(n+int(not closed)) for x,r in profile]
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
def bolt(p,normal=Y,r=.39,m='steel'):
    # Recessed dark counterbore, hex head and slot.
    beam('Pocket','black',add(p,mul(normal,-.08)),add(p,mul(normal,.071)),r,None,8)
    beam('Bolt',m,add(p,mul(normal,.061)),add(p,mul(normal,.122)),r*.71,None,6)
    u=X if normal[0]==0 else Y
    panel('Drive','black',add(p,mul(normal,.126)),u,cross(normal,u),r*.78,r*.19,.018,0)
def slant(mat,x,y,z,n,stride,rise,w=.41,angle=24):
    for j in range(n):box(mat,x+j*stride,y,z,w,.082,rise,rot=(angle,0,0),label='Hash')
def scale(mat,x,y,z,count,space,axis=0,w=.1):
    for j in range(count):
        k=.53 if j%4==0 else .28
        if axis==0:box(mat,x,y+j*space,z+k/2,.084,w,k,label='Scale')
        elif axis==1:box(mat,x+j*space,y,z+k/2,w,.084,k,label='Scale')
        else:box(mat,x+j*space,y+k/2,z,w,k,.084,label='Scale')
def number(mat,x,y,z,text,h=.71):
    for j,num in enumerate(text):
        cy=y+(j-(len(text)-1)/2)*h*1.27
        bits=[119,36,93,109,46,107,123,37,127,111][int(num)]
        for k,(a,b,flat) in enumerate([(0,1,1),(-.46,.5,0),(.46,.5,0),(0,0,1),(-.46,-.5,0),(.46,-.5,0),(0,-1,1)]):
            if bits&(1<<k):box(mat,x,cy+a*h,z+b*h,.062,h*(.85 if flat else .17),h*(.175 if flat else .79),label='Digits')
def faceplate(x,y,z,width,height,c,code,h=.57):
    box('steel',x+.36,y,z,1,width+.36,height+.34,.14,label='Widget')
    box('black',x-.12,y,z,.3,width,height,.11,label='Glass')
    number(c,x-.32,y,z,code,h)
    for s in sides:
        bolt((x-.27,y+s*(width*.5-.32),z),(-1,0,0),.19)
def dial(p,r,accent,theta):
    x,y,z=p
    tube('graph',(x+.68,y,z),r*1.04,1.64,0,20)
    arc('steel',p,r,r*.82,.65,20,lip=.12)
    tube('black',(x-.17,y,z),r*.83,.25,0,20)
    for j in range(15):
        a=221-j*18.7
        u=polar(p,r*.69,a,-.346)
        box(accent if j>11 else 'silver',*u,.084,r*(.21 if j%3==0 else .106),.091,rot=(0,0,-a),label='Ticks')
    a=polar(p,r*.61,theta,-.4)
    beam('Needle',accent,(x-.4,y,z),a,.14,.052,5)
    tube('steel',(x-.46,y,z),r*.138,.22,0,8)
def triangles(parts):
    for label,material,pts,polys in parts:
        for f in polys:
            for j in range(1,len(f)-1):yield material,pts[f[0]],pts[f[j]],pts[f[j+1]]

def split(name,folder=GLOVE):
    # Base files have no part tags. Recover connected primitive islands per material.
    bymat=defaultdict(list)
    reverse={v:k for k,v in reversed(list(PALETTE.items()))}
    for col,a,b,c in deserialize(data(name,folder)):bymat[reverse[col]].append((a,b,c))
    for mat,faces in bymat.items():
        support=defaultdict(set)
        for i,t in enumerate(faces):
            for v in t:support[v].add(i)
        remaining=set(range(len(faces)))
        while remaining:
            i=min(remaining);todo=[i];remaining.remove(i);found=[i]
            while todo:
                for v in faces[todo.pop()]:
                    for k in sorted(support[v] & remaining):
                        found.append(k);todo.append(k);remaining.remove(k)
            vs={};fs=[]
            for i in sorted(found):
                fs.append(tuple(vs.setdefault(v,len(vs)) for v in faces[i]))
            yield ('Original '+name,mat,list(vs),fs)
def bb(part):
    return [(min(q),max(q)) for q in zip(*part[2])]

