"""Single worker offline assembly proofs with the same scale and animation data."""
import sys,subprocess,struct,os
os.environ['OPENBLAS_NUM_THREADS']='1'
pipe=None
sys.dont_write_bytecode=True
from DenPoses import *
from PIL import Image,ImageDraw

def draw(actor,t,yaw=0,elev=10,far=False,w=448,h=412,units=None,follow=False):
    params,lamps,tip,rows=pose(actor,t)
    colorset=colors(actor,True,int(params[0]))
    a,b=radians(yaw),radians(elev)
    polar=np.array([cos(a)*cos(b),sin(a)*cos(b),sin(b)])
    right=np.array([sin(a),-cos(a),0]);up=np.cross(right,polar)
    # right x toward viewer = up in the game basis.
    up=np.array([-cos(a)*sin(b),-sin(a)*sin(b),cos(b)])
    axes=np.stack([right,-up,-polar],axis=1)
    tris=[];span=[]
    for j,q,c in fig(actor,t,far):
        proj=q@axes
        n=np.cross(q[:,1]-q[:,0],q[:,2]-q[:,0])
        n/=np.maximum(1.e-9,np.linalg.norm(n,axis=1)[:,None])
        span.extend((proj.min(axis=(0,1)),proj.max(axis=(0,1))))
        vis=np.nonzero(n@polar>0)[0]
        gain=np.clip(.66+.35*(n@[.62,.68,.84])+.16*(n@[.38,-.6,.12]),.46,1.24)
        rgb=c.astype(float)
        for mask,k in (((255,240,255),'lamp'),((255,53,92),'cue'),((254,182,104),'trim')):
            active=np.all(c==mask,axis=1)
            rgb[active]=list(bytes.fromhex(colorset[k]))
            if k!='trim':gain[active]=1.04 if k=='lamp' else np.clip(.85*lamps[channel(actor,j)]+.36,.68,1.8)
        rgb=np.clip(rgb*gain[:,None],0,255).astype('uint8')
        if pipe:
            tris.append((proj[vis],rgb[vis]))
            continue
        tris.extend((proj[i,:,2].mean(),proj[i,:,:2],rgb[i])for i in vis)
    lo=np.min(span,axis=0);hi=np.max(span,axis=0)
    center=(-(lo+hi)*.5)[:2] if not follow else np.array((0,32 if actor==2 else 50))
    scale=min(w*.83/(hi[0]-lo[0]),h*.83/(hi[1]-lo[1])) if units is None else min(w,h)/units
    im=Image.new('RGB',(w,h),(22,30,45))
    d=ImageDraw.Draw(im)
    d.ellipse((w*.133,h*.827,w*.87,h*.94),fill=(18,21,31))
    if pipe:
        q=np.concatenate([t[0] for t in tris])
        q[:,:,:2]=(q[:,:,:2]+center)*scale+(w/2,h/2)
        arr=np.zeros(len(q),dtype=[('xyz','<f4',(3,3)),('rgba','u1',4)])
        arr['xyz']=q
        arr['rgba'][:,:3]=np.concatenate([t[1] for t in tris])
        pipe.stdin.write(struct.pack('<iii',w,h,len(q))+arr.tobytes())
        pipe.stdin.flush()
        layer=Image.frombytes('RGBA',(w,h),pipe.stdout.read(4*w*h))
        x,y,r,b=layer.getchannel('A').getbbox()
        assert min(x,y,w-r,h-b)>0,(actor,t,x,y,r,b)
        im.paste(layer,(0,0),layer)
        return im
    tris.sort(key=lambda tri:tri[0],reverse=True)
    for z,poly,rgb in tris:
        coords=(poly+center)*scale+(w/2,h/2)
        d.polygon(coords.ravel().tolist(),tuple(rgb))
    return im

def board(path,shots,w=372,h=330):
    out=Image.new('RGB',(len(shots)*(w+2),3*(h+2)))
    for i,actor in enumerate(labels):
        for j,args in enumerate(shots):
            out.paste(draw(actor,*args,w=w,h=h),((w+2)*j,(h+2)*i))
    out.save(path)
def main():
    board(ART/'DenStudy.png',[(35,0,5),(67,-32,16),(257,69,11),(374,24,15),(421,-137,18)])
    board(ART/'DenLOD.png',[(67,-32,16),(67,-32,16,True),(374,24,15),(374,24,15,True)],256,226)

    if '--motion' in sys.argv:
        frames=[]
        for t in range(0,500,2):
            page=Image.new('RGB',(960,318),(10,17,29))
            yaw=30+360*(.5-.5*cos(pi*min(1,t/275.)))
            for i,actor in enumerate(labels):
                panel=draw(actor,t,yaw,14,False,636,636,160 if actor==1 else 146,True)
                page.paste(panel.resize((318,318),Image.Resampling.LANCZOS),(320*i+1,0))
            frames.append(page.quantize(colors=160,dither=Image.Dither.NONE))
        frames[0].save(ART.parent/'QA'/'DenMotion.gif',save_all=True,append_images=frames[1:],loop=0,duration=40,optimize=False)
if __name__=='__main__':
    binary=ART.parent/'QA'/'DenLens.exe'
    if binary.exists():
        with subprocess.Popen([str(binary)],stdin=subprocess.PIPE,stdout=subprocess.PIPE) as pipe:
            main()
    else:
        if '--motion' in sys.argv:raise RuntimeError('Build DenLens first')
        main()
