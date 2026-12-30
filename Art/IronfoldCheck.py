"""Offline structural, motion and collision-envelope verification, no engine launch."""
from pathlib import Path
import hashlib
import math
import re
import sys
import numpy as np
import Ironfold as s

def fail_aware(arrays, note, tolerance=None):
    if np.any(arrays):
        bad=np.flatnonzero(arrays)+1
        print(note,bad[:16])
        if tolerance is None or bad.size>tolerance:raise AssertionError(note)
def axes(row):
    x,y,h,pitch,yaw,roll,scale=row[:7]
    a,b,c=map(math.radians,(pitch,yaw,roll))
    ca,cb,cc=map(math.cos,(a,b,c))
    sa,sb,sc=map(math.sin,(a,b,c))
    rx=np.array([[1,0,0],[0,cc,sc],[0,-sc,cc]])
    ry=np.array([[ca,0,-sa],[0,1,0],[sa,0,ca]])
    rz=np.array([[cb,-sb,0],[sb,cb,0],[0,0,1]])
    tm=rz@ry@rx@np.diag([scale,1,1])
    assert np.linalg.det(tm)>.12
    return tm,np.array([x,y,h])
def verify(inspect=False):
    models=s.root/'Content'/'Models'
    expected={s.key(k,j,p,f) for k in [4,5] for j in range(s.slots) for p in range(4) for f in [False,True]}
    assert len(expected)==76
    assert {p.stem for p in models.glob('ironfold_*.tri')}==expected
    pts={};triangles={};hashed={};size=0
    for key in sorted(expected):
        path=models/(key+'.tri')
        data=path.read_bytes()
        size+=len(data)
        assert 1<=len(data)<1024*1024 and data[-1:]==b'\n'
        sha=hashlib.sha256(data).digest()
        assert sha not in hashed,(key,hashed.get(sha))
        hashed[sha]=key
        assert not re.search(rb'[^.0-9\-\n ]|\.\d{4}',data)
        rows=np.loadtxt(path,ndmin=2)
        assert rows.shape[1]==12 and 0<len(rows)<=9300
        triangles[key]=len(rows)
        colors=set(tuple(c) for c in rows[:,:3])
        assert 2<=len(colors)<=10
        for c in colors:
            assert all(v==int(v) and 0<=v<=255 for v in c),c
            assert c[0]!=255 or tuple(c) in [(255,53,92),(255,240,255)]
        if '_iris' in key or '_sight' in key:assert (255,53,92) in colors,key
        coords=rows[:,3:].reshape(-1,3,3)
        assert np.all(np.isfinite(coords)) and abs(coords).max()<1024
        normal=np.cross(coords[:,2]-coords[:,0],coords[:,1]-coords[:,0])
        assert (normal*normal).sum(axis=1).min()>1.e-9
        # All triangles are closed outward extrusions, reversed exactly once.
        volume=np.einsum('ij,ij->i',coords[:,0],normal).sum()/6
        assert volume>0,key
        pts[key]=np.unique(coords.reshape(-1,3),axis=0)
    print('Verified',len(pts),'distinct named models,',size,'bytes,',sum(triangles.values()),'triangles in library')
    assert size<6*1024*1024
    sheet=s.motion()
    bound={}
    for k in (4,5):
        for far in (False,True):
            near_max=0
            # Replacing the principal finish can move panel engravings.
            # Inspect all 16 model/LOD combinations at every sampled frame.
            for p in range(4):
                keys=[s.key(k,j,p,far) for j in range(s.slots)]
                cost=sum(triangles[key] for key in keys)
                near_max=max(near_max,cost)
                assert cost<=(7500 if far else 27000)
                low=[];high=[];contact=[];parts=[]
                for tick in range(1,241):
                    minima=[];maxima=[]
                    for j,key in enumerate(keys):
                        row=sheet[(k,tick,j)]
                        rotation,shift=axes(row)
                        pos=pts[key]@rotation.T+shift
                        minima.append(np.min(pos,axis=0));maxima.append(np.max(pos,axis=0))
                    lo=np.min(minima,axis=0);hi=np.max(maxima,axis=0)
                    low.append(lo);high.append(hi)
                    contact.append(int(np.argmin(np.array(minima)[:,2])))
                    parts.append(np.array(minima)[:,2])
                low=np.array(low);high=np.array(high);foot=low[:,2]
                assert np.isfinite(high).all() and abs(high).max()<390
                if p==0:
                    dims=lambda i:np.round(high[i]-low[i],1)
                    print(k,'far' if far else 'close','chassis',dims(0),'walker',dims(81),'bounds',low.min(0).round(1),high.max(0).round(1))
                    print('  support',round(foot.min(),2),round(foot.max(),2),'at',foot.argmin()+1,foot.argmax()+1,'pieces',contact[foot.argmin()],contact[foot.argmax()])
                    if inspect:
                        print('  contact by index',[(j+1,int(contact[j]),round(float(foot[j]),2)) for j in range(25,76,4)])
                        print('  deepest by part',np.min(parts,axis=0).round(2))
                if not inspect:
                    fail_aware(foot< -1.5,'ground penetration')
                    fail_aware(foot>1.0,'no sole in contact')
                bound[k,far,p]=low,high
            print('  maximum visible',near_max,'triangles')
    for k in (4,5):
        for p in range(4):
            for j in range(2):
                extent=abs(bound[k,False,p][j]-bound[k,True,p][j]).max()
                assert extent<=6.0,(k,p,j,extent)
    print('PASS Ironfold geometry, livery, 16 combinations x 240 poses and LOD envelopes')
if __name__=='__main__':verify('--inspect' in sys.argv)
