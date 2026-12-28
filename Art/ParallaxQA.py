from ParallaxPose import *
from ParallaxMap import views,skyline
from math import atan2, hypot, degrees,tan
from PIL import Image,ImageDraw
def camera(points,eye,yaw,pitch,width):
    # Unreal perspective, horizontal FOV 94Â degrees, right +Y up +Z.
    basis=np.array([rot(rot(v,1,-radians(pitch)),2,radians(yaw)) for v in (X,Y,Z)])
    space=(points-eye)@basis.T
    x,y,z=np.moveaxis(space,-1,0);w=width*.5/tan(radians(47))
    return width*.5+w*y/x,width*9/32-w*z/x,x
def projected(c,joints,eye,yaw,pitch,width=640):
    image=Image.new('L',(width,int(width*9/16)));d=ImageDraw.Draw(image)
    xs=[];ys=[]
    for i in range(4):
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
