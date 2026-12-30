"""Neutral chassis and nine representative native poses for Highcourt QA.
All geometry comes from shipped TRI meshes. Mael and Summit transform
samples come from their portable native probes. This file is needed by
the Blender authoring suite and pose analysis only.
"""
from pathlib import Path
from functools import lru_cache
from dataclasses import dataclass
from math import cos,sin,acos,asin,atan2,radians,degrees,hypot
import os,sys,zlib
sys.dont_write_bytecode=True
for key in ('OPENBLAS_NUM_THREADS','MKL_NUM_THREADS','OMP_NUM_THREADS'):os.environ[key]='1'
import numpy as np
ART=Path(__file__).resolve().parent
ROOT=ART.parent
PROJECT=next(p for p in ART.parents if (p/'Content/Models/beacon_hull.tri').is_file())
OUT=ROOT/'Content/Models'
PROOF=PROJECT/'Saved/Release13/HighcourtArtProof'
FAMILIES=(5,6,11,12,13,14,21,22,23,24,25,26,30,31,32,33,34,35)
ZERO=(0,0,0)
ONE=(1,1,1)
NEUTRAL=np.eye(3)
@dataclass
class Host:
    model:str
    socket:int
    p:np.ndarray
    rot:np.ndarray
def M(p=0,a=0,b=0,size=ONE):
    s,c=sin(radians(p)),cos(radians(p))
    x,y=sin(radians(a)),cos(radians(a))
    f,g=sin(radians(b)),cos(radians(b))
    return np.array(((y*c,y*s*f-x*g,-y*s*g-x*f),
                     (x*c,x*s*f+y*g,-x*s*g+y*f),
                     (s,-c*f,c*g)))@np.diag(size)
@lru_cache(None)
def mesh(name):
    raw=np.loadtxt(PROJECT/'Content/Models'/(name+'.tri'))
    return raw[:,:3].astype('u1'),raw[:,3:].reshape(-1,3,3)[:,[0,2,1]]
def world(h):
    rgb,v=mesh(h.model)
    return rgb,v@h.rot.T+h.p
@lru_cache(None)
def samples():
    src=PROJECT/'Art'
    out={}
    for row in zlib.decompress((src/'MaelSamples.z').read_bytes()).splitlines():
        t,f,k,*d=map(float,row.split())
        part=out.setdefault((int(t),int(f)),[])
        assert len(part)==int(k)
        part.append((tuple(d[:3]),M(*d[3:6],(d[6],d[7],d[7]))))
    for row in zlib.decompress((src/'SummitSamples.z').read_bytes()).splitlines():
        t,f,*d=map(float,row.split())
        part=out[int(t),int(f)]=[]
        for p,a,size,_ in np.array(d[7:]).reshape(-1,4,3):
            part.append((tuple(p),M(*a,size)))
    return out
def actor_floor(t):
    return 0 if t in (5,11,21) or t>=31 else -85
def hovering(t):
    return t in (6,14,23,26)
def chassis(t,j=0,drive=None):
    """Each carried piece stores its neutral matrix and matching live
    socket number. Unused sockets are marked -1 and never mounted.
    """
    rows=[]
    def add(model,socket=-1,p=ZERO,a=ZERO,size=ONE,rot=None):
        rows.append(Host(model,socket,np.array(p,'f'),M(*a,size) if rot is None else rot))
    left=(-1,1)
    w=(0,.35,.97,.2,0,1,.35,.82,0)[j]
    recoil=(0,0,0,1,0,0,.36,0,0)[j]
    open_=(0,0,0,0,1,0,0,0,1)[j]
    age=(0,.37,.56,.66,1.44,2.1,3.7,4.54,5.83)[j]
    if drive is not None:
        w,recoil,open_,age=drive.tell,drive.hit,drive.open,drive.time
    if t==5:
        heave=2*sin(3.5*age)+cos(2*drive.step)*drive.walk if drive else 0.
        add('beacon_hull',1,(0,0,85+heave))
        for i,s in enumerate(left):
            h=(0,s*69,129+heave)
            pace=s*drive.walk*sin(drive.step) if drive else 0.
            arm=47*w-10*recoil-17*open_-9*pace
            pivot=(5,68*s,183+heave)
            axis=M(-6,s*12*cos(age*1.67),0)
            leg=M(17*pace,4*pace)
            sole=-(mesh('beacon_leg')[1]@leg.T)[:,:,2].min()
            if drive:sole+=9*max(0,s*cos(drive.step))*drive.walk
            add('beacon_leg',8+i,(0,22*s,sole),rot=leg)
            add('beacon_arm',12+i,h,(arm,0,0))
            add('beacon_fist',3+i,h+M(arm)@(36,0,-47-16*recoil*min(1.,max(0.,5.-.5*abs(arm))) if drive else -47),(arm,0,0))
            add('beacon_lamp',10+i,pivot,rot=axis)
            add('beacon_lens',14+i,pivot+axis@(38,0,0),rot=axis@M(0,0,s*(drive.turn if drive else age*79)))
    elif t in (11,21,33,34,35):
        if t<33:
            names=('hull pilot turbine mantle '.split()+['leg','shin','foot']*4+
                (['hose']*5+['siphon'])*2+['streamer']*8+['fang']*2+['fin']*2,
                ['hull','heart']+['leg','shin','foot']*2+(['neck']*4+['skull','jaw'])*3+['tail']*4+['arm','talon']*2)[int(t==21)]
            prefix='mael_k_' if t==11 else 'mael_h_'
            frame=(35,61,82,86,229,151,159,212,223)[j]
        else:
            names=('hull heart eye eye guard_l guard_r rim rim phase '+
              ('thigh shin foot thigh shin foot arm lower mantle arm lower mantle fan_l fan_r banner_l banner_r crest_l crest_r',
              'wheel wheel wheel wheel vent vent ram ram lever lever stack stack drive drive shock shock',
              'high_l mid_l low_l high_r mid_r low_r tape tape tassel tape tape tassel elbow elbow cloak_l cloak_r barb_l barb_r orbit orbit')[t-33]).split()
            prefix='summit_'+'naw'[t-33]+'_'
            frame=(0,38,70,74,332,191,196,290,317)[j]
        transforms=samples()[t,frame] if drive is None else drive.sample
        assert len(names)==len(transforms)
        for k,(name,(p,r)) in enumerate(zip(names,transforms)):
            add(prefix+name,1 if k==0 else 10+k,p,rot=r)
    elif t==31:
        z=-22*open_+(sin(age*3.2)*2.+sin(2*drive.step)*drive.walk*3. if drive else 0.)
        add('carillon_hull',1,(0,0,200+z))
        add('carillon_spire',14,(0,0,334+z))
        dial=drive.turn if drive else age*31
        add('carillon_crown',13,(0,0,334+z),(0,dial,0))
        for i in range(3):
            a=dial+120*i
            add('carillon_bell',10+i,M(0,a)@(123,0,385+z),(0,a,0))
        add('carillon_pendulum',2,(130,0,215+z),(0,0,23*sin(age*4.1)))
        add('carillon_plate',-1,(130-7*open_,0,215+z-65*open_),(-17*open_,0,0))
        for i,s in enumerate(left):
            a=-6+20*w-14*recoil-8*open_
            add('carillon_arm_'+('r' if s>0 else 'l'),3+i,(20,109*s,224+z),(a,s*(34+10*(14-a)/34),0))
            for d in (-1,1):
                pos=(56*d,56*s,170+z)
                yaw=s*(45 if d>0 else 135)
                pitch=degrees(asin((112-pos[2])/hypot(94,58))+atan2(58,94))
                add('carillon_leg',-1,pos,(pitch,yaw,0))
                add('carillon_foot',-1,pos+M(pitch,yaw)@(94,0,-58),(0,yaw,0))
    elif t==32:
        z=3*w-5*open_+(2.4*sin(age*3.2)+3.8*drive.walk*sin(drive.step*2) if drive else 0.)
        a=(6.7-w*4.7)*sin(age*1.88) if drive else 6.7*sin(age*1.88)
        add('rootwake_hull',1,(0,0,245+z))
        add('rootwake_ring',18,(100,0,315+z),(0,0,a))
        add('rootwake_eye',2,(137,0,315+z),(-6,-4,a))
        for i in range(6):
            plane=M(0,0,a+30+60*i)
            degrees_=min(62,4+24*w+62*open_+recoil*(20+i*2))
            add('rootwake_petal',10+i,(100,0,315+z)+plane@(0,0,92),rot=plane@M(degrees_))
        for i,s in enumerate(left):
            start=(18,109*s,178+z)
            arm=(2+32*w-24*recoil,s*(66-2*w-17*recoil),0)
            wrist=(-20+29*w-33*recoil,s*(28+16*w-4*recoil),0)
            add('rootwake_arm',3+i,start,arm)
            add('rootwake_whip',16+i,start+M(*arm)@(122,0,0),wrist)
            for d in (-1,1):
                pos=(69*d,69*s,120+z)
                yaw=s*(45 if d>0 else 135)
                pitch=degrees(atan2(35,84)-asin((35+z)/91))
                add('rootwake_leg',-1,pos,(pitch,yaw,0))
                add('rootwake_foot',-1,pos+M(pitch,yaw)@(84,0,-35),(0,yaw,0))
    elif t==30:
        c=(46,0,57)
        add('orrery_hull',1)
        add('orrery_eye',2,c,(-4,4,0))
        for i,s in enumerate(left):
            hip=(-26,s*32,-4)
            ankle=(-25,s*32,-71)
            d=hypot(1,67)
            a=degrees(atan2(1,67)+acos((d*d+1369-1444)/(74*d)))
            knee=hip+M(a)@(0,0,-37)
            b=degrees(atan2(ankle[0]-knee[0],knee[2]-ankle[2]))
            add('orrery_thigh',8+i,hip,(a,0,0))
            add('orrery_shin',-1,knee,(b,0,0))
            add('orrery_boot',-1,ankle)
            add('orrery_lance',3+i,(-15,s*104,24),(-22+22*w,s*(3-6*w),0))
            add('orrery_'+('port' if i==0 else 'starboard'),10+i,(-49,s*51,58),(-7,0,s*(-7+21*w+25*open_)))
        q=drive.turn if drive else age*68
        for i,(name,a) in enumerate(zip(('iris','horizon','orbit'),((24*sin(radians(q)),11*cos(radians(q)),-1.91*q),(-15,0,1.22*q+45),(0,-11,-.72*q)))):
            add('orrery_'+name,12+i,c,a)
    else:
        key={6:'seraph',12:'reg_sol',13:'reg_anvil',14:'reg_seer',22:'regent',23:'eclipse',24:'citadel',25:'carapace',26:'nimbus'}[t]
        add(key+'_body',1)
        if t!=6:
            turn=171*age if t==26 else 0
            radius=1.
            if drive:
                turn=3*drive.turn if t==26 else age*95+90*w
                radius=1.+(.16*open_ if t==25 else .29*w)
            add(key+'_core',2,(30,0,45),(0,0,turn),(radius,)*3)
        if t==26:
            spin=drive.turn if drive else 57*age
            for i in range(4):
                name=key+('_leg' if i<3 else '_arm')
                add(name,10+i,(0,0,45),(0,0,spin+120*i if i<3 else -2*spin))
        else:
            for i,s in enumerate(left):
                if t==25:
                    add(key+'_leg',8+i,(0,42*s,-31),(drive.turn if drive else 34*age,0,0),(1,s,1))
                    add(key+'_arm',3+i,(-44,24*s,31),(0,s*38*open_,0),(1,s,1))
                    continue
                lift=-17+6*sin(age*4)+24*w if hovering(t) else 0
                lift-=16*drive.walk if drive and hovering(t) else 0.
                swing=29*s*drive.walk*sin(drive.step) if drive else 0.
                height=max(0,s*cos(drive.step))*drive.walk if drive and not hovering(t) else 0.
                offset=drive.bob if drive and not hovering(t) else 0.
                add(key+'_leg',8+i,(-height*5,s*17,height*15-offset),
                    (lift if hovering(t) else swing,0,s*w*16 if hovering(t) else 0))
                p=55+22*w+17*recoil if t==6 else 93*w+39*recoil-swing
                yaw=0
                b=-s*(22+w*52+sin(age*3)*10 if t in (12,14) else 6+w*22)
                if t==22:p,yaw,b=-18+w*27-recoil*89+sin(age*6+s)*11,s*18,s*(24+w*35)
                if t==23:p,yaw,b=3*sin(age*6+s),s*(6-w*22+recoil*35),-s*(12+sin(age*5)*24+w*32-recoil*21)
                if t==24:p,yaw,b=5+w*32-recoil*46,s*(6-17*w),s*(11+17*recoil)
                if open_:p,yaw,b=p*(1-open_)-21*open_,yaw*(1-open_),b*(1-open_)-14*s*open_
                add(key+('_off' if t in (12,13,14) and s<0 else '_arm'),3+i,(0,36*s,53),(p,yaw,b),(1,-1 if t==23 and s<0 else 1,1))
    return rows
def mounts(t,j=0):
    out={h.socket:(h.p,h.rot) for h in chassis(t,j) if h.socket>=0}
    out[0]=(np.zeros(3),NEUTRAL)
    return out
def bounds(points):
    array=np.asarray(points).reshape(-1,3)
    return tuple(np.rint(array.min(0)).astype(int).tolist()),tuple(np.rint(array.max(0)).astype(int).tolist())
def report():
    for t in FAMILIES:
        volumes=[]
        print('Chassis',t)
        for h in chassis(t):
            _,verts=world(h)
            volumes.append(verts.reshape(-1,3))
            if h.socket!=-1:
                print(' ',h.socket,h.model,'anchor',tuple(np.rint(h.p).astype(int).tolist()),*bounds(verts))
        print('  TOTAL',sum(len(group)//3 for group in volumes),*bounds(np.concatenate(volumes)))
if __name__=='__main__':report()
