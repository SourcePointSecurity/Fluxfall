"""Rainfront spray, pressure-pan cues and three elemental reactions."""
from HighwaterSound import Scene, read, write, RATE
import numpy as np
import sys, hashlib
def play(n):
    k=n-2412
    mode=k%4
    opening=k<4
    detonate=k>=8
    span=.46+.027*mode if opening else .84+.045*mode
    s=Scene(n,span)
    if not detonate:
        depth=.64 if opening else 1.3
        if mode==0:
            # Short, rising, heavily damped bubbles and a trailing wash.
            s.air(.002,.284*depth,.402,179,5313,.008,.086)
            for j in range(16 if opening else 28):
                cue=.015+j*.0105+s.r.uniform(0,.016)
                a=s.r.uniform(388.,4633.)
                s.bend(cue,s.r.uniform(.017,.081),.27,a,a*1.62,.002,.029,.46,.01)
            s.air(.075,.28*depth,.19,95,957,.035,.15)
        elif mode==1:
            s.air(.002,.184*depth,.63,80,1234,.03,.108)
            s.grains(.025,.316*depth,29,.415,7200,230)
            s.bend(.014,.22*depth,.41,633,104,.004,.133,2.,1.1)
        elif mode==2:
            for j,f in enumerate((1144,3751,5205,2169,6810)):
                s.ring(.001+j*.017,f,.185*depth,.14)
            s.grains(.026,.22*depth,22,.33,11615,3230)
            s.air(.001,.266*depth,.3,1401,6203,.041,.152)
        else:
            s.air(.003,.256*depth,.63,155,2764,.048,.103)
            s.bend(.012,.235*depth,.17,1982,642,.024,.176,1.3,.11)
            s.air(.081,.226*depth,.3,1211,6480,.038,.122)
        if opening:s.snap(.004,.78+.071*mode,.27)
        else:
            s.body(.063,1+.086*mode,.507)
            s.air(.018,.53,.24,85+mode*34,1566,.15,.37)
            s.bend(.098,.456,.24,78+mode*15,372+mode*37,.056,.229,.66,.18)
            s.grains(.232,.332,26,.23,9782,4368)
    elif k==8:
        s.body(.003,.94,.62)
        for j in range(6):
            s.fizz(.019+j*(.03+.006*j),.066,4959-362*j,.36)
            s.air(.013+j*.043,.042,.36,1123,7340)
        s.bend(.008,.414,.46,1196,116,.002,.134,.96,.95)
    elif k==9:
        s.snap(.001,1.06,.49)
        s.body(.011,.71,.41)
        for j in range(14):
            s.ring(.019+s.r.uniform(0,.174),1236+s.r.uniform(0,5800),.22,.132)
        s.air(.111,.415,.34,260,1705,.092,.27)
        s.grains(.022,.476,46,.452,11646,2300)
    else:
        s.snap(.004,1.7,.31)
        s.body(.009,1.35,.559)
        s.air(.006,.52,.53,187,2815,.028,.286)
        s.air(.148,.65,.58,1752,8438,.172,.206)
        s.grains(.142,.508,57,.14,6564,1345)
    s.room(.148,.17,6423)
    return s.finish(.046 if opening else .063,.607)
if __name__=='__main__':
    seen=set()
    for key in range(2412,2423):
        y=play(key)
        if '--verify' not in sys.argv:write(key,y)
        a=read(key)
        assert len(a)==len(y) and abs(a[0])+abs(a[-1])<.0001 and .3<len(a)/RATE<1.1
        assert np.max(abs(a*32768-np.rint(y*32767)))<=1 and np.max(abs(a))<.64
        assert .018<np.std(a)<.08,(key,np.std(a))
        seen.add(hashlib.sha256(a.tobytes()).digest())
    assert len(seen)==11
    print('Rainfront cues PASS 11 contacts, pulses and elemental replies at 48000 Hz')
