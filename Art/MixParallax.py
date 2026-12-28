"""Rebuild the Parallax accent and four distant flybys.

Run with Python 3.10+, NumPy and SciPy. Point --takes at the private working
directory containing one original stereo WAV in each numbered subdirectory
743, 744, 745 and 747. The rotor pass uses the existing intake and wind
buses, and the garden pass uses two existing glass contacts. Only exported
PCM is required by the game. --verify reads without changing the output.
"""
from pathlib import Path
import argparse, wave
import numpy as np
from scipy.signal import butter,sosfilt
rate=48000
def peak(y):
    return np.max(np.abs(y))
def pcm(data,n):
    return np.frombuffer((data/(str(n)+'.pcm')).read_bytes(),'<i2').astype(float)/32768.
def mix(takes,library):
    def raw(i):
        files=list((takes/str(i)).glob('*.wav'))
        assert len(files)==1
        with wave.open(str(files[0]),'rb') as s:
            assert s.getsampwidth()==2 and s.getframerate()==rate
            a=np.frombuffer(s.readframes(s.getnframes()),'<i2').astype(float)
            y=a.reshape(-1,s.getnchannels()).mean(1)/32768.
        y-=y.mean()
        start=max(0,np.flatnonzero(abs(y)>.045*peak(y))[0]-688)
        return np.pad(y[start:],(0,start))
    def unit(x,cut=51):
        y=sosfilt(butter(2,cut,fs=rate,btype='highpass',output='sos'),x)
        y/=max(peak(y),.00001)
        return y
    def passby(x,t,speed,pitch,offset):
        hold=t-offset
        speed=speed-pitch*np.tanh((hold-.86)*2.4)
        where=(np.cumsum(speed)-speed[0])-offset*rate*speed[0]
        return np.interp(where,np.arange(len(x)),x,left=0.,right=0.)
    def bound(y,peak_goal,avg):
        y=y.copy()
        y[:130]*=np.linspace(0,1,130)
        y[-3840:]*=np.linspace(1,0,3840)
        y*=min(peak_goal/peak(y),avg/y.std())
        return np.rint(y*32767).astype('<i2').tobytes()
    def source(i):return unit(pcm(library,i))
    chink=unit(raw(743),185)
    yield 743,bound(chink,.74,.09)
    hull=unit(raw(744))
    yield 744,bound(hull,.69,.074)
    engine=unit(raw(745))
    yield 745,bound(engine,.69,.097)
    t=np.arange(int(3.7*rate))/rate
    swell=np.minimum(1,np.maximum(0,t/.44))*np.minimum(1,(t[-1]-t)/1.38)
    motor=passby(engine,t,1.34,.167,.09)
    wind=passby(source(734),t,1.23,.16,-.28)
    valve=passby(source(742),t,.73,.18,.47)
    composite=(motor*(1.+.255*np.cos(2*np.pi*(25*t-1.46*t*t)))+.20*wind+.205*valve)*swell
    yield 746,bound(composite,.72,.075)
    leaves=unit(raw(747),235)
    t=np.arange(len(leaves))/rate
    breeze=passby(source(734),t,.86,.085,-.52)*np.maximum(0,np.sin(np.pi*t/t[-1]))**1.75
    chimes=passby(source(740),t,.65,.04,.46)+.62*passby(source(741),t,.88,.05,1.32)
    yield 747,bound(.25*leaves+.385*breeze+.265*chimes,.66,.065)
def main():
    p=argparse.ArgumentParser()
    bank=Path(__file__).resolve().parent.parent/'Content/Audio'
    p.add_argument('--library',type=Path,default=bank)
    p.add_argument('--takes',type=Path)
    p.add_argument('--out',type=Path,default=bank)
    p.add_argument('--verify',action='store_true')
    args=p.parse_args()
    if not args.verify:
        if not args.takes:p.error('Use --takes to select the original WAV directory')
        args.out.mkdir(exist_ok=True,parents=True)
        for i,b in mix(args.takes,args.library):
            (args.out/(str(i)+'.pcm')).write_bytes(b)
    for i in range(743,748):
        y=pcm(args.out,i)
        print(i,len(y)/rate,round(peak(y),4),round(y.std(),4))
        assert rate<=len(y)<=5*rate and y[0]==0 and y[-1]==0 and .012<y.std()<.12 and .13<peak(y)<.81
if __name__=='__main__':main()
