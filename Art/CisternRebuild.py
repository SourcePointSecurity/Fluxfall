"""Regenerate the waterworks into a private directory and verify both gallery scenes."""
from pathlib import Path
import argparse
import shutil
import subprocess
import tempfile
import sys

def require(condition, label):
    if not condition:
        raise RuntimeError(label)

def check(blender):
    art = Path(__file__).resolve().parent
    with tempfile.TemporaryDirectory(prefix='flux-waterworks-') as work:
        base = Path(work)
        target = base/'Art'
        target.mkdir()
        for file in ('Cistern.py','CisternStudio.py','CisternStage.py','CisternRead.py'):
            shutil.copyfile(art/file,target/file)
        subprocess.run([sys.executable,'-B',str(target/'Cistern.py')],cwd=base,check=True,timeout=60)
        for source, flags in [('CisternStudio.py',[]),('CisternRead.py',[str(target/'Cistern.blend')])]:
            subprocess.run([blender,'-b','--factory-startup','-t','1',*flags,
                            '--python-exit-code','1','-P',str(target/source)],check=True,cwd=base,timeout=240)
        meshes=sorted((base/'Content/Models').glob('*.tri'))
        require(len(meshes)==32,'unexpected mesh count')
        for file in meshes:
            require(file.read_bytes()==(art.parent/'Content/Models'/file.name).read_bytes(),file.name)
        print('PASS Cistern Blender reconstruction and identical runtime content for',len(meshes),'meshes')

if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--blender',default='blender')
    check(cli.parse_args().blender)
