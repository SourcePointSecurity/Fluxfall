"""Original Fieldcraft cues. Run with --verify to test shipped mono PCM."""
from HighwaterSound import Scene,read,write,RATE
import numpy as np
import hashlib,sys
def make(n):
    i=n-1600
    assert 0<=i<12
    s=Scene(n,[.22,.29,.44,.53,.61,.67,.72,.82,.77,.86,.91,.87][i])
    if i<2:
        s.snap(0,.65,.87)
        s.air(.015,.09,.41,2498,12885)
        s.snap(.039,.51,.65)
        if i==1:
            s.ring(.052,2461,.22,.53)
            s.air(.048,.12,.29,4202,12924)
    elif i<5:
        s.air(0,.14,.52,231,1872,.031,.44)
        s.snap(.026,[0,0,1.14,1.62,.68][i],.56)
        if i==2:
            s.bend(.034,.131,.49,105,1210,.009,.83,1.4,.2)
            s.snap(.112,.84,.52)
        elif i==3:
            s.air(.021,.21,.43,1762,6601)
            s.ring(.086,1187,.375,.49)
            s.bend(.04,.26,.42,1109,466,.036,.38,.64,.88)
        else:
            s.grains(.046,.30,43,.33,12500,4112)
            s.bend(.06,.47,.45,206,2736,.091,.4,1.42,1.02)
    elif i==5:
        for t in (0,.072):
            s.snap(t,1.04,.77)
            s.body(t,.86,.65)
            s.fizz(t+.02,.13,2591,.41)
        s.grains(.087,.38,64,.26,7800,1452)
    elif i==6:
        s.bend(0,.57,.91,3847,62,.009,.26,3.17,2.12)
        s.body(.043,1.24,.86)
        s.air(.053,.39,.54,190,6201)
    elif i==7:
        s.air(0,.40,.74,948,10823,.12,.51)
        s.body(.097,1.17,.7)
        s.ring(.129,766,.52,.55)
        for k in range(3):s.grains(.12+.075*k,.25,27,.47)
    elif i==8:
        s.air(.01,.26,.91,260,3887,.08,.43)
        s.snap(.036,1.73,.78)
        s.body(.053,1.35,.93)
        s.bend(.042,.49,.64,2322,113,.031,.42,1.9,1.18)
    elif i==9:
        s.fizz(.01,.29,1636,.56)
        s.air(.042,.39,.68,219,9428)
        s.body(.062,1.27,.76)
        s.bend(.09,.57,.51,84,1832,.12,.71,.62,.94)
        s.grains(.23,.44,79,.36,12182,2711)
    elif i==10:
        s.bend(.004,.51,.72,689,41,.016,.39,3.,2.1)
        s.body(.08,1.45,.89)
        s.air(.05,.52,.65,827,7235,.07,.48)
        s.ring(.213,1142,.68,.37)
        s.grains(.27,.36,72,.44,9231,4831)
    else:
        s.snap(.008,.933,.79)
        s.air(.041,.48,.45,1920,9472,.099,.37)
        s.bend(.064,.35,.59,263,2217,.035,.58,1.44,.82)
        s.ring(.142,1652,.59,.47)
        s.grains(.13,.48,60,.32,10540,2121)
    s.room(.14,.09 if i<5 else .16,5400)
    return s.finish(.066 if i<5 else .073,.68)
def main():
    known=set()
    for n in range(1600,1612):
        a=make(n)
        if '--verify' not in sys.argv:write(n,a)
        b=read(n)
        assert b.size==len(a) and abs(b[0])+abs(b[-1])<=.0001
        assert np.max(abs(b*32768-np.rint(a*32767)))<=1
        assert .025<np.std(b)<.078 and max(abs(b))<.70 and .18<len(b)/RATE<1
        known.add(hashlib.sha256(b.tobytes()).hexdigest())
    assert len(known)==12
    print('PASS 12 unique Fieldcraft sounds, depth 16 bits, rate 48 kHz, headroom and fades.')
if __name__=='__main__':main()
