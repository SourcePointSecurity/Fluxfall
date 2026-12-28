"""Single-thread CPU raster study of the Orrery automaton. Uses NumPy and Pillow."""
import os,sys
for key in ['OPENBLAS_NUM_THREADS','OMP_NUM_THREADS','MKL_NUM_THREADS']:os.environ[key]='1'
sys.dont_write_bytecode=True
from Orrery import *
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
        q+=col*k*(.89*base*diffuse + h**25*(base*.45+.63))
    q+=(1-inc)**2*(base+.22)*.6
    if m in ('hot','ice'):q=1.13*base+q*.18
    return q
def render(view,t):
    depth=np.full((N,N),-100,np.float32)
    rgb=np.zeros((N,N,3),np.float32)
    glow=np.zeros((N,N,3),np.float32)
    cam=unit(view);right=unit(cross(Z,cam));up=cross(cam,right)
    def project(v):
        return dot(v,right),-dot(v,up),dot(v,cam)
    parts=[]
    for name,p,r in cycle(t):
        for label,m,vs,fs in models['orrery_'+name]:
            parts.append((label,m,[add(p,move(v,r)) for v in vs],fs))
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
        glow[section][sel]=color if m in ('hot','ice') else 0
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
    grain=np.random.default_rng(312).normal(0,.015,(N,N)).astype('f')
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


if __name__=='__main__':
    create()
    image=Image.new('RGBA',(1670,998),(23,30,47,255))
    for i,(v,t) in enumerate([((1,-.26,-.17),5.48),((1,.38,.1),1.84),((.55,-1,.3),.3),((1,.02,-.3),3.75),((-.6,.86,.21),6.9)]):
        N=1040 if i==0 else 620
        frame=render(v,t)
        size=954 if i==0 else 391
        pos=(-18,30) if i==0 else (878+((i-1)%2)*391,83+417*((i-1)//2))
        image.alpha_composite(frame.resize((size,size),Image.Resampling.LANCZOS),pos)
    image.save(HERE/'Orrery.png')

