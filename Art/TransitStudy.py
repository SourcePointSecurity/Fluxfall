"""Single-thread CPU raster study of the Relayfall kits. Uses NumPy and Pillow."""
import os,sys
for key in ['OPENBLAS_NUM_THREADS','OMP_NUM_THREADS','MKL_NUM_THREADS']:os.environ[key]='1'
sys.dont_write_bytecode=True
from Transit import *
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
    if m=='light':q=1.13*base+q*.18
    return q
def render(name,line='Switchyard',look=(.77,-1,.43),N=940,index=0):
    global palette
    palette=colors(line)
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
        glow[section][sel]=color if m=='light' else 0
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
from TransitStage import path,position,PITCH,track
def text(draw,x,y,s,sz=21,col='#ecf3ff'):
    try:font=ImageFont.truetype('bahnschrift.ttf',sz)
    except OSError:font=ImageFont.load_default()
    draw.text((x,y),s,font=font,fill=col)
def compose(img,layer,x,y,w,h):
    # Stable bounds ignore glare on high-energy lamps.
    a,b,c,d=layer.getchannel('A').point(lambda p:255 if p>167 else 0).getbbox()
    k=min(w/(c-a),h/(d-b))
    layer=layer.resize((int(layer.width*k),int(layer.height*k)),Image.Resampling.LANCZOS)
    img.alpha_composite(layer,(round(x+w/2-(a+c)*k/2),round(y+h/2-(b+d)*k/2)))
def board(title,w=1800,h=1216):
    img=Image.new('RGBA',(w,h),'#101a29')
    g=ImageDraw.Draw(img)
    for x in range(28,w,42):
        for y in range(112,h-20,42):g.point((x,y),fill='#405668')
    text(g,42,26,'RELAYFALL',42)
    text(g,288,40,title,22,'#acbfd0')
    for j in range(3):
        x=w-146+31*j
        g.polygon([(x,61),(x+16,61),(x+33,35),(x+18,35)],fill='#ffba5b')
    g.line((42,90,w-42,90),fill='#49607a',width=2)
    return img,g
def label(g,x,y,name):
    l=list(lines)[name]
    for i,c in enumerate(lines[l]):
        q=x+i*18
        g.rectangle((q,y+6,q+12,y+20),fill='#'+c)
    text(g,x+70,y,str(40+name)+'    /    '+l.upper(),23)
def sheet():
    build()
    img,g=board('MAGNETIC EXPRESS     /     LINE STUDIES')
    label(g,46,115,0)
    label(g,1350,115,2)
    label(g,46,762,1)
    label(g,866,762,3)
    g.line((42,729,1758,729),fill='#49607a',width=2)
    g.line((1302,119,1302,692),fill='#34455d')
    g.line((816,765,816,1171),fill='#34455d')
    for key,stem,idx,look,n,x,y,w,h in [
     ('relay_engine','Engine',0,(.72,-1,.39),1660,50,170,1198,502),
     ('relay_stop','Stop',2,(1,-.68,.23),820,1340,182,380,490),
     ('relay_wagon','Wagon',1,(.65,-1,.39),1060,44,823,726,335),
     ('relay_engine','',3,(-.61,1,.41),1060,863,818,887,349)]:
        layer=render(key,list(lines)[idx],look,n)
        compose(img,layer,x,y,w,h)
        if stem:
            photo=Image.new('RGBA',(w+60,h+60),'#101a29')
            compose(photo,layer,30,30,w,h)
            photo.save(HERE/(stem+'.png'))
    img.convert('RGB').save(HERE/'Transit.png')
def consist(f):
    parts=list(models['fixture'])
    for j,t in enumerate(PITCH):
        p,r=path(position(f)-t)
        parts.extend((l,m,[add(rot(u,2,r),add(p,(0,0,8))) for u in v],faces) for l,m,v,faces in models['relay_wagon' if j else 'relay_engine'])
    parts.extend((l,m,[add(u,(-405,-475,113)) for u in v],faces) for l,m,v,faces in models['relay_stop'])
    models['route']=parts
def route():
    build();track()
    img,g=board('ROUTE STUDY     /     260 CM GAUGE',1800,1260)
    for i,f in enumerate((1,91,181)):
        consist(f)
        text(g,47,128+i*372,('APPROACH','DWELL','DEPARTURE')[i],21,'#ffba5b')
        img1=render('route','Switchyard',(-.035,-.37,1),1900)
        compose(img,img1,64,150+i*372,1660,297)
        if i<2:g.line((42,465+i*372,1758,465+i*372),fill='#34455d')
    img.convert('RGB').save(HERE/'TransitRoute.png')
if __name__=='__main__':
    sheet();route()
