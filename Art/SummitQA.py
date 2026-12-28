"""Run the Summit art checks from the project Art directory or a standalone kit.

The default run checks the shipped meshes without replacing anything. Pass
--author to regenerate geometry and the Blender master in a working copy.
On Windows --native recompiles the portable trace, using MSVC Build Tools 2022.
"""
import argparse,subprocess,sys,os
from pathlib import Path
base=Path(__file__).resolve().parent
p=argparse.ArgumentParser()
p.add_argument('--blender',default='blender')
p.add_argument('--author',action='store_true')
p.add_argument('--native',action='store_true')
p.add_argument('--studies',action='store_true')
opt=p.parse_args()
for k in ('OPENBLAS_NUM_THREADS','MKL_NUM_THREADS','OMP_NUM_THREADS'):os.environ[k]='1'
def run(*args):subprocess.run(args,cwd=base,check=True)
def py(name,*args):run(sys.executable,'-B','Summit'+name+'.py',*args)
def bl(name,load=False,*args):
    run(opt.blender,'-b','SummitWardens.blend' if load else '--factory-startup','-t','1',
        '--python-exit-code','1','-P','Summit'+name+'.py','--','--strict' if not args else args[0],*args[1:])
if opt.native:run(str(base/'SummitProbe.cmd'))
if opt.author:py('Forge','--generate-header')
py('Planes')
py('Check','--strict')
bl('Clearance')
bl('Sight')
if opt.author:bl('Studio')
bl('Reopen',True)
if opt.studies:
    py('Read','--distance')
    bl('Cinema',True,'0.290','1.290','2.290','0.332','1.332','2.332')
print('Summit art checks completed')
