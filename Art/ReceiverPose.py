"""Highline-aligned camera fixtures for the Kestrel and P9. Distances in cm."""
from Receiver import *
from functools import lru_cache
A=(0,0,0)
ONE=(1,1,1)
GRIPS=(('vertical',(15.4,-5.22,-6.14),(-2,0,0)),('pair',(-5.88,-7.18,-7.93),A))
@lru_cache(None)
def read(name):
    for folder in (OUT,GLOVE,LEGACY):
        rows=data(name,folder)
        if rows:return list(deserialize(rows))
    raise FileNotFoundError(name)
def receiver(i,ads=0,reload=0,sprint=0,spell=0,kick=0):
    t=reload
    dip=smooth(0,.2,t)*(1-smooth(.7,1,t))
    rack=sin(pi*max(0,min(1,(t-.7)*5)))
    drop=smooth(.16,.4,t)*(1-smooth(.46,.7,t))
    p=(38-2*rack-3*sprint-5*kick+11*drop+7*dip,16-16*ads,-16+5*ads+9.5*dip-10*spell)
    r=((1.6 if ads>.6 else 4)*kick+2*dip-7*sprint,-4*(1-ads)-23*dip-11*sprint,70*dip+5*rack+18*spell)
    return p,r
def magazine(t):
    d=smooth(.16,.4,t)*(1-smooth(.46,.7,t));h=sin(pi*d)
    return ((-4*d-4*h,2*d+(3 if t<.43 else -4)*h+14*d**3,-32*d),(-20*d,(16 if t<.43 else -19)*h,5*d-14*h),d<.96)
def support(i,t):
    tag,g,r=GRIPS[i]
    mg,mr,visible=magazine(t)
    if i==1:
        a=smooth(.04,.24,t)*(1-smooth(.64,.88,t))
        p=(1,-5.4,-16.8-10*(1-smooth(.25,.47,t)))
        q=(-24,3,0)
    else:
        a=smooth(.03,.16,t)*(1-smooth(.7,.94,t))
        p=add(mg,spin((8.421,-4.945,-11.815),mr))
        q=mr
    arc=sin(pi*a)
    return ('load' if a>=.48 else tag, add(mix(g,p,a),(-1.6*arc,-12.8*arc,-5*arc)),add(mix(r,q,a),(0,-9*arc,-7*arc)))
def sleeve(wrist,elbow):
    x,y,z=sub(wrist,elbow)
    d=math.dist(wrist,elbow)
    return (math.degrees(math.atan2(z,math.hypot(x,y))),math.degrees(math.atan2(y,x)),0),(max(.91,min(1.55,d/32)),1,1)
def motion(i,ads=0,t=0,kick=0,sprint=0,old=False,spell=0,operator='vega'):
    name=('rifle','pistol')[i] if old else MODELS[i]
    pos,angles=receiver(i,ads,t,sprint,spell,kick)
    mag,mr,show=magazine(t)
    yield 'Root',pos,angles,ONE,None
    yield name+'_frame',A,A,ONE,'Root'
    yield operator+'_pin',A,A,ONE,'Root'
    if i==0 and show:yield name+'_mag',mag,mr,ONE,'Root'
    if not old:
        k=max(kick,sin(pi*max(0,min(1,(t-.65)*4))))
        yield name+'_action',(-SLIDES[i]*k,0,0),A,ONE,'Root'
    yield 'hand_right',RIGHT,A,ONE,'Root'
    yield 'hand_trigger',add(RIGHT,TRIGGER),(0,-10*kick,0),ONE,'Root'
    tag,left,lr=support(i,t)
    if spell:
        yield 'hand_cast',(38,-12,-11),(49,-31,39),ONE,None
        wrist=(38,-12,-11)
    else:
        yield 'hand_'+tag,left,lr,ONE,'Root'
        wrist=add(pos,spin(left,angles))
    for side,w,e in [('left',wrist,(6,-25+2*sprint+1.5*ads,-42-2.25*sprint)),
                     ('right',add(pos,spin(RIGHT,angles)),(6,28-2*sprint-1.5*ads,-42-2.25*sprint))]:
        u,s=sleeve(w,e)
        yield 'sleeve_'+side,w,u,s,None
def inspect(i,yaw=0,old=False):
    key=(('rifle','pistol')[i] if old else MODELS[i])+'_preview'
    box=bounds(read(key))
    center=tuple((lo+hi)/2 for lo,hi in box)
    extent=tuple((hi-lo)/2 for lo,hi in box)
    ratio=16/9
    h=.79*math.tan(radians(40));v=.61*math.tan(radians(40))/ratio
    r=(0,90+yaw,12)
    d=23;offset=.046*d/ratio
    scale=d*.69/max(1,extent[0])
    for j in range(8):
        x,y,z=spin(tuple(k*(1 if j&(1<<i) else -1) for i,k in enumerate(extent)),r)
        scale=min(scale,d*h/max(.01,abs(y)-x*h),(d*v-offset)/max(.01,abs(z)-x*v))
    yield key,sub((d,0,offset),spin(mul(center,scale),r)),r,(scale,)*3,None
def scene(i,frame):
    if frame>=100:return list(inspect(i,(-1 if frame==100 else 1)*68 if frame!=101 else 0)),80
    a=smooth(1,13,frame)*(1-smooth(23,34,frame))
    k=max(0,1-abs(frame-17)*.25)
    t=max(0,min(1,(frame-34)/36))
    run=smooth(70,79,frame)*(1-smooth(79,88,frame))
    return list(motion(i,ads=a,t=t,kick=k,sprint=run,spell=int(89<=frame<=96))),94-26*a
def posed(items):
    for key,p,r,s,parent in items:
        if key=='Root':
            wp,wr=p,r
            continue
        def place(v):
            q=add(p,spin(tuple(i*j for i,j in zip(v,s)),r))
            return add(wp,spin(q,wr)) if parent else q
        for c,a,b,d in read(key):yield c,place(a),place(b),place(d)

