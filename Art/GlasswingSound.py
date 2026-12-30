"""Build or verify the five Glasswing effects only. Uses Highwater's 48 kHz bank format."""
from argparse import ArgumentParser
from pathlib import Path

import numpy as np
from HighwaterSound import Scene, RATE, write, read

IDS = range(1444, 1449)


def render(n):
    if n in (1444,1445):
        # A latch followed by two wing pairs snapping open and hitting their stops.
        # The second species has two unmistakable hollow clunks before the bell opens.
        bell = n == 1445
        s = Scene(n, 1.22 if bell else 1.07)
        s.snap(.004, 1.25 if bell else .84, .69)
        s.body(.011, .62, .39)
        if bell:
            for at in (.04, .24):
                s.body(at, .84, .61)
                s.ring(at+.009, 351., .44, .25)
                s.air(at, .14, .36, 590, 1780)
        for i, at in enumerate((.07, .23, .41, .62)):
            s.air(at, .33, .31+i*.032, 320 if bell else 1450, 6730, .062, .31)
            s.grains(at+.03, .137, 13, .16, 7400)
            s.snap(at+.06, (.8 if bell else .51)+i*.085, .157)
        # Inharmonic ceramic whistle against a rising ratchet, no repeated notes.
        s.bend(.155, .69, .37, 148 if bell else 492, 653 if bell else 1730, .36, .63, 1.25, .8)
        s.bend(.31, .57, .18, 331 if bell else 1739, 984 if bell else 2869, .22, .42, 1.1, .28)
        s.ring(.721, 554. if bell else 2370., .35, .124)
        s.air(.746, .202, .42, 89, 735)
        return s.finish(.064,.49)
    if n == 1446:
        # Failure travels inward from the vanes, ending with the feet folding.
        s = Scene(n,.84)
        s.air(0,.153,.96,1650,10500)
        s.bend(.004,.39,.62,1530,169,.006,.4,2.67,.81)
        for j in range(11):
            at=.021+s.r.uniform(0,.183)
            s.ring(at,s.r.uniform(980,2730),.21,s.r.uniform(.05,.17))
        s.body(.164,1.14,.72)
        s.snap(.168,1.45,.59)
        s.grains(.164,.38,24,.31)
        s.air(.38,.27,.29,170,1900)
        return s.finish(.073,.57)
    if n == 1447:
        # The two ports open in a short stagger, with the same crack at the muzzle.
        s = Scene(n,.48)
        s.body(0,.54,.66)
        for at in (.003,.037):
            s.air(at,.096,.99,270,10920)
            s.snap(at,.66,.88)
            s.bend(at,.185,.46,2640,390,.001,.31,2.68,.44)
            s.air(at+.033,.31,.32,456,5100,.029)
        s.grains(.015,.25,15,.18)
        return s.finish(.071,.53)
    assert n == 1448
    # Frame separates from brittle enamel. Scatter tails decay before the next drop cue.
    s=Scene(n,.745)
    s.body(0,.96,.88)
    s.air(.01,.26,.68,420,10700)
    s.bend(.01,.185,.74,530,77,.001,.52,3.67,.65)
    for j in range(18):
        at=s.r.uniform(.012,.495)
        s.snap(at,s.r.uniform(.26,.61),.29*(1-at))
        s.ring(at,s.r.uniform(725,3230),s.r.uniform(.11,.33),.117*(1-at))
    s.grains(.036,.42,35,.21,10882)
    return s.finish(.069,.54)


def main():
    ap=ArgumentParser(description=__doc__)
    ap.add_argument('--verify',action='store_true')
    opts=ap.parse_args()
    assert RATE==48000
    found=set()
    for n in IDS:
        sound=render(n)
        raw=np.rint(sound*32767.).astype('<i2').tobytes()
        if not opts.verify:
            write(n,sound)
        actual=(Path(__file__).resolve().parents[1]/'Content'/'Audio'/f'{n}.pcm').read_bytes()
        sig=read(n)
        assert actual==raw and raw not in found and raw[:2]==raw[-2:]==bytes(2)
        assert np.isfinite(sig).all() and .039<np.std(sig)<.08 and .12<np.max(abs(sig))<.59
        assert abs(np.mean(sig))<.001
        found.add(raw)
        print(n,len(sig)/RATE,'sec, peak',round(float(np.max(abs(sig))),4),'rms',round(float(np.std(sig)),4))
    print("Glasswing sound PASS",len(found),"mono PCM effects")


if __name__=='__main__':
    main()
