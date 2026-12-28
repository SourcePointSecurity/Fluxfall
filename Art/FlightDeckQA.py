"""Measure silhouette stability in the title's camera. Requires numpy."""
from pathlib import Path
import math
import numpy as np
root=Path(__file__).resolve().parents[1]
paths=sorted((root/'Content'/'Models').glob('deck_*.tri'))
assert len(paths)==10
extent=np.full(4,10000.)
total=0
for mesh in paths:
    tris=np.loadtxt(mesh)
    colors=np.unique(tris[:,:3],axis=0)
    assert 5800<=len(tris)<=16000 and 6<=len(colors)<=22
    pts=tris[:,3:].reshape(-1,3,3)
    area=np.linalg.norm(np.cross(pts[:,2]-pts[:,0],pts[:,1]-pts[:,0]),axis=-1)
    assert np.isfinite(area).all() and area.min()>1e-6,(mesh,area.min())
    pos=np.unique(pts.reshape(-1,3),axis=0)
    # All ten models have a real contoured base and a separate head silhouette.
    assert abs(pos[:,2].min()+59.5)<.05 and pos[:,2].max()>40
    X,Y,Z=pos.T
    for aspect in [4/3,16/10,16/9,21/9,32/9]:
        dep=25.
        step=dep*2*math.tan(math.radians(28))/max(1280.,720*aspect)
        for settle in [0.,1.]:
            scale=step*(3.4-.18*settle)
            for theta in range(0,360,3):
                t=math.radians(theta)
                x=dep+(X*math.cos(t)-Y*math.sin(t))*scale
                y=276*step+(X*math.sin(t)+Y*math.cos(t))*scale
                z=(57-settle*9.)*step+Z*scale
                assert x.min()>10 and x.max()<39
                sx=640+y/x*dep/step
                sy=360-z/x*dep/step
                borders=[sx.min()-643,1190-sx.max(),sy.min()-80,534-sy.max()]
                extent=np.minimum(extent,borders)
                assert min(borders)>0,(mesh,theta,aspect,borders)
                total+=1
    print(mesh.stem,len(tris),len(colors))
print('Deck PASS',total,'views, minimum safe borders',np.floor(extent).astype(int))
