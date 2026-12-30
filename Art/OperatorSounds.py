"""78 original mechanical moments. 48 kHz PCM from the Fluxfall layer engine.
Each power has a startup, a light repeat and a resolution. This script needs
the existing Art/HighwaterSound.py and the operator art roster.
"""
import sys,hashlib,argparse
import numpy as np
sys.dont_write_bytecode=True
from OperatorRoster import ROSTER,ROOT,PROJECT
sys.path.insert(0,str(PROJECT/'Art'))
from HighwaterSound import Scene,RATE
AUDIO=ROOT/'Content/Audio'
CUES=range(1726,1804)
# First resonant frequency, fall time, chamber size, excitation, ratchet.
LAYERS=[
 (832,.51,.79,'blade',3),(142,.73,1.31,'hammer',2),(1093,.65,.82,'spray',6),
 (681,.45,.73,'spark',6),(196,.62,1.13,'chain',4),(1311,.66,.84,'wing',3),
 (329,.47,.94,'blade',2),(441,.41,1.04,'bolt',4),(771,.84,.72,'well',3),
 (128,.59,1.38,'hammer',3),(1227,.47,.82,'spark',3),(587,.73,1.02,'blade',2),
 (1463,.88,.87,'glass',4),(1591,.37,.62,'wing',6),(291,.53,.99,'bolt',1),
 (555,.68,.92,'jet',3),(234,.64,1.18,'chain',3),(376,.52,.77,'spray',2),
 (987,.71,.71,'glass',5),(1287,.61,.83,'jet',3),(1489,.49,.73,'blade',5),
 (189,.73,1.25,'drill',6),(424,.76,.88,'well',3),(812,.45,.76,'wing',4),
 (997,.57,.95,'glass',2),(1271,.94,.87,'well',6)]
def sound(n):
    k,e=divmod(n-1726,3)
    tone,d,w,mode,ticks=LAYERS[k]
    length=d*(1.17,.57,.92)[e]+.123
    s=Scene(n,length)
    t=.004
    power=(.82,.46,.97)[e]
    span=length*.79
    pitch=tone*(1.,1.31,.84)[e]
    # The same physical source is excited in a different way at each moment.
    if mode=='hammer':
        s.body(t,w,power)
        s.bend(t,span,power*.97,pitch*2.36,61.,grit=2.3,power=3.)
        s.air(t,span,power,63,720,.003,.41)
        s.ring(t+.017,pitch*3.4,span,.31)
    elif mode=='blade':
        s.air(t,span,.83,580,5110,.071,.34)
        s.bend(t,span,power*.73,pitch*.43,pitch*1.83,attack=.05,fall=.4,grit=1.4)
        s.ring(t+span*.31,pitch,span*.64,power*.33)
    elif mode=='spray':
        s.air(t,span,power*.77,117,4805,.021,.38)
        s.grains(t,span,37,.43,7210,925)
        s.bend(t+.018,span,power*.48,pitch,pitch*.31,grit=2.7,power=1.6)
    elif mode=='spark':
        s.fizz(t,span*.8,pitch*2.86,.61)
        s.bend(t,span*.71,power*.61,pitch*1.62,pitch*.51,attack=.013,grit=2.34)
        s.grains(t+.026,span*.78,24,power*.47,8861)
    elif mode=='wing':
        s.air(t,span,power*.73,612,4270,.037,.55)
        s.bend(t,span*.71,power*.47,pitch*.79,pitch*1.73,attack=.021,grit=1.57)
        s.bend(t+.024,span*.89,power*.55,pitch*1.85,pitch*.37,attack=.028,grit=1.32)
    elif mode=='chain':
        s.grains(t,span*.87,16,power*.26,4570)
        s.ring(t,pitch*4.9,span*.57,.62)
        for j in range(ticks):s.snap(t+j*.049,w*(1.-.12*j),.64-.072*j)
        s.bend(t,span,power*.68,pitch*.64,pitch*1.46,grit=2.1)
    elif mode=='bolt':
        s.snap(t,w*.86,.91)
        s.bend(t,span*.66,power,pitch*3.86,pitch*.3,grit=1.61,power=3.34)
        s.air(t+.022,span*.72,.61,84,4100,.003,.32)
    elif mode=='well':
        s.air(t,span,.61,62,1731,.069,.55)
        s.bend(t,span,power*.46,pitch*.59,pitch*1.57,attack=.07,grit=1.16)
        s.bend(t+.011,span,power*.49,pitch*1.13,pitch*.34,attack=.024,grit=1.81)
        s.grains(t+.044,span*.63,17,power*.27,11500)
    elif mode=='glass':
        s.ring(t,pitch,span,.64)
        s.fizz(t,span*.72,pitch*3.58,.61)
        s.grains(t+.027,span*.56,37,.46,9604,2330)
    elif mode=='jet':
        s.air(t,span,power*.77,89,1650,.017,.72)
        s.bend(t,span,power*.68,pitch*.35,pitch*1.69,attack=.023,grit=1.88)
        s.air(t+.034,span*.55,power*.59,789,8127,.031,.5)
    elif mode=='drill':
        s.air(t,span,power*.73,312,2762,.031,.53)
        s.bend(t,span,power*.79,pitch*.88,pitch*3.93,attack=.02,grit=3.1)
        s.fizz(t,span,pitch*9.11,.72)
    else:raise AssertionError(mode)
    if e==0:
        s.snap(.002,w,.82)
        s.body(.029,w,.67)
        for j in range(ticks):
            b=.063+.037*j
            s.snap(b,w*.38,.32-.03*j)
        s.air(span*.28,span*.54,.53,201,3384,.011,.53)
    elif e==1:
        s.snap(.001,w*.68,.62)
        s.bend(.006,span*.62,.58,386/w,110/w,grit=1.97,power=2.93)
    else:
        s.body(.005,w*1.21,.79)
        s.bend(.004,span,.72,pitch*1.06,74./w,grit=1.75,power=2.74)
        s.air(.017,span*.78,.68,114,4279,.001,.42)
        s.grains(.052,span*.62,ticks*4,.32,8867)
    s.room(.19+.087*w,.12)
    target=(.056,.042,.066)[e]
    return np.rint(s.finish(target,.61)*32767).astype('<i2').tobytes()
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--verify',action='store_true')
    p.add_argument('--preview',action='store_true')
    opts=p.parse_args()
    seen=set();levels=[];frames=0;proof=[]
    for n in CUES:
        k,e=divmod(n-1726,3)
        blob=sound(n)
        assert ROSTER[k].i*3+1660+e==n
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
        out=PROJECT/'Saved/Release13/Operators48Proof/Cues.wav'
        out.parent.mkdir(exist_ok=True,parents=True)
        with wave.open(str(out),'wb') as w:
            w.setnchannels(1);w.setsampwidth(2);w.setframerate(RATE);w.writeframes(b''.join(proof))
    print(f'PASS {len(seen)} unique 48 kHz mono PCM cues, {frames*2:,} bytes, RMS {min(levels):.3f} to {max(levels):.3f}')
if __name__=='__main__':main()
