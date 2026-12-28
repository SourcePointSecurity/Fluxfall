"""Compile the production pose functions and capture Blender's preview animation."""
import os, subprocess, sys
from pathlib import Path
here=Path(__file__).resolve().parent
out=here.parents[1]/'Saved/CharmsTest'
out.mkdir(exist_ok=True,parents=True)
env={k:v for k,v in os.environ.items() if k.upper() not in ('CL','_CL_','LINK','_LINK_')}
env.update(TEMP=str(out),TMP=str(out),VSLANG='1033')
if sys.platform=='win32':
    vc=Path(os.environ['ProgramFiles(x86)'])/'Microsoft Visual Studio/2022/BuildTools/VC/Auxiliary/Build/vcvars64.bat'
    setup=subprocess.run('call "'+str(vc)+'" >nul && set',shell=True,env=env,cwd=out,stdout=subprocess.PIPE,check=True)
    for s in setup.stdout.decode('mbcs',errors='replace').splitlines():
        k,sep,v=s.partition('=')
        if sep and k:env[k.upper()]=v
    cl=Path(env['VCTOOLSINSTALLDIR'])/'bin/Hostx64/x64/cl.exe'
    cmd=[str(cl),'/nologo','/std:c++20','/EHsc','/W4','/WX','/O2','/utf-8',
         '/I'+str(here.parents[1]/'Source/Flux'),str(here/'Probe.cpp'),'/Fe:Probe.exe','/link','/INCREMENTAL:NO']
else:
    cmd=['c++','-std=c++20','-O2','-Wall','-Wextra','-Werror','-I'+str(here.parents[1]/'Source/Flux'),str(here/'Probe.cpp'),'-o','Probe.exe']
subprocess.run(cmd,cwd=out,env=env,check=True)
with (out/'Poses.csv').open('wb') as stream:
    result=subprocess.run([str(out/'Probe.exe')],cwd=out,env=env,stdout=stream,stderr=subprocess.PIPE)
(out/'Motion.txt').write_bytes(result.stderr)
print(result.stderr.decode())
result.check_returncode()

if '--refresh' in sys.argv:
    (here/'Checks/Poses.csv').write_bytes((out/'Poses.csv').read_bytes())
else:
    import numpy as np
    def extract(path):
        import csv
        with path.open(newline='') as f: rows=list(csv.reader(f))[1:]
        return [r[:2] for r in rows],np.array([r[2:] for r in rows],dtype=float)
    labels,a=extract(out/'Poses.csv')
    names,b=extract(here/'Checks/Poses.csv')
    assert labels==names and np.allclose(a,b,atol=1e-5,rtol=1e-5)
