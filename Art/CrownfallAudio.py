"""Original nonmusical Crownfall cues. Signed 16-bit little-endian mono PCM, 48 kHz.

Run python -B Art/CrownfallAudio.py to rebuild the 24 cues or add --check to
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
ACTORS=('Ray Regent','Ash Locomotive','Tide Bell')
EVENTS=('arrival','attune','first','final','intercept','blast','departure','treasure')
SECONDS=((1.06,.51,1.07,1.27,.72,.86,1.19,.69),
         (1.13,.49,1.1,1.26,.89,.86,1.26,.78),
         (1.31,.57,1.05,1.21,.87,.94,1.44,.96))

def synth(family,event):
    n=round(RATE*SECONDS[family][event])
    rng=np.random.default_rng(831011+family*311+event*71)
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
    # Separate physical signatures. The membrane glides and flexes, the
    # engine vents steam into a flywheel, the bell rattles with air bubbles.
    def wake(at,span,scale):
        if family==0:
            a=scrape(at+span*.4,.36*span,93,790,.41,11)
            a+=scrape(at+span*.21,.17*span,1610,5820,.16,38)
            a+=scrape(at+span*.68,.24*span,410,2860,.16,24)
            for order in range(7):
                u=order/7.
                a+=strike(506.+124.*rng.random(),at+span*u*u,.027,.24,-.4)
        elif family==1:
            a=scrape(at+span*.58,.27*span,1100,5450,.35,8)
            a+=scrape(at+span*.43,.39*span,76,347,.3,19)
            for order in range(5):
                u=order/5.
                tick=at+span*.87*u**.8
                a+=clunk(tick,116+rng.uniform(-12,27),.56*(1.-.3*u))
                a+=strike(563.,tick+.012,.025,.2)
        else:
            a=scrape(at+span*.42,.29*span,73,747,.24,16)
            a+=scrape(at+span*.24,.2*span,1900,6230,.12,28)
            for _ in range(48):
                where=at+span*rng.random()**1.7
                a+=strike(rng.uniform(210.,1128.),where,rng.uniform(.017,.061),
                          rng.uniform(.035,.161),-rng.uniform(.09,.53))
            a+=bronze(at+.011,337.,span*.45,.42)
        return a*scale
    mass=(108,73,176)[family]
    grit=(1089,451,724)[family]
    if event==0:
        y=wake(.013,.85,.92)+clunk(.089,mass,.63)
        y+=scrape(.51,.29,48,286,.31,17.)
        y+=bronze(.55,grit,.13,.22)+wake(.65,.23,.66)
    elif event==1:
        y=clunk(.009,mass*1.86,.72)+bronze(.025,grit,.15,.4)
        y+=wake(.078,.24,.69)+scatter(.028,.16,15,1326.,4508.,.032,.14)
        y+=scrape(.174,.097,174.,793.,.2)
    elif event in (2,3):
        second=event==3
        y=clunk(.024,mass*1.8,.73)+wake(.04,.73 if second else .81,.7)
        pulses=9 if second else 6
        for j in range(pulses):
            v=j/(pulses-1)
            where=.135+(.89 if second else .71)*(1.-(1.-v)**1.39)
            y+=strike(grit*(1.+rng.uniform(-.027,.027)),where,.073,.34+v*.24,.12)
            y+=burst(where,.016)*noise(620.,4000.)*(.22+.12*v)
            if family==1:y+=clunk(where+.016,mass,.32+v*.19)
            if family==2:y+=strike(1973.,where+.021,.04,.23,-.14)
        final=1.03 if second else .86
        y+=wake(final-.19,.21,.75)+clunk(final,mass,.81)
        y+=scrape(final-.25,.23,81.,640.,.19)
    elif event==4:
        y=bronze(.018,grit,.17,.49)+clunk(.019,214.,.8)
        y+=wake(.09,.49,.64)+scatter(.031,.4,38,758.,5021.,.027,.17)
        for _ in range(9):
            a=rng.uniform(.067,.42)
            y+=clunk(a,rng.uniform(117,232),.32)
    elif event==5:
        y=clunk(.019,mass,.97)+strike(mass*.85,.043,.141,.71,1.9)
        y+=scrape(.108,.116,76.,2552.,.43,23)
        y+=wake(.156,.45,.75)+burst(.119,.19)*noise(83,1776)*.28
        y+=bronze(.034,grit,.18,.25)
    elif event==6:
        y=wake(.01,.92,.82)+wake(.24,.81,.73)
        y+=bronze(.055,grit,.241,.24)+scrape(.37,.26,48.,473.,.28)
        for _ in range(24):
            r=rng.random()
            where=.086+.79*r*r
            y+=strike(rng.uniform(201.,2153.),where,.08,.21*(1.-.44*r),.361)
        y+=clunk(.855,mass,.82)+burst(.89,.094)*noise(130.,5578.)*.26
    else:
        y=clunk(.021,mass*1.47,.71)+wake(.038,.22,.59)
        y+=scatter(.067,.39,41,862.,5210.,.035,.168)
        y+=bronze(.22,grit,.136,.38)+clunk(.21,200,.65)
        y+=scrape(.258,.11,2124.,6391.,.13)
    y=np.tanh(y*1.26)
    gate=np.clip(time/.005,0.,1.)*np.clip((time[-1]-time)/.058,0.,1.)
    y=gate*(y-(gate*y).sum()/gate.sum())
    y*=((.74,.71,.76,.79,.74,.78,.74,.73)[event]/np.abs(y).max())
    return np.rint(y*32767.).astype('<i2').tobytes()

def validate(check=True):
    if not check:DEST.mkdir(parents=True,exist_ok=True)
    done=set()
    for family,name in enumerate(ACTORS):
        for event,title in enumerate(EVENTS):
            index=1612+8*family+event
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
    print('PASS Crownfall 24 distinct original PCM effects / signed 16-bit mono 48000 Hz')

if __name__=='__main__':
    validate('--check' in sys.argv)
