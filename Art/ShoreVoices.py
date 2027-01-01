"""Build and verify the ten shore companions. 48 kHz mono, no external samples.

Every call layers a housing, vocal motion and a separate physical gesture.
Slots 0..3 are the recall, ready, strike and bond events used by PetLaw.h.
"""
from pathlib import Path
import sys,hashlib
import numpy as np
from PartnerVoices import Motor, RATE, BANK, POWER, TAU, band, resonance

# Pet, four durations in seconds, two throat formants, housing tone and flutter rate.
SOURCES=(
 ('Nacre',(.70,.39,.59,.81),(211,620),461,14),
 ('Ora',(.73,.38,.65,.83),(615,1291),1922,19),
 ('Skip',(.61,.36,.49,.73),(1260,2733),2178,38),
 ('Rasp',(.69,.38,.61,.87),(310,928),274,32),
 ('Chit',(.58,.31,.53,.66),(778,2472),1298,47),
 ('Flit',(.56,.29,.52,.72),(1789,3207),2620,37),
 ('Pogo',(.66,.31,.57,.75),(498,1989),921,33),
 ('Coil',(.72,.40,.67,.84),(375,1412),602,16),
 ('Burr',(.63,.36,.53,.77),(470,893),715,52),
 ('Silt',(.67,.37,.59,.76),(848,2130),1316,30))
class WetMotor(Motor):
    def __init__(self,i,e):
        self.entry=SOURCES[i]
        self.rng=np.random.default_rng(86491+i*23+e*719)
        self.seconds=self.entry[1][e]
        self.size=round(RATE*self.seconds)
        self.mix=np.zeros(self.size)
    def plip(self,at,hz,gain,decay):
        # Rapid chirping rise of an air cavity under a free surface.
        o,t,u,n=self.block(at,decay*5.)
        w=hz*(1.+.51*(1-np.exp(-t/.008))+.031*np.sin(263*t))
        phase=TAU*np.cumsum(w)/RATE
        o+=gain*np.exp(-t/decay)*np.minimum(t/.001,1)*(np.sin(phase)+.31*np.sin(1.803*phase)+.13*band(n,540,3600))
    def foam(self,when,length,count,base,level):
        for a,h,l,d in zip(self.rng.uniform(when,when+length,count),self.rng.uniform(.36,1.56,count),
                          self.rng.uniform(.32,1.15,count),self.rng.uniform(.009,.027,count)):
            self.plip(a,h*base,l*level,d)

def make(i,e):
    m=WetMotor(i,e)
    pet,_,duct,hz,buzz=m.entry
    span=m.seconds
    def call(a,d,p,level,g=.1):
        m.throat(a*span,d*span,p,level,duct,buzz,g)
    def hiss(a,d,lo,hi,level,rate=0):
        m.puff(a*span,d*span,lo,hi,level,.0039,rate,.48)
    def latch(a,strength=.5,factor=1,tail=.012):
        m.click(a*span,strength,hz*factor,tail)
    latch(.002,.6,1.1)
    if pet=='Nacre':
        # A thick lock shuts in two stages, followed by low shell vibration.
        latch(.09,.84,.74,.028);latch(.14,.62,1.68,.019)
        hiss(.01,.51,86,454,.74,17)
        call(.16,.71,[113,146,124,71] if e==2 else [101,117,166,136,128],.74,.17)
        m.foam(.32*span,.41*span,7,376,.3)
        if e in (2,3):m.discharge(.34*span,.47*span,305,71,.7,14)
    elif pet=='Ora':
        # A thin membrane rings as a plume of bubbles rises.
        m.foam(.015,.59*span,19,964,.68)
        call(.07,.87,[388,607,745,558,482] if e!=2 else [674,384,201,309],.56,.056)
        hiss(.21,.65,830,4772,.21,26)
        m.discharge(.02,span*.68,1166,338 if e==2 else 2411,.22,21)
    elif pet=='Skip':
        # Two short chirrups and a steel magazine pawl.
        m.foam(.013,.57*span,12,786,.55)
        call(.04,.45,[428,706,997,631],.68)
        call(.48,.29,[667,872,493] if e!=2 else [613,427,231],.64)
        latch(.72,.78,.55);latch(.8,.51,.32)
        if e==2:hiss(.39,.43,530,7300,.74)
    elif pet=='Rasp':
        hiss(.012,.69,95,971,.56,18)
        call(.01,.87,[168,202,131,75,82] if e!=1 else [106,163,181,143],.83,.33)
        m.spatter(.015,.27*span,6,686,.009,.38)
        latch(.52,.66,1.32,.019);latch(.61,.48,4.58,.011)
        if e==2:m.discharge(.13*span,.72*span,536,54,1.33,21)
    elif pet=='Chit':
        for q in range(3+int(e==3)):
            a=.049+q*.183
            latch(a,.78,.73+.12*q)
            latch(a+.035,.6,1.71)
            hiss(a,.11,614,5900,.35)
        call(.27,.64,[235,417,391,206] if e!=2 else [503,173,142],.51,.28)
        if e==2:m.discharge(.15,.31,424,108,1.,56)
    elif pet=='Flit':
        hiss(.02,.88,895,7100,.27,19)
        call(.036,.41,[731,1782,2048,1450],.65,.055)
        call(.44,.42,[1415,1962,1249,880] if e!=2 else [1491,769,394],.57,.06)
        m.spatter(.28*span,.48*span,8,2200,.006,.14)
        if e==2:m.discharge(.018,.75*span,1306,248,.52,16)
    elif pet=='Pogo':
        # The claw cocks audibly before a broadband pressure snap.
        latch(.06,.48,1.4);latch(.16,.62,.74)
        m.discharge(.009,.37*span,179,844,.62,89)
        call(.15,.62,[160,333,441,271,176],.55,.13)
        m.foam(.42*span,.22*span,13,611,.64)
        if e==2:
            m.discharge(.188,.31,479,69,1.92,21)
            hiss(.342,.32,85,7510,1.19)
    elif pet=='Coil':
        # Chamber echo, then a short reverse intake.
        call(.04,.66,[182,221,204,141,193],.83,.096)
        m.foam(.061,.52*span,12,447,.56)
        hiss(.07,.78,105,837,.53,17)
        m.discharge(.38*span,.58*span,331,73 if e==2 else 729,.57,28)
        for d in (.037,.061):
            delay=int(d*RATE)
            m.mix[delay:]+=m.mix[:-delay]*.18
    elif pet=='Burr':
        hiss(.01,.86,507,4160,.56,58)
        m.spatter(.015,.74*span,24,1317,.005,.37)
        call(.048,.66,[122,183,265,130,86],.64,.42)
        if e==2:
            hiss(.04,.7,119,778,.83)
            m.discharge(.065,.61*span,344,83,.81,61)
    else:
        # Arc discharges spread apart as the trailing current fades.
        for k in range(4):
            a=(.03+.08*k+.03*k*k)*span
            m.discharge(a,.18*span,1606-k*200,272+k*91,.49,86)
            m.spatter(a,.052*span,4,1956,.0058,.47)
        call(.03,.74,[352,629,451,633,304],.54,.24)
        hiss(.26,.52,1001,8366,.34,87)
    if e==1:m.discharge(.004,span*.58,227+5*i,689+i*14,.45,22)
    if e==2:
        m.discharge(.001,span*.41,302+7*i,52+i*3,.59,19)
        hiss(.001,.18,420,6250,.57)
    if e==3:
        m.foam(.3*span,.52*span,16,hz*.71,.51)
        m.discharge(.52*span,.34*span,375+3*i,1440+21*i,.27,44)
    return m.finish(e)
def render(write=False):
    seen=set();peaks=[];ons=[];sig=[]
    for i,(name,spans,*_) in enumerate(SOURCES):
        for e in range(4):
            data=make(i,e);ident=2774+4*i+e
            f=BANK/f'{ident}.pcm'
            if write and not f.exists():f.write_bytes(data)
            assert f.read_bytes()==data,(name,e,'stale render')
            a=np.frombuffer(data,'<i2').astype(float)/32768
            peak=abs(a).max(); onset=np.flatnonzero(abs(a)>.08*peak)[0]/RATE
            assert abs(a.mean())<.001 and a[0]==a[-1]==0 and np.isfinite(a).all()
            assert onset<.022 and abs(a.std()-POWER[e])<.004 and len(a)==round(spans[e]*RATE) and .1<peak<.82
            seen.add(hashlib.sha256(data).digest());peaks.append(peak);ons.append(onset);sig.append(a.std())
    assert len(seen)==40
    print(f'PASS 40 unique pet sounds, {RATE} Hz, mean RMS {np.mean(sig):.4f}, peak {max(peaks):.3f}, maximum onset {max(ons)*1000:.2f} ms')
if __name__=='__main__':render('--write' in sys.argv)
