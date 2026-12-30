"""Project every live hull onto the safe title canvas at 20 azimuths.
The bounding hull of the built .tri includes armor fins, fingers, floating
devices, all moving lower links, and the ground plane of the stand.
"""
from pathlib import Path
import sys,numpy as np
from scipy.spatial import ConvexHull
from scipy.spatial.transform import Rotation
sys.dont_write_bytecode=True
from OperatorRoster import ROSTER,ROOT,PROOF
from OperatorRigCheck import study

def project(pose):
    vertices=[]
    for n in range(19):
        path=ROOT/'Content/Models'/(hero.parts[n]+'.tri')
        q=np.fromstring(path.read_text('ascii'),sep=' ').reshape(-1,12)
        pts=np.unique(q[:,3:].reshape(-1,3),axis=0)
        if len(pts)>8:pts=pts[ConvexHull(pts).vertices]
        mats=Rotation.from_quat(pose[:,n,8:]).as_matrix()
        vertices.append(np.einsum('kij,nj->kni',mats,pts)+pose[:,n,None,5:8])
    x,y,z=np.concatenate(vertices,axis=1).transpose(2,0,1)
    motion=pose[:,0,4:5]
    # Gated launch uses the same 1280 by 720 canvas across aspect ratios.
    flying=hero.i in (27,37)
    scale=2.03-(.33 if flying else .24)*motion
    lift=169.-(66. if flying else 25.)*motion
    a,b,c=scale*x,scale*y,scale*z+lift
    bounds=[]
    for ratio in (1.,16./21.):
        width=1280./(ratio*2.*np.tan(np.deg2rad(28.)))
        for yaw in (0.,-6.,6.,*range(0,360,21)):
            t=np.pi+np.arctan2(316.,width)+np.deg2rad(yaw-13.)
            u,v=np.cos(t),np.sin(t)
            scale2=1./(1.+(a*u-b*v)/width)
            px=640.+(316.+a*v+b*u)*scale2
            py=360.-c*scale2
            bounds.append((px.min(),px.max(),py.min(),py.max()))
    a=np.asarray(bounds)
    return a[:,0].min(),a[:,1].max(),a[:,2].min(),a[:,3].max()
if __name__=='__main__':
    data=np.fromstring(study(display=True).decode('ascii'),sep=' ').reshape(26,130,19,12)
    allbounds=[]
    for hero,pose in zip(ROSTER,data):
        assert (pose[:,:,0]==hero.i).all()
        limits=project(pose)
        allbounds.append(limits)
        print(f'{hero.i:2d} {hero.name:7} x {limits[0]:.1f}..{limits[1]:.1f} y {limits[2]:.1f}..{limits[3]:.1f}')
    boxes=np.asarray(allbounds)
    extent=[boxes[:,0].min(),boxes[:,1].max(),boxes[:,2].min(),boxes[:,3].max()]
    print('limits',[round(float(q),2) for q in extent])
    assert extent[0]>745 and extent[1]<1194 and extent[2]>95 and extent[3]<539
    print('OperatorFrameStudy PASS pilots=26 frames=3380 projections=141960')
