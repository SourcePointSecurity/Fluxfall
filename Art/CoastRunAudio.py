"""Six short original Wildcoast crossing effects. No sampled recordings.

python -B Art/CoastRunAudio.py writes raw 48 kHz mono signed int16 takes.
python -B Art/CoastRunAudio.py --check verifies the exported bytes instead.
"""
import os
os.environ['OPENBLAS_NUM_THREADS']='1'
os.environ['OMP_NUM_THREADS']='1'
from pathlib import Path
import sys
import numpy as np

RATE=48000
TAKES=('caldera vent','mill sluice','ray breach','billowing silk','stadium roar','wing seed')
DURATIONS=(1.24,1.16,1.38,1.03,1.50,1.30)
ROOT=Path(__file__).resolve().parents[1]

def effect(region):
    rng=np.random.default_rng(494072+region*291)
    size=round(DURATIONS[region]*RATE)
    t=np.arange(size)/RATE
    def band(low,high):
        bins=np.fft.rfftfreq(size,1/RATE)
        gate=(1.-np.exp(-(bins/low)**4))*np.exp(-(bins/high)**6)
        y=np.fft.irfft(np.fft.rfft(rng.normal(size=size))*gate,n=size)
        return y/y.std()
    def hit(at,length,rise=.009):
        u=np.maximum(t-at,0.)
        return (1.-np.exp(-u/rise))*np.exp(-u/length)
    def crest(at,spread):
        return np.exp(-((t-at)/spread)**2)
    def chirp(f,q):
        return np.sin(2.*np.pi*np.cumsum(f+t*0.)/RATE+q)
    def grains(n,begin,end,lo,hi,tail,curve,noise):
        y=np.zeros_like(t)
        for i in range(n):
            k=int(rng.uniform(begin,end)*RATE)
            x=t[:min(size-k,int(5*tail*RATE))]
            span=tail*rng.uniform(.45,1.44)
            wave=rng.uniform(lo,hi)*(x+curve*(x-span*(1.-np.exp(-x/span))))
            env=(1.-np.exp(-1200*x))*np.exp(-x/span)
            y[k:k+len(x)]+=rng.uniform(.17,.86)*env*(
                np.sin(2.*np.pi*wave)+noise*rng.normal(size=len(x)))
        return y
    # A short mechanical unlock is shared by all six sets. Two quieter
    # clicks at slightly different distances keep the spatial cue clear.
    latch=.27*band(500,2700)*(hit(.011,.021,.001)+.49*hit(.056,.03,.001))
    latch+=.46*chirp(146.+438.*np.exp(-t*33.),0)*hit(.006,.051,.003)
    if region==0:
        pressure=band(48,231)+.45*band(230,731)
        y=pressure*(.81*hit(.036,.22,.027)+.28*crest(.3,.17))
        y+=.13*band(1000,6320)*(hit(.084,.27,.051)+crest(.29,.135))
        y+=.21*grains(49,.089,.87,330,1510,.016,-.32,.37)
        y+=.54*hit(.058,.24,.03)*chirp(68.+74.*np.exp(-t*6.),.25)
    elif region==1:
        y=.42*band(122,840)*crest(.24,.18)+.14*band(1200,4420)*crest(.39,.22)
        for j in range(4):
            p=.064+.117*j+.013*j*j
            y+=band(370,1340)*hit(p,.056,.002)*(.47-.061*j)
            y+=chirp(755.+149.*np.exp(-np.maximum(t-p,0.)*65.),j)*hit(p,.030,.003)*.25
        y+=.26*grains(167,.14,.91,313,1460,.027,.65,.12)
    elif region==2:
        y=.72*band(78,363)*hit(.035,.31,.029)+.31*band(556,2620)*crest(.19,.109)
        y+=.45*band(186,754)*crest(.5,.19)+.19*band(1570,5700)*crest(.725,.23)
        y+=.24*grains(193,.26,1.10,502,2380,.022,1.02,.038)
        y+=.36*chirp(93.+154.*crest(.25,.18),.36)*hit(.07,.25,.074)
    elif region==3:
        y=.36*band(64,655)*crest(.32,.22)+.11*band(740,3570)*crest(.5,.22)
        for i,p in enumerate((.036,.105,.274,.418,.606,.751)):
            y+=(.66-.08*i)*(band(144,840)+.34*band(1839,4513))*hit(p,.04,.002)
            y+=.38*chirp(133.+241.*np.exp(-np.maximum(t-p,0.)*53.),i)*hit(p,.064,.003)
        y+=.14*grains(44,.115,.74,111,377,.023,-.25,.42)
    elif region==4:
        mass=band(178,624)+.57*band(658,1420)+.21*band(2341,4702)
        y=.3*mass*(crest(.36,.242)+.59*crest(.72,.39))
        y+=.38*band(65,201)*hit(.018,.30,.019)
        y+=.12*grains(421,.048,1.19,410,2280,.012,-.24,.64)
        for j in range(16):
            f=rng.uniform(283,711)
            y+=.054*chirp(f*(1.+.27*crest(.34+j*.015,.27)+.05*np.sin(t*13.+j)),j)*crest(.34+j*.015,.31)
    else:
        y=.28*band(105,610)*crest(.3,.245)
        y+=.21*band(1850,5740)*(crest(.23,.105)+.69*crest(.52,.137)+.4*crest(.85,.141))
        y+=.18*grains(151,.065,.91,811,2820,.021,-.16,.16)
        y+=.19*band(249,761)*hit(.05,.27,.023)
        y+=.22*chirp(625.+318.*crest(.25,.09)-215.*t,.31)*crest(.271,.114)
    window=np.clip(t/.009,0.,1.)*np.clip((t[-1]-t)/.146,0.,1.)
    y=np.tanh((y+latch)*1.38)
    y=(y-np.sum(y*window)/np.sum(window))*window
    y=y*(.76/np.max(abs(y)))
    return np.round(y*32767).astype('<i2').tobytes()

def main(check=False):
    unique=set()
    for i,take in enumerate(TAKES):
        value=effect(i)
        f=ROOT/f'Content/Audio/{1454+i}.pcm'
        if not check:f.write_bytes(value)
        assert f.read_bytes()==value and value not in unique,f.name
        unique.add(value)
        y=np.frombuffer(value,'<i2').astype(float)/32768.
        assert len(y)==round(RATE*DURATIONS[i]) and np.isfinite(y).all()
        assert y[0]==y[-1]==0 and np.max(np.abs(y))<.8
        assert abs(np.mean(y))<.00005 and .08<y.std()<.46
        print(f'{f.name}  {take:14}  {len(y)/RATE:.2f}s  peak {max(abs(y)):.3f}  RMS {y.std():.3f}')
    print('PASS six distinct spatial takes, 48000 Hz mono signed little-endian PCM')

if __name__=='__main__':main('--check' in sys.argv)
