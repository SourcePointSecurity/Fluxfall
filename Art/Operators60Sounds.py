"""Original dry-dock machinery for the Signal Crew. 48 kHz mono signed PCM.

This uses Fluxfall's procedural foley renderer. No samples or music.
Each bank stores an arm, repeat and release, in save ID order.
"""
import argparse
import hashlib
import sys

import numpy as np

sys.dont_write_bytecode=True
from Operators60 import ROSTER,ROOT
from HighwaterSound import Scene,RATE

FIRST=2900
AUDIO=ROOT/'Content/Audio'


def cue(n):
    index,phase=divmod(n-FIRST,3)
    pilot=ROSTER[index]
    length=(.687,.332,.761)[phase]*(1.+.028*(index%5))
    scene=Scene(n,length)
    power=(.81,.5,1.)[phase]
    scale=(1.,1.23,.83)[phase]
    t=.006
    d=.82*length
    name=pilot.key
    if name=='aris':  # spring-loaded spreader
        for j in range(5):
            q=t+j*.073*d
            scene.snap(q,.39+.076*j,.37*power)
            scene.air(q,d*.49,.55*power,630+j*130,6110+j*320,.014,.42)
        scene.bend(t,d,.42*power,315*scale,1921*scale,.034,.31,1.5,1.39)
    elif name=='beck':  # clapper followed by the returning counterweight
        scene.body(t,1.32,power)
        scene.ring(t+.014,227*scale,d,.48*power)
        scene.bend(t,d*.5,.41*power,486*scale,79,.004,.46,2.1,2.8)
        scene.bend(t+.22*d,d*.48,.39*power,118.,406*scale,.04,.58,1.8,3.0)
        scene.snap(t+.48*d,1.21,.74*power)
    elif name=='ceto':  # three gas pockets and a liquid draw-down
        scene.air(t,d,power,210,1400,.019,.53)
        for j in range(3):
            q=t+j*d*.173
            scene.bend(q,d*.4,.54*power,(190+j*20)*scale,(630+j*151)*scale,.009,.32,1.41,.81)
            scene.grains(q,d*.3,16,.31*power,4200,1220)
    elif name=='dian':  # two opposing sliding rails
        scene.snap(t,.72,.84*power)
        scene.bend(t,d*.68,.65*power,934,211*scale,.003,.35,1.22,1.69)
        scene.bend(t+.018,d*.64,.38*power,193,1518*scale,.022,.44,1.69,2.5)
        scene.air(t+.033,d,.64*power,720,6800,.035,.37)
    elif name=='enzo':  # purge valve under pressure
        scene.air(t,d*.72,1.21*power,61,650,.018,.54)
        scene.bend(t,d*.83,.68*power,640*scale,67,.011,.36,2.93,2.1)
        scene.grains(t,d*.68,31,.26*power,2600,550)
        scene.ring(t+d*.46,410*scale,d*.49,.31*power)
    elif name=='faye':  # staggered launches
        for fraction in (0.,.19):
            q=t+d*fraction
            scene.air(q,d*.56,.77*power,341,4020,.037,.41)
            scene.fizz(q+.022,d*.45,(1520+610*fraction)*scale,.38*power)
            scene.bend(q,d*.39,.46*power,287.,1344.*scale,.042,.64,1.82,.46)
    elif name=='goro':  # hydraulic bolts and energy discharge
        scene.body(t,1.41,1.21*power)
        scene.snap(t+.015,1.21,.68*power)
        scene.air(t+.021,d*.88,.78*power,119,2140,.008,.48)
        scene.fizz(t+.24*d,d*.45,1350*scale,.43*power)
    elif name=='hali':  # rolling drum with particulate shell
        for j in range(4):
            q=t+d*(.09*j+.013*j*j)
            scene.body(q,.49+j*.19,power*(.62-.09*j))
            scene.grains(q,d*.26,11,.21*power,3600,600)
        scene.bend(t,d,.59*power,346*scale,55,.004,.31,3.4,2.3)
    elif name=='ivar':  # indexing pins
        scene.grains(t,d*.56,31,.41*power,9340,1540)
        for j in range(4):
            q=t+d*j*.094
            scene.snap(q,.52,.57*power)
            scene.bend(q,d*.27,.53*power,(1180+230*j)*scale,278.,.002,.36,2.63,1.71)
    elif name=='lumi':  # pump impeller, ceramic resonance
        scene.ring(t,787*scale,d*.84,.29*power)
        scene.air(t,d,.57*power,225,2190,.07,.6)
        scene.bend(t,d*.73,.48*power,224.,643*scale,.039,.44,.67,.73)
        scene.grains(t+.12*d,d*.53,20,.29*power,6750,910)
    elif name=='pax':  # convoy coupling
        scene.body(t,1.15,power)
        scene.air(t,d,.95*power,181,1285,.025,.46)
        scene.snap(t+.041,.93,.69*power)
        scene.snap(t+.19*d,.69,.57*power)
        scene.bend(t,d*.76,.56*power,217*scale,79,.007,.49,3.8,.98)
    elif name=='yara':  # tightening vortex
        scene.air(t,d,.76*power,264,3720,.053,.41)
        for j in range(4):
            q=t+d*(1-.72**j)
            scene.bend(q,d*.36,.44*power,331*scale,1514*scale,.016,.53,1.73,2.72)
            scene.air(q,d*.33,.63*power,716+j*207,5318,.04,.36)
    if phase==0:
        scene.snap(.003,.69,.33)
    elif phase==2:
        scene.body(t+.017,.91,.56)
    scene.room(.17 if phase==1 else .34,.092 if phase==1 else .17)
    return np.rint(scene.finish(target=(.059,.044,.064)[phase],peak=.6)*32767.).astype('<i2').tobytes()


def verify(write=False):
    seen=set()
    frames=0
    levels=[]
    for p in ROSTER:
        for phase in range(3):
            number=FIRST+3*(p.i-48)+phase
            path=AUDIO/f'{number}.pcm'
            data=cue(number)
            if write and (not path.exists() or path.read_bytes()!=data):
                path.write_bytes(data)
            assert path.read_bytes()==data,(number,'stale cue')
            fingerprint=hashlib.sha256(data).digest()
            assert fingerprint not in seen,(number,'duplicate')
            seen.add(fingerprint)
            signal=np.frombuffer(data,'<i2').astype(float)/32768.
            assert .28<len(signal)/RATE<1.39 and signal[0]==signal[-1]==0,number
            assert abs(signal.mean())<.001 and .03<signal.std()<.075 and abs(signal).max()<=.62,number
            levels.append(signal.std())
            frames+=len(signal)
    assert len(seen)==36
    print(f'Audio PASS   {len(seen)} cues   {frames/RATE:.2f} s   RMS {min(levels):.3f} to {max(levels):.3f}')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--verify',action='store_true')
    verify(not parser.parse_args().verify)
