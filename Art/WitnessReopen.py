"""Verify Blender matrices against the native hierarchy after saving and reopening."""
from pathlib import Path
import sys,bpy
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from WitnessPose import *
s=bpy.context.scene
assert s.frame_end==210 and s.render.fps==30
assert sum(1 for ob in s.objects if ob.type=='MESH')==7*23
err=0;count=0
for f in [0,11,41,67,92,98,101,106,111,144,159,161,162,163,164,165,168,187,201,209]:
    s.frame_set(f+1)
    for i,style in enumerate(FORMS):
        offset=np.array((0,(i-3)*225,channels(i,f)[3]))
        frame=matrices(i,f)
        for j,key in rig(i).items():
            ob=bpy.data.objects['%02d_%02d_%s'%(i,j,key)]
            p,m=frame[j]
            A=np.array(ob.matrix_world)
            d=max(np.max(abs(A[:3,3]-p-offset)),np.max(abs(A[:3,:3]-m.T)))
            err=max(err,d);count+=1
            assert d<.002,(key,f,d)
            if j>=21:assert ob.parent['slot']==3
            if f==0:assert sum(len(q.vertices)-2 for q in ob.data.polygons)==len(read(key)[0])
print('PASS',count,'reopened joints including 2-level iris, max error',err)
