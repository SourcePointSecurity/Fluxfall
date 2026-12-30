"""Victory Mantles. Original dry armor, clasp and reaction effects.

Run python -B Art/MantleSound.py, re-audit with --verify. Reuses the local
physical-noise generator and the existing mono 48 kHz signed PCM mixer.
Indices 1552..1556 equip, 1557..1561 arm, 1562..1566 active, 1567 release.
"""
from pathlib import Path
import sys
import numpy as np
from HighwaterSound import Scene, RATE, write, read

IDS=range(1552,1568)
NAMES=['Ember Crown','Hartguard','Tideclaw','Rainkite','Starwarden']
MASS=(1.34,.76,1.22,.68,.98)

def material(s,i,at,dur,vol):
    if i==0:
        # The hiss of heat on a hammered brow.
        s.air(at,dur,vol,489,5181,.018,.226)
        s.grains(at+.025,dur*.68,31,vol*.47,9650,2362)
        s.ring(at+.018,631,dur*.72,vol*.265)
    elif i==1:
        # Hollow impact through wood, followed by dry leaf scatter.
        s.bend(at,dur*.56,vol*.63,774,173,.002,.166,3.39,.92)
        s.air(at+.021,dur*.87,vol*.61,2356,7013,.007,.28)
        s.grains(at+.014,dur*.56,26,vol*.31,12468,584)
    elif i==2:
        # Thick ceramic plate with a second brittle contact.
        s.snap(at,1.51,vol*.68)
        s.snap(at+.049,1.36,vol*.57)
        s.ring(at+.051,848,dur*.74,vol*.37)
        s.air(at+.068,dur*.66,vol*.44,54,1607,.011,.38)
    elif i==3:
        # Air escaping in two overlapping cloth folds.
        s.air(at,dur*.74,vol*.64,622,5284,.013,.27)
        s.air(at+.028,dur*.83,vol*.68,112,3807,.017,.31)
        s.bend(at+.041,dur*.66,vol*.28,1577,470,.007,.26,4.1,2.42)
    else:
        # A little ratchet advancing into its final spring detent.
        for j in range(5):
            s.snap(at+dur*(j/5.)**1.84,.36+.044*j,vol*(.64-j*.069))
        s.ring(at+.015,1274,dur*.81,vol*.3)
        s.air(at+.045,dur*.61,vol*.47,914,4360,.024,.39)

def render(n):
    bank,i=divmod(n-1552,5)
    w=MASS[i]
    if bank==0:
        s=Scene(n,.625+.05*w)
        s.air(.001,.259,.47,337,2404,.028,.377)
        s.snap(.041,w,.56);s.body(.067,.93*w,.59)
        material(s,i,.078,.394,.68)
        s.snap(.18+.038*w,w,.62)
        s.snap(.23+.045*w,w*.63,.48)
        s.room(.28,.137)
        return s.finish(.057,.455)
    if bank==1:
        s=Scene(n,.213+.017*w)
        s.snap(.001,.47*w,.73)
        material(s,i,.006,.183,.63)
        s.bend(.019,.102,.195,462,846,.006,.291,1.31,1.4)
        return s.finish(.046,.36)
    if bank==2:
        s=Scene(n,.429+.025*w)
        s.body(.003,.68*w,.64)
        s.air(.009,.173,.58,132,3384,.009,.29)
        material(s,i,.017,.332,.8)
        s.snap(.066,.66*w,.51)
        s.grains(.068,.133,15,.21,8210,1518)
        s.room(.214,.125)
        return s.finish(.055,.436)
    s=Scene(n,.295)
    s.snap(.004,.56,.75)
    s.air(.01,.163,.46,131,3520,.006,.41)
    s.snap(.079,1.35,.74)
    s.bend(.104,.156,.43,467,103,.004,.26,3.71,1.6)
    return s.finish(.047,.411)

def main():
    assert RATE==48000
    found=set();peak=0.
    for n in IDS:
        data=render(n)
        raw=np.rint(data*32767.).astype('<i2').tobytes()
        if '--verify' not in sys.argv:write(n,data)
        filename=Path(__file__).resolve().parents[1]/'Content'/'Audio'/f'{n}.pcm'
        assert filename.read_bytes()==raw and raw not in found and raw[:2]==raw[-2:]==bytes(2)
        found.add(raw)
        x=read(n)
        rms=float(np.std(x));maximum=float(np.max(abs(x)))
        assert np.isfinite(x).all() and .03<rms<.065 and .11<maximum<.49,(n,rms,maximum)
        assert abs(np.mean(x))<.001
        peak=max(peak,maximum)
    print('Victory Mantles PCM PASS',len(found),'unique mono 48 kHz effects, peak',round(peak,4))

if __name__=='__main__':main()
