"""Validate game mesh syntax, moving parts, clearances and a looped edit scene."""
from pathlib import Path
from math import isfinite
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from GlassMarshal import z,layout,marks
count=0
seen=set()
for key in sorted(set(layout+marks)):
    path=z.out/('marshal_'+key+'.tri')
    buf=path.read_bytes()
    assert len(buf)<1024**2
    assert buf not in seen
    seen.add(buf)
    rows=buf.splitlines()
    assert len(rows)<=9300
    count+=layout.count(key)*len(rows)
    colors=set()
    for row in rows:
        parts=row.split()
        assert len(parts)==12 and all(len(p.partition(b'.')[2])<=3 for p in parts)
        rgb=tuple(map(int,parts[:3]))
        assert all(0<=x<=255 for x in rgb)
        assert rgb[0]!=255 or rgb==(255,53,92)
        colors.add(rgb)
        x=list(map(float,parts[3:]))
        assert all(isfinite(v) and abs(v)<1024 for v in x)
        n=z.cross(z.sub(x[3:6],x[:3]),z.sub(x[6:],x[:3]))
        assert z.dot(n,n)>1e-9
    assert len(colors)<=10
    assert key not in ('lens','dial','seal','lantern','visor','crown') or (255,53,92) in colors
print('PASS',len(seen),'unique meshes',count,'assembled triangles')
assert count<32000 and len(layout)==36
if not z.bpy:sys.exit(0)
from mathutils import Vector
bpy=z.bpy
bpy.ops.wm.open_mainfile(filepath=str(z.root/'Art'/'GlassMarshal.blend'))
s=bpy.context.scene
root=bpy.data.objects['Optical surveyor']
assert len(root.children)==len(layout)
lens=bpy.data.objects['marshal_lens']
poses=[]
for frame in (1,7,25,48,73,90,105,127,135,166,181):
    s.frame_set(frame)
    poses.append(lens.matrix_world.translation.copy())
    for part in root.children:
        assert part.animation_data and part.animation_data.action and part.scale.x<2.3 and min(part.scale)>.15,(part.name,part.scale)
        for v in part.bound_box:
            x,y,h=part.matrix_world@Vector(v)
            assert abs(x)<244 and abs(y)<271 and h>=-1 and h<458,(part.name,x,y,h)
for ob in root.children:assert not ob.data.validate()
assert (poses[0]-poses[5]).length>20 and (poses[0]-poses[-1]).length<.01
print('PASS 36 articulated parts across 11 poses, optical excursion',round((poses[0]-poses[5]).length,2))
if '--render' in sys.argv:
    s.frame_set(72)
    s.render.engine='CYCLES';s.cycles.samples=7;s.cycles.use_denoising=True
    s.render.resolution_x=800;s.render.resolution_y=770;s.render.resolution_percentage=100
    s.render.image_settings.file_format='PNG'
    s.world=bpy.data.worlds.new('Observatory');s.world.color=(.045,.055,.097)
    bpy.ops.mesh.primitive_plane_add(size=5000,location=(0,0,-.2))
    plane=bpy.context.object
    mat=bpy.data.materials.new('Landing');mat.diffuse_color=(.024,.032,.065,1)
    plane.data.materials.append(mat)
    for place,color,energy,width in [((520,-350,630),(.91,.95,1),3200000,330),((-290,80,420),(.36,.79,1),4100000,250),((180,440,230),(1,.58,.36),2600000,320)]:
        bpy.ops.object.light_add(type='AREA',location=place)
        light=bpy.context.object;light.data.color=color;light.data.energy=energy;light.data.size=width
        light.rotation_euler=(Vector((0,0,170))-light.location).to_track_quat('-Z','Y').to_euler()
    bpy.ops.object.camera_add(location=(1200,-363,511))
    cam=bpy.context.object;s.camera=cam
    cam.data.type='ORTHO';cam.data.ortho_scale=490;cam.data.clip_end=4000
    cam.rotation_euler=(Vector((-14,0,188))-cam.location).to_track_quat('-Z','Y').to_euler()
    s.render.filepath=str(z.root/'Saved'/'Release13'/'GlassMarshal.png')
    bpy.ops.render.render(write_still=True)
