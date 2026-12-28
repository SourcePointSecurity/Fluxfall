"""Skyvault studio. Meters expressed as centimeters. +X outward, +Y right, +Z up."""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians,hypot
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
names=('fair','bath','pear','ink')
titles=('Vermilion Fair','Limestone Baths','Cloud Orchard','Ink Observatory')
theme=('2c142b 76234a c83020 fa673e 1b8587 f3aa34 fbe9bc fff0ff ff355c',
       '14253b 295072 2b938e 84e4d6 a6745b e3b65b f1e6ca fff0ff ff355c',
       '172533 174745 238061 92d656 72403a f38a27 fee4a2 fff0ff ff355c',
       '0b112b 222852 464196 a080f1 80456b d39543 f5dfa1 fff0ff ff355c')
glows=('ffde6e','82fdf1','dcff7d','9ce1ff')
active=('fff8d4','fff8d4','fff8d4','fff8d4')
tags=('ink','deep','paint','edge','clay','metal','glint','lit','key')
def colors(i,preview=False):
    c=dict(zip(tags,theme[i].split()))
    if preview:c['lit']=glows[i];c['key']=active[i]
    return c
def themeof(name):return names.index(name.split('_')[1])
def filename(i,asset,low=False):return 'sky_'+names[i]+'_'+asset+('_lo' if low else '')
def stage(i,asset):
    part(filename(i,asset,low),(0,0,470 if asset=='rotor' else 0))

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
def write():
    OUT.mkdir(exist_ok=True,parents=True)
    for key,prims in models.items():
        palette=colors(themeof(key))
        lines=[]
        for mat,a,b,c in tris(prims):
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
def crown(m,x,y,z,w,d,h,r,label='Insert'):
    if low:return box(m,x,y,z,w,d,h,label)
    loft(label,m,[[(a,b,z+i*h*.5) for a,b in octo(x,y,w,d,r)] for i in sides])
def spine(m,profile,label,y=0):
    # x, half beam, lower Z, upper Z, bottom bevel and roof bevel
    rings=[]
    for x,w,lo,hi,a,b in profile:
        assert a+b<hi-lo and w>max(a,b),label
        rings.append([(x,y+t,z) for t,z in
          [(-w+a,lo),(w-a,lo),(w,lo+a),(w,hi-b),(w-b,hi),(-w+b,hi),(-w,hi-b),(-w,lo+a)]])
    loft(label,m,rings)

def sector(a=0):
    global basis
    basis=a
def lod(a,b):return b if low else a
def polar(r,a,z):return (r*cos(a),r*sin(a),z)
def column(m,rows,n=16,twist=0,tag='Tower'):
    rings=[]
    for row in rows:
        z,r,*shift=row
        x,y,w=(shift or (0,0,1))
        rings.append([(x+r*cos(tau*k/n+twist),y+w*r*sin(tau*k/n+twist),z) for k in range(n)])
    loft(tag,m,rings)
def oculus(m,p,rows,n,label='Window'):
    loft(label,m,[[(p[0]+dx,p[1]+r*cos(j*tau/n),p[2]+r*sin(j*tau/n)) for j in range(n)] for dx,r in rows])
def lens(m,p,r,depth,n,label='Gem'):
    oculus(m,p,[(-depth*.5,r*.9),(0,r),(.36*depth,r*.77),(.5*depth,r*.4)],n,label)
def radial(m,x,r,a,z,d,w,h,title='Inlay'):
    global spin
    spin=a
    # Work in a rolled plane around the center of a vertical housing.
    box(m,x,r+z*sin(a),z*cos(a),d,w,h,title)
    spin=0
def pipe(m,path,r,n=6,label='Line'):
    # Continuous mitered path using parallel-transport frames. No detached tube ends.
    rings=[];u=None
    for j,p in enumerate(path):
        first=p if j==0 else path[j-1]
        last=p if j==len(path)-1 else path[j+1]
        d=unit(sub(last,first))
        if u is None:u=unit(cross(d,X if abs(d[0])<.8 else Z))
        v=unit(cross(d,u));u=cross(v,d)
        k=r[j] if isinstance(r,(tuple,list)) else r
        rings.append([add(p,add(mul(u,k*cos(i*tau/n)),mul(v,k*sin(i*tau/n)))) for i in range(n)])
    loft(label,m,rings)
def strap(m,crosses,depth,label='Vane'):
    # Paired front and back surfaces of a swept fin, joined by a narrow thickness.
    loft(label,m,[[sub(a,depth),sub(b,depth),add(b,depth),add(a,depth)] for a,b in crosses])
def gland(x,y,z,r=6,outer='metal'):
    hub(outer,(x,y,z),r,4.7,6)
    hub('ink',(x+2.42,y,z),r*.47,1.5,6)

def axle(m,z,r,h,n=20,label='Collar'):
    hub(m,(0,0,z),r,h,lod(n,max(8,n//2)),Z,label)
def tiers(m,rows,n=20,label='Bell'):
    column(m,rows,lod(n,max(8,n//2)),tag=label)
def iris(m,z,r,w,h,n=20):
    rim(m,(0,0,z),r,w,h,lod(n,max(8,n//2)),2)

def tip(m,x,y,z,w,h,d=3,label='Lozenge'):
    plate(m,x,d,[(y-w,z),(y,z-h),(y+w,z),(y,z+h)],label,.86)
def vane(m,p,q,w,xaxis,label='Petal'):
    # Ridged patinated leaf, arched towards its normal.
    mid=mul(add(p,q),.5)
    u=unit(sub(q,p));n=unit(cross(u,xaxis));v=cross(n,u)
    pts=[p,add(mid,mul(v,w)),q,add(mid,mul(v,-w)),add(mid,mul(n,w*.35)),add(mid,mul(n,-w*.18))]
    solid(label,m,pts,[(4,j,(j+1)%4)for j in range(4)]+[(5,(j+1)%4,j)for j in range(4)])
def ico(m,p,r,axis=Z,n=8):
    beam(m,add(p,mul(axis,-r*.56)),p,r*.63,r,n,'Knot')
    beam(m,p,add(p,mul(axis,r*.56)),r,r*.63,n,'Knot')
def shell(m,rows,x,y,n=10,label='Clay'):
    column(m,[(z,r,x,y,w)for z,r,w in rows],n,tag=label)
def stripe(m,x,y,z,h,d=3):
    plate(m,x,d,[(y-6,z-h/2),(y+1,z-h/2),(y+6,z+h/2),(y-1,z+h/2)],'Chisel')
def diamond(m,x,y,z,r,h,d=6):
    pts=[(y-r,z),(y,z+h),(y+r,z),(y,z-h)]
    loft('Diamond',m,[[(x+u,y+(a-y)*s,z+(b-z)*s) for u,s in [(-d/2,1),(d/2,1),(d/2,.69),(-d/2,.69)]]for a,b in pts],True)
def fruit(x,y,z,r,light=False,slim=False):
    # A pinched neck sits high over a heavy, off-centre belly.
    shell('metal',[(z+r*h,r*w,f) for h,w,f in ([(-1.18,.45,1),(-.61,.99,1),(.08,.85,.97),(1.12,.41,1)] if low or slim else [(-1.19,.38,1),(-.98,.76,1),(-.49,1,1),(.06,.91,.96),(.46,.64,.93),(.96,.5,1),(1.14,.34,1)])],x,y,6 if low or slim else 12,'Fruit')
    if not low:
        beam('clay',(x,y,z+r),(x,y-r*.2,z+1.56*r),r*.117,r*.074,5)
        vane('edge',(x,y,z+r*1.26),(x+r*.12,y+r*1.19,z+r*1.51),r*.29,Z)
        if not slim:
            rim('glint',(x,y,z-.46*r),r*1.034,r*.15,r*.09,12,2)
            rim('lit' if light else 'clay',(x,y,z-.61*r),r*1.031,r*.15,r*.076,12,2)
def lantern(x,y,z,r,m='paint',simple=False):
    shell(m,[(z+r*h,r*w,1)for h,w in [(-1.12,.62),(-.42,1),(.56,1),(1.08,.61)]],x,y,6 if low or simple else 9,'Pleated lantern')
    if not low:
        for s in sides:
            hub('metal',(x,y,z+r*1.08*s),r*.73,r*.24,5,Z)
        if not simple:
            hub('lit',(x,y,z+r*.09),r*1.028,r*.22,9,Z)
            beam('deep',(x,y,z-r*1.06),(x,y,z-r*1.98),r*.08,r*.17,5)
def fish(m,x,y,z,r):
    plate(m,x,.21*r,[(y-.94*r,z),(y-.1*r,z+.58*r),(y+.7*r,z+.13*r),(y+.66*r,z-.2*r),(y-.13*r,z-.55*r)],'Fish')
    plate(m,x,.24*r,[(y+.39*r,z),(y+1.14*r,z+r*.56),(y+1.14*r,z-r*.56)],'Tail')
    hub('ink',(x+r*.116,y-.35*r,z+.08*r),r*.114,r*.14,6)
def clockface(x,y,z,r,n=12,fill='deep'):
    hub(fill,(x,y,z),r*.99,9,18)
    rim('metal',(x+5,y,z),r,r*.09,6,18)
    for j in range(n):
        a=tau*j/n
        beam('glint' if j%3 else 'lit',(x+5,y+.86*r*cos(a),z+.86*r*sin(a)),(x+5,y+.68*r*cos(a),z+.68*r*sin(a)),r*.041,n=4)
    tip('edge',x+7,y,z,r*.11,.7*r,5)
    tip('glint',x+8.5,y,z,r*.73,r*.12,5)
    hub('metal',(x+9,y,z),r*.16,7,8)
def medallion(i,x=0,y=0,z=0,r=22,standalone=False):
    # Motifs drawn in the YZ plane, shallow enough to mount on the control disk.
    def yz(u,v):return y+r*u,z+r*v
    def sheet(m,j,pts):
        plate(m,x+j*r*.036,.095*r,[yz(u,v)for u,v in pts],'Route emblem',.96)
    if standalone:
        hub('ink',(x-r*.092,y,z),r*1.22,r*.23,32)
        hub('deep',(x-r*.012,y,z),r*1.13,r*.142,32)
        rim('metal',(x-.02*r,y,z),r*1.22,r*.091,r*.24,32)
        rim('glint',(x+.04*r,y,z),r*1.09,r*.033,r*.15,32)
        for j in range(12):
            h=tau*j/12
            tip('glint',x+.11*r,y+r*1.168*cos(h),z+r*1.168*sin(h),r*.041,r*.052,r*.09)
    if i==0:
        tip('paint',x+1,y,z,.79*r,.957*r,3)
        for s in sides:
            sheet('metal',3,[(0,.14),(.89*s,.49),(.66*s,-.12),(0,-.28)])
            sheet('glint',5,[(s*.23,.09),(.76*s,.33),(.58*s,.04)])
            sheet('edge',4,[(0,-.13),(s*.58,-.67),(s*.16,-.53)])
        tip('glint',x+.19*r,y,z+r*.08,r*.184,.68*r,3)
    elif i==1:
        for j in range(-3,4):
            u=j*.42
            def at(s,h):return (s*sin(h),s*cos(h)-.53)
            sheet('glint' if j%2==0 else 'edge',3+(j%2),[at(.19,u-.18),at(1.01-.071*abs(j),u-.19),at(1.08-.063*abs(j),u),at(1.01-.071*abs(j),u+.19),at(.19,u+.18)])
        tip('metal',x+.21*r,y,z-.51*r,r*.42,.19*r,3)
        hub('lit',(x+.22*r,y,z-.16*r),.172*r,.147*r,10)
    elif i==2:
        sheet('metal',3,[(-.51,-.29),(-.29,.21),(-.16,.47),(.16,.47),(.49,-.16),(.41,-.54),(.24,-.73),(-.21,-.73),(-.44,-.59)])
        for s in sides:sheet('edge',4,[(0,.43),(.36*s,.8),(.71*s,.64),(.31*s,.44)])
        tip('glint',x+r*.19,y-r*.288,z-r*.25,r*.091,.235*r,3)
    else:
        rim('metal',(x+r*.12,y,z),r*.74,r*.084,r*.135,16)
        rim('edge',(x+r*.16,y+r*.14,z+r*.2),r*.49,r*.064,r*.09,16)
        for j in range(4):
            a=j*tau/4+.38
            pts=[(u*cos(a)-v*sin(a),u*sin(a)+v*cos(a))for u,v in [(0,.86),(.159,.01),(-.159,.01)]]
            sheet('glint',4,pts)
        hub('metal',(x+r*.21,y,z),r*.211,.18*r,10)
    if standalone:
        hub('metal',(x-r*.06,y,z+r*1.2),r*.18,r*.29,10)
        rim('metal',(x,y,z+r*1.378),r*.188,r*.07,r*.13,18)



def foot(i):
    tiers('deep' if i!=1 else 'clay',[(0,238),(35,238),(48,215),(64,211)],20,'Apron')
    tiers(('deep','glint','clay','deep')[i],[(54,184),(79,175),(239,155),(294,147)],16,'Silo')
    if low:return
    for z,r,h in [(13,241,9),(71,194,18)]:
        iris('metal' if z!=46 else 'ink',z,r,15,h,12)
    for j in range(8):
        sector(tau*j/8)
        # Separate keyed wear plates, threshold dots and fasteners.
        face('ink',232,0,24,15,97,16,0,'Panel seam')
        for s in sides:
            hub('metal',(240,s*37,24),4,5,6)
        box('lit' if j%3==0 else 'edge',240,0,24,3,39,5)
    sector()
def parasol(z,r,h,n):
    for j in range(n):
        a=tau*j/n;b=tau*(j+1)/n
        parts=([(.05,1),(.68,.58),(1,0)] if low else [(.04,1),(.47,.79),(.81,.44),(1,0)])
        strap('glint' if j%4==0 else 'paint' if j%2 else 'edge',
            [(polar(r*q,a,z+h*t),polar(r*q,b,z+h*t))for q,t in parts],(0,0,5),'Starched cloth')
        if not low:
            pipe('metal',[polar(r*q,a,z+h*t+5)for q,t in parts],3,4,'Bamboo rib')
            strap('metal',[(polar(r*q,a+.012,z+h*t+6),polar(r*q,b-.012,z+h*t+6)) for q,t in [(.87,.292),(.91,.186)]],(0,0,1.5),'Skirt')
            sector((a+b)*.5)
            y=r*sin(pi/n)-2;x=r*cos(pi/n)
            plate('paint' if j%2==0 else 'deep',x,8,[(-y,2+z),(y,z+2),(y*.73,z-21),(0,z-43),(-y*.73,z-21)],'Scallop')
            tip('glint',x+4,0,z-17,y*.31,13,3)
            beam('clay',(0,0,z-51),(x-4,y,z+1),4.2,n=5)
            sector()
    axle('metal',z+h-5,.12*r,37,12)
def bird(x,y,z,w,m='paint',large=True):
    def p(mat,dx,pts):
        plate(mat,x+dx*w,.094*w,[(y+a*w,z+b*w) for a,b in pts],'Kite skin')
    p('edge',0,[(0,-.77),(-.33,.13),(0,.87),(.33,.13)])
    for s in sides:
        p(m,.031,[(0,.24),(.94*s,.6),(.71*s,-.17),(.13*s,-.32)])
        p('metal',.044,[(.04*s,-.13),(.54*s,-.83),(.17*s,-.66)])
        if not low:
            p('glint',.089,[(.19*s,.16),(.81*s,.46),(.57*s,.02)])
            if large:
                p('deep',.081,[(.23*s,-.015),(.64*s,-.06),(.57*s,-.13)])
                beam('metal',(x,y,z+.2*w),(x,y+.96*w*s,z+.61*w),w*.028,n=5)
                beam('metal',(x,y,z+.2*w),(x,y+.71*w*s,z-.15*w),w*.022,n=4)
                hub('lit',(x+.15*w,y+.32*w*s,z+.18*w),w*.055,w*.057,7)
    tip('glint',x+.095*w,y,z+w*.09,w*.124,w*.65,w*.126)
    if large:
        for s in sides:
            def at(a,b,c):return (x+w*a,y+s*b*w,z+c*w)
            path=[(-.01,.26,-.55),(-.05,.42,-1.07),(-.29,.65,-1.53),(-.86,.47,-1.91),(-1.09,.19,-2.076)]
            strap('paint' if s==1 else 'clay',[(at(a,b-.081,c),at(a,b+.081,c))for a,b,c in path],(w*.019,0,0),'Streamer')
def fairbase():
    foot(0)
    tiers('paint',[(94,148),(178,177),(247,158),(297,128),(334,96)],16,'Lacquered drum')
    for j in range(lod(8,4)):
        sector(tau*j/lod(8,4))
        beam('deep',(196,0,58),(187,0,268),16,12,lod(7,4))
        if low:
            face('clay',192,0,166,21,70,124);tip('lit',205,0,166,24,28,6);continue
        hub('metal',(195,0,76),21,22,8,Z)
        for z in [113,225]:
            hub('metal',(193 if z<150 else 189,0,z),17,12,8,Z)
        face('ink',183,0,164,18,71,128,14,'Kiosk')
        face('clay',193,0,162,7,56,113,12)
        for h in range(4):box('deep',196,0,119+h*22,6,49,7)
        tip('metal',201,0,166,32,40,7)
        tip('paint',205,0,166,23,31,5)
        tip('lit',208,0,166,7,17,4)
        wire=[(189,0,254),(211,0,290),(244,0,332)]
        pipe('deep',wire,9,5)
        beam('metal',(206,0,283),(208,66,357),4,n=5)
    sector()
    axle('clay',354,58,218,12)
    parasol(341,284,104,lod(16,8))
    axle('deep',449,79,38,14)
    if low:
        for j in range(6):
            sector(tau*j/6);beam('glint',(242,0,263),(242,0,360),23,16,n=5)
        sector();axle('metal',87,190,20,16);axle('metal',334,278,17,16);return
    for j in range(8):
        sector(tau*(j+.5)/8)
        beam('metal',(245,0,365),(245,0,279),4,n=4)
        lantern(245,0,261,26,'glint' if j%2 else 'paint',True)
    sector()
    iris('lit',455,84,13,9)
def fairrotor():
    axle('metal',480,75,20,16)
    tiers('deep',[(484,61),(541,65),(569,24),(868,16),(900,5)],12,'Mast')
    parasol(621,166,124,lod(12,6))
    for j in range(3):
        sector(tau*j/3)
        beam('deep',(0,0,521),(228,0,645),12,7,lod(7,4))
        beam('metal',(228,0,639),(262,0,738),7,4,lod(6,4))
        bird(257,0,748,126,'paint')
        if low:continue
        pipe('metal',[(0,0,608),(190,0,583),(258,0,726)],3.52,5)
        beam('metal',(254,0,789),(0,0,837),3.5,n=4)
        lantern(191,0,551,28,'clay')
        beam('deep',(191,0,577),(191,0,610),3,n=5)
        for h in range(5):
            x=65+h*36
            band('clay' if h%2 else 'glint',0,4,[(x-13,837-.185*x),(x+13,835-.185*x),(x-1,803-.182*x)],'Pennon')
    sector()
    column('paint',[(837,9),(872,41),(920,7)],lod(10,5),tag='Finial')
    if not low:
        axle('lit',878,42,12,10)
        rim('metal',(0,0,879),54,6,6,18)
        for s in sides:beam('metal',(0,0,879),(0,53*s,879),5,n=5)


def voussoir(x,y,z,outer,inner,a,b,d,m,tag='Voussoir',bevel=0):
    pts=[(y+r*cos(t),z+r*sin(t))for r,t in [(inner,a),(outer,a),(outer,b),(inner,b)]]
    plate(m,x,d,pts,tag,1-bevel)
def bathbase():
    foot(1)
    tiers('paint',[(63,158),(202,164),(241,179),(261,189)],16,'Cistern')
    tiers('glint',[(238,136),(286,148),(313,185),(344,185)],16,'Crown')
    for j in range(8):
        sector(tau*j/8)
        shell('glint',[(46,43,1),(87,38,1),(102,26,1),(291,25,1),(317,37,1)],215,0,lod(10,5),'Column')
        if low:
            sector(tau*(j+.5)/8);hub('lit',(166,0,187),38,32,6);continue
        for z,r,m in [(64,48,'clay'),(109,28,'paint'),(303,32,'paint')]:
            hub(m,(215,0,z),r,13,7,Z)
        crown('glint',215,0,317,88,86,38,10)
        face('clay',256,0,318,11,62,21,4)
        for h in [-1,0,1]:
            tip('paint',263,h*16,318,8,8,4)
        for h in range(-1,2):
            a=h*.66
            beam('glint',(215+26*cos(a),26*sin(a),118),(215+25*cos(a),25*sin(a),279),4.51,n=5)
        sector(tau*(j+.5)/8)
        face('ink',172,0,173,39,90,139,0,'Recess')
        rim('metal',(196,0,187),49,13,13,10)
        hub('lit',(198,0,187),36,11,8)
        box('glint',195,0,115,53,105,24)
        for s in sides:
            box('clay',186,51*s,157,27,11,93)
        # Overhead wave, trapezoids with deliberate grout gaps.
        for h in range(7):
            a=h*pi/7
            voussoir(203,0,239,92,67,a+.013,a+.427,58,'edge' if h%3 else 'glint')
    sector()
    tiers('glint',[(331,229),(350,278),(374,268)],24,'Tazza')
    tiers('paint',[(371,266),(397,219),(415,188)],24,'Pool')
    axle('glint',426,101,83,16)
    if not low:
        iris('clay',350,282,24,17,20)
        iris('metal',371,273,11,11,24)
        iris('lit',407,204,16,10,24)
        for j in range(24):
            sector(tau*j/24)
            face('paint',272,0,348,16,34,18,0,'Tessera')
            tip('edge',282,0,348,11,8,6)
    sector()
def bathrotor():
    axle('metal',481,96,22,16)
    tiers('edge',[(488,81),(529,63),(609,34),(760,29),(791,43)],14,'Pressure column')
    # Shell fountain. Vertical fan with separated stepped flutes and dropped pearls.
    for j in range(-4,5):
        a=j*.33
        h=346-10*abs(j)**1.8
        s=sin(a);c=cos(a)
        def fanpt(r,u):return (r*s+u*c,532+r*c-u*s)
        plate('paint' if j%2==0 else 'glint',0,56+j%2*3,[fanpt(35,-4),fanpt(h*.86,-h*.153),fanpt(h,-h*.08),fanpt(h,h*.08),fanpt(h*.86,h*.153),fanpt(35,4)],'Flute',.92)
        if low:continue
        for side0 in sides:
            p=(28*side0,*fanpt(h*.67,0))
            beam('metal',(29*side0,*fanpt(59,0)),(29*side0,*fanpt(h*.883,0)),7.4,11,7,'Stamen')
            tip('glint' if j%2==0 else 'paint',32*side0,*fanpt(h*.908,0),h*.066,h*.061,10)
        if abs(j)==4:
            for t in range(3):
                x=97+t*41;y=(141+t*25)*(1 if j>0 else -1)
                pipe('edge' if t%2 else 'paint',[(0,0,506),(x*.42,y*.63,657),(x*.77,y*.94,678),(x,y,611),(x,y,527)],lod(9,5),6)
                shell('lit',[(501,9,1),(518,21,1),(541,12,1)],x,y,8,'Foam')
    lens('glint',(0,0,567),95,160,lod(16,8))
    rim('metal',(0,0,546),72,18,177,lod(20,8))
    if low:
        for side0 in sides:
            beam('edge',(42,67*side0,591),(107,193*side0,630),12,n=4);beam('edge',(107,193*side0,630),(107,193*side0,531),12,n=4);hub('lit',(107,193*side0,531),21,35,5,Z)
        rim('metal',(0,0,702),206,24,44,12,0,(.06,pi-.06));hub('lit',(0,0,546),49,200,8)
    if not low:
        for s in sides:
            lens('lit',(91*s,0,546),54,46,12)
        rim('glint',(0,0,702),201,19,35,28,0,(.062,pi-.062))
        for j in range(16):
            a=j*pi/16+.02
            voussoir(3,0,702,212,188,a,a+.16,44,'metal' if j%2 else 'clay')
        tip('metal',27,0,897,28,34,33)


def pearbase():
    foot(2)
    tiers('deep',[(67,167),(104,162),(180,151),(274,146),(305,132),(403,82),(469,66)],13,'Mother root')
    axle('metal',385,111,39,14)
    for j in range(lod(8,5)):
        sector(tau*j/lod(8,5))
        path=[(231,0,26),(203,0,67),(186,13,113),(169,43,268),(116,40,319),(65,0,422)]
        pipe('clay' if j%2 else 'paint',path,[36,45,36,39,42,48],lod(8,4),'Aerial root')
        if low:
            vane('edge',(177,17,159),(289,-51,310),66,X);vane('edge',(179,24,58),(294,0,190),42,Y);continue
        pipe('metal',[(229,32,43),(183,39,143),(194,66,257),(136,69,329),(62,46,405)],7,6,'Grafting brace')
        for k in range(4):
            a=179+26*k
            vane('edge' if k%2==0 else 'paint',(177,17,157+k*21),(a,-34-14*k,220+43*k),24,(1,0,.11))
        for k in range(3):
            p=(190+k*18,6,71+k*8)
            vane('glint' if k==0 else 'edge',p,(258+k*18,2,213-k*37),36,Y,'Jack leaf')
        sector(tau*(j+.5)/8)
        beam('ink',(127,0,283),(210,0,366),17,n=6)
        beam('metal',(193,0,337),(194,0,255),6,n=7)
        hub('lit',(194,0,257),13,41,8,Z)
        hub('metal',(194,0,232),16,19,8,Z)
        beam('clay',(196,0,343),(229,11,410),29,45,7)
        vane('edge',(193,0,359),(301,31,369),57,Y)
        vane('paint',(191,0,352),(268,-59,440),45,Y)
    sector()
    if not low:
        for z,r in [(379,113),(406,108),(452,81)]:iris('glint',z,r,19,12)
def pearrotor():
    axle('metal',481,78,22,16)
    column('clay',[(489,65),(562,39),(699,57),(774,38),(849,23)],lod(12,6),tag='Tree')
    for j in range(6):
        sector(tau*j/6)
        h=31*(j%2)
        ends=[(0,0,552),(69,0,634),(98,17,721-h),(191,0,769-h),(255,3,754-h)]
        pipe('clay',ends,[38,37,31,22,14],lod(8,4),'Branch')
        shell('paint' if j%2 else 'deep',[(705-h,44,.99),(747-h,104,1.12),(817-h,95,.95),(848-h,53,.76)],188,0,lod(10,5),'Pruned crown')
        fruit(221,0,608-h,55 if j%2 else 68,True)
        beam('glint',(217,0,761-h),(221,0,654-h),7,5,lod(6,4))
        if low:
            tip('lit',276 if j%2 else 288,0,583-h,27,14,13)
            vane('edge',(186,0,754-h),(319,40,813-h),67,Y);continue
        for k in range(4):
            a=.72*k-1
            p=(183,0,752-h)
            q=(211+117*cos(a),141*sin(a),813-h-13*k)
            vane('edge' if k%2 else 'paint',p,q,44,Y)
            beam('clay',p,q,4,1.5,5,'Vein')
        p=(213,0,792-h)
        for k in range(5):
            a=k*.74-1.4
            vane('edge' if k%2==0 else 'paint',p,(211+88*cos(a),96*sin(a),849-h+7*k),48,Y)
        if j%2==0:
            pipe('metal',[(247,-53,755),(265,-67,718),(280,-73,608),(266,-42,550)],6,6,'Gravity tendon')
            beam('glint',(278,-67,585),(210,0,552),4.7,n=4)
            for k in range(3):
                vane('paint',(260,-68,681-k*26),(302,-96,634-k*37),20,Y)
    sector()
    shell('edge',[(783,99,1),(831,152,1),(890,131,1),(915,62,1)],0,0,lod(12,6),'Tree crown')
    if not low:
        for j in range(10):
            sector(tau*j/10)
            vane('paint',(0,0,837),(178,29,890),74,Y)
            vane('glint' if j%3==1 else 'edge',(0,0,855),(118,-31,934),41,Y)
        sector()
def inkbase():
    foot(3)
    tiers('ink',[(45,181),(174,155),(268,178),(324,196)],16,'Azimuth table')
    for j in range(lod(10,5)):
        sector(tau*j/lod(10,5))
        band('paint',0,66,[(139,51),(233,72),(194,252),(154,309),(128,204)],'Rib')
        if low:continue
        beam('metal',(220,0,98),(178,0,286),8,n=6)
        hub('metal',(196,0,186),27,33,10)
        hub('ink',(214,0,186),19,10,10)
        tip('lit',220,0,187,10,15,6)
        sector(tau*(j+.5)/10)
        face('clay',159,0,166,22,61,133,14,'Scale field')
        for h in range(6):
            box('glint',171,6,115+h*19,6,39 if h%2 else 23,4)
        beam('metal',(175,-22,108),(174,-22,218),4,n=5)
    sector()
    tiers('deep',[(288,186),(324,246),(349,239),(371,151),(397,109),(429,103),(464,156)],20,'Desk')
    axle('metal',455,159,28,18)
    if low:
        iris('metal',329,250,22,23,20)
        for j in range(5):
            sector(tau*j/5);hub('lit',(214,0,186),22,46,5)
        sector();return
    iris('metal',327,251,31,15,24)
    iris('metal',350,246,17,11,24)
    for j in range(24):
        sector(tau*j/24)
        box('ink',244,0,327,18,51,17)
        tip('lit' if j%3==0 else 'metal',253,0,328,18,8,4)
        beam('clay',(136,0,382),(162,0,454),11,6,6)
    sector()
    iris('ink',460,159,17,12)
def inkrotor():
    axle('deep',478,161,16,18)
    for s in sides:
        band('metal',s*110,33,[(-34,481),(34,481),(16,657),(-17,672)],'Arch')
        beam('paint',(0,122*s,489),(0,221*s,668),26,16,lod(8,4))
    z=708
    rim('metal',(0,0,z),207,21,48,lod(28,14))
    rim('paint',(0,0,z),184,27,34,lod(28,12))
    rim('edge',(10,47,z+8),111,14,26,lod(24,10))
    lens('lit',(23,0,z),49,119,lod(14,6))
    for j in range(lod(12,4)):
        a=j*tau/lod(12,4)
        def pt(r,t=0):return r*cos(a)-t*sin(a),z+r*sin(a)+t*cos(a)
        plate('deep' if j%2 else 'paint',-13+4*(j%2),32,[pt(24,-14),pt(181,-23),pt(168,11),pt(74,13)],'Shutter')
        if low:continue
        plate('glint' if j%3==0 else 'metal',21,9,[pt(58,-1),pt(147,8),pt(169,29)],'Rete')
        tip('lit',31,*pt(157,13),6,8,12)
        radial('deep',0,213,a,z,57,31,45)
        hub('edge',(27,*pt(211)),15,15,9)
        hub('glint',(36,*pt(211)),8,6,7)
        for k in range(3):
            radial('glint',25,194,a+.12*k+.086,z,8,19 if k==1 else 12,5)
    if low:
        axle('metal',503,132,28,14);rim('metal',(49,0,z),53,13,16,10)
        for j in range(8):
            a=tau*j/8+.13;beam('glint',(42,17*cos(a),z+17*sin(a)),(13,190*cos(a),z+190*sin(a)),7,n=4)
    if not low:
        for j in range(12):
            a=tau*j/12+.27
            x=46 if j%2 else 41
            for r in [121,133,144]:
                radial('glint',x,r,a,z,4,6,8)
            beam('clay',(x-5,111*cos(a),z+111*sin(a)),(x-6,172*cos(a),z+172*sin(a)),6,n=4)
            beam('metal',(12,170*cos(a),z+170*sin(a)),(x-4,170*cos(a),z+170*sin(a)),6,n=5)
        rim('metal',(35,0,z),68,8,13,20)
        rim('metal',(47,0,z),51,7,16,20)
        for j in range(8):
            a=j*pi/4+.27
            beam('glint',(51,25*cos(a),z+25*sin(a)),(44,67*cos(a),z+67*sin(a)),5,n=5)
            if j%2==0:
                beam('glint',(33,24*cos(a),z+24*sin(a)),(25,187*cos(a),z+187*sin(a)),5,n=5)
    # Horizontal baseline physically crosses the disk on both sides.
    beam('deep',(-14,-281,z),(-14,281,z),13,n=8)
    for s in sides:
        hub('metal',(-14,273*s,z),38,69,lod(12,6),Y)
        hub('lit',(-14,308*s,z),30,11,lod(10,5),Y)

def heroes():
    global low
    for i,(p,r) in enumerate(zip([fairbase,bathbase,pearbase,inkbase],[fairrotor,bathrotor,pearrotor,inkrotor])):
        for low in (False,True):
            stage(i,'base');p()
            stage(i,'rotor');r()
    low=False
def build():
    models.clear()
    heroes()
    for i in range(4):
        console(i);portal(i);awning(i);facade(i)
        for j in range(6):story(i,j)



def console(i):
    stage(i,'console')
    tiers('ink',[(0,47),(11,51),(19,48),(26,38),(39,33)],12,'Boot')
    iris('metal',17,52,7,6,12)
    column('deep',[(22,33),(41,32),(94,24),(134,17)],10,tag='Post')
    for j in range(6):
        sector(tau*j/6)
        beam(('paint','glint','clay','paint')[i],(33,0,25),(21,0,103),7.4,9.1,6)
        tip('edge',33,0,45,6,16,7)
        box('metal',27,0,81,9,9,6)
    sector()
    oculus('paint',(4,0,123),[(-37,18),(-24,34),(14,35),(20,30)],12)
    hub('ink',(24,0,123),33,17,16)
    rim('metal',(31,0,123),34,9,14,16)
    rim('key',(36,0,123),31,4,8,16)
    hub('deep',(32,0,123),25,5,18)
    hub('deep',(34,0,123),21,4.9,12)
    medallion(i,34,0,123,23)
    for j in range(8):
        a=tau*(j+.5)/8
        hub('glint',(39,24.5*cos(a),123+24.5*sin(a)),2.1,6,5)
    for s in sides:
        beam('metal',(-9,s*30,129),(-12,s*32,71),4,n=6)
        beam('metal',(-12,s*32,71),(-8,s*23,61),4,n=6)
        if i==0:
            strap('edge',[((0,s*y-4,z),(0,s*y+4,z))for y,z in [(30,118),(43,93),(44,79),(30,50)]],(2,0,0),'Tassel')
        if i==1:
            beam('glint',(0,s*29,107),(0,s*43,137),6,9,7)
            hub('edge',(0,s*42,136),7,15,6)
        if i==2:
            vane('edge',(0,s*29,110),(0,s*49,147),9,X)
            vane('paint',(0,s*26,104),(0,s*47,120),11,X)
        if i==3:
            beam('edge',(0,s*29,116),(0,s*46,148),9,2,6)
    hub('key',(-30,0,123),15,8,10)
    face('ink',29,0,71,11,23,34,3)
    tip('key',36,0,71,7,12,6)
def portal(i):
    stage(i,'portal')
    # Straight shoulder line on every entrance. No spandrel drops into the opening.
    frame=('deep','clay','clay','ink')[i]
    edge=('metal','glint','edge','metal')[i]
    box(frame,12,0,344,24,640,52,'Lintel')
    for s in sides:
        box(frame,18,292*s,181,36,78,357,'Jamb')
        face('ink',36,s*295,36,61,82,72,8)
        box(edge,52,s*291,39,32,83,12)
        face('deep',31,292*s,323,56,84,67,13)
        if i==0:
            beam('paint',(42,s*293,43),(42,s*293,348),26,n=10)
            for j in range(4):
                hub('metal',(42,s*293,86+57*j),27,11,8,Z)
            plate('clay',55,23,[(s*y,z)for y,z in [(255,240),(313,240),(326,294),(319,367),(272,368)]],'Pennant')
            tip('edge',69,s*289,308,33,61,7)
            tip('glint',75,s*289,308,22,39,7)
            tip('lit',78,s*289,308,9,22,8)
        if i==1:
            shell('glint',[(51,33,1),(81,29,1),(284,23,1),(303,32,1)],47,s*291,9)
            for j in range(-1,2):
                beam('clay',(71,s*291+13*j,79),(66,s*291+12*j,267),4,n=5)
            face('paint',60,s*291,299,39,81,42,6)
            for j in range(-1,2):tip('edge',80,s*291+22*j,299,10,14,6)
            hub('metal',(47,s*291,78),31,16,9,Z)
        if i==2:
            pipe('paint',[(51,293*s,61),(49,306*s,151),(45,274*s,237),(43,303*s,316),(46,255*s,369)],21,7,'Root')
            pipe('metal',[(60,262*s,56),(68,273*s,127),(62,307*s,218),(56,284*s,314)],6,5)
            for j in range(5):
                vane('edge' if j%2 else 'paint',(52,(301 if j==0 else 281)*s,98+j*45),(66,(250 if j%2 else 331)*s,172+j*40),14,Y)
            fruit(63,294*s,296,19,slim=True)
        if i==3:
            plate('paint',41,29,[(s*y,z)for y,z in [(253,92),(272,57),(323,118),(292,308),(264,296)]],'Shard')
            plate('edge',53,18,[(s*y,z)for y,z in [(262,117),(277,103),(294,274),(268,287)]],'Facet')
            tip('metal',57,s*291,305,37,55,14)
            tip('ink',65,s*291,305,29,43,9)
            tip('lit',71,s*291,305,9,32,9)
            for j in range(7):box('glint',64,s*282,114+j*20,9,18 if j%3 else 31,5)
    if i==0:
        band('paint',0,565,[(2,352),(36,399),(81,373),(72,343)],'Fly')
        for j in range(-5,6):
            y=j*47
            plate('glint' if j%2 else 'deep',70,15,[(y-22,370),(y+22,370),(y,319)],'Tuck')
            tip('lit' if j%3==0 else 'metal',78,y,350,7,9,6)
        box('metal',42,0,394,26,588,16)
    if i==1:
        for v in (-1,0,1):
            for j in range(9):
                a=j*pi/9
                voussoir(41,v*185,318,91,58,a+.008,a+.34,38,'paint' if j%2 else 'glint')
            hub('edge',(47,v*185,333),13,10,8)
        box('metal',51,0,323,25,510,11)
        box('clay',29,0,383,25,502,47)
    if i==2:
        pipe('deep',[(46,-293,342),(51,-142,361),(46,4,336),(51,151,371),(46,294,342)],15,6)
        for j in range(-5,6):
            y=47*j
            vane('paint' if j%2==0 else 'edge',(41,y-19,352),(46,y+56,399),24,(0,-1,1))
            tip('glint',58,y,357,14,22,12)
        box('metal',28,0,358,22,557,15)
    if i==3:
        for j in range(-6,7):
            y=j*40
            tip('paint' if j%2 else 'clay',34+4*(j%2),y,359,28,39,31)
            tip('glint',54,y,359,12,23,13)
            box('edge',57,y,356,16,36,5)
    for s in sides:
        for z in [61,202,349]:
            hub('metal',(69,s*291,z),8,24.35,6)
            hub('ink',(82,s*291,z),4.7,5,6)
        for z in [109,148,187]:
            box('ink',42,s*260,z,17,18,24)
            tip('lit' if z==148 else edge,52,s*260,z,7,9,8)
        face('ink',61,s*167,334,29,131,22,6)
        face('lit',75,s*167,334,13,108,9,3)
def awning(i):
    stage(i,'awning')
    # Entirely above the doorway. Undersides are visible from the player lane.
    for s in sides:
        box('deep',13,s*252,82,26,31,141)
        beam('metal',(12,s*252,19),(198,s*252,89),9,13,6)
        beam('ink',(17,s*252,147),(218,s*252,96),7,n=6)
        beam('deep',(31,s*252,31),(48,177*s,118),7,n=5)
    box('deep',16,0,138,32,574,32)
    box('ink',193,0,94,32,582,19)
    if i==0:
        for j in range(-5,6):
            y=j*57
            band('edge' if j%2 else 'glint',y,56,[(12,164),(93,148),(227,98),(221,85),(12,142)],'Striped fabric')
            plate('paint',221,11,[(y-27,98),(y+27,98),(y+18,71),(y,63),(y-19,71)],'Fringe')
            if j%2==0:
                beam('metal',(197,y,97),(197,y,45),4,n=4)
                lantern(197,y,43,19,'glint' if j==0 else 'paint',True)
            else:tip('lit',227,y,81,11,13,6)
        beam('metal',(232,-325,91),(232,325,91),6,n=7)
    if i==1:
        for j in range(-4,5):
            y=j*69
            band('glint' if j%2 else 'edge',y,68,[(16,136),(27,161),(222,120),(234,97),(213,88)],'Tile')
            face('paint',221,y,91,32,66,51,9)
            tip('metal',236,y,94,21,18,6)
            beam('clay',(41,y,135),(204,y,93),8,n=6)
            if not j%2:
                rim('glint',(202,y,74),31,9,38,7,0,(pi,2*pi))
                hub('lit',(211,y,68),11,24,8)
    if i==2:
        for j in range(-5,6):
            y=54*j
            beam('clay',(12,y,145),(211,y,103),10,n=5)
            vane('edge' if j%2 else 'paint',(0,y,141),(240,y-11,106),53,Y)
            vane('paint' if j%2 else 'edge',(137,y,123),(226,y+18,71),36,Y)
            if j%2:
                beam('glint',(178,y,108),(178,y,56),4,n=5)
                fruit(178,y,44,24,slim=True)
                hub('lit',(178,y,41),25,5,7,Z)
    if i==3:
        for j in range(-5,6):
            y=j*57
            band('paint' if j%2 else 'deep',y,56,[(17,160),(175,131),(231,104),(185,86),(15,135)],'Slide')
            beam('metal',(21,y,133),(213,y,87),5,n=5)
            tip('edge',214,y,88,23,53 if j%2 else 77,17)
            tip('glint',226,y,87,9,32,9)
            if j%2==0:tip('lit',232,y,94,5,16,6)
        box('metal',218,0,85,18,623,9)
    for s in sides:box('lit',111,s*252,48,91,15,12)


def facade(i):
    stage(i,'facade')
    box('ink',9.5,0,260,17,591,464,'Wall')
    for z in (24,466):
        box(('deep','glint','clay','deep')[i],22,0,z,44,618,41,'Cornice')
        box('metal',44,0,z+11,12,623,12,'Bead')
    if i==0:
        # Multi-storey festival hall with split curtains, vertical strings of lanterns and a kiosk.
        box('deep',26,0,274,48,584,57)
        for j in range(-2,3):
            y=111*j
            face('glint',23,y,382,26,99,151,12)
            for h in range(-1,2):
                box('paint',38,y+22*h,383,15,11,157)
            for z in (342,422):box('paint',39,y,z,17,108,12)
            face('clay',33,y,140,37,98,176,14)
            face('ink',56,y,156,15,81,145,8)
            for k in range(-1,2):
                plate('edge' if k else 'paint',61,16,[(y+k*26-12,219),(y+k*26+12,219),(y+k*26+11,142),(y+k*26-11,135)],'Apron')
                tip('glint',71,y+k*26,174,5,16,6)
            box('metal',57,y,87,68,109,19)
        band('paint',0,611,[(0,479),(37,539),(94,466),(89,451),(28,453)],'Fly')
        for j in range(-3,4):
            y=96*j
            beam('deep',(39,y,534),(89,y,461),5,n=5)
            beam('metal',(67,y,462),(67,y,361),4,n=4)
            lantern(68,y,346,23,'paint' if j%2 else 'lit',True)
        box('metal',57,0,244,65,603,21)
        box('lit',81,0,231,12,519,9)
    if i==1:
        # Tiled arch with a shell-shaped overflow basin. Individual stones deliberately vary in depth.
        for j in range(-1,2):
            y=j*187
            face('paint',23,y,188,26,165,279,0)
            hub('paint',(24,y,326),82,23,14)
            for t in range(9):
                voussoir(46+(t%3),y,325,99,64,t*pi/9+.011,(t+1)*pi/9-.014,31,'glint' if t%2 else 'edge')
            for k in range(4):
                a=k*53
                plate('deep',37,7,[(y-72,66+a),(y+72,61+a),(y+72,72+a),(y-72,79+a)],'Ripple')
            hub('metal',(51,y,282),46,31,12)
            hub('lit',(67,y,282),34,14,12)
            tip('glint',72,y,225,14,42,13)
            face('clay',57,y,109,72,145,47,14)
            face('glint',55,y,131,80,154,18,8)
        for j in range(4):
            y=j*187-280
            shell('glint',[(42,32,1),(96,23,1),(305,21,1),(325,32,1)],46,y,7)
            for z in (75,308):hub('clay',(46,y,z),31,13,6,Z)
        for j in range(14):
            tip('metal' if j%2 else 'paint',45,-280+j*43,472,19,22,12)
        box('clay',26,0,510,49,599,49)
    if i==2:
        # Trestle orchard racks, on a pair of climbing vine lines.
        for j in range(3):
            z=53+j*136
            box('deep',34,0,z+74,39,531,119)
            box('clay',54,0,z+29,67,562,56)
            box('metal',57,0,z+53,76,586,17)
            for h in range(-4,5):
                y=h*55+13*(j%2)
                vane('edge' if h%2 else 'paint',(64,y,z+44),(78,y+26,z+124),28,Y)
                vane('paint',(49,y,z+43),(56,y-22,z+112),18,Y)
                if (h+j)%3==0:fruit(72,y,z+74,20,slim=True)
            for h in (-2,-1,0,1,2):
                tip('lit' if h==0 else 'glint',89,h*101,z+26,21,15,6)
        for s in sides:
            pipe('clay',[(48,s*272,31),(59,s*292,192),(61,s*272,303),(49,s*289,470)],20,6,'Trunk')
            pipe('paint',[(41,s*298,49),(41,s*256,121),(61,s*264,281),(53,s*301,398),(44,s*222,485)],10,6,'Runner')
        for j in range(10):vane('edge' if j%2 else 'paint',(21,-278+j*59,461),(58,-227+j*59,537),46,Y)
    if i==3:
        # Enormous radial observatory shutters over two smaller plotting windows.
        z=295
        hub('deep',(22,0,z),199,38,24)
        rim('metal',(46,0,z),184,13,28,24)
        rim('edge',(49,0,z),126,11,32,20)
        for j in range(18):
            a=j*tau/18
            def at(r,t=0):return (r*cos(a)-t*sin(a),z+r*sin(a)+t*cos(a))
            plate('paint' if j%2 else 'clay',43+j%3,17,[at(29,-4),at(141,-23),at(160,16),at(95,27)],'Shutter')
            tip('glint',62,*at(179),11,11,8)
            tip('lit' if j%3==0 else 'metal',53,*at(99,14),7,10,7)
        lens('lit',(52,0,z),60,65,12)
        rim('metal',(65,0,z),67,13,26,16)
        for s in sides:
            face('paint',34,s*237,236,56,99,364,24)
            face('ink',62,s*237,254,16,69,237,19)
            for j in range(5):
                tip('edge',69,s*237,167+j*43,29,21,11)
                box('metal',76,s*243,167+j*43,8,42,8)
            face('metal',52,s*241,409,37,118,46,15)
        box('clay',22,0,495,34,530,52)
        tip('edge',48,0,490,44,49,28)


districts=(('Spice Ribbon','Dumpling Steps','Juniper Stage','Kite Race','Lantern Loom','Ember Arcade'),
 ('Mosaic Spring','Riven Cistern','Marble Stoa','Sunken Calder','Chalk Cascade','Pearl Arcade'),
 ('Graft Terrace','Sky Apiary','Windfall Press','Lantern Pear','Root Market','Nectar Exchange'),
 ('Orbit Index','Indigo Meridian','Glass Eclipse','Nebula Atlas','Sable Refractor','Zenith Folio'))
def story(i,j):
    stage(i,'story'+str(j))
    face('ink',8,0,147,16,432,276,22,districts[i][j])
    face('deep',17,0,150,16,415,241,15)
    for s in sides:
        face('paint',20,0,147+s*128,35,444,26,9)
        box('metal',39,0,147+s*128,7,396,6)
        face('clay',22,s*207,148,25,17,246,8)
        for h in (44,254):hub('glint',(35,s*207,h),7,6,6)
    for k in range(6):
        tip('lit' if j==k else 'ink',44,(k-2.5)*27,19,9,9,6)
    [bazaar,baths,grove,study][i](j)
def shelf(y,z,w):
    face('clay',46,y,z,68,w,13,5,'Shelving')
    box('metal',80,y,z,4,w-16,4)
def jar(x,y,z,w,h,m):
    shell(m,[(z,w*.66,1),(z+.32*h,w,1),(z+.72*h,.93*w,1),(z+h,w*.56,1)],x,y,8)
    hub('metal',(x,y,z+h),.73*w,9,8,Z)
    tip('glint',x+w*.96,y,z+h*.51,.48*w,.31*h,6)
def bazaar(j):
    if j==0:
        for k,z in enumerate((52,156)):
            shelf(0,z,370)
            for a in range(5):
                jar(48,a*70-140,z+4,25,80-14*((a+k)%3),('paint','clay','edge')[(a+k)%3])
                if (a+k)%3:
                    tip('lit',75,70*a-140,z+37,5,8,4)
    if j==1:
        for k,y in enumerate((-135,0,135)):
            shelf(y,54+26*k,114)
            for n in range(2):
                z=77+26*k+37*n
                face('edge',43,y,z,53,106,35,10)
                for s in sides:box('metal',71,y,z+11*s,5,101,6)
                for a in range(5):stripe('deep',71,y-32+16*a,z,14)
            for a in range(3):
                u=y+(a-1)*31
                shell('glint',[(z+15,13,1),(z+30,17,1),(z+47,7,1)],48,u,7,'Dumpling')
                tip('lit',49,u,z+48,10,7,13)
            vane('clay',(22,y,z+54),(25,y+32,z+87),9,Z)
    if j==2:
        for k in range(13):
            y=(k-6)*29
            h=232-17*(k%4)
            beam('clay',(34,y,55),(34,y,h),13,n=6)
            for z in [67,h-6]:hub('metal',(34,y,z),14.5,8,6,Z)
        for y,r in [(-125,47),(125,47),(0,74)]:
            hub('paint',(49,y,134),r,43,12)
            hub('glint',(68,y,134),r*.83,15,12)
            rim('metal',(72,y,134),r+1,5,8,12)
            tip('edge',76,y,134,r*.34,r*.67)
            hub('lit',(79,y,134),9,6,8)
    if j==3:
        for y,z,w in [(0,147,97),(-131,181,65),(131,122,65)]:
            bird(25,y,z,w,large=False)
            for s in sides:
                pipe('metal',[(24,y+w*.19*s,z-w*.34),(24,y+w*.73*s,z-w*.87),(27,y+w*.95*s,z-w*.78)],4,5)
                tip('lit',34,y+w*.37*s,z+.21*w,7,10,11)
        for y,z in [(-100,82),(135,218)]:
            for d in [-24,0,24]:stripe('edge',27,y+d,z,27,6)
    if j==4:
        for k in range(7):
            y=54*(k-3);z=178-35*(k%3)
            beam('metal',(48,y,265),(48,y,z+15),3,n=5)
            box('metal',34,y,257,37,10,9)
            lantern(48,y,z,23,'clay' if k%2 else 'paint')
            tip('glint',72,y,z,8,15,6)
    if j==5:
        shelf(0,60,380)
        face('ink',43,0,86,65,367,48,14)
        for k in range(9):
            y=k*40-160
            tip('lit',75,y,86,9,16,9)
            beam('metal',(45,y-12,101),(45,y+13,236),4,n=6)
            for t in range(3):
                hub(('paint','glint','edge')[(t+k)%3],(45,y-6+t*6,137+t*31),15,30,7)
def baths(j):
    if j==0:
        for a in range(13):
            y=(a-6)*29
            for b in range(6):
                tip(('glint','paint','edge','clay')[(a//3+b)%4],27,y,78+b*26+17*sin(a),13,13,6)
        for y,z in [(93,108),(-75,185)]:
            hub('ink',(30,y,z),66,7,14)
            fish('metal',38,y,z,61)
    if j==1:
        for s in sides:
            y=s*132
            shell('paint',[(54,19,1.56),(74,31,1.63),(211,31,1.63),(240,19,1.56)],47,y,9)
            for h in (79,160,210):
                face('metal',72,y,h,16,98,8,3)
            tip('edge',77,y,121,24,34,8)
            pipe('glint',[(39,y,222),(39,s*88,244),(39,s*58,230),(39,s*58,149),(39,0,149)],8)
        hub('clay',(35,0,143),55,38,14)
        clockface(56,0,143,50)
        pipe('paint',[(42,-120,70),(42,-59,70),(42,-34,51),(42,89,51),(42,121,66)],10)
    if j==2:
        for y in [-171,-57,57,171]:
            shell('glint',[(47,18,1),(75,14,1),(175,13,1),(193,21,1)],40,y,7)
            for z in [61,186]:box('metal',43,y,z,42,45,13)
        for y in [-114,0,114]:
            for k in range(9):
                a=k*pi/9
                voussoir(41,y,181,57,45,a+.01,a+.338,35,'clay' if k%2 else 'glint')
            tip('lit',26,y,151,26,58,9)
            shelf(y,55,65)
    if j==3:
        for k in range(16):
            a=k*tau/16
            tip('metal',28,94*cos(a),144+94*sin(a),21,21,14)
        hub('paint',(34,0,144),93,23,23)
        rim('glint',(48,0,144),84,7,9,24)
        for y in [-141,135,0]:
            for k in range(3):
                vane('lit' if k==1 else 'edge',(24 if y else 46,y+20*(k-1),104),(26 if y else 49,y+52*(k-1),212-34*abs(k-1)),16,Y)
        for k in range(4):face('clay' if k%2 else 'glint',46+k*7,0,57+k*14,44-6*k,283+k*23,16,7)
    if j==4:
        for k in range(5):
            y=(k-2)*71;z=66+k*21
            face('edge',29,y,z,16,68,2*z-82,9)
            shelf(y,z*2-44,79)
            for dy in (-15,9):tip('lit',38,y+dy,z,6,z-53,6)
        fish('metal',28,-103,180,70)
    if j==5:
        for k in range(15):
            a=pi*(.065+.87*k/14)
            vane('edge' if k%2 else 'glint',(26,0,76),(25,186*cos(a),76+166*sin(a)),21,(0,-sin(a),cos(a)))
        hub('metal',(34,0,122),72,25,20)
        lens('lit',(46,0,122),58,30,16)
        for s in sides:
            for k in range(3):
                y=s*(96+33*k)
                hub('paint',(40,y,81),18,33,10)
                hub('glint',(56,y,81),11,12,10)
        shelf(0,53,390)


def grove(j):
    if j==0:
        for a in range(3):
            y=(a-1)*130
            h=(193,238,166)[a]
            shell('clay',[(48,19,1),(103,31,1.5)],41,y,9)
            box('metal',47,y,100,59,102,13)
            beam('glint',(33,y,96),(27,y-9,h),10,5,6)
            for t in range(4):
                s=2*(t%2)-1
                z=112+(h-112)*t/4
                vane('edge' if s>0 else 'paint',(32,y-3,z),(24,y+59*s,z+40),22,Z)
            tip('lit',27,y-7,h,13,19,9)
    if j==1:
        for a in range(-3,4):
            for t in range(3):
                y=a*47;z=t*56+76+27*(a%2)
                hub('clay' if t!=1 else 'paint',(33,y,z),27,23,6)
                hub('metal' if (a+t)%3 else 'lit',(45,y,z),20,7,6)
        for s in sides:
            for t in range(2):
                vane('glint',(51,0,160),(55,s*91,119+t*101),24,Z)
        shell('ink',[(104,8,1),(164,23,1),(199,21,1),(219,6,1)],58,0,8)
        for h in [143,172]:hub('metal',(58,0,h),24,12,8,Z)
    if j==2:
        for s in sides:
            box('clay',40,s*116,148,43,36,208)
            tip('edge',63,s*116,147,12,75,9)
        shelf(0,59,365);shelf(0,222,360)
        beam('metal',(43,0,144),(43,0,250),19,n=9)
        for z in [187,169,241]:hub('ink',(43,0,z),23,7,9,Z)
        box('paint',46,0,150,59,184,23)
        for y in [-56,0,56]:fruit(48,y,101,27,slim=True)
        for s in sides:
            pipe('metal',[(49,144*s,222),(43,180*s,186),(43,180*s,74)],6)
            hub('lit',(51,s*116,224),17,55,9)
    if j==3:
        for k in range(5):
            y=(k-2)*78;z=106+(k%3)*36
            beam('glint',(46,y,263),(46,y,z+26),4,n=5)
            box('metal',29,y,257,42,16,8)
            fruit(46,y,z,31,True,k in (0,4))
    if j==4:
        for k in range(6):
            y=(k-2.5)*61
            plate('edge' if k%2 else 'paint',37,45,[(y-30,251),(y+30,251),(y+30,220),(y,197),(y-30,220)],'Scallop')
            pipe('clay',[(38,y,222),(31,y-15,187),(34,y+9,138),(35,y,63)],8)
            fruit(46,y,98,27,slim=True)
            vane('edge',(32,y-11,180),(25,y+37,159),13,Z)
        shelf(0,63,393)
        for k in range(12):box('metal',65,(k-5.5)*31,79,10,25,33)
    if j==5:
        for k in range(4):
            y=(k-1.5)*94
            jar(48,y,56,30,84,'paint')
            tip('lit',78,y,97,8,12,4)
            face('clay',42,y,223,53,87,61,14)
            hub('metal',(45,y,191),19,24,8,Z)
            tip('lit',46,y,161,8,23,6)
            tip('edge',68,y,222,19,23,6)
        shelf(0,51,393)
def study(j):
    if j==0:
        for y,z,r in [(93,155,94),(-105,113,59),(-73,218,40)]:
            hub('paint',(33,y,z),r,24,16)
            clockface(47,y,z,r*.88)
            beam('edge',(55,y-r*.64,z-r*.37),(55,y+r*.55,z+r*.39),5,n=6)
    if j==1:
        for y in [-161,-111,111,161]:
            face('metal',31,y,151,21,39,207,9)
            for k in range(11):
                box('ink',42,y-6+k%2*4,67+17*k,4,22-8*(k%2),5)
        for s in sides:
            rim('paint',(33,0,150),89,11,24,17,0,(-1.53+(s+1)*pi/2,1.53+(s+1)*pi/2))
        tip('edge',32,0,150,36,107,18)
        tip('lit',47,0,150,16,68,16)
        hub('glint',(53,0,150),21,13,12)
    if j==2:
        hub('lit',(33,0,152),77,26,24)
        hub('ink',(47,20,161),75,27,24)
        for k in range(26):
            a=k*tau/26
            beam('metal',(23,87*cos(a),152+87*sin(a)),(30,(156 if k%2 else 108)*cos(a),152+106*sin(a)),6,2,5)
        rim('edge',(26,0,152),103,4,9,27)
    if j==3:
        for z in [81,146,211]:box('paint',27,0,z,9,381,4)
        for y in range(-174,175,43):box('paint',25,y,148,7,4,194)
        chain=[(-164,158),(-94,207),(-82,118),(-41,89),(24,211),(116,163),(141,72),(59,144),(183,229)]
        for a,b in zip(chain,chain[1:]):beam('glint',(33,*a),(33,*b),4,n=5)
        for k,(y,z) in enumerate(chain):
            hub('metal',(35,y,z),18,23,8)
            tip('lit',46,y,z,9,19,10)
            tip('lit',50,y,z,20,6,6)
    if j==4:
        for y in [-129,129]:
            beam('metal',(39,0,134),(34,y,58),11,n=7)
        hub('edge',(41,0,135),48,38,16)
        def p(t):return 48,t,149+.425*t
        for y,t,r,m in [(-171,-87,16,'edge'),(-91,35,23,'paint'),(32,163,32,'glint')]:
            beam(m,p(y),p(t),r,n=9)
            for d in [y+5,t-7]:beam('metal',p(d-6),p(d+6),r+3,n=9)
        tip('lit',75,0,147,19,26,9)
        for y,z in [(18,227),(-118,174),(-72,210),(156,137),(77,113)]:
            tip('lit',27,y,z,9,21,7)
            tip('metal',28,y,z,19,6,8)
    if j==5:
        shelf(0,55,387)
        for a in range(7):
            y=a*32-166;h=121+(a%3)*22
            face('clay' if a%2 else 'paint',44,y,60+h*.5,52,29,h,7)
            for z in [76,44+h]:box('metal',70,y,z,6,30,9)
            tip('glint',71,y,91+.24*h,7,19,5)
        jar(51,117,60,32,53,'ink')
        beam('metal',(46,117,106),(23,172,233),5,n=6)
        for k in range(6):
            for s in sides:vane('edge' if s==1 else 'glint',(38-k*2,130+k*8,139+16*k),(24,130+k*8+41*s,169+16*k),12,Z)
if __name__=='__main__':build();write()

