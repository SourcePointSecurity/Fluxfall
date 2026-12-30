"""Re-open staged armatures and compare game sockets under animation."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here))
import bpy
import RivetArms as arms
import SignalWorks as sw
from mathutils import Vector
arms.build()
arms.manifest(True)
bpy.ops.wm.open_mainfile(filepath=str(here/'RivetArms.blend'),load_ui=False)
meshes=[m for m in bpy.context.scene.objects if m.type=='MESH']
assert len(meshes)==36,len(meshes)
assert sum(len(o.data.polygons)for o in meshes)==14812
for o in meshes:
    assert o.data.uv_layers.active and len(o.data.materials)>1
    assert all(poly.area>.00001 for poly in o.data.polygons),o.name
bpy.ops.wm.open_mainfile(filepath=str(here/'SignalWorks.blend'),load_ui=False)
scene=bpy.context.scene
assert scene.frame_end==195 and len(scene.timeline_markers)==9
rigs={ob['Role']:ob for ob in scene.objects if ob.type=='EMPTY'}
assert set(rigs)==set(arms.roles)
joints={}
for t,rig in rigs.items():
    part={ob['Joint']:ob for ob in rig.children}
    assert len(part)==13
    assert all(ob.type=='MESH' and ob.data.uv_layers.active and ob.animation_data and ob.animation_data.action for ob in part.values())
    joints[t]=part
values=sw.poses();worst=0;armsGap=0;angle=0;count=0;fires=0
for frame in range(sw.frames):
    scene.frame_set(frame+1)
    for t,j in joints.items():
        m=j[12].matrix_local
        k=arms.roles.index(t)
        tip=Vector((arms.tips[k],0,11))
        for i in range(13):
            q=j[i]
            loc=Vector(values[t,frame,i][:3])
            assert (q.location-loc).length<.001
            count+=1
        for i in (0,1):
            if not i and t not in arms.pair:continue
            elbow=j[2+i].matrix_local@Vector((0,0,-29))
            forearm=j[10+i].matrix_local
            armsGap=max(armsGap,(elbow-forearm.translation).length)
            palm=forearm@Vector((0,0,-34))
            wrist=m@Vector((0,0,0) if i else (15,-10,0))
            worst=max(worst,(wrist-palm).length)
        if t in arms.shoot and t!=18 and frame==145:
            target=(Vector((1190,25,-4))-(m@tip)).normalized()
            axis=(m.to_3x3()@Vector((1,0,0))).normalized()
            angle=max(angle,(target-axis).length)
            fires+=1
assert count==27885 and fires==5
assert worst<.004 and armsGap<.004 and angle<.0001,(worst,armsGap,angle)
print('PASS SignalWorks loaded both studios. Poses',count,'maximum grip gap',round(worst,6),
      'elbow gap',round(armsGap,6),'bore error',round(angle,7))

