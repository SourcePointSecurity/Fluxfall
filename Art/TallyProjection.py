"""Screen-space envelope checks, down to the sight circle and permanent ammo HUD.
Runs with system Python, NumPy, SciPy and Pillow. No Unreal process needed.
"""
import sys
sys.dont_write_bytecode=True
from TallyLens import *
from scipy.spatial import ConvexHull
def profiles():
    out=[]
    for k in [1,2]:
        q=[]
        for s in np.linspace(-20,12,9):
            for u in np.linspace(0,1,6):
                r=list(ferrules(0,0,k,s,u))
                q.extend((project(v)-r[0].at).reshape(-1,3) for v in r[1:])
        a=np.unique(np.concatenate(q),axis=0)
        out.append(a[ConvexHull(a).vertices])
    a=np.concatenate(out)
    return np.array(a[ConvexHull(a).vertices])
def scenarios():
    for scope in (False,True):
        for a in np.linspace(0,1,33):
            yield 'shoulder',a,0,0,scope
            yield 'fired',a,0,1,scope
        for t in np.linspace(0,1,41):
            yield 'reload',0,t,0,scope
def check():
    joints=profiles();hw=geometry('beacon_tally_arm').reshape(-1,3)
    hw=np.unique(hw,axis=0);hw=hw[ConvexHull(hw).vertices]
    assert len(joints)>5
    health={}
    rear={}
    counts={}
    minimum={}
    count=0
    hudmax={}
    cases=list(scenarios())
    sightmin=1e6
    hipFill=[]
    masks=np.array([kind for kind,*_ in cases])
    aims=np.array([q[1]for q in cases])
    settled=(masks=='shoulder')&np.array([a==1 and s for _,a,t,k,s in cases])
    zones={'hip':np.flatnonzero((masks=='shoulder')&(aims==0)),
           'mid':np.flatnonzero((masks=='shoulder')&(aims>0)&(aims<1)),
           'aim':np.flatnonzero((masks=='shoulder')&(aims==1)),
           'load':np.flatnonzero(masks=='reload')}
    for i,row in enumerate(stops):
        # Bound both body outlines with their hinge stops and all charge
        # samples. The whole arm is included, even the hidden ferrule.
        pose=[camera(i,a,t,shot,scope)for _,a,t,shot,scope in cases]
        g,r=map(np.array,zip(*pose))
        lengths=np.array([dims(1280,720,hfov(i,a)) for _,a,t,shot,scope in cases])
        for j in range(4):
            arm=next(ferrules(i,j))
            q=np.concatenate([joints+arm.at,hw*arm.scale@arm.R+arm.at])
            raw=q@r+g[:,None,:]
            px=raw[:,:,1:]*np.array([1.,-1.])/raw[:,:,0:1]
            for kind in set(masks):
                pick=masks==kind
                low=np.maximum(px[pick].min(1),-px[pick].max(1)).clip(min=0)
                d=np.linalg.norm(low,axis=1)*lengths[pick]
                case=tuple(map(float,cases[np.flatnonzero(pick)[int(d.argmin())]][1:]))
                minimum[kind]=min(minimum.get(kind,(1e9,)),(float(d.min()),i,j,case))
            for power in (False,True):
                fovs=np.array([hfov(i,a,power and a>.9) for _,a,t,shot,scope in cases])
                for aspect,axis in [(a,k)for a in [5/4,4/3,16/10,16/9,21/9,2.5]for k in ("X","Y")]:
                    W=max(1280,720*aspect);H=W/aspect
                    f=.5*(W if axis=="X" else H*16/9)/np.tan(fovs*pi/360)
                    plane=px*f[:,None,None]
                    size=plane.shape[0];count+=size
                    left=plane.min(axis=1);right=plane.max(axis=1)
                    # Lower-right HUD including the brand charge rail.
                    overlap=np.minimum.reduce([right[:,0]-(.5*W-342),right[:,1]-(.5*H-150),.5*H-28-left[:,1],.5*W-30-left[:,0]])
                    # The thin post and the charm's crown reach different
                    # extremes. For narrow aspect ratios use the actual 2D
                    # hull and test the ammo panel's top left corner.
                    for v in np.flatnonzero(overlap>=-3):
                        for det in (1,2,.5,4,.25):
                            upper=plane[v,:,0]+plane[v,:,1]*det
                            gap=(upper.max()-(.5*W-342)-(.5*H-150)*det)/hypot(1,det)
                            overlap[v]=min(overlap[v],gap)
                    floor=.5*H
                    dock=np.minimum.reduce([right[:,0]+280,280-left[:,0],right[:,1]-(floor-129),floor-28-left[:,1]])
                    hidden=np.minimum.reduce([342-.5*W-left[:,0],right[:,1]-(floor-116),floor-28-left[:,1],right[:,0]+.5*W-30])
                    hidx=int(hidden.argmax())
                    health[aspect]=max(health.get(aspect,(-1e9,)),(round(float(hidden[hidx]),2),i,j,cases[hidx]))
                    for zone,index in zones.items():
                        if zone=='aim' or not power and (zone=='hip' or aspect==16/9):
                            name=(zone,round(aspect,2),power,axis)
                            v=index[dock[index].argmax()]
                            rear[name]=max(rear.get(name,(-1e9,)),(round(float(dock[v]),2),i,j))
                            counts[name]=counts.get(name,0)+int(dock[v]>0)
                    v=int(overlap.argmax())
                    hudmax[aspect]=max(hudmax.get(aspect,(-1e9,)),(float(overlap[v]),i,j,cases[v]))
                    if not power and aspect<=16/9:
                        hipFill.append(float(.5*H-right[0,1]))
                    low=np.maximum(left[settled],-right[settled]).clip(min=0)
                    sep=np.linalg.norm(low,axis=1)
                    X,Z,T,star,category=optic[i][:5]
                    radius=max(optic[i][q]*optic[i][q-1]for q in [7,11,15,19,23])/(38+X)
                    sightmin=min(sightmin,float((sep-radius*f[settled]).min()))
    print('convex hull',len(joints),'joint samples.',count,'aspect/zoom/loadout/handling cases.')
    for k in sorted(minimum):
        print(k,'reticle clearance %.2f U, receiver %d, drive %d'%minimum[k][:3],minimum[k][3])
    print('Sight opening conservative margin %.2f U, hip lower bound through 16:9 %.2f U'%(sightmin,min(hipFill)))
    for a,where in hudmax.items():
        print('aspect %.3f ammo panel gap %.2f U'%(a,-where[0]),where[1:])
    print('Potential left HP mask occlusion',max(health.values()))
    for z,pts in rear.items():print('potential mana occlusion',z,counts[z],pts)
    if '--strict'in sys.argv:
        assert min(hipFill)>135
        assert all(pts[0]<0 for (zone,a,b,k),pts in rear.items() if zone in ('hip','load') and (a<=1.78 or k=='Y'))
        assert min(x[0]for x in minimum.values())>21
        assert sightmin>12
        assert max(x[0]for x in hudmax.values())<0
if __name__=='__main__':check()
