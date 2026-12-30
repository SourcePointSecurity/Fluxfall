"""Runtime format, articulation and optional Blender pose proof. No game launch."""
from pathlib import Path
from math import isfinite
import sys, os
root=Path(__file__).resolve().parents[1]
models=root/'Content'/'Models'
sys.path.insert(0,str(root/'Art'))
from ConvoyGiants import layout as arms,species as names
lengths=[22,20]
seen=set();sums=[0,0]
for k,n in enumerate(names):
    for p in sorted(set(arms[k]+(['mark'] if k else ['mark','gap']))):
        path=models/f'convoy_{n}_{p}.tri'
        assert path.stat().st_size<1024**2
        data=path.read_bytes()
        assert data not in seen
        seen.add(data)
        colors=set()
        lines=data.splitlines()
        assert 1<=len(lines)<=9300
        count=arms[k].count(p)
        sums[k]+=len(lines)*count
        for line in lines:
            raw=line.split()
            assert len(raw)==12 and all(len(v.partition(b'.')[2])<=3 for v in raw)
            r,g,b=map(int,raw[:3])
            assert all(0<=x<=255 for x in (r,g,b))
            assert r<255 or (r,g,b) in [(255,53,92),(255,240,255)]
            colors.add((r,g,b))
            v=list(map(float,raw[3:]))
            assert all(isfinite(x) and abs(x)<=1024 for x in v)
            a,b=([v[3*i+j]-v[j] for j in range(3)] for i in (1,2))
            sq=sum((a[j]*b[j-1]-b[j]*a[j-1])**2 for j in range(3))
            assert sq>1e-9,(path.name,sq)
        assert len(colors)<=10
        assert p not in ('vent','relay','gap','mark') or (255,53,92) in colors
assert len(seen)==24
print("PASS 24 distinct model files, triangle totals",sums)
try:
    import bpy
except ImportError:
    sys.exit(0)
from mathutils import Vector
bpy.ops.wm.open_mainfile(filepath=str(root/'Art'/'ConvoyGiants.blend'))
s=bpy.context.scene
for i,name in enumerate(names):
    o=bpy.data.objects[name+'_pose']
    pieces=[part for part in o.children if part.animation_data]
    assert len(pieces)==lengths[i]
    assert all(p.animation_data and p.animation_data.action for p in pieces)
    heart=next(p for p in pieces if ('relay' if i else 'vent') in p.name and not p.name.endswith('001'))
    poses=[]
    for f in (1,17,30,72,89,135,181):
        s.frame_set(f)
        poses.append(heart.matrix_world.translation.copy())
        assert all(min(p.scale)>0 and max(p.scale)<2 for p in pieces)
    assert (poses[0]-poses[4]).length>6 and (poses[0]-poses[-1]).length<.01
    print("PASS",name,len(pieces),"parts, core travel",round((poses[0]-poses[4]).length,2))
if '--render' in sys.argv:
    s.frame_set(71)
    s.render.engine='CYCLES';s.cycles.samples=6;s.cycles.use_denoising=True
    s.render.resolution_x=1100;s.render.resolution_y=470;s.render.resolution_percentage=100
    s.render.image_settings.file_format='PNG'
    s.world=bpy.data.worlds.new('Inspection');s.world.color=(.13,.15,.21)
    bpy.ops.mesh.primitive_plane_add(size=5000,location=(0,0,0))
    plane=bpy.context.object
    mat=bpy.data.materials.new('Stage');mat.diffuse_color=(.029,.04,.062,1)
    plane.data.materials.append(mat)
    for place,color,energy,width in [((250,-175,500),(1,.88,.76),3200000,340),((-195,330,300),(.49,.76,1),3800000,210),((20,-460,250),(.98,.44,.25),1250000,220)]:
        bpy.ops.object.light_add(type='AREA',location=place)
        light=bpy.context.object;light.data.color=color;light.data.energy=energy;light.data.size=width
        light.rotation_euler=(Vector((0,0,80))-light.location).to_track_quat('-Z','Y').to_euler()
    bpy.ops.object.camera_add(location=(1050,-351,481))
    cam=bpy.context.object;s.camera=cam
    cam.data.type='ORTHO';cam.data.ortho_scale=902;cam.data.clip_end=4000
    cam.rotation_euler=(Vector((0,0,116))-cam.location).to_track_quat('-Z','Y').to_euler()
    s.render.filepath=str(root/'Saved'/'Release13'/'ConvoyGiants.png')
    bpy.ops.render.render(write_still=True)
