"""One-worker geometry and projection checks against the exported ProofDummy."""
import sys,os,zlib,re
sys.dont_write_bytecode=True
for var in ('OMP_NUM_THREADS','OPENBLAS_NUM_THREADS','MKL_NUM_THREADS'):os.environ[var]='1'
from pathlib import Path
from functools import lru_cache
sys.path.insert(0,str(Path(__file__).resolve().parent))
from SemaphoreForge import *
import numpy as np
# Within a source checkout, or next to a staged patch.
PROOF=OUT if (OUT/'proof_head.tri').exists()else HERE.parents[3]/'Content/Models'
if not (PROOF/'proof_head.tri').exists():PROOF=HERE.parents[2]/'Proofroom/Models/Content/Models'
samples=np.array([np.fromstring(s,dtype=float,sep=' ')for s in zlib.decompress((HERE/'SemaphoreSamples.z').read_bytes()).splitlines()]).reshape((3,360,-1))
assert samples.shape==(3,360,61)
def frames(study,f):return samples[study,f,5:].reshape(8,7)
def keys(study):return NAMES[study*2:study*2+2]+[NAMES[6]]*6
def light(study,f):
    e=samples[study,f,3]*.14
    return (.12*e,e,.63*e)if samples[study,f,4]else(e,.46*e,.045*e)
def rotation(p,r):
    return np.array([rot(rot(v,0,-radians(r)),1,-radians(p))for v in (X,Y,Z)])
@lru_cache(None)
def soup(name):
    f=(PROOF if name.startswith('proof')else OUT)/(name+'.tri')
    data=np.loadtxt(f)
    assert np.all(np.isfinite(data))
    return data[:,:3],data[:,3:].reshape((-1,3,3))[:,[0,2,1]]
@lru_cache(None)
def pts(name):
    return np.unique(soup(name)[1].reshape((-1,3)),axis=0)
def pose(q,node):
    on,x,y,z,a,l,w=node
    return q*np.array((w,w*l,w))@rotation(0,a)+np.array((x,y,z))
def check():
    build()
    for key in NAMES:
        c,g=soup(key)
        expect=list(tris(models[key]))
        raw=(OUT/(key+'.tri')).read_bytes()
        assert len(raw)<1024*1024 and re.fullmatch(rb'[0-9. \n-]+',raw)
        assert not re.search(rb'\.\d{4}',raw)
        assert len(c)==len(expect) and len(c)<1100
        assert np.array_equal(c,[list(bytes.fromhex(PALETTE[m]))for m,*_ in expect])
        assert np.max(abs(g-np.array([[a,b,d]for _,a,d,b in expect])))<.000501
        assert np.min(np.linalg.norm(np.cross(g[:,1]-g[:,0],g[:,2]-g[:,0]),axis=1))>3.17e-5
        assert set(map(tuple,c[c[:,0]==255]))=={(255,53,92)}
    # Use the actual rewind curves for both parent and child. Extrema are
    # checked for independent parent/child phases too, covering residual lag.
    def offsets(t):
        kick=sin(pi*t)*(1-t)**.52*1.36
        reset=sin(tau*t)*(1-t)*1.71
        return rotation(4.6*kick,1.5*reset),rotation(9.5*kick,18*reset)
    top=0;high=0
    q=pts('proof_head')
    offsets2=[offsets(t)for t in np.linspace(0,1,61)]
    for chest,_ in offsets2:
        for _,head in offsets2:
            v=(q@head+[0,0,97])@chest+[0,0,67]
            high=max(high,v[:,2].max())
            top=max(top,((v[:,2]-166)/(350-v[:,0])).max())
    print('Peak dummy Z',high,'head slope at 350',top)
    for i in range(3):
        ymin,zmin,zmax,xmin,xmax,sl=200,500,0,500,-500,1e6
        for f in range(360):
            points=np.concatenate([pose(pts(key),node)for key,node in zip(keys(i),frames(i,f)) if node[0]])
            ymin=min(ymin,-abs(points[:,1]).max())
            xmin=min(xmin,points[:,0].min());xmax=max(xmax,points[:,0].max())
            zmin=min(zmin,points[:,2].min());zmax=max(zmax,points[:,2].max())
            sl=min(sl,((points[:,2]-166)/(350-points[:,0])).min())
        cost=sum(len(soup(n)[0])for n in keys(i))
        print(i,'width Zmin Zmax height depth clearance pixels at 1280x720 / 94FOV',*(round(x,3)for x in (-2*ymin,zmin,zmax,zmax-zmin,xmax-xmin,(sl-top)*640/np.tan(radians(47)))),'tri',cost)
        assert zmin>=198 and zmax<=258 and sl>top+.012 and -ymin<=41
if __name__=='__main__':check()
