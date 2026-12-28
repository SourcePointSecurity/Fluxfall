"""Re-import shipped meshes and test plate/prop display bounds and receiver mount fit."""
from pathlib import Path
from collections import Counter
import sys,os
sys.dont_write_bytecode=True
os.environ['OPENBLAS_NUM_THREADS']='1'
from AfterimageMotion import *
from scipy.spatial import ConvexHull
import numpy as np
from PIL import Image
from math import sin,cos,atan2,radians,tan
HERE=Path(__file__).resolve().parent
ROOT=next(p for p in HERE.parents if (p/'Content/Models/hand_trigger.tri').exists())
OUT=HERE.parent/'Content/Models'
sys.path.insert(0,str(ROOT/'Art'))
from HighlineCheck import Solid
def read(p):
    for row in p.read_text().splitlines():
        v=list(map(float,row.split()))
        assert len(v)==12
        yield (tuple(v[:3]),*(tuple(v[i:i+3]) for i in (3,9,6)))
def vertices(p,check=False):
    rows=list(read(p))
    if check:
        edges=Counter((u,v) for _,a,b,c in rows for u,v in ((a,b),(b,c),(c,a)))
        assert all(k==edges[b,a] for (a,b),k in edges.items())
        assert len({tuple(sorted(t)) for _,*t in rows})==len(rows)
        a,b,c=np.array([r[1:] for r in rows]).transpose(1,0,2)
        normals=np.cross(b-a,c-a)
        assert np.min(np.linalg.norm(normals,axis=1))>1e-7 and np.sum(normals*a)>0
    pts=np.array(list({v for _,*t in rows for v in t}))
    if check:print(p.stem,len(rows),len(set(t[0] for t in rows)),pts.min(0),pts.max(0))
    return pts

def hull(v):return v[ConvexHull(v).vertices]
def transformed(pts,tr):
    return pts@np.array([spin(tr[1],a)for a in (X,Y,Z)])+tr[0]
def check(i,geo):
    armor=np.concatenate([vertices(ROOT/'Content/Models'/f'plate{k}.tri')for k in range(1,7)])+[5.5,0,-26]
    stand=hull(np.concatenate((armor,geo[roster[i].lower()+'_stand'])))
    bounds=[];ins=[]
    for f in range(48):
        a,b,c=hull(np.concatenate([stand]+[transformed(geo[key(i,j)],tr)for j,tr in enumerate(world(sample(i,0,f/48))[:11])])).T
        for aspect in [4/3,16/9,21/9]:
            k=.5*max(1280,720*aspect)/tan(radians(28))
            step=25/k
            for s in [0,1]:
                y0,z0=step*222,step*42
                scale=step*3.6
                p=radians(-12+24*s)
                h=a*cos(p)-c*sin(p)
                z=c*cos(p)+a*sin(p)
                for angle in range(-180,180,10):
                    u=atan2(-y0,-25)+radians(angle)
                    d=25+scale*(cos(u)*h-sin(u)*b)
                    assert d.min()>1
                    xx=640+k*(y0+scale*(sin(u)*h+cos(u)*b))/d
                    yy=360-k*(z0+scale*z)/d
                    ins.append((xx.min(),xx.max(),yy.min(),yy.max()))
                y0,z0=step*276,step*(57-s*9)
                scale=step*(3.4-.18*s)
                for angle in range(-180,180,10):
                    u=atan2(-y0,-25)+radians(angle+s*9)
                    depth=25+scale*(cos(u)*a-sin(u)*b)
                    assert depth.min()>1
                    x=640+k*(y0+scale*(sin(u)*a+cos(u)*b))/depth
                    y=360-k*(z0+scale*c)/depth
                    bounds.append([x.min(),x.max(),y.min(),y.max()])
    a,b,c,d=np.array(bounds).T
    print('UI bounds x y',min(a),max(b),min(c),max(d))
    assert min(a)>559 and max(b)<1280 and min(c)>74 and max(d)<534
    a,b,c,d=np.array(ins).T
    print('Fitting bounds x y',min(a),max(b),min(c),max(d))
    assert min(a)>550 and max(b)<1280 and min(c)>52 and max(d)<640
    for m in (1,2):
        heights=[]
        for f in range(240):
            poses=world(sample(i,m,f/240))
            lo=min(transformed(geo[key(i,j)],poses[j])[:,2].min() for j in (14,17))
            heights.append(lo)
        print('Boot height range',m,min(heights),max(heights))
        assert min(heights)>-.6
        if m==2:assert max(heights)<.3
    if '--icons' in sys.argv:
        pic=Image.open(POR/(roster[i]+'.png'))
        assert pic.mode=='RGBA' and pic.size==(1008,1152)
        alpha=pic.getchannel('A')
        x,y,u,v=alpha.getbbox()
        print(roster[i],alpha.getbbox())
        assert alpha.getextrema()==(0,255) and min(x,y,pic.width-u,pic.height-v)>1
def checkpins():
    directories=[ROOT/'Content/Models',ROOT/'Saved/Ironwork/Guns/Content/Models',ROOT/'Saved/Lodestar/Foundry/Content/Models']
    pins=[vertices(OUT/(n.lower()+'.tri')) for n in roster]
    n=0; misses=[]
    frames={f.stem[:-6]:f for d in directories for f in d.glob('*_frame.tri')}
    for name,f in frames.items():
        solid=Solid(read(f))
        y=dict(cadence=-2,bellows=-2.5,cleaver=-3.3,trident=-1.95,pitch=-2.35,
               duet=-2,hailstone=-3.15,shiver=-2.15,diadem=-2.65).get(name,-3.15 if name in 'reed ox kite sundog chasm bellvine krait'.split() else 0)
        for pin in pins:
            r,h,d=solid.ratio(pin+[0,y,0])
            n+=1
            if h==0 or d>=0:misses.append((f.name,h,d))
    print(n,'mounts; require exact AfterimagePins.py tests for edge-only contacts',misses)
    assert n>=86 and all(k=='diadem_frame.tri'for k,h,d in misses)
if __name__=='__main__':
    build()
    geo={name:hull(vertices(OUT/(name+'.tri'),True))for name in models}
    for i in range(2):check(i,geo)
    if '--pins' in sys.argv:checkpins()

