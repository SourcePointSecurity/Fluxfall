"""Audit every generated component and inspect the two embedded actions."""
from pathlib import Path
from math import isfinite
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from WakeEngines import z,crane,bird,names
totals={}
seen=set()
assert not (set(crane)&set(bird))
for key in sorted(set(crane+bird)):
    data=(z.out/('lastwatch_'+key+'.tri')).read_bytes()
    assert data not in seen and len(data)<1024**2
    seen.add(data)
    rows=data.splitlines();totals[key]=len(rows)
    assert 0<len(rows)<9250
    colors=set()
    for row in rows:
        p=row.split()
        assert len(p)==12 and all(len(v.partition(b'.')[2])<=3 for v in p)
        rgb=tuple(map(int,p[:3]))
        assert all(0<=x<=255 for x in rgb)
        assert rgb[0]!=255 or rgb==(255,53,92)
        colors.add(rgb)
        x=list(map(float,p[3:]))
        assert all(isfinite(v) and abs(v)<1024 for v in x)
        n=z.cross(z.sub(x[3:6],x[:3]),z.sub(x[6:9],x[:3]))
        assert z.dot(n,n)>1e-9
    assert len(colors)<=10,(key,colors)
    if key in ('anchor','rope','trace','cab','fly','pulley','seed','face','crop','keel','comb','bead'):
        if key!='comb':assert (255,53,92) in colors
assert len(totals)==35
print('PASS',len(seen),'original meshes', [sum(totals[p] for p in layout) for layout in names])
if not z.bpy:sys.exit(0)
from mathutils import Vector
bpy=z.bpy
bpy.ops.wm.open_mainfile(filepath=str(z.root/'Art'/'WakeEngines.blend'))
s=bpy.context.scene
for rig,moving in [('Chainwright','anchor'),('Cinder Heron','seed')]:
    root=bpy.data.objects[rig]
    assert len(root.children)==35
    moving=bpy.data.objects['lastwatch_'+moving]
    poses=[]
    for frame in range(1,242,10):
        s.frame_set(frame)
        poses.append(moving.matrix_world.translation.copy())
        for ob in root.children:
            assert ob.animation_data and ob.animation_data.action and 0.<ob.scale.x<7.
            if ob.hide_render:continue
            for v in ob.bound_box:
                x,y,h=ob.matrix_world@Vector(v)-root.location
                assert abs(x)<504 and abs(y)<372 and -6<h<486,(ob.name,x,y,h)
    for ob in root.children:assert not ob.data.validate()
    assert (poses[0]-poses[12]).length>86 and (poses[0]-poses[-1]).length<.025
    print('PASS',rig,'35 components, 25 samples, target excursion',round((poses[0]-poses[12]).length,2))
if '--render' in sys.argv:
    s.frame_set(85);s.render.engine='CYCLES';s.cycles.samples=8;s.cycles.use_denoising=True
    s.render.resolution_x=1200;s.render.resolution_y=628;s.render.resolution_percentage=100
    s.render.image_settings.file_format='PNG'
    s.world=bpy.data.worlds.new('Wake');s.world.color=(.045,.055,.097)
    bpy.ops.mesh.primitive_plane_add(size=5000,location=(0,0,-3.))
    plane=bpy.context.object
    mat=bpy.data.materials.new('Landing');mat.diffuse_color=(.024,.032,.065,1)
    plane.data.materials.append(mat)
    for place,color,energy,width in [((520,-355,630),(.91,.95,1),3870000,370),((-290,80,420),(.36,.79,1),4620000,300),((180,440,330),(1,.58,.36),2600000,320)]:
        bpy.ops.object.light_add(type='AREA',location=place)
        light=bpy.context.object;light.data.color=color;light.data.energy=energy;light.data.size=width
        light.rotation_euler=(Vector((0,0,170))-light.location).to_track_quat('-Z','Y').to_euler()
    bpy.ops.object.camera_add(location=(1200,-565,457))
    cam=bpy.context.object;s.camera=cam
    cam.data.type='ORTHO';cam.data.ortho_scale=1090;cam.data.clip_end=4000
    cam.rotation_euler=(Vector((0,0,170))-cam.location).to_track_quat('-Z','Y').to_euler()
    s.render.filepath=str(z.root/'Saved'/'Release13'/'WakeEngines.png')
    bpy.ops.render.render(write_still=True)
