"""Test complete projected triangle silhouettes with the camera at the origin facing +X."""
from IronSafe import *
from IronQA import opticradius
@lru_cache(None)
def source(k):
    rows=read(k) if k in library else props(k)
    p=np.array([v for _,*tri in rows for v in tri])
    points,idx=np.unique(p,return_inverse=True,axis=0)
    return points,idx.reshape((-1,3))
def inside(k,v,index):
    # Axis-aligned rectangle lower bound on distance to the reticle in z,y.
    # Triangles straddling the safety circle are checked exactly against all edges.
    assert v[:,0].min()>0
    r=v[:,1:]*(50/v[:,0:1])
    if np.min(np.einsum('ij,ij->i',r,r))<=16:
        raise ValueError(('point',k))
    if r[:,0].min()>4 or r[:,0].max()<-4 or r[:,1].min()>4 or r[:,1].max()<-4:return
    tri=r[index];a,b,c=tri[:,0,:],tri[:,1,:],tri[:,2,:]
    rect=np.maximum(np.minimum(np.minimum(a,b),c),-np.maximum(np.maximum(a,b),c))
    for t in tri[(rect<=4).all(1)]:
        assert opticradius([(0,*p) for p in t])>4,k
def check(i):
    fixed=[(k,p,r) for k,p,r,s in locations(i) if k.endswith(('_frame','_belt','_roller','_pump','_action'))]
    fixed.extend([(k,PIN[i],A) for k in PINS]+[('prism'+str(j),(11,0,11) if j<5 else (5,-4.7,2.55),A) for j in range(1,9)])
    fixed.extend([('hand_right',RIGHT,A),('hand_trigger',add(RIGHT,TRIGGER),A)])
    for j in range(101):
        t=j/100
        p,r=receiver(i,t=t);mat=matrix(r)
        items=fixed+[(k,q,u) for k,q,u,s in locations(i,t=t) if s and k.endswith(('_mag','_grip'))]
        k,h,u=grip(i,t);items.append(('hand_'+k,h,u))
        for n,pos,r2 in items:
            pts,tri=source(n)
            q=(pts@matrix(r2)+pos)@mat+p
            inside((i,n,j),q,tri)
        for n,loc,end in [('sleeve_right',RIGHT,(6,28,-42)),('sleeve_left',h,(6,-25,-42))]:
            pts,tri=source(n);w=np.array(loc)@mat+p
            h2,sz=sleeve(w,end);q=(pts*sz)@matrix(h2)+w
            inside((i,n,j),q,tri)
    print('clear',i,RELOAD[i],flush=True)
if __name__=='__main__':
    build()
    for i in range(3):check(i)

