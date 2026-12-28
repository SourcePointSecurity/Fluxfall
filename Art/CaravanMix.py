"""Mix the Caravan encounter and weapon cues from the original Sound WAVs.

Run with --takes pointing to the private numbered working directories 760-779
or use --verify in the extracted source for a read-only PCM and timing check.
The micro-edits use only these recordings. The small valve puff and payout
were extremely quiet. The pressure cues share the exhaust of the launchers
and the seal punch adds the heavy ram catch. No original file is rewritten.
"""
from pathlib import Path
from scipy.signal import butter,sosfilt,resample_poly
import numpy as np
import argparse,wave,math,hashlib

rate=48000
end=[.90,.65,.80,.50,1.10,.70,.50,.85,.36,.62,.45,.19,.48,.25,.35,.62,.32,.82,.70,.46]
gains=[.087,.103,.072,.078,.081,.094,.072,.061,.055,.097,.080,.045,.072,.054,.055,.095,.060,.067,.064,.065]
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
    clips={n:one(next((takes/str(n)).glob('*.wav'))) for n in range(760,780)}
    # Each event is a capture, start in ms, gain, and playback percentage.
    layers={
      760:[(760,0,.70,102),(778,25,.48,73),(768,505,.55,85),(771,793,.45,74)],
      761:[(761,0,1.,84),(770,16,.47,69),(761,140,.78,103),(766,153,.30,69)],
      762:[(762,0,1.,95),(762,82,.57,118),(762,187,.43,130),(760,72,.095,135),(763,418,.11,85)],
      763:[(763,0,.65,112),(772,15,.60,148),(773,124,.82,78)],
      764:[(764,0,.53,99),(760,199,.17,69),(774,110,.39,62),(768,779,.41,120)],
      765:[(765,0,.74,62),(769,2,.36,68),(765,143,.73,81),(761,156,.35,107)],
      766:[(766,0,.78,116),(773,57,.65,103),(766,94,.37,139)],
      767:[(767,0,.85,100),(761,0,.32,160),(778,101,.64,140),(763,278,.20,162),(771,398,.48,124)],
      768:[(768,0,.80,104),(771,95,.45,135),(774,148,.36,146)],
      769:[(769,0,.92,96),(768,13,.28,115),(765,5,.70,62)],
      770:[(770,0,.72,96),(761,6,.41,133),(766,39,.33,112)],
      771:[(771,0,.55,100),(773,13,.25,117)],
      772:[(772,0,.64,163),(772,80,.73,140),(772,161,.75,118),(762,7,.54,143)],
      773:[(773,0,.62,92),(771,46,.45,113)],
      774:[(774,0,.68,100),(778,55,.46,128),(771,165,.22,71)],
      775:[(775,0,.93,62),(770,0,.28,69),(769,16,.29,65),(762,72,.53,65),(766,134,.29,119)],
      776:[(776,0,.35,98),(775,0,.89,84),(762,2,.41,77),(765,35,.49,140),(763,33,.13,163)],
      777:[(777,0,.62,120),(778,32,.24,117),(771,131,.51,66),(774,222,.47,124),(773,330,.35,95),(763,405,.24,143)],
      778:[(778,0,.77,102),(774,10,.34,89),(771,264,.63,94),(771,310,.52,127),(777,237,.37,148)],
      779:[(779,0,.86,93),(774,1,.43,79),(770,142,.29,115)]
    }
    for i,n in enumerate(range(760,780)):
        x=np.zeros(round(rate*end[i]))
        for cue,ms,g,speed in layers[n]:
            y=resample_poly(clips[cue],100,speed)
            at=round(ms*.001*rate)
            L=min(len(y),len(x)-at)
            x[at:at+L]+=g*y[:L]
        if n in [767,771,773,777,778]:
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
    for i,n in enumerate(range(760,780)):
        raw=(bank/f'{n}.pcm').read_bytes()
        y=np.frombuffer(raw,'<i2').astype(float)/32768
        first=np.flatnonzero(np.abs(y)>np.max(np.abs(y))*.1)
        assert len(y)==round(rate*end[i]) and len(first)>0 and first[0]<.052*rate,(n,len(y),first[:1])
        assert abs(y.mean())<.005 and y[0]==y[-1]==0 and .017<y.std()<.125 and .10<abs(y).max()<.84,(n,y.std(),y[0],y[-1],abs(y).max(),y.mean())
        files.append(hashlib.sha256(raw).digest())
        print('%d %4.2fs peak %.3f RMS %.4f onset %.1fms'%(n,end[i],abs(y).max(),y.std(),1000*first[0]/rate))
    assert len(set(files))==20
    print('PASS 20 Caravan effects at 48 kHz, timing, level and uniqueness')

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
