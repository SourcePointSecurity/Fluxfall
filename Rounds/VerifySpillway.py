"""Compile the actual Sliprace and placement rules, portable C++20 with MSVC."""
from pathlib import Path
import sys,subprocess,os
root=Path(__file__).resolve().parents[1]
dev='--check-stage' in sys.argv
srcdir=root/'Source/Flux'
tmp=root.parent/'QA' if dev else root/'Saved/Verification/Spillway'
tmp.mkdir(parents=True,exist_ok=True)
driver=root.parent/'Driver.py' if dev else root/'Rounds/VerifyBreakaway.py'
text=driver.read_text('utf-8-sig')
state={'__file__':str(driver if not dev else root/'Rounds/Driver.py')}
exec(text.split("src+='\\nconst FVector FVector::UpVector")[0],state)
part,source,src=state['part'],state['source'],state['src']
layout=part(text,"  FYard yard(nullptr,","\n''')\n(tmp/")
# Portable adapter handles yaw only. Respect the exact grade via Nav.OnFloor.
# Solid slab tops and diagonal ramp hulls remain in the in-engine volume sweep.
layout=layout.replace('if(t.P.Z+extent.Z>1)','if(!(style&HighDeck)&&t.P.Z+extent.Z>1)')
src+='\n'+source('RescueRules.h')+'\n'+source('TitheRules.h')+'\n'+source('Sliprace.h')+'\n'+source('SpillwayPlan.h')
body=(root/'Rounds/SpillwayLab.inl').read_text('utf8')
src+='\n'+body.replace('/*PLAYSPACE*/',layout)
(tmp/'Play.cpp').write_text(src,encoding='utf-8')
(tmp/'Build.cmd').write_text(r'''@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /utf-8 Play.cpp /Fe:Play.exe || exit /b 1
''')
for command in (['cmd','/d','/c','Build.cmd'],[str(tmp/'Play.exe')]):
 subprocess.run(command,cwd=tmp,env=dict(os.environ,TEMP=str(tmp),TMP=str(tmp)),check=True)
