"""Mix the 18 original operator and Court cues for the game.
Use --takes with one numbered subdirectory per recording, or --verify with the
extracted project. No runtime generation or dependency on original WAV files.
"""
from pathlib import Path
from scipy.signal import butter,sosfilt,resample_poly
import numpy as np
import argparse,wave,math,hashlib

rate=48000
end=[0.56,0.31,0.52,0.39,0.61,0.21,0.42,0.49,0.95,0.48,1.18,0.46,1.35,0.69,1.4,1.1,0.46,0.66]
gains=[0.057,0.038,0.054,0.042,0.068,0.035,0.062,0.048,0.048,0.082,0.047,0.068,0.053,0.071,0.053,0.079,0.062,0.054]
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
    clips={n:one(next((takes/str(n)).glob('*.wav'))) for n in range(898,916)}
    # Each event is a capture, start in ms, gain, and playback percentage.
    layers={
      898:[(898,0,0.86,92),(901,0,0.38,131),(900,104,0.27,161),(899,330,0.15,153)],
      899:[(899,0,0.78,116),(901,0,0.32,130),(900,18,0.26,158)],
      900:[(900,0,0.88,93),(898,0,0.3,112),(900,97,0.51,115),(899,70,0.21,131),(915,0,0.3,153)],
      901:[(901,0,0.78,86),(905,0,0.26,143),(898,22,0.37,140)],
      902:[(902,0,0.82,84),(903,0,0.46,92),(905,17,0.44,84),(904,180,0.52,135)],
      903:[(903,0,0.75,117),(905,0,0.24,176)],
      904:[(904,0,0.87,104),(902,0,0.44,151),(903,0,0.65,76),(911,23,0.15,141)],
      905:[(905,0,0.92,75),(903,193,0.34,135),(905,37,0.28,167)],
      906:[(906,0,0.85,83),(908,0,0.42,123),(907,640,0.23,141)],
      907:[(907,0,0.84,128),(909,0,0.67,69),(907,34,0.38,81),(914,110,0.22,90)],
      908:[(908,0,0.77,74),(906,0,0.22,121),(908,392,0.62,127),(909,773,0.17,97)],
      909:[(909,0,0.85,98),(908,0,0.22,171),(899,56,0.25,73),(907,34,0.2,148)],
      910:[(910,0,0.88,96),(910,160,0.42,113),(911,639,0.24,78),(906,0,0.22,113)],
      911:[(911,0,0.86,91),(911,117,0.57,137),(903,0,0.45,89),(907,3,0.46,136),(914,178,0.34,151)],
      912:[(912,0,0.87,84),(912,96,0.32,118),(909,0,0.45,67),(913,742,0.16,179)],
      913:[(913,0,0.91,61),(913,32,0.41,106),(902,6,0.47,103),(912,59,0.28,94)],
      914:[(914,0,0.97,92),(901,0,0.58,67),(914,51,0.36,157),(907,0,0.21,184)],
      915:[(915,0,0.88,87),(913,0,0.37,147),(900,16,0.37,82),(915,145,0.36,132)]
    }
    for i,n in enumerate(range(898,916)):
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
    for i,n in enumerate(range(898,916)):
        raw=(bank/f'{n}.pcm').read_bytes()
        y=np.frombuffer(raw,'<i2').astype(float)/32768
        first=np.flatnonzero(np.abs(y)>np.max(np.abs(y))*.1)
        assert len(y)==round(rate*end[i]) and len(first)>0 and first[0]<.052*rate,(n,len(y),first[:1])
        assert abs(y.mean())<.005 and y[0]==y[-1]==0 and .017<y.std()<.125 and .10<abs(y).max()<.84,(n,y.std(),y[0],y[-1],abs(y).max(),y.mean())
        files.append(hashlib.sha256(raw).digest())
        print('%d %4.2fs peak %.3f RMS %.4f onset %.1fms'%(n,end[i],abs(y).max(),y.std(),1000*first[0]/rate))
    assert len(set(files))==18
    print('PASS 18 operator and Court effects at 48 kHz, timing, level and uniqueness')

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
