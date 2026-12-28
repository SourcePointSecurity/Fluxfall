
from AfterimageMotion import *
import sys
ROOT=next(p for p in HERE.parents if (p/'Content/Models/hand_trigger.tri').exists())
sys.path.insert(0,str(ROOT/'Art'))
from HighlineReview import Sheet,write_png
def models_at(i,m,t):
    for j,tr in enumerate(world(sample(i,m,t))):
        if m==0 and j>=11:break
        yield key(i,j),tr
    if not m:yield roster[i].lower()+'_stand',(A,I)
def figure(i,m,t):
    palette={k:tuple(bytes.fromhex(v)) for k,v in colors(i).items()}
    for name,tr in models_at(i,m,t):
        for tag,mat,points,faces in models[name]:
            vs=[apply(tr,p)for p in points]
            for f in faces:
                for k in range(1,len(f)-1):
                    yield palette[mat],vs[f[0]],vs[f[k]],vs[f[k+1]]
if __name__=='__main__':
    build()
    h=Sheet(3,2,379,437)
    for i in range(2):
        for j,(m,t) in enumerate([(0,.32),(1,.52),(2,.40)]):
            h.view(i*3+j,figure(i,m,t),(-1,.28,-.13) if m==0 else ((-.36,.95,-.11) if m==1 else (-.59,.93,-.24)),origin=((0,0,-4) if not m else (8,0,96)),scale=2.79 if not m else 1.88)
    write_png(HERE/'AfterimageStudy.png',h.width,h.height,h.pixels)

