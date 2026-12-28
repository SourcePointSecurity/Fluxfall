"""Single-thread CPU raster study of the Sightline units. Uses NumPy and Pillow."""
import os,sys
for key in ['OPENBLAS_NUM_THREADS','OMP_NUM_THREADS','MKL_NUM_THREADS']:os.environ[key]='1'
sys.dont_write_bytecode=True
from Sightline import *
import numpy as np
from PIL import Image,ImageFilter
N=820
def lamp(a,b,c,m,cam):
    n=unit(cross(sub(b,a),sub(c,a)))
    inc=dot(n,cam)
    if inc<=1e-6:return None
    lights=[(unit((.85,-.64,.67)),np.array([1.,.94,.78]),.92),
        (unit((-.2,.85,.56)),np.array([.42,.67,1]),1.27),
        (unit((-.4,-.96,.17)),np.array([1.,.56,.22]),.74),
        (unit((-.13,.16,-.83)),np.array([.32,.52,1]),.56)]
    base=np.array(list(bytes.fromhex(palette[m])))/255
    q=.21*base
    for src,col,k in lights:
        diffuse=max(0,dot(n,src))
        h=max(0,dot(n,unit(add(src,cam))))
        q+=col*k*(.8*base*diffuse + h**25*(base*.27+.25))
    q+=(1-inc)**2*(base+.22)*.6
    if m=='eye':q=1.13*base+q*.18
    return q
def render(name,i,look=(1,-.43,.16),N=800,index=0):
    global palette
    tint(i)
    depth=np.full((N,N),-100,np.float32)
    rgb=np.zeros((N,N,3),np.float32)
    glow=np.zeros((N,N,3),np.float32)
    cam=unit(look);right=unit(cross(Z,cam));up=cross(cam,right)
    def project(v):
        return dot(v,right),-dot(v,up),dot(v,cam)
    parts=models[name]
    projected=[project(v) for l,m,vs,fs in parts for v in vs]
    xx,yy,_=zip(*projected)
    cx=(min(xx)+max(xx))/2;cy=(min(yy)+max(yy))/2
    sc=N*.88/max(max(xx)-min(xx),max(yy)-min(yy))
    def screen(v):
        x,y,z=project(v)
        return (x-cx)*sc+N/2,(y-cy)*sc+N/2,z
    for m,a,c,b in tris(parts):
        color=lamp(a,b,c,m,cam)
        if color is None:continue
        ax,ay,az=screen(a);bx,by,bz=screen(b);cx1,cy1,cz=screen(c)
        x0=int(min(ax,bx,cx1));x1=int(max(ax,bx,cx1))+1
        y0=int(min(ay,by,cy1));y1=int(max(ay,by,cy1))+1
        u,v=bx-ax,by-ay;w,k=cx1-ax,cy1-ay
        det=u*k-w*v
        if abs(det)<1e-6:continue
        y,x=np.ogrid[y0:y1,x0:x1]
        s=(k*(x-ax)-w*(y-ay))/det;t=(u*(y-ay)-v*(x-ax))/det
        z=(az+(bz-az)*s+(cz-az)*t)*sc/140
        section=np.s_[y0:y1,x0:x1]
        sel=(s>=-1.e-6)&(t>=-1.e-6)&(s+t<1.000001)&(z>depth[section])
        depth[section][sel]=z[sel]
        rgb[section][sel]=color
        glow[section][sel]=color if m=='eye' else 0
    mask=depth>-90
    occ=np.zeros_like(depth)
    for r in [5,15,35]:
        for dx,dy in [(r,0),(-r,0),(0,r),(0,-r),(r,r),(-r,-r),(-r,r),(r,-r)]:
            gap=np.roll(depth,(dy,dx),(0,1))-depth
            occ+=np.clip((gap-.009)/(.035+r*.003),0,1)
    edge=np.maximum(depth-np.roll(depth,2,axis=0),depth-np.roll(depth,2,axis=1))
    key=np.minimum(np.roll(depth,-2,axis=0),np.roll(depth,-2,axis=1))
    highlight=np.clip((edge-.002)*17,0,1)*.39+np.clip((depth-key-.018)*10,0,1)*.12
    y,x=np.ogrid[:N,:N]
    grain=np.random.default_rng(312+index).normal(0,.015,(N,N)).astype('f')
    brushed=.012*np.sin(2.77*y+.021*x+.33*np.sin(x*.08))
    sun=np.exp(-((x-N*.28)**2+(y-N*.26)**2)/(N*N*.11))
    rgb*=((.88+sun*.49+grain+brushed)*(1-occ*.032))[...,None]
    rgb+=highlight[...,None]*np.array([1.,.86,.66])
    rgb=np.where(mask[...,None],rgb,0)
    raw=Image.fromarray(np.uint8(np.clip(glow*255,0,255)))
    for r,a in [(10,.28),(29,.35),(56,.28)]:
        rgb+=np.asarray(raw.filter(ImageFilter.GaussianBlur(r)),dtype='f')*(a/310)
    rgb=np.minimum(rgb,.73)+.31*(1-np.exp(-np.maximum(0,rgb-.73)*3.1))
    alpha=np.where(mask,1,np.minimum(.56,np.max(rgb,axis=2)*1.24))
    # PNG stores straight alpha. Keep outlines clean over any inventory panel.
    alpha[alpha<.004]=0
    pixels=np.empty((N,N,4),dtype='uint8')
    pixels[:,:,:3]=np.clip(np.maximum(0,rgb/np.maximum(.002,alpha[...,None]))**.93*255,0,255)
    pixels[:,:,3]=(alpha*255).astype('uint8')
    icon=Image.fromarray(pixels)

    return icon

from PIL import ImageFont,ImageDraw
from SightlinePose import *
def fit(im,k,t,n,f,x,y,w,h,cam=(1,-.37,.13),quality=1.42):
    models['study']=legacy(t) if n<0 else assembled(t,n,f)
    layer=render('study',t,look=cam,N=round(max(w,h)*quality))
    a,b,c,d=layer.getchannel('A').point(lambda p:255 if p>167 else 0).getbbox()
    scale=min(w/(c-a),h/(d-b))
    layer=layer.resize((round(layer.width*scale),round(layer.height*scale)),Image.Resampling.LANCZOS)
    im.alpha_composite(layer,(round(x+w/2-scale*(a+c)/2),round(y+h/2-scale*(b+d)/2)))
def draft(f=1):
    build()
    im=Image.new('RGBA',(1170,545),'#151e2b')
    for t in range(3):
        fit(im,0,t,0,f,t*390+10,24,370,490,quality=1.13)
    im.convert('RGB').save(HERE/('Draft'+str(f)+'.png'))

def board(title,width,height):
    im=Image.new('RGBA',(width,height),'#101a29')
    draw=ImageDraw.Draw(im)
    def text(x,y,s,sz=21,c='#d0e0f1'):
        try:font=ImageFont.truetype('bahnschrift.ttf',sz)
        except OSError:font=ImageFont.load_default()
        draw.text((x,y),s,fill=c,font=font)
    text(36,23,'SIGHTLINE',35,'#ffffff')
    text(271,32,title,21)
    draw.line((36,82,width-36,82),fill='#42546d',width=2)
    return im,draw,text
def turn(t):
    im,g,text=board(NAMES[t].upper()+'    /    CLOSE DETAIL',1840,917)
    text(1420,35,['HOOKED INTERCEPTOR','CHARGED MARKSMAN','SIEGE BRUISER'][t],21,'#'+ROLE[t][0])
    for j,(lab,view) in enumerate([('FRONT',(1,0,.016)),('THREE-QUARTER',(1,-.9,.15)),('PROFILE',(0,-1,0)),('REAR',(-1,0,.04))]):
        x=18+452*j
        fit(im,j,t,0,1,x,118,438,705,view,1.36)
        text(x+39,853,lab,18)
        if j:g.line((x-8,113,x-8,871),fill='#27374d')
    im.convert('RGB').save(HERE/('Sightline'+NAMES[t].title()+'.png'))
def action():
    im,g,text=board('MOVEMENT     /     C++ POSE SAMPLES',1800,1400)
    for col,(lab,f) in enumerate([('ADVANCE',22),('LOAD',107),('RELEASE',111),('STAGGER',133)]):
        x=125+col*411
        text(x+35,117,lab,20)
        for t in range(3):
            y=168+t*410
            if col==0:
                text(36,y+117,'0'+str(t+1),24,'#'+ROLE[t][0])
                text(36,y+151,NAMES[t].upper(),16)
            fit(im,t,t,0,f,x,y,395,376,(.78,-1,.14),1.28)
    im.convert('RGB').save(HERE/'SightlineMotion.png')
def compare():
    im,g,text=board('ORIGINAL     /     CLOSE DETAIL',1860,839)
    for t in range(3):
        x=31+t*608
        if t:g.line((x-11,119,x-11,787),fill='#35475e')
        text(x+33,122,NAMES[t].upper(),23,'#'+ROLE[t][0])
        for j,n in enumerate((-1,0)):
            fit(im,t,t,n,1,x+j*293,179,286,555,(1,-.21,.04),2)
            text(x+92+j*293,757,'ORIGINAL' if n<0 else 'SIGHTLINE',17)
    im.convert('RGB').save(HERE/'Sightline.png')
if __name__=='__main__':
    build()
    for i in range(3):turn(i)
    action();compare()
