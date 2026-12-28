from Studio import *
from scipy.spatial import ConvexHull
import hashlib
counts=json.load(open("counts.json"))
root=Path("../../Content/Models")
def read(path):
 d=np.loadtxt(path)
 assert np.isfinite(d).all() and d.shape[1]==12
 assert d[:,:3].min()>=0 and d[:,:3].max()<=255
 assert path.stat().st_size<8388608
 return d[:,3:].reshape(-1,3,3)
def hull(points):
 points=points.reshape(-1,3);return points[ConvexHull(points).vertices]
def projection(cloud,fit):
 ratio=1280/(2*np.tan(np.radians(28)));step=25/ratio
 tilt=[-12,0,12] if fit else [0]
 az=np.arange(0,360,5)
 pitch,yaw=np.meshgrid(tilt,az)
 offset=np.array([25,(222 if fit else 276)*step,(42 if fit else 57)*step])
 a,b=np.radians(yaw.ravel())+np.arctan2(-offset[1],-offset[0]),np.radians(pitch.ravel())
 sa,ca,sb,cb=np.sin(a),np.cos(a),np.sin(b),np.cos(b);zero=sa*0
 rot=np.array([[ca*cb,-sa,-ca*sb],[sa*cb,ca,-sa*sb],[sb,zero,cb]]).transpose(2,1,0)
 d=(cloud@rot)*step*(3.6 if fit else 3.4)+offset
 x=640+ratio*d[:,:,1]/d[:,:,0];y=360-ratio*d[:,:,2]/d[:,:,0]
 return np.round([x.min(),x.max(),y.min(),y.max()],1)
total=0
out=[]
for k,h in enumerate(names):
 blocks=[];n=0;authored=0
 for i,part in enumerate(parts):
  source=Path('../../Content/Models/deck_'+h+'_'+part+'.tri')
  d=read(source)
  a,b,c=counts[h][i];total+=b;n+=b;authored+=a;assert b==len(d);assert c>=6 if i==0 else c>0
  assert np.linalg.norm(np.cross(d[a:,2]-d[a:,0],d[a:,1]-d[a:,0]),axis=-1).min()>1.e-6
  blocks.append(hull(d))
 orig=read(root/('deck_'+h+'.tri'))
 assert len(orig)==authored,(h,len(orig),authored)
 if k>=10:
  extra=read(root/('lyra_orrery.tri' if k==10 else 'beryl_foundry.tri'))
  r=np.sqrt(np.sum(extra[:,:,1:]**2,axis=2)).max();center=[-28,0,21] if k==10 else [10,-43,15];idx=2 if k==10 else 3
  bounds=np.array([[x,r*np.cos(a),r*np.sin(a)] for x in (extra[:,:,0].min(),extra[:,:,0].max()) for a in np.linspace(0,2*np.pi,36)])+center
  blocks[idx]=np.vstack([blocks[idx],bounds])
 result=[]
 for fit in (0,1):
  clouds=[]
  for t in takes[k,fit,::5]:
   clouds.append(np.vstack([pts@m.T+q for pts,(m,q) in zip(blocks,pose(t))]))
  result.append(projection(hull(np.vstack(clouds)),fit))
 for r,(left,right,top,bottom) in zip(result,[(570,1270,74,534),(550,1270,65,590)]):
  assert r[0]>=left and r[1]<=right and r[2]>=top and r[3]<=bottom,(h,r)
 print(h,n,*result)
 out.append([h,n,authored,*[q.tolist() for q in result]])
json.dump(out,open('Bounds.json','w'))
print(total)


