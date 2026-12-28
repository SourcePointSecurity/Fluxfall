"""CPU framing study. Perspective projection and z-test at the real receiver poses.
The swatches are lit with a studio sky. The game has its own material, fog and HUD.
"""
import sys
sys.dont_write_bytecode=True
from TallyPose import *
import subprocess
from PIL import Image,ImageDraw,ImageFont
import struct
def hfov(i,A=0,power=False):
    m=model(i)
    degrees=(52 if m in [5,9,13,20]else 26)if m<26 else [31,21,28,24,29,23,20,39,24,18,21,27,23,22,17,20,24,35,18,23,26,32,21,18,36,25,21][m-26]
    ratio=[1.25,1.45,1.65][int(optic[i][4])]if power else 1.
    return degreesf(2*atan(tan(radians((94.-A*degrees)*.5))/ratio))
degreesf=degrees
def dims(w,h,fov):
    return .5*w/tan(radians(.5*fov))
def uvw(q,w,h,fov):
    f=dims(w,h,fov)
    z=np.maximum(q[...,0],1)
    return np.stack((w*.5+f*q[...,1]/z,h*.5-f*q[...,2]/z,-1/z),axis=-1)
def normal(t):
    n=np.cross(t[:,2]-t[:,0],t[:,1]-t[:,0])
    return n/np.maximum(np.linalg.norm(n,axis=1)[:,None],1.e-12)
def light(c,t,id,name,tier):
    n=normal(t)
    highlights=np.array([-.67,-.29,.68])
    key=np.maximum(n@highlights,0)
    rim=np.maximum(n@[.64,-.46,.55],0)
    over=np.maximum(n[:,2],0)
    spec=np.maximum(n@[-.87,-.205,.443],0)**18
    rgb=c*(.51+.49*key+.25*rim+.17*over)[:,None]+(spec*78)[:,None]+np.array((23,33,44))*rim[:,None]
    if id==3:
        if 'arm' in name:
            rank=np.where(c[:,1]<70,1,np.where(c[:,1]<179,2,3))
            active=rank<=tier
        else:active=np.ones(c.shape[0],bool)
        hot=(c[:,0]==255)
        rgb[hot&active]=(254,211,104)if theme==1 else (125,250,255)
        rgb[hot&~active]=(45,36,32)
    return np.clip(rgb,0,255).astype('uint8')
def pack(tri,rgb,id):
    w=np.zeros((len(tri),10),np.float32)
    w[:,:9]=tri.reshape(-1,9)
    b=w.view('uint8');b[:,36:39]=rgb;b[:,39]=id
    return w
def cut(i,colors,t):
    text=(SRC/'OpticCuts.inl').read_text()
    rows=text.split('CutList[]={')[-1].strip().splitlines()
    ints=re.findall(r'(\d+),0x[0-9a-f]+u,(\d+),(\d+),(true|false)',rows[i])
    if not ints:return colors,t
    size,key,num,slide=ints[0]
    name=prism[i][-1]+('_action' if slide=='true'else '_frame')
    original=read(name)
    if not int(num)or len(original)!=int(size):return colors,t
    ix=original[:,:3]@[1,256,65536]
    order=np.concatenate([np.flatnonzero(ix==v)for v in dict.fromkeys(ix.tolist())])
    drop=re.findall(r'{(\d+),(\d+)}',text) [int(key):int(key)+int(num)]
    hide=order[np.concatenate([np.arange(int(a),int(b))for a,b in drop])]
    # Remove matching unposed faces in the preview, including Prismforge
    # variants. Preview-only transforms can leave some decorative rail trim.
    gone=set(tuple(r)for r in np.round(original[hide,3:],3))
    keep=[tuple(r)not in gone for r in np.round(t.reshape(-1,9),3)]
    return colors[keep],t[keep]
class Camera:
    def __init__(self):
        self.proc=subprocess.Popen([str(QA/'TallyLens.exe')],stdin=subprocess.PIPE,stdout=subprocess.PIPE)
    def show(self,objects,tier,w,h,fov,eye,detail=False):
        g,r=eye
        stream=[]
        for item,ID,i in objects:
            c=read(item.name)[:,:3];q=project(item)
            if i>=0 and ID==1:c,q=cut(i,c,q)
            q=q@r+g
            keep=q[:,:,0].min(axis=1)>2
            q=q[keep];c=c[keep]
            a=uvw(q,w,h,fov)
            stream.append(pack(a,light(c,q,ID,item.name,tier),ID))
        data=np.concatenate(stream)
        self.proc.stdin.write(struct.pack('iii',w,h,len(data))+data.tobytes())
        self.proc.stdin.flush()
        buf=self.proc.stdout.read(w*h*4)
        assert len(buf)==w*h*4,(len(buf),self.proc.poll(),len(data))
        pixels=np.frombuffer(buf,np.uint8).reshape(h,w,4)
        mask=pixels[:,:,3]
        img=pixels[:,:,:3].copy()
        sky=np.broadcast_to((np.arange(h)[:,None,None]/h)*np.array([53,51,41])+np.array([32,51,75]),img.shape)
        img[mask==0]=sky[mask==0]
        return Image.fromarray(img),mask
    def close(self):
        self.proc.stdin.close();self.proc.wait()
def items(i,side,core,zoom=0,k=1,swing=0,opening=.3,scope=True,style='argent_g_',alt=None,t=0):
    q=prism[i][-1]
    if alt is None:alt='_machined_preview' if i in (5,6,7,8,9,12)else '_preview'
    yield Pos(q+alt),1,i if scope else -1
    for item in fingers(i,t,style=style):yield item,2,-1
    for item in tools(i,side,core,zoom,scope):yield item,2,-1
    for item in ferrules(i,int(side>0)+2*int(core>0),k,swing,opening):yield item,3,-1
theme=1
def shot(probe,i,side=0,core=0,zoom=0,k=1,swing=0,opening=.2,A=0,t=0,W=1440,H=810,fov=None,power=False,scope=True,tier=3,style='argent_g_',alt=None):
    global theme
    theme=k
    G=camera(i,A,t,scope=scope)
    if fov is None:fov=hfov(i,A,power)
    objects=list(items(i,side,core,zoom,k,swing,opening,scope,style,alt,t))
    im,mask=probe.show(objects,tier,W,H,fov,G)
    y,x=np.nonzero(mask==3)
    if x.size==0:return im,np.array([0,-1,-1,-1,-1,-1])
    return im,np.array([len(x),x.min(),x.max(),y.min(),y.max(),int(np.hypot(x-W*.5,y-H*.5).min())])
def cross(im):
    x,y=im.width//2,im.height//2
    pen=ImageDraw.Draw(im)
    for dx,dy in ((0,1),(0,-1),(1,0),(-1,0)):
        pen.line((x+dx*6,y+dy*6,x+dx*13,y+dy*13),fill=(222,221,216),width=2)
    pen.ellipse((x-2,y-2,x+2,y+2),fill=(245,100,65))
def proof():
    views=[(0,0,0,0,1),(0,7,6,0,2),(1,8,5,1,2),(3,5,4,0,1),(5,6,5,0,2),(25,8,6,3,1),(35,0,0,3,1),(54,5,4,4,2),(50,8,5,0,1),(26,0,0,1,2),(16,6,4,0,1),(48,0,6,0,2)]
    p=Camera()
    sheet=Image.new('RGB',(1250,1190))
    for j,v in enumerate(views):
        im,m=shot(p,*v,swing=8-j*1.8,opening=(j%4)*.3333,W=2304,H=1296)
        print(prism[v[0]][-1],m)
        x=int(m[1:3].mean());y=min(im.height-185,int(m[3:5].mean()))
        if x<0:continue
        crop=im.crop((x-286,y-185,x+286,y+185)).resize((408,264),Image.Resampling.LANCZOS)
        sx=4+j%3*416;sy=j//3*297
        sheet.paste(crop,(sx,sy))
        ImageDraw.Draw(sheet).text((sx,sy+266),prism[v[0]][-1]+' / prism %d, core %d'%(v[1],v[2]),fill=(212,222,221))
    sheet.save(QA/'TallyZoom.png')
    p.close()
if __name__=='__main__':proof()
