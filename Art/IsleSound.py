"""Original mechanical wildlife and warning effects for the Brass Isles.
No loops or music. Run python -B Art/IsleSound.py [--verify].
"""
import sys,hashlib
import numpy as np
from HighwaterSound import Scene,read,write,OUT,RATE
def sculpt(n):
    k,a=divmod(n-1460,4)
    s=Scene(n,(1.65,1.125,.98,1.27)[a])
    size=(.83,1.69,1.1)[k]
    if a==0:
        if k==0:
            # Hooves on the glass deck, antlers ringing as the animal turns.
            for t in (0,.115,.51,.585,.88):
                s.body(t,.72,.53)
                s.snap(t+.01,.73,.59)
                s.grains(t,.13,11,.24)
            s.bend(.55,1.01,.58,340,107,attack=.1,fall=.43,power=2.8,grit=.39)
            s.ring(.89,1775,.64,.3)
        elif k==1:
            for i in range(8):
                t=.082*i+.005*(i%3)
                s.body(t,size,.59)
                s.snap(t+.036,1.74,.75)
                s.air(t,.21,.36,145,2056)
            s.air(.66,.88,.63,360,4039,.14,.52)
            s.bend(.54,.99,.91,224,46,grit=3.2,fall=.48)
        else:
            for t in (0,.46,.87):
                s.air(t,.70,1,158,990,.114,.43)
                s.air(t+.03,.50,.42,850,6460,.15)
                s.bend(t,.62,.57,112,44,.088,.58,grit=1.3)
            s.fizz(.29,.68,850,.30)
    if a==1:
        # Two short catches distinguish a breakable charge from ambience.
        for j,t in enumerate((0,.17)):
            s.snap(t,size,.94)
            s.bend(t,.13,.44,(1600,563,2203)[k],(630,88,615)[k],fall=.44,grit=.69)
        s.air(.18,.84,.85,(811,115,328)[k],(5240,2105,9630)[k],.46,.99)
        s.bend(.19,.83,.58,(163,56,216)[k],(917,214,1193)[k],.38,.99,power=.52,grit=(.05,2,.86)[k])
        if k==0:
            for f in (529,1875,3273):s.ring(.36,f,.74,.265)
        elif k==1:
            for j in range(8):s.snap(.38+j*.07,1.24,.41)
        else:s.grains(.38,.68,102,.5,11081,881)
    if a==2:
        s.body(0,size*1.1,1.1);s.snap(.008,size,.74)
        if k==0:
            for i in range(5):
                s.fizz(.014*i,.48,3160-i*434,.29)
            s.air(.042,.62,.5,921,7107,.054)
        elif k==1:
            s.air(.034,.83,.8,125,1287)
            s.grains(.074,.59,50,.43,7217,441)
            s.body(.115,1.51,.73)
        else:
            for j in range(7):
                t=j*.023
                s.fizz(t,.39,1782-j*185,.42)
                s.air(t,.07,.67,1157,10128)
            s.air(.042,.67,.61,147,988,.039,.46)
    if a==3:
        s.air(0,.099,.8,387,7686,.034)
        s.body(.038,1.37*size,.91)
        s.snap(.05,1.12,.91)
        for j in range(15):
            t=.074+j**1.83*.0051
            s.snap(t,s.r.uniform(.36,.91)*size,.29*(1.-j/19.))
        s.grains(.097,.74,55,.34,12040,1155)
        s.bend(.083,1.13,.76,(982,368,1332)[k],(187,48,124)[k],.029,.32,2.37,1.3)
    s.room(.425,.195,5600)
    return s.finish((.104,.081,.110,.098)[a],.72)
def main():
    check='--verify' in sys.argv
    tags=set()
    for n in range(1460,1472):
        cue=sculpt(n)
        if not check:write(n,cue)
        raw=read(n)
        assert len(raw)==len(cue) and np.allclose(raw*32768,np.rint(cue*32767),atol=1)
        assert max(abs(raw))<.746 and .032<np.std(raw)<.119
        assert abs(raw[0])+abs(raw[-1])<.001
        tags.add(hashlib.sha256(raw.tobytes()).hexdigest())
    assert len(tags)==12
    print('PASS 3 guardians x 4 spatial cues, 48k mono, fades, peak and level')
if __name__=='__main__':main()
