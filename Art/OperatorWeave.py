"""Operator finish maps. Original cloth, foil, vent and engraving detail.
python Art/OperatorWeave.py regenerates one 4096 sheet and six 2048 sheets.
Use --verify to compare the regenerated fields against files on disk.
"""
import sys,struct,hashlib
from pathlib import Path
import numpy as np
from PIL import Image
HERE=Path(__file__).resolve().parent
ROOT=next(p for p in HERE.parents if (p/'Art/WardrobeTiles.py').is_file())
sys.path.insert(0,str(ROOT/'Art'))
sys.dont_write_bytecode=True
import WardrobeTiles as W
import cv2
cv2.setNumThreads(2)
PI2=np.float32(np.pi*2)
def near(x):return (x+.5)%1-.5
def cut(x,r,b=.01):return np.clip((r+b-abs(x))/(2*b),0,1)
def check(q,label):
    side=4096 if label=='Weave' else 2048
    assert q.shape==(side,side,4) and q.dtype==np.uint8
    stats=[]
    for k in range(4):
        a=q[:,:,k].astype('f')
        std=a.std()
        assert std>(1 if k<2 else 6),(label,k,std)
        if k<2:assert abs(a.mean()-127.5)<3,(label,k,a.mean())
        for d in (a,a.T):
            jump=np.mean(abs(d[0]-d[-1]))
            mean=np.mean(abs(d[2::9]-d[1:-1:9][:len(d[2::9])]))
            # Some tiles have a designed join along an axis.
            assert jump/(mean+.03)<6,(label,k,jump/(mean+.03))
        stats.append(round(float(std),1))
    path=HERE/f'T_Op{label}.tga'
    header=struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,side,side,32,40)
    out=header+q[:,:,[2,1,0,3]].tobytes()
    if '--verify' not in sys.argv:path.write_bytes(out)
    else:assert path.read_bytes()==out,path
    print(path.name,side,stats,hashlib.sha256(out).hexdigest()[:16],flush=True)
    if '--proof' in sys.argv:
        save=ROOT/'Saved/Release13/Operators48Proof'
        save.mkdir(parents=True,exist_ok=True)
        # Surface chart in four quadrants. The orientation of the normal XY
        # channels is visible under two opposite grazing lights.
        dx,dy,metal,foil=np.moveaxis(q.astype('f')/255.,2,0)
        light=np.clip(.35+(dx-.5)*.89-(dy-.5)*.78,0,1)
        rgb=np.stack([.13+.76*metal,.3+.54*metal,.5+.34*metal],axis=-1)*light[:,:,None]
        rgb+=np.array([.89,.48,.17],dtype='f')*(foil*.51)[:,:,None]
        Image.fromarray((np.clip(rgb,0,1)**.63*255).astype('u1')).resize((1024,1024),Image.Resampling.LANCZOS).save(save/f'{label}.png')

def metal():
    # An interlocking forged titanium microplate. Each cell contains two
    # anti-slip cuts, one socket, a vent and a directionally polished boss.
    n=4096
    h=np.zeros((n,n),'f')
    wear=np.zeros_like(h)
    gloss=np.zeros_like(h)
    rng=np.random.default_rng(410251)
    # Work by strips to avoid retaining several full-size float planes.
    x=(np.arange(n,dtype='f')[None,:]+.5)/n
    for start in range(0,n,256):
        y=(np.arange(start,start+256,dtype='f')[:,None]+.5)/n
        iy=slice(start,start+256)
        # 16 offset rows of inset lozenges, crossing fine twill underneath.
        v=near(16*y+.21)
        u=near(16*x+.37+.5*np.floor(16*y+.71))
        edge=np.maximum(np.maximum(abs(u),abs(v)),(abs(u)+abs(v)+.155)*.5)
        plate=cut(edge,.468,.013)
        trim=cut(edge-.403,.008,.006)
        slot=cut(near(7*u+2*v),.08,.03)*cut(u-.147,.121)*cut(v+.197,.047)
        groove=cut(v-.214,.01,.008)*cut(u+.044,.238)
        pivot=np.sqrt((u+.244)**2+(v+.196)**2)
        ring=cut(pivot-.09,.012,.008)
        bolt=cut(pivot,.043,.007)
        lit=cut(pivot-.067,.008,.006)
        vent=cut(near(19*(u+.45*v)),.164,.06)*cut(v-.017,.055,.008)*cut(u,.295)
        a=PI2*184*(x+y)
        b=PI2*184*(x-y)
        twill=np.cos(a)*np.sin(b)*.33+np.sin(2*a+b)*.14
        cutwork=.38*trim+.7*slot+.94*ring+.4*groove+.86*vent
        h[iy]=twill*(.52-.42*plate)+.13*plate-.47*cutwork+.092*bolt+.094*lit
        wear[iy]=np.clip(.55*cutwork+.28*(1-plate)+.28*lit,0,1)
        gloss[iy]=plate*.11-.7*cutwork+bolt*.67+.12*twill
    # Applied brush streaks and short compass scratches across several cells.
    milling=rng.standard_normal((n,n),dtype=np.float32)
    milling=cv2.GaussianBlur(np.pad(milling,35,mode='wrap'),(0,0),8.,sigmaY=.58)[35:-35,35:-35]
    h+=milling*.48
    gloss+=milling*.87
    for _ in range(430):
        i,j=rng.integers(0,n,2)
        heading=rng.uniform(-.81,.72)
        length=rng.integers(7,104)
        depth=rng.uniform(.3,.87)
        a,b=np.mgrid[-length:length+1,-4:5]
        kt=(a*np.cos(heading)+b*np.sin(heading)).round().astype(int)
        jt=(a*np.sin(heading)-b*np.cos(heading)).round().astype(int)
        uv=((i+kt)%n,(j+jt)%n)
        val=np.maximum(0,1-(a/length)**2)*depth*np.maximum(0,1-(b/rng.uniform(1,4))**2)
        h[uv]-=.58*val
        wear[uv]=np.maximum(wear[uv],val)
    out=np.zeros((n,n,4),'u1')
    for k in (0,1):
        deriv=.79*(np.roll(h,1,1-k)-np.roll(h,-1,1-k))+.21*(np.roll(h,4,1-k)-np.roll(h,-4,1-k))
        out[:,:,k]=np.clip(np.rint(127.5+212*deriv),5,250)
    out[:,:,2]=np.clip(np.rint(117.5+147*gloss),12,244)
    out[:,:,3]=np.clip(np.rint(215*wear),0,255)
    return out

def dye(i,style):
    # Evaluate all six analytic designs at their native production resolution.
    # New details occur below the original 1K texture's Nyquist limit.
    W.S=2048
    W.Y,W.X=(np.mgrid[:W.S,:W.S].astype('float32')+.5)/W.S
    x,y=W.X,W.Y
    p,f,h=style()
    p=np.clip(p,0,1)
    f=np.clip(f,0,1)
    # Individual grain profiles follow ridges, horizontal thread or glaze.
    dx=np.roll(h,2,0)-np.roll(h,-2,0)
    dy=np.roll(h,2,1)-np.roll(h,-2,1)
    weave=(np.cos(PI2*320*(x+y))*.68+np.sin(PI2*320*(x-y))*.32)
    stipple=W.noise(705+i,611)
    if i==0:surface=.6*np.cos(PI2*(352*x+5*h))+.35*stipple
    elif i==1:surface=np.sin(PI2*(256*y+3*p))*.83+.21*stipple
    elif i==2:surface=.29*stipple+.75*weave
    elif i==3:surface=weave+.21*np.sin(PI2*480*x)
    elif i==4:surface=.42*stipple+.29*np.cos(PI2*(60*x-80*y+2*h))
    else:surface=.83*np.sin(PI2*(408*x+204*y))+.28*stipple
    f=np.clip(f+(.28*np.minimum(1,np.abs(dx)+np.abs(dy))+.009*surface)*(.79-f),0,1)
    p=np.clip(p+.018*surface*(1-f),0,1)
    h=W.blur(h,2.1)+(.023*W.noise(170,195)+.026*surface)*(1-f*.78)
    a,b=[(np.roll(h,1,axis=axis)-np.roll(h,-1,axis=axis))*1.48 for axis in (1,0)]
    rgba=np.stack((np.clip(a,-.84,.84)*.5+.5,np.clip(b,-.84,.84)*.5+.5,p,f),axis=-1)
    return np.rint(rgba*255).astype('uint8')
if __name__=='__main__':
    check(metal(),'Weave')
    for i,(label,fn) in enumerate(zip(W.TILE,(W.scales,W.meridian,W.topography,W.brocade,W.porcelain,W.speed))):
        check(dye(i,fn),label)
    print('OperatorWeave PASS | 1x4096 + 6x2048 tangent/pigment/foil')
