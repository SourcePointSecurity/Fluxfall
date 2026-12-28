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
cut=int(os.getenv("CUT","0"));dst=cut;line=("mill","jade","brass")[dst]
verts=[];boxes=[];types=[];marks=[];groups=[];cache={}
def mesh(name,at,size=(1.,1.,1.),angles=(0.,0.,0.)):
    if name not in cache:cache[name]=np.loadtxt(root/'Content'/'Models'/('watch_'+line+'_'+name+'.tri'))[:,3:].reshape((-1,3))
    v=cache[name]*size
    groups.append(name)
    verts.append((v@mat(angles)+at).reshape((-1,3,3)))
for row in csv.reader((root/'Art/Watch/Samples'/("Site"+os.getenv("CUT","0")+".csv")).open()):
    at=np.array(row[1:4],float);size=np.array(row[4:7],float);angles=np.array(row[7:10],float)
    if row[0] in ('light','wire'):continue
    if row[0].isdigit():
        kind=int(row[0])
        if not (kind & 16):continue
        boxes.append((at,size/2,mat(angles)))
        types.append(row[0])
    elif row[0] in ('spring','boss','socket','exit','start','center','spawn','flank','way','toe','lip','chest','console'):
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
course=[p for tag,p in marks if tag in ('way',)]
def height(i,x,y):
    if i>=len(course):return course[-1][2]
    a=course[i-1] if i else sites['start'][0];b=course[i]
    if a[2]==b[2]:return a[2]
    return max(0.,min(512.,((x-1024.),(y-2048.),(x-2048.))[dst]*.25))
if __name__=='__main__':
    print('Verifying',cut,line,len(top),'triangles',len(boxes),'solids',len(verts),'model placements')
    for start,end in zip(sites['toe'],sites['lip']):
        dx,dy=(end-start)[:2]/2048.
        for off in range(-308,309,22):
            p=start+[off*dy,-off*dx,14];q=p+[2048*dx,2048*dy,512]
            check(p,q,42,192,'grade')
            check(p-210*np.array((dx,dy,0)),p,42,192,'toe')
            check(q,q+210*np.array((dx,dy,0)),42,192,'landing')
    for label,pos in marks:
        if label in ('way','toe','lip'):continue
        rad,high,count=(392.,801.,64) if label=='boss' else (79.,243.,48) if label in ('spawn','flank') else (42.,192.,36)
        span={'boss':1009.,'spring':189.,'spawn':101.,'flank':85.,'center':1860.,'socket':214.}.get(label,160.)
        for i in range(count):
            a=i*math.tau/count
            at=pos+[0,0,14]
            out=at+[span*math.cos(a),span*math.sin(a),0]
            check(at,out,rad,high,label)
            if label in ('socket','chest','console','spring'):
                selection=((maxs>=np.minimum(out,at)-[64,64,0])&(mins<=np.maximum(out,at)+[64,64,203])).all(1)
                check(out+[0,0,146],at+[0,0,72],label='use '+label,test_tri=True)
    p=sites['center'][0];q=sites['boss'][0]
    selection=((maxs>=np.minimum(p,q)-[374,374,0])&(mins<=np.maximum(p,q)+[374,374,703])).all(1)
    for i in range(30):
        for dz in [104.,160.,212.,260.]:
            a=i*math.tau/30.
            check(p+[212*math.cos(a),212*math.sin(a),dz],q+[0,0,dz],label='boss line',test_tri=True)
    for launch in sites['spring']:
        for gravity in [588.,980.,1234.]:
            for j in range(9):
                yaw=j*math.tau/9.
                base=launch+[math.cos(yaw)*202,math.sin(yaw)*202,14.]
                r=math.hypot(base[0],base[1])
                rise=[478,431,529][dst]
                flight=(rise+math.sqrt(rise**2+1024.*gravity))/gravity
                speed=min((r-1160.)/flight,3025.)
                end=base.copy()
                for i in range(1,51):
                    t=i/50.*flight
                    nxt=base*(1-speed*t/r)
                    nxt[2]=526+rise*t-.5*gravity*t*t
                    check(end,nxt,42,192,'return leap')
                    end=nxt
    print(total,'tests',issues,'issues')
    assert issues==0
