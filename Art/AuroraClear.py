"""Blender 5.3 offline clearance probe. Files in centimeters. Run with -t 1."""
from __future__ import annotations
import sys,os,re
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
os.environ['OPENBLAS_NUM_THREADS']='1'
from AuroraFit import *
from functools import lru_cache
from collections import Counter
from mathutils.bvhtree import BVHTree
import numpy as np
MODELS=tuple(OUT.glob('*.tri'))
def optic_table():
    # Input from actual game table including width, height and variants
    path=HERE.parent/'Source/Flux/OpticFits.inl'
    if not path.is_file():path=ROOT/'Source/Flux/OpticFits.inl'
    result={}
    for row in path.read_text().splitlines():
        for name in RIGS:
            if row.rstrip().endswith(' '+name):
                numbers=list(map(float,re.findall(r'-?\d+(?:\.\d+)?',row.split('//')[0])))
                assert len(numbers)==25
                x,z,top,w,g=numbers[:5]
                result[name]=(x,z,top,w,int(g),[numbers[j:j+4]for j in range(5,25,4)])
    return [result[n] for n in RIGS]
SEAT=optic_table()
V1=(1,1,1)
def fixtures(i,v):
    x,z,top,w,g,options=SEAT[i]
    length,scale,r,floor=options[v]
    bottom=top+(.124 if v else -.268)
    height=z+floor*scale+.024-bottom
    assert .10<height<16
    if v:yield 'prism_shoe',(x,0,top-.072),A,(2.67*w,2.02*w,.446)
    yield 'optic_shoe',(x,0,bottom),A,(w,w,height)
    yield ('prism'+str(v)if v else 'optic_'+('quay','beacon','zenith')[g]),(x,0,z),A,(length,scale,scale)
@lru_cache(None)
def arrays(k):
    rows=read(k) if (OUT/(k+'.tri')).exists() else props(k)
    assert rows,k
    return np.array([tri for c,*tri in rows])
@lru_cache(None)
def faces(n):return np.arange(n*3,dtype=np.int32).reshape(-1,3).tolist()
def solid(k,p=A,r=A,s=V1):
    d=arrays(k)
    if s!=V1:d=d*np.array(s)
    if r!=A:d=d@np.array([spin(t,r)for t in (X,Y,Z)])
    if p!=A:d=d+np.array(p)
    return d
def bvh(d):return BVHTree.FromPolygons(d.reshape(-1,3).tolist(),faces(len(d)),all_triangles=True)
def diameter(d,z,dx=38.):
    # Return clear half angle as a tangent. Interior of triangle and edges, not just corners.
    p=d-np.array([-dx,0,z])
    assert p[:,:,0].min()>.02
    p=p[:,:,1:]/p[:,:,:1]
    q=p[:,[1,2,0]]
    det=p[:,:,0]*q[:,:,1]-p[:,:,1]*q[:,:,0]
    if ((det.min(axis=1)>1.e-11)|(det.max(axis=1)<-1.e-11)).any():return 0.
    edge=q-p
    f=-(p*edge).sum(axis=2)/np.maximum((edge*edge).sum(axis=2),1.e-16)
    nearest=p+edge*f.clip(0,1)[:,:,None]
    return math.sqrt((nearest*nearest).sum(axis=2).min())
def segment(a,b):
    m=0
    for p in a:
        for q in b:m+=len(p.overlap(q))
    return m
def check(i):
    name=RIGS[i]
    x,z,top,w,g,fits=SEAT[i]
    msg=Counter();seen=Counter()
    frame=solid(name+'_frame')
    chassis=bvh(frame)
    iron=solid(name+'_iron')
    lens=[]
    for v in range(5):
        parts=[solid(*q) for q in fixtures(i,v)]
        glasses=[bvh(d) for d in parts]
        for a,b in zip([chassis]+glasses,glasses):
            if not a.overlap(b):msg['Detached mount',v]+=1
        if glasses[-1].overlap(chassis):msg['Lens-frame',v]+=1
        lens+=glasses
        aperture=diameter(np.concatenate(parts),z)
        expected=fits[v][2]/(38+x)
        if aperture<.97*expected:msg['Mask-overshoot',v]+=1
        print(name,v,'fit / cone',round(expected,5),round(aperture,5))
    side=[bvh(solid('prism'+str(j),(5,-4.7,2.55))) for j in range(5,9)]
    side_mount=bvh(solid('prism_shoe',(5,-4.3175,2.55),(0,0,-90),(3.64,1.87,.805)))
    if not side_mount.overlap(chassis):msg['Boss support']+=1
    for k,part in enumerate(side):
        if not side_mount.overlap(part):msg['Coupler support',k+5]+=1
    side.append(side_mount)
    pins=[bvh(solid(k,PIN[i])) for k in PINS]
    irons=[bvh(iron)]
    mods=[bvh(solid('prism'+str(j),(11,0,11)))for j in range(1,5)]
    legacy=bvh(solid('prism_shoe',(11,0,7.53),A,(2.7,2.06,1.18)))
    if not legacy.overlap(chassis):msg['Legacy support']+=1
    for k,part in enumerate(mods):
        if not legacy.overlap(part):msg['Legacy mount',k+1]+=1
    mods.append(legacy)
    for a,b in ((irons,mods),(side,lens),(mods,pins),(irons,pins)):
        if segment(a,b):msg['Static interference']+=1
    right=bvh(solid('hand_right',RIGHT))
    # Compare cyclic firing, rapid re-press and alternate mission actuators.
    clear=1;classic=1;touch=Counter()
    for u in range(17):
        t=u/16;d=1-t;kick=1-smooth(.04,.72,t)
        pump=smooth(.023,.41,t)*(1-smooth(.48,.98,t))
        if u==16:pump=1
        k,p,r=grip(i,pump=pump)
        support=bvh(solid('hand_'+k,p,r))
        finger=bvh(solid('hand_trigger',add(RIGHT,TRIGGER),(0,-10*kick,0)))
        rig={};payload=[]
        for key,p,r,s in locations(i,kick,pump=pump,charge=d if u<16 else 1,turn=t*3,heat=t,signal=t,rare=True,iron=False):
            a=key[len(name)+1:]
            if not s:continue
            obj=solid(key,p,r)
            payload.append(obj)
            part=chassis if a=='frame' else bvh(obj)
            if a not in ('frame','mag'):
                for k2,arr in [('optic',lens),('iron',irons),('pin',pins),('side',side),('module',mods)]:
                    if segment([part],arr):msg['Interference',a,k2]+=1
            for body,tree in [('support',support),('strong',right),('pull',finger)]:
                n=len(part.overlap(tree))
                if n:
                    seen[body,a]=max(seen[body,a],n)
                    touch[body,a]+=1
                    if (body,a) not in {('strong','frame'),('pull','trigger'),('support','pump' if i==1 else 'frame')}:
                        msg['moving grip contact',body,a]+=1
            for b,tree in rig.items():
                n=len(part.overlap(tree))
                if n:
                    seen[b,a]=max(seen[b,a],n)
                    if b!='frame' and (b,a)!=('mag','tape'):msg['moving parts',b,a]+=1
            rig[a]=part
        cone=diameter(np.concatenate(payload),z)
        clear=min(clear,cone)
        classic=min(classic,diameter(np.concatenate(payload+[iron]),11))
        if segment([support,right,finger],lens+irons+mods+side+pins):msg['Support hardware']+=1
    for v in range(5):
        if clear<fits[v][2]/(38+x):msg['Aperture margin',v]+=1
    for j in [('strong','frame'),('pull','trigger'),('support','pump' if i==1 else 'frame')]:
        if touch[j]!=17:msg['lost grip',j]=17-touch[j]
    if classic<.006:msg['classic center']+=1
    print('   Mechanical contact pairs',dict(seen))
    print('   Clear classic',round(classic,4),'modern',round(clear,4),'faults',dict(msg),flush=True)
    return not msg
if __name__=='__main__':
    assert all([check(i)for i in range(6)])
