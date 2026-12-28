"""Mix the 12 original Afterstorm weapons cues for the game.
Use --takes with one numbered subdirectory per recording, or --verify with the
extracted project. No runtime generation or dependency on original WAV files.
"""
from pathlib import Path
from scipy.signal import butter,sosfilt,resample_poly
import numpy as np
import argparse,wave,math,hashlib

rate=48000
end=[0.27,1.023,0.31,0.54,1.375,0.44,0.91,1.458,0.61,0.745,1.261,0.286]
gains=[0.075,0.053,0.036,0.095,0.047,0.043,0.081,0.046,0.051,0.092,0.052,0.035]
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
    clips={n:one(next((takes/str(n)).glob('*.wav'))) for n in range(886,898)}
    # Each event is a capture, start in ms, gain, and playback percentage.
    layers={
      886:[(886,0,0.82,122),(892,0,0.22,118),(888,15,0.35,119),(889,3,0.34,125),(886,24,0.31,164)],
      887:[(887,0,0.82,78),(888,77,0.28,85),(890,386,0.71,91),(894,688,0.58,116),(887,836,0.5,139)],
      888:[(888,0,0.87,101),(887,31,0.21,154)],
      889:[(889,0,0.87,88),(895,14,0.32,129),(892,0,0.56,102),(891,25,0.21,139),(889,39,0.14,129)],
      890:[(890,0,0.84,91),(888,132,0.68,85),(896,389,0.21,145),(896,499,0.33,141),(893,701,0.69,126),(887,1158,0.56,91)],
      891:[(891,0,0.81,85),(897,45,0.41,116),(888,85,0.22,147)],
      892:[(892,0,0.91,83),(889,0,0.49,118),(895,19,0.29,158),(892,39,0.22,129),(891,124,0.12,143)],
      893:[(894,0,0.75,87),(893,322,0.69,76),(887,837,0.52,121),(894,1112,0.84,135)],
      894:[(894,0,0.76,78),(891,25,0.32,101),(888,111,0.47,104),(897,409,0.42,78)],
      895:[(895,0,0.84,82),(889,0,0.56,86),(892,4,0.33,89),(889,15,0.34,119),(892,25,0.39,132),(894,141,0.19,114)],
      896:[(890,0,0.81,88),(896,281,0.36,95),(896,403,0.37,109),(896,512,0.39,96),(893,698,0.57,158),(887,907,0.87,88),(889,1041,0.15,133)],
      897:[(897,0,0.82,84),(888,11,0.38,152),(887,45,0.31,139)]
    }
    for i,n in enumerate(range(886,898)):
        x=np.zeros(round(rate*end[i]))
        for cue,ms,g,speed in layers[n]:
            y=resample_poly(clips[cue],100,speed)
            at=round(ms*.001*rate)
            L=min(len(y),len(x)-at)
            x[at:at+L]+=g*y[:L]
        x=sosfilt(butter(2,57,fs=rate,btype='highpass',output='sos'),x)
        x[:38]*=np.linspace(0,1,38)
        x[-2112:]*=np.linspace(1,0,2112)
        x=norm(x)
        for _ in range(3):
            x=.83*np.tanh(x*gains[i]/max(.0001,x.std())/.83)
        yield n,np.rint(32767*x).astype('<i2').tobytes()

def verify(bank):
    files=[]
    for i,n in enumerate(range(886,898)):
        raw=(bank/f'{n}.pcm').read_bytes()
        y=np.frombuffer(raw,'<i2').astype(float)/32768
        first=np.flatnonzero(np.abs(y)>np.max(np.abs(y))*.1)
        assert len(y)==round(rate*end[i]) and len(first)>0 and first[0]<.052*rate,(n,len(y),first[:1])
        assert abs(y.mean())<.005 and y[0]==y[-1]==0 and .017<y.std()<.125 and .10<abs(y).max()<.84,(n,y.std(),y[0],y[-1],abs(y).max(),y.mean())
        files.append(hashlib.sha256(raw).digest())
        print('%d %4.2fs peak %.3f RMS %.4f onset %.1fms'%(n,end[i],abs(y).max(),y.std(),1000*first[0]/rate))
    assert len(set(files))==12
    print('PASS 12 Afterstorm weapons effects at 48 kHz, timing, level and uniqueness')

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
