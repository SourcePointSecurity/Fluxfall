"""Local contrast study. A synthetic sensitivity sweep, not an Unreal screenshot."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from WitnessSight import *
from WitnessRead import write_png
def push(v):
    return np.where(v<=.0031308,v*12.92,1.055*np.power(np.maximum(v,0),1/2.4)-.055)
def halo(x):
    y=x.copy()
    for _ in range(3):
        for axis in (0,1):y=(np.roll(y,1,axis=axis)+np.roll(y,-1,axis=axis)+y*2)/4
    return y
def render(i,old,dist,f,size):
    low=dist>2050
    geo=list(pose(i,f,low,old))
    q=np.concatenate([t for j,c,t in geo])
    colors=np.concatenate([c for j,c,t in geo])
    ids=np.concatenate([np.full(len(c),j)for j,c,t in geo])
    caster=tree(q)
    norms=np.cross(q[:,1]-q[:,0],q[:,2]-q[:,0])
    norms/=np.linalg.norm(norms,axis=1)[:,None]
    albedo=(colors/255)**2.2
    emit=np.zeros_like(albedo)
    stat=(colors==[255,240,255]).all(axis=1)
    dyn=(colors==[255,53,92]).all(axis=1)
    iris,tool=lights(i,f,old)
    emit[stat]=BASE[i]*1.28
    emit[dyn]=tool
    emit[dyn&np.isin(ids,[2,3])]=iris
    albedo[colors[:,0]==255]=0
    scene=(.26+.8*abs(norms@np.array([.59,-.37,.705])))[:,None]*albedo
    a=radians(15)
    eye=(dist*cos(a),dist*sin(a),166-channels(i,f)[3])
    forward=unit(sub((20,0,164),eye));right=unit(cross(forward,Z));up=cross(right,forward)
    focal=640/np.tan(radians(47))
    subpixel=3
    n=size*subpixel
    grid=np.arange(n)+.5-n/2
    rays=np.array(forward)*focal*subpixel+np.array(right)*grid[None,:,None]-np.array(up)*grid[:,None,None]
    origin=Vector(eye)
    indices=np.array([caster.ray_cast(origin,Vector(v))[2] for v in rays.reshape((-1,3))],dtype=object)
    back=indices==None
    indices[back]=0
    indices=indices.astype(int)
    def preview(sun):
        light=(scene*sun+emit)[indices]
        light[back]=[.17*sun,.25*sun,.33*sun]
        image=light.reshape((size,subpixel,size,subpixel,3)).mean(axis=(1,3))
        bloom=.18*halo(np.maximum(0,image-.7))
        light=image+bloom
        return push(light/(.82+light))
    return [preview(.19),preview(2.7)]
for d in [840,2310]:
    size=60 if d<1000 else 30
    display=np.zeros((4*size,7*size,3))
    for i in range(7):
        for old in (True,False):
            for s,rgb in enumerate(render(i,old,d,15,size)):
                j=2*s+int(not old)
                display[j*size:(j+1)*size,i*size:(i+1)*size]=rgb
    scale=3 if d<1000 else 6
    sheet=np.repeat(np.repeat(display,scale,axis=0),scale,axis=1)
    write_png(ART/f'Witness{d}.png',sheet.shape[1],sheet.shape[0],(255*sheet).astype('uint8').tobytes())
    vals=[]
    for row in range(4):
        c=[]
        for i in range(7):
            r=13 if d<1000 else 5
            x,y=size*i+size//2,size*row+size//2
            patch=display[y-r:y+r,x-r:x+r]@np.array([.2126,.7152,.0722])
            c.append(np.percentile(patch,90)-np.percentile(patch,10))
        print(d,row,'90-10 delta',np.round(c,3),'mean',round(np.mean(c),3))
        vals.append(min(c))
    assert min(vals[1::2])>.24
