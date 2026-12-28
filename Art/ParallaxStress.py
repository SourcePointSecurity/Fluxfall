"""CPU geometry stress and visibility probes. Requires the original Nightglass survey."""
from ParallaxViews import *
from ParallaxMap import extras
from itertools import product

def envelope():
    # Native decimetre row matrices expanded in batches because each scene
    # has more than 15,000 vertex references. Check the whole bounds of every
    # rigid part before accepting the actual visible subset.
    frames=data()
    for c in range(4):
        joints=np.stack([q for (k,d,m,t),q in frames.items()if k==c])
        for i in range(5):
            q=read(c,i)[0].reshape(-1,3)
            corners=np.array(list(product(*zip(q.min(0),q.max(0)))))
            tr=joints[:,i,:];y,r,p=(np.radians(a[:,None])for a in tr[:,3:].T)
            x,v,z=corners.T
            a=v*np.cos(r)+z*np.sin(r)
            b=z*np.cos(r)-v*np.sin(r)
            f=x*np.cos(p)-b*np.sin(p)
            h=x*np.sin(p)+b*np.cos(p)
            pos=10*np.stack([f*np.cos(y)-a*np.sin(y),f*np.sin(y)+a*np.cos(y),h],-1)+tr[:,None,:3]*10
            u=tr[:,:2]/np.linalg.norm(tr[:,:2],axis=-1)[:,None]
            radial=(pos[:,:,:2]*u[:,None,:]).sum(-1)
            z=pos[:,:,2]
            R=np.linalg.norm(pos[:,:,:2],axis=-1)
            assert radial.min()>15200 and z.min()>2250 and R.max()<29500,(c,i,radial.min(),z.min(),R.max())
            # Foreground +/-45 deg spans of the original 44-card districts.
            # Test the full AABB against the front gate, not only its silhouette.
            if c!=2:
                for x,y,z0,dx,dy,dz in extras(c):
                    if z.min()>z0+dz:continue
                    p=pos-[x,y,z0]
                    valid=radial.min(1)>np.hypot(abs(x)+dx,abs(y)+dy)
                    valid|=((p.min(1)>[dx,dy,dz])|(p.max(1)<[-dx,-dy,-dz])).any(1)
                    assert valid.all(),(c,i,x,y,z0,pos[~valid][0])
            else:
                # Two annular Glacier layers. 156 rock columns, random
                # angular jitter <= .012 rad. Allow another 24 cm for sag.
                assert R.max()<22500-353-24
                top=-150+(np.clip((R.max()+24-16500+353)/1850,0.,1.))*(310+5080*1.07)
                assert z.min()>top,(i,R.max(),z.min(),top)
            print('%-12s %12s %7d..%7d radius, z %6d..%6d cm'%(CLIMATES[c],ROLES[i],radial.min(),R.max(),z.min(),z.max()))
    print('PASS envelope over',len(frames),'poses with independent part bounds')

def arch(delta=0.,fov=94.,aspect=16/9):
    # Hand measured broad occluders, relative to center of the original
    # 540x304 HorizonArrival / GuideDeployment image compositions.
    # Compare the hull silhouette before and after the same masks. Use
    # an unclipped denominator when testing 21:9 and 2.5:1 monitor crops.
    width=1080
    v=data()[2,16,0,delta]
    p=np.concatenate([pose(2,i,v)[0] for i in range(4)])-np.array([0.,0.,1.66])
    focal=width*.5/tan(radians(fov/2))
    x=540+focal*p[:,:,1]/p[:,:,0]
    y=304-focal*p[:,:,2]/p[:,:,0]
    im=Image.new('L',(width,608))
    pen=ImageDraw.Draw(im)
    for pts in np.stack([x,y],-1).astype(int).reshape(-1,6).tolist():pen.polygon(pts,255)
    q,r=np.nonzero(np.array(im))
    u=(r-540)*252/focal+270
    v=(q-304)*252/focal+152
    # Arch center, top bar, angled stay, antenna and right banner.
    mask=(np.hypot(u-270,v-54)<43)|((u>=303)&(u<=344)&(v<63)&(v>48))
    mask|=(u>=308)&(u<360)&(abs(v-(63+(u-311)*.65))<8)
    mask|=(u>=350)&(u<=391)&(abs(v-(80-(u-350)*.5))<=6)
    mask|=(u>=328)&(u<=385)&(v>=85)&(v<=105)
    mask|=(u>=338)&(u<=364)&(v>=73)
    mask|=(r>=804)&(q<=220)
    mask|=abs(q-304)>=540/aspect
    assert not ((abs(r-540)<105)&(abs(q-304)<69)).any()
    return float((~mask).mean())
def survey():
    for fov in (94,103):
        for aspect in (5/4,16/9,21/9,2.5):
            s=[arch(j*18.5,fov,aspect) for j in range(7)]
            print('Frostline d16 FOV %d at %.3f, visible start %.3f, sampled min %.3f'%(fov,aspect,s[0],min(s)))
            if aspect<=16/9:assert s[0]>.85
    measures=[[] for k in CLIMATES]
    for wave,(_,c,d,m,v) in views().items():
        q,p,err,b=score(wave)
        assert not err,(wave,c,d,m,p,err)
        measures[c].append(q)
    print('Opening counts per set',[(len(q),sum(v>.30 for v in q),sum(v==0 for v in q)) for q in measures])
    for name,items in zip(CLIMATES,measures):
        print('%s historical starts %d. Median %.1f%%, min %.1f%%, max %.1f%%'%(name,len(items),100*np.median(items),100*min(items),100*max(items)))
    for w in WAVES:
        q,p,_,_=score(w,*fixture(w))
        assert q>.5,(w,p)
    print('PASS 240 opening projections, 8 gallery cameras. Historical visibility is a proxy, not a full map replay.')
if __name__=='__main__':
    envelope()
    survey()
