"""Non-musical contact, cape, salvage and forge sounds for suits 16 to 19."""
import argparse
from pathlib import Path
import numpy as np

ROOT = Path(__file__).resolve().parents[1] / 'Content/Audio'
FIRST = 2884
RATE = 48000
SETS = ('Waveglass', 'Redwake', 'Foamlark', 'Stormfin')
CUES = ('trigger', 'unfurl', 'discover', 'forge')


def sample(family, cue):
    duration = (.54, 1.18, .85, .72)[cue]*(1., 1.09, .91, .98)[family]
    n = int(RATE*duration)
    rng = np.random.default_rng(11470+family*1327+cue*607)
    t = np.arange(n)/RATE
    result = np.zeros(n)

    def envelope(start, ring, attack=.001):
        dt = np.maximum(t-start, 0.)
        return (1-np.exp(-dt/attack))*np.exp(-dt/ring)

    def friction(when, life, lower, upper, gain, attack=.003):
        hz = np.fft.rfftfreq(n, d=1/RATE)
        raw = rng.standard_normal(n)
        filtered = np.fft.rfft(raw)*np.exp(-(hz/upper)**4-(lower/np.maximum(hz,1))**4)
        raw = np.fft.irfft(filtered, n=n)
        result[:] += raw/raw.std()*envelope(when, life, attack)*gain

    def impact(when, strength, material=1.):
        # One transient excites inharmonic plate modes. The short-lived
        # upper modes and multiple impacts make the four alloys distinct.
        body = (427., 289., 661., 369.)[family]*material
        rough = (.006, .016, .009, .03)[family]
        for i, partial in enumerate((1., 1.644, 2.356, 3.117, 4.918, 7.126)):
            hz = body*partial*(1+rng.uniform(-rough, rough))
            ring = (.23, .14, .09, .16)[family]/(1+.35*i)
            result[:] += strength*np.sin((t-when)*2*np.pi*hz)*envelope(when, ring, .00065)/(1+.56*i)
        friction(when, .026, 1680, 7100, .48*strength, .0006)
        friction(when, .043, 86, 410, .43*strength, .001)

    if cue == 0:
        friction(.0, .074, 169, 1613, .62, .004)
        impact(.031, .47)
        impact(.069, .31, .87)
    elif cue == 1:
        friction(.01, .21, 91, 703, .79, .088)
        friction(.093, .29, 666, 3384, .53, .079)
        friction(.24, .16, 142, 996, .47, .072)
        for i in range(4):
            impact(.109+i*.047, .31-.061*i, rng.uniform(.83, 1.16))
    elif cue == 2:
        friction(.0, .149, 299, 2910, .46, .035)
        impact(.058, .48, .84)
        impact(.171, .72)
        friction(.199, .141, 347, 892, .29, .063)
    else:
        impact(.0, .45, .73)
        friction(.006, .063, 1705, 6507, .32, .017)
        friction(.116, .136, 56, 269, .46, .017)
        impact(.151, 1.12)
        impact(.178, .37, 1.13)
    for when in rng.uniform(.044, duration*.54, (6,11,9,14)[family]):
        if family == 0:
            # Short bubbles under the clasp.
            dt = np.maximum(t-when,0)
            phase = 2*np.pi*rng.uniform(526,1281)*dt*(1+13.*dt)
            result += .23*np.sin(phase)*envelope(when, .018)
        elif family == 1:
            friction(when, .009, 236, 1950, .23, .0004)
        elif family == 2:
            friction(when, .034, 1738, 4890, .11, .016)
        else:
            friction(when, .006, 2932, 6870, .22, .0006)
    for seconds, strength in ((.026,.107),(.055,-.08),(.103,.041)):
        lag = int(seconds*RATE)
        result[lag:] += strength*result[:-lag]
    fade = np.minimum(1., t/.002)*np.minimum(1., (t[-1]-t)/.055)
    result = np.tanh(result/(.54*np.abs(result).max()))
    result -= np.average(result,weights=fade)
    result *= fade
    result *= min(.178/result.std(),.77/np.abs(result).max())
    return np.rint(result*32768).astype('<i2')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--write', action='store_true')
    args = parser.parse_args()
    sounds = {}
    for family, name in enumerate(SETS):
        for cue, title in enumerate(CUES):
            index = FIRST+4*family+cue
            data = sample(family,cue)
            assert data.size>12000 and not data[0] and not data[-1]
            assert 850<data.std()<6200 and np.abs(data).max()<26000 and abs(data.mean())<1
            sounds[index] = data.tobytes()
    assert len(set(sounds.values()))==16 and max(sounds)==2899
    for i, content in sounds.items():
        path = ROOT/f'{i}.pcm'
        if args.write:
            path.write_bytes(content)
        assert path.read_bytes()==content, path
    size = sum(map(len,sounds.values()))
    print('Breakshore armor audio PASS', len(sounds), 'effects',size,'bytes',round(size/(RATE*2),3),'seconds')
