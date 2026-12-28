"""Audit the C++ art adapter, actual material sections, transformed floats, cards and batch limits."""
from pathlib import Path
from collections import Counter
import csv,os,re,struct
for k in ('MKL_NUM_THREADS','OMP_NUM_THREADS','OPENBLAS_NUM_THREADS'):os.environ[k]='1'
import numpy as np
root=Path(__file__).resolve().parents[2]
read=lambda name:(root/'Source'/'Flux'/name).read_text('utf8')
keys=lambda s:re.findall('TEXT\\("estuary_([a-z]+)"\\)',s)
kit=read('BasinDecor.cpp')
static=keys(kit.partition('AssetKeys[]={')[2].split('};')[0])
cap=[int(x) for x in kit.partition('Limit[]={')[2].split('}')[0].split(',')]
assert len(static)==len(cap)==50 and keys(read('CisternBatch.inl'))==static
direct=dict(grove=11,sign=3,bulb=9,weir=1,hive=1,turbine=1,ladle=1,reel=1,vane=1,
            stamp=25,wheel=3,chest=3,lid=3,fruiting=6,courier=1,packet=1,sail=1,armature=1,finlet=4)
assert set(keys(read('RailArt.cpp')))==set(direct)
files={p.stem[8:]:p for p in (root/'Content'/'Models').glob('estuary_*.tri')}
assert len(files)==68 and set(files)==set(static)|set(direct)
rows=list(csv.reader((root/'Art/Estuary/Route/Site.csv').open()))
totals=Counter()
for k,p in files.items():
    data=np.loadtxt(p)
    colors={tuple(map(int,s)) for s in data[:,:3]}
    dynamic=(255,53,92) in colors
    assert dynamic==(k in 'bulb ladle reel vane stamp wheel chest fruiting courier sail armature finlet'.split()),k
    if k in static:
        poses=[np.array(row[1:],float) for row in rows if row and row[0]==k]
        if k=='grove':poses=poses[:-direct[k]] # kinetic sail canopies follow the static set
        assert len(poses)>0,k
        n=cap[static.index(k)]
        assert n<=128 and len(data)*min(n,len(poses))<=32768,(k,n,len(data))
        blocks=(len(poses)+n-1)//n
        totals.update(staticTriangles=len(poses)*len(data),batches=blocks,materials=blocks,basic=blocks*len(colors),placements=len(poses))
        # Convert as UE does and test exact per-face rejection limits.
        tris=data[:,3:].reshape(-1,3).astype('float32').astype(float)
        for q in poses:
            v=q[3:6]
            assert v.min()>=.025 and v.max()<=12 and abs(q[:3]).max()<=1.e6
            pitch,yaw,roll=q[6:]*np.pi/180
            ct,cy,cr=np.cos([pitch,yaw,roll]);st,sy,sr=np.sin([pitch,yaw,roll])
            a=np.array([[ct*cy,ct*sy,st],[sr*st*cy-cr*sy,sr*st*sy+cr*cy,-sr*ct],[-cr*st*cy-sr*sy,-cr*st*sy+sr*cy,ct*cr]])
            t=((tris*v)@a+q[:3]).astype('float32').reshape(-1,3,3)
            normal=np.cross(t[:,2]-t[:,0],t[:,1]-t[:,0]);assert np.linalg.norm(normal,axis=1).min()>1e-4,k
    if k in direct:
        n=direct[k]
        totals.update(looseTriangles=n*len(data),singles=n,materials=n*(1+dynamic),basic=n*len(colors))
print(dict(totals))
assert totals['singles']+totals['batches']<=164 and totals['basic']<=1000
for i in range(3):
    p=root/'Content/Portraits'/f'Estuary{i}.png'
    h=p.read_bytes()[:26]
    assert h[:8]==b'\x89PNG\r\n\x1a\n' and struct.unpack('>IIBB',h[16:26])==(972,384,8,6)
    print(p.name,p.stat().st_size,'RGBA8')

