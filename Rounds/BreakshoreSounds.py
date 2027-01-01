"""Checks or renders original Breakshore environmental and creature effects.

python -B Rounds/BreakshoreSounds.py --write
python -B Rounds/BreakshoreSounds.py

Raw little-endian 48 kHz signed mono samples. No external audio.
"""
import argparse
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[1] / "Content" / "Audio"
RATE, FIRST = 48000, 2750
SKY = ("Wind veil", "Flue", "Ice sheet", "Distant thunder")
WATER = ("Wading", "Breaking surf", "Beacon", "Tidal pull")
KINDS = ("Slipfin", "Embermoth", "Rimehorn", "Forkfin")
CALLS = ("Arrival", "Tell", "Release", "Scatter")


def unit(v):
    return np.clip(v, 0, 1)


def take(index):
    kind, action = divmod(index - 8, 4)
    length = ((1.86, 1.54, 2.12, 3.95, .37, 1.17, .91, .88)[index] if index < 8 else
              (.68, .79, .51, .87)[action] * (1., .84, 1.14, .93)[kind])
    n = round(length * RATE)
    t = np.arange(n) / RATE
    rng = np.random.default_rng(index * 49727 + 2881)
    out = np.zeros(n)

    def band(low, high):
        # Stochastic, band-limited turbulence with independent phases.
        freq = np.fft.rfftfreq(n, 1 / RATE)
        amp = rng.standard_normal(len(freq)) + 1j * rng.standard_normal(len(freq))
        amp *= np.exp(-((freq / high) ** 4) - (low / np.maximum(freq, 1)) ** 3)
        amp[0] = 0
        field = np.fft.irfft(amp, n=n)
        return field / field.std()

    def decay(start, duration, rise=.012):
        u = np.maximum(t - start, 0.)
        return (1 - np.exp(-u / rise)) * np.exp(-u * 4.4 / duration)

    def noise(low, high, start, duration, gain, rise=.012):
        out[:] += band(low, high) * decay(start, duration, rise) * gain

    def chirr(start, duration, center, end, gain, rough=.14):
        # Organic squeals and friction sweeps have irregular pitch jumps.
        path = center + (end - center) * unit((t - start) / duration) ** .6
        path *= 1 + rough * band(8, 64)
        phase = np.cumsum(path) * (2 * np.pi / RATE)
        out[:] += np.sin(phase) * decay(start, duration, .003) * gain

    def drops(count, brightness):
        for when in rng.uniform(.03, length * .63, count):
            center = rng.uniform(380., 1790.) * brightness
            chirr(when, rng.uniform(.026, .12), center, center * 2.2, .24, .07)

    if index == 0:
        noise(128, 891, 0, 2.36, .92, .29)
        noise(1100, 3711, .22, 1.67, .27, .18)
        noise(262, 1690, .79, 1., .41, .16)
    elif index == 1:
        noise(82, 492, 0, 1.66, .79, .07)
        for at in rng.uniform(.03, .84, 17):
            noise(1108, 6651, at, .14, .18, .001)
    elif index == 2:
        noise(167, 1440, 0, 2.9, .64, .39)
        for at in rng.uniform(.13, 1.02, 7):
            chirr(at, .48, rng.uniform(1040, 2357), rng.uniform(223, 747), .23, .18)
        noise(1800, 4190, .18, 1.29, .16, .12)
    elif index == 3:
        noise(66, 578, .01, .98, .74, .016)
        noise(37, 119, .07, 4.1, 1.07, .16)
        noise(144, 1765, .02, .42, .26, .014)
        for at in (.26, .63, .89, 1.4, 1.82, 2.28):
            noise(45, rng.uniform(120, 249), at, 1.4, .52 * np.exp(-at * .74), .094)
    elif index < 8:
        noise(320, 3048, .001, length * .76, .42, .011)
        noise(152, 625, 0, length, .69, .021)
        drops(7 + 3 * (index - 4), 1.18 - .08 * (index - 4))
        if index == 5:
            noise(717, 5330, .05, 1.22, .92, .19)
            noise(202, 1517, .42, .72, .35, .085)
        elif index == 6:
            chirr(.034, .74, 734, 278, .57, .047)
            chirr(.049, .61, 1718, 1403, .13, .026)
        elif index == 7:
            noise(110, 2240, .117, .83, .65, .099)
            chirr(.11, .58, 176, 1290, .33, .13)
    else:
        start = (729., 356., 93., 1115.)[kind]
        end = start * (.48, 1.87, .24, .14)[action]
        density = (5180, 3280, 1140, 7110)[kind]
        noise(85, density, 0, length, (.17, .19, .56, .41)[action], .004)
        chirr(.011, length, start, end, .69, (.084, .24, .067, .126)[kind])
        if kind == 0:
            drops(11, .95)
            noise(470, 2380, .058, length, .39, .042)
        elif kind == 1:
            flutter = (.5 + .5 * np.sin(t * (283 + t * 70))) ** 1.7
            out += band(411, 4156) * flutter * decay(0, length * 1.37) * .71
        elif kind == 2:
            noise(48, 216, .014, length, .96, .008)
            for at in rng.uniform(.04, length * .5, 5):
                chirr(at, .16, rng.uniform(720., 1200.), 334., .51, .24)
        else:
            for at in rng.uniform(.01, length * .53, 8):
                noise(1038, 6920, at, .073, .36, .0009)
                chirr(at, .117, rng.uniform(410., 890.), 2386., .36, .21)
        if action == 3:
            noise(107, 647, .06, length * 1.23, .7)
            noise(601, 2801, .137, length * .84, .38)

    for delay, ratio in ((.033, .14), (.081, -.10), (.116, .056), (.201, .024)):
        lag = round(delay * RATE)
        out[lag:] += out[:-lag] * ratio * (1.8 if index < 4 else .86)
    fade = np.sin(unit(t / .004) * np.pi * .5) ** 2
    fade *= np.sin(unit((t[-1] - t) / .051) * np.pi * .5) ** 2
    signal = np.tanh(out / (.53 * np.max(np.abs(out))))
    signal -= np.average(signal, weights=fade)
    signal *= fade
    signal *= min(.185 / signal.std(), .77 / np.max(np.abs(signal)))
    return np.rint(signal * 32768).astype("<i2")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    seen, total = set(), 0
    names = SKY + WATER + tuple(k + " " + event for k in KINDS for event in CALLS)
    for i, label in enumerate(names):
        actual = ROOT / f"{FIRST + i}.pcm"
        data = take(i)
        raw = data.tobytes()
        assert raw not in seen and data.size > RATE // 4
        seen.add(raw)
        assert 850 < data.std() < 6200 and not data[0] and not data[-1]
        assert np.abs(data).max() < 26000 and abs(data.mean()) < 1
        if args.write:
            actual.write_bytes(raw)
        assert actual.read_bytes() == raw, (label, actual)
        total += data.size
    assert len(seen) == 24
    print(f"Breakshore audio PASS. {len(seen)} distinct original effects, {total / RATE:.2f} s, {total * 2} bytes.")
