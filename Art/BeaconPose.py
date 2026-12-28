
"""World-space articulation in cm. Angles are Unreal Pitch, Yaw, Roll in degrees."""
from Beacon import *
def spinpoint(p,r):
    pitch,yaw,roll=map(radians,r)
    return rot(rot(rot(p,0,-roll),1,-pitch),2,yaw)
def transformed(p,q,r):return add(q,spinpoint(p,r))
def clip(x):return min(1,max(0,x))
def step(a,b,x):
    q=clip((x-a)/(b-a));return q*q*(3-2*q)
def foot(p,yaw):
    return -min(spinpoint(v,(p,yaw,0))[2]for _,m,vs,f in models['beacon_leg']for v in vs if v[2]<-73)
def motion(s,t):
    # Stride, paired warning, opposing ram blows, fog sweep and cooling return.
    u=tau*t
    drift=1-step(.18,.28,t)+step(.86,.98,t)
    stride=sin(6*u)*s*drift
    warn=step(.18,.35,t)*(1-step(.65,.87,t))
    blow=t-(.36 if s<0 else .52)
    lifted=step(.0,.08,blow)*(1-step(.09,.15,blow))
    slam=step(.146,.154,blow)*(1-step(.16,.222,blow))
    return (17*stride,4*stride,11*stride+49*lifted-8*slam,16*slam,
            -s*(4+11*warn)+8*sin(2*u+s),-4-5*warn,360*t*4*s)
def pose(t):
    bounce=3*sin(12*tau*t)*(1-step(.18,.28,t)+step(.86,.98,t))
    yield 'hull',0,(0,0,85+bounce),O
    for s in sides:
        p,y,a,d,ly,lp,b=motion(s,t)
        yield 'leg',s,(0,22*s,foot(p,y)+max(0,3*s*sin(6*tau*t))), (p,y,0)
        arm=(0,69*s,129+bounce);ar=(a,0,0)
        yield 'arm',s,arm,ar
        yield 'fist',s,transformed((36,0,-47-d),arm,ar),ar
        lamp=(5,68*s,183+bounce);lr=(lp,ly,0)
        yield 'lamp',s,lamp,lr
        yield 'lens',s,transformed(P['lens'],lamp,lr),(lp,ly,b)
def complete(t):
    for n,s,p,r in pose(t):
        for tag,m,vs,fs in models['beacon_'+n]:
            yield tag,m,[transformed(v,p,r)for v in vs],fs
if __name__=='__main__':
    import sys
    root=next(p for p in HERE.parents if (p/'Art/HighlineReview.py').exists())
    sys.path.insert(0,str(root/'Art'))
    from HighlineReview import Sheet,write_png
    build()
    h=Sheet(3,1,464,490)
    for j,(t,angle) in enumerate([(.04,(1,0,-.11)),(.444,(.93,-.52,-.38)),(.614,(-.79,.47,.26))]):
        def draw():
            for m,a,c,b in tris(complete(t)):
                col=('78e9ff','ffab34','fffdbd')[j] if m=='pulse'else palette[m]
                yield tuple(bytes.fromhex(col)),a,b,c
        h.view(j,draw(),mul(angle,-1),origin=(0,0,106),scale=2.04)
    write_png(HERE/'BeaconRead.png',h.width,h.height,h.pixels)

