"""Receiver-local kinematics for offline fit checks. Row vectors follow FRotator."""
from TallySeat import *
from collections import namedtuple
Pos=namedtuple('Pos','name at R scale',defaults=(np.zeros(3),np.eye(3),1))
stops=np.array(re.findall(r'-?\d+\.\d+',(LOCAL/'TallySeats.inl').read_text()),float).reshape(62,4,4)
def ferrules(i,state,k=1,swing=0,opening=.0):
    x,y,z,d=stops[i,state];assert d>0
    end=np.array([x,y-d,z])
    fixed=rot(14,-158,0)
    top=end+.437*fixed[0]
    R=rot(14,-158,swing)
    key='beacon_tally_'+('kiln' if k==1 else 'storm')
    yield Pos('beacon_tally_arm',end,rot(0,-90),[d,1,1])
    yield Pos('beacon_tally_hinge',top,fixed)
    yield Pos(key,top,R)
    w=(3-24*opening) if k==1 else (16-32*opening)
    a=(3+13*opening)if k==1 else 7*opening
    for s in (-1,1):
        q=(.052,.661*s,-1.236)if k==1 else (-.066,.48*s,-1.199)
        yield Pos(key+('_l'if s<0 else '_r'),q@R+top,rot(0,s*a,s*w)@R)
def project(item):
    return geometry(item.name)*item.scale@item.R+item.at
def tools(i,side=0,core=0,zoom=0,aim=True,shot=0,energy=0,time=0):
    rail,axis,optical,top,x,y,z,s,flank,name=prism[i]
    if side:
        yield Pos('prism%d'%side,(x,y,z),scale=s)
        end=flank+.31
        yield Pos('prism_shoe',(x,(end+y)/2,z),rot(0,0,-90),[3.64*s,1.87*s,end-y+.04])
    if core:
        cx,cy,cz,u,_=caravan[i]
        offset=(cx,cy,cz)
        key,port,star=(('gilt','feed','crown'),('wing','upper','lower'),('cask','wheel','valve'))[core-4]
        A=energy;K=shot;B=sin(4.8*time)*A
        a=18*A+4*B+12*K
        x1,z1,r1,x2,z2,r2={
            4:(-.52*A+.43*K,0,0,-.19*A,0,57*A+13*K+2*B),
            5:(-.34*A,.18*A,a,-.34*A,-.18*A,-a),
            6:(0,0,63*A+54*(1-K)+2*B,-.39*A-.23*K,0,-18*A)
        }[core]
        yield Pos('beacon_gear_'+key+'_body',offset,scale=u)
        for name,t,v,r in [(port,x1,z1,r1),(star,x2,z2,r2)]:
            yield Pos('beacon_gear_'+key+'_'+name,(cx+t*u,cy,cz+v*u),rot(0,0,r),u)
    slide=shot*travel[i]if i in (1,30,35,38)else 0
    if aim:
        X,Z,T,W,I=optic[i][:5];j=5+4*zoom
        L,W2,r,b=optic[i][j:j+4]
        X-=slide
        foot=T+(.124 if zoom else -.268)
        rise=Z+b*W2+.024-foot
        yield Pos('optic_shoe',(X,0,foot),scale=(W,W,rise))
        yield Pos('prism%d'%zoom if zoom else 'optic_'+['quay','beacon','zenith'][int(I)],(X,0,Z),scale=(L,W2,W2))
        if zoom:yield Pos('prism_shoe',(X,0,T-.072),scale=(2.67*W,2.02*W,.446))
    elif zoom:
        yield Pos('prism%d'%zoom,(rail-slide,0,axis),scale=optical)
        cap=axis-2.9*optical
        yield Pos('prism_shoe',(rail-slide,0,(cap+top-.32)/2),scale=(2.7*optical,2.06*optical,cap-top+.36))
def poses():
    text=(SRC/'HandRig.cpp').read_text()
    table={}
    for line in text.splitlines():
        if not line.startswith(' {Rig::'):continue
        P=re.findall(r'Rig::(\w+),FVector\(([^)]+)\),FRotator\(([^)]+)\)',line)
        if len(P)!=2:continue
        def slot(k,p,r):
            return (k.lower(),np.fromstring(p,sep=','),np.fromstring(r,sep=','))
        i=len(table)
        table[i]=tuple(slot(*a)for a in P)
    assert len(table)>=60,len(table)
    return table
hands=poses()
def wrist(i):
    s=model(i)
    return hands[57+i-2 if 2<=i<=4 else s]
def smooth(a,b,x):
    u=min(1,max(0,(x-a)/(b-a)))
    return u*u*(3-2*u)
def dip(t):return smooth(0,.2,t)*(1-smooth(.7,1,t))
def drop(t):return smooth(.16,.4,t)*(1-smooth(.46,.7,t))
def camera(i,A=0,t=0,shot=0,scope=True,spell=0,roll=0):
    m=model(i);d=dip(t);b=drop(t)
    pitch,yaw,r,z=2,-23,70,9.5
    if i in (2,3,4)or 39<=m<=46:pitch,yaw,r,z=(-4,-13,56,3.)if i==2 else(-5,-14,65,3.2)
    if m>=47:
        r,pitch,yaw,z=[(52,-9,-24,9),(65,-7,-14,7.6),(65,-7,-14,7.6),(68,-5,-14,7.6),(65,-7,-14,3.2),(68,-5,-14,9),(63,-6,-16,7.7),(68,-5,-14,9),(68,-5,-14,7.6),(65,-7,-14,7.6)][m-47]
    if i==35:pitch,yaw,r,z=2,-10,45,6.
    g=np.array((38.-5*shot+11*b+(18 if m==22 else 7)*d,16-16*A-(3*d if i==35 else 0),
        (-20+2*A if m in (5,9,13,20)else -16+5*A)+z*d-10*spell))
    if i in (26,29):g+=(1-A)*np.array((2.,-2.15,-1.1)if i==26 else (1.2,-1.3,-.7))
    R=rot((1.6 if A>.6 else 4)*shot+pitch*d,-4*(1-A)+yaw*d,roll+r*d+18*spell)
    if scope:
        X,Z=optic[i][:2]
        g[2]-=(Z-prism[i][1])*smooth(.07,1,A)
        align=smooth(.5,.998,A)*max(0,1-shot*6)
        if t==0 and spell==0:g[1:]-=((X,0,Z)@R+g)[1:]*align
    return g,R
def interpolate(u,v,t):
    if t==0:return u
    if t==1:return v
    # Rodrigues rotation along the shorter quaternion arc.
    d=v@u.T
    axis=np.array([d[2,1]-d[1,2],d[0,2]-d[2,0],d[1,0]-d[0,1]])
    l=np.linalg.norm(axis)
    if l<1e-10:return u
    a=atan2(l,np.trace(d)-1)*t
    x,y,z=axis/l
    M=np.array([[0,-z,y],[z,0,-x],[-y,x,0]])
    return (np.eye(3)+sin(a)*M+(1-cos(a))*M@M)@u
def magazine(i,t):
    s=model(i)
    d=drop(t);u=t<.43
    if s in (0,1,4,5,6,13,20,22,24,33,39,41,43,47,48,49,50,52,53,54,55,56)and i!=40:
        p=s in (1,52,54)
        q=np.array((-4.4524 if p else {22:-14.3,13:10.,24:11.,33:10.5}.get(s,10.6 if (s==43 or 47<=s<=50 or 53<=s<=56)else 10.7 if s in (4,39,41)else 11.2),0,-12.437 if p else 0))
        f=smooth(.13 if p else .25,1,d)
        a=4*f*(1-f)
        v=np.array(((3.17388565*d if p else 0)-(6.8 if p else 9.8)*f-2.4*a,(26*f if p else 31.5)*f+(1.4 if u else -1.2)*a,-(18 if p else 27)*d-(6 if p else 5)*f))
        R=rot(-14*f-4*a,(12 if u else -12)*a,4*f-9*a)
        return v+q-q@R,R
    a=sin(pi*d)
    return np.array((-4*d-4*a,2*d+(3 if u else -4)*a+14*d**3,-32*d)),rot(-20*d,(16 if u else -19)*a,5*d-14*a)
def fingers(i,t=0,cast=0,stage=0,style='argent_g_',shot=0):
    s=model(i)
    gun=np.array([-7.15 if s==21 else -6.,4.,-9.])
    yield Pos(style+'hand_right',gun)
    yield Pos(style+'hand_trigger',gun+[7,-.55,3.2],rot(0,-10*shot,0))
    (slot,p,a),(nextslot,q,b)=wrist(i)
    rot0=rot(*a)
    if i==35:return # The left gun uses a separate pose.
    if t>0:
        fixed=i in (40,41)
        u=smooth(.04,.24,t)*(1-smooth(.64,.88,t)) if fixed else smooth(.01 if s==22 else .03,.16,t)*(1-smooth(.70,.94,t))
        if i==1:q=np.array([-9.5,0,-21.6]);b=(10,0,-90)
        v,r=magazine(i,t)
        end=q+np.array([0,0,-10*(1-smooth(.25,.47,t))]) if fixed else q@r+v
        R=rot(*b)if fixed else rot(*b)@r
        service=i in (2,3,4)or s>=39
        lift=np.array((3,-12.8,-10)if s in (4,39)else(-1.6,-4,-16.5))if service else np.array((-1.6,-12.8,-5))
        arc=sin(pi*u)
        w=u
        if i==1:
            j=1-u
            p=p*j**3+np.array([-6,-20,-7.93])*3*u*j*j+(end+[2.084,0,-11.818])*3*u*u*j+end*u**3
            w=smooth(.06,.75,u);arc*=1-smooth(.42,.76,u)
        else:p=p+(end-p)*u+lift*arc
        rot0=rot(0,0,-7*arc)@interpolate(rot0,R,w)@rot(0,-9*arc)
        if u>=.48:slot=nextslot
    if cast and stage>0:
        v,R=camera(i,spell=1-stage)
        p1,a1=[((38,-12,-11),(49,-31,39)),((34,-14,-13),(23,7,-63)),((39,-13,-11),(23,8,29))][cast-1]
        w=smooth(0,.23,stage)*(1-smooth(.6,1,stage))
        p=p*(1-w)+(w*(p1-v)+np.array([0,-9,-3])*sin(pi*w))@R.T
        rot0=interpolate(rot0,rot(*a1)@R.T,w)
        if w>.19:slot='ready'if w<.5 else ['cast','cup','point'][cast-1]
    yield Pos(style+'hand_'+slot,p,rot0)
