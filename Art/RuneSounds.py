"""Original one-shot mechanical and magical sound effects for the four Runearms.
Light and heavy swings and impacts, then four signature start/contact pairs.
Run with --verify to compare installed audio against the deterministic mix.
"""
from HighwaterSound import Scene,read,write,RATE
import numpy as np
import hashlib,sys

def effect(n):
    k=n-1636
    assert 0<=k<24
    art=k>=16
    family=(k-16)//2 if art else k//4
    impact=bool(k&1) if art else k%4>=2
    heavy=art or k%2==1
    life=(.26+.104*heavy+.111*impact+.274*art)+(.021,.115,.072,.081)[family]
    s=Scene(n,life)
    scale=.81 if heavy else 1.17
    if impact:
        s.body(.001,(.84,1.03,1.36,.77)[family]/scale,.89)
        s.snap(.003,1.36/scale,.67)
        s.air(.006,.124,.45,1316,11942,.004,.41)
    else:
        s.air(.004,.20/scale,.69,192,2780,.061,.47)
        s.air(.041,.15/scale,.46,1720,8810,.043,.57)
    # Dawnwheel. Doppler shift and rotating air slots.
    if family==0:
        steps=8 if art else 5 if heavy else 4
        for i in range(steps):
            dt=.017+i*(.021+.0021*i)/scale
            s.air(dt,.044,.39*(1.-i*.07),596+80*i,6740,.007,.36)
            s.bend(dt,.084,.14,1490*scale,554*scale,.004,.34,1.2,.32)
        if impact:s.ring(.014,1791*scale,.38,.33)
        if art:s.bend(.153,.45,.43,428,3000,.076,.47,.85,1.06)
    # Censer. Loose chain, swinging bell and electrical leakage.
    if family==1:
        for i,t in enumerate((.009,.036,.072,.137)):
            s.snap(t,(.37+.116*i)*scale,.39/(1+i*.3))
        s.ring(.034,778*scale,.34+.17*heavy,.37)
        s.grains(.013,.23,28,.32,12700,3561)
        if impact:s.fizz(.03,.26,5728,.37)
        if art:
            s.bend(.079,.48,.46,1874,54,.038,.41,2.8,1.37)
            s.air(.14,.48,.64,53,573,.059,.42)
            s.grains(.105,.52,112,.37,11980,2203)
    # Rook. Low plate resonance and a folding strut.
    if family==2:
        s.bend(.008,.158,.41,297*scale,72,.016,.44,2.4,1.9)
        s.snap(.056,1.68,.59)
        s.air(.057,.206,.48,124,1363)
        if impact:
            s.ring(.012,363*scale,.42,.48)
            s.snap(.085,.84,.34)
        if art:
            s.ring(.104,638,.57,.39)
            s.body(.16,1.37,.49)
            s.air(.197,.39,.46,593,5232)
    # Lash. Accelerating link rattle and short whip crack.
    if family==3:
        for i in range(7):
            t=.009+(.028*i-.00158*i*i)/scale
            s.snap(t,.43+.039*(6-i),.19+.044*i)
        s.bend(.011,.118/scale,.37,110,1246,.022,.61,.72,1.6)
        s.air(.132,.031,.97,736,14413)
        s.grains(.114,.18,35,.29,11350,2200)
        if impact:s.snap(.019,.77,.74)
        if art:
            s.fizz(.153,.24,4154,.66)
            s.grains(.21,.37,69,.38,9810,1861)
    s.room(.147,.18 if art else .12,5250)
    return s.finish(.068 if impact else .061,.66)
def main():
    known=set()
    for n in range(1636,1660):
        a=effect(n)
        if '--verify' not in sys.argv:write(n,a)
        b=read(n)
        assert len(a)==len(b) and abs(b[0])+abs(b[-1])<.0001
        assert np.max(abs(b*32768-np.rint(a*32767)))<=1
        assert .02<np.std(b)<.074 and max(abs(b))<.68 and .20<len(b)/RATE<1
        known.add(hashlib.sha256(b.tobytes()).hexdigest())
    assert len(known)==24
    print("PASS 24 distinct Runearms one-shots, 48 kHz mono 16 bit, bounded headroom and fades.")
if __name__=='__main__':main()
