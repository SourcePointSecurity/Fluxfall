"""Run in background Blender after opening Wildhunt.blend."""
import bpy,sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Wildhunt as wh
from mathutils import Euler,Vector
scene=bpy.context.scene
assert scene.frame_start==1 and scene.frame_end==97
assert scene.render.fps==24
for name,tally in zip(wh.NAMES,[2528,2876,2180]):
    base=bpy.data.objects[name]
    pivots=sorted(base.children,key=lambda x:x['slot'])
    assert len(pivots)==len(list(wh.pose(name,0)))
    count=0
    for i,p in enumerate(pivots):
        assert p['slot']==i
        total=sum(len(child.data.polygons) for child in p.children)
        assert total==len((wh.OUT/p['file']).read_text().splitlines()),p.name
        count+=total
    assert count==tally,(name,count)
    for f in [1,8,20,32,37,43,55,61,64,66,75,88,97]:
        scene.frame_set(f)
        for ob,(key,pos,(pitch,yaw,roll)) in zip(pivots,wh.cycle(name,(f-1)/24)):
            assert ob['file']==name+'_'+key+'.tri'
            assert (ob.location-Vector(pos)).length<.001,(f,ob.name,ob.location,pos)
            expected=Euler((-wh.radians(roll),-wh.radians(pitch),wh.radians(yaw)))
            assert abs(expected.to_quaternion().dot(ob.rotation_euler.to_quaternion()))>.99999
            assert tuple(ob.scale)==(1.,1.,1.)
    print('Reopened rig validated',name,count,'triangles',len(pivots),'slots')
print('Wildhunt Blender checks complete')
