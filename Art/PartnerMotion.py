"""Read motion sampled directly from the UE solver. Local Z in centimetres."""
from PartnerLayout import *
import functools,os,zlib
for key in ('OMP_NUM_THREADS','OPENBLAS_NUM_THREADS','MKL_NUM_THREADS'):os.environ[key]='1'
import numpy as np

FRAMES=601
@functools.lru_cache(None)
def posebank():
    raw=zlib.decompress((ART/'PartnerPoses.z').read_bytes())
    data=np.frombuffer(raw,dtype='<f4').astype(float).reshape(5,FRAMES,16+26*9)
    assert np.isfinite(data).all()
    return data

def summary(actor):
    return posebank()[actor-6,:,:16]

def joint(actor,j):
    first=16+j*9
    return posebank()[actor-6,:,first:first+9]

def motion(v):
    p,y,r=np.radians(v[:,3:6]).T
    cp,cy,cr=np.cos([p,y,r]);sp,sy,sr=np.sin([p,y,r])
    m=np.zeros((len(v),4,4))
    m[:,0,0]=cp*cy;m[:,1,0]=cp*sy;m[:,2,0]=sp
    m[:,0,1]=sr*sp*cy-cr*sy;m[:,1,1]=sr*sp*sy+cr*cy;m[:,2,1]=-sr*cp
    m[:,0,2]=-cr*sp*cy-sr*sy;m[:,1,2]=-cr*sp*sy+sr*cy;m[:,2,2]=cr*cp
    m[:,:3,:3]*=v[:,None,6:9]
    m[:,:3,3]=v[:,:3];m[:,3,3]=1
    return m

@functools.lru_cache(None)
def tree(actor):
    out=[]
    base=np.zeros((FRAMES,9),dtype=float)
    data=summary(actor)
    base[:,3]=data[:,6];base[:,5]=data[:,7];base[:,6:9]=1
    root=motion(base)
    for j,_ in enumerate(joints(actor)):
        local=motion(joint(actor,j))
        parent=SKY_BONES[actor][j][1] if actor in AIR else -1
        out.append((root if parent<0 else out[parent])@local)
    return root,out

@functools.lru_cache(None)
def mesh(name):
    q=np.loadtxt(MODELS/(name+'.tri'))
    return q[:,3:].reshape(-1,3,3)[:,[0,2,1]],q[:,:3].astype(np.uint8)

def transform(m,p):
    return p@m[:3,:3].T+m[:3,3]

def shape(actor,frame,far=False):
    return np.concatenate([transform(q[frame],mesh(tag(actor,i,far))[0].reshape(-1,3))
                           for i,q in enumerate(tree(actor)[1])])
