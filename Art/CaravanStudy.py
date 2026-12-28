"""Low-cost projection studies from the exported triangle streams."""
import sys
sys.dont_write_bytecode=True
from CaravanPoses import *
from PIL import Image,ImageDraw,ImageFont
def draw(i,t,angle=0,w=370,h=350,far=False,real=False,night=False):
    v=poses()[i,t][0];sun=np.array([.7,-.38,.85])
    a=np.radians(angle)
    side=[-cos(a),-sin(a),0];right=[sin(a),-cos(a),0]
    cam=np.array([cos(a)*550,sin(a)*550,170])
    sky=np.linspace([89,115,134],[214,196,163],h).astype('uint8')
    sky[round(h*.55):]=np.array([74,79,88])
    if real:
        scale=(1.1,1.,.98)[i];eye=(166-(85 if i==1 else 0))/scale
        cam=np.array([cos(a)*2000/scale,sin(a)*2000/scale,eye])
        px=1920/(2*math.tan(math.radians(47)))
        sky=np.linspace([64,87,133],[128,166,201],h).astype('uint8')
        sky[round(h*.67):]=np.array([98,86,84])
        if night:sky=(sky*.27).astype('uint8')
    im=Image.fromarray(np.repeat(sky[:,None,:],w,axis=1))
    d=ImageDraw.Draw(im)
    tris=[]
    for j,q,c in fig(i,t,far):
        xyz=q-cam
        z=xyz@side
        screen=np.stack([w/2+xyz@right*h*2/z,h/2-xyz[:,:,2]*h*2/z-h*.234],axis=-1)
        if real:
            screen=np.stack([w/2+xyz@right*px/z,h/2-xyz[:,:,2]*px/z+(103-eye)*px*scale/2000],axis=-1)
        n=np.cross(q[:,1]-q[:,0],q[:,2]-q[:,0])
        n=n/np.maximum(np.linalg.norm(n,axis=-1)[:,None],1e-8)
        colors,glow=tint(i,j,v,c)
        shade=np.clip(.61+.55*(n@sun),.4,1.28)
        if night:shade*=.57
        shade[glow]=1.06
        colors=np.clip(colors*shade[:,None],0,255).astype('uint8')
        ids=np.nonzero(np.sum(n*xyz[:,0,:],axis=1)<0)[0]
        tris.extend((z[k].mean(),screen[k],colors[k])for k in ids)
    tris.sort(reverse=True,key=lambda tri:tri[0])
    for _,poly,c in tris:d.polygon(poly.flatten().tolist(),tuple(c))
    return im
def study():
    rows,columns=3,5
    d=Image.new('RGB',(columns*372,rows*352))
    for i in range(rows):
        for j,t in enumerate(marks(i)):
            d.paste(draw(i,t,[0,49,0,-14,0][j]),(372*j,352*i))
    d.save(ART/'CaravanStudy.png')
def transition():
    # 1:1 at a horizontal 94-degree FOV and 1920 physical pixels, distance
    # 2000cm where the active LOD depends on approach or retreat.
    tile=136
    sheet=Image.new('RGB',(8*tile,3*tile))
    for i in range(3):
        for k in range(8):
            tileimg=draw(i,marks(i)[2 if (k//2)%2 else 0],0,tile-2,tile-2,bool(k%2),True,k>=4)
            sheet.paste(tileimg,(k*tile,i*tile))
    sheet.save(ART/'CaravanRange.png')
if __name__=='__main__':study();transition()
