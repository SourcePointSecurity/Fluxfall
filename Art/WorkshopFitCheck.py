"""Contact checks for every production receiver with all 48 gunsmith parts.
The six couplings are identical across all eight options of each station. Verify
their actual triangle data first, then intersect the initial seating cut and two
off-centre witness planes with the corresponding receiver or magazine.
"""
from pathlib import Path
from PIL import Image
import WorkshopForge as wf
import hashlib
import WorkshopSeat as w
import numpy as np
rows=[[float(x) for x in s.split('{')[1].split('}')[0].split(',')] for s in (w.SOURCE/'WorkshopSeats.inl').read_text().splitlines()[1:]]
kits=[(i,w.N[i]) for i in range(len(rows))]+[(i,'chased_'+w.N[i]) for i in range(5,22)]
overmolds=0
canted=0
for i,key in kits:
 ports,center,sx,sy,sz,length,by,bz,gx,gz,gs,mx,my,foot,mw,md,ax,az,rx,lx,ly,lz,ls,heel,hx,hz,pitch,ua,ub,uc=rows[i]
 out=[]
 full=w.geo(key,'preview')
 frame=w.geo(key,'frame')
 mag=w.geo(key,'mag')
 if i in w.INTEGRAL:
  assert hx>18 and hz<0 and .83<min(ua,ub,uc)<=max(ua,ub,uc)<1.6
  # Contact surfaces must be centered over the existing foregrip along the
  # full reach of the fingers, in local coordinates of the clamshell.
  trial=(frame-[hx,0,hz])@w.axes(pitch).T/[ua,ub,uc]
  for z in (-1.55,0.,1.55):
   sec=w.section(trial,z,2)
   q=sec[(abs(sec[:,0])<2.65)&(abs(sec[:,1])<2.65)]
   assert len(q) and (q.min(axis=0)[:2]<-1.43).all() and (q.max(axis=0)[:2]>1.43).all(),(i,key,z)
  overmolds+=1
 else:assert not any((hx,hz,pitch,ua,ub,uc)),i
 assert heel==w.HEEL.get(i,0),i
 mag=(mag-[mx,my,foot])@w.axes(heel).T
 mx=my=foot=0
 if heel:
  # Probe actual surface contact at the new foot. A glue point on the low
  # corner alone would technically intersect but leave a gap across the heel.
  for z in (0.,.22):
   contact=w.section(mag,z,2)[:,:2]/[2.83*mw,1.91*md]
   assert len(contact) and (contact.min(axis=0)<-.80).all() and (contact.max(axis=0)>.80).all(),(i,key,z)
  canted+=1
 for item,x,y,z,lo,hi in [(0,ports-.61*sx,sy,sz,1.04,2.08),(1,ports-1.58*length,by,bz,1.28,2.39)]:
  sec=np.concatenate([w.section(full,x+bias*(sx if not item else length)) for bias in (0,.34,-.32)])
  if i==21:
   y=z=2.98 if not item else 2.93
   lo=lo*.43+1.58;hi=hi*.43+1.58
  r=np.linalg.norm((sec[:,1:]-[0,center])/[y,z],axis=1)
  good=(r>lo)&(r<hi)
  if not good.any():out.append('%s=%.2f..%.2f'%('mb'[item],r.min() if len(r) else 0,r.max() if len(r) else 0))
 for code,s,x,y,z,a,b,c,d in [('g',frame,gx,0,gz+.27*gs,3.65*gs,1.64*gs,.73*gs,0),('p',mag,mx,my,foot+.06*gs,2.83*mw,1.91*md,.77*gs,2),('s',frame,ax,0,az,1.15*rx,2.26*gs,2.71*gs,2),('l',frame,lx+.83*ls,ly-.34*ls,lz,3.06*ls,.97*ls,1.49*ls,0)]:
  p=[x,y,z]
  sec=np.concatenate([w.section(s,p[axis]+bias*[a,b,c][axis],axis) for axis in range(3) for bias in (0,.86,-.86)])
  q=np.max(abs(sec-p)/[a,b,c],axis=1)
  if not len(q) or q.min()>1:out.append('%s=%.2f'%(code,q.min() if len(q) else 0))
 assert not out,(i,key,out)
print('Physical seats on factory and alternative frames:',len(kits)*6)
assert canted==13 and overmolds==18,(canted,overmolds)
print('Spread contact on',canted,'pitched magazine heels and',overmolds,'integral handles')
def rays(g,u,v):
 d=g.reshape(-1,3,3)[:,:,1:]-[u,v]
 b=np.roll(d,-1,axis=1)
 side=d[:,:,0]*b[:,:,1]-d[:,:,1]*b[:,:,0]
 test=((side.min(axis=1)>=-.0001)|(side.max(axis=1)<=.0001))&(np.abs(side.sum(axis=1))>.0001)
 return test.any()
from functools import lru_cache
@lru_cache(None)
def part(slot,k):return w.geo('fit_'+slot,str(k))
# Keep the stock in front of the near plane at the 38 cm receiver pose.
# The optic axis is at 11 cm. Preserve clearance for raised reticles.
stock_min=min(part('stock',k)[:,0].min() for k in range(1,9))
muzzle_max=max(part('muzzle',k)[:,2].max() for k in range(1,9))
barrel_max=max(part('barrel',k)[:,2].max() for k in range(1,9))
assert len(rows)==len(w.N)==168
for i in range(len(rows)):
 assert rows[i][16]+stock_min*rows[i][18]>-34.5
 assert rows[i][1]+muzzle_max*rows[i][4]<9.5
 assert rows[i][1]+barrel_max*rows[i][7]<9.5
 ports,center,sx,sy,sz,length,by,bz,*rest=rows[i]
 paths=[(0,w.heights.get(i,2.5))]
 if i==19:paths=[(0,4.9)]
 if i==32:paths=[(-2.72,2.5),(2.72,2.5)]
 if i==40:paths=[(-2.25,2.5),(2.25,2.5)]
 if i==21:paths=[(5.1*np.cos(d),5.1*np.sin(d)) for d in np.linspace(0,6.283,25)]
 for j,(slot,y,z) in enumerate([('muzzle',sy,sz),('barrel',by,bz)]):
  bad=[]
  for k in range(1,9):
   g=part(slot,k).copy()
   if i==21:
    radius=np.linalg.norm(g[:,1:],axis=1)
    g[:,1:]*=(.43+1.58/np.maximum(.1,radius))[:,None]
    y=z=2.98 if not j else 2.93
   if any(rays(g,u/y,(v-center)/z) for u,v in paths):bad.append(k)
  assert not bad,(i,slot,round(y,2),round(z,2),bad)

wf.assemble()
wf.check('fit_grip_sleeve',False)
seen=set()
for s in range(6):
    for t in range(1,9):
        key=wf.key(s,t)
        wf.check(key,False)
        seen.add(hashlib.sha256((wf.OUT/(key+'.tri')).read_bytes()).hexdigest())
        anchor=wf.library[key][0]
        assert wf.library[wf.key(s,1)][0]==anchor,(s,t)
assert len(seen)==48
im=Image.open(w.ROOT/'Content/Portraits/Fittings.png')
assert im.size==(2400,960) and im.mode=='RGBA'
alpha=np.asarray(im.getchannel('A'))
for s in range(6):
    for t in range(8):
        y,x=np.where(alpha[s*160:(s+1)*160,t*300:(t+1)*300]>20)
        assert min(x)>8 and max(x)<291 and min(y)>5 and max(y)<154,(s,t,min(x),max(x),min(y),max(y))
        assert .81<max(np.ptp(x)/300,np.ptp(y)/160)<.92
print(f'PASS 48 RGBA atlas cells, {len(seen)} unique meshes, {len(rows)} families, '
      f'{len(kits)} frames, {len(kits)*6:,} physical seats, {len(kits)*len(seen):,} fits')
