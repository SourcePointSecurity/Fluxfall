"""Orthographic review and silhouette checks for Highcourt armor.
See HighcourtArt.md for the distinction between a projection test and
a rendered Unreal trial. Run --hosts to inspect the original frames.
"""
import sys
sys.dont_write_bytecode=True
from HighcourtHost import *
import cv2
cv2.setNumThreads(2)
def unit(x):
    return x/np.linalg.norm(x)
def norm(x):
    return x/np.maximum(1e-11,np.linalg.norm(x,axis=-1,keepdims=True))
def align(vertices,theta,phi):
    d=M(phi,theta)
    # The camera looks toward -X. Each view retains world up.
    return np.asarray(vertices)@d[:,[1,2,0]]*np.array([-1.,-1.,1.])
def reference(t,step):
    for i,h in enumerate(chassis(t,step)):
        c,v=world(h)
        if np.linalg.det(h.rot)<0:v=v[:,[0,2,1]]
        colors=c.copy()
        colors[(c[:,0]==255)&(c[:,1]==53)]=(255,67,54)
        colors[(c[:,0]==255)&(c[:,1]==240)]=(255,222,167)
        yield colors,v,np.full(len(c),i+1,'i'),((c[:,0]==255)&(c[:,1]>=53)).astype('f')
def objectview(geometry,width,height,theta=0.,phi=0.,margin=.055,stats=False,fit=None):
    colors,verts,parts,beacons=(np.concatenate(a) for a in zip(*geometry))
    points=align(verts,theta,phi)
    # Reflection in the viewing plane reverses both horizontal axes,
    # retaining a positive signed area for the fronts.
    normal=norm(np.cross(points[:,1]-points[:,0],points[:,2]-points[:,0]))
    front=normal[:,2]>1e-5
    if fit is None:
        big=points.reshape(-1,3)[:,:2]
        low,high=big.min(0),big.max(0)
        scale=(1-2*margin)*np.min([width,height]/(high-low))
        center=(low+high)*.5
    else:center,scale=fit
    points[:,:,:2]=(points[:,:,:2]-center)*scale+(width/2,height/2)
    points[:,:,2]*=scale
    if '--numpy' not in sys.argv:
        from HighcourtRaster import draw
        depth,tag=draw(points,width,height)
    else:
        pm=points[:,:,:2]
        lo=pm.min(1).clip(min=0).astype('i')
        hi=np.ceil(pm.max(1)).clip(max=[width-1,height-1]).astype('i')
        dx=hi[:,0]-lo[:,0]+1
        dy=hi[:,1]-lo[:,1]+1
        index=np.flatnonzero((dx>0)&(dy>0)&front)
        budget=np.cumsum((dx[index]*dy[index]).astype('i8'))
        limit=np.searchsorted(budget,np.arange(0,budget[-1]+700001,700000))
        depth=np.full(width*height,-1e8,'f')
        tag=np.full(width*height,-1,'i')
        for m,n in zip(limit,limit[1:]):
            if m==n:continue
            keep=index[m:n]
            area=dx[keep]*dy[keep]
            rows=area.cumsum()
            slots=np.repeat(keep,area)
            q=np.arange(len(slots))-np.repeat(rows-area,area)
            xi=lo[slots,0]+q%dx[slots]
            yi=lo[slots,1]+q//dx[slots]
            p=points[slots,0]
            a,b=points[slots,1]-p,points[slots,2]-p
            x,y=xi-p[:,0]+.5,yi-p[:,1]+.5
            inv=1./(a[:,0]*b[:,1]-a[:,1]*b[:,0])
            u=(x*b[:,1]-y*b[:,0])*inv
            v=(y*a[:,0]-x*a[:,1])*inv
            inside=(u>=0)&(v>=0)&(u+v<=1)
            key=(xi+yi*width)[inside]
            z=(p[:,2]+u*a[:,2]+v*b[:,2])[inside].astype('f')
            np.maximum.at(depth,key,z)
            win=z==depth[key]
            tag[key[win]]=slots[inside][win]
    ids=tag.reshape(height,width)
    which=np.where(ids<0,0,parts[ids])
    if stats:return which,(center,scale)
    # Directional studio key, cool edge light and short depth contact.
    def lit(direction):return np.maximum(0,normal@unit(np.array(direction)))[:,None]
    base=np.power(colors.astype('f')/255.,2.2)
    key=lit((-.41,-.72,.63))
    fill=lit((.81,.02,.56))
    rim=lit((.53,-.62,-.53))
    cut=lit((-.37,-.88,-.09))
    side=lit((-.68,-.47,.83))
    spec=.61*lit((-.20,-.36,.78))**48+.23*lit((.54,-.14,.71))**37
    light=.36+.73*key+.32*fill+.54*rim+.17*side
    diffuse=base*light+spec*(.21+.31*base)+np.array([.093,.143,.19])*(rim+.27*cut+.19*fill)
    rgb=diffuse+beacons[:,None]*(base*1.93+.073)
    depth=depth.reshape(height,width)
    ao=np.zeros((height,width),'f')
    for s in (3,9,23):
        peak=cv2.dilate(depth,np.ones((s,s),'u1'))-depth
        ao+=np.clip(peak/(s*1.8),0,1)*np.exp(-peak/(s*4))
    shaded=rgb[ids]*np.exp(-.29*ao[:,:,None])
    fg=(ids>=0)
    glow=np.where(fg[:,:,None],beacons[ids,None]*base[ids],0.)
    shaded+=cv2.GaussianBlur(glow,(0,0),4)*.13
    shaded=np.power(np.clip(shaded,0.,1.),1/2.2)*255
    y,x=np.mgrid[0:height,0:width]
    vignette=np.exp(-(((x/width-.5)*1.85)**2+((y/height-.5)*1.73)**2))
    bg=np.array((15,22,34))+vignette[:,:,None]*np.array([24,28,32])
    out=np.where(fg[:,:,None],shaded,bg)
    return np.clip(out,0,255).astype('u1')
def sheet(items,k,filename,width=402,height=408,az=(0,),step=0,view=None):
    page=np.zeros((height*((len(items)+k-1)//k),width*k,3),'u1')
    for idx,t in enumerate(items):
        y,x=height*(idx//k),width*(idx%k)
        a=az[idx%len(az)]
        name,data=(str(t),reference(t,step)) if view is None else view(t,idx)
        # Sample above the review resolution to retain narrow insets.
        img=objectview(data,width*2,(height-31)*2,a,3)
        win=page[y:y+height,x:x+width]
        win[:height-31]=cv2.resize(img,(width,height-31),interpolation=cv2.INTER_AREA)
        win[height-31:]=(16,22,31)
        cv2.putText(win,name,(12,height-10),cv2.FONT_HERSHEY_DUPLEX,.56,(224,222,198),1,cv2.LINE_AA)
    PROOF.mkdir(exist_ok=True,parents=True)
    cv2.imwrite(str(PROOF/(filename+'.png')),page[:,:,::-1])
    print('Wrote',filename,width*k,page.shape[0],flush=True)
if __name__=='__main__' and '--hosts' in sys.argv:
    sheet(FAMILIES,6,'Bodies',width=343,height=351)
    sheet(FAMILIES,6,'Angles',width=343,height=351,az=(-56,))

from HighcourtRoster import look,NAMES,KINDS,file
@lru_cache(96)
def overlay(i):
    info=look(i)
    ink=[tuple(bytes.fromhex(info['colors'][c])) for c in ('light','eye')]
    data=[]
    for j,piece in enumerate(info['parts']):
        src=np.loadtxt(OUT/file(i,j))
        color=src[:,:3].astype('u1')
        v=src[:,3:].reshape(-1,3,3)[:,[0,2,1]]
        lamp=(color==ink[0]).all(1)|(color==ink[1]).all(1)
        data.append((color,v,piece,lamp.astype('f')))
    return data
def plates(i,step=0,native=None,fold=0):
    chassis_=mounts(KINDS[i],step)
    cache=[]
    for j,(color,v,piece,lamp) in enumerate(overlay(i)):
        parent=piece['parent']
        a,m=chassis_[piece['socket']] if parent<0 else cache[parent]
        if native is not None:
            values=native[j]
            angle=values[:3]
            shift=values[3:]
        else:
            values=np.zeros(6)
            weights=[0,(0,.35,.97,.2,0,1,.35,.82,0)[step],int(step==3),int(step in (4,8)),
                int(step in (5,7)),.5*int(step>3),float(bool(fold&piece['guard']))]
            for w,q in zip(weights,piece['keys']):values+=w*np.asarray(q)
            angle=values[:3]
            shift=values[3:]+piece['at']
        p=a+m@shift
        b=m@M(*angle)
        cache.append((p,b))
        q=v@b.T+p
        if np.linalg.det(b)<0:q=q[:,[0,2,1]]
        yield color,q,np.full(len(v),101+j,'i'),lamp
def ensemble(i,step=0,native=None,fold=0):
    yield from reference(KINDS[i],step)
    yield from plates(i,step,native,fold)
def exhibition(items,k,size,az,steps,filename):
    def frame(i,x):
        step=steps[x%len(steps)]
        return f'{i:02}  {NAMES[i]}',ensemble(i,step)
    sheet(items,k,filename,width=size,height=size+30,az=az,view=frame)
if __name__=='__main__' and '--hosts' not in sys.argv:
    ids=[int(s) for s in sys.argv[1:] if s.isdigit()]
    if '--solo' in sys.argv:
        for i in ids:
            exhibition([i]*4,2,571,(0,-36,67,143),(0,2,4,0),f'Trial{i:02d}')
    elif '--group' in sys.argv:
        exhibition(ids,3,483,(-8,),(0,),f'Group{ids[0]:02}')
    elif '--all' in sys.argv:
        for g in (0,12,24):exhibition(range(g,g+12),4,437,(-13,),(0,),f'Grid{g:02}')
