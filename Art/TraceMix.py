"""Mix the 18 original Weatherline cues for the game.
Use --takes with one numbered subdirectory per recording, or --verify with the
extracted project. No runtime generation or dependency on original WAV files.
"""
from pathlib import Path
from scipy.signal import butter,sosfilt,resample_poly
import numpy as np
import argparse,wave,math,hashlib

rate=48000
end=[0.35,0.36,0.31,0.34,0.34,0.36,0.66,0.61,0.66,0.74,0.69,0.73,0.27,0.21,0.24,0.35,0.32,0.32]
gains=[0.055,0.055,0.052,0.052,0.056,0.056,0.071,0.071,0.072,0.054,0.053,0.056,0.047,0.043,0.046,0.051,0.044,0.047]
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
    clips={n:one(next((takes/str(n)).glob('*.wav'))) for n in range(856,874)}
    # Each event is a capture, start in ms, gain, and playback percentage.
    layers={
      856:[(856,0,0.82,96),(871,13,0.31,119),(857,74,0.1,131)],
      857:[(857,0,0.7,91),(856,11,0.49,119),(871,35,0.25,93)],
      858:[(858,0,0.83,94),(872,16,0.19,117),(859,66,0.23,84)],
      859:[(859,0,0.72,96),(858,13,0.4,110),(872,31,0.15,102)],
      860:[(860,0,0.75,96),(873,26,0.29,115),(861,34,0.13,131)],
      861:[(861,0,0.83,94),(860,12,0.33,105),(873,29,0.09,92)],
      862:[(862,0,0.85,106),(856,0,0.42,86),(871,13,0.44,84),(871,74,0.16,135),(865,41,0.16,115)],
      863:[(863,0,0.78,96),(858,19,0.51,89),(859,8,0.38,103),(866,19,0.21,132),(872,33,0.24,72)],
      864:[(864,0,0.83,108),(860,9,0.45,76),(861,29,0.3,101),(873,42,0.31,85),(867,21,0.29,82)],
      865:[(865,0,0.84,90),(856,0,0.32,102),(871,36,0.33,81),(871,122,0.19,144),(857,412,0.14,83)],
      866:[(866,0,0.81,87),(858,0,0.41,103),(859,123,0.24,92),(872,22,0.21,87),(858,359,0.18,113)],
      867:[(867,0,0.63,96),(860,11,0.35,98),(861,24,0.22,124),(866,37,0.52,74),(873,63,0.43,84),(873,226,0.29,111),(873,353,0.17,136),(860,449,0.19,142)],
      868:[(868,0,0.83,96),(870,8,0.28,77),(861,4,0.12,139)],
      869:[(869,0,0.7,84),(859,6,0.31,138),(868,2,0.17,114)],
      870:[(870,0,0.72,103),(873,19,0.17,126),(868,4,0.12,143)],
      871:[(871,0,0.66,81),(856,17,0.23,132),(871,43,0.28,149)],
      872:[(872,0,0.56,84),(858,5,0.38,94),(866,8,0.2,119),(859,48,0.22,135)],
      873:[(873,0,0.53,114),(873,21,0.32,151),(861,13,0.17,119),(866,5,0.14,151)]
    }
    for i,n in enumerate(range(856,874)):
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
    for i,n in enumerate(range(856,874)):
        raw=(bank/f'{n}.pcm').read_bytes()
        y=np.frombuffer(raw,'<i2').astype(float)/32768
        first=np.flatnonzero(np.abs(y)>np.max(np.abs(y))*.1)
        assert len(y)==round(rate*end[i]) and len(first)>0 and first[0]<.052*rate,(n,len(y),first[:1])
        assert abs(y.mean())<.005 and y[0]==y[-1]==0 and .017<y.std()<.125 and .10<abs(y).max()<.84,(n,y.std(),y[0],y[-1],abs(y).max(),y.mean())
        files.append(hashlib.sha256(raw).digest())
        print('%d %4.2fs peak %.3f RMS %.4f onset %.1fms'%(n,end[i],abs(y).max(),y.std(),1000*first[0]/rate))
    assert len(set(files))==18
    print('PASS 18 Weatherline effects at 48 kHz, timing, level and uniqueness')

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
