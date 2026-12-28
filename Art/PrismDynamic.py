"""Independent conservative movement sweeps on six representative weapon families."""
from PrismFit import *
import numpy as np
TRAVEL=dict(zip(S,(3.8,6,3.8,4.2,6.44,2.38)))
def ranges(n):
    x,s,b,y,z,h=S[n]
    return [((x,0,11),(-4*s,-2.65*s,-2.9*s),(4*s,2.65*s,2.6*s)),
            ((b,y,z),(-4.1*h,-3.15*h,-2.45*h),(4.1*h,0,2.45*h))]
def carrier(n):
    gun=item(n+'_action')
    d=TRAVEL[n]
    (p,rmin,rmax),(q,smin,smax)=ranges(n)
    rs=port(gun,2,[(0,p[0]+rmin[0],p[0]+rmax[0]+d),(1,rmin[1],rmax[1])])
    if rs:assert max(rs)<11+rmin[2],(n,max(rs))
    ss=port(gun,1,[(0,q[0]+smin[0],q[0]+smax[0]+d),(2,q[2]+smin[2],q[2]+smax[2])])
    if ss:assert min(ss)>q[1],(n,min(ss))
    return min((11+rmin[2]-max(rs) if rs else 99),(min(ss)-q[1] if ss else 99))
def boxlist(n):
    boxes=[]
    for p,lo,hi in ranges(n):
        boxes.append((np.array(p)+lo,np.array(p)+hi))
    return boxes
def matrix(r):
    return np.asarray([spin(v,r) for v in (X,Y,Z)])
def reload(n):
    # Moving magazines are tilted during the drop. Broad AABBs reject the majority of frames.
    mag=np.asarray([v for _,*v in item(n+'_mag')])
    boxes=boxlist(n)
    for f in range(101):
        t=f/100
        d=smooth(.16,.4,t)*(1-smooth(.46,.7,t));h=sin(pi*d)
        if d>=.96:continue
        p=(-4*d-4*h,2*d+(3 if t<.43 else -4)*h,-32*d)
        r=(-20*d,(16 if t<.43 else -19)*h,5*d-14*h)
        if n=='duet':
            dip=smooth(0,.2,t)*(1-smooth(.7,1,t))
            a,b=radians(2*dip),radians(45*dip)
            p=add(p,mul((-sin(a),cos(a)*sin(b),1-cos(a)*cos(b)),max(0,32*d-6)))
        q=mag@matrix(r)+p
        for lo,hi in boxes:
            sel=np.all((q.max(axis=1)>=lo)&(q.min(axis=1)<=hi),axis=1)
            for tri in q[sel]:
                tri=tri.tolist()
                for j in range(3):tri=clip(clip(tri,j,lo[j],1),j,hi[j],-1)
                assert not tri,(n,f,tri)
def duet():
    from itertools import product
    pts=np.vstack([list(product(*zip(lo,hi))) for lo,hi in boxlist('duet')])
    min_y=100
    for event in range(4):
        for f in range(61):
            t=f/60
            aim=t if event==0 else 1 if event in (1,2) else 0
            span=[]
            for sign in (1,-1):
                left=sign<0
                k=t if event==(2 if left else 1) else 0
                u=max(0,min(1,(t-(.12 if left else 0))/.88)) if event==3 else 0
                d=smooth(0,.2,u)*(1-smooth(.7,1,u));drop=smooth(.16,.4,u)*(1-smooth(.46,.7,u))
                p=(38-(2*aim if left else 0)-4.25*k+11*drop+7*d,sign*((16+3*aim if left else 16-16*aim)-3*d),(-16-.5*aim if left else -16+5*aim)+6*d)
                r=((-2*aim if left else 0)+k*(5.5-3.5*aim)+2*d,sign*((-4-aim if left else -4*(1-aim))-10*d),sign*(45*d+(14*aim if left else 0)+k*3))
                transformed=(pts*(1,sign,1))@matrix(r)+p
                span.append(min(transformed[:,1]*sign))
            min_y=min(min_y,sum(span))
    print('minimum module-to-module gap',round(min_y,3))
    assert min_y>0
def special():
    # Axial isolation of secondary drives. A rotating orbit retains its X bounds.
    assert min(p[0] for _,*v in item('diadem_orbit') for p in v)>10
    assert max(p[0] for _,*v in item('diadem_mote') for p in v)-4.51<1
    assert min(p[0] for _,*v in item('recurve_cam') for p in v)+36>20
    assert 12.32-6>boxlist('recurve')[1][1][0]
    # Blades never reach either socket, even under full stroke and tilt.
    reach=max(math.hypot(*p) for _,*v in item('shiver_blade') for p in v)
    assert 40-6.44-1.1-reach>boxlist('shiver')[1][1][0]
    for k in ['pawl_l','pawl_r']:
        radius=max(math.hypot(x-42,abs(y)-7) for _,*v in item('hailstone_'+k) for x,y,z in v)
        assert 42-radius>boxlist('hailstone')[1][1][0]
if __name__=='__main__':
    for n in S:
        gap=carrier(n);reload(n)
        print(n,'action and reload clear',round(gap,4) if gap<99 else 'axial')
    special();duet()

