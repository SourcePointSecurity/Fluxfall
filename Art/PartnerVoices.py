"""Deterministic mechanical voice effects for five deployed companions.

The game consumes 48 kHz, signed 16-bit mono. Cues are in summon, preparation,
assist release and promotion order. These are motor envelopes, resonating
housings, breaths, valves and contact sounds. No samples or music required.
"""
from pathlib import Path
from scipy.signal import butter,sosfilt,iirpeak,lfilter
import numpy as np
import hashlib,sys,wave

RATE=48000
HOME=Path(__file__).resolve().parents[1]
BANK=HOME/'Content'/'Audio'
NAMES=('Rime','Brim','Fin','Mica','Lux')
SPANS=((.64,.33,.53,.71),(.68,.33,.54,.66),(.67,.33,.61,.73),(.66,.33,.57,.68),(.64,.33,.51,.72))
POWER=(.055,.043,.063,.052)
TAU=np.pi*2
def unit(signal):
    return signal/max(float(np.std(signal)),.00001)
def band(noise,lo,hi):
    return unit(sosfilt(butter(3,[lo,hi],fs=RATE,btype='bandpass',output='sos'),noise))
def resonance(x,hz,quality):
    b,a=iirpeak(hz,quality,fs=RATE)
    return unit(lfilter(b,a,x))

class Motor:
    def __init__(self,index,event):
        self.rng=np.random.default_rng(27717+41*index+event)
        self.size=round(RATE*SPANS[index][event])
        self.mix=np.zeros(self.size)
    def block(self,at,length):
        first=round(at*RATE)
        n=min(self.size-first,round(length*RATE))
        assert n>=8,(at,length,n)
        time=np.arange(n)/RATE
        progress=time/max(.0001,time[-1])
        return self.mix[first:first+n],time,progress,self.rng.standard_normal(n)
    def puff(self,at,length,lo,hi,gain,attack=.006,rate=0,shape=.41):
        out,t,p,n=self.block(at,length)
        movement=.67+.33*np.sin(TAU*t*(rate+.21*np.sin(t*18))) if rate else 1.
        out+=band(n,lo,hi)*np.minimum(1.,t/attack)**1.6*movement*np.exp(-p/shape)*gain
    def click(self,at,gain,hz,fast=.018):
        out,t,p,n=self.block(at,fast*5)
        edge=np.sin(TAU*t*hz*(1+.24*np.exp(-t/.002)))
        dust=band(n,290,7100)*np.exp(-t/.0038)
        body=resonance(n,hz,10)*.76+resonance(n,hz*1.71,16)*.26
        out+=(dust+(.36*edge+body)*np.exp(-t/fast))*gain*np.minimum(1,t/.00051)
    def throat(self,at,length,pitch,gain,ducts,vibration,grit=.11,attack=.011):
        out,t,p,n=self.block(at,length)
        hz=np.interp(p,np.linspace(0,1,len(pitch)),pitch)
        breath=band(n,50,310)
        # A continuously varying electromechanical pulse drives two hollow
        # resonators. A lightly displaced motor band adds an irregular burr.
        flutter=TAU*np.cumsum(vibration*(1+.13*np.sin(33*t))+.7*breath)/RATE
        phase=TAU*np.cumsum(hz*(1+.056*np.sin(flutter)+.011*breath))/RATE
        source=np.tanh(np.sin(phase)*2.2+.32*np.sin(phase*2.12+.29*breath))
        source+=.16*np.sin(phase*2.71+.37*np.sin(phase*1.31))+grit*band(n,120,3200)
        envelope=(.78+.22*np.sin(flutter))*np.minimum(1,t/attack)*np.minimum(1,(1-p)/.23)
        first,second=ducts
        voice=.68*source+.44*resonance(source,first,3.4)+.23*resonance(source,second,5.3)
        out+=voice*gain*envelope
    def discharge(self,at,length,start,end,gain,flutter=0):
        out,t,p,n=self.block(at,length)
        hz=start*(end/start)**p
        jitter=band(n,50,620)
        q=TAU*np.cumsum(hz*(1+.033*jitter+.069*np.sin(t*TAU*flutter)))/RATE
        out+=(np.sin(q)+.28*np.sin(q*1.74+.27*jitter))*gain*np.minimum(1,t/.0022)*np.exp(-p*2.84)
    def spatter(self,at,span,amount,hz,width,gain):
        for t in self.rng.uniform(at,at+span,amount):
            pitch=hz*self.rng.uniform(.74,1.48)
            self.click(t,gain*self.rng.uniform(.44,1.2),pitch,width*self.rng.uniform(.54,1.37))
    def finish(self,event):
        # Two very short asymmetrical reflections place each source inside
        # an enclosure without a long tail over the player's weapon sound.
        signal=self.mix
        for lag,amount in ((337,.119),(727,-.073),(1361,.064)):
            signal[lag:]+=signal[:-lag]*amount
        signal=sosfilt(butter(2,[65,13800],fs=RATE,btype='bandpass',output='sos'),signal)
        signal[:72]*=np.linspace(0,1,72)
        signal[-1440:]*=np.linspace(1,0,1440)**1.87
        for _ in range(3):
            signal=.72*np.tanh(unit(signal)*POWER[event]/.72)
        return np.rint(32767*signal).astype('<i2').tobytes()

def rime(e,m):
    duct=(981,2233)
    m.click(.002,.52,1167)
    if e==0:
        m.throat(.012,.35,[243,304,489,437,298,257],1,duct,24)
        m.throat(.337,.21,[364,535,361,218],.71,duct,33)
        m.puff(.17,.35,2300,7200,.29,.07)
        m.spatter(.33,.15,4,3070,.012,.22)
    if e==1:
        m.puff(.003,.3,372,3930,.65,.098,29,.79)
        m.throat(.025,.29,[171,176,231,355,608],.77,duct,35,.24,.061)
        m.click(.214,.52,2030)
    if e==2:
        m.discharge(.002,.26,1313,107,.82,92)
        m.throat(.008,.217,[447,315,203,116],.78,(793,1793),34,.33)
        m.puff(.012,.444,373,5957,.86,.011)
        m.spatter(.045,.281,11,2951,.017,.37)
    if e==3:
        m.throat(.009,.29,[320,541,389,306],.91,duct,23)
        m.throat(.246,.369,[296,328,504,448,210],.84,(915,2298),25)
        m.puff(.122,.47,410,1790,.44,.07,37)
        m.spatter(.35,.237,5,2084,.012,.21)

def brim(e,m):
    duct=(571,1293)
    m.click(.003,.69,635)
    if e==0:
        m.throat(.018,.31,[113,171,225,197,134],1,duct,16,.31)
        m.puff(.11,.39,199,2984,.53,.041,52)
        m.throat(.343,.23,[143,165,211,96],.77,duct,17,.26)
        m.spatter(.12,.45,13,1311,.005,.19)
    if e==1:
        m.puff(0,.31,266,2633,.61,.127,16,.94)
        m.throat(.013,.294,[96,122,186,276],.71,duct,12,.39)
        m.spatter(.06,.201,5,912,.009,.24)
    if e==2:
        m.discharge(.003,.231,249,68,1.13,33)
        m.puff(.002,.49,90,961,1.05,.008,21,.51)
        m.puff(.047,.419,1263,4987,.61,.044)
        m.spatter(.02,.37,19,1421,.007,.3)
    if e==3:
        m.throat(.015,.165,[153,252,176],.89,duct,14)
        m.throat(.174,.346,[196,286,195,243,151,89],1,duct,16,.25)
        m.puff(.093,.493,190,1571,.52,.034,18)
        m.spatter(.06,.48,11,1861,.006,.19)

def fin(e,m):
    m.click(.004,.37,1267,.013)
    def bubbles(at,span,n):
        for t in m.rng.uniform(at,at+span,n):
            hz=m.rng.uniform(359,2043)
            m.discharge(t,m.rng.uniform(.048,.113),hz,hz*m.rng.uniform(1.36,2.11),.49)
    if e==0:
        m.throat(.019,.477,[216,259,337,391,291,171],.87,(817,1563),8,.06,.057)
        m.puff(.004,.53,218,2204,.69,.04,7)
        bubbles(.052,.442,12)
    if e==1:
        m.puff(.001,.305,624,4481,.87,.144,35,.91)
        m.discharge(.028,.29,247,1403,.72,51)
        bubbles(.022,.227,8)
    if e==2:
        m.discharge(.001,.213,1344,112,.84,124)
        m.puff(.009,.474,188,4833,.83,.004,35,.47)
        for t in (.087,.146,.229,.336):
            m.discharge(t,.115,3014,453,.65,84)
            m.click(t,.64,1763,.007)
        bubbles(.117,.362,15)
    if e==3:
        m.throat(.013,.472,[201,284,401,345,456,341,232],.98,(872,2032),11,.11)
        m.puff(.146,.481,445,3927,.5,.079,13)
        bubbles(.009,.54,19)

def mica(e,m):
    m.click(.002,1,349,.035)
    def wheels(at,span,n):
        for i in range(n):
            t=at+span*(i/n)**.73
            m.click(t,1-i*.39/n,487+148*m.rng.random(),.016)
            m.puff(t,.038,330,2987,.26)
    if e==0:
        m.throat(.018,.42,[96,104,156,134,85],.99,(417,1124),29,.31)
        wheels(.032,.432,7)
        m.click(.481,.85,489)
    if e==1:
        m.throat(.011,.303,[79,133,204,378],.79,(544,1267),26,.39,.051)
        wheels(.004,.29,6)
        m.puff(.037,.26,105,1092,.62,.076,31,.55)
    if e==2:
        m.discharge(.003,.282,372,61,1.54,29)
        m.puff(.004,.487,109,1781,1.07,.011,21,.42)
        wheels(.004,.289,12)
        m.click(.236,1.48,239,.029)
        m.spatter(.172,.29,9,2191,.008,.19)
    if e==3:
        m.throat(.021,.266,[118,144,166,126],.82,(498,1222),43,.26)
        m.throat(.298,.241,[107,188,169,112],.75,(445,1007),41,.24)
        wheels(.037,.432,6)
        m.click(.471,1,418,.029)

def lux(e,m):
    m.click(.001,.35,2248,.011)
    def wings(at,length,rate,amount):
        m.puff(at,length,611,4381,amount,.031,rate,.64)
        m.puff(at,length,177,723,amount*.73,.011,rate*.96,.57)
    if e==0:
        wings(.003,.561,31,.75)
        m.throat(.042,.38,[312,364,543,429,498,266],.68,(1623,3217),47,.12)
        m.discharge(.384,.161,661,371,.44,29)
    if e==1:
        wings(.002,.308,46,.64)
        m.throat(.01,.308,[244,391,522,826],.64,(1368,2247),56,.17,.136)
        m.puff(.21,.105,1571,5890,.42)
    if e==2:
        wings(.003,.447,26,.69)
        m.throat(.002,.305,[722,561,281,176],.69,(1518,2677),53,.23)
        m.discharge(.017,.287,1921,197,.72,114)
        m.puff(.112,.364,1020,7212,.47,.058,12,.48)
    if e==3:
        wings(.004,.652,35,.69)
        m.throat(.018,.255,[273,371,471,344],.73,(1637,3867),42)
        m.throat(.278,.312,[376,626,547,291],.65,(1571,3452),53,.13)
        m.spatter(.378,.195,6,2737,.009,.22)

def run(write,preview):
    records=[];prints=set()
    for i,voice in enumerate((rime,brim,fin,mica,lux)):
        for e in range(4):
            cue=1660+i*4+e
            item=Motor(i,e);voice(e,item)
            data=item.finish(e)
            path=BANK/f'{cue}.pcm'
            if write:path.write_bytes(data)
            pcm=path.read_bytes()
            assert pcm==data,(cue,'stale render')
            samples=np.frombuffer(pcm,dtype='<i2').astype(float)/32768
            peak=abs(samples).max();rms=samples.std()
            onset=np.flatnonzero(abs(samples)>peak*.1)[0]/RATE
            assert len(samples)==round(RATE*SPANS[i][e]) and .1<peak<.84
            assert .033<rms<.077 and abs(samples.mean())<.002 and onset<.03
            assert samples[0]==samples[-1]==0
            prints.add(hashlib.sha256(pcm).digest())
            print(f'{cue} {NAMES[i]} {len(samples)/RATE:.2f}s {onset*1000:.1f}ms peak {peak:.3f} RMS {rms:.4f}')
            records.extend([pcm,b'\0'*(2*int(RATE*(.45 if e==3 else .16)))])
    assert len(prints)==20
    if preview:
        folder=HOME/'QA'/'Partner';folder.mkdir(exist_ok=True,parents=True)
        with wave.open(str(folder/'PartnerVoices.wav'),'wb') as w:
            w.setparams((1,2,RATE,0,'NONE','not compressed'));w.writeframes(b''.join(records))
    print('PASS 20 unique mono voices, 48 kHz timing, onset and headroom')
if __name__=='__main__':run('--write' in sys.argv,'--preview' in sys.argv)
