
"""Single authority for UE and Blender. Local quaternion keys, continuous transforms."""
import math
from FurnaceFigures import *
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
    """Place a skate or a work boot. Roll is solved before the two-link knee.
    The bearing surfaces of the wheels, not the shoe, touch the floor.
    """
    u=(t+(.5 if s>0 else 0))%1
    if run and not i:
        # Push off the outer roller, cross the shin under the torso, glide.
        x,lift,pitch,lean,toe=keypath(u,[(0,18,0,1,4,3),(.28,-8,0,0,14,12),
           (.48,-30,0,-7,30,26),(.63,-32,13,-23,33,32),(.8,-5,18,-14,14,18),(.92,18,4,3,6,6),(1,18,0,1,4,3)])
    elif run:
        x,lift,pitch=keypath(u,[(0,18,0,0),(.49,-19,0,0),(.61,-29,14,-24),(.74,-14,21,-31),(.88,19,9,6),(1,18,0,0)])
        lean=4.;toe=3
    else:
        x=(1 if s<0 else -1)*(12 if i else 16)*(1+cast*.51)
        lift=pitch=0;lean=6+5*cast;toe=9+s*cast*5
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
    run=m==1;deck=m==0
    u=t*tau
    send,wind,recover=keypath(t,[(0,0,0,0),(.15,.08,.67,0),(.27,.19,1,0),(.39,1,.06,0),
        (.49,.93,0,.29),(.65,.52,0,1),(.79,.1,.1,.41),(.94,0,0,0),(1,0,0,0)]) if m==2 else (0,0,0)
    read,lift,pulse=keypath(t,[(0,0,0,0),(.14,.13,.23,0),(.32,.94,.82,.31),(.39,1,1,1),
        (.48,.97,.85,.14),(.62,.59,.74,0),(.79,.16,.31,0),(.92,0,.02,0),(1,0,0,0)]) if deck else (0,0,0)
    if run:
        chest=quat(-32+11*i+2.18*cos(2*u),(-18+8*i)*sin(u+.29),(9-5*i)*cos(u))
        hip=72.17-i*2.94+(3.2-i*.48)*cos(2*u+.5)
    else:
        chest=quat(1.39*sin(u)-(16-7*i)*send+6*wind,1.4*sin(u)+(26-15*i)*send-(22-13*i)*wind,
                   3.8*wind-2*send+read*(2.61-i))
        hip=80.15-4.71*i-13.22*wind-8.12*send
    at=A if deck else add((0,(7-5*i)*cos(u) if run else 0,hip+9),spin(chest,(0,0,52)))
    gaze=quat(28-10*i if run else (-7-4*i)*read+1.84*sin(u)+4*send,
              12*sin(u+.29) if run else -23*read-12*send+4.73*cos(u),-2.41*cos(u)+2.41)
    P=[(at,chest),((0,0,-.51),gaze)]
    for s in sides:
        if run:
            swing=-s*cos(u+.31)
            a=quat(14-(64-13*i)*swing,s*4,-s*(31-9*i+7*sin(u)))
            fore=quat(93-(66-23*i)*swing,s*5,-s*3)
            h=quat(89-(61-17*i)*swing,s*5,-s*6)
        else:
            left=s<0
            a=quat((-3+(19+6*i)*lift+(89-23*i)*send-18*wind if left else -12+16*read-(51-15*i)*send+28*wind),
                s*(4+3*read+8*wind),-s*(27+1.81*i+(8+3*i)*lift+(16 if left else 14)*send+7*wind))
            b=(99+23*lift+5*pulse+(18-11*i)*send+22*wind if left else 91+13*read-(70-42*i)*send+16*wind)
            fore=quat(b,s*3,s*3)
            h=quat(b+(-8+5*pulse if left else 1),s*-3,(-12+8*pulse if left else 16))
            if left:h=qmul(h,quat(0,-65+12*read-8*send))
        P+=[((0,s*(30.2+3.86*i),-13+(.54*sin(u) if deck else 0)),a),
            ((0,0,-24),localrot(a,fore)),((0,0,-23-2.6*i),localrot(fore,h))]
    for s in sides:
        if i:a=quat(-7+3*sin(2*u+s)-8*send,s*(3+4*pulse),-s*(3+1.8*sin(u+s)+7*pulse+8*send))
        else:a=quat(-9+5*cos(u+s)-8*send,s*(5+5*pulse),-s*(7+3*sin(u+s)+7*pulse+12*send))
        P.append(((-18,15*s,-5.3),a))
    # Orientation and center relative to the left palm, including an
    # independent trajectory during the throw. No detached pieces in the rig.
    arm=world(P)[4][1]
    if not i:
        tilt=quat(64+6*sin(u)-45*send if not run else 24,5*sin(u),-14+8*read)
        device=qmul(tilt,quat(0,t*720+149*send))
        gap=(0,-21,4)if run else (4+54*send+30*recover,-3-2*read-13*wind,21.51+3.41*pulse+9*send)
    else:
        device=quat(-9+4.7*sin(u)+11*send,-37-24*sin(u)+46*send,7*send)
        gap=(0,-24,2)if run else (1+37*send+9*wind,-1.24-4.7*read-14*wind,15.8+3.2*pulse+7*send+11*recover+3*wind+5.6*read)
    P.append((add((0,0,-9.6),spin(inv(arm),gap)),localrot(arm,device)))
    P.append(((0,0,-52),inv(chest)))
    for j,s in ((12,-1),(15,1)):P.extend(leg(i,j,t,run,send,s,hip))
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
    out=['// Generated by Art/FurnaceMotion.py. Local position x100 and unit quaternion x32767.']
    for i in range(2):
        out.append('static constexpr const TCHAR* FoundryMesh%d[] = {'%i+','.join('TEXT("'+key(i,k)+'")' for k in range(len(joints)))+'};')
        for m in range(3):
            out.append(f'static constexpr FJointKey FoundryRig{i}{m}[] = {{')
            for j,row in enumerate(keys(i,m)):
                assert all(abs(v)<=32767 for p in row for v in p)
                out.append('    '+','.join('{'+','.join(map(str,p))+'}' for p in row)+',')
            out.append('};')
    out.append('static constexpr FClip FoundryClips[2][3] = {')
    for i in range(2):
        out.append('    {'+','.join(f'{{FoundryRig{i}{m},{steps[m]},{durations[m]}f}}'for m in range(3))+'},')
    out.append('};')
    (HERE.parent/'Source/Flux/FurnaceMotion.inl').write_bytes(('\n'.join(out)+'\n').encode())
if __name__=='__main__':
    build();exportmotion()

