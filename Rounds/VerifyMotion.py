"""Exercise the shipping motion rules using C++20, without loading Unreal or a profile.
Run python -B Rounds/VerifyMotion.py at the project root. All compiler output is temporary.
"""
from pathlib import Path
import os, shutil, subprocess, tempfile

ROOT = Path(__file__).resolve().parents[1]
CHECKS = (
    ('WindstepStudy', ('failures=0', 'path 2 peak')),
    ('BlindsideStudy', ('increased incoming hit count 0', 'PASS')),
    ('GyreStudy', ('PASS ', 'negative controls')),
    ('ParallaxProbe', ('PASS ', 'native frames. Closest pivot')),
)

def environment():
    env = dict(os.environ)
    if os.name == 'nt' and not shutil.which('cl'):
        setup = Path(os.environ['ProgramFiles(x86)']) / 'Microsoft Visual Studio/2022/BuildTools/VC/Auxiliary/Build/vcvars64.bat'
        if not setup.is_file():
            raise SystemExit('Run from a Visual Studio x64 developer shell with C++ tools installed.')
        lines = subprocess.check_output(f'call "{setup}" >nul && set', shell=True, text=True, errors='replace')
        env.update((k.upper(), v) for k,v in (line.split('=',1) for line in lines.splitlines()
                                            if '=' in line and not line.startswith('=')))
    return env

def run():
    env = environment()
    include = ROOT / 'Source/Flux'
    for name, signatures in CHECKS:
        src = ROOT / 'Art' / (name+'.cpp')
        print('Testing',name, flush=True)
        with tempfile.TemporaryDirectory(prefix='flux-motion-') as tmp:
            exe = Path(tmp) / 'motion.exe'
            vars_ = dict(env, TMP=tmp, TEMP=tmp)
            if os.name == 'nt':
                compiler = shutil.which('cl',path=env.get('Path',env.get('PATH')))
                args = [compiler,'/nologo','/std:c++20','/O2','/EHsc','/UNDEBUG','/I'+str(include),'/Fe:'+str(exe),str(src)]
            else:
                args = ['c++','-std=c++20','-O2','-UNDEBUG','-I'+str(include),'-o',str(exe),str(src)]
            if name=='BlindsideStudy':
                args.extend(str(include/f) for f in ('Tactics.cpp','BlindsideTest.cpp'))
            subprocess.run(args, cwd=tmp, env=vars_, check=True)
            # The skyline study also emits a transform stream for Blender.
            result = subprocess.run([str(exe)], cwd=tmp, env=vars_, text=True,
                                    stdout=subprocess.DEVNULL if name=='ParallaxProbe' else subprocess.PIPE,
                                    stderr=subprocess.PIPE)
            report = (result.stdout or '') + result.stderr
            print(report.strip(), flush=True)
            result.check_returncode()
            if not all(s in report for s in signatures):
                raise SystemExit(name+' did not finish its expected checks.')
    print('PASS all four native motion checks.')

if __name__ == '__main__':
    run()
