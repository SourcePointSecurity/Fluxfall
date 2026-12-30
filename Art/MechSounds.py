"""Thirty original non-musical mechanical tells for the hostile foundry rigs.

Use the same deterministic 48 kHz layer engine as HighwaterSound.
Each family has arrival, warning, attack, super, interruption and wreck.
"""
from pathlib import Path
import sys,hashlib,argparse
import numpy as np
sys.dont_write_bytecode=True
ART=Path(__file__).resolve().parent
ROOT=ART.parent
PROJECT=ROOT if (ROOT/'Rounds/VerifyMotion.py').is_file() else ROOT.parents[2]
sys.path.insert(0,str(PROJECT/'Art'))
from HighwaterSound import Scene,RATE
AUDIO=ROOT/'Content/Audio'
CUES=range(1680,1710)
VOICE=('Raspjaw','Gravebell','Dreadwing','Blind Sun','Red Headsman')
ACTION=('arrival','prime','release','super','sever','wreck')
def sound(n):
    k,e=divmod(n-1680,6)
    weight=(.68,1.49,.79,.98,1.27)[k]
    throat=(617,187,1297,821,269)[k]
    length=(.63,.74,.48,1.12,.52,.86)[e]*(.94+.10*weight)
    s=Scene(n,length)
    # Each family announces a different moving mechanism. The same gesture
    # returns in the heavy warning, behind a separate, longer attack sound.
    def device(t,power,long):
        d=(.53 if long else .32)*weight
        if k==0:
            for i in range(5 if long else 3):
                s.snap(t+.046*i,.48-.023*i,power*(.85-.09*i))
            s.air(t,d,power*.54,322,2900,.053,.62)
            s.bend(t+.03,d,power*.77,687,201,grit=3.1,power=2.1)
        elif k==1:
            s.ring(t,212,d,power*.89)
            s.bend(t+.023,d,power*.67,339,71,grit=1.9,power=2.4)
            s.air(t+.015,d,power*.69,58,387,.035,.42)
            s.body(t+.082,1.18,power*.63)
        elif k==2:
            for j in range(2):
                a=t+j*.061
                s.air(a,d,power*.51,1120,4820,.071,.45)
                s.bend(a+.014,d,power*.44,2830-j*210,507,attack=.054,fall=.41,grit=1.51)
            s.grains(t,d,22,power*.29,11440)
        elif k==3:
            s.bend(t,d,power*.34,730,1231,attack=.065,fall=.63,grit=1.1)
            s.bend(t+.028,d,power*.37,592,1173,attack=.044,fall=.72,grit=1.63)
            s.air(t,d,power*.46,696,2103,.062,.44)
            s.fizz(t+.126,d*.79,2115,power*.37)
        else:
            s.air(t,d,power*.65,277,1909,.051,.56)
            s.bend(t+.024,d,power*.65,441,104,grit=2.31,power=2.85)
            for i in range(3):
                s.snap(t+.063*i,1.39-.13*i,power*(.57-.08*i))
            s.ring(t+.14,923,d*.68,power*.43)
    if e==0:
        if k in (0,1,4):
            s.body(.014,weight,.61)
            s.snap(.059,weight,.62)
        else:
            s.air(.005,.26,.66,213,2512,.039,.43)
            s.bend(.018,.19,.52,627,140,grit=.99)
        device(.105,.69,False)
    elif e==1:
        s.snap(.004,weight,.72)
        s.air(.023,.41,.32,610,6120,.061,.51)
        device(.082,.9,False)
        s.ring(.269,throat*1.17,.34,.34)
    elif e==2:
        s.body(.005,weight,1.19)
        s.snap(.001,weight,.87)
        if k==0:
            s.snap(.057,.53,.91)
            s.bend(.049,.17,.66,534,117,grit=2.9)
            s.air(.062,.19,.77,1381,6801)
        if k==1:
            s.air(.003,.3,1.31,65,1860)
            s.air(.014,.31,.53,1103,9015)
            s.bend(.001,.29,1.1,139,41,grit=1.1,power=3.4)
        if k==2:
            s.fizz(.014,.28,3451,.97)
            s.bend(.017,.23,.67,1638,279,power=2.8)
        if k==3:
            s.air(.018,.32,.67,310,7300)
            s.fizz(.028,.27,2310,.81)
            s.bend(.023,.38,.48,773,128,grit=3.26)
        if k==4:
            s.ring(.026,712,.36,.84)
            s.air(.011,.32,1.,145,5850,.038,.31)
            s.snap(.122,.91,.55)
    elif e==3:
        s.body(.004,.94,.72)
        s.snap(.017,weight,.89)
        s.snap(.154,weight,.75)
        s.bend(.086,.68,.62,118,354,attack=.094,fall=.69,power=.74,grit=2.3)
        device(.241,.87,True)
        s.air(.281,.61,.69,177,2614,.063,.71)
        s.ring(.571,throat,.42,.35)
    elif e==4:
        s.snap(.002,.71,.95)
        s.bend(.025,.31,.67,throat*1.33,93,grit=3.11)
        s.fizz(.035,.263,3871,.72)
        s.grains(.091,.32,24,.46)
        s.air(.047,.25,.57,259,8184)
    else:
        s.body(.013,weight*1.21,1.)
        s.air(.004,.54,.94,74,3504)
        s.fizz(.014,.39,2413,.43)
        for j in range(4):
            t=.064+j*.099+s.r.uniform(0,.038)
            s.snap(t,weight*(1.-.13*j),.68-.085*j)
            s.ring(t+.017,throat*(1.+j*.241),.32,.32-.039*j)
        s.grains(.084,.59,37,.28,7440,637)
    s.room(.2+.06*weight,.145)
    target=(.045,.054,.067,.06,.054,.057)[e]
    return np.rint(s.finish(target,.61)*32767).astype('<i2').tobytes()
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--verify',action='store_true')
    p.add_argument('--preview',action='store_true')
    opts=p.parse_args()
    seen=set();levels=[];frames=0;proof=[]
    for n in CUES:
        k,e=divmod(n-1680,6)
        blob=sound(n)
        path=AUDIO/f'{n}.pcm'
        if not opts.verify:
            path.parent.mkdir(exist_ok=True,parents=True)
            path.write_bytes(blob)
        assert path.read_bytes()==blob,(n,'stale')
        sig=hashlib.sha256(blob).digest()
        assert sig not in seen
        seen.add(sig)
        x=np.frombuffer(blob,'<i2').astype('f')/32768.
        assert x[0]==x[-1]==0 and .28<len(x)/RATE<1.39
        assert abs(x.mean())<.001 and .03<float(x.std())<.075 and abs(x).max()<=.62,(n,x.std(),abs(x).max())
        levels.append(float(x.std()));frames+=len(x)
        if opts.preview:proof.append(blob+bytes(int(.14*RATE)*2))
    if opts.preview:
        import wave
        out=PROJECT/'Saved/Release13/MechProof/Cues.wav'
        out.parent.mkdir(exist_ok=True,parents=True)
        with wave.open(str(out),'wb') as w:
            w.setnchannels(1);w.setsampwidth(2);w.setframerate(RATE);w.writeframes(b''.join(proof))
    print(f'PASS {len(seen)} unique 48 kHz mono PCM cues, {frames*2:,} bytes, RMS {min(levels):.3f} to {max(levels):.3f}')
if __name__=='__main__':main()
