
"""Single authority for UE and Blender. Local quaternion keys, continuous transforms."""
from Solstice import *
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
durations=(4.8,.68,1.2)
steps=(48,32,30)
@lru_cache(None)
def sole(i,j):
    return list({v for t,m,p,f in models[key(i,j)] for v in p if v[2]<-8})
def leg(i,j,t,run,cast,s,hip):
    if run:
        u=(t+(.5 if s>0 else 0))%1
        # Feet move at a constant speed during stance. Flex begins before toe-off.
        if u<.36:x,lift,pitch=25-52*u/.36,0,0
        else:
            x,lift,pitch=keypath(u,[(.36,-27,0,0),(.48,-43,19,-37),(.58,-38,37,-51),(.73,1,39,-28),(.89,31,13,6),(1,25,0,0)])
        if i:x*=.8;lift*=.78
    else:x,lift,pitch=((14 if s<0 else -12)*(.67+cast*.47),0,0)
    # Ankle height compensates for the furthest point of the rolled boot.
    q=quat(pitch)
    ankle=lift-min(spin(q,p)[2]for p in sole(i,j+2))
    drop=hip-ankle
    length=sqrt(x*x+drop*drop)
    assert 5<length<=74.02,(i,j,t,hip,length)
    p=atan2(x,drop)
    angle=lambda a,b:acos(max(-1,min(1,(a*a+length*length-b*b)/(2*a*length))))
    thigh=degrees(p+angle(39,35));shin=degrees(p-angle(35,39))
    return (((0,s*(13.21+1.43*i),-9),quat(thigh)),((0,0,-39),quat(shin-thigh)),((0,0,-35),quat(pitch-shin)))
def pose(i,m,t):
    run=m==1;deck=m==0
    u=t*tau
    # Cast rises and recoils before it settles back at its starting pose.
    cast,coil=keypath(t,[(0,0,0),(.20,.12,.8),(.30,.31,1),(.40,1,0),(.52,.92,.22),(.68,.39,.11),(.9,0,0),(1,0,0)]) if m==2 else (0,0)
    # Deck studies pause to follow the device before looking up.
    read,lift,beat=keypath(t,[(0,0,0,0),(.16,.29,.18,0),(.33,1,1,.16),(.40,1,.9,1),
        (.49,.95,.84,.16),(.68,.32,.65,0),(.87,0,.02,0),(1,0,0,0)]) if deck else (0,0,0)
    chest=quat(-27+5*i+2*cos(2*u),-12*sin(u),3*cos(u)) if run else quat((-15+8*i)*cast+4*coil,(21-27*i)*cast-12*coil,2*coil)
    hip=(69.12+2.34*cos(u*2+.13)) if run else 77.31-i*1.89-10.71*coil-8.12*cast
    at=A if deck else add((0,0,hip+9),spin(chest,(0,0,52)))
    P=[(at,chest),((0,0,-.41),quat(25-5*i if run else (-7-4*i)*read+2.1*sin(u),8*sin(u) if run else -22*read-8*cast+5*cos(u),3.1*sin(u)))]
    for s in sides:
        if run:
            # Arms counter-rotate against each stride.
            swing=-s*cos(u+.28)
            a=quat(11-66*swing,s*4,-s*19)
            fore=quat(98-53*swing,s*2,-s*2)
            h=quat(103-49*swing,s*3,-s*7)
        else:
            left=s<0
            a=quat((-4+(21+6*i)*lift+(96-23*i)*cast-16*coil if left else -9+14*read-(65-16*i)*cast+17*coil),
                (3+4*read if s<0 else -3-6*read)*s,-s*(25+2.1*i+(5+8*i)*lift+(16 if left else 11)*cast))
            b=(101+25*lift+6*beat+(18-10*i)*cast+24*coil if left else 91+16*read-(77-51*i)*cast+14*coil)
            fore=quat(b,(2*s if left else 2-2*read),s*3)
            h=quat(b+(-9+4*beat if left else 1),s*-3,(-12+9*beat if left else 16))
        P+= [((0,s*(30.6+1.2*i),-13+(.67*sin(u) if deck else 0)),a),
             ((0,0,-24),localrot(a,fore)),((0,0,-23-3.6*(s<0 and i)),localrot(fore,h))]
    for s in sides:
        a=quat((-25+7*cos(u+s) if run else -5+4*sin(u+s)-25*cast) if not i else -6+2*sin(2*u+s),s*(2+4*beat+14*cast),-s*(4+2*sin(u+s)+12*beat+13*cast))
        P.append(((-18,15*s,-5.3),a))
    # Wrist-carried parrying blade / waystone. Keep broad face toward the viewer.
    arm=world(P)[4][1]
    device=quat(5*sin(u),8*sin(u),14*sin(u)-42*cast) if not i else quat(13*sin(u),t*360,9*beat)
    center=add((0,0,-9.6),spin(inv(arm),((0,-18,2) if run else (4,-4-3.5*read-2*i*read,24.95-.46*i+4.12*beat+7*i*cast))))
    P.append((center,localrot(arm,device)))
    P.append(((0,0,-52),inv(chest)))
    for j,s in ((12,-1),(15,1)):P.extend(leg(i,j,t,run,cast,s,hip))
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
    out=['// Generated by Art/SolsticeMotion.py. Local position x100 and unit quaternion x32767.']
    for i in range(2):
        out.append('static constexpr const TCHAR* SolMesh%d[] = {'%i+','.join('TEXT("'+key(i,k)+'")' for k in range(len(joints)))+'};')
        for m in range(3):
            out.append(f'static constexpr FJointKey SolRig{i}{m}[] = {{')
            for j,row in enumerate(keys(i,m)):
                assert all(abs(v)<=32767 for p in row for v in p)
                out.append('    '+','.join('{'+','.join(map(str,p))+'}' for p in row)+',')
            out.append('};')
    out.append('static constexpr FClip SolClips[2][3] = {')
    for i in range(2):
        out.append('    {'+','.join(f'{{SolRig{i}{m},{steps[m]},{durations[m]}f}}'for m in range(3))+'},')
    out.append('};')
    (HERE.parent/'Source/Flux/SolsticeMotion.inl').write_text('\n'.join(out)+'\n')
if __name__=='__main__':
    build();exportmotion()

