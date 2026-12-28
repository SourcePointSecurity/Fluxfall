"""Postprocess the exact site dump from Native.cpp. No UE.
Boxes are conservative for pillars (inscribed cylinders); walking radius is
swept outwards to an axis-aligned capsule proxy. Hero and rig visual clips
also tested at their real poses by triangle intersection for receiver views.
"""
import csv,math,os
from pathlib import Path
for name in ('OMP_NUM_THREADS','OPENBLAS_NUM_THREADS','MKL_NUM_THREADS'):os.environ[name]='1'
import numpy as np
root=Path(__file__).resolve().parents[2]
def mat(angles):
    p,y,r=map(math.radians,angles)
    a,b=math.cos(p),math.sin(p)
    c,d=math.cos(y),math.sin(y)
    e,f=math.cos(r),math.sin(r)
    return np.array([[a*c,a*d,b],[f*b*c-e*d,f*b*d+e*c,-f*a],[-(e*b*c+f*d),c*f-e*b*d,e*a]])
verts=[];boxes=[];types=[];marks=[];groups=[];cache={}
def mesh(name,at,size=(1.,1.,1.),angles=(0.,0.,0.)):
    if name not in cache:cache[name]=np.loadtxt(root/'Content'/'Models'/('opera_'+name+'.tri'))[:,3:].reshape((-1,3))
    v=cache[name]*size
    groups.append(name)
    verts.append((v@mat(angles)+at).reshape((-1,3,3)))
for row in csv.reader((root/'Art/Theatre/Samples'/("Site"+os.getenv("CUT","0")+".csv")).open()):
    at=np.array(row[1:4],float);size=np.array(row[4:7],float);angles=np.array(row[7:10],float)
    if row[0] in ('light','reefline'):continue
    if row[0].isdigit():
        kind=int(row[0])
        if not (kind & 16):continue
        boxes.append((at,size/2,mat(angles)))
        types.append(row[0])
    elif row[0] in ('secret','reward','boss','goal','prelude','gate','exit','cp','spawn','course'):
        marks.append((row[0],at))
    else:
        mesh(row[0],at,size,angles)
center,half,matrix=map(np.asarray,zip(*boxes))
top=np.vstack(verts)

mins=top.min(1)
maxs=top.max(1)
labels=np.repeat(groups,[len(g) for g in verts])
def hit(f,t):
    keep=selection
    if not keep.any():return False
    a,b,c=np.moveaxis(top[keep],1,0)
    e1=b-a;e2=c-a
    delta=t-f
    h=np.cross(delta,e2)
    dot=lambda x,y:np.sum(x*y,axis=1)
    inv=1/np.where(abs(dot(e1,h))<.0000001,np.nan,dot(e1,h))
    s=f-a
    u=dot(s,h)*inv
    q=np.cross(s,e1)
    v=dot(delta,q)*inv
    d=dot(e2,q)*inv
    return ((u>=0)&(v>=0)&(u+v<=1.)&(d>0)&(d<1.)).any()
total=0;issues=0
def check(start,end,r=0.,tall=0.,label='visibility',test_tri=False):
    global total,issues
    total+=1
    # Oriented-box slabs inflated by the local projection of a player.
    low=start+[0,0,tall*.5];high=end+[0,0,tall*.5]
    direction=matrix@(high-low)
    rel=np.einsum('ijk,ik->ij',matrix,low-center)
    edges=half+np.abs(matrix)@np.array([r,r,tall*.5])
    direction[abs(direction)<1.e-9]=1.e-9
    p=(-edges-rel)/direction;q=(edges-rel)/direction
    # Include the world axes as well. The infinite ramp-plane extension
    # past its upper lip is empty space. This remains conservative against
    # rounded player capsules, whose toes are narrower than this box.
    extent=np.einsum('ijk,ij->ik',np.abs(matrix),half)+[r,r,tall*.5]
    d=np.asarray(high-low,float);d[abs(d)<1e-9]=1e-9
    u=(-extent-(low-center))/d;v=(extent-(low-center))/d
    first=np.maximum(np.minimum(u,v).max(1),np.minimum(p,q).max(1))
    last=np.minimum(np.maximum(u,v).min(1),np.maximum(p,q).min(1))
    touch=np.flatnonzero(np.maximum(0.,first)<=np.minimum(1.,last))
    if len(touch)>0 or test_tri and hit(start,end):
        issues+=1
        if issues<10:print('FAIL',label,start,end,'collision',center[touch],half[touch],flush=True)
from collections import defaultdict
sites=defaultdict(list)
for tag,p in marks:sites[tag].append(p)
for x,y,z,dx,dy in [(-2048,-5120,0,1,0),(5120,-2048,512,0,1),(8704,1024,0,0,1),(8704,4096,512,0,1)]:
    for off in range(-308,309,22):
        p=np.array((x+off*dy,y-off*dx,z+14.));q=p+[2048*dx,2048*dy,512]
        check(p,q,42,192,'grade')
        check(p-210*np.array((dx,dy,0)),p,42,192,'toe')
        check(q,q+210*np.array((dx,dy,0)),42,192,'landing')
for label,pos in marks:
    if label in ('course','gate'):continue
    r={'boss':334.,'spawn':107.}.get(label,42.)
    size={'boss':1400.,'spawn':12.}.get(label,180.)
    tall={'boss':655.,'spawn':226.}.get(label,192.)
    selection=((maxs>=pos-[size+r,size+r,1])&(mins<=pos+[size+r,size+r,tall+12.])).all(1)
    # Visual envelope tests include all stationary ornaments.
    lo=top[selection].reshape((-1,3))-pos
    if len(lo):
        lo=lo[(lo[:,2]>32)&(lo[:,2]<tall)]
        if len(lo) and np.linalg.norm(lo[:,:2],axis=1).min()<size+r and label in ('boss','spawn'):
            print('ART contact',label,pos,np.linalg.norm(lo[:,:2],axis=1).min(),set(labels[selection]))
            issues+=1
    for a in range(36):
        at=pos+[0,0,11]
        b=a*math.pi/18
        end=at+[size*math.cos(b),size*math.sin(b),0]
        check(at,end,r,tall,label)
        if label not in ('boss','spawn','cp'):
            check(end+[0,0,149],at+[0,0,72],label=label+' near sight',test_tri=True)
for i in [0,3]:
    a=sites["cp"][i]+[0,0,160]
    for j in range(-2,3):
        b=sites["goal"][i]+[0,0,150]
        t=a+[0,58*j,0]
        selection=((maxs>=np.minimum(t,b))&(mins<=np.maximum(t,b))).all(1)
        check(t,b,label="arrival receiver",test_tri=True)
for i,j,axis in [(1,0,0),(2,2,0)]:
    for v in range(-112,113,28):
        a=sites['cp'][i]+[v,0,160]
        b=sites['prelude'][j]+[0,0,150]
        selection=((maxs>=np.minimum(a,b))&(mins<=np.maximum(a,b))).all(1)
        check(a,b,label='prelude approach',test_tri=True)
a=np.array([3200,-4490,672])
b=sites['prelude'][1]+[0,0,150]
selection=((maxs>=np.minimum(a,b))&(mins<=np.maximum(a,b))).all(1)
check(a,b,label='ticket hook',test_tri=True)
for d in [1550,2100,2700,3300]:
    p=sites['boss'][0]+[d,0,0]
    check(p+[0,0,11],p+[0,0,12],42,192,'marksman')
    for z in [134,322,575]:
        a=p+[0,0,160];b=sites['boss'][0]+[0,0,z]
        selection=((maxs>=np.minimum(a,b))&(mins<=np.maximum(a,b))).all(1)
        check(a,b,label="stage centre",test_tri=True)
print('Sweeps',total,'failed',issues,'physical shapes',len(center),'decor triangles',len(top))
if issues:raise SystemExit(2)
