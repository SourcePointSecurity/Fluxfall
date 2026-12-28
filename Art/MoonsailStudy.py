"""Approximate game projection. No Unreal or GPU process is needed."""
import sys
sys.dont_write_bytecode=True
from MoonsailPoses import *
from PIL import Image,ImageDraw,ImageFont
def paint(c,lamps,j,meta):
    cue=np.all(c==[255,53,92],axis=1)
    lamp=np.all(c==[255,240,255],axis=1)
    v=c.astype(float)
    v[lamp]=[252,165,89]
    active=light(j)
    if active>=0:
        amp=lamps[active]
        hot=meta[2]==active and meta[3]>0
        body=active==0
        main=np.array([255,196,112] if body else ([255,237,159] if hot else [255,119,60]))
        v[cue]=np.clip(main*min(1,amp**.47)+54*max(0,amp-1),0,255)
    return v,cue|lamp
def draw(t,yaw=0,w=614,h=490,low=False,dist=1190):
    meta,lamps,pose,ports=poses()[t]
    sun=np.array([.56,-.59,.88]);a=radians(yaw)
    side=[-cos(a),-sin(a),0];right=[sin(a),-cos(a),0]
    cam=np.array([cos(a)*dist,sin(a)*dist,166])
    px=h*dist/665
    sky=np.linspace([29,42,71],[116,138,169],h).astype('uint8')
    ground=round(h*.867)
    sky[ground:]=np.linspace([42,51,65],[79,97,107],h-ground)
    im=Image.fromarray(np.repeat(sky[:,None,:],w,axis=1))
    d=ImageDraw.Draw(im)
    d.ellipse((w*.31,h*.81,w*.69,h*.9),fill=(29,35,52))
    tris=[]
    for j,q,c in fig(t,low):
        xyz=q-cam;z=xyz@side
        screen=np.stack([w/2+xyz@right*px/z,h*.588-xyz[:,:,2]*px/z],axis=-1)
        n=np.cross(q[:,1]-q[:,0],q[:,2]-q[:,0])
        n/=np.maximum(np.linalg.norm(n,axis=-1)[:,None],1e-8)
        colors,glow=paint(c,lamps,j,meta)
        shade=np.clip(.68+.51*(n@sun),.42,1.24)
        shade[glow]=1.1
        colors=np.clip(colors*shade[:,None],0,255).astype('uint8')
        ids=np.nonzero(np.sum(n*xyz[:,0,:],axis=1)<0)[0]
        tris.extend((z[k].mean(),screen[k],colors[k])for k in ids)
    tris.sort(reverse=True,key=lambda tri:tri[0])
    for _,poly,c in tris:d.polygon(poly.flatten().tolist(),tuple(c))
    return im
def sheet(path,tiles,w,h,cols):
    d=Image.new('RGB',(cols*(w+2),((len(tiles)+cols-1)//cols)*(h+2)))
    for j,(t,a,l) in enumerate(tiles):d.paste(draw(t,a,w,h,l),((w+2)*(j%cols),(h+2)*(j//cols)))
    d.save(path)
if __name__=='__main__':
    seq=[(18,0),(96,0),(124,46),(201,0),(216,-20),(390,0),(403,70),(569,0),(582,6),(662,-18),(717,0),(836,20)]
    sheet(ART/'MoonsailStudy.png',[(t,a,False)for t,a in seq],550,417,3)
    sheet(ART/'MoonsailDistance.png',[(t,a,l)for t,a in seq[1::2]for l in (False,True)],244,189,4)
