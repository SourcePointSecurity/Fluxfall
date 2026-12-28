"""Exercise Expedition Trip finder rules against the current C++ source."""
from pathlib import Path
import argparse,os,subprocess,sys,tempfile
sys.dont_write_bytecode=True


here=Path(__file__).resolve().parent
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('project',type=Path,help='Path to the project containing Source/Flux')
parser.add_argument('--report',type=Path,help='Optional destination for check results')
args=parser.parse_args()
if not __debug__:raise SystemExit('Python assertions are required')
src=args.project.resolve()/'Source/Flux'
if not (src/'TrailheadRules.h').is_file():raise SystemExit('Missing Source/Flux/TrailheadRules.h')
with tempfile.TemporaryDirectory(prefix='FluxTrailhead-') as tmp:
    out=Path(tmp)
    env={k:v for k,v in os.environ.items() if k.upper() not in ('CL','_CL_','LINK','_LINK_')}
    env.update(TEMP=str(out),TMP=str(out),VSLANG='1033')
    if sys.platform=='win32':
        vc=Path(os.environ['ProgramFiles(x86)'])/'Microsoft Visual Studio/2022/BuildTools/VC/Auxiliary/Build/vcvars64.bat'
        if not env.get('VCToolsInstallDir') and not env.get('VCTOOLSINSTALLDIR'):
            setup=subprocess.run('call "'+str(vc)+'" >nul && set',shell=True,env=env,cwd=out,stdout=subprocess.PIPE,check=True)
            for line in setup.stdout.decode('mbcs',errors='replace').splitlines():
                k,sep,v=line.partition('=')
                if sep and k:env[k.upper()]=v
        cl=Path(env.get('VCToolsInstallDir') or env['VCTOOLSINSTALLDIR'])/'bin/Hostx64/x64/cl.exe'
        flags=[str(cl),'/nologo','/std:c++20','/EHsc','/W4','/WX','/O2','/utf-8','/D_CRT_SECURE_NO_WARNINGS','/I'+str(out)]
    else:flags=['c++','-std=c++20','-O3','-Wall','-Wextra','-Werror','-I'+str(out)]
    def run(name,options):
        exe=name+'.exe'
        link=['/Fe:'+exe,'/link','/INCREMENTAL:NO'] if sys.platform=='win32' else ['-o',exe]
        subprocess.run(flags+[str(here/(name+'.cpp'))]+link,cwd=out,env=env,check=True)
        res=subprocess.run([str(out/exe)]+options,cwd=out,env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
        text=res.stdout.decode('utf-8',errors='replace').replace('\r','')
        print(text,end='')
        res.check_returncode()
        return text

    flags+=['/I'+str(src) if sys.platform=='win32' else '-I'+str(src)]
    log=run('Test',[])
    if args.report:
        args.report.mkdir(parents=True,exist_ok=True)
        (args.report/'Trailhead.txt').write_bytes(log.encode())
