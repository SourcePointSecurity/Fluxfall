"""CPU Blender. Rays through the true critical center, obscuration by hands, and fired rays through the new accent."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from WitnessPose import *
from mathutils import Vector
from mathutils.bvhtree import BVHTree

def tree(q):
    return BVHTree.FromPolygons(q.reshape((-1,3)).tolist(),np.arange(q.size//3).reshape((-1,3)).tolist(),all_triangles=True)
def shoot(i,frames,lo=False,classic=False):
    # Match the local-space body centers and the strict range-order loop in AField::Shoot.
    pts=np.array([[0.,0.,51.],[0.,0.,105.],[0.,0.,129.],[20.,0.,164.]])
    aperture=(2,3) if classic else (2,3,21,22)
    torad=np.array([32.,40.,29.,28.])
    on,ct,allr,lit,ax,worst=[0]*6
    minp=1.
    low=1.
    failed=None
    for f in frames:
        geometry=list(pose(i,f,lo,classic))
        tags=[];lamps=[];lens=[]
        for k,c,q in geometry:
            tags.extend([k]*len(c))
            lamps.extend((c==[255,53,92]).all(axis=1))
            if k==(2 if lo else 3):lens.append(q[(c==[255,53,92]).all(axis=1)].reshape((-1,3)))
        mesh=tree(np.concatenate([v for k,c,v in geometry]))
        light=np.unique(np.concatenate(lens),axis=0)
        lift=channels(i,f)[3]
        for dist in ((1700,2100,3000)if lo else(330,790,1900)):
            for angle in (-32,-16,0,16,32):
                a=radians(angle)
                for h in [166,106]:
                    eye=np.array((dist*cos(a),dist*sin(a),h-lift))
                    to=pts[3]-eye
                    main=to/np.linalg.norm(to)
                    sid=np.array([-sin(a),cos(a),0.])
                    up=np.cross(sid,main)
                    # All vertices contributing to the lit signal should score a critical on an unobstructed target.
                    ray=light-eye
                    ray/=np.linalg.norm(ray,axis=1)[:,None]
                    rng=(pts-eye)@ray.T
                    miss=np.linalg.norm((pts-eye)[:,None,:]-rng[:,:,None]*ray[None,:,:],axis=2)
                    win=np.argmin(np.where((miss<torad[:,None])&(rng>0),rng,np.inf),axis=0)
                    ct+=len(win);on+=int((win==3).sum())
                    total=hits=bloom=0
                    for y in range(-12,13,3):
                        for z in range(-12,13,3):
                            if y*y+z*z>12**2:continue
                            v=Vector(to+sid*y+up*z)
                            p,n,k,d=mesh.ray_cast(Vector(eye),v.normalized(),v.length+26)
                            good=k is not None and tags[k]in aperture
                            mark=good and lamps[k]
                            hits+=int(good);bloom+=int(mark);total+=1
                            if not y and not z:
                                ax+=int(not good)
                                if not good:failed=(f,dist,angle,h,None if k is None else tags[k])
                    allr+=total;lit+=bloom
                    if hits/total<minp:minp=hits/total
                    low=min(low,bloom/total)
    print(FORMS[i],('orig'if classic else'new'),('far'if lo else'near'),'aim',on,'/',ct,
        'rays',allr,'center miss',ax,failed,'min hull',round(minp,3),'lit',round(lit/allr,3),'min',round(low,3))
    return ax,minp,lit/allr,on,ct,low,allr

def seat():
    for i in range(7):
        touched=inside=0
        for f in range(0,210,2):
            joints=matrices(i,f)
            def raised(k):
                p,r=joints[k];return read(rig(i)[k])[1]@r+p
            body=tree(raised(3))
            left,right=(tree(raised(k))for k in (21,22))
            touched+=int(bool(left.overlap(body)))+int(bool(right.overlap(body)))
            inside+=int(bool(left.overlap(right)))
        print(FORMS[i],'guide contacts',touched,'/210','collisions',inside)
        assert touched==210 and inside==0
if __name__=='__main__':
    if '--seat'in sys.argv:seat()
    else:
        full='--strict'in sys.argv
        frames=[0,14,33,54,71,85,94,98,100,102,104,107,111,114,118,128,142,158,162,163,164,165,168,173,185,194,198,205]if full else [11,39,94,98,104,110,163,169,180]
        bad=[]
        for i in range(7):
            for lo in (False,True):
                if '--both'in sys.argv:shoot(i,frames,lo,True)
                ax,p,lit,on,ct,l,n=shoot(i,frames,lo,False)
                if ax or p<.96 or lit<.4 or on!=ct or l<.05:bad.append((i,lo))
        if full:assert not bad,bad
