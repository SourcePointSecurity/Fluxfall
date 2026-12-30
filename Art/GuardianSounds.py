"""Guardian Hearts wrist assembly and cast sounds. Standalone original SFX.
python -B Art/GuardianSounds.py [--verify]
"""
import hashlib,sys
import numpy as np
from HighwaterSound import Scene,write,read
def sculpt(n):
    assert 1528<=n<1540
    mode=n-1528
    k=mode//2 if mode<6 else mode%3
    mass=[.71,1.57,.94][k]
    source=Scene(n,[1.26,1.14,1.72,1.03,1.23,1.58,.51,.71,.68,.64,.67,.71][mode])
    s=source
    if mode==0:
        s.air(0,.59,.6,670,8700,.112,.7)
        for i in range(3):
            t=.093+i*.061
            s.bend(t,.5,.62,3601-i*290,358,.008,.32,.65,.34)
            s.ring(t,(1847,1102,2733)[i],.62,.39)
        s.grains(.23,.68,38,.39,9200,810)
    elif mode==1:
        s.air(0,.8,.73,201,2753,.211,.81)
        s.bend(0,.66,.34,533,2374,.097,.52,.65,1.37)
        for j in range(5):
            s.ring(.16+j*.055,1673+s.r.uniform(112,2847),.53,.28)
        s.grains(.37,.54,81,.21,17300,2363)
    elif mode==2:
        for j in range(3):
            t=.02+j*.32
            s.body(t,1.35+j*.22,.71)
            s.bend(t,.36,.55,184,48,.013,.29,1.42,3.7)
            s.air(t,.65,.72,77,4566,.028,.25)
            s.grains(t+.026,.237,32,.45,8610,720)
    elif mode==3:
        s.snap(.008,1.25,.83)
        s.snap(.061,1.67,.68)
        s.body(.064,1.53,.44)
        s.ring(.089,687,.34,.25)
        s.grains(.129,.66,38,.25,9713,741)
        s.bend(.121,.67,.31,72,168,.092,.67,.7,.63)
    elif mode==4:
        for j in range(7):
            t=.017+j*.042+s.r.uniform(0,.017)
            s.snap(t,.51+j*.03,.76)
            s.air(t,.115,.83,1600,14600)
            s.bend(t,.2,.68,3867-j*320,125,.0009,.22,.49,4)
        s.body(.34,1.46,.93)
        s.air(.31,.76,.67,68,1279,.015,.49)
    elif mode==5:
        s.bend(0,.87,.67,159,1053,.27,.85,1.96,.53)
        s.air(0,.78,.61,698,5907,.29,.78)
        for j in range(3):
            t=.487+j*.079
            s.air(t,.145,.75,580,16500)
            s.bend(t,.42,.81,520,43,.012,.32,.65,1.76)
        s.grains(.62,.83,67,.41,10615,2743)
    elif mode<9:
        s.air(.02,.23,.64,421,7430)
        s.snap(0,mass,.84)
        s.body(.023,mass,.64)
        if k==0:s.ring(.017,2763,.39,.31)
        if k==1:s.grains(.044,.39,51,.63,6201,557)
        if k==2:s.bend(.008,.36,.79,4244,67,.001,.25,.514,4.71)
    else:
        s.snap(.005,mass,.81)
        s.air(.01,.115,.32,1368,7311)
        s.bend(.071,.122,.53,243*mass,95,.01,.19,.63,1.45)
        s.snap(.126,.98*mass,.52)
        s.ring(.128,(1287,911,2137)[k],.4,.24)
    s.room(.173,.126,4900)
    return s.finish(.079 if mode<9 else .063,.69)
def main():
    hashes=set()
    for n in range(1528,1540):
        cue=sculpt(n)
        if '--verify' not in sys.argv:write(n,cue)
        raw=read(n)
        assert raw.size==len(cue) and np.allclose(raw*32768,np.rint(cue*32767),atol=1)
        assert .032<np.std(raw)<.098 and max(abs(raw))<.72
        assert abs(raw[0])+abs(raw[-1])<.0001
        hashes.add(hashlib.sha256(raw.tobytes()).hexdigest())
    assert len(hashes)==12
    print('PASS Guardian Hearts. 6 powers, 3 impacts, 3 fittings. 48 kHz mono, levels and fades.')
if __name__=='__main__':main()
