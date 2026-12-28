"""Mix the 12 original Sliprace, Build Room and bounty cues for the game.
Use --takes with one numbered subdirectory per recording, or --verify with the
extracted project. No runtime generation or dependency on original WAV files.
"""
from pathlib import Path
from scipy.signal import butter,sosfilt,resample_poly
import numpy as np
import argparse,wave,math,hashlib

rate=48000
end=[.90,1.10,.85,.48,.64,1.25,.32,.41,.25,.70,.53,1.06]
gains=[.045,.069,.052,.045,.038,.068,.038,.032,.031,.048,.051,.062]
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
    clips={n:one(next((takes/str(n)).glob('*.wav'))) for n in range(916,928)}
    # Each event is a capture, start in ms, gain, and playback percentage.
    layers={
      916:[(916,0,.80,96),(916,294,.35,116),(924,32,.17,70)],
      917:[(917,0,.88,96),(922,0,.44,57),(918,114,.24,77),(916,224,.43,89),(924,652,.27,85)],
      918:[(918,0,.86,102),(916,65,.3,91),(920,88,.18,88)],
      919:[(919,0,.87,92),(923,5,.25,117)],
      920:[(920,0,.88,75),(917,0,.24,111),(916,127,.23,131)],
      921:[(921,0,.81,104),(919,0,.22,78),(919,271,.37,98),(916,0,.39,84),(916,481,.26,128)],
      922:[(922,0,.9,89),(924,71,.16,123)],
      923:[(923,0,.89,102),(924,12,.34,99),(919,34,.18,139)],
      924:[(924,0,.87,95),(922,20,.27,122)],
      925:[(925,0,.86,105),(923,68,.38,123),(919,152,.31,86)],
      926:[(926,0,.86,85),(924,50,.27,95),(926,112,.32,137)],
      927:[(927,0,.72,92),(922,0,.31,65),(921,22,.51,111),(926,102,.49,143),(919,310,.31,125),(927,306,.36,116)]
    }
    for i,n in enumerate(range(916,928)):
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
    for i,n in enumerate(range(916,928)):
        raw=(bank/f'{n}.pcm').read_bytes()
        y=np.frombuffer(raw,'<i2').astype(float)/32768
        first=np.flatnonzero(np.abs(y)>np.max(np.abs(y))*.1)
        assert len(y)==round(rate*end[i]) and len(first)>0 and first[0]<.052*rate,(n,len(y),first[:1])
        assert abs(y.mean())<.005 and y[0]==y[-1]==0 and .017<y.std()<.125 and .10<abs(y).max()<.84,(n,y.std(),y[0],y[-1],abs(y).max(),y.mean())
        files.append(hashlib.sha256(raw).digest())
        print('%d %4.2fs peak %.3f RMS %.4f onset %.1fms'%(n,end[i],abs(y).max(),y.std(),1000*first[0]/rate))
    assert len(set(files))==12
    print('PASS 12 Sliprace, Build Room and bounty effects at 48 kHz, timing, level and uniqueness')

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
