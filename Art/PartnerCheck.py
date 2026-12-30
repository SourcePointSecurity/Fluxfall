"""Offline geometry, attachment, terrain and portrait regression checks."""
from PartnerMotion import *

PORTS={6:(17.55,0,-3.78),7:(16.4,0,-2.34),8:(11.5,0,-1.24),9:(19.45,0,-2.78),10:(10.3,0,-1.79)}
CAPS={6:73,7:75,8:69,9:68,10:65}
LOW=('--limits' in sys.argv)

@functools.lru_cache(None)
def samples(name):
    from scipy.spatial import ConvexHull
    q=mesh(name)[0]
    vertices=np.unique(q.reshape(-1,3),axis=0)
    return vertices[ConvexHull(vertices).vertices]

def bounds(actor):
    base,mats=tree(actor)
    zhi=np.full(FRAMES,-100.)
    zlo=np.full(FRAMES,100.)
    radius=np.zeros(FRAMES)
    distance=np.zeros(FRAMES)
    troubled=[]
    for j,name in enumerate(joints(actor)):
        verts=np.concatenate([samples(tag(actor,j,far)) for far in (False,True)])
        m=mats[j]
        p=verts@m[:,:3,:3].transpose(0,2,1)+m[:,None,:3,3]
        z=p[:,:,2]
        r=np.linalg.norm(p[:,:,:2],axis=2)
        total=np.linalg.norm(p,axis=2)
        zhi=np.maximum(zhi,z.max(axis=1))
        zlo=np.minimum(zlo,z.min(axis=1))
        radius=np.maximum(radius,r.max(axis=1))
        distance=np.maximum(distance,total.max(axis=1))
        if actor in GROUND and z.min()<-.005:
            i=np.unravel_index(z.argmin(),z.shape)[0]
            troubled.append((j,name,round(float(z.min()),3),int(i),int((z.min(axis=1)<-.005).sum())))
    # Ground sockets are in actor space. Flight ports travel with the head
    # through a hierarchy, prior to the independent pitch and bank.
    predicted=np.einsum('tij,j->ti',mats[1],(*PORTS[actor],1))[:,:3]
    expected=np.einsum('tij,tj->ti',base,np.column_stack([summary(actor)[:,3:6],np.ones(FRAMES)]))[:,:3]
    assert abs(predicted-expected).max()<.00008,(actor,abs(predicted-expected).max())
    print(f'{LABELS[actor]} horizontal {radius.max():.2f} cm Z {zlo.min():.2f}..{zhi.max():.2f} radial {distance.max():.2f} cm')
    if troubled:print('  Floor exceptions',troubled)
    if not LOW:
        assert radius.max()<=CAPS[actor]
        if actor in AIR:assert distance.max()<CAPS[actor]
        else:assert not troubled

def portrait(actor):
    from PIL import Image
    p=Image.open(PORTRAITS/f'Pet{actor}.png')
    assert p.mode=='RGBA' and p.size==(768,768)
    x,y,u,v=p.getchannel('A').getbbox()
    assert min(x,y,768-u,768-v)>=62 and max(u-x,v-y)>=600,(actor,x,y,u,v)
    print(f'Portrait {actor} is 768 square with occupied bounds {x},{y} to {u},{v}')

def run():
    for name,data in headers():assert (SRC/name).read_bytes()==data.encode()
    for actor in LABELS:
        bounds(actor)
        if '--portraits' in sys.argv:portrait(actor)
    if not LOW:print('PASS attachment points, swept extents and floor contact')

if __name__=='__main__':run()
