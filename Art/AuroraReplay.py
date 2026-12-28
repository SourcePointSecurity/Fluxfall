"""Reconstruct the exact receiver-local rig from compressed native probe data."""
import zlib
from AuroraFit import *
F=180
FPS=30
ZOOM=(32,21,18,36,25,21)
def link(row,n):
    i=20+n*10
    show,*q=row[i:i+10]
    pivot,d,r=tuple(q[:3]),tuple(q[3:6]),tuple(q[6:9])
    return add(d,sub(pivot,spin(pivot,r))),r,bool(show)
@lru_cache(None)
def trace():
    table={}
    for l in zlib.decompress((HERE/'AuroraSamples.z').read_bytes()).splitlines():
        values=list(map(float,l.split()))
        i,f=int(values[0])-47,int(values[1])
        assert len(values)==74 and tuple(values[70:])==RELOAD[i]
        table[i,f]=values
    assert len(table)==F*6
    return table
def tpose(i,f):
    data=trace()[i,f][2:12]
    if data[1]>0:data[2]=0
    return data
def pieces(i,f,iron=True):
    row=trace()[i,f]
    ads,t,kick,pump,stroke,cradle,charge,heat,signal,turn=tpose(i,f)
    args=dict(kick=row[4],t=t,full=t<=0 or t>=.76,pump=pump,turn=turn,charge=charge,heat=heat,signal=signal,rare=i in RARE,iron=iron)
    names=list(locations(i,**args))
    slot=0
    for k,p,r,sc in names:
        if k.endswith('_action'):
            assert abs(stroke-p[0])<1.e-5
            p=(stroke,0,0)
        elif k.endswith('_mag'):
            if i!=4:
                x,z,dx,dy,dz,pitch,yaw,roll=row[12:20]
                center=(x,0,z)
                q=(pitch,yaw,roll)
                point=add((dx,dy,dz),sub(center,spin(center,q)))
                assert math.dist(p,point)<2.e-5 and math.dist(q,r)<1.e-5
                p,r=point,q
        elif not k.endswith(('_frame','_iron')):
            if k.endswith('_trigger'):key=3
            else:
                key=4 if slot==3 else slot
                slot+=1
            p2,r2,v=link(row,key)
            if key==3:r=(-12*kick,0,0);p=sub(pivot(k),spin(pivot(k),r))
            assert math.dist(p,p2)<.00013 and math.dist(r,r2)<.00013,(i,f,k,p,p2,r,r2)
            if k.endswith('_tape'):sc=t<=.05 or t>=.70-1e-7
            if k.endswith('_pump'):assert abs(cradle-p2[0])<1.e-5
            assert sc==int(v),(i,f,k,sc,v,t)
            p,r=p2,r2
        yield k,p,r,sc
if __name__=='__main__':
    n=0
    for i in range(6):
        for f in range(1,F+1):
            n+=len(list(pieces(i,f)))
    print('Matched',n,'part samples to native drive and feed')
