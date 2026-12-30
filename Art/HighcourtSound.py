"""The Highcourt. 36 machine voices. Four original mono cues per chassis.
Re-run with --verify to compare the quantized sample bank to the sound designs.
"""
import re, sys, hashlib
from pathlib import Path
from HighwaterSound import Scene, read, write, RATE
import numpy as np

cards=(Path(__file__).resolve().parents[1]/'Source/Flux/HighcourtRules.h').read_text('utf-8-sig')
names=re.findall(r'\{(\d+),"([^"]+)",EKind::(\w+),\{EStrike::(\w+)', cards)
assert len(names)==36
def play(n):
    key,event=divmod(n-2423,4)
    host,name,flow,attack=names[key]
    mass=(1.17 if key>=30 else .89)+.051*(int(host)%7)
    length=[1.10,.84,.71,1.29][event]+.032*(key%3)
    s=Scene(n,length)
    shock=event==1
    cut=event==2
    # A two-stage mechanical intake, a heavy strike, a positive pressure
    # release when disrupted, and the final deceleration of each rotor.
    if event==0:
        for f in range(3):
            t=.025+f*(.115+.01*(key%7))
            s.snap(t,.31*mass,.35+f*.12)
            s.ring(t,1318/mass+f*17,.087,.14)
        s.air(.034,.88,.37,480,4040,.33,.31)
        s.bend(.057,.723,.44,168/mass,451/mass,.15,.40,1.56,.24)
        s.body(.393,mass,.39)
    elif shock:
        s.body(.005,mass,.933)
        s.snap(.001,.81*mass,.66)
        s.air(.028,.45,.58,98,3140,.004,.21)
        for j in range(3):
            s.snap(.061+(j+.25)*.074*mass,s.r.uniform(.19,.36),.2*(3-j))
    elif cut:
        s.snap(.003,.79*mass,.49)
        s.air(.022,.28,.39,1540,9470,.044,.23)
        s.bend(.004,.36,.43,990/mass,76,.003,.213,.57,.46)
        s.fizz(.149,.235,1846/mass,.18)
        for j in range(4):s.ring(.082+.02*j,1445/mass+s.r.uniform(0,1200),.1,.16)
    else:
        s.body(.015,1.3*mass,.93)
        s.bend(.009,.88,.34,191/mass,45,.005,.44,.64,.8)
        s.air(.003,.965,.612,99,3762,.03,.225)
        s.snap(.011,1.09,.5)
        for j in range(12):
            t=.112+.82*(j/12)**1.77
            s.snap(t,s.r.uniform(.17,.5),s.r.uniform(.1,.29))
            s.ring(t+.012,497/mass+s.r.uniform(0,1285),.23,.18)
    t=.013 if event else .162
    level=.47 if shock else .35 if cut else .33
    if flow=='Cinder':
        s.air(t,.265,level,466,2710)
        s.grains(t+.025,.393,44,.34,8780,4221)
        s.fizz(t+.01,.166,610,.34)
    elif flow=='Arc':
        for j in range(8):
            start=t+.14*(j/6.)**1.6
            s.fizz(start,.041,s.r.uniform(2240,7100),level)
            s.bend(start,.048,.19,982+24*j,175,.002,.094,.51,.56)
    elif flow=='Brine':
        s.air(t,.24,level,254,1159)
        for j in range(24):
            start=t+.388*s.r.uniform(0,1)
            v=s.r.uniform(124,1192)
            s.bend(start,.047,.153,v,v*2.17,.004,.071,.78,.38)
    elif flow=='Sun':
        s.bend(t,.382,level,163/mass,667/mass,.024,.28,.434,.57)
        for j in range(4):s.ring(t+j*.047,s.r.uniform(1112,2140),.155,.17)
    elif flow=='Void':
        s.air(t,.412,.51,98,566,.093,.21)
        for j in range(3):
            s.bend(t+.044*j,.38,level,81+14*mass,230-j*18,.03,.386,.33,.92)
    else:
        s.grains(t,.425,33,.21,12937,5532)
        for j in range(18):
            s.ring(t+s.r.uniform(0,.281),s.r.uniform(1285,5064),.147,.192)
    s.room(.181,.18 if key<30 else .23,5543)
    return s.finish([.053,.069,.058,.068][event],.60)

if __name__=='__main__':
    seen=set()
    total=0
    for number in range(2423,2567):
        y=play(number)
        if '--verify' not in sys.argv:write(number,y)
        x=read(number)
        assert .58<len(y)/RATE<1.55 and abs(x[0])+abs(x[-1])<.0001
        assert len(y)==len(x) and np.max(abs(x*32768-np.rint(y*32767)))<=1
        assert np.max(abs(x))<.61 and .022<np.std(x)<.078
        seen.add(hashlib.sha256(x.tobytes()).digest())
        total+=2*len(y)
    assert len(seen)==144
    print('Highcourt PASS',len(seen),'unique cues,',total,'bytes, 48k PCM')
