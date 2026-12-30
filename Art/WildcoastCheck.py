"""Readback audit for Blender display groups and the CisternBatch loader."""
from pathlib import Path
import math,re
import numpy as np

ROOT=Path(__file__).resolve().parents[1]
DIR=ROOT/'Content'/'Models'
MAP=ROOT/'Source'/'Flux'/'WildcoastPaths.h'

def inspect():
    charts=re.findall(r'"([A-Za-z@!.\->]{9})"',MAP.read_text(encoding='utf8'))
    assert len(charts)==24*9
    grids=[charts[i:i+9] for i in range(0,len(charts),9)]
    assert len({tuple(x) for x in grids})==24
    yard=(MAP.parent/'WildcoastYard.inl').read_text(encoding='utf8')
    rim=[float(x) for x in re.search(r'Rim\[\]=\{([^}]+)\}',yard)[1].split(',')]
    assert len(rim)==6
    known=set()
    triangles=0
    maximum=0
    for ri,name in enumerate(('lava','tide','island','dune','team','hill')):
        for part,limit in (('landmark',6),('grove',12),('coast',14)):
            if name=='team' and part=='coast':continue
            key=f'wildcoast_{name}_{part}'
            source=DIR/(key+'.tri')
            known.add(source)
            data=source.read_bytes()
            assert 0<len(data)<1024*1024
            assert not re.search(b'[^0-9. \r\n-]',data),key
            triangles_in=np.loadtxt(source,dtype=np.float32)
            assert triangles_in.ndim==2 and triangles_in.shape[1]==12 and len(triangles_in)<=9300
            assert limit*len(triangles_in)<=32768
            assert np.isfinite(triangles_in).all()
            swatches=np.unique(triangles_in[:,:3],axis=0)
            assert len(swatches)<=10
            assert np.all((swatches>=0)&(swatches<=255)&(swatches==np.floor(swatches)))
            for r,g,b in swatches:
                if r==255:assert (g,b)==(240,255)
            vertices=triangles_in[:,3:].reshape((-1,3,3))
            assert np.abs(vertices).max()<1024
            if key=='wildcoast_dune_coast':
                # Two independent 14 x 6 extrusions before the rocks.
                # The UE text exporter reverses Blender triangle winding.
                from collections import Counter
                for offset in (0,164):
                    shell=vertices[offset:offset+164].astype(np.float64)
                    a,b,c=shell.transpose((1,0,2))
                    normals=np.cross(c-a,b-a)
                    assert (normals[:4,0]<0).all() and (normals[-4:,0]>0).all(), 'dune cap'
                    side=normals[4:-4].reshape(13,6,2,3)
                    assert (side[:,:5,:,2]>0).all() and (side[:,5,:,2]<0).all(), 'dune slope'
                    edges=Counter((tuple(t[k]),tuple(t[(k+1)%3])) for t in shell for k in range(3))
                    assert all(n==1 and edges[(v,u)]==1 for (u,v),n in edges.items()), 'open dune'
            if part=='coast':
                radius=np.linalg.norm(vertices[:,:,:2],axis=2).max()
                assert radius<=rim[ri], (key,radius,rim[ri])
            # The closest gameplay silhouette is 41% scale. Check all
            # orientations at outer world precision and threshold.
            for yaw in (0,90,180,270):
                a=math.radians(yaw)
                transform=np.array([[math.cos(a),math.sin(a),0],[-math.sin(a),math.cos(a),0],[0,0,1.]])
                rendered=((vertices@transform)*.41+[8260.,7690.,-123.]).astype(np.float32)
                sides=rendered[:,1:]-rendered[:,:1]
                cross=np.cross(sides[:,0],sides[:,1])
                assert (np.sum(cross*cross,axis=1)>1e-8).all(),key
            maximum=max(maximum,limit*len(triangles_in))
            triangles+=len(triangles_in)
        for g in grids[4*ri:4*ri+4]:
            assert sum(line.count('!') for line in g)==3
            assert sum(line.count('@') for line in g)==4
            assert sum(line.count('A')+line.count('U') for line in g)>=2
            assert sum(line.count('W')+line.count('B') for line in g)>=8
            assert g[4][4:6]=='S>'
    assert set(DIR.glob('wildcoast_*.tri'))==known
    assert (ROOT/'Art'/'Wildcoast.blend').stat().st_size>250_000
    print(f'Wildcoast PASS {len(known)} assets {triangles:,} triangles {len(grids)} charts. Largest assembled batch upper bound {maximum:,} of 32,768.')

if __name__=='__main__':inspect()

