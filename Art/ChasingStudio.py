"""Re-open and validate the 17 mechanical assemblies. Optional studio samples.
blender -b Art/Chasing.blend -t 2 --python-exit-code 1 -P Art/ChasingStudio.py -- --stills
"""
import bpy
from pathlib import Path
import sys
here=Path(__file__).resolve().parent
assert len(bpy.data.scenes)==17 and len(bpy.data.meshes)==49 and len(bpy.data.actions)==26
for sc in bpy.data.scenes:
    assert sc.camera and sc.frame_start==1 and sc.frame_end==60
    assert sum(o.type=='MESH' for o in sc.objects) in (2,3)
    assert any(o.animation_data and o.animation_data.action for o in sc.objects)
    if '--stills' in sys.argv:
        out=here.parent/'Saved'/'Chasing'
        out.mkdir(parents=True,exist_ok=True)
        sc.frame_set(1)
        sc.render.resolution_x=768;sc.render.resolution_y=336
        sc.render.filepath=str(out/(sc.name.replace('  ','-')+'.png'))
        bpy.ops.render.render(scene=sc.name,write_still=True)
print('Chasing.blend includes 17 inspection cameras, 49 mesh assemblies and 26 tracked actions')
