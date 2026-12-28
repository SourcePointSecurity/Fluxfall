"""Mix the 24 original pet and talent cues for the game.
Use --takes with one numbered subdirectory per recording, or --verify with the
extracted project. No runtime generation or dependency on original WAV files.
"""
from pathlib import Path
from scipy.signal import butter,sosfilt,resample_poly
import numpy as np
import argparse,wave,math,hashlib

rate=48000
end=[.71,.33,.68,.72, .73,.33,.48,.79, .71,.33,.84,.74, .74,.33,.64,.78, .72,.33,.69,.67, .25,.50,.42,.93]
gains=[.069,.050,.075,.064, .061,.045,.060,.055, .057,.045,.058,.060, .053,.045,.053,.052, .061,.048,.060,.053, .035,.060,.042,.058]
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
    clips={n:one(next((takes/str(n)).glob('*.wav'))) for n in range(800,824)}
    # Each event is a capture, start in ms, gain, and playback percentage.
    layers={
      800:[(800,0,1,90),(801,128,.32,120),(803,134,.56,114),(817,315,.23,76)],
      801:[(801,0,.63,126),(817,27,.48,90),(817,108,.44,108),(813,105,.37,93)],
      802:[(802,0,.9,83),(813,5,.37,71),(801,16,.4,76),(802,115,.38,127)],
      803:[(803,0,.75,108),(800,205,.28,142),(817,354,.40,77)],
      804:[(804,0,.85,105),(805,175,.30,80),(807,225,.63,145),(808,317,.14,130)],
      805:[(805,0,.72,119),(807,28,.60,96),(807,112,.23,149)],
      806:[(806,0,.9,75),(805,45,.53,95),(801,76,.47,142),(806,155,.64,125)],
      807:[(807,0,.8,88),(804,144,.73,105),(821,324,.36,130)],
      808:[(808,0,.76,90),(810,208,.54,110),(811,345,.63,165),(819,157,.11,126)],
      809:[(809,0,.66,136),(810,77,.32,109),(811,22,.53,66)],
      810:[(810,0,.62,82),(808,54,.59,121),(823,76,.36,142),(809,59,.13,68)],
      811:[(811,0,.76,93),(811,134,.74,129),(811,235,.57,161),(808,372,.32,172)],
      812:[(812,0,.66,79),(815,69,.38,141),(813,28,.44,78),(813,221,.45,101)],
      813:[(813,0,.86,99),(813,101,.77,128),(820,180,.33,120)],
      814:[(814,0,.66,76),(821,18,.44,130),(813,0,.61,132),(807,176,.32,155)],
      815:[(815,0,.54,116),(813,7,.43,116),(812,211,.29,116)],
      816:[(816,0,.64,92),(817,49,.42,118),(818,137,.32,149),(819,83,.34,79)],
      817:[(817,0,.86,89),(817,88,.76,130),(818,36,.34,141),(809,24,.14,166)],
      818:[(818,0,.92,78),(817,3,.51,77),(818,85,.76,118),(818,161,.67,137),(816,145,.24,121)],
      819:[(819,0,.7,115),(819,154,.27,147),(816,117,.33,122),(818,280,.18,119)],
      820:[(820,0,.91,120),(820,35,.22,153)],
      821:[(821,0,.77,87),(823,6,.59,157),(820,8,.65,123)],
      822:[(822,0,.89,74),(820,39,.32,89),(811,30,.14,61)],
      823:[(823,0,.93,92),(821,0,.51,75),(823,114,.74,122),(809,66,.19,110)]
    }
    for i,n in enumerate(range(800,824)):
        x=np.zeros(round(rate*end[i]))
        for cue,ms,g,speed in layers[n]:
            y=resample_poly(clips[cue],100,speed)
            at=round(ms*.001*rate)
            L=min(len(y),len(x)-at)
            x[at:at+L]+=g*y[:L]
        if n in [800,802,804,807,808,810,812,814,816,818,821,823]:
            # A narrow metallic reflection, on pet actions and two UI confirmations.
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
    for i,n in enumerate(range(800,824)):
        raw=(bank/f'{n}.pcm').read_bytes()
        y=np.frombuffer(raw,'<i2').astype(float)/32768
        first=np.flatnonzero(np.abs(y)>np.max(np.abs(y))*.1)
        assert len(y)==round(rate*end[i]) and len(first)>0 and first[0]<.052*rate,(n,len(y),first[:1])
        assert abs(y.mean())<.005 and y[0]==y[-1]==0 and .017<y.std()<.125 and .10<abs(y).max()<.84,(n,y.std(),y[0],y[-1],abs(y).max(),y.mean())
        files.append(hashlib.sha256(raw).digest())
        print('%d %4.2fs peak %.3f RMS %.4f onset %.1fms'%(n,end[i],abs(y).max(),y.std(),1000*first[0]/rate))
    assert len(set(files))==24
    print('PASS 24 pet effects at 48 kHz, timing, level and uniqueness')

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
