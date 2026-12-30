"""Make the sixteen spatial sound effects for Spell Evolutions.

Usage: python -B Art/SpellEvolutionSound.py [--verify]
No samples, melodies, network access or engine are required. Every impact
follows a contact time taken from the combat solver's score. The two optional
time modifiers scale playback in the running game.
"""
import argparse
import re

from WildDuetSound import ROOT, OUT, Foley, check, n


def choreography():
    src = ROOT / 'Source' / 'Flux'
    rules = (src / 'SpellEvolutionRules.h').read_text('utf-8-sig')
    shapes = (src / 'SpellEvolutionPatterns.h').read_text('utf-8-sig')
    scores = shapes.split('constexpr FScore Scores[]={', 1)[1].split('};', 1)[0]
    time = re.findall(r'\{([.\d]+),([.\d]+),(\d+)\}', scores)
    entries = rules.split('constexpr FBook Books[]={', 1)[1].split('};', 1)[0]
    names = re.findall(r'\{"([^"]+)",', entries)
    if (len(names) != 48 or len(time) != 24 or '1512+Form()' not in rules
            or 'At(Steps()-1)+.32' not in shapes):
        raise RuntimeError('Review the school IDs, audio routing and attack times')
    for i, (wind, pace, count) in enumerate(time[:16]):
        hits = [float(wind) + float(pace) * j for j in range(int(count))]
        yield i, names[(i//2)*6 + i%2], hits, hits[-1]+.32


def render(i, hits, span):
    f = Foley(1512+i, span)
    first, last = hits[0], hits[-1]
    if i < 2:
        # An electrical whiplash and a switch interrupt. The triangular
        # version spits point discharges between snaps.
        f.hiss(0., first*1.06, .42, 2300, 10500, .072, .31, 89 if i else 57)
        f.bend(.014, first, .20, 128, 2370 if i else 900, .49, .28, .016)
        for j, at in enumerate(hits):
            f.hiss(at, .105, .91, 200, 12400, .00035)
            f.bend(at, .16, .53, 1145 + j*432, 59, .037, .27)
            f.hiss(at+.005, .15, .43, 155, 800, .002, 4.1, 180)
            if i:
                f.grit(at+.008, .126, 11, .45, 3470, 12800)
            else:
                f.passby(at-.076, .193, .55, 2300 if not j else 810)
                f.hiss(at+.057, .069, .37, 5270, 8870, .00018)
        f.hiss(last, .285, .29, 550, 1560, .024)
    elif i < 4:
        # Expanding wheel of fire versus a double hot gas vent.
        f.passby(0., first*1.3, .47, 169 if i == 2 else 451)
        f.grit(.005, first, 23, .24, 900, 5500)
        for j, at in enumerate(hits):
            if i == 2:
                f.bounce(at, .62+.16*j)
                f.hiss(at, .254, .78, 80, 725-j*137, .002, 2.8, 23)
                f.grit(at+.011, .226, 9, .35, 1220, 7890)
            else:
                f.hiss(at, .137, .79, 275, 2320, .0017)
                f.bend(at, .21, .40, 280, 72, .084, .16)
                f.hiss(at+.036, .19, .53, 466, 3170, .0009)
                f.grit(at+.042, .17, 8, .32)
    elif i < 6:
        # A fractured shelf is a long creak and a low knock. Falling ice
        # scatters higher, much smaller, closely packed grains.
        f.hiss(0., span, .33, 1290, 6910, first, 2.3)
        for j, at in enumerate(hits):
            if i == 4:
                f.bend(at-.112, .126, .31, 1580, 305, .48, .15)
                f.bounce(at, .81)
                f.grit(at, .19, 23, .33, 1250, 12000)
                f.bend(at+.02, .148, .36, 626, 212, .098, .18)
            else:
                f.passby(at-.122, .154, .39, 1890)
                f.hiss(at, .062, .79, 212, 7820, .0003)
                f.bend(at, .081, .42, 560, 122, rough=.1)
                for _ in range(15):
                    hz = f.r.uniform(590, 4200)
                    f.bend(at+f.r.uniform(.002, .125), f.r.uniform(.038, .090),
                           f.r.uniform(.11, .32), hz*1.4, hz, .05, .054)
    elif i < 8:
        # Two padded sprinting feet converge. The sentry form scrapes
        # three claws on each outward kick.
        f.hiss(.002, last+.098, .37, 113, 655, .081, 1.12, 36)
        if i == 6:
            f.bend(.016, span, .24, 274, 78, .43, .39, .043)
        else:
            f.passby(.001, first*1.32, .58, 806)
        for j, at in enumerate(hits):
            if i == 6:
                f.grit(at-.05, .125, 12, .30, 390, 2750)
                for side in (0., .060-.014*j):
                    f.hiss(at+side, .061, .51, 136, 1599, .0006)
                    f.bend(at+side, .115, .36, 179, 61, .17, .094)
            else:
                f.hiss(at, .132, .68, 314, 1663, .003, 2.8, 57)
                for d in (0., .009, .023):
                    f.bend(at+d, .102, .32, 965+j*253, 169, .17, .22)
                    f.hiss(at+d, .045, .31, 2955, 8840, .0008)
        f.bounce(last, .78)
    elif i < 10:
        # A drain spirals into a deeper pocket, or a pair of sharp
        # hydrofoils pulls away. Each releases its own bubble train.
        f.passby(0., last+.146, .63, 218 if i == 8 else 805)
        for j, at in enumerate(hits):
            q = j/(len(hits)-1)
            if i == 8:
                f.bend(at, .133, .37, 194-90*q, 570-310*q, .18, .09)
                f.hiss(at, .138, .55, 110, 980-460*q, .004)
            else:
                f.hiss(at, .148, .69, 268, 1880+1730*q)
                f.bend(at, .175, .32, 403, 101, rough=.29)
                f.passby(at-.06, .21, .31, 825+580*q)
            for _ in range(8):
                hz = f.r.uniform(180, 1140)
                f.bend(at+f.r.uniform(.006, .115), f.r.uniform(.022, .113),
                       f.r.uniform(.09, .23), hz*.58, hz*1.66, .25, .04, .0018)
        f.hiss(last+.02, .251, .31, 820, 4920, .021)
    elif i < 12:
        # Two silky cuts through a metallic edge, or short orbital clicks
        # crossing a continuous low pressure bed.
        if i == 11:
            f.hiss(0., span, .34, 135, 446, first, 1.27, 19)
        for j, at in enumerate(hits):
            if i == 10:
                f.passby(at-.15, .249, .72, 2130 if j else 1037)
                f.bend(at-.024, .215, .31, 2250, 318, .23, .074, .012)
                f.hiss(at, .113, .76, 111, 7580, .0004, 5.4)
                f.bend(at, .205, .53, 377, 82, .106, .055)
            else:
                f.hiss(at, .052, .63, 481, 12330, .00032)
                f.bend(at, .123, .38, 320 if j%2 else 114, 1680, .52, .17)
                f.passby(at-.068, .139, .40, 1681 if j%2 else 545)
        f.bend(last+.018, .28, .28, 482, 61, .254, .088)
    elif i < 14:
        # A flower unfurls around a woody seed. Roots snap damp fibers
        # one after another as they weave.
        f.grit(.003, last, 43, .19, 339, 4140)
        for j, at in enumerate(hits):
            if i == 12:
                f.hiss(at, .112, .6, 157, 1930, .001)
                f.bend(at, .121, .38, 346, 107, .135, .113)
                f.grit(at+.004, .173, 23, .31, 995, 8050)
                f.passby(at-.014, .174, .29, 1080)
            else:
                f.hiss(at-.09, .156, .31, 240, 1559, .067, 1.7, 80)
                for d in (0., .013, .031):
                    hz = f.r.uniform(269, 851)
                    f.bend(at+d, .077, .42, hz, hz*.47, .038, .12)
                    f.hiss(at+d, .035, .59, 418, 4099, .00034)
        f.hiss(last+.032, .22, .28, 465, 3725)
    else:
        # Light sweeping past a slit versus three increasingly narrow
        # rings with an iris lock at the end.
        f.passby(.002, last+.24, .61, 1270 if i == 14 else 515)
        for j, at in enumerate(hits):
            q = j/(len(hits)-1)
            if i == 14:
                f.hiss(at, .082, .53, 651, 7110, .00076)
                f.bend(at, .103, .34, 486-220*q, 2110-1280*q, .38, .18)
                f.hiss(at+.008, .124, .25, 119, 455)
            else:
                f.hiss(at-.112, .131, .42, 321, 1161+1445*q, .049, .45)
                f.bend(at, .171, .39, 720, 244-169*q, .094, .12)
                f.hiss(at, .086, .68, 392, 12530, .0004)
                f.grit(at+.014, .148, 9, .26, 2825, 13870)
        f.bounce(last, .59 if i == 14 else .96)
        f.hiss(last, .26, .31, 1200, 9580, .009)
    return f.finish().tobytes()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--verify', action='store_true')
    args = parser.parse_args()
    cues = {}
    for i, name, hits, span in choreography():
        path = OUT / f'{1512+i}.pcm'
        data = render(i, hits, span)
        if data in cues.values():
            raise ValueError(f'repeated cue for {name}')
        peak, rms = check(data, n(span), hits)
        if args.verify and path.read_bytes() != data:
            raise ValueError(f'cue no longer matches the solver: {path.name}')
        print(f'{path.name} {name:15} {span:.3f}s peak={peak:.3f} rms={rms:.3f} contacts={len(hits)}')
        cues[path] = data
    if not args.verify:
        for path, data in cues.items():
            if not path.exists() or path.read_bytes() != data:
                path.write_bytes(data)
    print(f'Spell Evolutions audio PASS, {len(cues)} cues, 48 kHz mono s16le, '
          f'{sum(map(len, cues.values()))} bytes')


if __name__ == '__main__':
    main()
