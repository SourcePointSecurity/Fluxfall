"""Estimate lateral visibility. Archive covers the first 44 district plans.
Use project gate and mountain envelopes and opaque terrace geometry. A whole
box hides to the floor, a deliberate overestimate for cantilevers and roofs.
"""
import os,sys,zlib,json,io
sys.dont_write_bytecode=True;os.environ['OPENBLAS_NUM_THREADS']='1'
from pathlib import Path
from math import *
import numpy as np, cv2
from scipy.ndimage import maximum_filter1d
from collections import defaultdict
from Geometry import controls
here=Path(__file__).resolve().parent
root=here.parent
groups=controls()
detail=5
span=54
gx=np.arange(-span*detail,span*detail+1)/detail
gy=np.arange(46*detail+1)/detail
def profile(boxes,bearing,eye):
    # Compute the nearest horizontal intersection of every azimuth
    # with each archived solid. Ignore boxes below eye height.
    heights=boxes[:,2]+boxes[:,5]-eye[2]
    subset=heights>0
    box=boxes[subset];heights=heights[subset,None]
    shift=box[:,:2]-eye[:2]
    half=box[:,3:5]
    rays=np.deg2rad(gx+bearing)
    axis=np.array([np.cos(rays),np.sin(rays)])
    reciprocal=1./np.where(abs(axis)<1.e-10,1.e-10,axis)
    peak=np.zeros(len(gx))
    for i in range(0,len(box),320):
        ap=shift[i:i+320,:,None]*reciprocal
        width=half[i:i+320,:,None]*abs(reciprocal)
        a=np.max(ap-width,axis=1)
        b=np.min(ap+width,axis=1)
        elev=heights[i:i+320]/np.maximum(.08,a)
        hit=b>=np.maximum(a,.26)
        peak=np.maximum(peak,np.max(np.where(hit,elev,0.),axis=0))
    return np.rad2deg(np.arctan(peak))
def extras(c):
    # Gates on both lateral walls, including their tallest primary trim.
    for k in (-1,1):
        if c==1:
            for side in (-1,1):
                for j in range(5):
                    tower=(j+(1 if k==1 else 3))%3==1
                    h=(20.6+27.2 if tower else 20.6+j*1.18)+3.8
                    yield (side*(13.4+j*6.62),k*131.,h*.5,2.8,11.87,h*.5)
            yield (0,k*114.66,13.,6.2,6.2,13.)
        if c==2:
            yield (k*10.5,k*125.,13.6,2.1,4.8,13.6)
        if c==3:
            for j in range(-7,8):
                h=24.1+36.1*max(0,1-abs(abs(j)-5)*.33)+1.27
                yield (j*10.5,k*141.96,h*.5,5.,17.6,h*.5)
        for j in range(-3,4):
            yield (j*29.8,k*105.68,7.11,1.5,1.5,7.11)
def horizon(c,bearing,eye):
    base=profile(np.asarray(list(extras(c))),bearing,eye)
    if c==2:
        # Outer ring from FYard::Mountains. Expand peaks for jitter and
        # sample a neighbourhood to cover the phase of the original mesh.
        a=np.deg2rad(gx+bearing)
        for r,low,variation in [(250.,70.5,39.7),(180.,32.6,18.2)]:
            h=(low+variation*(.5*np.cos(9*a)+.27*np.sin(17*a)+.23*np.sin(31*a)))*1.07+1.6
            slope=maximum_filter1d(np.rad2deg(np.arctan((h-eye[2])/r)),17)
            base=np.maximum(base,slope)
    if c in (1,2):
        key=('','bellows','cirrus')[c]
        points=np.loadtxt(root.parents[2]/'Content/Models'/f'night_{key}_range.tri')[:,3:].reshape(-1,3,3)*.01
        boxes=np.column_stack([.5*(points.max(axis=1)+points.min(axis=1)),np.ptp(points,axis=1)*.5])
        base=np.maximum(base,profile(boxes,bearing,eye))
    return base
def silhouette(c,pose,bearing,eye):
    # Focus on the upper lava channels, the turning rotors and cabin, or
    # the whole airborne waterworks. Exclude transparent surfaces.
    key=(c,tuple(eye),tuple(pose.flatten())) if c!=1 else (c,tuple(eye),bearing)
    if key in cache:return cache[key]
    mask=np.zeros((len(gy),len(gx)),dtype=np.uint8)
    for i,(tri,colors) in enumerate(groups[c]['parts']):
        if c==1:tri=tri[(tri[:,:,2].mean(1)+55.)/1.44>79.]
        if c==2 and i==0:continue
        q=tri@pose[i,1:]+pose[i,0]-eye
        x,y,z=q.transpose(2,0,1)
        u=np.rad2deg(np.arctan2(y,x))-bearing
        v=np.rad2deg(np.arctan2(z,np.hypot(x,y)))
        uv=np.stack([u+span,v],axis=2)
        pixel=np.rint(detail*uv).astype('i4')
        for p in pixel:cv2.fillConvexPoly(mask,p,1)
    cache[key]=mask
    return mask
def survey():
    data={}
    for item in zlib.decompress((here/'AllAngles.z').read_bytes()).decode('ascii').split('W ')[1:]:
        stamp,body=item.split('\n',1)
        w,s,c,d,m=map(int,stamp.split())
        if c>0:
            cols=np.fromstring(body.replace('V ',''),dtype=float,sep=' ').reshape(-1,7)
            data[w]=cols[:,:6]*.01
    return data
cache={}
def score():
    inputs=survey();slopes={};stored={};rows=[];values=defaultdict(list)
    eye=np.array([0.,0.,1.66])
    for text in (here/'Views.csv').read_text().splitlines():
        record=np.fromstring(text,dtype=float,sep=' ')
        w,c,d,m,t,b=map(int,record[:6])
        key=(c,b)
        if key not in slopes:slopes[key]=horizon(c,b,eye)
        if w not in stored:
            roof=np.maximum(slopes[key],profile(inputs[w],b,eye))
            stored[w]=gy[:,None]>roof[None,:]
        grid=record[6:].reshape((-1,4,3))
        mask=silhouette(c,grid,b,eye)
        share=(mask*stored[w]).sum()/max(mask.sum(),1)
        rows.append((w,c,d,m,t,b,share))
        values[w].append(share)
    csv='wave,region,district,mood,time,bearing,exposed\n'
    (here/'Visibility.csv').write_bytes((csv+''.join(','.join(map(str,t))+'\n' for t in rows)).encode('ascii'))
    notes=[f'{len(inputs)} eligible historical districts x nine times, azimuthal skyline estimates, fixed eye 166 cm']
    for c in [1,2,3]:
        trials={r[0]:values[r[0]] for r in rows if r[1]==c}
        vals=np.array(list(trials.values()))
        target=[(k,round(float(min(v)),2)) for k,v in trials.items() if min(v)>.55]
        notes.append(f'Zone {c} views={len(vals)} >20% exposed on average={(vals.mean(1)>.2).sum()}, median visible fraction {np.median(vals):.3f}')
        print('Zone',c,'high coverage',target[:12])
    for w in (1,14,49,139,152,189):
        notes.append(f'Wave {w} visible range {min(values[w]):.3f}..{max(values[w]):.3f}')
    print('\n'.join(notes));(here/'Visibility.txt').write_bytes(('\n'.join(notes)+'\n').encode('ascii'))
if __name__=='__main__':score()
