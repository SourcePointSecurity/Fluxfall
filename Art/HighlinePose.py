"""Shared pose definitions and fit report. Rotations in degrees (UE pitch,yaw,roll)."""
import sys,csv
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Highline import *
from functools import lru_cache
A=(0.,0.,0.)
def compact(v):return tuple(round(x,3) for x in v)
# Explicit wrist origins. All anchors are relative to the receiver, including the adjusted
# lower-barrel profiles. The mounted weapon controls the camera-space pose.
GRIPS=[
('vertical',(15.4,-5.22,-6.14),(-2,0,0)),
('pair',(-5.88,-7.18,-7.93),A),
('cradle',(32,-9.2,-5.04),(1,0,0)),
('cradle',(28,-9.06,-4.5),A),
('vertical',(15.4,-5.22,-6.14),(-2,0,0)),
('cradle',(33,-9.2,-4.31),A),
('cradle',(27,-9.2,-4.31),A),
('pair',(-5.88,-7.18,-7.93),A),
('cradle',(32,-9.2,-5.45),A),
('cradle',(33,-9.2,-5.31),A),
('cradle',(28,-8.65,-8.86),A),
('vertical',(15.43,-5.03,-6.12),(-2,0,0)),
('vertical',(15.32,-5.23,-6.14),(-4,0,0)),
('cradle',(33,-8.31,-5.48),A),
('cradle',(32,-8.7,-5.37),A),
('vertical',(15.72,-5.43,-7.48),(-1,0,0)),
('cradle',(28,-9.77,-7.27),A),
('vertical',(15.21,-5.25,-6.36),(-3,0,0)),
('vertical',(15.72,-5.43,-7.48),(-1,0,0)),
('cradle',(32,-8.88,-6.92),A),
('cradle',(33,-9.1,-3.73),A),
('cradle',(27.11,-9.62,-10.12),A),
('vertical',(15.74,-5.25,-6.93),(-1,0,0)),
('cradle',(32,-8.6,-6.22),(-2,0,0)),
('vertical',(15.74,-5.25,-6.93),(-1,0,0)),
('cradle',(28,-9.11,-4.54),A)]
def firing(i):return (-7.15,4,-9) if i==21 else RIGHT
def receiver(i,ads=0,reload=0,sprint=0,spell=0):
    dip=smooth(0,.2,reload)*(1-smooth(.7,1,reload))
    rack=sin(pi*max(0,min(1,(reload-.7)*5)))
    deep=i in [5,9,13,20]
    drop=smooth(.16,.4,reload)*(1-smooth(.46,.7,reload))
    p=(38-2*rack-3*sprint+11*drop+(18 if i==22 else 7)*dip,
       16-16*ads,(-20+2*ads if deep else -16+5*ads)+9.5*dip-10*spell)
    r=(2*dip-7*sprint,-4*(1-ads)-23*dip-11*sprint,70*dip+5*rack+18*spell)
    return p,r
def magazine(t):
    d=smooth(.16,.4,t)*(1-smooth(.46,.7,t));h=sin(pi*d)
    return ((-4*d-4*h,2*d+(3 if t<.43 else -4)*h+14*d*d*d,-32*d),(-20*d,(16 if t<.43 else -19)*h,5*d-14*h),d<.96)
@lru_cache(None)
def reload_socket(i):
    if i==1:return ('load',(1,-5.4,-16.8),(-24,3,0),'slide')
    if i==2:return ('load',(7,-5.6,-9.4),(7,0,0),'tube')
    mag=bounds(list(deserialize(data(NAMES[i]+'_mag'))))
    (a,b),(l,r),(bottom,top)=mag
    if i==7:return ('load',(b-8.7,l-2.64,1.6),A,'drum')
    if r-l>10:
        return ('box',((a+b)*.5,l-5.63,bottom-(2.37 if i in [10,16,19,25] else 2.17)),A,'box')
    if i==24:return ('load',(b-9.59,l-2.02,bottom+3.73),A,'stick')
    return ('load',(b-8.71,l-2.58,bottom+3.73),A,'rear' if i==22 else 'stick')
def reload_wrist(i,t):
    name,g,r=GRIPS[i]
    n,p,q,kind=reload_socket(i)
    mag,rot,visible=magazine(t)
    if i in (1,2):
        a=smooth(.04,.24,t)*(1-smooth(.64,.88,t))
        p=add(p,(0,0,-10*(1-smooth(.25,.47,t))))
    else:
        a=smooth(.01 if i==22 else .03,.16,t)*(1-smooth(.7,.94,t))
        p=add(mag,spin(p,rot))
        q=rot
    w=mix(g,p,a)
    arc=sin(pi*a)
    w=add(w,(-1.6*arc,-12.8*arc,-5*arc))
    return (n if a>=.48 else name,w,add(mix(r,q,a),(0,-9*arc,-7*arc)))
def sleeve(wrist,elbow):
    # axis +X from the elbow to wrist. Do not scale width when the arm extends.
    x,y,z=sub(wrist,elbow)
    d=math.dist(wrist,elbow)
    return (math.degrees(math.atan2(z,math.hypot(x,y))),math.degrees(math.atan2(y,x)),0),(max(.91,min(1.55,d/32)),1,1)
def cast_wrist(kind='cast'):
    # Camera space. All fingers reach left of the reticle.
    return {'cast':((38,-12,-11),(49,-31,39)),
            'point':((39,-13,-11),(23,8,29)),
            'cup':((34,-14,-13),(23,7,-63)),
            'ready':((30,-16,-18),(25,-9,33))}[kind]
def report():
    with (HERE/'HighlineFit.csv').open('w',encoding='utf8',newline='') as f:
        w=csv.writer(f)
        w.writerow(['id','model','left','x','y','z','pitch','yaw','roll','load','loadX','loadY','loadZ','loadPitch','loadYaw','loadRoll','type','hipCameraX','hipCameraY','hipCameraZ','adsCameraX','adsCameraY','adsCameraZ'])
        for i,(n,p,r) in enumerate(GRIPS):
            sock,q,t,k=reload_socket(i)
            view=[]
            for aim in [0,1]:
                a,b=receiver(i,aim)
                view.extend(compact(add(a,spin(p,b))))
            w.writerow([i,NAMES[i],n,*p,*r,sock,*compact(q),*t,k,*view])
if __name__=='__main__':report()



