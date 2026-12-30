"""Headless Blender 5.3 authoring. Use --all to export the complete batch.
Specific IDs may be supplied instead for an incremental art check.
"""
from pathlib import Path
import sys,importlib,bpy
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from HighcourtAtelier import forge
from HighcourtRoster import *
args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
numbers=list(range(36)) if '--all' in args else sorted(set(int(k) for k in args if k.isdigit()))
assert numbers and set(numbers)<=set(range(36))
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
bpy.context.preferences.filepaths.file_preview_type='NONE'
directory=PROOF/'Draft' if ('--draft' in args or '--verify' in args) else OUT
def artist(i):
    group=('HighcourtMasks','HighcourtEcho','HighcourtCrowns')[i//15]
    function=NAMES[i].lower().replace(' ','_')
    return getattr(importlib.import_module(group),function)
stats=[forge(i,artist(i),directory) for i in numbers]
if '--verify' in args:
    for row in stats:
        i=row['id']
        assert json.loads(json.dumps(row))==look(i),(i,'catalog')
        for j in range(len(row['parts'])):
            key=file(i,j)
            assert (directory/key).read_bytes()==(OUT/key).read_bytes(),key
    print('Blender rebuild byte comparison PASS',len(stats),'rigs')
print('HIGHCOURT export PASS',len(stats),'rigs,',sum(len(r['parts']) for r in stats),'joints,',
      sum(r['triangles'] for r in stats),'triangles',flush=True)
