"""Read game meshes and MSVC pose data, then intersect actual triangle surfaces in Blender."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
from AfterstormReplay import *
from mathutils.bvhtree import BVHTree
import numpy as np

STAGED=HERE.parent.name=='Runtime' and HERE.parent.parent.name=='Arsenal'
PILOTS=HERE.parents[2]/'Operators/Runtime/Content/Models' if STAGED else LEGACY
@lru_cache(None)
def raw(k):
    model=OUT/(k+'.tri')
    if not model.exists() and k in ('suri','kest'):
        model=PILOTS/(k+'.tri')
        if not model.exists():model=LEGACY/(k+'.tri')
    vals=deserialize(model.read_bytes().splitlines()) if model.exists() else props(k)
    v=np.array([tri for c,*tri in vals])
    assert v.shape[1:]==(3,3),k
    return v
def xf(q,p=A,r=A,s=ONE):
    if s!=ONE:q=q*np.array(s)
    if r!=A:q=q@np.array([spin(t,r)for t in (X,Y,Z)])
    return q+np.asarray(p) if p!=A else q
def solid(k,p=A,r=A,s=ONE):
    return xf(raw(k),p,r,s)
@lru_cache(None)
def faces(n):return np.arange(n*3,dtype=np.int32).reshape(-1,3).tolist()
def tree(d):return BVHTree.FromPolygons(d.reshape(-1,3).tolist(),faces(len(d)),all_triangles=True)
def radius(f,z):
    q=f-np.asarray((-38,0,z))
    assert q[:,:,0].min()>.2
    p=q[:,:,1:]/q[:,:,:1];r=p[:,[1,2,0]]
    edge=r-p;det=p[:,:,0]*r[:,:,1]-p[:,:,1]*r[:,:,0]
    if np.any((det.min(axis=1)>1.e-11)|(det.max(axis=1)<-1.e-11)):return 0.
    t=-(p*edge).sum(axis=2)/np.maximum((edge*edge).sum(axis=2),1.e-16)
    nearest=p+edge*t.clip(0,1)[:,:,None]
    return math.sqrt((nearest*nearest).sum(axis=2).min())
def extent(v):
    r=v.reshape(-1,3);return tuple(round(float(q),2) for a in (r.min(axis=0),r.max(axis=0))for q in a)
def contact(x,y):
    return len(x.overlap(y))
def check(i):
    n=NAMES[i];n0=n+'_'
    msg=Counter();touch=Counter();sizes=Counter();bounds={}
    def hits(a,b,x,y,expect=False,inspect=False):
        u=contact(x,y)
        if u:sizes[a,b]=max(sizes[a,b],u);touch[a,b]+=1
        if expect is not None and bool(u)!=expect:
            msg[a,b]+=1
            if inspect and u and (a,b)not in bounds:bounds[a,b]=[k for k in x.overlap(y)[:2]]
        return u
    q=raw(n0+'frame')
    chassis=tree(q)
    verify=raw(n0+'preview')
    iron=raw(n0+'iron')
    fixtures=[]
    x,z,top,width,k,fits=optic.rows[58+i][1:]
    print(n,len(verify),'bounds',extent(verify),flush=True)
    for v in range(5):
        o=[solid(*q) for q in glasses(i,v)]
        chain=[tree(d)for d in o]
        for count,(a,b) in enumerate(zip([chassis]+chain,chain)):hits('base '+str(count),'lens'+str(v),a,b,True)
        hits('frame','lens'+str(v),chassis,chain[-1])
        fixtures.extend(('optic'+str(v),k)for k in chain)
        assert radius(np.concatenate(o),z)>.97*optic.radial(58+i,v)
    pins=list(PINS)+['rill','orris']
    pins+=['suri','kest']
    assert len(set(pins))==len(pins)==22
    badges=[(name,tree(solid(name,PIN[0])))for name in pins]
    side=[('side'+str(j),tree(solid('prism'+str(j),(5,-4.7,2.55)))) for j in range(5,9)]
    support=tree(solid('prism_shoe',(5,-4.3175,2.55),(0,0,-90),(3.64,1.87,.805)))
    hits('coupler','seat',support,chassis,True)
    for j,part in side:hits(j,'shoe',part,support,True)
    side.append(('coupler seat',support))
    mods=[('iron',tree(iron))]
    for j in range(1,5):mods.append(('rail'+str(j),tree(solid('prism'+str(j),(11,0,11)))))
    legacy=tree(solid('prism_shoe',(11,0,7.53),A,(2.7,2.06,1.18)))
    mods.append(('rail shoe',legacy))
    hits('frame','rail shoe',chassis,legacy,True)
    for label,piece in mods[1:-1]:
        hits(label,'rail shoe',piece,legacy,True)
        hits('iron',label,mods[0][1],piece)
    for a,m in side+badges:
        for b,u in fixtures+mods:hits(a,b,m,u)
    for a,m in side:
        for b,u in badges:hits(a,b,m,u)
    jewels=[]
    if '--cosmetic'in sys.argv:
        for die in range(3):
            for level,imp in [(0,0),(1,1),(1,0)]:
                for k,*form in pattern(i,die,level,imp,level):
                    p=tree(solid(k,*form))
                    for b,u in side+fixtures:hits(k,b,p,u)
        for guard in (False,True):
            for core in (False,True):
                body=side.copy()if guard else []
                if core:body+=[('die'+str(d),tree(np.concatenate([solid(*q) for q in pattern(i,d,t,v,t)])))for d in range(3)for t,v in ((0,0),(1,0),(1,1))]
                for kind in (True,False):
                    for a,u in ((-20,1),(0,0),(12,1),(-6,.65)):
                        for k,p,r,s,nested in charm(i,guard,core,kind,a,u):
                            tag='beacon_tally_'+k
                            if not nested:v=solid(tag,p,r,s)
                            else:
                                (w,o)=s
                                v=xf(solid(tag,o,p),w,r)
                            bvh=tree(v)
                            jewels.append((k,bvh))
                            if k=='arm':hits(k,'frame',bvh,chassis,True)
                            elif k!='hinge':hits(k,'frame',bvh,chassis)
                            for l,m in body+fixtures+badges:
                                hits(k,l,bvh,m)
    right=tree(solid('hand_right',RIGHT))
    clear=classic=100.;tests=0
    handseen=Counter()
    # All hands are the actual meshes for the selected glove treatment.
    sampled=0
    for f in ([1,12,13,16,19,22,26,34,38,40,42,49,65,68,78,82,84,85,86,87,89,95,100]+list(range(102,165,2)) if '--swift' in sys.argv else range(1,181)):
        sampled+=1
        rig={};payload=[]
        (kr,pr,rr),(kf,pf,rf),(ks,ps,rs)=arms(i,f)
        hands=[('grip',right),('finger',tree(solid(kf,pf,rf))),('support',tree(solid(ks,ps,rs)))]
        for key,p,r in parts(i,f):
            if key=='iron':continue
            v=solid(n0+key,p,r)
            payload.append(v)
            part=chassis if key=='frame' else tree(v)
            if key!='frame':
                for b,u in badges+side+fixtures+mods+jewels:hits(key,b,part,u)
            for b,u in hands:
                grasp=(b,key) in [('grip','frame'),('finger','trigger'),('support','frame'),('support','mag')]
                num=hits(b,key,u,part,None if grasp else False)
                if num:handseen[b,key]+=1
            for b,u in rig.items():
                hits(b,key,u,part,None if b=='frame' else False)
            rig[key]=part
        for b,u in hands:
            for tag,prop in fixtures+mods+side+badges+jewels:hits(b,tag,u,prop)
        if f<=100:
            tests+=1
            clear=min(clear,radius(np.concatenate(payload),z))
            classic=min(classic,radius(np.concatenate(payload+[iron]),11))
        if '--cosmetic'in sys.argv:
            for d in range(3):
                for label,*form in pattern(i,d,readout(i,f)[3],readout(i,f)[2]):
                    prop=tree(solid(label,*form))
                    for b,u in hands+list(rig.items())[1:]:hits(b,label,u,prop)
    # Penetration is expected only in soft (closed) contact gloves.
    # Re-gripping a released magazine occurs at the same time as the hand swap.
    for link,threshold in [(('grip','frame'),sampled),(('finger','trigger'),sampled),(('support','frame'),tests),(('support','mag'),3)]:
        if handseen[link]<threshold:msg[('no contact',)+link]+=1
    for v in range(5):
        if clear<optic.radial(58+i,v):msg['boresight',v]+=1
    if classic<.005:msg['iron center']+=1
    print('  contacts',dict(handseen),'moving overlaps',[(k,sizes[k]) for k in msg if sizes[k]])
    print('  iron %.5f clear %.5f, %d poses, %d pins, errors'%(classic,clear,tests,len(pins)),dict(msg),flush=True)
    return not msg
if __name__=='__main__':
    issues=[n for i,n in enumerate(NAMES)if (not set(NAMES)&set(sys.argv)or n in sys.argv)and not check(i)]
    assert not issues or '--diagnose'in sys.argv,issues
