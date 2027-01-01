"""Check the gameplay animation solver, then verify or rebuild the 30 fps Blender take.

Run from the project with Python 3 and the Visual Studio 2022 C++ tools.
No switch checks every sampled transform against the recorded take, allowing
small math library differences. Use --write only after editing rig motion.
"""
import argparse
from array import array
from pathlib import Path
import math
import os
import shutil
import subprocess
import sys
import tempfile
import zlib

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'Rounds'))
from VerifyMotion import environment

MOTORS = 244
FRAMES = 300
OUTPUT = ROOT / "Art/ShorePoses.z"


def generate():
    include = ROOT / 'Source/Flux'
    src = ROOT / 'Rounds/ShoreMotion.cpp'
    env = environment()
    with tempfile.TemporaryDirectory(prefix='shore-film-') as work:
        data = Path(work) / 'take.bin'
        exe = Path(work) / 'Sample.exe'
        env.update(TMP=work, TEMP=work)
        if os.name == 'nt':
            cl = shutil.which('cl', path=env.get('PATH') or env['Path'])
            if not cl:
                raise SystemExit('Open an x64 Visual Studio developer shell.')
            command = [cl, '/nologo', '/std:c++20', '/EHsc', '/O2', '/utf-8', '/UNDEBUG',
                       '/I'+str(include), '/Fe:'+str(exe), str(src)]
        else:
            command = ['c++', '-std=c++20', '-O2', '-UNDEBUG', '-I'+str(include), '-o', str(exe), str(src)]
        subprocess.run(command, env=env, cwd=work, check=True)
        subprocess.run([str(exe), str(data)], env=env, cwd=work, check=True)
        take = data.read_bytes()
    if sys.byteorder != 'little' or len(take) != MOTORS * FRAMES * 9 * 4:
        raise ValueError('Expected little-endian 3D transforms for the entire cast.')
    return take


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--write', action='store_true')
    args = parser.parse_args()
    take = generate()
    if args.write:
        with tempfile.NamedTemporaryFile(dir=OUTPUT.parent, delete=False, suffix='.tmp') as tmp:
            tmp.write(zlib.compress(take, 9))
            tmp.flush()
            os.fsync(tmp.fileno())
        os.replace(tmp.name, OUTPUT)
    prior = zlib.decompress(OUTPUT.read_bytes())
    if len(prior) != len(take):
        raise ValueError('Incorrect take length. Rebuild the poses before exporting art.')
    expected = array('f', take)
    recorded = array('f', prior)
    drift = 0.
    for i, (now, was) in enumerate(zip(expected, recorded)):
        if not math.isfinite(was) or abs(now-was) > 0.0003:
            raise ValueError(f'Stale take at scalar {i}, game {now}, Blender {was}')
        drift = max(drift, abs(now-was))
    print(f'ShorePoses PASS. {MOTORS} moving parts over {FRAMES} frames. Largest change {drift:g}.')


if __name__ == '__main__':
    main()
