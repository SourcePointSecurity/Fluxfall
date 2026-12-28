"""Reopen Receiver.blend with Blender -b and compare Blender camera projections."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
import bpy
from bpy_extras.object_utils import world_to_camera_view
from mathutils import Vector
from ReceiverPose import *
s=bpy.context.scene
for i,name in enumerate(MODELS):
    prefix=name.title()+' '
    root=bpy.data.objects[prefix+'Root']
    frame=bpy.data.objects[prefix+name+'_frame']
    assert len(frame.vertex_groups)>8
    checks=0;worst=0
    for f in range(1,103):
        s.frame_set(f+i*102)
        states,fov=scene(i,f)
        cam=s.camera
        assert cam.name==prefix+'camera'
        _,p,r,scale,_=states[0]
        for point in ((AXIS[i],0,2.5),(8,0,11),(-6.5,-1.3,4.62)):
            w=frame.matrix_world @ Vector((point[0],-point[1],point[2]))
            uv=world_to_camera_view(s,cam,w)
            x,y,z=add(p,spin(mul(point,scale[0]),r))
            k=1/(2*x*math.tan(radians(fov/2)))
            error=math.dist(uv[:2],(.5+k*y,.5+k*z*16/9))
            if f==13 and point[2]==11:assert math.dist(uv[:2],(.5,.5))<1e-5
            assert error<1e-5,(name,f,point,uv,error)
            worst=max(worst,error)
            checks+=1
        if f<100:
            for key,p,r,scale,parent in states[1:]:
                obj=bpy.data.objects[prefix+key]
                v=Vector((2,-1,-3))
                q=add(p,spin((2*scale[0],scale[1],-3*scale[2]),r))
                if parent:q=add(states[0][1],spin(q,states[0][2]))
                assert math.dist(obj.matrix_world@v,(q[0],-q[1]-i*230,q[2]))<.0002,(key,f)
                checks+=1
    print(name,checks,'passed. Max camera error in pixels at 1920px',round(worst*1920,5))
