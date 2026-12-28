"""Re-open after saving. Validate keyed transforms and mask values independently."""
from pathlib import Path
import sys,bpy
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from RedoubtPose import *
s=bpy.context.scene
assert s.frame_start==1 and s.frame_end==300 and s.render.fps==30 and s.camera is not None
assert sum(1 for o in s.objects if o.type=='MESH')==48
maxerr=0;count=0
for i,keys in enumerate(KEYS):
    objects=[bpy.data.objects['%d_%02d_%s'%(i,j,label)] for j,label in enumerate(LAYOUT[i].split())]
    for ob,key in zip(objects,keys):
        assert ob['asset']==key and ob.data.name.startswith(key)
        assert sum(len(poly.vertices)-2 for poly in ob.data.polygons)==len(mesh(key)[0])
        assert ob.vertex_groups and ob.animation_data and ob.animation_data.action
        for slot in ob.material_slots:assert 'tri_srgb' in slot.material
    for f in [0,20,35,70,72,80,95,120,160,190,201,232,250,280,293,299,24,25,104,105,189,190]:
        s.frame_set(f+1)
        for j,ob in enumerate(objects):
            p,axes,shown=matrices(i,f)[j]
            assert ob.hide_render==ob.hide_viewport==(not shown)
            if not shown:continue
            color=samples()[i,f][2]
            m=np.array(ob.matrix_world)
            m[1,3]-=bpy.data.objects[CAST[i]].location.y
            err=max(np.max(abs(m[:3,3]-p)),np.max(abs(m[:3,:3]-axes.T)))
            maxerr=max(maxerr,err)
            assert err<.001,(ob.name,f,err)
            lamp=[slot.material for slot in ob.material_slots if list(slot.material['tri_srgb'])==[255,53,92]]
            assert bool(lamp)==bool(np.any((mesh(ob['asset'])[0]==(255,53,92)).all(axis=1)))
            if lamp:
                led=lamp[0].node_tree.nodes.get('Principled BSDF').inputs['Emission Color']
                assert np.max(abs(np.array(led.default_value)[:3]-color))<.001,(i,f,j,color,led.default_value[:])
            count+=1
print('Redoubt keyed scene verified',count,'joint frames, peak channel error',maxerr)
