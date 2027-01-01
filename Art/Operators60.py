"""Signal Crew. Stable save IDs and centimeter rig dimensions for operators 48–59."""
from dataclasses import dataclass
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
PARTS = 'body head upper_l lower_l hand_l upper_r lower_r hand_r panel_l panel_r device waist thigh_l shin_l boot_l thigh_r shin_r boot_r stand pin fitting'.split()


@dataclass(frozen=True)
class Pilot:
    name: str
    power: str
    kind: str
    mask: str
    size: float
    helm: int
    arms: int
    panels: str
    motion: int
    color: str
    flesh: str = '804037'
    hair: str = '201825'

    @property
    def i(self):
        return 48 + ROSTER.index(self)

    @property
    def key(self):
        return self.name.lower()

    @property
    def rune(self):
        return self.key

    @property
    def parts(self):
        return [f'deck_{self.key}'] + [f'{self.key}_{p}' for p in PARTS[1:-2]] + [
            self.key, f'suit_pilot_{self.i:02}']

    @property
    def skin(self):
        def mix(col, t):
            return bytes(round(a*(1-t)+b*t) for a, b in zip(bytes.fromhex(self.flesh),
                                                            bytes.fromhex(col))).hex()
        return dict(skin=self.flesh, line=mix('301637', .49), blush=mix('be4752', .42),
                    hair=self.hair, lock=bytes(min(255,c+34) for c in bytes.fromhex(self.hair)).hex(),
                    nose=mix('f6dec5', .19), iris='3084a0' if self.kind=='pilot' else '15544b')

    @property
    def colors(self):
        return dict(zip(('shell', 'ridge', 'shade', 'flare', 'trim', 'lamp'),self.color.split()),
                    **self.skin, hollow='0b1120', joint='1c2332', iron='434b57', cable='292337',
                    chrome='a5b4bc', ivory='e6dfd1', bronze='986338', star='fff3ce', glass='14313f')


# Human survey captains, autonomous harbor workers and native rayfolk.
# Each wears a different tool pack, crest and set of casting controls.
ROSTER = (
    Pilot('Aris', 'Dawn fan', 'pilot', 'racer', .945, 2, 0, 'feather', 0,
          '272646 736ace 161832 f36242 f9be68 94ffff', 'a3593f', '1b132d'),
    Pilot('Beck', 'Bell return', 'robot', 'bell', 1.17, 8, 1, 'pressure', 1,
          'a64d21 ef9c32 42232b 305057 e5b478 8affed'),
    Pilot('Ceto', 'Wellspring', 'alien', 'urchin', .91, 5, 3, 'shell', 2,
          '0d6d69 17cda2 152845 e7686c f4d79c c6ff96', '72b68c', '06434c'),
    Pilot('Dian', 'Scissor rail', 'pilot', 'veteran', 1.035, 3, 7, 'fork', 6,
          'a6293b f23d61 311f3a 3451a0 e1c8b0 8ee0ff', '743829', '37202c'),
    Pilot('Enzo', 'Bathysphere', 'robot', 'porthole', 1.115, 4, 2, 'kiln', 9,
          '225587 578ccf 172137 c58837 e3c582 77ffff'),
    Pilot('Faye', 'Outriders', 'alien', 'ray', .885, 7, 5, 'blades', 3,
          '7940ac d584fc 2d1d4a 35c7bd d7def3 ffff96', 'cb7dba', '3a184d'),
    Pilot('Goro', 'Breakwater', 'robot', 'bulkhead', 1.19, 1, 4, 'wheel', 8,
          '30694e 6fac5d 153b38 e77f32 f9cf77 bcfff9'),
    Pilot('Hali', 'Wake drum', 'pilot', 'braid', .975, 9, 6, 'jet', 5,
          'a93220 f57325 3d2432 6958ad f6d798 fdff70', 'ce7851', '27192b'),
    Pilot('Ivar', 'Pin rain', 'robot', 'semaphore', 1.055, 6, 7, 'prism', 7,
          '49367a 857ace 151d34 c5402c dfb164 ff9e89'),
    Pilot('Lumi', 'Moon pool', 'alien', 'anemone', .905, 0, 2, 'fins', 8,
          '337c9b 92ddd7 1a334e a15788 f2dac6 b8ffb3', '71a6db', '293776'),
    Pilot('Pax', 'Long convoy', 'pilot', 'mechanic', 1.085, 8, 4, 'rifle', 4,
          '916026 f0b938 432734 307692 e8dfc6 8ffbff', 'edb482', '693d29'),
    Pilot('Yara', 'Vortex', 'alien', 'nautiloid', .985, 3, 6, 'pressure', 2,
          '9f3058 de6690 361741 3c94a3 f5ba69 97ffe7', 'ea8792', '721740')
)
assert len({p.key for p in ROSTER}) == len(ROSTER) == 12
