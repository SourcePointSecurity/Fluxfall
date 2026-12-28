"""Reference perspective projections. Dark mask represents approximate architecture, not an engine screenshot."""
from NightglassQA import *
from PIL import ImageFont
from math import sin,cos
WAVES=(47,189,1,139,112,49,14,152)
def fixture(w):
    seed,c,d,m,v=views()[w];j=data()[c,d,m,0]
    sign=1 if j[0][1]>0 else -1
    if w in WAVES[:4]:return (0,0,1.66),sign*6,7
    return (0,1.4 if w in (49,112) else -1.4,2.6),sign*18,12
def view(w,width=1088,k=0):
    eye,yaw,pitch=fixture(w)
    seed,c,d,m,v=views()[w];j=data()[c,d,m,k]
    h=int(width*9/16)
    bg=np.array([(116,151,180),(180,112,82),(156,184,205),(71,71,108)])[c]
    sky=np.broadcast_to(np.linspace(bg*.64,bg*1.2,h)[:,None,:],(h,width,3)).copy()
    depth=np.full((h,width),1e9)
    q,r,_=camera(eclipsed(c,d,m),eye,yaw,pitch,width)
    xx,yy=np.meshgrid(np.arange(width),np.arange(h))
    solar=np.hypot(q-xx,r-yy)/(width*.05)
    sky[solar<1]=bg*.69
    sky[abs(solar-1)<.035]=[249,211,171]
    # Upper-envelope approximation of map boxes and gate silhouettes. The
    # oblique sky and card silhouettes are sampled separately, before masks.
    focal=width*.5/tan(radians(47))
    u=(xx-width*.5)/focal;up=(width*9/32-yy)/focal
    t=radians(pitch)
    f=cos(t)-up*sin(t);z=sin(t)+up*cos(t)
    bearing=yaw+np.degrees(np.arctan2(u,f))
    alt=np.degrees(np.arctan2(z,np.hypot(f,u)))
    azi,cover=skyline(w,tuple(a*100 for a in eye),1201)
    walls=alt<np.interp(bearing,azi,cover)
    sun=np.array([-.77,-.39,.51])
    for i in [3,2,0,1]:
        mesh,color=pose(c,i,j)
        norm=np.cross(mesh[:,1]-mesh[:,0],mesh[:,2]-mesh[:,0])
        norm=norm/np.linalg.norm(norm,axis=1)[:,None]
        x,y,dz=camera(mesh,eye,yaw,pitch,width)
        front=((mesh[:,0]-eye)*norm).sum(1)<0
        illum=np.clip(.43+norm@sun*.54+norm[:,2]*.26,.22,1)
        hue=color*illum[:,None]
        light=((color[:,0]>225)&(color[:,1]<65))|((color[:,0]<140)&(color[:,1]>180)&(color[:,2]>220))
        hue[light]=np.minimum(color[light]*1.42+36,255)
        hue=hue*.88+bg*.12
        use=front&(dz.min(1)>1)&(x.max(1)>0)&(x.min(1)<width)&(y.max(1)>0)&(y.min(1)<h)
        for ii in np.where(use)[0]:
            a,b,g=x[ii];e,f1,l=y[ii]
            x0=max(0,int(min(x[ii])));x1=min(width,int(max(x[ii]))+1)
            y0=max(0,int(min(y[ii])));y1=min(h,int(max(y[ii]))+1)
            if x1<=x0 or y1<=y0:continue
            sec=np.s_[y0:y1,x0:x1]
            dx=xx[sec]-a;dy=yy[sec]-e
            det=(b-a)*(l-e)-(f1-e)*(g-a)
            if abs(det)<1e-6:continue
            s=(dx*(l-e)-dy*(g-a))/det;t=(dy*(b-a)-dx*(f1-e))/det
            za,zb,zc=dz[ii]
            dist=za+(zb-za)*s+(zc-za)*t
            vis=(s>=0)&(t>=0)&(s+t<=1)&(dist<depth[sec])
            depth[sec][vis]=dist[vis]
            sky[sec][vis]=hue[ii]
    sky[walls]=[28.,42.,55.]
    sky[(yy>h*.69)]=[43,58,70]
    card=((xx<width*.23)&(yy<width*.181))|((xx>width*.79)&(yy<width*.146))
    sky[card]=sky[card]*.18+[7.,13.,18.]
    out=Image.fromarray(np.uint8(np.clip(sky,0,255)))
    pen=ImageDraw.Draw(out)
    pen.ellipse((width/2-5,h/2-5,width/2+5,h/2+5),outline='#ffffff',width=2)
    try:font=ImageFont.truetype('consola.ttf',int(width*.022))
    except OSError:font=ImageFont.load_default()
    pen.text((width*.033,h*.05),NAMES[c].upper(),font=font,fill='#d1e8fe')
    pen.text((width*.033,h*.12),f'WAVE {w}',font=font,fill='#f6b377')
    return out
if __name__=='__main__':
    board=Image.new('RGB',(1280,1440),'#121c31')
    for j,w in enumerate(WAVES):
        eye,yaw,pitch=fixture(w)
        q,a,_,_=score(w,eye,yaw,pitch)
        assert q>.50,(w,q)
        board.paste(view(w).resize((638,358),Image.Resampling.LANCZOS),(640*(j//4),360*(j%4)))
        print(w,'projected fraction %.3f'%q)
    board.save(HERE/'NightglassLanes.png')
