"""Project authored vertices for each active native sample, no GPU required."""
import sys
sys.dont_write_bytecode=True
from SpellhandPose import *
def sweep():
    build()
    rows=samples()
    assert len(set(map(int,rows[:,1])))==13
    kinds=set()
    for s in range(3):
        vs=rows[rows[:,0]==s]
        vtx=[np.unique(mesh(key(s,i))[0].reshape(-1,3),axis=0) for i in range(4)]
        summary=[]
        blocked=0
        for v in vs:
            _,k,h,dual,quiet,fov,t=map(int,v[:7])
            u=t/80
            assert (.26<=u<=.69 if dual else .23<=u<=.60)
            p=cast(v)
            contact=apply(hand(v)[1],TIPS[h])
            if contact[1]/contact[0]>-.107 or contact[0]<21 or np.linalg.norm(p[3][1][0])<2:
                blocked+=1
                if blocked<3:print('suppressed',v[:7],contact)
            q=np.vstack([apply(b,a) for a,b in zip(vtx,p)])
            crop=math.tan(math.radians(fov)*.5)
            yz=q[:,1:]/q[:,0:1]
            low=yz.min(axis=0);high=yz.max(axis=0)
            # Horizontal FOV. Extremal viewport is 5:2.
            xy=yz/crop
            summary.append([min(q[:,0]),-high[0],-low[0]/crop,max(abs(xy[:,1]))*2.5,0 if v[13]<.6 else (high[0]-low[0])*640/crop])
            kinds.add((s,k,dual,quiet))
        a=np.array(summary)
        print(SPEC[s],len(a),'active. Safe depth cm %.2f, aim clearance %.3f, left & upright max %.3f %.3f, deployed 720p width %.1f..%.1fpx, suppressed %d'%
              (*a.min(0)[:2],*a.max(0)[2:4],min(a[:,4][a[:,4]>0]),a.max(0)[4],blocked))
        assert np.isfinite(a).all()
        assert a[:,0].min()>24 and a[:,1].min()>.07
        assert a[:,2].max()<1 and a[:,3].max()<1
        assert not blocked
    assert len(kinds)==156
if __name__=='__main__':sweep()
