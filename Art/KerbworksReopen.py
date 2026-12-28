"""Blender readback. Run on Kerbworks.blend. Pass -- publish only on a copy
to rebuild local .tri and updated clipping bounds after hand changes."""
import bpy,sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from KerbworksQA import *
publish='--' in sys.argv and 'publish' in sys.argv[sys.argv.index('--')+1:]
scene=bpy.context.scene
assert abs(scene.unit_settings.scale_length-.01)<.00001
assert scene.render.engine=='CYCLES'
decoded={}
for name in Parts:
    o=bpy.data.objects['kerb_'+name]
    assert o.type=='MESH' and not o.modifiers
    assert len(o.data.materials)==len(colors)
    source=[]
    for f in o.data.polygons:
        m=f.material_index
        assert colors[m] in o.data.materials[m].name
        pts=[tuple(round(x,3)for x in o.data.vertices[j].co) for j in f.vertices]
        assert f.area>1.e-6
        source.append((m,pts,'Native'))
    assert not check(source)
    data=['%d %d %d '+' '.join(['%.3f']*9)]
    rows=[data[0]%line+'\n' for line in faces(source)]
    file=OUT/('kerb_'+name+'.tri')
    if not publish:
        # IEEE negative zero may normalize when Blender loads a file.
        expected=[tuple(map(float,row.split()))for row in file.read_text('ascii').splitlines()]
        actual=[tuple(map(float,row.split()))for row in rows]
        assert expected==actual,name
    decoded[name]=source
    print(name,len(source),'polygons',len(rows),'triangles')
if publish:
    for name,source in decoded.items():
        rows=[('%d %d %d '+' '.join(['%.3f']*9))%line+'\n' for line in faces(source)]
        (OUT/('kerb_'+name+'.tri')).write_bytes(''.join(rows).encode('ascii'))
    import KerbworksQA
    KerbworksQA.build=lambda:decoded
    (HOME.parent/'Source/Flux/KerbworksBounds.inl').write_bytes(specs())
    print('Published from blend. Review bounds and rerun the native tests.')
else:print('Kerbworks all %d native tools match game face streams'%len(decoded))
