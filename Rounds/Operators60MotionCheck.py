"""Blender headless reopen check for the Signal Crew source scene.

blender -b Art/Operators60.blend -t 3 --python-exit-code 1 \
    --python Rounds/Operators60MotionCheck.py
"""
from pathlib import Path
import sys
import bpy
from mathutils import Vector

sys.dont_write_bytecode=True
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'Art'))
from Operators60 import ROSTER
from Operators60Motion import pose

scene=bpy.context.scene
assert Path(bpy.data.filepath).name=='Operators60.blend'
assert scene.frame_start==1 and scene.frame_end==144 and len(scene.timeline_markers)==5
assert len(scene.collection.children)==12
assert any(im.name.startswith('T_OpWeave') and im.packed_file for im in bpy.data.images)
assert scene.render.threads==3 and scene.cycles.device=='CPU'
sockets={}
for p in ROSTER:
    group=next(g for g in scene.collection.children if g.name.startswith(f'{p.i:02} /'))
    root=next(o for o in group.objects if o.type=='EMPTY')
    assert root['pilot_id']==p.i and len(group.objects)==22
    body={int(o['joint']):o for o in group.objects if o.type=='MESH'}
    assert len(body)==21
    for j,o in body.items():
        assert o['asset']==p.parts[j]
        assert len(o.data.uv_layers)==1 and len(o.data.materials)>1
        if j<18:
            assert o.animation_data and o.animation_data.action
            expected_parent=root if o['parent_joint']==-1 else body[o['parent_joint']]
            assert o.parent==expected_parent and not o.hide_render
        else:
            assert o.hide_render
    sockets[p.name]=body
checks=0
for frame in (0,14,29,52,79,80,87,91,98,103,104,110,115,120,126,135,143):
    scene.frame_set(frame+1)
    for p in ROSTER:
        expected=pose(p,frame)
        for j in range(18):
            o=sockets[p.name][j]
            parent,position,q=expected[j]
            assert (o.location-Vector(position)).length<.002,(p.name,j,frame,'position')
            assert abs(o.rotation_quaternion.dot(q))>.99998,(p.name,j,frame,'angle')
            assert o.parent and o['parent_joint']==parent
            checks+=1
print(f'Operators60Motion PASS   12 articulated pilots   216 animated parts   {checks} socket checks')
