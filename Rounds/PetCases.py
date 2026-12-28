"""Run standalone checks against the same portable rules used in Unreal."""
import os, subprocess, sys
from pathlib import Path
here=Path(__file__).resolve().parent
out=here.parent/'Saved/PetCases'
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
         '/I'+str(here.parent/'Source/Flux'),str(here/'PetCases.cpp'),'/Fe:PetCases.exe','/link','/INCREMENTAL:NO']
else:
    cmd=['c++','-std=c++20','-O2','-Wall','-Wextra','-Werror','-I'+str(here.parent/'Source/Flux'),str(here/'PetCases.cpp'),'-o','PetCases.exe']
subprocess.run(cmd,cwd=out,env=env,check=True)
subprocess.run([str(out/'PetCases.exe')],cwd=out,env=env,check=True)
