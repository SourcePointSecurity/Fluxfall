"""Verification for direct shell fittings and moving contacts, Blender background."""
import sys,re
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import MachinedFrames as m
from MachinedFrames import g,fit,HERE,riv
import RivetSurvey as v
import AuroraClear as c
import numpy as np
from functools import lru_cache
from collections import Counter
def trace():
    for row in (HERE/'MachinedTrace.txt').read_text().splitlines():
        i,f,*d=map(float,row.split());yield int(i),int(f),tuple(d[:3]),tuple(d[3:])
@lru_cache(None)
def triangles(k):
    return np.array([r[1:] for r in g.deserialize(g.data(k,m.OUT))])
def world(t,p,r):return t@np.array([g.spin(x,r)for x in (g.X,g.Y,g.Z)])+np.array(p)
def island(t,k):
    j=0;out=[]
    for title,mat,vv,fs in g.library[k]:
        count=sum(len(f)-2 for f in fs)
        out.append((title,t[j:j+count]));j+=count
    assert j==len(t)
    return out
def mag(t,i):
    d=g.smooth(.16,.4,t)*(1-g.smooth(.46,.7,t));h=g.sin(g.pi*d)
    if i in (5,6):
        a=g.smooth(.25,1,d);b=4*a*(1-a)
        p=(-9.8*a-2.4*b,31.5*a+(1.4 if t<.43 else -1.2)*b,-27*d-5*a)
        q=(11.2,0,0);r=(-14*a-4*b,(12 if t<.43 else -12)*b,4*a-9*b)
        return g.add(p,g.sub(q,g.spin(q,r))),r
    return (-4*d-4*h,2*d+(3 if t<.43 else -4)*h+14*d**3,-32*d),(-20*d,(16 if t<.43 else -19)*h,5*d-14*h)
sets=['']+[f'{kit}_{style}_'for kit in ('lens','argent')for style in 'gma']
@lru_cache(None)
def hand(name):
    data=fit.geom(name)
    assert len(data),name
    return data
def stationary():
    for style in sets:
        yield hand(style+'hand_right')+c.RIGHT
        origin=g.add(c.RIGHT,c.TRIGGER)
        for u in (0,.5,1):
            yield world(hand(style+'hand_trigger'),origin,(0,-10*u,0))
            if style.startswith('argent_'):
                tip=g.add(origin,g.spin((3.02,-2.54,2.74),(0,-10*u,0)))
                yield world(hand(style+'distal'),tip,(0,-15*u,0))
def reach(d,i,t):
    p,r=mag(t,i)
    goal=g.add(p,g.spin(d[6:9],r))
    u=g.smooth(.03,.16,t)*(1-g.smooth(.7,.94,t));a=g.sin(g.pi*u)
    # Outside full closure the magazine is at rest and the only two
    # non-identity anchor pitches are 1-axis. Euler blend equals slerp here.
    assert not any(d[9:12])
    off=(-1.6,-12.8,-5);swing=(0,-9,-7)
    def mix(start,end,bias):return tuple((1-u)*x+u*y+a*z for x,y,z in zip(start,end,bias))
    return mix(d[:3],goal,off),mix(d[3:6],r,swing),u
def qa():
    m.build()
    pins=c.bvh(np.concatenate([c.solid(j) for j in c.PINS]))
    anchors=(fit.SRC/'HandRig.cpp').read_text().split('HandAnchors[] = {')[1].splitlines()
    mech={(i,f):d for i,f,d in v.records()}
    errors=Counter()
    strong=c.bvh(np.concatenate(list(stationary())))
    print('Right, index and distal variants',len(sets),c.RIGHT,c.TRIGGER)
    for i in m.DATA:
        gun=fit.NAMES[i];name=gun+'_machined_'
        jacket=triangles(name+'jacket');frame=fit.geom(gun+'_frame')
        z,margin,fixtures=v.fixture(i)
        x0,z0,scale,top,x,y,h,s,end=v.floats((fit.SRC/'PrismSeats.inl').read_text().splitlines()[i+1])
        mods=[c.solid('prism'+str(j),(x,y,h),c.A,(s,s,s))for j in range(5,9)]
        mods+=[c.solid('prism'+str(j),(x0,0,z0),c.A,(scale,scale,scale))for j in range(1,5)]
        mods.append(c.solid('prism_shoe',(x,.5*(y+end+.31),h),(0,0,-90),(3.64*s,1.87*s,end+.35-y)))
        anchor=anchors[i+1];d=v.floats(anchor)
        grip=anchor.split('::')[1].split(',')[0].lower()
        loading=anchor.split('::')[2].split(',')[0].lower()
        gloves={k:np.concatenate([hand(j+'hand_'+k)for j in sets])for k in (grip,loading)}
        obs={'pin':pins,'optic':c.bvh(np.concatenate(fixtures)),'prism':c.bvh(np.concatenate(mods)),
            'left':c.bvh(np.concatenate([world(hand(k+'hand_'+grip),tuple(d[:3]),tuple(d[3:6])) for k in sets])),
            'right':strong,
            'rack':c.bvh(v.parts('rivet_%d_rail'%i))}
        base=c.bvh(jacket)
        cone=c.diameter(jacket,z)
        classic=c.diameter(jacket,z0)
        bad={}
        for title,q in island(jacket,name+'jacket'):
            for key,obj in obs.items():
                if obj.overlap(c.bvh(q)):
                    errors[i,key]+=1
                    bad[(title,key)]=tuple(q.mean(axis=(0,1)).round(1).tolist())
        print(gun,'fixed contacts',bad)
        gross=c.bvh(frame)
        magazine=fit.geom(gun+'_mag')
        for j,f,p,r in trace():
            if j!=i:continue
            dial=world(triangles(name+'dial'),p,r)
            driven=c.bvh(dial)
            if not(driven.overlap(gross)or driven.overlap(base)):errors[i,'separate motor']+=1
            for key,obj in obs.items():
                if driven.overlap(obj):errors[i,'motor/'+key]+=1
            cone=min(cone,c.diameter(dial,z))
            classic=min(classic,c.diameter(dial,z0))
            t=mech[i,f]
            drive=c.bvh(v.parts('rivet_%d_drive'%i,t[:3],(t[3],0,0)))
            if base.overlap(drive)or driven.overlap(drive):errors[i,'bolt']+=1
            for at in (f/89,):
                wrist,angle,u=reach(d,i,at)
                if u>0:
                    arr=world(gloves[loading if u>=.48 else grip],wrist,angle)
                    # Test only the actual reload motor at this sample.
                    a,b=next((p0,r0)for ii,ff,p0,r0 in trace()if ii==i and ff==54+round(at*34))
                    tracks=world(triangles(name+'dial'),a,b)
                    fingers=c.bvh(arr)
                    if base.overlap(fingers)or c.bvh(tracks).overlap(fingers):
                        errors[i,'offhand']+=1
                        if errors[i,'offhand']==1:
                            for label,part in island(jacket,name+'jacket'):
                                if fingers.overlap(c.bvh(part)):print('Reload',at,label,part.mean(axis=(0,1)).round(1).tolist())
                payload=c.bvh(world(magazine,*mag(at,i)))
                if base.overlap(payload)or driven.overlap(payload):errors[i,'reload']+=1
        if cone<margin or classic<.006:errors[i,'sight gap']+=1
        if jacket[:,:,0].max()>m.DATA[i][2]+.09:errors[i,'muzzle']+=1
        print('Cone',round(cone,4),'required',round(margin,4),'classic',round(classic,4))
    print('Machined contacts',dict(errors),flush=True)
    assert not errors
if __name__=='__main__':qa()
