"""CPU z-buffer for quick comparison in camera space. Reads real triangle files.
This is an optical and occlusion test without the engine HUD or post effects.
"""
import sys,math,struct,zlib
from pathlib import Path
sys.dont_write_bytecode=True
from OculusProbe import np
from OculusData import *
def rotation(p,y,r):
    sp,sy,sr=np.sin(np.deg2rad((p,y,r)))
    cp,cy,cr=np.cos(np.deg2rad((p,y,r)))
    return np.array(((cp*cy,cp*sy,sp),(sr*sp*cy-cr*sy,sr*sp*sy+cr*cy,-sr*cp),(-(cr*sp*cy+sr*sy),sr*cy-cr*sp*sy,cr*cp)))
def read(key):
    a=np.fromstring(asset(key).read_bytes(),sep=' ').reshape(-1,12)
    t=a[:,3:].reshape(-1,3,3)
    from OculusTrim import omit
    keep=~omit(key,t)
    return t[keep],a[keep,:3]
def emit(t,c):
    # Consistent ambient key along the top right of each receiver.
    n=np.cross(t[:,2]-t[:,0],t[:,1]-t[:,0])
    n/=np.maximum(np.linalg.norm(n,axis=1)[:,None],1.e-11)
    key=np.clip(n@[-.51,-.42,.76],0,1)
    rim=np.clip(n@[.19,.62,.76],0,1)
    glint=np.clip(n@[-.739,.399,.544],0,1)**28
    glaze=np.clip(n@[-.62,-.25,-.72],0,1)**18
    a=(c[:,0]==255)|(c[:,1]>212)&(c[:,2]>200)&(c[:,0]<170)
    color=((c/255.)**2.20)*(.31+1.18*key+.81*rim+2.5*a)[:,None]+glint[:,None]*.35+glaze[:,None]*.18
    return np.uint32(np.minimum(255,color**.455*255.))
def draw(screen,t,c,f):
    h,w=screen.shape
    norm=np.cross(t[:,2]-t[:,0],t[:,1]-t[:,0])
    # Winding in the .tri files is Unreal's. Ignore the back faces.
    keep=((norm*t[:,0]).sum(1)<0)&(t[:,:,0].min(1)>8)
    t=t[keep];c=c[keep]
    y=t[:,:,1]/t[:,:,0]*f+w*.5-.5
    z=-t[:,:,2]/t[:,:,0]*f+h*.5-.5
    x=1./t[:,:,0]
    lo=np.maximum(0,np.int32(np.ceil(y.min(1))))
    hi=np.minimum(w-1,np.int32(np.floor(y.max(1))))
    bot=np.maximum(0,np.int32(np.ceil(z.min(1))))
    top=np.minimum(h-1,np.int32(np.floor(z.max(1))))
    a=(y[:,1]-y[:,0])*(z[:,2]-z[:,0])-(y[:,2]-y[:,0])*(z[:,1]-z[:,0])
    ncols=hi-lo+1
    counts=ncols.clip(0)*(top-bot+1).clip(0)*(abs(a)>1.e-9)
    rgb=emit(t,c)
    rgb=np.uint64((rgb[:,0]<<16)+(rgb[:,1]<<8)+rgb[:,2])
    valid=np.flatnonzero(counts>0)
    # Batch spans to stay within a small CPU footprint.
    stop=counts[valid].cumsum()
    k=0
    while k<len(valid):
        k2=stop.searchsorted(stop[k]+57000)
        cells=valid[k:k2];k=k2
        each=counts[cells];ii=np.repeat(cells,each)
        off=np.arange(len(ii))-np.repeat(each.cumsum()-each,each)
        px=lo[ii]+off%ncols[ii];py=bot[ii]+off//ncols[ii]
        u=px-y[ii,0];v=py-z[ii,0]
        b=(u*(z[ii,2]-z[ii,0])-v*(y[ii,2]-y[ii,0]))/a[ii]
        d=(v*(y[ii,1]-y[ii,0])-u*(z[ii,1]-z[ii,0]))/a[ii]
        hits=(b>=0)&(d>=0)&(b+d<=1)
        inv=(1-b-d)*x[ii,0]+b*x[ii,1]+d*x[ii,2]
        packed=np.uint64((inv[hits]*1.e10).clip(1))<<24
        np.maximum.at(screen,(py[hits],px[hits]),packed|rgb[ii[hits]])
def view(index,part,mode,w,h):
    screen=np.zeros((h,w),dtype=np.uint64)
    a=hip(index)if mode==0 else aimed(index)
    q=rotation(0,-4 if mode==0 else 0,0)
    zoom=(1,1,(1.25,1.45,1.65)[rows[index][5]])[mode]
    f=.5*w*zoom/math.tan(math.radians(47. if mode==0 else fov(index)*.5))
    for key,p,scale in source(index,part):
        t,c=read(key)
        draw(screen,(t*scale+p)@q+a,c,f)
        if index==35:
            # Reflection requires the reverse triangle winding.
            b=(t[:,::-1,:]*scale+p)*[1,-1,1]
            draw(screen,b@rotation(0,4,0)+[38,-16,-16] if mode==0 else b@rotation(-2,5,-14)+[36,-18,-16.5],c,f)
    rgb=np.uint8((screen[:,:,None]>>np.uint64([16,8,0]))&255)
    # Inspection screen behind the real open frame, with an offset witness ruler.
    py,px=np.indices((h,w))
    u=(px+.5-w*.5)/f;v=(py+.5-h*.5)/f
    bg=(np.array([139,182,201])*(.98-v[:,:,None]*.53)).clip(0,255)
    bg[v>.064]=[92,111,119]
    bg[v>.15]=[109,116,116]
    bg[abs((u+.039)%.112-.051)<.006]=[66,94,108]
    bg[(abs(v+.072)<.006)&(abs(u)>.026)]=[178,141,92]
    r=np.hypot(u,v)
    bg[r<.027]=[39,54,68];bg[r<.021]=[238,213,166]
    bg[r<.012]=[142,65,40];bg[r<.0063]=[247,177,96]
    rgb[screen==0]=bg[screen==0]
    if mode:
        assert screen[h//2,w//2]==0,(index,part,'obstructed axis')
        core=radial(index,part)
        assert (screen[r<core*.995]==0).all(),(index,part,'intrusion')
    return rgb
def save(path,rgb):
    def chunk(tag,b):
        return struct.pack('>I',len(b))+tag+b+struct.pack('>I',zlib.crc32(tag+b))
    h,w,_=rgb.shape
    path.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',w,h,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(b''.join(b'\0'+row.tobytes()for row in rgb),3))+chunk(b'IEND',b''))
def sheet(path,samples,modes,w,h):
    canvas=np.zeros(((h+4)*len(samples)-4,(w+4)*len(modes)-4,3),np.uint8)
    for r,(index,part) in enumerate(samples):
        for c,mode in enumerate(modes):
            x=c*(w+4);y=r*(h+4)
            canvas[y:y+h,x:x+w]=view(index,part,mode,w,h)
    save(path,canvas)
    print('saved',path)
if __name__=='__main__':
    sheet(art/'OculusStudy.png',[(1,0),(0,0),(5,0),(48,0)],[0,1,2],512,288)
    if '--extended'in sys.argv:
        sheet(art/'OculusPrism.png',[(35,0),(13,1),(25,2),(37,3),(26,4)],[0,1,2],512,288)
        sheet(art/'OculusClose.png',[(1,0),(0,0),(5,0)],[2],1280,512)

