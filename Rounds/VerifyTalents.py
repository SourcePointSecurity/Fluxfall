"""MSVC verification of the live mastery graph. Scratch output stays in Saved."""
import os, subprocess
from pathlib import Path
root = Path(__file__).resolve().parents[1]
tmp = root/'Saved/Verification/Talents'
tmp.mkdir(parents=True,exist_ok=True)
vc = Path(os.environ['ProgramFiles(x86)'])/'Microsoft Visual Studio/2022/BuildTools/VC/Auxiliary/Build/vcvars64.bat'
init = tmp/'Verify.cmd'
init.write_text(f'@echo off\ncall "{vc}" >nul || exit /b 1\ncl /nologo /std:c++20 /W4 /WX /O2 /EHsc /I"{root}/Source/Flux" "{root}/Rounds/TalentProbe.cpp" /Fe:TalentProbe.exe\n')
subprocess.run(['cmd','/d','/c',init.name],env=dict(os.environ,TEMP=str(tmp),TMP=str(tmp)),cwd=tmp,check=True)
subprocess.run([str(tmp/'TalentProbe.exe')],cwd=tmp,check=True)
