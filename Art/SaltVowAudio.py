"""Original nonmusical Salt Vow cues. Signed 16-bit little-endian mono PCM, 48 kHz.

Run python -B Art/SaltVowAudio.py to rebuild the 16 cues or add --check to
verify the raw stream, expected level, duration, endpoint and DC budgets.
"""
import os
os.environ['OPENBLAS_NUM_THREADS']='1'
os.environ['OMP_NUM_THREADS']='1'
import sys
from pathlib import Path
import numpy as np

DEST=Path(__file__).resolve().parents[1]/'Content/Audio'
RATE=48000
ACTORS=('Lancer','Vane','Cantor','Mason')
EVENTS=('lock','strike','break','fall')
SECONDS=((1.29,.68,.61,.97),(1.38,.75,.61,.94),(1.57,1.03,.7,1.13),(1.66,.89,.66,1.06))

def synth(family,event):
    n=round(RATE*SECONDS[family][event])
    rng=np.random.default_rng(514210+family*311+event*71)
    time=np.arange(n)/float(RATE)
    freq=np.fft.rfftfreq(n,1./RATE)
    def noise(low,high):
        cloud=np.fft.rfft(rng.standard_normal(n))
        cloud*=(1.-np.exp(-(freq/low)**3))*np.exp(-(freq/high)**5)
        wash=np.fft.irfft(cloud,n=n)
        return wash/wash.std()
    def burst(start,length,rise=.0015):
        t=np.maximum(0.,time-start)
        return (1.-np.exp(-t/rise))*np.exp(-t/length)
    def strike(f,start,life,amt,drift=.037):
        t=np.maximum(0.,time-start)
        angle=(t+drift*.034*(1.-np.exp(-t/.034)))*2.*np.pi*f
        return np.sin(angle+rng.uniform(.0,2.*np.pi))*burst(start,life)*amt
    def graze(start,size):
        return np.exp(-((time-start)/size)**2)
    def scrape(start,size,low,high,gain,flutter=21.):
        a=graze(start,size)
        chatter=.79+.21*np.sin((time*flutter+7.6*time**2)*np.pi*2.)
        return noise(low,high)*a*chatter*gain
    def bronze(at,base,life,gain):
        y=np.zeros(n)
        for ratio,v in ((1.,.95),(1.381,.55),(2.163,.44),(3.945,.31),(5.311,.16)):
            y+=strike(base*ratio,at+rng.uniform(.0,.004),life/ratio**.36,v*gain,.011)
        return y
    def clunk(at,bass,gain):
        return gain*(strike(bass,at,.069,1.12,1.57)+burst(at,.033)*noise(83,1120)*.62+
                     burst(at,.016)*noise(1620,4600)*.21)
    def scatter(start,span,amount,a,b,size,volume):
        grains=np.zeros(n)
        for _ in range(amount):
            r=rng.random()
            f=rng.uniform(a,b)
            grains+=strike(f,start+r*r*span,rng.uniform(.52,1.42)*size,
                           rng.uniform(.57,1.14)*(1.-.71*r)*volume,rng.uniform(.012,.127))
        return grains
    if event==0:
        # Telegraph. Keep a broad low signature for inexpensive speakers
        # and a clear physical onset separate from the release sound.
        if family==0:
            y=clunk(.012,164,.56)+bronze(.021,697,.123,.31)
            y+=scrape(.46,.29,130,860,.29)+scrape(.84,.29,1670,4260,.19)
            for i,a in enumerate((.091,.34,.576,.767,.903,.99,1.06,1.12)):
                y+=burst(a,.028)*noise(910,6700)*.32+bronze(a,868-121*rng.random(),.034,.25+i*.021)
            y+=clunk(1.126,215,.87)+bronze(1.123,849,.075,.41)
        elif family==1:
            y=bronze(.002,1411,.1,.32)+clunk(.038,214,.66)
            for start in (.14,.667):
                y+=scrape(start+.145,.141,164,1950,.348)
                for i in range(6):
                    a=start+(i/5.)**1.5*.28
                    y+=bronze(a,1237+rng.uniform(-218,93),.042,.36)
                    y+=burst(a,.041)*noise(3217,7812)*.18
            y+=scrape(1.18,.13,400,3367,.36,33.)+clunk(1.21,151,.73)
        elif family==2:
            y=bronze(.007,554,.367,.38)+clunk(.024,115,.39)
            rotation=np.sin(2.*np.pi*(2.4*time+2.93*time**2))**4
            y+=scrape(.77,.57,236,1238,.34,5.)*(.47+.71*rotation)
            for a in (.13,.428,.644,.788,.94,1.052,1.156,1.263,1.36):
                y+=bronze(a,576+rng.uniform(-31,21),.11,.22)+burst(a,.052)*noise(1540,3900)*.129
            y+=bronze(1.326,889,.076,.364)+clunk(1.381,274,.53)
        else:
            y=clunk(.017,77,1.1)+bronze(.031,289,.147,.34)
            for a in (.077,.729):
                y+=scrape(a+.275,.191,114,811,.341,25.)
                y+=scrape(a+.481,.096,1084,5538,.21,7.)
                y+=clunk(a+.479,103,1.13)+bronze(a+.498,319,.122,.45)
            y+=noise(228,981)*burst(1.312,.126,.028)*.36
            y+=clunk(1.411,122,.86)+clunk(1.469,93,.47)
    elif event==1:
        if family==0:
            y=scrape(.068,.035,270,2030,.61)+clunk(.062,89,1.03)
            y+=burst(.065,.099)*noise(1213,8192)*.383+bronze(.073,1023,.144,.56)
            y+=scatter(.121,.36,39,570,3140,.021,.201)
        elif family==1:
            y=scrape(.071,.041,215,2278,.58)+scrape(.176,.057,143,1260,.58)
            y+=bronze(.063,1196,.079,.42)+bronze(.161,1679,.091,.48)
            y+=clunk(.194,114,.81)+burst(.19,.118)*noise(1400,6300)*.28
            y+=scatter(.204,.28,47,270,4771,.019,.221)
        elif family==2:
            y=clunk(.019,135,.96)+bronze(.034,541,.248,.53)+bronze(.081,419,.221,.37)
            y+=scrape(.219,.13,152,821,.251,8.2)+burst(.02,.24)*noise(976,5610)*.259
            y+=scatter(.16,.572,37,891,4181,.051,.124)
        else:
            y=clunk(.018,52,1.41)+clunk(.085,94,.9)+clunk(.142,64,.73)
            y+=bronze(.016,291,.204,.61)+bronze(.173,372,.117,.23)
            y+=burst(.021,.188)*noise(81,564)*.34
            y+=scatter(.107,.58,41,175,1481,.043,.24)
    elif event==2:
        # Interrupted lock. A sheared retaining pin chatters to a stop.
        seed=(1038,1541,711,418)[family]
        y=clunk(.011,182-family*17,.73)+bronze(.015,seed,.086,.53)
        y+=scrape(.103,.055,273,1651,.42)
        y+=scatter(.027,.303,29,seed*.7,seed*3.8,.031,.207)
        y+=bronze(.161,seed*.67,.083,.27)+noise(2114,6835)*burst(.106,.113)*.19
        y+=clunk(.219,71+15*family,.416)
    else:
        # Defeat. Downward pressure, dropping plates and family-specific debris.
        seed=(393,680,714,301)[family]
        y=clunk(.019,122-13*family,.94)+clunk(.135,83,.771)
        y+=bronze(.034,seed,.134,.28)+scrape(.189,.135,136,1177,.294)
        y+=scatter(.117,.58,54,seed*.66,seed*5.21,.036,.184)
        for _ in range(5):
            fall=rng.uniform(.24,.617)
            y+=bronze(fall,seed*rng.uniform(.56,2.11),.061,.28)
            y+=clunk(fall,140+rng.uniform(-42,81),.372)
        if family==0:y+=burst(.258,.16,.009)*noise(1731,5972)*.193
        if family==1:y+=scatter(.38,.414,38,1751,5701,.024,.17)
        if family==2:y+=bronze(.104,771,.262,.332)
        if family==3:y+=clunk(.37,57,.871)+clunk(.648,79,.43)
    y=np.tanh(y*1.26)
    gate=np.clip(time/.005,0.,1.)*np.clip((time[-1]-time)/.058,0.,1.)
    y=gate*(y-(gate*y).sum()/gate.sum())
    y*=((.77,.83,.74,.76)[event]/np.abs(y).max())
    return np.rint(y*32767.).astype('<i2').tobytes()

def validate(check=True):
    if not check:DEST.mkdir(parents=True,exist_ok=True)
    done=set()
    for family,name in enumerate(ACTORS):
        for event,title in enumerate(EVENTS):
            index=1568+4*family+event
            file=DEST/f'{index}.pcm'
            data=synth(family,event)
            if check:assert data==file.read_bytes(),file
            else:file.write_bytes(data)
            samples=np.frombuffer(data,dtype='<i2').astype('f8')/32768.
            assert data not in done
            done.add(data)
            assert abs(samples.mean())<.000025 and samples[0]==samples[-1]==0
            assert .048<samples.std()<.32 and .69<np.abs(samples).max()<.84
            chunks=samples[:len(samples)//2400*2400].reshape(-1,2400)
            assert np.max(np.std(chunks,axis=1))>.15
            print(index,name,title,f'{len(samples)/RATE:.2f}s  RMS {samples.std():.3f}')
    print('PASS Salt Vow 16 distinct original PCM effects / signed 16-bit mono 48000 Hz')

if __name__=='__main__':
    validate('--check' in sys.argv)
