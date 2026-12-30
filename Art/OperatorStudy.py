"""Compile the real portable hero, card, pulse and path rules at /W4 /WX.
Before installation use the guarded in-memory edits for shared headers.
After installation this reads the actual game headers, without staging.
"""
from pathlib import Path
import sys,tempfile
sys.dont_write_bytecode=True
from OperatorRoster import ROOT,PROJECT,PROOF
from OperatorProfiles import validate as validate_profiles
from OperatorBranches import validate as validate_branches
from OperatorRigCheck import study
def verify():
    if not __debug__:raise RuntimeError('Run without -O')
    validate_profiles()
    validate_branches()
    with tempfile.TemporaryDirectory(prefix='operator-crew-',dir=PROOF) as temp:
        scratch=Path(temp)
        (scratch/'CoreMinimal.h').write_text(
            '#pragma once\nusing TCHAR=wchar_t;\n#define TEXT(v) L##v\n'
            '#define UE_ARRAY_COUNT(xs) (sizeof(xs)/sizeof(*(xs)))\n',encoding='ascii')
        patches={}
        if ROOT!=PROJECT:
            sys.path.insert(0,str(ROOT.parent))
            import Operators48Hook as hook
            patches={path.name:new for path,_,new in hook.compose()}
        for file in ('CrewRules.h','PathCatalog.h','PathRules.h','PathTree.h','OperatorCardRules.h'):
            data=patches.get(file) or (PROJECT/'Source/Flux'/file).read_bytes()
            (scratch/file).write_bytes(data)
        study(name='OperatorStudy',includes=(scratch,))
if __name__=='__main__':verify()
