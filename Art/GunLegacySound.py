"""Generate the 12 short mechanical, impact and weather cues for Gun Legacy.

Usage: python -B Art/GunLegacySound.py [--verify]
Only synthetic non-musical sound effects. No external samples or files.
"""
import argparse
import re

from WildDuetSound import ROOT, OUT, Foley, check, n


def layout():
    rules = (ROOT / 'Source' / 'Flux' / 'GunLegacyRules.h').read_text('utf-8-sig')
    table = rules.split('constexpr FCard Cards[]={', 1)[1].split('};', 1)[0]
    names = re.findall(r'\{"([^"]+)",', table)
    times = re.search(r'Faultline\?\(Final\(\)\?([.\d]+)f:([.\d]+)f\):([.\d]+)f;', rules)
    if len(names) != 15 or not times or '1540+Row(Code)*4+Branch(Code)' not in rules:
        raise RuntimeError('Review the native cue mapping and timing')
    wide, narrow, rain = map(float, times.groups())
    for i in range(12):
        path, route = divmod(i, 4)
        alt, final = route & 1, route >> 1
        name = names[path*5+1+alt] + ' / ' + names[path*5+3+final]
        at = (.012, wide if final else narrow, rain)[path]
        span = (.407 if final else .342, at+.453, at+.425)[path]
        yield 1540+i, name, path, alt, final, at, span


def render(number, path, alt, final, at, span):
    f = Foley(number, span)
    if path == 0:
        # A cam striking a hard stop. An optional second train of pawls
        # ticks at changing speed when fresh rounds feed into the chamber.
        f.hiss(0., .084, .46, 377, 6250, .00065, 5.4)
        f.hiss(at, .071, .86, 733 if alt else 380, 10350, .00026)
        f.bend(at, .112, .51, 735 if alt else 1380, 104, .082, .072)
        if alt:
            f.passby(.017, .148, .39, 440)
            f.grit(at+.005, .105, 9, .28, 210, 1350)
        else:
            f.bend(at+.009, .106, .25, 2415, 1940, .067, .054)
            f.hiss(at+.036, .085, .43, 1690, 7200, .001)
        if final:
            for i, lag in enumerate((.052, .088, .113, .132, .149, .164)):
                f.hiss(at+lag, .035, .36+.026*i, 370, 7290, .00027)
                f.bend(at+lag, .062, .22, 512+i*61, 141, .081, .13)
            f.bounce(.184, .62)
        else:
            f.hiss(.072, .166, .44, 1970, 8390, .016, 3.3, 61)
            f.hiss(.114, .061, .72, 290, 3280, .00045)
            f.bend(.114, .129, .46, 455, 124, .08, .05)
    if path == 1:
        # A stressed projectile opens along the seam. Offset has two
        # passing pressure fronts. The wider fracture scatters fragments.
        f.passby(.003, at*1.37, .38, 1340 if alt else 440)
        f.bend(.022, at, .22, 129, 872, .63, .16, .041)
        if alt:
            f.passby(at*.39, at*.79, .38, 710)
            f.hiss(at*.42, .078, .35, 1240, 8410, .004)
        f.bounce(at, .96)
        f.hiss(at, .113, .80, 365, 9820, .0004)
        f.hiss(at+.011, .36, .58, 80, 490, .006, 3.42)
        f.bend(at+.006, .312, .42, 386, 50, .041, .41)
        if final:
            f.grit(at+.007, .264, 23, .42, 1330, 12140)
            for delay in (.033, .091, .145):
                f.hiss(at+delay, .13, .43, 160, 3500, .001)
                f.bend(at+delay, .151, .21, f.r.uniform(160, 481), 71, .081, .21)
        else:
            f.hiss(at+.047, .13, .39, 2140, 6100, .0021)
            f.bend(at+.053, .154, .36, 824, 91, .18, .24)
    if path == 2:
        # Dry electrostatic taps gather, then discharge into vapor.
        # Wellspring retracts into a hiss. Weather front disperses.
        f.grit(.002, at, 17 if alt else 9, .34, 2110, 11600)
        f.hiss(.016, .172, .48, 314, 1700 if alt else 4600, .054, .63, 113 if alt else 72)
        f.bend(.012, at+.07, .20, 590 if alt else 124, 139 if alt else 2010, .48, .23, .032)
        f.hiss(at, .094, .88, 411, 11640, .00022)
        f.bend(at, .239, .47, 558, 73, .058, .15)
        f.bounce(at+.007, .47)
        if final:
            f.passby(at+.009, .243, .44, 710)
            f.hiss(at+.046, .291, .46, 276, 2830, .035, 4.1, 21)
            f.grit(at+.04, .266, 24, .21, 510, 7910)
        else:
            f.hiss(at+.018, .149, .36, 1850, 4450, .009)
            for _ in range(9):
                hz = f.r.uniform(160, 905)
                f.bend(at+f.r.uniform(.012, .18), f.r.uniform(.037, .116),
                       .19, hz*.71, hz*1.91, .39, .086, .0018)
    return f.finish().tobytes()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--verify', action='store_true')
    args = parser.parse_args()
    result = {}
    for number, name, path, alt, final, at, span in layout():
        dst = OUT / f'{number}.pcm'
        data = render(number, path, alt, final, at, span)
        if data in result.values():
            raise RuntimeError(f'Duplicate effect for {name}')
        peak, rms = check(data, n(span), [at])
        if args.verify and dst.read_bytes() != data:
            raise ValueError(f'Native audio differs from the generator at {dst.name}')
        result[dst] = data
        print(f'{dst.name} {name:30} {span:.3f}s peak={peak:.3f} rms={rms:.3f}')
    if not args.verify:
        for dst, data in result.items():
            if not dst.exists() or dst.read_bytes() != data:
                dst.write_bytes(data)
    print(f'Gun Legacy audio PASS, {len(result)} cues, 48 kHz mono s16le, '
          f'{sum(map(len, result.values()))} bytes')


if __name__ == '__main__':
    main()
