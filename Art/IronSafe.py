"""Projected clearance through the complete reload. All operator badge and optic variants."""
import os
os.environ['OPENBLAS_NUM_THREADS']='1'
from IronFit import *
import numpy as np
def matrix(r):return np.array([spin(v,r) for v in (X,Y,Z)])
@lru_cache(None)
def geometry(k):
    return np.array(list(verts(read(k) if k in library else props(k))))
def sample(i,v):
    for k,p,r,s in locations(i,t=v):
        if s:yield k,geometry(k)@matrix(r)+p
    k,p,r=grip(i,v)
    yield 'support',geometry('hand_'+k)@matrix(r)+p
    yield 'grip',geometry('hand_right')+RIGHT
    yield 'trigger',geometry('hand_trigger')+add(RIGHT,TRIGGER)
    yield 'pin',pins+PIN[i]
    yield 'sights',sights+(11,0,11)
    yield 'side',side+(5,-4.7,2.55)
def minrad(x):
    return 50*math.sqrt(float(((x[:,1]**2+x[:,2]**2)/x[:,0]**2).min()))
def scan():
    global pins,sights,side
    build()
    pins=np.concatenate([geometry(k) for k in PINS])
    sights=np.concatenate([geometry('prism'+str(j)) for j in range(1,5)])
    side=np.concatenate([geometry('prism'+str(j)) for j in range(5,9)])
    options=[70,65,(65,-3,19,5.7),(65,-4,19,5.7),(65,-5,19,6.5),(65,-6,19,7.5),(68,-6,19,6)]
    options+=[(60,-4,16,4),(56,-4,13,3),(59,-4,13,3.5),(65,-5,14,3.2),(61,-4,14,2.2),(60,-5,10,4)]
    for i in range(3):
        low={a:(100,None,None) for a in options}
        for j in range(101):
            t=j/100
            items=list(sample(i,t))
            k,l,r=grip(i,t)
            for a in options:
                p,rot=receiver(i,t=t,angle=a);m=matrix(rot)
                for n,vs in items:
                    gap=minrad(vs@m+p)
                    if low[a][0]>gap:low[a]=(round(gap,4),t,n)
                for n,loc,elbow in [('sleeve_right',RIGHT,(6,28,-42)),('sleeve_left',l,(6,-25,-42))]:
                    w=np.array(loc)@m+p
                    h,sz=sleeve(w,elbow)
                    gap=minrad(geometry(n)*sz@matrix(h)+w)
                    if low[a][0]>gap:low[a]=(round(gap,4),t,n)
        print(i,low,flush=True)
if __name__=='__main__':scan()

