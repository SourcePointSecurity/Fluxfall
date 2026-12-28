"""Orthographic die artwork from the primary 62 weapon castings.

Side-profile polishing, seam darkness, depth separation and alloy masks in a
single 2048 square BC7 atlas. No per-drop model loading, extra material
instances, or mesh rendering to texture at runtime.
"""
import argparse, struct, sys
import cv2
import numpy as np
from pathlib import Path
sys.dont_write_bytecode=True
import OculusData as optics
cv2.setNumThreads(1)
side=256
N=side*8
OUT=Path(__file__).with_name('T_Assay.tga')
def forge(slot):
    raw=np.loadtxt(optics.asset(optics.gun(slot)),dtype=np.float64)
    face=raw[:,3:].reshape(-1,3,3)
    point=face.reshape(-1,3)
    bounds=np.ptp(point,axis=0)
    shift=.5*(point.min(0)+point.max(0))
    projected=(face-shift)*(628./max(bounds[0],bounds[2]))
    # Sample at three times delivery resolution for the fine sight and magazine parts.
    multiplier=3
    width=side*multiplier
    body=np.zeros((width,width,4),dtype=np.float32)
    a,b,c=face.transpose(1,0,2)
    no=np.cross(b-a,c-a)
    no/=np.maximum(.00001,np.linalg.norm(no,axis=1))[:,None]
    depth=np.clip(.5+(face[:,:,1].mean(1)-shift[1])/bounds[1],0.,1.)
    value=raw[:,:3]@np.array([.213,.715,.072])/255.
    light=np.clip((value-.30)*1.02+.5,.08,1.)
    enamel=np.max(raw[:,:3],axis=1)/255.
    # Channel agreement is tested against the complete casting's silhouette.
    data=np.column_stack((light,.21*enamel+.79*depth,np.abs(no[:,1]),np.ones(len(face)))).tolist()
    xy=np.rint((projected[:,:,[0,2]]/640.+.5)*(width-1)).astype(np.int32)
    for k in np.argsort(depth,kind='stable'):
        cv2.fillConvexPoly(body,xy[k],data[k])
    luma,depth,flat,alpha=cv2.split(body)
    emboss=cv2.dilate(depth,np.ones((11,11),np.uint8))-depth
    seam=np.maximum(cv2.dilate(luma,np.ones((5,5),np.uint8))-luma,emboss)
    plate=luma*.81+depth*.22+flat*.075
    engrave=np.clip(.54+1.02*(plate-.54)-.24*seam,.06,.99)
    lines=np.clip(seam*1.9,0.,1.)
    relief=np.clip(.5+(depth-cv2.GaussianBlur(depth,(0,0),13))*2.5,0.,1.)
    hot=np.clip((luma-.47)*2.74,0.,1.)
    channels=np.stack((relief,lines,engrave,hot),axis=-1)
    inside=cv2.resize(alpha,(side,side),interpolation=cv2.INTER_AREA)>.87
    channels=cv2.resize(channels,(side,side),interpolation=cv2.INTER_AREA)
    assert inside.sum()>1100 and channels[inside,2].std()>.035
    assert not inside[:1,:].any() and not inside[-1:,:].any()
    print(f'{slot:02} {optics.rows[slot][0]:12} {inside.sum():5d} interior. contrast {channels[inside,2].std():.4f}')
    return np.rint(np.clip(channels,0.,1.)*255.).astype(np.uint8)
def build():
    texture=np.zeros((N,N,4),dtype=np.uint8)
    assert len(optics.rows)==62
    for i in range(len(optics.rows)):
        y=(i//8)*side;x=(i%8)*side
        texture[y:y+side,x:x+side]=forge(i)
    return struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,N,N,32,40)+texture.tobytes()
if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--write',action='store_true')
    args=parser.parse_args()
    image=build()
    if args.write:OUT.write_bytes(image)
    assert image==OUT.read_bytes()
    print('PASS 62 cast reliefs and 4-channel atlas')
