"""Read massing, projected clearance and angular coverage of staged meshes."""
from NightglassPose import *
from NightglassMap import views,skyline
from functools import lru_cache
import numpy as np
from math import atan2, hypot, degrees,tan
from PIL import Image, ImageDraw
@lru_cache(None)
def read(c,i):
    p=np.loadtxt(OUT/(asset(c,i)+'.tri'))
    assert p.shape[1]==12 and np.isfinite(p).all()
    a,b,d=p[:,3:].reshape(-1,3,3).transpose(1,0,2)
    assert np.min(np.linalg.norm(np.cross(b-a,d-a),axis=1))>.01
    return p[:,3:].reshape(-1,3,3)/100,p[:,:3]
def pose(c,i,joints):
    p,colors=read(c,i)
    x,y,z,a,r=joints[i]
    return p@np.array([rot(rot(q,0,-r),2,a) for q in (X,Y,Z)])+[x,y,z],colors
def camera(points,eye,yaw,pitch,width):
    # Unreal perspective, horizontal FOV 94°, right +Y up +Z.
    basis=np.array([rot(rot(v,1,-radians(pitch)),2,radians(yaw)) for v in (X,Y,Z)])
    space=(points-eye)@basis.T
    x,y,z=np.moveaxis(space,-1,0);w=width*.5/tan(radians(47))
    return width*.5+w*y/x,width*9/32-w*z/x,x
def projected(c,joints,eye,yaw,pitch,width=640):
    image=Image.new('L',(width,int(width*9/16)));d=ImageDraw.Draw(image)
    xs=[];ys=[]
    for i in (0,1):
        p,_=pose(c,i,joints)
        x,y,depth=camera(p,eye,yaw,pitch,width)
        assert depth.min()>0
        xs.extend([x.min(),x.max()]);ys.extend([y.min(),y.max()])
        for row in np.stack([x,y],axis=2).reshape(-1,6).astype(int).tolist():d.polygon(row,255)
    mask=np.array(image)>0
    return mask,(min(xs),max(xs),min(ys),max(ys))
def eclipsed(c,d,m):
    a=radians((-1 if (d+c+m)%2==0 else 1)*(25+2*(d%4)))
    return np.array([195*cos(a),195*sin(a),([5180,4490,6820,6090][c]+397*m)/100])
def score(w,eye=(0,0,1.66),yaw=0,pitch=0,k=0,width=640):
    s,c,d,m,p=views()[w];joints=data()[c,d,m,k]
    im,bounds=projected(c,joints,eye,yaw,pitch,width)
    visible=im.copy()
    amount=im.sum()
    if amount==0:return 0,0,0,bounds
    az,sky=skyline(w,tuple(x*100 for x in eye),801)
    y,x=np.nonzero(im)
    # Back project pixel rays to world bearing/elevation.
    focal=width*.5/tan(radians(47))
    r=(x-width*.5)/focal;up=(width*9/32-y)/focal
    h=radians(pitch)
    f=cos(h)-up*sin(h);v=sin(h)+up*cos(h)
    bearing=yaw+np.degrees(np.arctan2(r,f))
    alt=np.degrees(np.arctan2(v,np.hypot(f,r)))
    clear=alt>np.interp(bearing,az,sky)
    # conservative approximation of the upper two HUD cards
    clear&=~(((x<width*.23)&(y<width*.181))|((x>width*.79)&(y<width*.146)))
    quiet=(abs(x-width*.5)<width*.095)&(abs(y-width*9/32)<width*.044)
    ex,ey,_=camera(eclipsed(c,d,m),eye,yaw,pitch,width)
    moon=np.hypot(x-ex,y-ey)<width*.065
    return clear.sum()/amount,clear.sum(),int((quiet|moon).sum()),bounds
def clearance():
    for c in range(4):
        minz=minradius=1e9
        for i in range(4):
            p,rgb=read(c,i)
            for k in range(0,361,6):
                v,_=pose(c,i,data()[c,0,0,k])
                rr=np.hypot(v[:,:,0],v[:,:,1]).min()
                height=v[:,:,2].min()
                assert rr>152 and (i==3 or height>23),(c,i,rr,height)
                minradius=min(rr,minradius)
                if i!=3:minz=min(height,minz)
        print(NAMES[c], 'radius',round(minradius,2),'altitude',round(minz,2))
def survey():
    result=[[] for _ in NAMES]
    for w,(s,c,d,m,v) in views().items():
        q,a,n,b=score(w)
        result[c].append((w,d,round(float(q),3),a,n))
    for i,l in enumerate(result):
        assert len(l)==60 and sum(v[-1] for v in l)==0
        print(NAMES[i], 'median',np.median([v[2] for v in l]), 'quiet/solar',sum(v[-1] for v in l),'visible',sum(q>.2 for _,_,q,_,_ in l))
        for group in (False,True):
            print(sorted([v for v in l if (v[1]>=24)==group],key=lambda v:-v[3])[:5])
if __name__=='__main__':clearance();survey()
