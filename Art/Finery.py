"""Filigree | 24 modular hard-surface pieces. All lengths in cm, +X outward, +Z up."""
import sys
from contextlib import contextmanager
from math import pi,tau,radians,sin,cos,sqrt,copysign
from pathlib import Path

sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
DEST=HERE.parent/'Content/Models'
SETS=['Quay','Kiln','Loom','Choir','Reef','Gale']
PIECES=['Mantle clasp','Cuff','Gorget','Greave']
GLOWS='6cdddc ff9a50 c4a0ff ffdb83 97e476 76bdff'.split()
NAMES='lining iron enamel edge brass gilt silk stone pearl lamp'.split()
PALETTES=[dict(zip(NAMES,(q+' ff355c').split())) for q in [
    '081a29 25394b 07596c 73bbb2 c39152 f7ca78 b9422c 28bdc1 f0ebcf',
    '191526 303341 743332 a54a31 af5a2a f3ba5f d33e1c f18218 e5e0cd',
    '120e2a 323364 423185 9774d9 b27a43 f5c866 ad496f 8552d0 cde7fc',
    '1d1224 453044 6d234a c75360 cd8746 f1c779 188289 e78d39 f3debd',
    '0a2026 295059 09675e 5fbc8a c27b44 f0c763 e65e55 7dd34a e3ebce',
    '0a142e 293953 154d98 5e9fda 987343 edbb6d 179aa9 3187ec ecf0fc',
]]
X,Y,Z=(1,0,0),(0,1,0),(0,0,1)
O=(0,0,0)
def add(a,b):return tuple(x+y for x,y in zip(a,b))
def sub(a,b):return tuple(x-y for x,y in zip(a,b))
def mul(a,k):return tuple(k*x for x in a)
def dot(a,b):return sum(x*y for x,y in zip(a,b))
def unit(a):return mul(a,1/sqrt(dot(a,a)))
def cross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def linear(a,b,t):return add(a,mul(sub(b,a),t))
def polar(n,off=0):return [(cos(i*tau/n+off),sin(i*tau/n+off))for i in range(n)]
def rect(w,h,ch):
    return [(w-ch,h),(-w+ch,h),(-w,h-ch),(-w,-h+ch),(-w+ch,-h),(w-ch,-h),(w,-h+ch),(w,h-ch)]
def trianglearea2(a,b,c):
    q=cross(sub(b,a),sub(c,a));return dot(q,q)
def qvec(p):return tuple(round(q,3) for q in p)

class Model:
    def __init__(self,idx):
        self.idx=idx;self.set,self.piece=divmod(idx,4)
        self.inks=PALETTES[self.set];self.label='Inlay '+str(idx)+' | '+SETS[self.set]+' '+PIECES[self.piece]
        self.order=[];self.transforms=[]
        self.group='Mount'
    @contextmanager
    def pose(self,origin=O,k=1,roll=0,pitch=0,yaw=0,group=None):
        # Rotations about local X then Y then Z. Negative scales support mirrored ornament pairs.
        rx,ry,rz=map(radians,(roll,pitch,yaw))
        tx,ty,tz=map(cos,(rx,ry,rz));sx,sy,sz=map(sin,(rx,ry,rz))
        if isinstance(k,(int,float)):k=(k,k,k)
        def transform(p):
            x,y,z=[p[i]*k[i]for i in range(3)]
            y,z=y*tx-z*sx,z*tx+y*sx
            x,z=x*ty+z*sy,z*ty-x*sy
            x,y=x*tz-y*sz,y*tz+x*sz
            return add(origin,(x,y,z))
        before=self.group
        if group:self.group=group
        self.transforms.append(transform)
        try:yield
        finally:
            self.transforms.pop()
            self.group=before
    def solid(self,mat,v,f):
        for x in reversed(self.transforms):v=list(map(x,v))
        tris=[(q[0],q[j],q[j+1]) for q in f for j in range(1,len(q)-1)]
        volume=sum(dot(v[a],cross(v[b],v[c])) for a,b,c in tris)
        assert abs(volume)>1.e-7,(self.group,mat,volume)
        if volume<0:tris=[(i,k,j)for i,j,k in tris]
        self.order.append((self.group,mat,v,tris))
    def loft(self,mat,rings,close=False):
        n=len(rings[0]);m=len(rings)
        assert m>=2 and n>=3 and all(len(q)==n for q in rings)
        f=[] if close else [tuple(reversed(range(n))),tuple(range(n*(m-1),m*n))]
        for j in range(m if close else m-1):
            a=n*j;b=n*((j+1)%m)
            f.extend((a+i,a+(i+1)%n,b+(i+1)%n,b+i)for i in range(n))
        self.solid(mat,[q for r in rings for q in r],f)
    def plaque(self,m,x,outline,h=.22,edge=.09):
        # Convex face in YZ. The front bevel is kept as real silhouette geometry.
        ax,ay=(sum(t)/len(t) for t in zip(*outline))
        def rim(dx,s):return [(x+dx,ax+(u-ax)*s,ay+(v-ay)*s)for u,v in outline]
        rings=[rim(0,1)]
        if edge:rings.append(rim(h*.65,1))
        rings.append(rim(h,1-edge))
        self.loft(m,rings)
    def tablet(self,m,p,size,ch=.14,edge=.08):
        w,h=size[1:];cut=min(ch,w*.37,h*.37)
        self.plaque(m,p[0],[(p[1]+a,p[2]+b) for a,b in rect(w*.5,h*.5,cut)],size[0],edge)
    def boss(self,m,p,r,thick,n=12,edge=.1,off=0):
        a,b=(r,r) if isinstance(r,(int,float))else r
        self.plaque(m,p[0],[(p[1]+a*y,p[2]+b*z)for y,z in polar(n,off)],thick,edge)
    def ring(self,m,p,r,w,h,n=20,arc=(0,tau),squish=1,angle=0):
        full=arc[1]-arc[0]>=tau-.00001
        rings=[]
        for i in range(n if full else n+1):
            t=arc[0]+(arc[1]-arc[0])*i/n+angle
            rings.append([add(p,(x,d*cos(t),d*sin(t)*squish)) for x,d in ((0,r-w),(0,r),(h,r),(h,r-w))])
        self.loft(m,rings,full)
    def gem(self,m,p,r,h,n=7,off=0):
        a,b=(r,r) if isinstance(r,(int,float))else r
        rings=[]
        for s,d,t in [(1,0,0),(.9,.34,.25),(.53,1,.55)]:
            rings.append([add(p,(d*h,s*a*y,s*b*z)) for y,z in polar(n,off+t*pi/n)])
        self.loft(m,rings)
    def peg(self,m,a,b,r,n=7,r2=None):
        d=unit(sub(b,a));u=unit(cross(d,Z if abs(d[2])<.92 else X));v=cross(d,u)
        self.loft(m,[[add(o,add(mul(u,s*x),mul(v,s*y)))for x,y in polar(n)]for o,s in [(a,r),(b,r if r2 is None else r2)]])
    def wire(self,m,path,r,n=6,close=False):
        rings=[]
        for j,p in enumerate(path):
            prev=path[j-1] if close or j>0 else p
            nxt=path[(j+1)%len(path)] if close or j<len(path)-1 else p
            d=unit(sub(nxt,prev))
            u=unit(cross(d,X if abs(d[0])<.99 else Y))
            v=cross(d,u)
            rings.append([add(p,add(mul(u,r*x),mul(v,r*y)))for x,y in polar(n)])
        self.loft(m,rings,close)
    def blade(self,m,a,b,w,h,curve=0,peak=.37):
        d=unit(sub(b,a));u=unit(cross(X,d));v=unit(cross(d,u))
        def section(t,k):
            p=add(linear(a,b,t),mul(u,4*curve*t*(1-t)))
            return [add(p,add(mul(u,y*w*k),mul(v,z*h*k)))for y,z in
                ((-.67,-.4),(.67,-.4),(1,0),(.61,.71),(0,1),(-.61,.71),(-1,0))]
        self.loft(m,[section(t,s) for t,s in [(0,.46),(peak,1),(.75,.61),(1,.194)]])
    def normalize(self):
        pts=[p for g,m,v,f in self.order for p in v]
        center=tuple((min(s)+max(s))*.5 for s in zip(*pts))
        self.origin=center
        self.order=[(g,m,[qvec(sub(p,center)) for p in v],f)for g,m,v,f in self.order]
        self.faces=sum(len(f) for _,_,_,f in self.order)
        self.dim=tuple(round(max(s)-min(s),3)for s in zip(*pts))
    def export(self):
        def fmt(v):
            return '0' if not v else ('%.3f'%v).rstrip('0').rstrip('.')
        rows=[]
        for g,m,pts,f in self.order:
            swatch=' '.join(str(a) for a in bytes.fromhex(self.inks[m]))
            lines=[' '.join(map(fmt,p))for p in pts]
            for a,b,c in f:
                # Reverse winding for the Unreal loader.
                rows.append(' '.join((swatch,lines[a],lines[c],lines[b])))
        DEST.mkdir(exist_ok=True,parents=True)
        (DEST/f'inlay{self.idx}.tri').write_bytes(('\n'.join(rows)+'\n').encode('ascii'))

    def wrap(self,m,form,section,side=180,n=32):
        # section is a closed loop of [height parameter, radial offset].
        closed=side==180
        if isinstance(side,tuple):l,r=map(radians,side)
        else:l,r=radians(-side),radians(side)
        self.loft(m,[[form(l+(r-l)*i/n,u,k) for u,k in section] for i in range(n if closed else n+1)],closed)
    def band(self,m,form,b,t,u,v,side=180,n=32):
        self.wrap(m,form,[(b,u),(b,v),(t,v),(t,u)],side,n)
    def clasp(self):
        # A shawl pin with twin fabric channels, a backplate and a working keeper.
        self.group='Spring pin'
        for s in (-1,1):
            with self.pose((-.89,s*2.58,.04),yaw=90):
                self.ring('brass',(-.35,0,0),1.33,.33,.7,16,squish=1.54)
            self.tablet('iron',(-1.56,s*2.24,.04),(1.44,1.56,2.21),.39)
            self.peg('gilt',(-.95,s*2.05,-.27),(-.95,s*2.05,1.02),.28,9)
        self.peg('iron',(-1.45,-3.38,0),(-1.45,3.38,0),.18,8,.113)
        self.peg('gilt',(-1.45,-3.03,0),(-1.45,-2.35,0),.26,10)
        self.peg('gilt',(-1.45,2.34,0),(-1.45,2.96,0),.26,10)
        self.group='Assay'
        with self.pose((-.98,0,0),yaw=180):
            self.boss('iron',O,1.61,.13,12)
            self.ring('brass',(.07,0,0),1.58,.16,.17,18)
            for j in range(self.set+1):
                a=radians(90+(j-.5*self.set)*19)
                self.boss('gilt',(.11,1.16*cos(a),1.16*sin(a)),.113,.12,6,0)
            self.plaque('edge',.09,[(0,-1.03),(.86,-.38),(.72,-.25),(-.06,-.65),(-.74,-.25)],.16)
        self.group='Cast foundation'
        facets=(10,6,4,8,9,6)[self.set]
        self.boss('iron',(-.85,0,0),3.77,.86,facets,.09,pi*.5)
        self.boss('enamel',(-.31,0,0),3.65,.35,facets,.09,pi*.5)
        self.ring('brass',(-.95,0,0),2.64,.21,.19,24)
        self.ring('gilt',(-.99,0,0),1.91,.07,.14,18)
        for j in range(4):
            with self.pose(roll=j*90):
                self.tablet('edge',(-.98,0,1.13),(.19,.2,1))
                self.boss('brass',(-1.01,0,3.01),.19,.35,8)
        # Directional claws on the clasp base change the outer perimeter.
        for s in (-1,1):
            with self.pose(k=(1,s,1)):
                if self.set==0:
                    self.ring('brass',(-.51,3.24,0),1.64,.4,.56,16,squish=.86)
                    self.ring('edge',(-.19,3.17,0),1.39,.1,.32,16,squish=.87)
                if self.set==1:
                    for j in range(3):
                        self.tablet('iron',(-.57,3.57-abs(j-1)*.35,1.45*(j-1)),(.73,2.54,1.35),.26)
                        self.tablet('brass',(.06,4.39-abs(j-1)*.35,1.45*(j-1)),(.18,.48,1.14),.15)
                if self.set==2:
                    with self.pose((-.24,3.02,0),roll=45):
                        self.ring('gilt',(0,0,0),1.97,.34,.47,4)
                        self.tablet('silk',(-.24,0,0),(.32,2.18,2.18),.35)
                if self.set==3:
                    for j in range(3):
                        a=3.1+j*.52;h=2.41-.59*j
                        self.peg('gilt',(-.19,a,-h*.59),(-.19,a,h),.34,9)
                        self.peg('iron',(-.19,a,h-.12),(-.19,a,h+.03),.27,8)
                if self.set==4:
                    for j in range(4):self.blade('edge' if j%2 else 'silk',(-.31,1.6,0),(.21,4.82-.39*abs(j-1),j*1.68-2.3),.78,.39,.26)
                if self.set==5:
                    self.blade('edge',(-.31,.3,-1),(-.18,5.14,1.8),1.41,.57,.37)
                    self.blade('gilt',(-.24,1,.3),(.14,4.36,-2.03),.82,.39,-.22)
        return (.04,0,0),1.04

    def cuff(self):
        # Sloped cuff shaped around a tapered forearm, with an actual empty bore.
        self.group='Wrist liner'
        def form(a,u,d):
            crest=(1.9*cos(a)+.35*cos(3*a),.57*cos(a)+1.54*cos(2*a),
                   1.32*cos(4*a)+.4*cos(a),1.6*cos(a)-1.13*cos(2*a),
                   1.04*cos(a)+.92*sin(2*a)+.52*sin(5*a),1.78*sin(a)+1.68*cos(a))[self.set]
            z=(u-.5)*11.25+u*u*crest
            r=3.59+1.02*u+.22*cos(pi*u*2)+d
            return r*cos(a),(r+.28)*sin(a),z
        self.wrap('lining',form,[(0,-.28),(0,.23),(.28,.23),(.6,.25),(1,.2),(1,-.31),(.68,-.29),(.23,-.28)])
        self.group='Bracer shell'
        self.band('iron',form,.06,.96,.16,.51)
        for j in range(-4,4):
            l=j*45+1.8;r=(j+1)*45-1.8
            self.band('enamel',form,.16,.87,.44,.69,(l,r),4)
            self.band('edge',form,.18,.206,.65,.72,(l,r),4)
        for u in (.015,.886):
            self.band('brass',form,u,u+.094,.24,.77)
            self.band('gilt',form,u+.022,u+.044,.74,.866)
        for j in range(8):
            a=radians(j*45)
            with self.pose(form(a,.51,.65),yaw=45*j,pitch=5):
                self.tablet('iron',(-.12,0,.55),(.36,.52,7.9),.19,.15)
                for h in (-3.08,3.17):self.boss('gilt',(.14,0,h),.199,.28,6,0)
        self.group='Forearm ratchet'
        for s in (-1,1):
            for k in (.326,.68):
                self.band('lining',form,k,k+.13,.56,.825,(s*35,s*170),12)
                self.band('brass',form,k+.05,k+.082,.81,.88,(s*37,s*170),12)
            with self.pose(form(s*pi*.48,.5,.67),yaw=s*86):
                self.tablet('brass',(0,0,0),(.42,2.04,7.64),.55)
                self.tablet('iron',(.34,0,0),(.37,1.64,6.83),.41)
                for j in range(5):
                    self.tablet('edge' if j!=2 else 'lamp',(.68,0,(j-2)*1.04),(.13,1.25,.4),.13)
        self.group='Latch'
        with self.pose(form(pi,.5,.52),yaw=180):
            self.tablet('iron',(-.3,0,0),(.81,3.46,6.57),.48)
            for h in (-1.85,1.85):
                self.tablet('brass',(.4,0,h),(.35,3.14,1.45),.23)
                self.tablet('lining',(.66,0,h),(.24,1.93,.77),.21)
        self.group='Socket'
        self.boss('iron',(4.43,0,.53),(3.27,4.33),.93,10,.15)
        self.detail(form,51,.52,.82,.84)
        return (5.29,0,.56),.916

    def gorget(self):
        self.group='Collar lining'
        def form(a,u,d):
            throat=max(cos(a),0)**5
            z=3.94-(1-u)**2*(4.49+2*throat+1.4*abs(sin(a))) - (1-u)*3.68 - 2.6*throat
            swell=(0,1.25*abs(sin(2*a)),1.16*cos(4*a),.95*cos(3*a),.92*sin(3*a)+.2*cos(a),2.17*sin(a)**2)[self.set]
            z+=swell*.84*(1-u)-swell*.48*u
            r=8.24+d+(4.15+swell)*(1-u)**1.56
            return r*cos(a),(r+.73+1.36*(1-u))*sin(a),z
        self.wrap('lining',form,[(0,-.58),(0,.24),(.4,.25),(.72,.32),(1,.24),(1,-.57),(.6,-.58),(.35,-.67)])
        self.wrap('iron',form,[(0,.13),(0,.54),(.43,.54),(.85,.52),(.85,.13),(.4,.09)],180,28)
        self.group='Rim and flange'
        for u in (.025,.809):
            self.band('brass',form,u,u+.142,.37,.84,180,28)
            self.band('gilt',form,u+.08,u+.111,.77,.91,180,28)
        self.group='Shoulder lames'
        for s in (-1,1):
            for j in range(5):
                edge=(j*36*s+.9*s,(j+1)*36*s-.9*s)
                self.wrap('enamel',form,[(.16,.43),(.16,1.08),(.37,.98),(.75,.99),(.75,.42),(.41,.41)],edge,4)
                self.band('edge',form,.53,.573,.87,1.15,edge,4)
                self.band('gilt',form,.209,.236,1.02,1.19,edge,4)
                for u in (.26,.74):
                    p=form(radians(36*j+5)*s,u,.92)
                    with self.pose(p,yaw=s*(36*j+5)):self.boss('gilt',O,.26,.38,6,0)
            # Layered pauldrons shaped specifically for each school.
            for j in range(3):
                p=form(s*radians(43+15*j),.37,.93)
                with self.pose(p,k=(1,s,1),yaw=s*(43+15*j),pitch=-17):
                    self.tablet('iron',(-.3,0,0),(.73,3.88,5.61),.83,0)
                    self.tablet('brass',(.22,0,0),(.39,3.45,5.23),.88)
                    self.tablet('silk' if j==1 else 'enamel',(.52,0,0),(.32,2.85,4.74),.76)
                    self.blade('pearl' if j==1 else 'edge',(.78,-.3,-1.91),(1.13,.39,1.86),.56,.23,.15)
            with self.pose(form(s*1.51,.57,.74),yaw=s*87):
                self.boss('iron',(0,0,0),1.58,.64,12)
                self.ring('brass',(.54,0,0),1.41,.29,.27,12)
                self.gem('lamp',(.65,0,0),.77,.39,6)
        self.group='Gorge setting'
        self.boss('iron',(9.27,0,-4.43),(5.1,4.81),3.56,10,.16)
        self.detail(form,60,.38,1.54,1.13)
        return (12.46,0,-4.48),1.27

    def greave(self):
        self.group='Leg channel'
        def form(a,u,d):
            z=29.2*(u-.5)+(1.51*u*u-.83*(1-u))*cos(a)
            sweep=(0,1.8*cos(a*2),1.36*cos(a*4),1.54*sin(a)**2,
                   1.7*sin(a*2)+.7*sin(a*3),3.23*sin(a))[self.set]
            z+=u*u*sweep-(1-u)**2*sweep*.48
            r=4.16+u*1.68+.85*sin(pi*u)+d
            return r*cos(a),(r+.12)*sin(a),z
        self.wrap('lining',form,[(0,-.27),(0,.28),(.5,.35),(1,.24),(1,-.31),(.5,-.24)],111,20)
        self.wrap('iron',form,[(.02,.2),(.02,.7),(.48,.68),(.99,.85),(.99,.17),(.47,.17)],109,20)
        for s in (-1,1):
            for j in range(3):
                edge=(s*(3+j*34),s*(34+j*34))
                self.wrap('enamel',form,[(.1,.52),(.1,1.01),(.38,1.19),(.85,1.02),(.85,.41),(.38,.57)],edge,6)
                self.band('gilt',form,.1,.81,1.,1.21,(edge[0],edge[0]+s*2.1),3)
            for u in (.13,.21,.32,.46,.61):
                p=form(s*1.42,u,1.02)
                with self.pose(p,yaw=s*81):
                    self.tablet('iron',(-.21,0,0),(.52,2.55,1.24),.32,0)
                    self.tablet('edge',(.24,0,0),(.24,1.86,.41),.12,0)
        self.group='Cinch straps'
        for u in (.046,.31,.746):
            self.band('lining',form,u,u+.113,-.09,.51,(99,261),16)
            self.band('brass',form,u+.04,u+.064,.48,.61,(99,261),16)
            for s in (-1,1):
                with self.pose(form(s*1.74,u+.055,.51),yaw=s*100):
                    self.tablet('iron',(-.24,0,0),(1.02,3.18,3.98),.57,0)
                    self.tablet('brass',(.57,0,0),(.57,2.62,3.38),.44)
                    self.boss('lining',(1.01,0,0),.82,.29,6,0)
                    self.boss('gilt',(1.27,0,0),.48,.17,6,0)
        self.group='Knee cup'
        for u in (.018,.89):
            self.band('brass',form,u,u+.081,.42,1.21,111,22)
            self.band('gilt',form,u+.03,u+.042,1.18,1.36,111,22)
        self.boss('iron',(5.78,0,9.3),(5.34,6.36),2.48,10,.19)
        self.blade('brass',(5.1,0,-14.29),(7.76,0,8.85),1.83,1.53,.06)
        self.blade('edge',(5.67,0,-13.58),(8.06,0,6.04),1.17,1.35,.06)
        for s in (-1,1):
            for j in range(3):
                with self.pose((0,0,0),k=(1,s,1)):
                    self.blade('gilt' if j==1 else 'enamel',(6.4+j*.4,1.17,-9+4.4*j),(4.09+.38*j,5.7,-4.4+4.58*j),.99,.58,.54)
        # Ankle bridge rises over the instep. The side hinge is visible at the
        # narrow lower end when the tile is read at miniature menu size.
        self.group='Instep guard'
        for s in (-1,1):
            p=form(s*1.05,.11,1)
            with self.pose(p,yaw=s*60):
                self.boss('iron',(-.52,0,0),1.55,.85,8,0)
                self.boss('gilt',(.21,0,0),1.18,.39,8,.16)
                self.boss('silk',(.51,0,0),.69,.34,6,0)
        for tint,dx,z,extent in [('iron',0,-13.72,1),('brass',.24,-13.59,.96),('enamel',.46,-13.45,.88)]:
            reach=[4.26,3.27,3.84,3.52,4.61,5.43][self.set]
            def rim(u,w,h):
                return [(x+dx,y*extent,z+e*extent) for x,y,e in [
                        (4.26+u,0,h-.82),(4.18+u*.49,w*.62,h-.48),
                        (3.78+u*.18,w,h-.62),(3.81+u*.18,w*.93,h),
                        (4.33+u*.47,w*.52,h+.52),(5.66+u,0,h+1.1),
                        (4.33+u*.47,-w*.52,h+.52),(3.81+u*.18,-w*.93,h),
                        (3.78+u*.18,-w,h-.62),(4.18+u*.49,-w*.62,h-.48)]]
            self.loft(tint,[rim(-.32,4.26,1.61),rim(reach*.56,4.72,.14),rim(reach,4.68,-1.93)])
        self.blade('gilt',(6.18,0,-10.99),(6.04+reach,0,-14.93),.49,.39)
        self.detail(form,57,.54,1.08,1.36)
        return (8.15,0,9.14),1.31

    def detail(self,form,angle,height,depth,scale):
        # Local positive Y points outwards on each side. Collars project their
        # fittings over the lames, while shin fittings extend toward the knee.
        high=self.piece==2
        long=self.piece==3
        for side in (-1,1):
            anchor=form(radians(angle)*side,height,depth)
            with self.pose(anchor,(scale,scale*side,scale),yaw=side*angle,pitch=-16 if high else 0,group='Outboard '+('left' if side<0 else 'right')):
                if self.set==0:
                    self.tablet('iron',(-.46,0,0),(.82,2.66,6.87),.54)
                    self.tablet('silk',(.31,0,0),(.36,1.76,6.22),.51)
                    self.tablet('gilt',(.53,0,-1.96),(.25,1.28,.31))
                    for s in (-1,1):
                        self.peg('brass',(.51,.87*s,-1.58),(.69,.87*s,2.97),.166,8)
                        self.boss('gilt',(.41,.87*s,-2.61),.25,.31,7)
                    self.peg('brass',(.71,0,1.23),(.71,0,4.26),.54,10)
                    self.peg('gilt',(.71,-1.57,3.22),(.71,1.57,3.22),.32,10)
                    self.ring('iron',(.47,0,-.04),1.66,.59,.71,14)
                    self.ring('gilt',(1.05,0,-.04),1.56,.33,.34,14)
                    self.gem('lamp',(.64,0,-.04),.49,.52)
                    if long:
                        self.blade('silk',(.13,0,-6.48),(.59,0,-2.9),.62,.68)
                if self.set==1:
                    self.tablet('iron',(-.38,0,0),(.93,3.42,6.96),.62)
                    self.tablet('brass',(.31,0,0),(.55,2.29,6.14),.21)
                    for j in range(5):
                        z=2.39-j*1.18
                        self.tablet('lining',(.81,0,z),(.28,1.96,.99),.25,0)
                        self.tablet('lamp',(1.07,0,z+.21),(.1,1.65,.27),.119,0)
                        self.tablet('iron',(1.,0,z-.27),(.67,3.35,.73),.17)
                    for j in (-1,1):
                        h=3.41 if j==-1 else 4.54
                        self.peg('iron',(.23,j*1.24,-3.71),(.23,j*1.24,h),.51,6)
                        self.peg('gilt',(.23,j*1.24,h-.64),(.23,j*1.24,h+.03),.62,6)
                        self.peg('lining',(.23,j*1.24,h),(.23,j*1.24,h+.09),.44,6)
                if self.set==2:
                    self.blade('enamel',(.11,-.4,-4.6),(.14,.22,5.21),1.79,.6,.35)
                    self.blade('silk',(.57,-1.02,-4.46),(.65,1.21,4.45),.77,.36,-.31)
                    for j in (1,-1):
                        self.wire('gilt',[(.94+.18*sin(i*pi/3),j*1.43*sin((i-2)*pi/6),i*.59-3.43)for i in range(13)],.128,6)
                    for j in (-1,1):
                        self.ring('brass',(.79,0,j*3.27),1.31,.29,.41,4,squish=1.52)
                    self.gem('stone',(.98,0,0),(1.34,2.31),.65,4)
                    self.gem('lamp',(1.5,0,0),(.65,1.46),.41,4)
                    self.ring('gilt',(.97,0,0),1.97,.22,.33,4,squish=1.52)
                    if high or long:
                        self.peg('gilt',(.93,0,-5.93),(.94,0,-4.85),.13)
                        self.gem('pearl',(.64,0,-6.09),(.51,.92),.41,4)
                if self.set==3:
                    self.tablet('enamel',(-.67,0,0),(.96,3.91,5.73),.78)
                    for j in range(4):
                        y=-1.41+j*.94;z=3.74+.79*j if high else 2.75+.69*j
                        self.peg('pearl',(.43,y,-2.98+.23*j),(.43,y,z),.49,9)
                        self.peg('brass',(.43,y,z-.52),(.43,y,z),.536,9)
                        self.peg('lining',(.43,y,z),(.43,y,z+.04),.359,9)
                        self.tablet('iron',(.86,y,z-1.06),(.14,.67,.61),.087,0)
                        self.tablet('lamp',(.96,y,z-1.18),(.11,.4,.21),.07,0)
                    self.tablet('brass',(.74,0,-1.61),(.54,4.56,1.38),.35)
                    self.tablet('silk',(1.2,0,-1.61),(.19,3.88,.58),.21)
                    self.gem('gilt',(1.23,0,-1.61),.61,.42,6)
                if self.set==4:
                    self.blade('iron',(-.11,0,-3.96),(.27,.27,3.84),1.94,.69,.23)
                    self.blade('edge',(.44,-.25,-3.61),(.63,.9,3.26),1.21,.39,.11)
                    for i in range(3):
                        self.blade('edge' if i!=1 else 'enamel',(.3,.11,-2.64+i*1.21),(.11,3.17-.5*i,.14+1.81*i),1.13,.49,.3)
                        self.blade('gilt',(.78,.04,-2.65+i*1.22),(.43,3.09-.49*i,.14+1.81*i),.21,.14,.28)
                    self.wire('silk',[(.47,-1.4,-2.7),(.94,-1.16,-.24),(1.58,.74,1.08),(1.68,.47,2.97),(1.18,1.53,5.32)],.31)
                    self.peg('silk',(1.57,.49,2.63),(1.32,-.72,4.32),.41,7,.27)
                    self.peg('silk',(1.59,.62,1.42),(1.26,2.39,2.66),.31,7,.21)
                    self.gem('lamp',(1.09,1.53,5.32),.46,.46,8)
                    self.gem('pearl',(1.06,-.72,4.29),.4,.51,7)
                    self.gem('lamp',(1.07,-.66,-.62),.59,.42,8)
                if self.set==5:
                    reach=8.11 if long else 6.25
                    for j in range(3):
                        a=(.1+.22*j,-1.31+.49*j,-3.8-.29*j)
                        b=(.19+.31*j,1.31+1.02*j,reach-1.73*j)
                        self.blade('iron',a,b,1.35,.49,-.36)
                        self.blade('pearl' if j!=1 else 'edge',add(a,(.27,0,.19)),add(b,(.39,0,.14)),1.03,.39,-.28)
                        self.blade('gilt',add(a,(.74,0,1.1)),add(b,(.58,0,0)),.185,.24,-.27)
                    self.boss('brass',(.59,0,-2.14),1.35,.88,10)
                    self.boss('iron',(1.27,0,-2.14),1.12,.36,10)
                    self.gem('lamp',(1.47,0,-2.14),.74,.44,6)
    def quay(self):
        # Tapered buoy, crown eye, flukes and a six-over braid around the signal.
        self.boss('brass',(-.29,0,0),3.56,.64,14)
        self.boss('enamel',(.28,0,0),3.12,.22,18)
        self.ring('iron',(.33,0,0),3.15,.27,.25,28)
        for j,m in enumerate(('gilt','brass')):
            path=[]
            for i in range(54):
                a=tau*i/54;u=9*a+pi*j
                d=3.32+.112*cos(u)
                path.append((.57+.11*sin(u),d*cos(a),d*sin(a)))
            self.wire(m,path,.15,5,True)
        for s in (-1,1):
            with self.pose(k=(1,s,1)):
                self.blade('edge',(.41,.04,1.48),(.36,2.77,.15),.61,.24,.15)
                self.blade('iron',(.53,0,-2.73),(.57,2.47,-1.14),.71,.42,-.32)
                self.blade('gilt',(.88,0,-2.73),(.95,2.47,-1.14),.35,.27,-.32)
                self.plaque('gilt',.71,[(1.57,-.9),(2.56,-1.54),(2.61,-.41)],.5)
                self.boss('brass',(.82,.95,1.46),.14,.36,6,0)
        self.tablet('brass',(.52,0,-.25),(.48,.82,5.14),.18)
        self.tablet('gilt',(.64,0,1.46),(.51,3.88,.65),.24)
        self.ring('gilt',(.32,0,2.78),1.02,.38,.69,18)
        self.boss('iron',(.61,0,.05),1.42,.54,10)
        self.ring('gilt',(1.02,0,.05),1.29,.22,.25,12)
        self.gem('stone',(1.11,0,.05),1.07,.52,9)
        self.gem('lamp',(1.49,0,.05),(.45,.71),.24,6)
        for s in (-1,1):
            self.tablet('pearl',(.63,s*1.85,1.46),(.54,.29,.53),.08)
            self.boss('lamp',(.39,s*2.36,.27),.147,.46,7,0)
        self.blade('gilt',(.04,0,-2.85),(.28,0,-4.99),.75,.57)
        self.gem('silk',(.45,0,-3.77),(.38,.69),.21,6)
    def kiln(self):
        # Firebox arch with alternating refractory blocks and a caged lozenge.
        self.plaque('brass',-.18,[(-3.72,-2.52),(0,-3.79),(3.72,-2.52),(3.72,1.53),(2.25,3.48),(-2.25,3.48),(-3.72,1.53)],.48)
        self.tablet('iron',(.19,0,0),(.38,6.89,5.65),.79)
        for i in range(7):
            a=i*pi/7
            self.ring('brass' if i%2 else 'gilt',(.47,0,.56),2.98,.67,.44,2,(a+.018,a+pi/7-.018))
        self.ring('lamp',(.47,0,.56),2.21,.126,.23,16,(0,pi))
        for s in (-1,1):
            with self.pose(k=(1,s,1)):
                self.tablet('brass',(.51,2.61,-.65),(.59,.85,2.61),.18)
                for j in range(3):
                    self.tablet('gilt',(.97,2.61,-.05-.7*j),(.27,.93,.24),.09)
                for j in range(4):
                    self.tablet('silk',(.42,3.4,-1.59+j*.9),(.39,.47,.52),.13)
                self.tablet('iron',(-.21,1.34,2.66),(.78,.68,2.42))
                self.boss('brass',(.52,1.34,3.28),.26,.21,6,0)
                self.blade('silk',(.71,.06,-1.75),(.79,1.51,.79),.69,.36,-.46)
                self.blade('stone',(.98,.17,-1.69),(1.01,1.63,.52),.31,.31,-.4)
                self.blade('iron',(.18,1.68,-2.49),(.14,1.05,-4.31),.68,.28,.18)
        self.plaque('brass',.49,[(-1.26,2.8),(-.84,3.89),(.83,3.89),(1.27,2.8),(.59,2.14),(-.54,2.14)],.88)
        self.tablet('lining',(1.21,0,3.1),(.29,.53,1.15))
        self.tablet('lamp',(1.4,0,3.12),(.16,.27,.79),.13)
        self.gem('stone',(.62,0,-.03),(1.04,2.12),.8,6,pi/2)
        self.gem('lamp',(1.32,0,-.05),(.67,1.54),.42,4)
        for j in range(3):
            self.tablet('iron',(.09,0,-1.95-.48*j),(.97,4.86-j*.88,.41))
            self.tablet('gilt' if j==0 else 'brass',(.97,0,-1.92-.48*j),(.24,4.58-j*.84,.224))
        for j in range(-2,3):
            self.tablet('iron',(-.11,j*.59,-3.3),(.75,.44,1.76-abs(j)*.36))
            self.tablet('lamp',(.58,j*.59,-3.45),(.16,.19,.51-abs(j)*.15),.06)
    def loom(self):
        # Alternating over and under strands held by a four-point shuttle.
        with self.pose(k=(1,1,1.18)):
            self.boss('brass',(-.27,0,0),3.87,.54,4)
            self.boss('enamel',(.12,0,0),3.57,.38,4)
            for d,w,c in [(3.45,.24,'gilt'),(2.18,.14,'pearl')]:self.ring(c,(.45,0,0),d,w,.2,4)
        for s in (-1,1):
            with self.pose(k=(1,s,1)):
                self.blade('edge',(.21,1.65,-1.64),(.43,4.23,1.62),.86,.34,.22)
                self.blade('gilt',(.34,2.45,-1.24),(.74,4.23,1.62),.26,.21)
                for j in range(3):
                    self.blade('pearl' if j==0 else 'silk',(.41,.21,-2.1+j*.59),(.59,2.38,.42+j*.63),.32,.27)
                for j in range(3):
                    self.wire(('gilt','silk','edge')[j],[(.67+.23*sin(tau*t+s),(1.99+j*.23)*cos(t*pi),2.37*sin(t*pi))for t in [u/13-.5 for u in range(14)]],.115,5)
                self.boss('lamp',(.24,2.53,.04),.22,.76,6)
        self.boss('iron',(.78,0,0),(1.74,2.67),.39,4)
        self.ring('gilt',(1.02,0,0),1.61,.23,.42,4,squish=1.52)
        self.gem('stone',(1.08,0,0),(1.38,2.14),.65,4)
        self.gem('lamp',(1.59,0,0),(.75,1.38),.3,4)
        for sign in (-1,1):
            self.gem('gilt',(.24,0,3.39*sign),(.53,.78),.59,4)
            self.ring('brass',(.11,0,4.08*sign),.53,.19,.36,10)
        for j in (-1,0,1):
            z=-4.95+.44*abs(j);y=j*.87
            self.peg('gilt',(.26,y,-3.08),(.21,y,z),.11,6)
            self.gem('pearl' if not j else 'silk',(.13,y,z),(.26,.56),.31,6,pi/2)
    def choir(self):
        # Graduated pipe rank, tuned gilt fork and ivory bell on a red lacquer field.
        self.boss('brass',(-.31,0,0),(3.44,3.93),.66,10)
        self.boss('enamel',(.29,0,0),(3.05,3.48),.32,10)
        self.ring('pearl',(.48,0,.39),2.44,.13,.26,20,squish=1.14)
        for s in (-1,1):
            with self.pose(k=(1,s,1)):
                for i in range(3):
                    y=2.56+i*.56;top=3.16-i*.73
                    self.peg('gilt',(.54,y,-1.75+i*.31),(.54,y,top),.275,9)
                    self.peg('iron',(.54,y,top),(.54,y,top+.03),.21,7)
                    self.tablet('lining',(.787,y,top-.38),(.08,.28,.32),.07,0)
                    self.peg('brass',(.54,y,top-.86),(.54,y,top-.63),.316,8)
                self.tablet('brass',(.55,1.72,1.74),(.48,.51,4.83),.17)
                self.tablet('pearl',(.93,1.72,2.08),(.37,.33,3.96),.16)
                self.gem('gilt',(.59,1.72,4.1),(.46,.56),.73,6)
                self.blade('silk',(.36,.16,-3.73),(.23,3.42,-1.33),.69,.41,-.47)
                self.blade('gilt',(.73,.14,-3.33),(.51,3.49,-1.41),.25,.25,-.37)
        self.ring('brass',(.56,0,1.66),.77,.27,.45,14)
        self.tablet('gilt',(.78,0,1.77),(.29,.33,1.78))
        self.gem('lamp',(.62,0,2.91),(.44,.68),.56,6,pi/2)
        self.loft('pearl', [[(.91+.59*r*cos(i*tau/14),r*sin(i*tau/14),z)for i in range(14)]for z,r in
                   [(-1.42,1.81),(-1,1.44),(.59,1.06),(1.02,.8),(1.23,.36)]])
        self.tablet('gilt',(.76,0,-1.48),(1.54,4.15,.53),.18)
        self.tablet('brass',(1.66,0,-1.83),(.34,3.31,.33))
        self.gem('stone',(1.42,0,-.09),(.68,.87),.55,6,pi/2)
        self.gem('lamp',(1.86,0,-.12),(.43,.67),.37,6,pi/2)
        self.peg('brass',(.87,0,-1.45),(.87,0,-2.88),.18,9)
        self.gem('lamp',(.82,0,-2.53),.48,.55,10)
    def reef(self):
        # The reef grows asymmetrically, with scattered pearls and forked coral.
        self.boss('iron',(-.31,0,-.33),(3.3,3.4),.76,12)
        for j in range(-4,5):
            with self.pose((0,0,-2.24),roll=j*12):
                self.blade('enamel' if j%2 else 'edge',(.14,0,0),(.21,.2,6.32-.21*abs(j)),.76,.53,.17,.52)
                self.blade('gilt',(.47,0,.17),(.46,.21,6.04-.2*abs(j)),.126,.26,.16,.58)
        for s in (-1,1):
            with self.pose(k=(1,s,1)):
                path=[(.13,1.11,-2.26),(.43,2.35,-1.96),(.73,3.64,-.35),(.87,3.46,.93),(.87,4.32,1.97 if s>0 else 2.66)]
                self.wire('silk',path,.29)
                for i,(st,p) in enumerate([(1,(3.58,-2.1)),(2,(4.63,.16)),(3,(2.69,1.81+s*.33))]):
                    q=(.84,*p)
                    self.peg('silk',path[st],q,.245,7,.15)
                    self.gem('pearl',(.73,*p),.268,.25,7)
                self.blade('gilt',(.68,.26,-3.71),(.92,2.91,.07),.76,.35,-.58)
                self.blade('edge',(.89,.32,-3.74),(1.19,2.67,.09),.53,.26,-.51)
                for i in range(3):
                    self.gem('pearl',(.92,2.09-.41*i,-.33-.7*i),.34-.04*i,.4,8)
        self.ring('brass',(.65,0,.07),1.98,.42,.6,20)
        self.boss('iron',(.66,0,.07),1.59,.49,14)
        self.gem('stone',(1.07,0,.07),1.46,.61,9)
        self.gem('lamp',(1.56,0,.07),.86,.58,11)
        self.gem('gilt',(.31,0,-3.24),(.57,.85),.87,6,pi/2)
    def gale(self):
        # Twin swept flights with individually edged vanes around the horizon star.
        self.boss('brass',(-.31,0,0),(2.85,3.97),.6,8)
        self.boss('enamel',(.22,0,0),(2.65,3.67),.34,8)
        for s in (-1,1):
            with self.pose(k=(1,s,1)):
                for j in range(4):
                    w=4.88-j*.57;z=3.65-1.52*j
                    self.blade('iron',(.18,.16,-.46-.73*j),(.17,w,z),.99,.34,-.58,.5)
                    self.blade('pearl' if j%2==0 else 'edge',(.59,.41,-.43-.72*j),(.44,w,z),.74,.34,-.49,.5)
                    self.blade('gilt',(.84,.67,-.28-.74*j),(.58,w-.11,z-.17),.164,.23,-.46,.51)
                self.blade('silk',(.41,.05,.22),(.36,2.28,3.92),.64,.31,.05)
                self.blade('gilt',(.38,.04,-4.37),(.29,2.02,-2.1),.31,.22,-.24)
        self.ring('brass',(.72,0,.27),1.92,.5,.51,24)
        self.ring('pearl',(1.17,0,.27),1.89,.16,.18,24)
        self.boss('iron',(.69,0,.27),1.57,.57,16)
        for i in range(4):
            with self.pose((0,0,.27),roll=i*90):
                self.blade('gilt',(1.22,0,.49),(1.32,0,2.62 if i%2 else 3.32),.46,.33)
        self.gem('stone',(1.19,0,.27),1.26,.78,8)
        self.gem('lamp',(1.81,0,.27),(.61,1.02),.47,4)
        self.gem('lamp',(.45,0,-3.25),(.21,.46),.45,4)
    def etch(self):
        # Engraving along the relief follows the family's visual grammar.
        if self.set==0:
            self.ring('gilt',(.63,0,2.78),.63,.088,.42,15)
            self.ring('pearl',(1.18,0,.05),1.171,.052,.104,19)
            for s in (-1,1):
                self.boss('brass',(.39,s*1.49,-1.19),.082,.31,6,0)
        if self.set==1:
            for s in (-1,1):
                for j in range(3):
                    with self.pose(roll=s*(j*21+24)):
                        self.tablet('iron',(.853,0,3.02),(.15,.16,.267),.048,0)
            self.ring('brass',(.66,0,.56),2.35,.12,.215,16,(0,pi))
        if self.set==2:
            for s in (-1,1):
                for j in range(4):
                    self.gem('gilt',(.28,s*(1.6-.32*j),2.11+.39*j),.092,.41,6)
        if self.set==3:
            for s in (-1,1):
                self.boss('iron',(2.192,s*1.62,-1.49),.155,.173,6,0)
                self.boss('gilt',(2.31,s*1.62,-1.49),.101,.099,6,0)
                self.tablet('gilt',(.78,s*1.73,3.33),(.593,.58,.17),.057,0)
            self.tablet('brass',(2.27,0,-1.48),(.095,2.46,.13),.041,0)
        if self.set==4:
            for j in range(12):
                a=j*tau/12
                self.boss('gilt',(1.19,1.761*cos(a),.07+1.761*sin(a)),.121,.187,7,0)
        if self.set==5:
            for j in range(8):
                a=j*tau/8+pi/8
                self.boss('iron',(1.13,1.62*cos(a),.27+1.62*sin(a)),.119,.214,6,0)
    def make(self):
        socket,k=(self.clasp,self.cuff,self.gorget,self.greave)[self.piece]()
        with self.pose(socket,k,group=SETS[self.set]+' device'):
            (self.quay,self.kiln,self.loom,self.choir,self.reef,self.gale)[self.set]()
            self.etch()
        self.normalize()
        return self

def model(idx):
    return Model(idx).make()
if __name__=='__main__':
    for i in range(24):
        item=model(i)
        print(item.label,item.faces,item.dim)
        assert item.faces<=9300
        item.export()
