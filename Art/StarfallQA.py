"""Re-import shipped meshes and test plate/prop display bounds and receiver mount fit."""
from pathlib import Path
from collections import Counter
import sys,os
sys.dont_write_bytecode=True
os.environ['OPENBLAS_NUM_THREADS']='1'
from Starfall import deck,roster,pivots,extra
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
def poses(i):
    d=vertices(OUT/(deck(i)+'.tri'),True)
    r=vertices(OUT/(extra[i]+'.tri'),True)
    R=np.linalg.norm(r[:,1:],axis=1).max()/cos(np.pi/96)
    spin=np.array([(x,R*cos(t),R*sin(t)) for x in (r[:,0].min(),r[:,0].max()) for t in np.arange(96)*np.pi/48])+pivots[i]
    armor=OUT if (OUT/'plate1.tri').exists() else ROOT/'Saved/Undertow/Runtime/Content/Models'
    kit=np.concatenate([vertices(armor/f'plate{j}.tri') for j in range(1,7)])+[5.5,0,-26]
    a,b,c=np.concatenate((spin,d,kit)).T
    bounds=[]
    for aspect in [4/3,16/9,21/9]:
        k=.5*max(1280,720*aspect)/tan(radians(28))
        step=25/k
        for s in [0,1]:
            y0,z0=step*276,step*(57-s*9)
            scale=step*(3.4-.18*s)
            for angle in range(-180,180,10):
                u=atan2(-y0,-25)+radians(angle+s*9)
                X=25+scale*(cos(u)*a-sin(u)*b)
                assert min(X)>1
                x=640+k*(y0+scale*(sin(u)*a+cos(u)*b))/X
                y=360-k*(z0+scale*c)/X
                bounds.append([x.min(),x.max(),y.min(),y.max()])
    a,b,c,d=np.array(bounds).T
    print('UI bounds x y',min(a),max(b),min(c),max(d))
    assert min(a)>559 and max(b)<1280 and min(c)>74 and max(d)<534
    pic=Image.open(OUT.parent/'Portraits'/(roster[i]+'.png'))
    assert pic.mode=='RGBA' and pic.size==(1008,1152)
    alpha=pic.getchannel('A')
    x,y,u,v=alpha.getbbox()
    print(roster[i],alpha.getbbox())
    assert alpha.getextrema()==(0,255) and min(x,y,pic.width-u,pic.height-v)>1
    return vertices(OUT/(roster[i].lower()+'.tri'),True)
if __name__=='__main__':
    pins=[poses(i) for i in range(2)]
    receivers=OUT if len(list(OUT.glob('*_frame.tri')))>=37 else ROOT/'Saved/Kiln/Integrated/Content/Models'
    n=0; misses=[]
    for f in receivers.glob('*_frame.tri'):
        solid=Solid(read(f))
        y=dict(cadence=-2,bellows=-2.5,cleaver=-3.3,trident=-1.95,pitch=-2.35).get(f.stem[:-6],0)
        for pin in pins:
            r,h,d=solid.ratio(pin+[0,y,0])
            n+=1
            if h==0 or d>=0:misses.append((f.name,h,d))
    print(n,'mounts',misses)
    assert n>=74 and not misses
