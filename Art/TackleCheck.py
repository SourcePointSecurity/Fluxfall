"""Offline check of the melee forge, all portraits and the camera-relative sweep."""
import re
from PIL import Image
import numpy as np
from scipy.spatial import ConvexHull
import TackleForge as tf
from TackleMotion import swing,sleeve,sockets,cpp

def hull(key):
    xyz=np.array([p for _,_,vs,_ in tf.library[key] for p in vs])
    return xyz[ConvexHull(xyz).vertices]
def main():
    colors=re.findall(r'0x([a-f\d]{6})',cpp)
    assert colors==' '.join(tf.FINISH).split(),colors
    images=set()
    for j in range(144):
        pic=Image.open(tf.CARDS/('Tackle%02d.png'%j))
        assert pic.mode=='RGBA' and pic.size==(720,360)
        images.add(hash(pic.tobytes()))
        x,y,a,b=pic.split()[-1].getbbox()
        size=max((a-x)/720,(b-y)/360)
        assert .84<size<.91 and x>6 and y>6 and a<714 and b<354,(j,size,x,y,a,b)
    assert len(images)==144
    minx=1000
    maxstep=0
    n=0
    tf.assemble(range(36))
    tf.hands()
    gloves=[]
    for cuff in (False,True):
        for k in range(4):tf.check(tf.gauntlet(k,cuff))
        gloves.append([hull(tf.gauntlet(k,cuff)) for k in range(4)])
    phases=np.arange(101)/100.
    for i,f in enumerate(sockets):
        name=tf.identifier(i)
        tf.check(name)
        blade=hull(name)
        strike=np.array([f[0],0,f[1]])
        for combo in range(3):
            for heavy in (True,False):
                for motion in (0.,.5,1.):
                    for impact in (True,False):
                        R,g=swing(i,phases,combo,heavy,motion,impact)
                        arm,w=sleeve(R,g,motion)
                        end=R@strike+g
                        idx=58 if heavy else 42
                        assert np.max(abs(end[idx,1:]))<.001 and end[idx,0]>52,(i,end[idx])
                        assert np.all(end[[0,-1],2]<-.56*end[[0,-1],0]),i
                        assert end[:,0].min()>=10,i
                        assert np.max(abs(arm@np.array([42.,0.,0.])+w-[12,24,-39]))<1e-8
                        distance=np.linalg.norm(np.diff(end,axis=0),axis=-1)
                        maxstep=max(maxstep,distance.max())
                        x=((R[:,0]@blade.T)+g[:,0,None]).min()
                        for fist,cuff in zip(*gloves):
                            y=((R[:,0]@fist.T)+g[:,0,None]).min()
                            z=((arm[:,0]@cuff.T)+w[:,0,None]).min()
                            minx=min(minx,x,y,z)
                            assert min(x,y,z)>2,(i,combo,heavy,motion,impact,x,y,z)
                            n+=len(phases)
    assert n==523584 and maxstep<18,(n,minx,maxstep)
    print('PASS',len(images),'portraits',n,'poses, camera clearance %.2f cm, peak delta %.2f cm'%(minx,maxstep))
if __name__=='__main__':main()
