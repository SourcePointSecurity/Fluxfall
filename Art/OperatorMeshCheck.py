"""Audit operator asset geometry, rig registration, palette and portrait extents."""
from pathlib import Path
import argparse,hashlib,sys
import numpy as np
from PIL import Image
sys.dont_write_bytecode=True
from OperatorRoster import ROSTER,PROOF,ROOT
def verify(draft=False,portraits=True):
    base=PROOF/'test' if draft else ROOT/'Content/Models'
    allnames=set();heads=set();pins=set();portraits_seen=set()
    maximum=triangles=storage=0
    peak=np.zeros(3)
    for p in ROSTER:
        local=0
        swatches={tuple(bytes.fromhex(v)) for v in p.colors.values()}
        lit=tuple(bytes.fromhex(p.lamp))
        lamps=[]
        for i,name in enumerate(p.parts):
            assert name not in allnames
            allnames.add(name)
            blob=(base/(name+'.tri')).read_bytes()
            assert 0<len(blob)<2000000,name
            q=np.fromstring(blob.decode('ascii'),sep=' ').reshape(-1,12)
            assert np.isfinite(q).all() and 0<len(q)<20000,name
            local+=len(q);triangles+=len(q);storage+=len(blob)
            maximum=max(maximum,len(q))
            cols=q[:,:3].astype('u1')
            assert np.array_equal(q[:,:3],cols),name
            ink=set(map(tuple,cols))
            if i!=20:assert not (ink-swatches),(name,ink-swatches)
            else:
                assert len(ink)<=10
                assert ink<={tuple(bytes.fromhex(x)) for x in '141c29 647b93 1655dd dce5e4 664335 d3a264 293544 e61933 21ef4a bd25eb ff355c'.split()}
            if lit in ink:lamps.append(i)
            v=q[:,3:].reshape(-1,3,3)
            normal=np.cross(v[:,2]-v[:,0],v[:,1]-v[:,0])
            assert (normal**2).sum(axis=1).min()>1.e-9,name
            mn=v.min(axis=(0,1));mx=v.max(axis=(0,1))
            assert abs(v).max()<156.,name
            if i==1:
                heads.add(hashlib.sha256(q[:,3:].tobytes()).digest())
                bound=np.maximum(abs(mn),abs(mx))*[.56,.59,.64]
                peak=np.maximum(peak,bound)
                assert (bound<[14.,13.5,24.]).all() and (bound>[8.,8.,17.]).all(),(name,bound)
                assert mn[2]*.64>=-2.1 and mn[2]<.9,(name,mn)
            if i==10:
                assert (mx-mn).max()<27.,(name,mx-mn)
            if i in (14,17):
                assert abs(mn[2]+10.5)<.0001,(name,mn)
            if i==18:assert mx[2]<-46. and mn[2]>-61.,(name,mn,mx)
            if i==19:
                pins.add(hashlib.sha256(q[:,3:].tobytes()).digest())
                assert (mn>[-8.5,-8.,.2]).all() and (mx<[-5.6,-.1,5.9]).all(),(name,mn,mx)
            if i==20:assert (mn>[-13.,2.,7.]).all() and (mx<[14.,15.,33.]).all(),(name,mn,mx)
        assert 17500<local<52000,p.name
        assert all(i in lamps for i in (0,1,10,19)),(p.name,lamps)
        if portraits:
            path=ROOT/'Content/Portraits'/(p.name+'.png')
            with Image.open(path) as pic:
                assert pic.mode=='RGBA' and pic.size==(1120,1280),path
                mask=np.asarray(pic)[:,:,3]
                y,x=np.nonzero(mask>160)
                assert .18<len(x)/mask.size<.89,(p.name,len(x)/mask.size)
                assert y.min()>0 and y.max()<1279 and x.min()>0 and x.max()<1119,(p.name,x.min(),x.max(),y.min(),y.max())
            portraits_seen.add(hashlib.sha256(path.read_bytes()).digest())
    assert len(allnames)==546 and len(heads)==len(pins)==26
    if portraits:assert len(portraits_seen)==26
    print(f'OperatorMeshCheck PASS parts={len(allnames)} triangles={triangles} max_link={maximum} bytes={storage} heads={len(heads)} pins={len(pins)} portraits={len(portraits_seen)} fit={peak.round(3)}')
if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--draft',action='store_true')
    parser.add_argument('--meshes',action='store_true')
    opt=parser.parse_args()
    verify(opt.draft,not opt.meshes and not opt.draft)
