"""Compile and run portable Sunprint integration tests on a source snapshot. No engine startup."""
from pathlib import Path
import subprocess,sys,tempfile,os
here=Path(__file__).resolve().parent
isolated='--private' in sys.argv
project=here.parent/'Runtime' if isolated else Path(sys.argv[1]).resolve()
src=project/'Source/Flux'
assert (src/'SunprintRules.h').is_file()
scratch=here.parent/'Checks' if isolated else None
with tempfile.TemporaryDirectory(prefix='Sunprint-',dir=scratch) as tmp:
    out=Path(tmp)
    for path in ['CrewRules.h','SunprintRules.h','PathRules.h']:
        text=(src/path).read_text('utf8')
        if isolated and path=='CrewRules.h':
            text=text.replace('Count=20','Count=22').replace('Orris=19;','Orris=19, Suri=20, Kest=21;')
        elif isolated and path=='PathRules.h':text=text.replace('Heroes=20','Heroes=22')
        (out/path).write_bytes(text.encode('utf8'))
    (out/'CoreMinimal.h').write_bytes(b'#pragma once\nusing TCHAR=char;\n#define TEXT(x) x\n')
    env={k:v for k,v in os.environ.items() if k.upper() not in ('CL','_CL_','LINK','_LINK_')}
    env.update(TEMP=str(out),TMP=str(out),VSLANG='1033')
    if sys.platform=='win32':
        vc=Path(os.environ['ProgramFiles(x86)'])/'Microsoft Visual Studio/2022/BuildTools/VC/Auxiliary/Build/vcvars64.bat'
        setup=subprocess.run('call "'+str(vc)+'" >nul && set',shell=True,env=env,cwd=out,stdout=subprocess.PIPE,check=True)
        for line in setup.stdout.decode('mbcs',errors='replace').splitlines():
            k,sep,v=line.partition('=')
            if sep and k:env[k.upper()]=v
        cl=Path(env['VCTOOLSINSTALLDIR'])/'bin/Hostx64/x64/cl.exe'
        args=[str(cl),'/nologo','/std:c++20','/EHsc','/W4','/WX','/O2','/utf-8','/D_CRT_SECURE_NO_WARNINGS',
            '/I'+str(out),str(here/'Test.cpp'),'/Fe:Probe.exe','/link','/INCREMENTAL:NO']
    else:
        args=['c++','-std=c++20','-O2','-Wall','-Wextra','-Werror','-I'+str(out),str(here/'Test.cpp'),'-o','Probe.exe']
    subprocess.run(args,cwd=out,env=env,check=True)
    test=subprocess.run([str(out/'Probe.exe')],cwd=out,env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
    log=test.stdout.replace(b'\r',b'')
    if isolated:(scratch/'Probe.txt').write_bytes(log)
    print(log.decode())
    test.check_returncode()
