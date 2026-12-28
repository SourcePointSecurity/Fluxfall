"""Mix the 24 original Furnaceback and Rayvolt cues for the game.
Use --takes with one numbered subdirectory per recording, or --verify with the
extracted project. No runtime generation or dependency on original WAV files.
"""
from pathlib import Path
from scipy.signal import butter,sosfilt,resample_poly
import numpy as np
import argparse,wave,math,hashlib

rate=48000
end=[1.35,0.95,0.72,1.2,0.82,0.95,0.68,0.78,0.22,0.98,1.25,0.94,0.55,1.25,0.65,1.2,0.65,0.86,0.25,1.15,0.6,0.58,0.44,0.85]
gains=[0.074,0.066,0.09,0.068,0.083,0.073,0.097,0.087,0.049,0.085,0.074,0.071,0.074,0.064,0.082,0.069,0.098,0.079,0.048,0.092,0.061,0.077,0.059,0.074]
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
    clips={n:one(next((takes/str(n)).glob('*.wav'))) for n in range(824,848)}
    # Each event is a capture, start in ms, gain, and playback percentage.
    layers={
      824:[(824,0,0.66,66),(829,35,0.84,74),(826,370,0.39,60),(827,680,0.22,69)],
      825:[(825,0,0.87,78),(829,64,0.37,113),(825,335,0.35,93)],
      826:[(826,0,0.77,84),(830,145,0.65,80),(827,194,0.14,153)],
      827:[(827,0,0.75,71),(826,0,0.38,85),(837,145,0.24,61),(827,234,0.28,117)],
      828:[(828,0,0.83,77),(840,8,0.56,84),(827,93,0.3,65)],
      829:[(829,0,0.91,82),(827,85,0.15,143),(825,343,0.38,77)],
      830:[(830,0,0.92,68),(840,70,0.43,124),(831,153,0.18,80)],
      831:[(831,0,0.84,83),(830,7,0.85,122),(841,120,0.47,76)],
      832:[(832,0,0.86,106),(842,18,0.26,127)],
      833:[(833,0,0.81,81),(824,30,0.27,55),(826,4,0.55,70),(830,398,0.48,60)],
      834:[(834,0,0.75,70),(837,84,0.31,65),(838,280,0.42,71),(841,480,0.28,58)],
      835:[(835,0,0.8,68),(837,4,0.64,105),(842,258,0.24,80),(835,404,0.42,141)],
      836:[(836,0,0.93,86),(835,5,0.33,137),(840,54,0.38,129)],
      837:[(837,0,0.74,86),(839,33,0.42,80),(834,470,0.36,135)],
      838:[(838,0,0.91,73),(836,112,0.47,76),(838,177,0.3,118)],
      839:[(839,0,0.89,83),(837,8,0.31,62),(835,362,0.59,69),(841,610,0.22,101)],
      840:[(840,0,0.97,79),(836,4,0.52,120),(830,36,0.27,74),(839,75,0.23,143)],
      841:[(841,0,0.85,83),(835,36,0.57,64),(836,40,0.42,98),(842,270,0.27,100)],
      842:[(842,0,0.76,107),(841,11,0.22,177)],
      843:[(843,0,0.82,68),(840,7,0.47,74),(837,3,0.33,67),(841,289,0.35,67)],
      844:[(844,0,0.9,81),(842,164,0.55,125),(834,15,0.13,156)],
      845:[(845,0,0.79,76),(829,27,0.57,117),(827,197,0.13,116)],
      846:[(846,0,0.73,76),(842,10,0.35,128),(832,113,0.52,142)],
      847:[(847,0,0.88,89),(842,35,0.47,77),(842,114,0.44,101),(842,214,0.48,130),(841,225,0.24,92)]
    }
    for i,n in enumerate(range(824,848)):
        x=np.zeros(round(rate*end[i]))
        for cue,ms,g,speed in layers[n]:
            y=resample_poly(clips[cue],100,speed)
            at=round(ms*.001*rate)
            L=min(len(y),len(x)-at)
            x[at:at+L]+=g*y[:L]
        if n in [824,825,829,830,831,833,834,835,837,839,840,841,843,844,845,847]:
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
    for i,n in enumerate(range(824,848)):
        raw=(bank/f'{n}.pcm').read_bytes()
        y=np.frombuffer(raw,'<i2').astype(float)/32768
        first=np.flatnonzero(np.abs(y)>np.max(np.abs(y))*.1)
        assert len(y)==round(rate*end[i]) and len(first)>0 and first[0]<.052*rate,(n,len(y),first[:1])
        assert abs(y.mean())<.005 and y[0]==y[-1]==0 and .017<y.std()<.125 and .10<abs(y).max()<.84,(n,y.std(),y[0],y[-1],abs(y).max(),y.mean())
        files.append(hashlib.sha256(raw).digest())
        print('%d %4.2fs peak %.3f RMS %.4f onset %.1fms'%(n,end[i],abs(y).max(),y.std(),1000*first[0]/rate))
    assert len(set(files))==24
    print('PASS 24 Furnaceback and Rayvolt effects at 48 kHz, timing, level and uniqueness')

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
