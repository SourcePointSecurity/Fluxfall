"""Mix the 20 original Moonsail and observatory cues for the game.
Use --takes with one numbered subdirectory per recording, or --verify with the
extracted project. No runtime generation or dependency on original WAV files.
"""
from pathlib import Path
from scipy.signal import butter,sosfilt,resample_poly
import numpy as np
import argparse,wave,math,hashlib

rate=48000
end=[.95,.50,.50,.62,1.10,.42,1.55,.86,.65,.82,.80,1.55,1.65,.95,1.10,1.80,.8,.39,.85,1.43]
gains=[.078,.070,.072,.088,.078,.067,.079,.112,.081,.094,.076,.075,.055,.054,.058,.050,.062,.047,.070,.069]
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
    clips={n:one(next((takes/str(n)).glob('*.wav'))) for n in range(780,800)}
    # Each event is a capture, start in ms, gain, and playback percentage.
    layers={
      780:[(780,0,.90,85),(783,0,.55,68),(784,108,.35,118),(780,204,.62,110),(788,331,.4,79),(780,429,.37,89)],
      781:[(781,0,.67,122),(782,22,.65,165),(799,96,.33,158),(781,147,.4,147)],
      782:[(782,0,.64,78),(781,34,.58,70),(792,161,.15,100),(799,105,.35,83)],
      783:[(783,0,.95,75),(785,32,.4,86),(783,79,.63,96),(784,73,.31,119),(782,12,.32,100)],
      784:[(784,0,.96,79),(784,208,.73,122),(783,608,.3,76),(781,759,.19,78)],
      785:[(785,0,.9,111),(783,0,.43,141),(781,35,.16,95),(782,10,.53,142)],
      786:[(786,0,.86,94),(794,0,.48,57),(784,153,.53,58),(794,486,.4,87),(784,707,.38,133),(781,1204,.58,121),(781,1371,.35,146)],
      787:[(787,0,.86,76),(791,10,.76,136),(785,3,.44,69),(787,35,.42,116),(795,76,.16,162)],
      788:[(788,0,1.,78),(788,134,.48,94),(793,67,.49,110),(781,172,.29,76)],
      789:[(789,0,.74,105),(797,0,.35,69),(799,65,.41,135),(791,3,.61,142),(789,185,.25,139)],
      790:[(790,0,.65,64),(790,117,.40,108),(795,14,.37,164),(787,64,.08,77),(789,160,.10,66)],
      791:[(791,0,.79,88),(793,11,.43,69),(792,104,.32,129),(789,358,.36,106),(799,609,.4,110),(780,643,.29,79)],
      792:[(792,0,.65,121),(793,0,.21,68),(795,126,.29,89),(799,438,.24,63),(794,794,.11,89)],
      793:[(793,0,.76,81),(792,18,.43,153),(794,166,.57,124),(788,473,.27,53)],
      794:[(794,0,.47,81),(793,22,.65,66),(793,279,.72,109),(784,188,.37,95),(799,416,.22,126)],
      795:[(795,0,.71,90),(783,0,.4,40),(791,252,.33,90),(792,546,.29,126),(788,1232,.09,61)],
      796:[(796,0,.82,96),(799,44,.34,163),(781,19,.30,124)],
      797:[(797,0,.86,97),(796,41,.44,157),(783,10,.13,168)],
      798:[(798,0,.72,120),(796,22,.60,71),(797,42,.57,87),(784,51,.28,132),(788,15,.18,69)],
      799:[(799,0,.87,98),(781,31,.28,124),(789,0,.33,141),(780,6,.53,88),(799,151,.34,127),(795,128,.09,159)]
    }
    for i,n in enumerate(range(780,800)):
        x=np.zeros(round(rate*end[i]))
        for cue,ms,g,speed in layers[n]:
            y=resample_poly(clips[cue],100,speed)
            at=round(ms*.001*rate)
            L=min(len(y),len(x)-at)
            x[at:at+L]+=g*y[:L]
        if n in [780,781,782,786,788,789,790,791,796,799]:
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
    for i,n in enumerate(range(780,800)):
        raw=(bank/f'{n}.pcm').read_bytes()
        y=np.frombuffer(raw,'<i2').astype(float)/32768
        first=np.flatnonzero(np.abs(y)>np.max(np.abs(y))*.1)
        assert len(y)==round(rate*end[i]) and len(first)>0 and first[0]<.052*rate,(n,len(y),first[:1])
        assert abs(y.mean())<.005 and y[0]==y[-1]==0 and .017<y.std()<.125 and .10<abs(y).max()<.84,(n,y.std(),y[0],y[-1],abs(y).max(),y.mean())
        files.append(hashlib.sha256(raw).digest())
        print('%d %4.2fs peak %.3f RMS %.4f onset %.1fms'%(n,end[i],abs(y).max(),y.std(),1000*first[0]/rate))
    assert len(set(files))==20
    print('PASS 20 Moonsail effects at 48 kHz, timing, level and uniqueness')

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
