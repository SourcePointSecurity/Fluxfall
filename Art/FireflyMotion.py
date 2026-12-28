
"""Single authority for UE and Blender. Local quaternion keys, continuous transforms."""
import math
from FireflyFigures import *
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
        x,lift,pitch=keypath(u,[(0,22,0,4),(.32,-17,0,-4),(.45,-32,7,-29),(.6,-31,21,-49),(.74,-7,25,-30),(.88,24,10,7),(1,22,0,4)])
        lean=5+3*sin(tau*u)
        toe=5
    elif run:
        x,lift,pitch=keypath(u,[(0,20,0,4),(.51,-19,0,-3),(.62,-26,9,-17),(.79,-7,14,-18),(.89,18,6,7),(1,20,0,4)])
        lean=5;toe=7
    else:
        x=-s*(13 if i else 17)*(1+cast*.43)
        lift=pitch=0;lean=7+5*cast;toe=8+s*cast*7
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
    # Rill flicks a reel over the shoulder then springs into a low throw.
    # Orris balances a bell on an open palm and calls it forward on the downbeat.
    wind,strike,rebound=keypath(t,[(0,0,0,0),(.19,.84,0,0),(.28,1,.1,0),(.394,.08,1,0),(.52,0,.86,.57),
        (.608,.11,.61,1),(.74,.04,.32,.28),(.88,.04,.07,0),(1,0,0,0)]) if m==2 else (0,0,0)
    read,lift,pulse=keypath(t,[(0,0,0,0),(.14,.11,.35,0),(.27,.9,.78,.22),(.34,1,.92,1),(.413,1,.99,.29),(.51,.79,.64,.14),
        (.644,.36,.43,.58),(.77,.22,.35,.11),(.89,.13,.21,0),(1,0,0,0)])if deck else (0,0,0)
    if run:
        chest=quat(-29+13*i+2.93*cos(2*u),(-17+7*i)*sin(u+.32),(7-4*i)*cos(u))
        hip=69-i*1.9+(3.49-i*1.11)*cos(2*u+.12)
        gaze=quat(24-12*i,13*sin(u+.28),-3.2*cos(u))
    else:
        chest=quat((1.17+1.57*i)*sin(u)-(16-9*i)*strike+5*wind,2.11*sin(u)+(26-16*i)*strike-(17-8*i)*wind,
                   4*wind-3*strike+(4-2*i)*read)
        hip=79.23-2.7*i-12.78*wind-7.44*strike
        gaze=quat((-3-3*i)*read+4*pulse+3.38*sin(u)+7*strike-3*wind,
            -(24+9*i)*read+12*pulse-13*strike+4*sin(u+.78),-3.67*sin(u)+5.38*pulse+3*wind)
    at=A if deck else add((0,(5-3*i)*cos(u) if run else 0,hip+9),spin(chest,(0,0,52)))
    P=[(at,chest),((0,0,-.68),gaze)]
    for s in sides:
        if run:
            swing=s*cos(u+.24)
            upper=quat(13+(59-19*i)*swing,s*6,-s*(25-5*i+6*sin(u)))
            fore=quat(92+(47-17*i)*swing,s*5,-s*4)
            hand=quat(81+(41-14*i)*swing,s*6,-s*7)
        else:
            left=s<0
            a=-7+(17+6*i)*lift+(86-28*i)*strike-24*wind if left else -12+(-3+22*i)*read-(51-14*i)*strike+24*wind
            upper=quat(a,s*(6+3*read+6*wind),-s*(24+4*i+(7+1*i)*lift+(12 if left else 17)*strike+7*wind))
            b=94+29*lift+8*pulse+(16-8*i)*strike+18*wind if left else 66+(8+33*i)*read-(67-29*i)*strike+21*wind
            fore=quat(b,s*5,-s*2)
            hand=quat(b+(-6+7*pulse if left else 4),s*-2,(-13+9*pulse if left else 19))
            if left:hand=qmul(hand,quat(0,-69+12*read-11*strike))
        P+=[((0,s*(28.5+5.1*i),-13+.55*sin(u)),upper),((0,0,-24),localrot(upper,fore)),
            ((0,0,-23-2.6*i),localrot(fore,hand))]
    if i:
        for s in sides:
            P.append(((-26,17.82*s,-10),quat(1+3*cos(u+s)+7*wind,s*(5+3*read),-s*(8+5*sin(u+s)+10*pulse+17*strike))))
    else:
        root=(-17,12,-30)
        base=quat(2+7*sin(u)-5*strike,6+6*cos(2*u+.33),-6-5*cos(u)-6*strike) if not run else quat(9+4*sin(2*u),24+7*sin(u),23-9*cos(u))
        tip=quat(-4+5*sin(u-.7),3+13*cos(u-1),-4-13*cos(u-.71)+11*pulse) if not run else quat(5,19+6*sin(u-.7),13*cos(u-.76))
        P.extend([(root,base),(add(root,spin(base,(-14,38,16))),tip)])
    arm=world(P)[4][1]
    if not i:
        device=quat(-7+4*sin(u),-12+18*sin(u+.5),-(720*t+75*strike))
        gap=(0,-15,6) if run else (7+54*strike+34*rebound,-4-1*read-14*wind,17.11+4.11*pulse+8*strike)
    else:
        device=quat(-6+2*sin(u)+25*strike,16*cos(u),7*sin(2*u)+15*pulse+13*rebound)
        gap=(0,-16,5)if run else (3+36*strike+8*wind,-3-2.3*read-11*wind,16.72+3.5*pulse+6*strike+12*rebound+6*wind)
    P.append((add((0,0,-9.6),spin(inv(arm),gap)),localrot(arm,device)))
    P.append(((0,0,-52),inv(chest)))
    for j,s in ((12,-1),(15,1)):P.extend(leg(i,j,t,run,strike,s,hip))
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
    out=['// Generated by Art/FireflyMotion.py. Local position x100 and unit quaternion x32767.']
    for i in range(2):
        out.append('static constexpr const TCHAR* FoxbellMesh%d[] = {'%i+','.join('TEXT("'+key(i,k)+'")' for k in range(len(joints)))+'};')
        for m in range(3):
            out.append(f'static constexpr FJointKey FoxbellRig{i}{m}[] = {{')
            for j,row in enumerate(keys(i,m)):
                assert all(abs(v)<=32767 for p in row for v in p)
                out.append('    '+','.join('{'+','.join(map(str,p))+'}' for p in row)+',')
            out.append('};')
    out.append('static constexpr FClip FoxbellClips[2][3] = {')
    for i in range(2):
        out.append('    {'+','.join(f'{{FoxbellRig{i}{m},{steps[m]},{durations[m]}f}}'for m in range(3))+'},')
    out.append('};')
    (HERE.parent/'Source/Flux/FireflyMotion.inl').write_bytes(('\n'.join(out)+'\n').encode())
if __name__=='__main__':
    build();exportmotion()

