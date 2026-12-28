"""Compare actual exported silhouette masks in horizontal 94-degree first-person perspective."""
import sys,os
sys.dont_write_bytecode=True
for k in ('OMP_NUM_THREADS','OPENBLAS_NUM_THREADS','MKL_NUM_THREADS'):os.environ[k]='1'
from RailheadQA import *
from PIL import Image,ImageDraw
import numpy as np
from functools import lru_cache
@lru_cache(None)
def geometry(i,part,far):
    return np.asarray([row[1] for row in read(filename(i,part,far))])
def rz(v,a):
    return v@np.array([[cos(a),sin(a),0],[-sin(a),cos(a),0],[0,0,1]])
def mask(i,far,distance,angle,phase,kind):
    model=geometry(i,kind,far)
    if not far and kind=='car':model=np.concatenate([model,rz(geometry(i,'rotor',False),phase)+[0,0,310]])
    q=rz(model,angle)
    x,y,z=np.moveaxis(q,-1,0)
    eye=166
    z=z+(1310 if kind=='car'else 126)-eye
    x=distance-x
    assert x.min()>0
    pitch=np.arctan(((1530 if kind=='car'else 573)-eye)/distance)
    d=x*cos(pitch)+z*sin(pitch)
    f=960/np.tan(radians(47))
    u=160-y*f/d
    v=160-(z*cos(pitch)-x*sin(pitch))*f/d
    image=Image.new('L',(320,320));draw=ImageDraw.Draw(image)
    points=np.stack([u,v],axis=2).round().reshape(-1,6).astype(int)
    assert points.min()>0 and points.max()<319
    for face in points.tolist():draw.polygon(face,255)
    return np.asarray(image)>0
def test(kind):
    canvas=Image.new('RGB',(1280,960),'#142133')
    for i in range(4):
        results=[]
        for k in range(48):
            angle=k*tau/12
            phase=k*tau/17
            d=(sqrt(5890**2-1144**2),sqrt(6520**2-1144**2),5100,7500)[k//12]if kind=='car'else(4780,5530,4300,6750)[k//12]
            a,b=[mask(i,far,d,angle,phase,kind) for far in (False,True)]
            j=(a&b).sum()/(a|b).sum()
            results.append(j)
            if k in (1,12,26):
                q=np.zeros((320,320,3),dtype=np.uint8)
                q[a&b]=(193,214,229)
                q[a&~b]=(252,130,45)
                q[~a&b]=(78,231,171)
                canvas.paste(Image.fromarray(q),(320*i,(k//12)*320))

        assert min(results)>(.8 if kind=='car'else .88)
        print(names[i],'overlap min/avg',round(min(results),4),round(sum(results)/len(results),4))
    canvas.save(HERE/('RailheadLOD_'+kind+'.png'))
if __name__=='__main__':test('car');test('beacon')

