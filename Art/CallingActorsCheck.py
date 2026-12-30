"""Asset and hinge audit for calling actors. Mirrors the strict RailArt decoder."""
from pathlib import Path
from collections import Counter
import numpy as np,re
ROOT=Path(__file__).resolve().parents[1]
FOLDER=ROOT/'Content/Models'
ROSTER=((7,(-1,0,0,0,0,0,1)),(7,(-1,0,0,0,0,0,1)),(7,(-1,0,0,0,0,0,1)),
        (5,(-1,0,1,2,2)),(17,(-1,0,1,0,3,0,5,6,0,8,9,0,11,12,0,14,15)),
        (8,(-1,0,0,2,0,4,1,0)),(9,(-1,0,1,0,0,3,4,1,1)),(9,(-1,0,0,2,0,4,0,0,0)))
MOVING=(255,53,92)
FIXED=(255,240,255)
def read(path):
    text=path.read_text(encoding='ascii')
    assert len(text)<1048576 and re.fullmatch(r'[-0-9.\s]+',text)
    assert not re.search(r'\.\d{4}',text),path
    f=np.loadtxt(path,dtype='float32')
    assert f.shape[1]==12 and 1<=len(f)<=9300,path
    colors={tuple(c) for c in np.unique(f[:,:3],axis=0)}
    assert all(0<=min(c) and max(c)<=255 and (c[0]!=255 or c in (MOVING,FIXED)) for c in colors)
    assert colors-{MOVING,FIXED},path
    v=f[:,3:].reshape(-1,3,3)
    assert np.max(abs(v))<=160
    cross=np.cross(v[:,2]-v[:,0],v[:,1]-v[:,0])
    a=(cross*cross).sum(axis=1)
    assert a.min()>1.e-9,(path,a.min())
    return v.reshape(-1,3),MOVING in colors

def check():
    names=[]
    for i,(count,parents) in enumerate(ROSTER):
        size=Counter();lamps=0
        assert len(parents)==count
        for j in range(count):
            key=f'calling_actor_{i}_{j:02}'
            assert parents[j]<j
            hi,lit=read(FOLDER/(key+'.tri'))
            lo,coarse=read(FOLDER/(key+'_lo.tri'))
            names.extend((key,key+'_lo'))
            assert lit==coarse,(key,'light missing')
            lamps+=lit
            assert np.max(abs(hi.max(axis=0)-lo.max(axis=0)))<3.5,(key,'LOD peak')
            assert np.max(abs(hi.min(axis=0)-lo.min(axis=0)))<3.5,(key,'LOD foot')
            size['high']+=len(hi)//3;size['low']+=len(lo)//3
            if i==4 and j in (7,10,13,16):
                assert abs(hi[:,2].min()+5)<.05 and abs(lo[:,2].min()+5)<.05
            if (i<3 and j==2) or (i==3 and j==3):
                socket=(32.15,41.15,35.15,25.1)[i]
                assert abs(hi[:,0].max()-socket)<.26 and abs(lo[:,0].max()-socket)<.26
        assert size['high']<=5400 and size['low']<.48*size['high'] and lamps>=2,(i,size,lamps)
        print(i,count,'hinges',lamps,'signal parts',size['high'],'near',size['low'],'far')
    assert len(names)==138
    print('Summons geometry PASS | 8 actors, 69 sockets, 138 complete meshes with matched LOD bindings')
if __name__=='__main__':check()

