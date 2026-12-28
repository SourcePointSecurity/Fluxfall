"""Offline projected sight and motion checks. Self-contained CPU triangle raster."""
import os
os.environ['OMP_NUM_THREADS']=os.environ['OPENBLAS_NUM_THREADS']='1'
from Assign import *
import numpy as np
from PIL import Image
from pathlib import Path
from math import pi,cos,sin
import json
par=[0,0,1,1,1,2]
pivot=np.array([(0,0,0),(0,0,-50),(0,0,1),(0,-24,-17),(0,24,-17),(16,34,26)])
takes=np.loadtxt('takes.txt')[:,3:].reshape(12,2,-1,6,4)
def pose(take):
 out=[]
 for i,(pitch,yaw,roll,lift) in enumerate(take):
  p,y,r=np.radians([-pitch,yaw,-roll])
  m=np.array([[cos(y),-sin(y),0],[sin(y),cos(y),0],[0,0,1]])@np.array([[cos(p),0,sin(p)],[0,1,0],[-sin(p),0,cos(p)]])@np.array([[1,0,0],[0,cos(r),-sin(r)],[0,sin(r),cos(r)]])
  t=pivot[i]-m@pivot[i]+[0,0,lift]
  if i:r,q=out[par[i]];m,t=r@m,r@t+q
  out.append((m,t))
 return out
def render(k,frame,rot,wh=512):
 colors=[];polys=[]
 for i,(m,q) in enumerate(pose(takes[k,0,frame])):
  data=np.loadtxt('../../Content/Models/deck_'+names[k]+'_'+parts[i]+'.tri')
  colors.append(data[:,:3]);polys.append(data[:,3:].reshape(-1,3,3)@m.T+q)
 if k>=10:
  m,q=pose(takes[k,0,frame])[2 if k==10 else 3]
  extra=Path('../../Content/Models')/('lyra_orrery.tri' if k==10 else 'beryl_foundry.tri')
  if extra.exists():
   data=np.loadtxt(extra);colors.append(data[:,:3]);polys.append((data[:,3:].reshape(-1,3,3)+([-28,0,21] if k==10 else [10,-43,15]))@m.T+q)
 mesh=np.vstack(polys);rgb=np.vstack(colors)
 y=np.radians(rot);p=np.radians(4)
 mesh=mesh@np.array([[cos(y),sin(y),0],[-sin(y),cos(y),0],[0,0,1]])@np.array([[cos(p),0,-sin(p)],[0,1,0],[sin(p),0,cos(p)]])
 mesh[:,:,[1,2]]=mesh[:,:,[1,2]]*[1,-1];norm=np.cross(mesh[:,1]-mesh[:,0],mesh[:,2]-mesh[:,0]);norm/=np.maximum(np.linalg.norm(norm,axis=1,keepdims=True),1.e-7)
 light=np.maximum(norm@[.74,-.39,-.57],0);edge=np.maximum(norm@[-.45,.79,-.41],0)
 col=rgb*(.54+.61*light+.31*edge)[:,None]+(97*light**26+112*edge**14)[:,None]
 col[(rgb[:,0]==255)&(rgb[:,1]<65)]=[255,100,147]
 col=col.clip(0,255).astype('uint8')
 mesh[:,:,1:]=mesh[:,:,1:]*wh/130+wh*.5
 low=np.floor(mesh[:,:,1:].min(axis=1)).clip(0,wh-1).astype(int);hi=np.ceil(mesh[:,:,1:].max(axis=1)).clip(0,wh-1).astype(int)
 bg=np.zeros((wh*wh,3),np.uint8);bg[:]=[14,25,39];z=np.full(wh*wh,-999.)
 for start in range(0,len(mesh),600):
  s=slice(start,start+600);x,y=low[s].T;w,h=(hi[s]-low[s]+1).T
  size=w*h;i=np.repeat(np.arange(len(x)),size);j=np.arange(size.sum())-(np.cumsum(size)-size)[i]
  a=x[i]+j%w[i];b=y[i]+j//w[i];t=i+start
  u=mesh[s][:,0];v=mesh[s][:,1]-u;l=mesh[s][:,2]-u
  d=(v[:,1]*l[:,2]-l[:,1]*v[:,2]);d[np.abs(d)<1.e-9]=1.e-9
  ax=a+.5-u[i,1];by=b+.5-u[i,2]
  v1=(ax*l[i,2]-by*l[i,1])/d[i];v2=(by*v[i,1]-ax*v[i,2])/d[i]
  bit=(v1>=0)&(v2>=0)&(v1+v2<=1);pixel=(b*wh+a)[bit];depth=(u[i,0]+v1*v[i,0]+v2*l[i,0])[bit]
  np.maximum.at(z,pixel,depth);front=z[pixel]==depth;bg[pixel[front]]=col[t[bit][front]]
 return bg.reshape(wh,wh,3)
if __name__=='__main__':
 import sys
 angle=int(sys.argv[1]) if len(sys.argv)>1 else -26
 width=336
 image=np.zeros((3*width,4*width,3),np.uint8)
 for i in range(12):
  x,y=i%4*width,i//4*width
  image[y:y+width,x:x+width]=render(i,22,angle,width)
 Image.fromarray(image).save('Studio'+str(angle)+'.png')


