"""Check ten matched Niagara on/off renders from Capture.ps1 -AetherOnly.

Loading a system does not guarantee a visible particle. Look for local,
high-contrast changes in the play area while rejecting substantial shifts
elsewhere. A pair covers two systems, so this checks each scene as a whole.
"""
from pathlib import Path
import argparse
import numpy as np
from PIL import Image


def read(path):
    with Image.open(path) as frame:
        if frame.size != (1280, 720):
            raise ValueError(f'{path.name} has size {frame.size}, expected 1280 by 720')
        return np.asarray(frame.convert('RGB'), dtype=np.int16)


def measure(enabled, disabled):
    changed = np.max(np.abs(enabled - disabled), axis=2) > 34
    area = int(changed[160:495, 220:965].sum())
    outside = int(changed.sum()) - area
    if area < 200 or area > 40000 or outside > max(240, area // 4):
        raise ValueError(f'{area} changed pixels around the targets and {outside} elsewhere')
    return area, outside


def check(folder):
    for i in range(10):
        try:
            a = read(folder / f'Motes{i:02}.png')
            b = read(folder / f'MotesClassic{i:02}.png')
            area, outside = measure(a, b)
        except ValueError as e:
            raise ValueError(f'Pair {i:02} needs visual review. {e}') from e
        print(f'{i:02} play area {area}, outside {outside}')
    print('PASS ten matched pairs, visible local differences in every scene')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder', nargs='?', type=Path, default=Path('Saved/Screenshots'))
    check(parser.parse_args().folder)
