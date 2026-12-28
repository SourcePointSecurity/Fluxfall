import os
os.environ['OPENBLAS_NUM_THREADS']=os.environ['OMP_NUM_THREADS']=os.environ['MKL_NUM_THREADS']='1'
import numpy as np, wave,sys
from pathlib import Path
from scipy.signal import butter,sosfilt
d=Path(__file__).resolve().parent
m=d/'Content/Audio'
rate=48000
def get(idx):
 return np.fromfile(m/(str(idx)+'.pcm'),dtype='<i2').astype('f8')/32768
def trim(y,n):
 z=y[:int(n*rate)].copy(); l=min(len(z)//8,1920)
 z[-l:]*=np.linspace(1,0,l)
 return z
def add(y,z,t,k=1):
 start=round(t*rate)
 if start>=len(y):return
 y[start:start+len(z)]+=z[:len(y)-start]*k
def ring(modes,secs):
 t=np.arange(int(secs*rate))/rate
 y=sum(g*np.exp(-t/tau)*np.sin(2*np.pi*hz*t) for hz,tau,g in modes)
 return y*np.clip(t/.002,0,1)*np.clip((secs-t)/.08,0,1)
def finish(i,y,rms,peak=.76):
 y[:72]*=np.linspace(0,1,72);y[-1152:]*=np.linspace(1,0,1152)
 y-=y.mean()
 y*=min(peak/abs(y).max(),rms/y.std())
 print(i,'samples',len(y),'active 10ms bins',sum(abs(y).reshape(-1,480).max(1)>.03),'rms',round(y.std(),4))
 assert abs(y).max()<=.761 and y.std()>.038 and abs(y[:1200]).max()>.04
 return np.rint(y*32767).astype('<i2').tobytes()
bag={}
if (m/'581.pcm').exists():
 # A single high-transient knock from the field recording excites
 # a damped, hollow shell bank. Narrow-band wind opens then falls away.
 rng=np.random.default_rng(52750);y=np.zeros(96000)
 knock=trim(get(581),.092);t=np.arange(len(y))/rate
 breeze=sosfilt(butter(3,[560,910],btype='bandpass',fs=rate,output='sos'),rng.standard_normal(len(t)))
 y+=breeze*np.exp(-((t-.71)/.472)**2)*.28
 for start,freq,g in [(0,864,.7),(.094,687,.78),(.407,895,.57),(.784,763,.97),(.851,718,.41),(.976,726,.85),(1.49,791,.33)]:
  add(y,knock,start,.72*g)
  add(y,ring([(freq,.089,.5),(freq*2.718,.043,.29),(freq*4.28,.025,.1)],.43),start,g)
 bag[581]=finish(581,y,.083)
 group=[576,577,578,580,581,582]
else:
 for i in [562,566]:
  y=np.zeros(int(rate*(1.77 if i==562 else 1.94)))
  impact=trim(get(i),.184)
  brass=trim(get(567),.128)
  # The first attack warns at even intervals, the cross accelerates.
  onsets=[0,.665,1.33] if i==562 else [0,.555,.986,1.304,1.547,1.714]
  for k,start in enumerate(onsets):
   freq=318 if i==562 else 781
   add(y,impact,start,.71)
   add(y,brass,start,.11 if i==562 else .46)
   g=.8+.2*k/len(onsets)
   add(y,ring([(freq,.091,.356),(freq*1.365,.057,.209),(freq*3.62,.059,.115)],.38),start,g)
  bag[i]=finish(i,y,.088)
 group=[561,562,563,564,565,566,567,568,569]
out=d/'Polish'/'Content/Audio'
out.mkdir(parents=True,exist_ok=True)
for i,b in bag.items():(out/(str(i)+'.pcm')).write_bytes(b)
with wave.open(str(d/'Polish'/'Cues.wav'),'wb') as w:
 w.setparams((1,2,rate,0,'NONE','none'))
 w.writeframes((b'\0'*23040).join(bag.get(i,(m/(str(i)+'.pcm')).read_bytes())[:2*rate*2] for i in group))
