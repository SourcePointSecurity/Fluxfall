"""Small deterministic Foley synthesizer shared by the two assembly books.

Resonant housings, friction bands, compressed-air snaps, grit and stops.
The project consumes mono 48 kHz signed little-endian PCM without a header.
"""
from pathlib import Path
import hashlib,wave
import numpy as np
from scipy.signal import butter,sosfilt,iirpeak,lfilter

RATE=48000
ROOT=Path(__file__).resolve().parents[1]
BANK=ROOT/'Content'/'Audio'
CHECK=ROOT/'Saved'/'AtelierChecks' if (ROOT/'Flux.uproject').is_file() else ROOT/'QA'/'Study'
PI=np.pi
def normalize(x):
    return x/max(.00001,float(np.std(x)))

class Foley:
    def __init__(self,cue,length):
        self.index=cue;self.length=length
        self.rng=np.random.default_rng(24899+719*cue)
        self.mix=np.zeros(round(length*RATE))
    def room(self,at,length):
        start=round(at*RATE)
        end=min(len(self.mix),start+round(length*RATE))
        assert end-start>24 and start>=0,(self.index,at,length,self.length)
        return self.mix[start:end],np.arange(end-start)/RATE
    def hiss(self,at,length,lo,hi,amp,rise=.00042,decay=.25,flutter=0):
        y,t=self.room(at,length)
        n=self.rng.normal(size=len(t))
        band=butter(2,[lo,min(hi,14600.)],btype='bandpass',output='sos',fs=RATE)
        shape=np.minimum(1,t/rise)*np.exp(-t/(length*decay))
        if flutter:shape*=.66+.34*np.sin((1.+.11*t)*2*PI*flutter*t)
        y+=normalize(sosfilt(band,n))*amp*shape
    def strike(self,at,length,hz,amp,rough=1.,hardness=.57):
        y,t=self.room(at,length)
        n=self.rng.normal(size=len(t))
        # One short impulse, followed by a jittering, rapidly damped plate.
        n[0]+=18.5*hardness
        n*=np.exp(-t/(.0024+rough*.0021))
        a=0.
        for k,gain in ((1.,1.),(1.81+.17*rough,.43),(3.18+.24*hardness,.19)):
            f=min(15100.,k*hz)
            b,c=iirpeak(f,4+hardness*13.+k*rough*6.,fs=RATE)
            a+=gain*normalize(lfilter(b,c,n))
        y+=amp*normalize(a)*np.sqrt(min(.018,length)/length)*np.minimum(1,t/.00031)*np.exp(-t/(length*.42))
    def zip(self,at,length,begin,end,amp,rate=0.,grain=.06,rise=.0017,slope=.72):
        y,t=self.room(at,length)
        flex=np.power(np.clip(t/length,0,1),slope)
        freq=begin+(end-begin)*flex
        bounce=1+grain*np.sin(2*PI*t*rate) if rate else 1
        noise=self.rng.normal(size=len(t))
        frac=normalize(sosfilt(butter(2,1270.,fs=RATE,output='sos'),noise))
        ph=np.cumsum(freq*(bounce+grain*frac))*(2*PI/RATE)
        shape=np.minimum(1,t/rise)*(1.-np.minimum(t/length,1.))**2.35
        grain=.137*np.sin(2.134*ph+.46*frac)+.064*np.sin(4.019*ph)
        y+=amp*(np.sin(ph)+grain)*shape
    def grit(self,at,span,count,hz,amp):
        for t in np.sort(self.rng.uniform(0,span,size=count)):
            self.strike(at+t,.014,hz*self.rng.uniform(.65,1.38),amp*self.rng.uniform(.42,1.2),.8,.45)
    def ratchet(self,at,span,count,hz,amp,direction=1):
        for n in range(count):
            k=n/max(1,count-1)
            t=k**(1.4 if direction>0 else .72)
            self.strike(at+span*t,.022,hz*(1.2-.265*k),amp*(.8+.21*(n%2)),.7,.69)
    def print(self,target,ceiling=.68):
        x=self.mix.copy()
        for lag,amount in ((.0061,.148),(.0145,-.116),(.024,.073)):
            n=round(RATE*lag)
            x[n:]+=self.mix[:-n]*amount
        x=sosfilt(butter(2,[49.,14200.],btype='bandpass',output='sos',fs=RATE),x)
        x[:23]*=np.linspace(0,1,23)
        x[-529:]*=np.linspace(1,0,529)**1.56
        for n in range(3):x=ceiling*np.tanh(normalize(x)*target/ceiling)
        return np.rint(x*32767.).astype('<i2').tobytes()

class Bank:
    def __init__(self,write=False,preview=False):
        self.write=write;self.preview=preview
        self.sigs=set();self.items={};self.stats=[]
        if write:BANK.mkdir(exist_ok=True,parents=True)
    def record(self,item,target,ceiling=.68):
        raw=item.print(target,ceiling)
        path=BANK/f'{item.index}.pcm'
        if self.write:path.write_bytes(raw)
        assert path.read_bytes()==raw,(item.index,'stale Foley')
        a=np.frombuffer(raw,dtype='<i2').astype(float)/32768
        peak=abs(a).max();rms=a.std()
        sig=hashlib.sha256(raw).digest()
        hit=np.flatnonzero(abs(a)>.1*peak)[0]/RATE
        assert a[0]==a[-1]==0 and abs(a.mean())<.002,(item.index,'ends')
        assert peak<ceiling+.001 and peak>.13 and hit<.04,(item.index,peak,hit)
        assert .875*target<rms<1.06*target,(item.index,rms,target)
        assert item.index not in self.items and sig not in self.sigs
        self.sigs.add(sig);self.items[item.index]=raw
        self.stats.append((peak,rms,hit))
    def finish(self,first,count,sets,name):
        assert sorted(self.items)==list(range(first,first+count))
        if self.preview:
            CHECK.mkdir(exist_ok=True,parents=True)
            with wave.open(str(CHECK/(name+'.wav')),'wb') as w:
                w.setparams((1,2,RATE,0,'NONE','not compressed'))
                for i in sets:
                    for role in (0,2,3,1):
                        w.writeframes(self.items[first+4*i+role])
                        w.writeframes(b'\0'*(RATE//2 if role==1 else RATE//5))
        low=np.min(self.stats,axis=0);high=np.max(self.stats,axis=0)
        size=sum(map(len,self.items.values()))
        print(f'PASS {count} original 48 kHz cues, {size:,} bytes, RMS {low[1]:.4f}–{high[1]:.4f}, peak {high[0]:.3f}, maximum onset {high[2]*1000:.1f} ms.')
