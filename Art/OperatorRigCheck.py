"""Build and check the 26 native skeletons. --pose prepares Blender motion keys."""
from pathlib import Path
import argparse,os,sys,shutil,subprocess,tempfile
sys.dont_write_bytecode=True
from OperatorRoster import HERE,ROOT,PROJECT,PROOF,ROSTER
sys.path.insert(0,str(PROJECT/'Rounds'))
from VerifyMotion import environment
TAKE=PROOF/'Operators48.tsv'
def study(save=False,name='OperatorRigStudy',includes=(),display=False):
    env=environment()
    roots=list(dict.fromkeys((*includes,ROOT/'Source/Flux',PROJECT/'Source/Flux')))
    with tempfile.TemporaryDirectory(prefix='operators-',dir=PROOF) as stage:
        env.update(TMP=stage,TEMP=stage)
        if os.name=='nt':
            cc=shutil.which('cl',path=env.get('Path',env.get('PATH')))
            assert cc
            exe=Path(stage)/(name+'.exe')
            cmd=[cc,'/nologo','/std:c++20','/O2','/W4','/WX','/UNDEBUG','/EHsc',*('/I'+str(x) for x in roots),'/Fe:'+str(exe)]
        else:
            exe=Path(stage)/name
            cmd=['c++','-std=c++20','-O2','-UNDEBUG','-Wall','-Wextra','-Werror',*('-I'+str(x) for x in roots),'-o',str(exe)]
        subprocess.run([*cmd,str(HERE/(name+'.cpp'))],check=True,cwd=stage,env=env)
        subprocess.run([str(exe)],check=True,cwd=stage,env=env)
        if display:
            return subprocess.check_output([str(exe),'--display'],cwd=stage,env=env)
        if save:
            data=subprocess.check_output([str(exe),'--pose'],cwd=stage,env=env)
            assert len(data.splitlines())==144*26*18
            TAKE.write_bytes(data.replace(b'\r\n',b'\n'))
if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--pose',action='store_true')
    parser.add_argument('--art',action='store_true')
    opt=parser.parse_args()
    study(opt.pose)
    if opt.art:
        from OperatorMeshCheck import verify
        verify()
