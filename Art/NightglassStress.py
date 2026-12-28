"""Conservative volume and line-of-sight checks for rotating landmarks and escorts."""
import sys
sys.dont_write_bytecode=True
from NightglassQA import *
from NightglassLanes import WAVES,fixture
import itertools
# The eight corners of each local bounding box provide a conservative
# bound for perspective extent when every corner is in front of the eye.
def corners(points):
    a=points.min(axis=(0,1));b=points.max(axis=(0,1))
    return list(itertools.product(*zip(a,b)))
def check():
    camcount=0
    for c in range(4):
        sets=[read(c,i) for i in range(4)]
        m=[corners(p) for p,rgb in sets]
        count=sum(len(p) for p,rgb in sets)
        material=sum(len(np.unique(rgb,axis=0)) for p,rgb in sets)
        assert count<=13000 and material<=24
        for p,rgb in sets:
            # Correct emission classification for FluxLoadMesh. Haze and far never glow.
            mask=((rgb[:,0]>225)&(rgb[:,1]<65))|((rgb[:,2]>220)&(rgb[:,1]>180)&(rgb[:,0]<140))
            for code in np.unique(rgb[mask],axis=0):assert bytes(map(int,code)).hex() in [colors(c)[k] for k in ['flame','arc']]
        # Only torsional pivots rotate about a non-z axis. The world-space
        # ground-plane lower bound subtracts the conservative radial sweep.
        h=sets[0][0];g=sets[1][0];t=sets[2][0]
        D=[232,241,213,238][c]
        H=[73.70,75.20,72.5,74.5][c]-1.07
        hub=[(17.5,-18,0),(3.25,10.1,4),(0,0,15.4),(0,0,12)][c]
        # Unrestricted rotor orientation except the elevator along its rail.
        lower=H+hub[2]+(g[:,:,2].min() if c else -np.linalg.norm(g[:,:,1:],axis=2).max())
        mainheight=min(H+h[:,:,2].min(),lower)
        mainnear=D-max(np.linalg.norm(h[:,:,:2],axis=2).max(),np.linalg.norm(g,axis=2).max()+hypot(*hub[:2]))
        tendernear=176.7-np.linalg.norm(t[:,:,:2],axis=2).max()
        minimum=min(mainnear,tendernear)
        assert minimum>152 and min(mainheight,35.05+t[:,:,2].min())>23,(c,minimum,mainheight)
        # Use true vertices for a separating-plane test. No empty AABB corners.
        vertices=[np.unique(a.reshape(-1,3),axis=0) for a in [h,g,t]]
        depthgap=1e6;drift=1e6;angle=1e6
        for (u,d,b,k),joints in data().items():
            if c!=u:continue
            cloud=np.concatenate([apply(m[i],joints[i]) for i in [0,1]])
            escort=np.asarray(apply(m[2],joints[2]))
            arch=np.vstack([cloud,escort])
            side=1 if joints[0][1]>0 else -1
            # minimum depth via linear projection on radial unit vector
            vec=np.array(joints[0][:2])/D
            depths=[]
            for i,v in enumerate(vertices):
                x,y,z,a,r=joints[i]
                direction=np.asarray([np.dot(rot(rot(q,0,-r),2,a)[:2],vec) for q in (X,Y,Z)])
                depths.append(np.einsum('ij,j->i',v,direction)+x*vec[0]+y*vec[1])
            depthgap=min(depthgap,min(depths[0].min(),depths[1].min())-depths[2].max())
            # Character eye spans the opening lane and jump arc.
            angle=min(angle,float(np.degrees(np.arctan2(side*arch[:,1]-1.4,arch[:,0])).min()))
            # Angular displacement under a 20 m lateral baseline gives perceptual parallax.
            shifts=[]
            for idx in [0,2]:
                x,y=joints[idx][:2]
                rx,ry=-10*vec[1],10*vec[0]
                shifts.append(degrees(atan2(y+ry,x+rx)-atan2(y-ry,x-rx)))
            drift=min(drift,abs(shifts[1]-shifts[0]))
            camcount+=1
        assert depthgap>0 and angle>9,(depthgap,angle)
        print(NAMES[c],'triangles',count,'sections',material,'min radius',round(minimum,2),'tender gap',round(depthgap,2),'center az clearance',round(angle,2),'min parallax',round(drift,4))
    print('Tested frame envelopes',camcount)
    for w in WAVES:
        eye,yaw,pitch=fixture(w)
        ratios=[float(score(w,eye,yaw,pitch,k,400)[0]) for k in range(0,361,60)]
        print('WAVE',w,'low/high visible ratio',round(min(ratios),3),round(max(ratios),3))
        assert min(ratios)>.4
if __name__=='__main__':check()
