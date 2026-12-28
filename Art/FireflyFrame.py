"""Asset, support and FlightDeck projection checks using the packed poses."""
import os,sys
for k in ('OMP_NUM_THREADS','OPENBLAS_NUM_THREADS','MKL_NUM_THREADS'):os.environ[k]='1'
sys.dont_write_bytecode=True
from FireflyMotion import *
from collections import Counter
import numpy as np
def inspect(name):
    tr=np.loadtxt(OUT/(name+'.tri'))
    color=tr[:,:3].astype(int)
    light=bytes.fromhex(colors(themeof(name))['lamp'])
    assert np.any(np.all(color==list(light),axis=1)) or name.endswith(('_thigh_l','_thigh_r')) or name in ('rill_upper_l','rill_lower_r','rill_lower_l'),name
    q=tr[:,3:].reshape(-1,3,3)
    assert np.isfinite(q).all()
    assert np.min(np.linalg.norm(np.cross(q[:,2]-q[:,0],q[:,1]-q[:,0]),axis=1))>1e-6
    for label,m,v,fs in models[name]:
        edges=Counter((x,y) for a in fs for x,y in zip(a,a[1:]+a[:1]))
        assert all(edges[j,i]==edges[i,j]==1 for i,j in edges)
        assert sum(dot(v[f[0]],cross(v[f[j]],v[f[j+1]])) for f in fs for j in range(1,len(f)-1))>0
    return np.unique(q.reshape(-1,3),axis=0),len(q),len(set(map(tuple,color)))
def tr(points,t):
    p,q=t
    return np.array(p)+points@np.array([spin(q,v)for v in (X,Y,Z)])
def inspect_deck(i,data):
    name=roster[i].lower()
    namekeys=[key(i,j) for j in range(11)]+[name+'_stand']
    bounds=[]
    for t in range(24):
        pose=world(sample(i,0,t/24))
        pose[0]=A,I # torso is mounted on the display component itself
        q=np.vstack([tr(data[k][0],trf) for k,trf in zip(namekeys,pose[:11]+[(A,I)])])
        for settle in [0,1]:
            step=50*math.tan(radians(28))/1280
            scale=step*(3.4-.18*settle)
            center=(25,step*276,step*(57-settle*9))
            for look in range(0,360,15):
                angle=degrees(atan2(center[1],25))+180+look+9*settle
                v=tr(q*scale,(center,quat(0,angle)))
                pix=(v[:,1:]/v[:,0:1])*[25/step,-25/step]+[640,360]
                bounds.extend([pix.min(0),pix.max(0)])
                assert min(v[:,0])>15
    left,top=np.min(bounds,axis=0);right,bottom=np.max(bounds,axis=0)
    print(name,'deck geometry',sum(data[k][1]for k in namekeys),'faces',sum(data[k][2]for k in namekeys),'sections. Projected min/max',np.round([left,top,right,bottom],1))
    assert left>0 and top>0 and right<1280 and bottom<720
def inspect_motion(i,data):
    for m in [1,2]:
        low=[];length=[]
        for k in range(240):
            t=k/240
            pose=world(sample(i,m,t))
            low.append(min(tr(data[key(i,j)][0],pose[j])[:,2].min()for j in (14,17)))
            length.append(np.linalg.norm(sub(pose[2][0],pose[3][0])))
            if i==0:
                assert np.linalg.norm(sub(apply(pose[8],(-14,38,16)),pose[9][0]))<.04
            assert all(abs(dot(q,q)-1)<1e-5 for p,q in pose)
        print(roster[i],m,'support Z range',round(min(low),3),round(max(low),3))
        assert min(low)>-.25 and max(low)<(7 if i==0 and m==1 else .15)
        assert 23.99<min(length)and max(length)<24.01
if __name__=='__main__':
    build()
    data={n:inspect(n)for n in models}
    for i in range(2):
        inspect_deck(i,data);inspect_motion(i,data)
        assert data[key(i,14)][1:]==data[key(i,17)][1:]
    print('PASS 40 meshes / 960 floor poses / 2,304 deck views')
