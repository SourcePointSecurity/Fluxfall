"""Far Shore effects. Run with --write to fill missing files, then without to verify.

Sounds are non-musical. Radio flutter, wood, turbines, armor, air and surf
are synthesized at 48 kHz. The follower variant preserves the corresponding
original Fluxfall shot transient and adds the sound of the exposed spring.
"""
from pathlib import Path
import sys,hashlib
import numpy as np
from scipy.signal import butter,sosfilt
from PartnerVoices import RATE,BANK,Motor,band,unit,TAU,resonance
from ShoreVoices import WetMotor

class Patch(WetMotor):
    def __init__(self,key,duration):
        self.rng=np.random.default_rng(5357200+key*113)
        self.seconds=duration
        self.size=round(RATE*duration)
        self.mix=np.zeros(self.size)
    def done(self,rms=.067,room=0):
        a=self.mix
        if room:
            for lag,w in ((.029,.143),(.071,.115),(.117,-.083),(.182,.046)):
                n=round(lag*RATE)
                a[n:]+=a[:-n]*w*room
        a=sosfilt(butter(2,[53,13500],fs=RATE,btype='bandpass',output='sos'),a)
        a[:74]*=np.linspace(0,1,74)
        fade=min(round(.057*RATE),len(a)//6)
        a[-fade:]*=np.linspace(1,0,fade)**1.43
        for _ in range(3):a=.8*np.tanh(unit(a)*rms/.8)
        return np.rint(a*32767).astype('<i2').tobytes()
    def shield(self,at,hz,gain):
        for k in range(6):
            off=at+k*.0113
            self.click(off,gain*(.75**k),hz*(1.47 if k%2 else .95),.024-k*.0027)
    def air(self,t,d,hz,gain):
        self.puff(t,d,hz*.53,min(14500,hz*3.),gain,.011,0,.28)
    def filter(self,lo,hi):
        self.mix=sosfilt(butter(2,[lo,hi],fs=RATE,btype='bandpass',output='sos'),self.mix)
    def wire(self,t,d,hz,count):
        x,u,p,n=self.block(t,d)
        snap=band(n,875,5270)
        body=band(n,112,3630)
        q=(.59+.41*np.cos((count-.12)*TAU*p+.25*body))**4
        x+=q*np.sin(hz*u*TAU+.47*snap)*np.minimum(1,u*400)*.37+q*body*.18

def radio(index):
    # Mark, hold, shelter, regroup, barrage, guard, wheel and blocked.
    span,hz,hi,clicks=[
     (.34,880,1610,2),(.31,1390,500,1),(.46,560,935,3),
     (.38,640,1760,2),(.50,1270,268,3),(.45,370,970,2),
     (.22,986,1222,1),(.24,407,230,2)][index]
    p=Patch(2567+index,span)
    p.air(.001,.11,1485,.56)
    p.click(.001,.7,2111,.0053)
    p.wire(.012,span*.79,hz,clicks)
    p.discharge(.026,span*.73,hz,hi,.56,58)
    for n in range(clicks):
        p.click(.022+span*.51*n/clicks,.4,820+hz*.38,.009)
    if index in (1,4,7):p.puff(.062,span*.59,146,784,.35,rate=38)
    if index==2:p.shield(.13,473,.31)
    if index==3:p.air(.24,.11,1681,.23)
    if index==5:p.discharge(.17,.17,119,243,.32,36)
    p.filter(260,5400)
    return p.done(.052 if index<6 else .039)

def wave(p,t,d,f,gain):
    x,u,q,n=p.block(t,d)
    w=.22+.78*np.sin(np.pi*q)**1.8
    density=np.interp(q,[0,.15,.25,.39,.72,1],[.01,.62,1,.88,.25,0])
    wall=unit(sosfilt(butter(2,f,btype='lowpass',fs=RATE,output='sos'),n))
    spray=band(n,1440,8220)
    x+=gain*(.71*wall*density+.35*spray*w*(.94+.06*np.sin(113*u)))
    p.foam(t+.05*d,d*.70,37,580,.41*gain)

def interface(key):
    # Name IDs live in Source/Flux/FarSound.h. Feedback is intentionally short.
    k=key-2575
    span=[.75,.65,.46,.74,1.28,1.39,1.34,.84,.83,.64,.26,.38,.91,.94,
          .32,.30,.46,.29,.58,.88,.96,1.02,1.06,1.5,.27][k]
    p=Patch(key,span);hit=1
    if k in (0,20):
        # Sky lance and storm impact have distinct tails and leading edges.
        p.puff(.001,.46,48,696,1.28,.002,39)
        p.discharge(.002,.61,346 if not k else 184,52,1.52,17)
        p.air(.013,.14,3110,.53);p.spatter(.06,.28,15,831,.011,.36)
        if k:wave(p,.14,.76,561,.64)
    elif k in (1,2,3,8,9,13,18,22,23):
        p.shield(.004,335+k*17,.63)
        p.air(.001,span*.68,1084,.44)
        p.discharge(.06,span*.75,143+k*18,906+k*38,.65,k+12)
        p.foam(.065,.47*span,6+(k%5),1317,.26)
        if k in (1,3,13,18,22,23):
            p.click(span*.41,.76,703+k*31,.028)
            p.discharge(span*.44,span*.51,396,1665,.72,7+k)
        if k in (8,9):
            p.throat(.064,span*.54,[168,117,312+k,246],.52,(480,1956),26,.09)
        if k in (13,22,23):wave(p,.09,span*.77,640,.55)
    elif k in (4,5,6,7,12,19,21):
        # Transport, cargo secured/lost, armor collapse, alarms and guardian.
        p.click(.002,.5,797,.016)
        p.puff(.001,.42,65,762,.67,.006,13)
        curve={4:[78,155,128,79],5:[93,182,388,271],6:[146,127,83,63],
               7:[238,96,81,142],12:[82,142,96,220],19:[147,327,584,791],21:[212,88,134,79]}[k]
        p.throat(.008,span*.91,curve,.92,(271+4*k,666+k*59),18+(k%3)*7,.19)
        p.discharge(.086,span*.39,176+13*k,62,.73,47)
        if k in (4,5):p.air(.19,span*.62,1992,.64)
        if k in (6,7):p.wire(.14,span*.58,287+23*k,3)
        if k==12:p.spatter(.17,.23,7,1670,.014,.63)
        if k==19:p.puff(.083,.7,1307,5580,.56,.23)
        if k==21:p.shield(.37,247,.77)
    elif k in (10,11,24):
        p.click(.002,.41,1645 if k!=11 else 608,.012)
        p.air(.013,span*.59,1941,.44)
        p.discharge(.021,span*.67,589+9*k,1471 if k==11 else 261,.34,51)
        hit=.63
    elif k in (14,15,16,17):
        p.shield(.002,392+(k-14)*327,.67)
        p.puff(.006,span*.87,200,3967,.6,.003)
        p.discharge(.01,span*.83,172+14*k,105 if k==14 else 273,.42,18)
        if k==16:p.air(.12,.27,386,.91)
        if k==17:p.spatter(.034,.094,8,1312,.009,.31)
        hit=.78
    return p.done(.073*hit,.74)

def job(key):
    p=Patch(key,.48+(key%4)*.029)
    k=key-2736
    p.click(.001,.58,716+71*k,.014)
    if k<8:
        # Light, courier, break, rescue, hold, hunt, race, scan.
        p.puff(.004,.33,381,3525,.43,.003)
        p.wire(.023,.32,880+k*61,1+k%3)
        if k==0:p.discharge(.014,.36,341,1994,.68,14)
        if k==1:p.shield(.094,415,.68)
        if k==2:p.discharge(.04,.31,802,77,1.12,50)
        if k==3:p.throat(.066,.36,[174,154,359,313],.66,(1102,2305),28)
        if k==4:p.puff(.066,.42,86,423,.66,.02,18)
        if k==5:p.spatter(.01,.24,12,890,.009,.53)
        if k==6:p.discharge(.07,.33,471,110,1.27,86)
        if k==7:p.foam(.038,.25,14,1827,.48)
    else:
        # Directional choices rise or fall. Footfalls read as felt impacts.
        high=(k%2)==1
        p.discharge(.012,.22,799 if high else 1379,1454 if high else 480,.56,32)
        p.puff(.004,.26,314,2550,.61,.019)
        if k>=10:p.click(.047,.41,432,.011)
        if k>=12:
            p.puff(.002,.27,66,575,1.36,.003)
            p.discharge(.01,.32,171 if high else 142,63,1.49)
            if high:p.spatter(.047,.18,9,1531,.008,.28)
    return p.done(.064 if k<8 or k>=12 else .037,.22)

def follower(i):
    # Original gun PCM is the passing shot from the same model (no outside samples).
    src=BANK/f'{2600+i*4}.pcm'
    shot=np.frombuffer(src.read_bytes(),'<i2').astype(float)/32768
    p=Patch(2838+i,len(shot)/RATE)
    p.mix+=shot
    p.click(.005,.11,1104+i*37,.008)
    p.click(.041,.085,2234-i*21,.009)
    p.discharge(.016,.12,1202+i*16,442+i*9,.072,90)
    return p.done(np.clip(shot.std(),.048,.085))

# Boss material signatures follow Highcourt::Cards 36..53, with paired gaps
# deliberately independent of the actual combat telegraph's duration.
def court(i,event):
    heavy=i>=15
    key=(2936+i*4 if not heavy else 2872+(i-15)*4)+event
    f=[87,263,156,144,182,126,244,201,115,108,282,309,139,223,181,101,215,143][i]
    shell=i%6
    span=[.78,.64,.55,1.08][event]+(.22 if heavy else .0)
    p=Patch(key,span)
    p.click(.001,.68,343+f*1.72,.012)
    p.puff(.003,.19,155,1262,.46,.0026)
    if event==0:
        # Warning. Each combat family has a recognizable physical rhythm.
        p.throat(.015,span*.78,[f*.72,f,f*1.64,f*(2.2 if heavy else 1.4)],.61,
                 (f*2.3+101,940+i*53),13+shell*3,.16,.027)
        if shell==0:
            p.click(.141,.68,913,.044);p.click(.182,.49,1360,.032)
            wave(p,.136,span*.7,636,.45)
        elif shell==1:
            p.discharge(.086,.52,313+f,1823,.72,16)
            p.wire(.2,.4,647+f,2)
        elif shell==2:
            for n in range(3):p.shield(.09+.153*n,f*2.53,.68)
        elif shell==3:
            wave(p,.064,span*.8,780,1.1);p.discharge(.05,span*.82,f*6,134,.81,41)
        elif shell==4:
            p.puff(.04,.31,384,5210,.68,.12);p.puff(.341,.38,522,7190,.5,.1)
        else:
            p.spatter(.103,.55,23,1433,.008,.39);p.air(.07,.62,476,.42)
    elif event==1:
        p.air(.001,.48,238,1.1)
        p.discharge(.003,span*.76,340+f,52+shell*5,1.67,31+shell)
        p.click(.061,.54,1814+i*53,.023)
        if shell in (0,3):wave(p,.064,.52,1100,.72)
        elif shell in (1,4):p.wire(.06,.33,438+f,3+shell)
        else:p.spatter(.052,.39,14,1422+i*50,.014,.64)
    elif event==2:
        p.shield(.007,f*3.99,.76);p.shield(.072,1904-f,.47)
        p.discharge(.064,.36,f*4.,f*8.3,.56,19+shell*3)
        p.spatter(.052,.28,12,2680,.008,.34)
    else:
        p.throat(.003,span*.74,[f*1.6,f,f*.65,66],.88,(f*2.+57,f*7.6),18+shell*2,.24)
        p.air(.04,.7,119,.76)
        p.spatter(.14,.57,16+shell,633+2.4*f,.025,.49)
        p.discharge(.28,.6,f*2.,69,1.15,19)
        if shell in (0,3):wave(p,.25,.72,471,.69)
        if heavy:p.air(.66,.48,508,.81)
    return key,p.done((.081 if heavy else .074) if event!=2 else .064,1.19 if heavy else .86)

def surf(i):
    p=Patch(2996+i,(1.82,1.94,1.71,.82)[i])
    wave(p,.012,p.seconds*.955,[424,226,711,558][i],.68)
    p.foam(.002,.38*p.seconds,33,736,.35)
    p.puff(.0,.26,91,700,.52,.0043)
    if i==1:p.throat(.13,1.06,[82,93,80,112,81],.36,(133,325),7,.14)
    if i==2:wave(p,.39,.94,624,.5)
    if i==3:
        p.discharge(.015,.36,437,81,.65,41)
        p.air(.056,.17,1150,.71)
    return p.done(.057 if i!=3 else .069,.21)

def data():
    for i in range(8):yield 2567+i,radio(i)
    for k in range(2575,2600):yield k,interface(k)
    for k in range(2736,2750):yield k,job(k)
    for i in range(34):yield 2838+i,follower(i)
    for i in range(18):
        for e in range(4):yield court(i,e)
    for i in range(4):yield 2996+i,surf(i)
def run(write):
    seen=set();keys=set();rms=[];peaks=[];starts=[]
    for k,b in data():
        f=BANK/f'{k}.pcm'
        a=np.frombuffer(b,dtype='<i2').astype(float)/32768
        peak=max(abs(a));noise=a.std()
        start=np.flatnonzero(abs(a)>.08*peak)[0]/RATE
        assert 8000<=len(b)<=192000 and a[0]==a[-1]==0 and abs(a.mean())<.002,(k,'boundaries',len(b),a[0],a[-1],a.mean())
        assert start<.032 and .025<noise<.098 and .09<peak<.83,(k,'levels',start,noise,peak)
        if write and not f.exists():f.write_bytes(b)
        assert f.read_bytes()==b,(k,'stale render')
        keys.add(k);seen.add(hashlib.sha256(b).digest());rms.append(noise);peaks.append(peak);starts.append(start)
    assert len(keys)==len(seen)==157
    print('PASS 157 effects, 72 boss gestures, 34 follower reports, 47 radio and traversal signals, 4 coastal sounds')
    print(f'{min(rms):.3f} to {max(rms):.3f} RMS, peak {max(peaks):.3f}, latest onset {1000*max(starts):.2f} ms')
if __name__=='__main__':run('--write' in sys.argv)
