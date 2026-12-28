from pathlib import Path
import sys, math, json, re, itertools
import numpy as np
ART=Path(__file__).resolve().parent
ROOT=next(q for q in ART.parents if (q/'Content/Models/diadem_preview.tri').is_file() or (q/'Saved/Nightglass/Integrated/Content/Models/diadem_preview.tri').is_file())
if not (ROOT/'Content/Models/diadem_preview.tri').is_file():ROOT=ROOT/'Saved/Nightglass/Integrated'
M=ROOT/'Content/Models'
FINISH=(ROOT/'Source/Flux/Finish.h').read_text(encoding='utf-8-sig')
NAMES=re.findall(r'TEXT\("(\w+)"\)',FINISH.split('static const TCHAR* Models[]={')[1].split('};')[0])
# Preserve receiver indices 39..43 for the original five frames.
NAMES=NAMES[:39]
NAMES[:5]=['kestrel','courier','reed','ox','kite']
NAMES+=['rifle','pistol','shotgun','lmg','smg']
NAMES+=['sundog','chasm','bellvine','krait']
NAMES+=['bobbin','ratchet','accord','shrike']
AURORA=['fanlight','tapper','stoker','longspur','cicada','tine']
STORM=['mainspring','turnstile','crosstie','palisade']
NAMES+=AURORA+STORM
S={"kestrel":[16,1,12,-4,2.7,1],"recurve":[-8,1,-0.4,-4.52,2,0.88],"duet":[13,0.78,10,-3.6,1.9,0.81],"hailstone":[5,1,11,-6.54,3.62,1],"shiver":[-8,1,8,-3.96,2.4,1],"diadem":[6,1,6,-4.45,2.6,1]}
def read(k):
 paths=(ART.parent/'Content/Models',M,ROOT/'Saved/Ironwork/Guns/Content/Models',ROOT/'Saved/Lodestar/Foundry/Content/Models')
 p=next((d/(k+'.tri')for d in paths if (d/(k+'.tri')).is_file()),None)
 if not p:raise FileNotFoundError(k)
 return np.loadtxt(p,dtype=np.float64)[:,3:].reshape((-1,3,3))
def maxz(t,a,w=4):
 m=t.min(axis=1);x=t.max(axis=1)
 idx=(m[:,0]<a+w)&(x[:,0]>a-w)&(m[:,1]<2.67)&(x[:,1]>-2.67)
 if not idx.any():return 0
 return x[idx,2].max()
def report():
 for i,n in enumerate(NAMES):
  t=read(n+'_preview')
  top=18 if i in (5,9,13,20) else 11
  print(f'{i:2} {n:<10}',*['%2.0f'%j for j in (t[:,:,0].min(),t[:,:,0].max(),t[:,:,1].min(),t[:,:,2].max())], top,' '.join('%4.1f'%maxz(t,j) for j in range(-12,37,4)))
if __name__=='__main__' and '--report' in sys.argv:
 report()

import functools
HAND=(ROOT/'Source/Flux/HandRig.cpp').read_text(encoding='utf-8-sig')
REST=re.findall(r'{Rig::(\w+),FVector\(([^)]+)\),FRotator\(([^)]+)\),Rig::',HAND)
TRAVEL=[3.8,3.16]+[0]*11+[6,4.5,3,5,6,5,7,6,3,4,6,5,8]+[6,4.5,5,3,3.6,4.4,3.2,4.7,4.2,3.8,4.2,6.44,2.38,0,0]
TRAVEL=TRAVEL[:39]+[0]*5+[4.6,4.9,4.4,5.6]
TRAVEL+=[5.8,4.9,6.1,3.7]
TRAVEL+=[4.1,4.9,3.5,4.98,4.5,3.1]
TRAVEL+=[3.04,1.4,5.05,4.09]
TRAVEL[2:5]=[6.4,5.2,3.2]
SUPPORT={'reed':('Cradle','32,-8.51,-5.495','0,0,0'),
         'ox':('Cradle','32,-8.415,-4.86','0,0,0'),
         'kite':('Vertical','16.58,-5.99,-7.07','-2,0,0')}
SUPPORT.update(sundog=SUPPORT['kite'],chasm=SUPPORT['reed'],bellvine=SUPPORT['ox'],krait=SUPPORT['ox'])
SUPPORT.update(bobbin=SUPPORT['ox'],ratchet=SUPPORT['reed'],accord=SUPPORT['ox'],
               shrike=('Pair','-5.88,-7.18,-7.93','0,0,0'))
SUPPORT.update(fanlight=SUPPORT['ox'],tapper=SUPPORT['reed'],stoker=SUPPORT['ox'],
               longspur=SUPPORT['ox'],cicada=SUPPORT['ox'],tine=SUPPORT['shrike'])
SUPPORT.update({n:SUPPORT['shrike' if n=='turnstile' else 'ox'] for n in STORM})
S.update({n:[11,1,5,-4.7,2.55,1] for n in SUPPORT})
S['ox'][3]=-4.8
def rotation(p,y,r):
 p,y,r=np.radians([p,y,r])
 sp,cp=np.sin(p),np.cos(p)
 sy,cy=np.sin(y),np.cos(y)
 sr,cr=np.sin(r),np.cos(r)
 return np.array([[cp*cy,cp*sy,sp],[sr*sp*cy-cr*sy,sr*sp*sy+cr*cy,-sr*cp],[-(cr*sp*cy+sr*sy),sr*cy-cr*sp*sy,cr*cp]])
def point(row):return np.array([float(x.replace('f','')) for x in row.split(',')])
def target(i):return 18 if i in (5,9,13,20) else 11
class Section:
 def __init__(self,raw,d=0):
  self.raw=raw
  self.l=raw.min(axis=1)
  self.h=raw.max(axis=1)
  self.d=d
 def bound(self,p,w,b,z,side):
  j=2 if side else 1
  far=p+w+self.d
  test=(self.l[:,0]<far)&(self.h[:,0]>p-w)&(self.l[:,j]<z+b)&(self.h[:,j]>z-b)
  if not test.any():return 100 if side else -100
  return self.l[test,1].min() if side else self.h[test,2].max()
 def port(self,p,w,b,z,side):
  j=2 if side else 1
  far=p+w+self.d
  test=(self.l[:,0]<far)&(self.h[:,0]>p-w)&(self.l[:,j]<z+b)&(self.h[:,j]>z-b)
  if not test.any():return 100 if side else -100
  idx=1 if side else 2
  best=100 if side else -100
  combine=min if side else max
  for t in self.raw[test]:
   if (combine(t[:,idx])-best)*(1 if side else -1)>=0:continue
   t=list(t)
   for k,x,s in [(0,p-w,1),(0,far,-1),(j,z-b,1),(j,z+b,-1)]:
    clipped=[]
    for h,y in enumerate(t):
     a=t[h-1]
     da=(a[k]-x)*s;dy=(y[k]-x)*s
     if da*dy<0:clipped.append(a+(y-a)*da/(da-dy))
     if dy>=0:clipped.append(y)
    t=clipped
    if not t:break
   if t:best=combine(best,combine(v[idx] for v in t))
  return best
def assemblies(i,n):
 gun=Section(read(n+'_preview'))
 frame=Section(read(n+'_frame'))
 geom=[gun]
 if TRAVEL[i]:
  geom.append(Section(read(n+'_action'),TRAVEL[i]))
 if i!=35:
  kind,p,r=SUPPORT[n] if n in SUPPORT else REST[i if i<39 else i-39]
  geom.append(Section(read('hand_'+kind.lower())@rotation(*point(r))+point(p)))
 geom.append(Section(read('hand_right')+[-6,4,-9]))
 if n in AURORA:
  # Check the moving shoulders, sight line, signature kits and the sliding support.
  from AuroraForge import locations
  for v in np.linspace(0.,1.,7):
   for k,p,r,sc in locations(i-52,kick=v,pump=v,charge=v,turn=v,heat=v,signal=v,rare=True):
    if sc and not k.endswith(('_frame','_mag','_action','_iron')):
     geom.append(Section(read(k)@rotation(*r)+p))
  if n=='tapper':geom.append(Section(read('hand_cradle')+[25.6,-8.51,-5.495]))
 elif n in STORM:
  # Actuator positions sampled from the same C++ path that drives the game.
  from AfterstormReplay import parts as drive
  for f in (13,15,18,39,42,55,65,67,71,84,109,116,130,152):
   for k,p,r in drive(i-58,f):
    if k not in ('frame','mag','iron','action'):geom.append(Section(read(n+'_'+k)@rotation(*r)+p))
 elif i>=48:
  # Check all moving mechanisms against each fixed saddle across the shot and reload.
  for key in sorted((ART.parent/'Content/Models').glob(n+'_*.tri')):
   part=key.stem[len(n)+1:]
   if part not in ('pump','cam','shuttle','spindle','roller','cover','belt','trigger','fin_l','fin_r'):continue
   raw=read(n+'_'+part)
   if part in ('pump','shuttle'):
    geom.append(Section(raw,6.4 if part=='pump' else 4.8))
   elif part=='belt':
    geom.append(Section(raw+[0,0,2.2]))
   else:
    q,r={'cam':((49,0,2.5),(0,0,180)),'spindle':((48,0,2.5),(0,0,90)),
         'roller':((12.25,-5,1),(0,0,60)),'cover':((20.25,0,5),(-50,0,0)),
         'trigger':((2.5,0,.5),(-12,0,0)),'fin_l':((18,-3,2.5),(0,-34,0)),
         'fin_r':((18,3,2.5),(0,34,0))}[part]
    for u in np.linspace(.05,1.,20):
     geom.append(Section((raw-q)@rotation(*(u*np.array(r)))+q))
 return gun,frame,geom

def survey(i,n):
 gun,frame,geo=assemblies(i,n)
 fixed=n in S
 if i==21:
  # all barrels revolve around the x axis, keep the base clear of their rear faces
  x0=geo[1].l[:,0].min()-TRAVEL[i]
 else:x0=45.
 def probe(y,w,b,z,side):return (min if side else max)(q.bound(y,w,b,z,side) for q in geo)
 rails=[]
 for s in (1,.94,.87,.82,.76,.71,.66):
  shoe=target(i)-2.9*s
  for a in range(-12,38):
   if a+4*s>x0:continue
   cap=probe(a,4*s,2.65*s,0,False)
   if cap+.155>shoe:continue
   mount=frame.bound(a,.55,.8,0,False)
   if mount<4 or mount>=shoe or mount<-3:continue
   rails.append((abs(a-10)*.038+(1-s)*6.+(shoe-mount)*.38,a,s))
 flanks=[]
 for x in range(-5,20):
  if x+4.1>x0:continue
  for z in (1.7,2.45,3.3,4.2,1,5.,.3):
   for h in (1,.92,.85,.77):
    flank=frame.bound(x,.7,.65,z,True)
    if not -10<flank<-1:continue
    y=probe(x,h*4.1,h*2.45,z,True)-.23
    if y<-11:continue
    flanks.append(((flank-y)*.9+abs(x-9)*.046+abs(z-2.7)*.13+(1-h)*2.6-.33*y,x,y,z,h))
 if fixed:a,s,x,y,z,h=S[n]
 else:
  if not rails or not flanks: print('No seat',i,n,len(rails),len(flanks));return
  rails.sort();flanks.sort()
  _,a,s=min((g+.7*(max(0,shoe-frame.port(a,.55,.8,0,False))) ,a,s) for g,a,s in rails[:18] for shoe in [target(i)-2.9*s])
  _,x,y,z,h=min((g+max(0,frame.port(x,.7,.65,z,True)-y),x,y,z,h) for g,x,y,z,h in flanks[:32])
  y=round(min(t.port(x,h*4.1,h*2.45,z,True) for t in geo)-.22,3)
 shoe=target(i)-2.9*s
 top=frame.port(a,.55,.8,0,False)
 flank=frame.port(x,.7,.65,z,True)
 actual=gun.port(a,.55,.8,0,False)
 current=gun.port(x,.7,.65,z,True)
 elbow=min(t.port(x,h*4.1,h*2.45,z,True) for t in geo)-y
 space=shoe-max(t.port(a,4*s,2.65*s,0,False) for t in geo)
 return [a,s,x,y,z,h,round(top,3),round(flank,3),round(space,3),round(elbow,3),round(actual-top,3),round(current-flank,3)]
def batch():
 table={}
 print(' id name         optic     coupler          mounting     clearances      overhang')
 for i,n in enumerate(NAMES):
  t=survey(i,n)
  if t:
   table[n]=t
   print(f'{i:3} {n:<10}',*t,flush=True)
 if '--json' in sys.argv:print(json.dumps(table))
if __name__=='__main__' and '--solve' in sys.argv:batch()

# Freeze solved seats for deterministic packaging and fitting artists' manual
# corrections. A slide-mounted rail has its own frame of reference; find its
# surface on the moving assembly. The receiver still needs swept clearance.
FITS={"kestrel":[16,1,12,-4,2.7,1,6.699,-3.302],
"courier":[5,0.87,9,-3.272,3.3,1,8.296,-3.052],
"shotgun":[10,1,18,-3.395,1.7,1,6.225,-3.165],
"lmg":[15,1,6,-4.116,4.2,1,6.7,-3.896],
"smg":[15,1,0,-3.51,1.7,1,6.7,-3.29],
"sniper":[18,0.87,10,-3.316,2.45,1,15.13,-3.06],
"ak":[10,1,10,-3.316,1,1,7.36,-3.06],
"revolver":[16,1,15,-3.06,2.45,0.85,7.75,-2.84],
"scatter":[10,1,1,-5.44,2.45,1,6.5,-5.22],
"coil":[14,1,9,-4.115,2.45,1,14.4,-3.895],
"rotary":[10,1,9,-4.785,5,1,6,-4.565],
"vector":[10,1,9,-3.63,2.45,1,7.325,-3.41],
"pulse":[10,1,9,-4.325,2.45,1,6.71,-4.105],
"lance":[20,0.53,16,-3.99,2.45,1,16.13,-3.77],
"hammer":[5,1,10,-6.26,2.45,1,6.51,-6.04],
"fang":[14,1,-1,-3.773,3.3,1,7.165,-3.5],
"cannon":[10,1,6,-4.995,5,1,7.165,-4.775],
"prism":[12,1,1,-4.29,1.7,1,7.165,-4.07],
"vortex":[28,1,9,-4.759,5,1,7.8,-4.529],
"breaker":[10,1,9,-6.89,2.45,1,7.945,-6.67],
"needle":[16,0.76,6,-4.088,2.45,0.92,15.61,-3.868],
"cyclone":[10,1,0,-5,4.2,0.92,7.165,-4.78],
"bullpup":[10,1,7,-4.835,2.45,1,6.63,-4.615],
"breach":[-3,0.94,6,-5.14,2.45,0.92,7.465,-4.92],
"ion":[16,1,8,-4.683,2.45,1,6.87,-4.421],
"harpoon":[15,1,-2,-4.295,0.3,1,6.65,-4.045],
"recurve":[-8,1,-0.4,-4.52,2,0.88,6.48,-3.855],
"rampart":[10,1,15,-4.38,2.45,1,6.725,-4.16],
"dynamo":[-12,1,11,-5.708,3.3,1,7.315,-5.424],
"skipper":[-10,1,3,-4.902,3.3,1,7.215,-4.682],
"cadence":[8,1,9,-3.285,1,1,7.475,-2.99],
"bellows":[12,1,-5,-4.66,4.2,1,7.635,-4.403],
"cleaver":[-6,1,8,-5.765,2.45,1,7.445,-5.545],
"trident":[-6,1,8,-3.955,2.45,1,7.26,-3.735],
"pitch":[10,1,7,-6.175,3.3,1,7.93,-5.955],
"duet":[13,0.78,10,-3.6,1.9,0.81,8.317,-3.428],
"hailstone":[5,1,11,-6.54,3.62,1,7.221,-5.985],
"shiver":[-8,1,8,-3.96,2.4,1,7.023,-3.595],
"diadem":[6,1,6,-4.45,2.6,1,7.285,-3.89],
"rifle":[15,1,10,-3.316,2.45,1,6.7,-3.06],
"pistol":[10,1,10,-3.316,2.45,1,6.225,-3.06]}
FITS.update({"reed":[11,1,5,-4.7,2.55,1,7.28,-4.081],
"ox":[11,1,5,-4.8,2.55,1,7.28,-4.081],
"kite":[11,1,5,-4.7,2.55,1,7.28,-4.081],
"sundog":[11,1,5,-4.7,2.55,1,7.28,-4.081],
"chasm":[11,1,5,-4.7,2.55,1,7.28,-4.081],
"bellvine":[11,1,5,-4.7,2.55,1,7.28,-4.081],
"krait":[11,1,5,-4.7,2.55,1,7.28,-4.081]})
FITS.update({n:[11,1,5,-4.7,2.55,1,7.28,-4.081] for n in ('bobbin','ratchet','accord','shrike')})
FITS.update({n:[11,1,5,-4.7,2.55,1,7.28,-4.245] for n in AURORA+STORM})
SLIDING={'duet','cadence','courier','diadem'}
def compiled():
 lines=['// Generated by Art/PrismSeat.py. One logical seat per rig, legacy receivers at indices 39..43.']
 assert len(set(NAMES))==len(NAMES) and set(FITS)==set(NAMES)
 for i,n in enumerate(NAMES):
  a,s,x,y,z,h,top,side=FITS[n]
  items=[a,target(i),s,top,x,y,z,h,side]
  lines.append('    {'+', '.join('%.4f'%u for u in items)+(', true' if n in SLIDING else ', false')+'}, // '+str(i)+' '+n)
 return '\n'.join(lines)+'\n'
def check():
 floors=[]
 for i,n in enumerate(NAMES):
  gun,frame,geo=assemblies(i,n)
  a,s,x,y,z,h,top,side=FITS[n]
  shoe=target(i)-2.9*s
  if n in SLIDING:
   offset=TRAVEL[i]/2
   slide=Section(read(n+'_action'))
   cap=slide.port(a,4*s,2.65*s,0,False)
   bridge=slide.port(a,.55,.8,0,False)
   fixed=frame.port(a-offset,4*s+offset,2.65*s,0,False)
   clearance=shoe-max(cap,fixed)
   assert bridge-.32>frame.port(a-offset,1.35*s+offset,1.03*s,0,False),n
  else:
   clearance=shoe-max(t.port(a,4*s,2.65*s,0,False) for t in geo)
   bridge=frame.port(a,.55,.8,0,False)
  flank=frame.port(x,.7,.65,z,True)
  if n in AURORA+STORM:flank-=.164  # Shallower coupler recess clears the sliding shuttle.
  edge=min(t.port(x,h*4.1,h*2.45,z,True) for t in geo)-y
  assert clearance>.130 and edge>.15,(n,clearance,edge)
  assert abs(top-bridge)<.002 and abs(side-flank)<.002,(n,bridge,top,flank,side)
  assert .04<shoe-top<2.5 and .01<side-y<1.9,(n,shoe-top,side-y)
  floors.append((clearance,edge))
 print('Accepted',len(floors),'rail and coupler seats,',len(SLIDING),'sliding. Minimum clearance in cm',*[round(min(c),3) for c in zip(*floors)])
if __name__=='__main__' and '--solve' not in sys.argv and '--report' not in sys.argv:
 check()
 include=ART.parent/'Source/Flux/PrismSeats.inl'
 if '--generate' in sys.argv:include.write_bytes(compiled().encode('ascii'))
 assert include.read_text(encoding='utf-8-sig')==compiled()

