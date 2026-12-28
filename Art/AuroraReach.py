"""Stress the support, loading wrist, all pins and Prism adapters through handover."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from AuroraClear import *
def cuff(k,p,gun):
    a,b=gun
    rotation=np.array([spin(t,b)for t in (X,Y,Z)])
    w=add(a,spin(p,b))
    r,scale=sleeve(w,(6,-25 if k=='left' else 28,-42))
    mesh=solid('sleeve_'+k,w,r,tuple(scale))
    return bvh((mesh-a)@rotation.T)
def reach(i):
    name=RIGS[i]
    pins=[bvh(solid(k,PIN[i])) for k in PINS]
    optics=[bvh(solid(*q))for v in range(5) for q in fixtures(i,v)]
    side=[bvh(solid('prism'+str(j),(5,-4.7,2.55))) for j in range(5,9)]
    side.append(bvh(solid('prism_shoe',(5,-4.3175,2.55),(0,0,-90),(3.64,1.87,.805))))
    iron=[bvh(solid('prism'+str(j),(11,0,11))) for j in range(1,5)]
    iron+=[bvh(solid(name+'_iron')),bvh(solid('prism_shoe',(11,0,7.53),A,(2.7,2.06,1.18)))]
    right=bvh(solid('hand_right',RIGHT))
    fixed=bvh(solid(name+'_frame'))
    faults=Counter()
    overlap=Counter();samples=0
    for t in sorted({j/40 for j in range(41)}|{.03,.16,.43,.61,.68,.71,.78,.84,.94}):
        rack=smooth(.65,.738,t)*(1-smooth(.778,.925,t))
        if i==3:rack=smooth(.746,.81,t)*(1-smooth(.845,.953,t))
        pump=.67*rack
        k,p,r=grip(i,t,pump=pump)
        hand=bvh(solid('hand_'+k,p,r))
        gun=receiver(i,t=t)
        leftcuff=cuff('left',p,gun);rightcuff=cuff('right',RIGHT,gun)
        a,b,show=magazine(t,i)
        pocket=bvh(solid(name+'_mag',a,b))
        for tag,part in [('Left',hand),('Left cuff',leftcuff),('Right cuff',rightcuff),('Right',right),('Feed',pocket)]:
            if tag=='Feed' and not show:continue
            for setname,items in [('pin',pins),('iron',iron),('optic',optics),('side',side)]:
                samples+=len(items)
                if segment([part],items):faults[tag,setname]+=1
        if .16<=t<=.70 and show and not hand.overlap(pocket):faults['mag contact']+=1
        if hand.overlap(right):overlap['hand pair']+=1
        if .16<t<.7 and hand.overlap(fixed):overlap['load-frame']+=1
        if .16<t<.7 and show and right.overlap(pocket):overlap['strong-mag']+=1
        if leftcuff.overlap(rightcuff):overlap['sleeves']+=1
        if leftcuff.overlap(right):overlap['left sleeve strong palm']+=1
        if rightcuff.overlap(hand):overlap['right sleeve load palm']+=1
        if show and rightcuff.overlap(pocket):overlap['right sleeve mag']+=1
        if i==3 and show:
            _,lp,lr,_=around('longspur_loop',(26*pump,0,0))
            lever=bvh(solid('longspur_loop',lp,lr))
            if lever.overlap(pocket):overlap['lever-mag']+=1
            if lever.overlap(hand):faults['lever-load']+=1
    print(name,samples,'mount-pair tests. Flags',dict(faults),'other contacts',dict(overlap),flush=True)
    return not faults
if __name__=='__main__':assert all([reach(i) for i in range(6)])
