
"""Single authority for UE and Blender. Local quaternion keys, continuous transforms."""
import math
from SunprintModels import *
from math import acos,atan2,degrees
from functools import lru_cache
A=(0,0,0)
I=(0,0,0,1)
def quat(p=0,y=0,r=0):
    p,y,r=map(lambda v:radians(v*.5),(p,y,r))
    sp,cp=sin(p),cos(p);sy,cy=sin(y),cos(y);sr,cr=sin(r),cos(r)
    return (cr*sp*sy-sr*cp*cy,-cr*sp*cy-sr*cp*sy,cr*cp*sy-sr*sp*cy,cr*cp*cy+sr*sp*sy)
def inv(q):return -q[0],-q[1],-q[2],q[3]
def qmul(a,b):
    return (*add(add(mul(a[:3],b[3]),mul(b[:3],a[3])),cross(a[:3],b[:3])),a[3]*b[3]-dot(a[:3],b[:3]))
def spin(q,v):return qmul(qmul(q,(*v,0)),inv(q))[:3]
def blend(a,b,f):return add(mul(a,1-f),mul(b,f))
def qmix(a,b,t):return unit(blend(a,b if dot(a,b)>=0 else mul(b,-1),t))
def apply(t,v):return add(t[0],spin(t[1],v))
def combine(parent,child):return apply(parent,child[0]),qmul(parent[1],child[1])
def world(local):
    out=[]
    for t,k in zip(local,parents):
        out.append(t if k<0 else combine(out[k],t))
    return out
def localrot(a,b):return qmul(inv(a),b)
def keypath(t,rows):
    a=rows[0]
    for b in rows[1:]:
        if t<=b[0]:
            f=max(0,(t-a[0])/(b[0]-a[0]))
            return blend(a[1:],b[1:],f*f*(3-2*f))
        a=b
    return a[1:]
parents=(-1,0,0,2,3,0,5,6,0,0,4,0,11,12,13,11,15,16)
durations=(4.8,.84,1.32)
steps=(60,42,44)
@lru_cache(None)
def sole(i,j):
    return list({v for t,m,p,f in models[key(i,j)] for v in p if v[2]<-7})
def leg(i,j,t,run,cast,s,hip):
    """Solve foot contact against the actual articulated soles, YZ abduction then sagittal flex."""
    u=(t+(.5 if s>0 else 0))%1
    if run and not i:
        x,lift,pitch=keypath(u,[(0,20,0,4),(.43,-18,0,-2),(.51,-25,4,-24),(.64,-21,17,-36),(.76,-3,20,-26),(.9,19,7,8),(1,20,0,4)])
        lean=5+3*sin(tau*u)
        toe=5
    elif run:
        x,lift,pitch=keypath(u,[(0,26,0,7),(.37,-20,0,-6),(.47,-33,8,-30),(.59,-28,27,-54),(.75,-4,23,-33),(.88,28,9,7),(1,26,0,7)])
        lean=5;toe=7
    else:
        x=-s*(18 if i else 12)
        lift=pitch=0;lean=8 if i else 5;toe=12 if i else 7
    q=quat(pitch,s*toe,-s*lean*.25)
    ankle=lift-min(spin(q,p)[2]for p in sole(i,j+2))
    stretch=(hip-ankle)/cos(radians(lean))
    length=math.hypot(x,stretch)
    assert 5<length<=74.02,(i,j,t,hip,length)
    p=atan2(x,stretch)
    angle=lambda a,b:acos(max(-1,min(1,(a*a+length*length-b*b)/(2*a*length))))
    tilt=quat(0,0,-s*lean)
    thigh=qmul(tilt,quat(degrees(p+angle(39,35))))
    shin=qmul(tilt,quat(degrees(p-angle(35,39))))
    return (((0,s*(13.19+1.49*i),-9),thigh),((0,0,-39),localrot(thigh,shin)),((0,0,-35),localrot(shin,q)))

def pose(i,m,t):
    """Suri takes a bearing, Kest primes a rescue thrust. Deck torso and plate share a fixed datum."""
    run=m==1
    deck=m==0
    u=t*tau
    load,drive,settle=keypath(t,[
        (0,0,0,0),(.16,.79,0,0),(.27,1,.08,0),(.336,.29,.77,0),
        (.401,0,1,0),(.517,0,.78,.38),(.62,.04,.56,.98),(.76,.04,.21,.39),(.91,0,.02,.01),(1,0,0,0)]) if m==2 else (0,0,0)
    read,lift,flare=keypath(t,[
        (0,0,0,0),(.18,.56,.39,0),(.27,.94,.77,.36),(.334,.68,1,.87),(.392,.31,.81,1),
        (.5,.1,.54,.21),(.61,0,.29,.09),(.79,-.21,.16,.03),(.93,-.07,.06,0),(1,0,0,0)]) if deck else (0,0,0)
    if run:
        chest=quat(-15-12*i+(2.8+1.1*i)*cos(2*u+.1),-(9+5*i)*sin(u+.43),(4+2*i)*cos(u))
        hip=69.1-i*1.21+(2.81+.7*i)*cos(2*u+.16)
        gaze=quat(12+11*i,7*sin(u+.35),-3.2*cos(u))
    elif deck:
        chest=I
        hip=76
        gaze=quat(-2+2.7*sin(u+.31)-6*read+5*flare,-(23-6*i)*read+8*flare+3.6*sin(u+.55),-4.3*sin(u)+4.7*lift-3.1*read)
    else:
        chest=quat(1.69*sin(u)-(9+10*i)*drive+(3+3*i)*load,(11+14*i)*drive-(13+7*i)*load,4*load-4*drive)
        hip=77.6-i*1.7-(8.81+3.6*i)*load-(5.6+3.01*i)*drive
        gaze=quat(3.14*sin(u)+(6+8*i)*drive-5.21*load,-(8+9*i)*drive+11.44*load,2.9*load-1.7*settle)
    origin=A if deck else add((0,(3+2*i)*cos(u) if run else 0,hip+9),spin(chest,(0,0,52)))
    P=[(origin,chest),((0,0,-.77+.39*sin(u)),gaze)]
    for s in sides:
        left=s<0
        if run:
            swing=s*cos(u+.18)
            upper=quat(10+(42+12*i)*swing,s*4,-s*(28+4*i+4*sin(u+.32)))
            fore=quat(88+(27+11*i)*swing,s*7,-s*4)
            hand=quat(79+(24+12*i)*swing,s*7,-s*7)
        else:
            a=-7+19*lift+(65+14*i)*drive-14*load if left else -10+15*read-(21+19*i)*drive+16*load
            upper=quat(a,s*(6+3*read+6*load),-s*(25+3*i+6*lift+(14 if left else 13)*drive+7*load))
            b=93+(23-4*i)*lift+6*flare+(15-6*i)*drive+20*load if left else 59+(24-9*i)*read-(27+21*i)*drive+29*load
            fore=quat(b,s*6,-s*3)
            hand=quat(b+(-5+7*flare if left else 4),s*-2,(-11+9*flare if left else 18))
            if left:hand=qmul(hand,quat(0,-71+11*read-8*drive))
        P.extend([((0,s*(28.5+5.1*i),-13+.48*sin(u)),upper),((0,0,-24),localrot(upper,fore)),
            ((0,0,-23-2.6*i),localrot(fore,hand))])
    for s in sides:
        if not i:
            fold=3.9+1.61*sin(u+.23*s)+3.57*read+4.08*flare+21.3*drive-3.9*load
            blade=quat(5.6+2.37*sin(u)+11*load+2.5*drive,s*(4.14+3.7*sin(u+.29*s)+7.1*settle),s*fold)
            if run:blade=quat(17+2.1*sin(2*u),s*(7.6+2.2*cos(u)),s*(13+3*sin(u+s)))
        else:
            fold=1.5+2.6*sin(u+.34*s)+4.9*read+5*flare+22*drive-8.3*load
            blade=quat(3.3+2.2*sin(u)+13.7*load-2.3*drive,s*(4+1.7*cos(u)+5.2*settle),s*fold)
            if run:blade=quat(13+3.1*cos(u),s*(8+3*sin(u)),s*(12+4*sin(u+.42*s)))
        P.append(((-27-2.61*i,s*14,-12),blade))
    # Counter-rotate the device about its suspension axis so that the optical plane stays legible.
    arm=world(P)[4][1]
    if not i:
        device=quat(-6+6*sin(u)+12*drive,7-12*sin(u+.51),-(360*t+56*flare+103*drive))
        gap=(1,-15,8) if run else (2+42*drive+19*settle,-4-2*read-9*load,18.31+4*flare+9*drive)
    else:
        device=quat(-3+3*sin(u)+19*drive,10+12*cos(u),720*t+136*flare+252*drive+81*settle)
        gap=(0,-15,7) if run else (4+26*drive+8*load,-3.8-1.7*read-9*load,18.11+3*flare+7*drive+9*settle+6*load)
    P.append((add((0,0,-9.6),spin(inv(arm),gap)),localrot(arm,device)))
    P.append(((0,0,-52),inv(chest)))
    for j,s in ((12,-1),(15,1)):P.extend(leg(i,j,t,run,drive,s,hip))
    return P

@lru_cache(None)
def keys(i,m):
    # Centimeter position hundredths and unit quaternion signed shorts.
    return tuple(tuple(tuple(int(round(v*scale)) for part,scale in ((p,100),(q,32767))for v in part) for p,q in pose(i,m,j/steps[m])) for j in range(steps[m]))
def sample(i,m,t):
    a=keys(i,m);u=t%1*steps[m];f=int(u)
    for k,b in zip(a[f],a[(f+1)%steps[m]]):
        yield (mul(blend(k[:3],b[:3],u-f),.01),qmix(unit(k[3:]),unit(b[3:]),u-f))
def exportmotion():
    out=['// Generated by Art/SunprintMotion.py. Local position x100 and unit quaternion x32767.']
    for i in range(2):
        out.append('static constexpr const TCHAR* SunprintMesh%d[] = {'%i+','.join('TEXT("'+key(i,k)+'")' for k in range(len(joints)))+'};')
        for m in range(3):
            out.append(f'static constexpr FJointKey SunprintRig{i}{m}[] = {{')
            for j,row in enumerate(keys(i,m)):
                assert all(abs(v)<=32767 for p in row for v in p)
                out.append('    '+','.join('{'+','.join(map(str,p))+'}' for p in row)+',')
            out.append('};')
    out.append('static constexpr FClip SunprintClips[2][3] = {')
    for i in range(2):
        out.append('    {'+','.join(f'{{SunprintRig{i}{m},{steps[m]},{durations[m]}f}}'for m in range(3))+'},')
    out.append('};')
    (HERE.parent/'Source/Flux/SunprintMotion.inl').write_bytes(('\n'.join(out)+'\n').encode())
if __name__=='__main__':
    build();exportmotion()

