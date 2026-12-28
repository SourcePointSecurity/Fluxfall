"""Reproduce the sector 114 Indigo Meridian pursuit from project sources.

Run python -B Rounds/VerifyIndigo.py from an extracted source project.
Requires Python 3.10+ and C++20. No Unreal, profile, or replay log required.
"""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile


home = Path(__file__).resolve().parent


def translation_unit():
    # Use precisely the world adapter from the district regression suite.
    helper = home / 'VerifyFrontiers.py'
    adapter, marker, _ = helper.read_text('utf-8-sig').partition('with tempfile.TemporaryDirectory(')
    if not marker:
        raise RuntimeError('VerifyFrontiers compiler boundary changed')
    data = {'__file__': str(helper)}
    exec(compile(adapter, str(helper), 'exec'), data)
    if data['root'] != home.parent / 'Source' / 'Flux':
        raise RuntimeError('Expected project Source/Flux')
    main = data['main']
    start = main.index('  FYard yard(nullptr', main.index('int main('))
    setup = main[start:main.index('  for(auto i:nav.Blocked)', start)]
    if 'yard.Layout();yard.Perimeter();' not in setup or 'nav.MarkCover' not in setup:
        raise RuntimeError('Recheck district construction and nav initialization')
    driver = (home / 'IndigoChecks.inl').read_text('utf-8-sig')
    if driver.count('/*Frontiers*/') != 1:
        raise RuntimeError('Missing district setup')
    return '\n'.join([data['adapter'], data['api'], data['world'],
                      driver.replace('/*Frontiers*/', setup)])


def run():
    directory = home.parent / 'Saved' / 'Signal11' / 'Indigo'
    directory.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='probe-', dir=directory) as folder:
        work = Path(folder)
        (work / 'check.cpp').write_bytes(translation_unit().encode('utf-8'))
        env = {k: v for k, v in os.environ.items() if k.upper() not in {'CL', '_CL_', 'LINK', '_LINK_'}}
        env.update(TEMP=folder, TMP=folder, TMPDIR=folder)
        if os.name == 'nt':
            if not shutil.which('cl'):
                setup = (Path(os.environ['ProgramFiles(x86)']) /
                         'Microsoft Visual Studio/2022/BuildTools/VC/Auxiliary/Build/vcvars64.bat')
                values = subprocess.check_output(f'call "{setup}" >nul && set', shell=True, text=True,
                                                 errors='replace', env=env, cwd=work)
                env.update((k.upper(), v) for k, v in
                           (line.split('=', 1) for line in values.splitlines()
                            if '=' in line and not line.startswith('=')))
            compiler = shutil.which('cl', path=env.get('PATH'))
            if not compiler:
                raise RuntimeError('Use a Visual Studio x64 developer shell')
            command = [compiler, '/nologo', '/utf-8', '/EHsc', '/std:c++20', '/Od', 'check.cpp']
            exe = work / 'check.exe'
        else:
            command = ['c++', '-std=c++20', '-O0', 'check.cpp', '-o', 'check']
            exe = work / 'check'
        subprocess.run(command, cwd=work, env=env, check=True)
        return subprocess.run([str(exe)], cwd=work, env=env).returncode


if __name__ == '__main__':
    raise SystemExit(run())
