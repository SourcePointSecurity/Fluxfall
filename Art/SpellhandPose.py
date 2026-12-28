"""Native motion sample reader and camera projection in centimetres."""
import os,io,zlib,re
for name in ('OMP_NUM_THREADS','MKL_NUM_THREADS','OPENBLAS_NUM_THREADS'):os.environ[name]='1'
from Spellhand import *
from functools import lru_cache
import numpy as np
ROOTS=[DEST]  # Check only the production meshes.
def path(name):
    return next((x/(name+'.tri') for x in ROOTS if (x/(name+'.tri')).exists()),None)
@lru_cache(maxsize=48)
def mesh(name):
    f=path(name);assert f,name
    a=np.loadtxt(f)
    return a[:,3:].reshape(-1,3,3)[:,[0,2,1]],a[:,:3]
@lru_cache(maxsize=1)
def samples():
    raw=zlib.decompress((HERE/'SpellhandTiming.z').read_bytes())
    return np.loadtxt(io.BytesIO(raw))
@lru_cache(maxsize=1)
def native():return {tuple(map(int,v[[0,1,3,4,5,6]])):v for v in samples()}
def axes(p=0,y=0,r=0):
    p,y,r=np.radians([p,y,r]);c=np.cos;s=np.sin
    return np.array([[1,0,0],[0,c(r),-s(r)],[0,s(r),c(r)]])@np.array([[c(p),0,s(p)],[0,1,0],[-s(p),0,c(p)]])@np.array([[c(y),s(y),0],[-s(y),c(y),0],[0,0,1]])
def TR(xyz=(0,0,0),rot=(0,0,0),scale=1):
    return np.array(xyz,float),np.array(scale)*axes(*rot)
def compose(a,b):return (b[0]@a[1]+a[0],b[1]@a[1])
def apply(t,q):return q@t[1]+t[0]
def smooth(x,y,a):
    t=max(0.,min(1.,(a-x)/(y-x)))
    return t*t*(3-2*t)
def aim(v):
    x,y,z=v
    return np.degrees([math.atan2(z,math.hypot(x,y)),math.atan2(y,x),0])
def tint(k):
    return [(103,178,255),(255,108,42),(74,241,255),(83,249,162),(85,245,221),(177,158,255),(163,255,117),(255,214,108),(108,255,202),(255,144,53),(235,238,145)][min(k,10)]
FACES=['cast','cup','point']
GLYPH=['fathom_volt','fathom_pyre','fathom_rime','fathom_pack','crown_tide','crown_moon','garden_seed','garden_sun']
COATS=['argent_g_','argent_m_','argent_a_']
BASE=[TR((38,-12,-11),(49,-31,39)),TR((34,-14,-13),(23,7,-63)),TR((39,-13,-11),(23,8,29))]
TIPS=np.array([[7.2,2.76,2],[5.26,4.45,1.4],[8.16,.53,1.07]])
def anchor(s,h,u):
    # All measured cast samples use the held, camera-locked part of the reach.
    a=(.265,.325,.215)[s]
    return smooth(.06,a,u)*(1-smooth(a,a+.16,u))+.42*smooth(.49,.57,u)*(1-smooth(.57,.78,u))
def hand(v,original=False):
    s,k,h,dual,quiet,fov,t=map(int,v[:7])
    u=t/80
    at,rot=BASE[h]
    if not original:
        at=at+v[17:20]
        rot=rot@axes(*v[20:23])
    wrist=at,rot
    p=anchor(s,h,u)
    q=anchor(s,h,u-.047)
    index=compose(wrist,TR((7,.55,3.2),(2*p,12*p+(0 if original else v[23]),0)))
    split=compose(wrist,TR((7,.55,.23),(0,7*q,0)))
    length=at-[6,-25,-42]
    sleeve=TR(at,aim(length),[[np.clip(np.linalg.norm(length)/32,.91,1.55)],[1.],[1.]])
    return wrist,index,split,sleeve
def cast(v,force=None):
    s,k,h=map(int,v[:3])
    body=TR(v[7:10],v[10:13],v[13])
    transforms=[body]
    angle=v[14]
    for i in (-1,1):transforms.append(compose(body,TR((0,i*1.01,-.33),(v[15],0,i*angle))))
    digit=hand(v)[1]if force is None else force
    pin=apply(digit,TIPS[h]);root=apply(body,np.array([.11,0,-.32]))
    if k<8 and v[37]>0:pin=v[31:34]-[0,0,4.65*v[37]]
    delta=pin-root
    transforms.append(TR(root,aim(delta),[[np.linalg.norm(delta)],[v[13]],[v[13]]]))
    return transforms
def loadout():
    txt=(SOURCE/'HandRig.cpp').read_text()
    names=[x.split()[-1].lower()for x in txt.splitlines()if 'Rig::'in x and 'FVector('in x and re.search(r'// \d+ ',x)]
    assert len(names)==57
    names[:5]=['kestrel','courier','reed','ox','kite']
    return names
def figures(v,legacy=False,focus=None):
    s,k,h=map(int,v[:3])
    stem=COATS[s];g=FACES[h]
    for n,t in zip(('hand_'+g,'hand_'+g+'_index',g+'_flex','sleeve_left'),hand(v,legacy)):
        yield stem+n,t
    if focus is not None:yield 'focus'+str(focus),hand(v,legacy)[-1]
    if k<8:
        for i,n in enumerate(('heart','orbit')):
            p=v[24+i*7:31+i*7]
            if p[6]>0:yield GLYPH[k]+'_'+n,TR(p[:3],p[3:6],p[6])
    if not legacy:
        for i,t in enumerate(cast(v)):yield key(s,i),t
def arsenal(i,n):
    yield n+'_preview'
    for alt in ['machined','sunspoke','counterflow','lockwing','breaksong','northglass','twinflash']:
        if path(n+'_'+alt+'_preview'):yield n+'_'+alt+'_preview'
def weapon(i,u,ads):
    offset={26:(2,-2.15,-1.1),29:(1.2,-1.3,-.7)}.get(i,(0,0,0))
    roll={26:.65,29:-2.1}.get(i,0)
    at=add(offset,(38,16-16*ads,(-20+2*ads if i in (5,9,13,20) else -16+5*ads)-10*(1-u)))
    return TR(at,(0,-4*(1-ads),roll+18*(1-u)))
if __name__=='__main__':
    for i,n in enumerate(loadout()):
        for d in arsenal(i,n):assert path(d),d
    print(len(samples()),'poses, 57 weapons')
