"""Match the shipped pose samples and generated meshes to their current sources in isolation."""
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import zlib

sys.dont_write_bytecode = True
here = Path(__file__).resolve().parent
project = here.parent
geometry = project / 'Content/Models'

def copy_files(folder, paths):
    for name in paths:
        dest = folder / name
        dest.parent.mkdir(exist_ok=True, parents=True)
        shutil.copyfile(project / name, dest)

def verify():
    scratch = project / 'Saved'
    scratch.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='shuttle-', dir=scratch) as folder:
        root = Path(folder)
        copy_files(root, ['Art/SpellhandTiming.cmd', 'Art/SpellhandTiming.cpp',
                          'Art/Spellhand.py', 'Source/Flux/SpellhandMotion.h',
                          'Source/Flux/ArcShowMotion.h'])
        subprocess.run([sys.executable, '-B', 'Art/Spellhand.py'], cwd=root, check=True)
        actual = {p.name:p.read_bytes() for p in (root/'Content/Models').glob('*.tri')}
        shipping = {p.name:p.read_bytes() for p in geometry.glob('spellhand_*.tri')}
        if len(actual) != 10 or shipping != actual:
            raise ValueError('Spellhand meshes differ from their sources')
        subprocess.run(['cmd.exe', '/d', '/c', r'Art\SpellhandTiming.cmd'], cwd=root, check=True)
        expected = zlib.decompress((here/'SpellhandTiming.z').read_bytes())
        samples = zlib.decompress((root/'Art/SpellhandTiming.z').read_bytes())
        if samples != expected or not samples:
            raise ValueError('Native pose table differs from source. Rebuild and retest the rig.')
        print(f'PASS {len(actual)} exact runtime meshes and {samples.count(bytes([10]))} sampled poses')

if __name__ == '__main__':
    verify()
