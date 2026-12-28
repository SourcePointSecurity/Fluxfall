"""Postprocess the exact site dump from Native.cpp. No UE.
Boxes are conservative for pillars (inscribed cylinders); walking radius is
swept outwards to an axis-aligned capsule proxy. Hero and ship visual clips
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
    if name not in cache:cache[name]=np.loadtxt(root/'Content'/'Models'/('estuary_'+name+'.tri'))[:,3:].reshape((-1,3))
    v=cache[name]*size
    groups.append(name)
    verts.append((v@mat(angles)+at).reshape((-1,3,3)))
for row in csv.reader((root/'Art/Estuary/Route'/'Site.csv').open()):
    at=np.array(row[1:4],float);size=np.array(row[4:7],float);angles=np.array(row[7:10],float)
    if row[0]=='route':continue
    if row[0].isdigit():
        kind=int(row[0])
        if not (kind & 16):continue
        boxes.append((at,size/2,mat(angles)))
        types.append(row[0])
    elif row[0] in ('secret','risk','start','goal','elite','vista','chest','spawn','departure','arrival'):
        marks.append((row[0],at))
    else:
        mesh(row[0],at,size,angles)
        if row[0] in ('weir','hive','turbine'):
            mesh(dict(weir="ladle",hive="reel",turbine="vane")[row[0]],at+[0,0,470])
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
for route,points in [
    ((0,1),[(x,0,0) for x in [1024,3072,7168]]+[(x,-3072,0) for x in [-3072,-7168]]+[(x,0,512) for x in [-3072,-7168]]),
    ((0,-1),[(0,9216,0)]),
    ((-1,0),[(9728,5632,0),(-512,3584,512),(-512,6656,512)])]:
    dx,dy=route
    for x,y,z in points:
        for off in range(-308,309,22):
            p=np.array((x+off*dy,y-off*dx,z+14.));q=p+[2048*dx,2048*dy,512]
            check(p,q,42,192,'grade')
            check(p-210*np.array((dx,dy,0)),p,42,192,'toe')
            check(q,q+210*np.array((dx,dy,0)),42,192,'landing')
            if z:check(p+[180*dx,180*dy,-518],p+[1750*dx,1750*dy,-518],42,192,'under')
for label,pos in marks:
    size={'elite':700.,'spawn':104.,'arrival':249.}.get(label,185.)
    tall=580 if label=='elite' else 192
    r=200 if label=='elite' else 42
    selection=((maxs>=pos-[size,size,0])&(mins<=pos+[size,size,248])).all(1)
    for a in range(36):
        at=pos+[0,0,11]
        b=a*math.pi/18
        end=at+[size*math.cos(b),size*math.sin(b),0]
        check(at,end,r,tall,label)
        if label not in ('elite','arrival','spawn'):
            check(end+[0,0,149],at+[0,0,72],label=label+' near sight',test_tri=True)
print('Sweeps',total,'failed',issues,'physical shapes',len(center),'decor triangles',len(top))
if issues:raise SystemExit(2)
