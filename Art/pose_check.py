"""Load the saved Eclipse animation sources and inspect their transforms headlessly."""
import bpy,math
from pathlib import Path
from mathutils import Vector
root=Path(__file__).resolve().parent
for title in ['Eclipse','Citadel','Helix']:
    bpy.ops.wm.open_mainfile(filepath=str(root/(title+'.blend')))
    scene=bpy.context.scene
    objects=bpy.data.objects
    name=title.lower()
    assert (scene.frame_start,scene.frame_end,scene.render.fps)==(1,48,24)
    scene.frame_set(1)
    start={o.name:o.matrix_world.copy() for o in objects if o.type=='EMPTY'}
    if title=='Citadel':
        # A direct geometric check on the exported foot surfaces at each key.
        feet=[objects['citadel_leg'+s] for s in ('','_right')]
        points=[[o.matrix_local@p.co for o in foot.children for p in o.data.vertices] for foot in feet]
    for t in range(1,50):
        scene.frame_set(t)
        if title=='Eclipse':
            a,b=objects['eclipse_arm'],objects['eclipse_arm_right']
            p=Vector((0,124,73))
            l,r=a.matrix_world@p,b.matrix_world@p
            assert abs(l.y+r.y)<.001 and abs(l.z-r.z)<.001 and l.y<0<r.y,(t,l,r)
        if title=='Citadel':
            heights=[min((foot.matrix_world@v).z for v in verts) for foot,verts in zip(feet,points)]
            assert abs(min(heights))<.01 and max(heights)<6.01,(t,heights)
        if title=='Helix':
            for gun,travel in zip(('vortex','breaker','needle','cyclone'),(5,7,6,3)):
                stroke=-objects[gun+'_action'].location.x
                drop=-objects[gun+'_mag'].location.z
                assert 0<=stroke<=travel and 0<=drop<=16,(gun,t,stroke,drop)
                if t==6:assert stroke==travel
                if t==30:assert drop==16
    for key,mat in start.items():
        diff=objects[key].matrix_world-mat
        assert max(abs(e) for row in diff for e in row)<.001,(title,key)
    print(title,'passed 49 frame poses including loop closure')
