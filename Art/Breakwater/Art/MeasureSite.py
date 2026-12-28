"""Postprocess the exact site dump from Native.cpp. No UE.
Boxes are conservative for pillars (inscribed cylinders); walking radius is
swept outwards to an axis-aligned capsule proxy. Hero and ship visual clips
also tested at their real poses by triangle intersection for receiver views.
"""
import csv,math,os
from pathlib import Path
for name in ('OMP_NUM_THREADS','OPENBLAS_NUM_THREADS','MKL_NUM_THREADS'):os.environ[name]='1'
import numpy as np
root=Path(__file__).resolve().parents[1]
def mat(angles):
    p,y,r=map(math.radians,angles)
    a,b=math.cos(p),math.sin(p)
    c,d=math.cos(y),math.sin(y)
    e,f=math.cos(r),math.sin(r)
    return np.array([[a*c,a*d,b],[f*b*c-e*d,f*b*d+e*c,-f*a],[-(e*b*c+f*d),c*f-e*b*d,e*a]])
verts=[];boxes=[];types=[]
def mesh(name,at,size=(1.,1.,1.),angles=(0.,0.,0.)):
    v=np.loadtxt(root/'Content'/'Models'/('beacon_'+name+'.tri'))[:,3:].reshape((-1,3))*size
    verts.append((v@mat(angles)+at).reshape((-1,3,3)))
for row in csv.reader((root/'Scratch'/'Site.csv').open()):
    at=np.array(row[1:4],float);size=np.array(row[4:7],float);angles=np.array(row[7:10],float)
    if row[0].isdigit():
        kind=int(row[0])
        if not (kind & 16):continue
        boxes.append((at,size/2,mat(angles)))
        types.append(row[0])
    else:mesh(row[0],at,size,angles)
for name,pos in [('wreck',(2120,3660,0)),('gallery',(9910,0,1735)),('cap',(9910,0,2524)),('fresnel',(9910,0,2524))]:
    mesh(name,pos,angles=(0,180 if name=='fresnel' else 0,0))
mesh('cloth',(2672,3660,484),angles=(0,180,0))
center,half,matrix=map(np.asarray,zip(*boxes))
top=np.vstack(verts)
a,b,c=np.moveaxis(top,1,0)
e1=b-a;e2=c-a
def hit(f,t):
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
for x,z in [(1430,0),(3968,512),(9090,1024)]:
    for off in (-120.,0.,120.):
        eye=np.array((x-600,off,z+160))
        for side,alt in [(-125,144),(0,144),(0,188),(125,144)]:
            check(eye,np.array((x,side,z+alt)),label='receiver',test_tri=True)
for f,t in [((0,0,160),(1430,0,0)),((3232,0,672),(3968,0,512)),((7450,-1920,1184),(9090,0,1024))]:
    for off in [(0,-125,144),(0,125,144),(0,0,188),(0,0,144)]:check(np.array(f),np.array(t)+off,label='checkpoint sight',test_tri=True)
check(np.array((0,0,160)),np.array((8360,0,1244)),label='arrival to boss',test_tri=True)
check(np.array((0,0,160)),np.array((9910,0,2524)),label='arrival to glass')
for s in (-1,1):
    for x,y,z in [(0,2048*s,0),(5120,1024*s,512)]:
        for off in range(-308,309,22):
            a1=np.array((x,y+off,z+14));b1=a1+[2048,0,512]
            check(a1,b1,42,192,'grade')
            check(a1+[-210,0,0],a1,42,192,'toe')
            check(b1,b1+[210,0,0],42,192,'landing')
            if z:check(np.array((x+180,y+off,8)),np.array((x+1750,y+off,8)),42,192,'undercroft')
for off in range(-308,309,22):
    p=np.array((3584+off,4608,14));q=p+[0,-2048,512]
    check(p,q,42,192,'south grade')
    check(p+[0,210,0],p,42,192,'south toe')
    check(q,q+[0,-210,0],42,192,'south landing')
for x,y,z,r in [(1430,0,0,210),(3968,0,512,210),(9090,0,1024,210),(2120,3660,0,145),(4608,-3072,512,145),(9250,1180,1024,145),(0,0,0,93),(3232,0,512,93),(7450,-1920,1024,93),(8360,0,1024,900)]:
    p=np.array((x,y,z+8))
    for j in range(72):
        w=j*math.pi/36.
        q=p+np.array([r*math.cos(w),r*math.sin(w),0])
        if x==8360:check(p,q,243,483,'boss')
        else:check(p,q,42,192,'station')
print('Sweeps',total,'failed',issues,'physical shapes',len(boxes),'decor triangles',len(a))
assert not issues

