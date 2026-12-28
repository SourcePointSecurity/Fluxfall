"""Mix the 8 original boss hazard cues for the game.
Use --takes with one numbered subdirectory per recording, or --verify with the
extracted project. No runtime generation or dependency on original WAV files.
"""
from pathlib import Path
from scipy.signal import butter,sosfilt,resample_poly
import numpy as np
import argparse,wave,math,hashlib

rate=48000
end=[1.24,1.32,0.54,0.63,0.29,0.93,0.86,0.91]
gains=[0.074,0.058,0.042,0.065,0.043,0.057,0.081,0.067]
def norm(x):
    return x/max(.0001,np.abs(x).max())
def one(path):
    with wave.open(str(path),'rb') as w:
        assert w.getsampwidth()==2 and w.getframerate()==rate
        x=np.frombuffer(w.readframes(w.getnframes()),'<i2').astype(float).reshape(-1,w.getnchannels()).mean(1)/32768
    x=sosfilt(butter(2,48,fs=rate,btype='highpass',output='sos'),x)
    peak=np.abs(x).max()
    first=np.flatnonzero(abs(x)>peak*.055)
    x=x[max(0,int(first[0]) - 144):] if len(first) else x
    return x/max(.001,peak)

def render(takes):
    clips={n:one(next((takes/str(n)).glob('*.wav'))) for n in range(848,856)}
    # Each event is a capture, start in ms, gain, and playback percentage.
    layers={
      848:[(848,0,0.88,81),(854,55,0.23,67),(849,87,0.32,49),(848,433,0.44,112),(854,683,0.27,144)],
      849:[(849,0,0.68,71),(852,27,0.4,119),(849,292,0.45,109),(855,635,0.3,147),(849,652,0.39,76)],
      850:[(850,0,0.89,126),(852,0,0.15,138),(850,151,0.42,173)],
      851:[(851,0,0.81,97),(849,21,0.28,116),(852,64,0.47,122),(850,217,0.4,148)],
      852:[(852,0,0.96,117),(851,0,0.23,192)],
      853:[(853,0,0.95,109),(850,72,0.51,104),(852,6,0.47,84),(850,199,0.31,152)],
      854:[(854,0,0.95,88),(848,44,0.24,156),(849,77,0.26,86),(854,173,0.23,153)],
      855:[(855,0,0.96,89),(849,8,0.4,185),(851,23,0.53,81),(854,78,0.33,71)]
    }
    for i,n in enumerate(range(848,856)):
        x=np.zeros(round(rate*end[i]))
        for cue,ms,g,speed in layers[n]:
            y=resample_poly(clips[cue],100,speed)
            at=round(ms*.001*rate)
            L=min(len(y),len(x)-at)
            x[at:at+L]+=g*y[:L]
        if n in [850,851,853]:
            # A narrow metallic reflection, shared by the reward and tag cues.
            for j in [1771,2903,4019]:
                x[j:]+=x[:-j]*.16
        x=sosfilt(butter(2,57,fs=rate,btype='highpass',output='sos'),x)
        x[:38]*=np.linspace(0,1,38)
        x[-2112:]*=np.linspace(1,0,2112)
        x=norm(x)
        for _ in range(3):
            x=.83*np.tanh(x*gains[i]/max(.0001,x.std())/.83)
        yield n,np.rint(32767*x).astype('<i2').tobytes()

def verify(bank):
    files=[]
    for i,n in enumerate(range(848,856)):
        raw=(bank/f'{n}.pcm').read_bytes()
        y=np.frombuffer(raw,'<i2').astype(float)/32768
        first=np.flatnonzero(np.abs(y)>np.max(np.abs(y))*.1)
        assert len(y)==round(rate*end[i]) and len(first)>0 and first[0]<.052*rate,(n,len(y),first[:1])
        assert abs(y.mean())<.005 and y[0]==y[-1]==0 and .017<y.std()<.125 and .10<abs(y).max()<.84,(n,y.std(),y[0],y[-1],abs(y).max(),y.mean())
        files.append(hashlib.sha256(raw).digest())
        print('%d %4.2fs peak %.3f RMS %.4f onset %.1fms'%(n,end[i],abs(y).max(),y.std(),1000*first[0]/rate))
    assert len(set(files))==8
    print('PASS 8 boss hazard effects at 48 kHz, timing, level and uniqueness')

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('--takes',type=Path)
    p.add_argument('--verify',action='store_true')
    args=p.parse_args()
    root=Path(__file__).resolve().parents[1]/'Content/Audio'
    if not args.verify:
        if not args.takes:p.error('expected --takes for export or --verify for read-only checks')
        for n,raw in render(args.takes):(root/f'{n}.pcm').write_bytes(raw)
    verify(root)
