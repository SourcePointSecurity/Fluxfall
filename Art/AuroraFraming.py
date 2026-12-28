"""Projection samples from game geometry, inside Blender for NumPy and BVH."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from AuroraClear import *
from AuroraReplay import ZOOM
def camera(pts,gun):
    p,r=gun
    return pts@np.array([spin(t,r) for t in (X,Y,Z)])+np.array(p)
def visible(m,aspect=16/9):
    x,y,z=m.T
    dx=x*math.tan(radians(47))
    return ((abs(y)<dx*.97)&(z<.95*dx/aspect)&(z>-.86*dx/aspect)).mean()
def study(i,angle=None):
    n=RIGS[i]
    x,z,top,w,g,fits=SEAT[i]
    if angle is None:
        for v in range(5):
            rings=np.concatenate([solid(*q) for q in fixtures(i,v)])
            shaft=diameter(rings,z)
            rad=fits[v][2]/(38+x)
            assert shaft>=rad
            for boost in (1,(1.25,1.45,1.65)[g]):
                for ratio in (1.25,16/9,2.5):
                    view=math.tan(radians((94-ZOOM[i])/2))/boost
                    height=ratio*shaft/view
                    assert .06<height<.88,(i,v,ratio,height)
    low=[1.,1.,1.]
    styles=[np.concatenate([solid(*q)for q in fixtures(i,v)])for v in range(5)]
    styles.append(solid(n+'_iron'))
    solids=[solid(k,p,r) for k,p,r,s in locations(i,rare=True,iron=False) if not k.endswith('_mag')]
    body=np.concatenate(solids)
    if '--quick'in sys.argv:
        body=body[::9];styles=[s[::6] for s in (styles[0],styles[-1])]
    shadows=[];occlusion=[]
    for j in range(0,101,4 if '--quick' in sys.argv else 2):
        t=j/100
        h=receiver(i,t=t,angle=angle)
        p,r,show=magazine(t,i)
        mag=camera(solid(n+'_mag',p,r),h)
        q,u,b=grip(i,t)
        hand=camera(solid('hand_'+q,u,b),h)
        equip=camera(body,h)
        xlow=min(pts[:,:,0].min() for pts in (mag,hand,equip))
        if xlow<2:raise AssertionError((i,t,xlow))
        if angle is None:
            a=diameter(equip,0,0)
            if a<.025:occlusion.append((j,round(a,3)))
            low[0]=min(low[0],a,diameter(hand,0,0),diameter(mag,0,0) if show else 1.)
        for index,glass in enumerate(styles):
            projected=camera(glass,h)
            if angle is None:low[1]=min(low[1],diameter(projected,0,0))
            low[2]=min(low[2],float(xlow)/100)
        if .16<=t<=.32 or .56<=t<=.7:
            shadows.append((j,*[visible(mag.reshape(-1,3),ar)for ar in (16/9,2.5)],visible(hand.reshape(-1,3))))
    if '--quick' not in sys.argv and angle is None:
        assert min(low[:2])>.06 and low[2]>.13,(i,low)
        assert max(v for j,v,*_ in shadows if j<=24)>.75
        assert max(v for j,v,*_ in shadows if j>=60)>.74
    print(n,angle,'body / glass / nearest m',[round(v,3)for v in low],occlusion)
    print('    magazine 16:9 / wide / palm',[(j,*[round(float(x),2)for x in vals])for j,*vals in shadows if j%4==0])
if __name__=='__main__':
    for i in range(6):study(i)
