"""Portable game-data readback and motion checks. Run with Python and NumPy."""
from GiltStudy import *
import re
def check():
    make()
    manifest=HERE.parent/'Source/Flux/AetherParts.inl'
    refs=dict(re.findall(r'TEXT\("([^"]+)"\),(\d+)',manifest.read_text()))
    assert set(refs)==set(library)
    totals=[]
    for i in range(3):
        for l in (False,True):
            sections=count=0
            for k in (LOW if l else range(21)):
                n=asset(i,k,l)
                c,v=read(n)
                assert len(v)==int(refs[n]) and len(v)<9300
                assert (OUT/(n+'.tri')).stat().st_size<1048576
                assert np.abs(v).max()<100
                assert np.linalg.norm(np.cross(v[:,1]-v[:,0],v[:,2]-v[:,0]),axis=1).min()>.00004,n
                auth=list(triangles(library[n]))
                rgb=np.array([tuple(bytes.fromhex(SWATCH[i][row[0]]))for row in auth])
                geom=np.array([row[1:]for row in auth])
                assert np.max(np.abs(geom-v))<.000501 and np.array_equal(c,rgb)
                dynamic=(c==[255,53,92]).all(axis=1)
                assert np.all((c[:,0]<255)|dynamic|(c==[255,240,255]).all(axis=1))
                assert bool(dynamic.any())==(k in ((1,2,15,16) if l else (3,4,15,16))),n
                sections+=1+int(dynamic.any())
                count+=len(v)
            totals.append(count)
            assert sections==(20 if l else 25)
            assert count<=(2400 if l else 19000)
            print(NAMES[i],('far'if l else 'near'),count,'triangles',sections,'sections')
    envelopes=np.zeros((3,2,210,6))
    worst=0.
    for i in range(3):
        for frame in range(1,211):
            for j in samples()[i,frame]:
                err=np.linalg.norm(np.array([1,2,3])@mat(j)+j[0]-j[4])
                worst=max(worst,err)
            for low in (False,True):
                parts=list(pose(i,frame,low))
                xyz=np.vstack([q.reshape(-1,3)for k,c,q in parts])
                envelopes[i,int(low),frame-1]=np.r_[xyz.min(0),xyz.max(0)]
                assert xyz[:,2].min()>=-.005 and xyz[:,2].max()<206,(i,low,frame)
                assert np.abs(xyz[:,1]).max()<81
                assert np.abs(xyz[:,0]).max()<98
    assert worst<.0001
    print('PASS',len(library),'files,',sum(totals),'assembled triangles in all tiers. Worst joint error',worst)
    for i in range(3):
        m=envelopes[i].reshape(-1,6);print(NAMES[i],m[:,:3].min(0).round(2),m[:,3:].max(0).round(2))
if __name__=='__main__':check()
