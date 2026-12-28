"""Offline one-shot synthesizer. Python 3 with numpy & scipy. Writes mono 48 kHz signed 16-bit little-endian PCM."""
import numpy as np
from scipy import signal
from pathlib import Path
folder=Path(__file__).resolve().parents[1]/'Content'/'Audio'
folder.mkdir(parents=True,exist_ok=True)
rng=np.random.default_rng(81019)
rate=48000
def start(duration):
    global out,t
    out=np.zeros(round(duration*rate))
    t=np.arange(len(out))/rate
def add(a,delay,decay,gain,attack=.0003):
    n=round(delay*rate)
    out[n:]+=((1-np.exp(-t/attack))*np.exp(-t/decay)*gain*a)[:len(t)-n]
def tone(delay,hz,decay,gain,sweep=0,glide=.04,attack=.0003):
    phase=t*hz+sweep*glide*(1-np.exp(-t/glide))
    add(np.sin(phase*2*np.pi),delay,decay,gain,attack)
def noise(delay,lo,hi,decay,gain,attack=.0003):
    x=signal.sosfilt(signal.butter(2,[lo,hi],btype='band',fs=rate,output='sos'),rng.standard_normal(len(t)))
    add(x/x.std(),delay,decay,gain,attack)
def click(delay,hz,amp):
    noise(delay,890,9500,.008,.44*amp)
    noise(delay+.004,150,1050,.014,.35*amp)
    for f in (1,1.4,2.21): tone(delay,hz*f,.016,.18*amp)
def finish(idx,peak):
    y=signal.sosfilt(signal.butter(2,38,btype='high',fs=rate,output='sos'),np.tanh(out))
    y*=np.clip((t[-1]-t)*50,0,1)
    y*=peak/np.max(abs(y))
    assert np.all(np.isfinite(y)) and max(abs(y))<1 and np.sqrt(np.mean(y**2))>.005
    print(idx, 'RMS', round(np.sqrt(np.mean(y**2)),3))
    (y*32767).astype('<i2').tofile(folder/f'{idx:02d}.pcm')
# Distinct impulses, chamber resonances and mechanical return sounds.
for i,(hz,decay,high,bolt) in enumerate([(87,.063,5400,.062),(146,.056,7700,.085),(66,.134,3800,.34),(79,.088,5100,.08),(124,.042,8900,.055),(61,.147,7100,.445),(93,.079,4100,.076)]):
    start(.28+4*decay)
    click(0,2270,.76)
    noise(.002,660,high,.017,.8)
    noise(.006,85,640,decay,.65)
    noise(.012,50,215,decay*1.22,.39)
    tone(.004,hz,decay*.87,1.15,310,.009)
    tone(.003,hz*2.3,.024,.4,1320,.003)
    noise(.037,180,2900,decay*1.48,.14,.004)
    click(bolt,1620,.39)
    if i in (2,5):
        noise(bolt-.083,850,3900,.042,.19,.018)
        click(bolt+.124,970,.68)
    finish(i,.84 if i in (2,5) else .63)
start(.18)
click(0,3900,.8)
tone(.001,1170,.026,.65,630,.006)
finish(7,.42)
start(.52)
noise(0,160,1900,.071,.49)
tone(0,94,.09,.75,490,.025)
for i,p in enumerate([988,1480,1976]): tone(i*.041,p,.073,.31)
finish(8,.6)
start(.46)
noise(0,58,420,.085,.9)
tone(.004,59,.112,1,230,.029)
tone(.093,63,.084,.62,130,.022)
finish(9,.79)
start(1.36)
noise(0,760,8400,.24,.14,.081)
for i,p in enumerate([370,554.37,740,880,1108.73,1480]):
    tone(.067*i,p,.26,.48,-65,.045,.018)
    tone(.067*i,p*2.006,.21,.14,-72,.045,.035)
finish(10,.59)
start(1.04)
tone(0,1700,.054,.91,-1510,.046)
noise(.02,680,4900,.104,.54,.022)
tone(.082,53,.18,1.22,512,.031)
noise(.091,55,890,.202,.87)
for p in (293.66,440,880):tone(.12,p,.19,.2,1820,.067)
finish(11,.86)
start(.93)
for lag,hz,gain in [(0,2080,.52),(.069,840,.6),(.42,1260,.71),(.49,930,.85),(.67,2550,.8),(.75,1140,1)]:
    click(lag,hz,gain)
noise(.062,500,4100,.051,.19,.006)
noise(.368,480,2800,.054,.27,.012)
noise(.649,850,3400,.043,.23,.019)
finish(12,.56)
start(1.56)
for i,p in enumerate([293.66,440,554.37,740,880,1108.73]):
    tone(.093*i,p,.31,.44,0,.1,.006)
    tone(.093*i,p*2.003,.18,.13)
    tone(.093*i+.138,p,.33,.15)
finish(13,.61)
start(.38)
noise(0,430,2900,.042,.39)
tone(0,176,.064,.79,1210,.038)
tone(0,253,.044,.48,1770,.038)
finish(14,.41)
