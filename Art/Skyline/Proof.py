"""Reopen the editable sky, inspect the poses and reproduce all six game meshes."""
import bpy, hashlib, json, math, runpy, sys
from pathlib import Path
from tempfile import TemporaryDirectory
folder=Path(__file__).resolve().parent
base=folder.parents[1]
sys.dont_write_bytecode=True
bpy.ops.wm.open_mainfile(filepath=str(folder/'Skyline.blend'))
scene=bpy.context.scene
rigs=sorted((o for o in scene.objects if 'part' in o),key=lambda o:o['part'])
assert [o['part'] for o in rigs]==list(range(8))
steps=[]
for frame in (1,9,63,89,121,127,166,199,205,242,299,325):
    scene.frame_set(frame)
    assert all(math.isfinite(c) for o in rigs for row in o.matrix_world for c in row)
    steps.append(tuple(round(c,4) for o in rigs for row in o.matrix_world for c in row))
assert len(set(steps))>=8
with TemporaryDirectory(prefix='FluxSkyCheck-') as temp:
    out=Path(temp)
    sys.argv=['blender','--','export','--out',str(out)]
    try:
        runpy.run_path(str(folder/'Build.py'),run_name='__main__')
    except SystemExit as end:
        if end.code!=0:raise
    records=json.loads((out/'Catalog.json').read_bytes())
    assert len(records)==6
    for r in records:
        name=r['file']
        data=(base/'Content'/'Models'/name).read_bytes()
        assert data==(out/'Models'/name).read_bytes(),name
        assert hashlib.sha256(data).hexdigest()==r['sha256']
        assert data.count(b'\n')==r['triangles']
    print('Skyline full mesh reproduction OK',len(records),'models,',
          sum(r['triangles']*r['instances'] for r in records),'instanced triangles,',len(steps),'poses')
