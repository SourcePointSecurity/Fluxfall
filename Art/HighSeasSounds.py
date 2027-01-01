"""A deterministic mechanical foley bank for signatures and player-directed chain steps."""
import hashlib,sys
import numpy as np
from HighSeas import BOOK,ROOT
from HighwaterSound import Scene,RATE

AUDIO=ROOT/'Content/Audio'
SOURCES={
 'compass':'ratchet', 'helmet':'lock', 'kite':'sail','net':'rope',
 'reef':'forge','ferry':'hull','lantern':'flame','cutlass':'blade',
 'gull':'sail','sluice':'lock','keel':'hull','vent':'pressure',
 'pearl':'glass','bell':'forge','cannon':'pressure','scope':'ratchet',
 'eel':'spark','squid':'rope','lens':'glass','floe':'blade',
 'hook':'ratchet','cross':'lock','crescent':'rope','cloud':'spark'}
SHAPES=dict(Cross='blade',Volley='ratchet',Orbit='sail',Shield='lock',Pillar='pressure',
            Wake='hull',Spray='flame',Tow='rope',Mend='glass',Lance='spark',Crush='forge',Chain='ratchet')

def sound(n):
    if n<3096:
        origin,part=divmod(n-3000,4)
        figure=SOURCES[BOOK[origin].motif]
    else:
        path,step=divmod(n-3096,2)
        origin,col=divmod(path,3)
        r=BOOK[origin].routes[col]
        figure=SHAPES[r.third if step else r.second]
        part=step+4
    duration=(.664,.368,.735,.486,.433,.595)[part]*(1+.023*(origin%6))
    s=Scene(n,duration)
    d=duration*.84
    f=(.88+.044*(origin%7))*(1.,1.48,.8,.94,1.14,.85)[part]
    t=.006
    if figure=='ratchet':
        for j in range(3+origin%3):
            a=t+j*.092*d
            s.snap(a,(.58+.084*j)*f,.47)
            s.air(a,d*.34,.45,2090,8440,.005,.5)
        s.bend(t,d,.34,416*f,119*f,.012,.48,2.1,1.8)
    elif figure=='lock':
        s.body(t,1.14,.74)
        s.air(t,d,.95,93,2070,.021,.43)
        s.bend(t,d*.72,.49,712*f,94*f,.003,.52,1.91,3.6)
        s.snap(t+d*.48,.87,.54)
    elif figure=='sail':
        for j in range(2):
            a=t+j*d*.22
            s.air(a,d*.59,.94,230+170*j,4310+210*j,.039,.44)
            s.grains(a,d*.44,16,.17,5630,1740)
            s.bend(a,d*.61,.25,(330+260*j)*f,192*f,.038,.41,1.2,1.7)
    elif figure=='rope':
        for j in range(4):
            a=t+d*(.08*j+.012*j*j)
            s.air(a,d*.41,.47,142,2100+480*j,.017,.55)
            s.bend(a,d*.37,.31,212*f,602*f,.027,.36,.86,1.42)
            s.grains(a,d*.26,11,.19,3320,1040)
    elif figure=='forge':
        s.snap(t,1.3,.81)
        s.body(t,.91,1.04)
        s.ring(t+.021,342*f,d*.87,.39)
        s.grains(t,d*.73,21,.28,5500,1950)
    elif figure=='hull':
        s.air(t,d,.86,65,1220,.033,.54)
        s.body(t,.88,.82)
        s.bend(t,d,.59,245*f,51,.013,.42,2.2,1.2)
        s.grains(t+.012,d*.36,31,.24,4700,1630)
    elif figure=='flame':
        s.air(t,d,.94,241,3820,.015,.52)
        s.fizz(t,d*.55,1720*f,.32)
        s.grains(t,d*.77,37,.47,9250,2090)
        s.bend(t,d*.67,.52,118*f,342*f,.013,.61,.62,1.13)
    elif figure=='blade':
        s.snap(t,.89,.87)
        s.bend(t,d*.76,.47,1594*f,352*f,.009,.41,1.89,1.13)
        s.bend(t+.11*d,d*.66,.48,324*f,1455*f,.023,.51,1.51,1.27)
        s.air(t,d,.92,530,6600,.008,.43)
    elif figure=='pressure':
        s.body(t,1.54,.94)
        s.air(t,d,1.16,120,5110,.004,.58)
        s.bend(t,d*.81,.64,532*f,48,.004,.54,3.72,3.23)
        s.grains(t,d*.68,31,.28,3190,970)
    elif figure=='glass':
        s.grains(t,d*.69,24,.31,7270,2400)
        s.ring(t,837*f,d*.74,.36)
        s.bend(t,d*.8,.37,418*f,1112*f,.027,.49,1.73,.88)
        s.air(t,d,.72,530,4710,.019,.41)
    else:
        s.fizz(t,d*.89,1330*f,.55)
        s.fizz(t+.009,d*.56,2120*f,.37)
        s.snap(t,.68,.71)
        s.bend(t,d*.63,.51,924*f,106*f,.005,.35,3.62,3.72)
    if part==0: s.snap(t,.78,.53)
    if part==1: s.air(t,d*.43,.4,2100,5610,.004,.48)
    if part==2: s.body(t,.97,.71)
    if part==3: s.bend(t,d*.61,.41,421*f,73,.008,.64,1.33,3.12)
    if part==4: s.snap(t+.12*d,.62,.49)
    if part==5: s.body(t+.013,.89,.79)
    s.room(.16 if part in (1,3) else .29,.083 if part==1 else .14)
    rms=(.056,.042,.061,.041,.051,.058)[part]
    return np.rint(s.finish(target=rms,peak=.6)*32767).astype('<i2').tobytes()

def verify(write=False):
    fingerprints=set()
    frames=0
    for n in range(3000,3240):
        path=AUDIO/f'{n}.pcm'
        signal=sound(n)
        if write and (not path.exists() or path.read_bytes()!=signal):
            path.write_bytes(signal)
        assert path.read_bytes()==signal,n
        data=np.frombuffer(signal,'<i2').astype(float)/32768
        assert data[0]==data[-1]==0 and .28*RATE<len(data)<RATE,n
        assert abs(data.mean())<.001 and .027<data.std()<.07 and abs(data).max()<=.61,n
        fingerprints.add(hashlib.sha256(signal).digest())
        frames+=len(data)
    assert len(fingerprints)==240
    print(f'High Seas SFX PASS  3000-3239  {len(fingerprints)} PCM cues   {frames/RATE:.2f}s')

if __name__=='__main__':
    verify('--verify' not in sys.argv)
