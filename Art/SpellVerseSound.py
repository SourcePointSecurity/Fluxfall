"""Build or verify the 16 synthetic incantation effects for Spell Verses.

python -B Art/SpellVerseSound.py [--verify]
Uses only generated pressure, friction, debris and resonator sounds.
First contact is timed from the portable spell definition.
"""
import argparse
import re

import numpy as np

from WildDuetSound import ROOT, OUT, RATE, Foley, band, check, n


def layout():
    rules = (ROOT / 'Source' / 'Flux' / 'SpellVerseRules.h').read_text('utf-8-sig')
    table = rules.split('constexpr FPage Pages[]={', 1)[1].split('};', 1)[0]
    rows = re.findall(r'^\s{2}\{"([^"]+)",', table, re.M)
    forms = re.findall(r'^\s{3}\{"([^"]+)","([^"]+)"\},', table, re.M)
    sequence = re.search(r'constexpr double Starts\[\]=\{([.\d,]+)\};', rules)
    if not sequence or '1584+Id*2+Form-1' not in rules:
        raise RuntimeError('Review first-contact timings and audio numbers')
    times = [float(v) for v in sequence[1].split(',')]
    if len(rows) != 8 or len(forms) != 8 or len(times) != 8:
        raise RuntimeError('Review the eight named spell schools')
    tails = [.58, .80, .65, .74, .81, .65, .87, .74]
    for i, title in enumerate(rows):
        for variant in range(2):
            name = f'{title} / {forms[i][variant]}'
            yield 1584+2*i+variant, name, i, variant, times[i], times[i]+tails[i]


def rasp(f, when, duration, level, start, end, rough):
    # Moving formant bands over a turbulent source. A brief constriction
    # adds an audible chest resonance to the guard without a voice sample.
    span = n(duration)
    unit = np.arange(span) / span
    noise = f.r.normal(size=span)
    wobble = band(noise, 19, 42)
    wobble /= max(.001, np.max(np.abs(wobble)))
    hz = start*(1-unit**.51)+end*unit**.51
    rate = np.cumsum(2*np.pi*hz*(1+rough*wobble)/RATE)
    carrier = .63*np.tanh(2.8*np.sin(rate))+.29*np.sin(rate*2.064)+.36*noise
    texture = band(carrier, 122, 496) + .53*band(carrier, 670, 1445)
    env = (1-np.exp(-unit*110))*(1-unit)**1.38
    f.lay(when, level, env*texture)


def surge(f, when, duration, level, strength, speed):
    # The moving cone changes the pressure and grit as its burner turns.
    u = np.arange(n(duration)) / n(duration)
    source = f.r.normal(size=len(u))
    plume = band(source, 69, strength)
    hot = band(source, strength*2.8, 7190)
    flutter = .60+.25*np.cos(2*np.pi*(u*speed+.11))+.15*np.cos(2*np.pi*u*31.39)
    f.lay(when, level, ((plume+.18*hot)*flutter*np.sin(np.pi*u)**.43))


def render(number, school, alt, impact, span):
    f = Foley(number, span)
    if school == 0:
        # Current builds along a taut line. Relay splits into a second
        # static arc while Guide has a descending pressure trail.
        f.bend(0., impact, .19, 190 if alt else 400, 2184, .41, .16, .067)
        f.grit(.003, impact, 22, .24, 2730, 13090)
        f.passby(.014, impact+.092, .32, 950)
        f.bounce(impact, .64)
        for offset in ([0, .015, .105, .142, .191] if alt else [0, .007, .031]):
            f.hiss(impact+offset, .082, .88, 216, 14200, .00028)
            f.bend(impact+offset, .067, .48, 2410, 294, .079, .21, .0003)
        f.hiss(impact+.057, .417, .48, 69, 680, .011, 3.48, 14 if alt else 7)
        if not alt:
            f.hiss(impact+.18, .242, .36, 2531, 10930, .066)
    elif school == 1:
        # Copper igniter followed by a tight jet or a broad fluttering fan.
        f.hiss(0., .053, .39, 1360, 9800, .00049)
        f.hiss(.013, impact, .49, 372, 2310, .041, 1.32)
        f.grit(.051, .092, 10, .16, 3910, 13110)
        f.bounce(impact, .85)
        f.hiss(impact, .219, .70, 270, 2730, .0006)
        f.bend(impact+.006, .234, .42, 241, 56, .181, .24)
        surge(f, impact+.014, .69, .55, 517 if alt else 206, 7.41 if alt else 3.3)
        f.grit(impact+.15, .54, 28 if alt else 13, .29, 740, 7200)
    elif school == 2:
        # A growing frost crack with a sequence of tiny brittle impacts.
        # Backtrack contracts the spacing as the array bursts inward.
        f.hiss(0., .085, .54, 971, 8950, .0018)
        f.passby(.006, impact+.023, .28, 1180 if alt else 540)
        f.bend(.071, .683, .19, 220 if alt else 1469, 2010 if alt else 163, .95, .27, .073)
        for i in range(8):
            u = i/8
            lag = (.851*u**1.61 if alt else .851*(1-(1-u)**1.63))+.018
            f.hiss(lag, .041, .49, 1950, 13500, .0003)
            f.bend(lag, .071, .15, f.r.uniform(1900, 6100), 901, .039, .081)
        f.bounce(impact, .70)
        f.hiss(impact, .192, .96, 620, 13800, .00025)
        f.grit(impact+.012, .469, 63, .42, 2320, 14100)
        for _ in range(17):
            at = f.r.uniform(.011, .387)
            hz = f.r.uniform(1571, 4810)
            f.bend(impact+at, f.r.uniform(.076, .148), .122, hz, hz*.74, .16, .041)
    elif school == 3:
        # Breath, rasp and an answering pressure ring from the spirit.
        f.hiss(.001, .209, .56, 265, 2490, .031, 2.33, 31)
        rasp(f, .019, .331, .39, 79 if alt else 126, 234, .32)
        f.passby(.144, .264, .33, 320)
        f.bounce(impact, .71)
        f.hiss(impact, .204, .67, 418, 3371, .0018, 4., 27)
        rasp(f, impact+.012, .574, .63, 483 if alt else 334, 110 if alt else 62, .12)
        if alt:
            rasp(f, impact+.148, .494, .38, 255, 77, .33)
            f.hiss(impact+.27, .223, .41, 152, 2490, .018, 4., 66)
        else:
            f.hiss(impact+.052, .41, .43, 740, 3620, .018, 4.6, 26)
    elif school == 4:
        # Water is under tension and snaps. One line pulls bubbles in
        # while the opposite form throws out an advancing wall of spray.
        f.passby(.001, impact+.03, .46, 570)
        f.bend(.024, .173, .26, 420, 1240, .449, .08, .018)
        f.hiss(impact, .141, .91, 258, 7920, .00044)
        f.bounce(impact+.006, .60)
        for _ in range(24):
            dt = f.r.uniform(0., .432)
            base = f.r.uniform(139, 1280)
            a, b = (base*.61, base*1.37) if alt else (base*1.37, base*.61)
            f.bend(impact+dt, f.r.uniform(.025, .094), .18, a, b, .49, .064, .0023)
        f.hiss(impact+.026, .61, .57, 148, 3710 if alt else 1340, .059, 3.16)
        f.passby(impact+.083, .546, .30, 1890 if alt else 463)
        f.grit(impact+.37, .26, 17, .16, 1930, 9214)
    elif school == 5:
        # A distinct lock at 195 ms before the meteor flattens the air.
        f.hiss(.003, .071, .48, 682, 7400, .00095)
        f.bend(.027, .704, .22, 1920, 179 if alt else 59, .71, .053, .171)
        f.passby(.063, .639, .38, 550 if alt else 850)
        lock = impact-.195
        f.hiss(lock, .048, .78, 840, 8144, .0004)
        f.bend(lock, .078, .41, 832, 391, .25, .046, .0009)
        if alt:
            f.hiss(lock+.057, .042, .56, 1194, 12118, .0003)
        f.hiss(impact, .26, .83, 184, 5200, .00039)
        f.bounce(impact, 1.07)
        f.bend(impact+.003, .436, .67, 273, 44, .077, .124, .00083)
        f.hiss(impact+.044, .447, .52, 55, 491, .014, 3.74, 12)
        f.grit(impact+.081, .413, 29, .42, 201, 3500)
    elif school == 6:
        # Sticky latch, rupturing pod, then scattering seeds.
        f.hiss(.002, .091, .52, 431, 3690, .001)
        f.bend(.006, .186, .43, 1240 if alt else 384, 179, .27, .30)
        f.passby(.039, .308, .31, 520)
        f.bounce(impact, .64)
        f.hiss(impact, .125, .77, 390, 9420, .00036)
        f.grit(impact, .392, 32 if alt else 19, .56, 930, 8610)
        for _ in range(24):
            lag = f.r.uniform(.028, .492)
            hz = f.r.uniform(154, 773)
            f.bend(impact+lag, .092, .19, hz, hz*.34, .161, .14, .0005)
        if alt:
            f.hiss(impact+.117, .534, .49, 466, 1730, .037, 3.5, 35)
        else:
            f.passby(impact+.12, .484, .36, 1310)
        f.hiss(impact+.446, .247, .27, 1910, 8530, .017)
    else:
        # A lens opens, paired rays shear in opposite directions.
        f.grit(.002, .127, 15, .38, 890, 12844)
        f.hiss(.019, impact, .58, 324, 2140, .093, 1.52, 45)
        f.bend(0., impact, .22, 181, 1840 if alt else 1071, .85, .129, .048)
        f.bounce(impact, .65)
        f.hiss(impact, .123, .82, 620, 10630, .00039)
        for lag, amount in zip((.006, .148, .31), (.42, .36, .21)):
            f.passby(impact+lag, .35, amount, 834 if alt else 1820)
            f.bend(impact+lag, .29, amount, 1397 if alt else 542, 149, .086, .17)
        f.grit(impact+.097, .54, 34, .27, 3180, 13120)
    return f.finish().tobytes()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--verify', action='store_true')
    args = parser.parse_args()
    sounds = {}
    for number, label, school, variant, at, span in layout():
        path = OUT / f'{number}.pcm'
        audio = render(number, school, variant, at, span)
        if audio in sounds.values():
            raise ValueError(f'Duplicate cue {label}')
        peak, rms = check(audio, n(span), [at, at-.195] if school == 5 else [at])
        if args.verify and path.read_bytes() != audio:
            raise ValueError(f'Unexpected samples in {path.name}')
        sounds[path] = audio
        print(f'{number} {label:26} {span:.3f}s first={at:.3f}s peak={peak:.3f} rms={rms:.3f}')
    if not args.verify:
        for path, audio in sounds.items():
            if not path.exists() or path.read_bytes() != audio:
                path.write_bytes(audio)
    print(f'Spell Verses audio PASS, {len(sounds)} effects at {RATE} Hz mono, '
          f'{sum(map(len, sounds.values()))} bytes')


if __name__ == '__main__':
    main()
