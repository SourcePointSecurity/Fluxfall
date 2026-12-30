"""Five original, non-musical companion effects, keyed to attack times.

python -B Art/WildDuetSound.py
python -B Art/WildDuetSound.py --verify
No sample library or game executable required. --verify does not write files.
"""
import argparse
from pathlib import Path
import re

import numpy as np
from scipy.signal import butter, sosfilt

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'Content' / 'Audio'
RATE = 48000
NAMES = ('Faro', 'Gasket', 'Nori', 'Cirrus', 'Tock')


def moves():
    source = (ROOT / 'Source' / 'Flux' / 'WildDuetRules.h').read_text('utf-8-sig')
    rows = re.findall(r'\{"([^"]+)",\s*\d,(\d),\{([\d.,]+)\},([\d.]+),', source)
    if len(rows) != 5 or '1448+Pet' not in source:
        raise RuntimeError('Review the duet IDs and beat table')
    for name, count, beats, life in rows:
        yield name, [float(v) for v in beats.split(',')][:int(count)], float(life)


def n(seconds):
    return int(round(RATE * seconds))


def band(x, low, high):
    return sosfilt(butter(2, [low, high], btype='bandpass', output='sos', fs=RATE), x)


class Foley:
    def __init__(self, number, life):
        self.r = np.random.default_rng(6387 * number)
        self.x = np.zeros(n(life))

    def lay(self, at, gain, v):
        i = n(at)
        v = v[:len(self.x) - i]
        self.x[i:i + len(v)] += gain * v / max(.001, abs(v).max())

    def hiss(self, at, span, gain, low, high, attack=.002, slope=4.3, pulse=0.):
        t = np.arange(n(span)) / RATE
        layer = band(self.r.normal(size=len(t)), low, high)
        env = (1 - np.exp(-t / attack)) * np.exp(-t * slope / span)
        if pulse:
            env *= .52 + .48 * np.sin(2 * np.pi * pulse * t + 1.42)
        self.lay(at, gain, layer * env)

    def bend(self, at, span, gain, start, stop, fall=.23, rough=0., hold=.001):
        # Damped, inharmonic impact with a variable-pitch sliding resonator.
        t = np.arange(n(span)) / RATE
        speed = stop + (start - stop) * np.exp(-t / (span * fall))
        if rough:
            grain = band(self.r.normal(size=len(t)), 36, 187)
            speed *= 1 + rough * grain / max(.001, np.std(grain))
        env = np.minimum(1, t / hold) * np.exp(-6 * t / span)
        self.lay(at, gain, env * np.sin(2 * np.pi / RATE * np.cumsum(speed)))

    def passby(self, at, span, gain, frequency):
        u = np.arange(n(span)) / n(span)
        # Two pressure ridges cross as the sweep passes the listener.
        r = frequency
        x = self.r.normal(size=len(u))
        top = band(x, r * 1.5, r * 5.2)
        bottom = band(x, r * .35, r * 1.8)
        self.lay(at, gain, (top * (1 - u) + bottom * u) * np.sin(np.pi * u)**2.4)

    def grit(self, at, span, count, gain, low=550, high=10900):
        for _ in range(count):
            when = self.r.uniform(0, .95)
            self.hiss(at + span * when, self.r.uniform(.006, .043),
                      gain * (1 - when) * self.r.uniform(.44, 1), low, high, .00033)

    def bounce(self, at, weight):
        self.hiss(at, .059, .65 * weight, 250, 3300, .00044)
        self.bend(at + .0015, .245, .78 * weight, 226, 64, .092, .048)
        self.hiss(at + .006, .20, .45 * weight, 58, 246)

    def finish(self):
        # Dry transients with just a small reflection. Spatialization and
        # occlusion belong to the live sound system.
        audio = band(self.x, 39, 14800)
        dry = audio.copy()
        for delay, gain in ((.019, .09), (.037, .048), (.051, .024)):
            audio[n(delay):] += dry[:-n(delay)] * gain
        audio = np.tanh(audio * 1.4)
        audio -= np.mean(audio)
        audio *= .82 / np.max(np.abs(audio))
        audio[:n(.0005)] *= np.linspace(0, 1, n(.0005))
        audio[-n(.038):] *= np.cos(np.linspace(0, np.pi * .5, n(.038))) ** 2
        return np.rint(audio * 32767).astype('<i2')


def synth(index, beats, life):
    f = Foley(index, life)
    if index == 0:
        # Faro rolls gravel before three progressively heavier impacts.
        f.passby(0, .28, .50, 380)
        f.grit(.008, .18, 18, .19, 560, 4900)
        for at, weight in zip(beats, (.62, .76, 1.)):
            f.bounce(at, weight)
            f.hiss(at + .028, .16, .31 * weight, 205, 780, .016, pulse=37)
            f.grit(at, .12, 8, .28 * weight, 400, 4400)
    elif index == 1:
        # Gasket winds a toothed collar into a hot, compact ignition.
        fire = beats[0]
        f.bend(.003, .18, .28, 961, 317, rough=.09)
        f.hiss(.018, fire, .24, 465, 2190, .10, 1.65, 24)
        for i in range(10):
            u = i / 10
            t = .036 + (fire - .064) * (1 - (1 - u)**1.73)
            f.hiss(t, .042, .55 - .19 * u, 2190, 12600, .00024)
            f.bend(t + .002, .065, .16, 900 + 850 * u, 680 + 320 * u, rough=.06)
        f.bounce(fire, 1.17)
        f.hiss(fire, .34, .97, 138, 2410, .002, 5.4)
        f.grit(fire + .007, .27, 26, .31)
    elif index == 2:
        # Nori parts water, pulls the current, then folds it back in.
        out, home = beats
        f.passby(0, out + .076, .39, 870)
        f.hiss(out, .21, .78, 137, 1730)
        f.bend(out, .265, .47, 284, 87, rough=.062)
        f.passby(out, home - out + .083, .43, 440)
        for offset, span, count in ((.029, .28, 9), (out, .40, 17), (home - .04, .19, 12)):
            for _ in range(count):
                t = offset + f.r.uniform(0, span)
                base = f.r.uniform(286, 2267)
                f.bend(t, f.r.uniform(.032, .14), f.r.uniform(.09, .25),
                       base * .48, base * 1.61, .24, .035, .002)
        f.bend(home, .175, .54, 134, 451, .16, .075)
        f.hiss(home, .16, .44, 220, 3700, .013, 4.5)
    elif index == 3:
        # Cirrus folds up, sweeps one wing, then snaps across the other.
        f.passby(.01, .18, .33, 1350)
        f.grit(.08, .15, 10, .22, 1800, 12700)
        for at, hz, g in zip(beats, (1230, 766), (.82, 1.)):
            f.passby(at - .19, .30, .63 * g, hz)
            f.hiss(at - .011, .14, .74 * g, 715, 12300, .001, 6.4)
            f.bend(at, .22, .29 * g, 1067, 126, .162, .13)
            f.bounce(at + .004, g * .64)
        f.passby(beats[1] + .026, .249, .28, 322)
    else:
        # Tock sends two opposed filaments through a six-post trap.
        close = beats[0]
        f.hiss(.002, .56, .36, 580, 3800, .060, 1.98, 71)
        f.bend(.012, .28, .30, 723, 88, rough=.34)
        for i in range(6):
            t = .091 + .074 * i
            f.grit(t, .038, 5, .31)
            f.bend(t, .073, .28, 2070, 410, .112, .21)
        f.hiss(close - .004, .15, .94, 180, 12700, .0003)
        f.bounce(close, 1.10)
        f.bend(close, .32, .41, 860, 128, .24, .33)
        f.hiss(close + .022, .286, .39, 275, 6350, .003, 4.8, 116)
    return f.finish()


def check(data, samples, beats):
    if len(data) != 2 * samples:
        raise ValueError('incorrect number of little-endian 16-bit samples')
    y = np.frombuffer(data, dtype='<i2').astype(float) / 32768
    peak = np.max(abs(y))
    rms = np.sqrt(np.mean(y**2))
    if not (.7 < peak < .84 and .033 < rms < .24 and abs(y.mean()) < .0008):
        raise ValueError(f'peak={peak}, RMS={rms}, dc={y.mean()}')
    if abs(y[0]) > .00001 or abs(y[-1]) > .00001:
        raise ValueError('edge click')
    for t in beats:
        if np.max(abs(y[n(t - .012):n(t + .034)])) < .23:
            raise ValueError(f'missing impact near {t}')
    return peak, rms


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--verify', action='store_true')
    opts = cli.parse_args()
    clips = {}
    for i, (name, hits, life) in enumerate(moves()):
        path = OUT / f'{1449 + i}.pcm'
        audio = synth(i, hits, life).tobytes()
        if opts.verify and path.read_bytes() != audio:
            raise ValueError(f'non-reproducible audio in {path.name}')
        peak, rms = check(audio, n(life), hits)
        if audio in clips.values():
            raise ValueError('duplicate cue')
        clips[path] = audio
        print(f'{path.name} {NAMES[i]:8} {name:15} {life:.2f}s peak={peak:.3f} rms={rms:.3f} hits={hits}')
    if not opts.verify:
        for path, data in clips.items():
            if not path.exists() or path.read_bytes() != data:
                path.write_bytes(data)
    print(f'Wild Duets audio PASS, {len(clips)} cues, 48 kHz mono s16le, {sum(map(len, clips.values()))} bytes')


if __name__ == '__main__':
    main()
