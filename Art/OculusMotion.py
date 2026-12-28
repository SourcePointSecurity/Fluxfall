"""First-person optical motion checks, no engine, game or save access.
This reproduces rigid motion in cm. A settled view is tested for aperture
clearance. The reticle is absent while the weapon is actively reloading.
"""
from OculusFit import read,db,radius,travel,np,math
from OculusData import rows,layout,radial,hip,aimed,fov
from OculusStudy import rotation

def optics_motion():
    sizes={}
    shift=[];depth=[];ratio=[];edge=[];nearest=[]
    for i,(name,x,z,top,width,kind,options) in enumerate(rows):
        moving=db[i][-1]
        _,_,base,_,_,u,v,w,s,flank,_=db[i]
        axis=z-base
        def part(key):
            if key not in sizes:sizes[key]=read(key)
            return sizes[key]
        collar=part('prism_shoe')*[3.64*s,1.87*s,flank+.35-v]
        collar=collar@rotation(0,0,-90)+[u,.5*(flank+.31+v),w]
        side=[part('prism'+str(k))*s+[u,v,w]for k in range(5,9)]+[collar]
        side_radius=min(radius(obj,z)for obj in side)
        # For the four moving rails the untracked body lies behind the slide.
        frame=read(name+'_frame') if moving else None
        for p in range(5):
            q=[part(n)*scale+t for n,t,scale in layout(i,p)]
            rig=np.concatenate(q)
            lo=rig.min(axis=(0,1));hi=rig.max(axis=(0,1))
            r=radial(i,p)
            ratio.append((side_radius/r,name,p))
            for pose in (0.,1.):
                push=pose*travel[i] if moving else 0.
                # The absolute reticle scale follows the moving slide. At full
                # recoil the nearest edge may step into the outer witness ring.
                if moving:
                    opening=radius(rig-[push,0,0],z)
                    fixed=radius(frame,z)
                    shift.append((min(opening,fixed)*(38+x-push)/options[p][2],name,p))
                shot=pose*1.1
                for k in range(5):
                    a=.25*k
                    dip=1.-abs(2*a-1)
                    for reload in (False,True):
                        # Bound normal ADS, reset, kick and the forward reload
                        # lift. These samples deliberately exclude full casts.
                        use=0 if reload else a
                        sway=math.sin(5*a)
                        length=7*dip+11*math.sin(math.pi*a)if reload else 0.
                        loc=(1-use)*np.array(hip(i))+use*np.array(aimed(i))
                        loc+=[length-5*shot,-3*dip if reload else 0,9.5*dip if reload else 0]
                        yaw=-4*(1-use)-(23*dip if reload else 0)
                        roll=(70*dip if reload else 0)+4*sway
                        pitch=(2*dip if reload else 0)+(4 if use<.6 else 1.6)*shot
                        M=rotation(pitch,yaw,roll)
                        center=np.array([x-push,0,z])@M+loc
                        shape=np.array([[X-push,Y,Z]for X in (lo[0],hi[0])for Y in (lo[1],hi[1])for Z in (lo[2],hi[2])])
                        depth.append((((shape@M)[:,0]+loc[0]).min(),name,p))
                        if use==1 and shot==0:
                            # Reproduce the last-bit idle alignment. Verify the
                            # projected center in arbitrary roll and at full power.
                            slide=np.array([x-push,0,z])@M+loc
                            loc[1:]-=slide[1:]
                            corrected=np.array([x-push,0,z])@M+loc
                            for power in (1.,(1.25,1.45,1.65)[kind]):
                                focal=960.*power/math.tan(math.radians(.5*fov(i)))
                                edge.append((np.linalg.norm(corrected[1:])*focal/corrected[0],name,p))
                if i==35:
                    # Mirrored offhand pistol is carried below and left of the
                    # sightline during aim, even with its own slide retracted.
                    mirror=(rig-[push,0,0])*[1,-1,1]
                    other=mirror@rotation(-2,5,-14)+[36,-18,-16.5]
                    nearest.append((radius(other,0,0)/r,other[:,:,0].min(),p))
    print('Side coupler clear ratio',min(ratio),'traveling slide clear ratio',min(shift))
    print('Mirrored offhand clear ratio, depth',min(nearest),'carry or reload nearest',min(depth))
    print('Idle axis max error at 1920 wide',max(edge),'pixels')
    assert min(ratio)[0]>1 and min(shift)[0]>1
    assert min([p[0]for p in nearest])>1 and min([p[1]for p in nearest])>8
    assert min(depth)[0]>8 and max(edge)[0]<1.e-4
if __name__=='__main__':optics_motion()

