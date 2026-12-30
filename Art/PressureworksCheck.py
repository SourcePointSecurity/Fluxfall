"""Mesh shape, pivot, breakup and optional Blender inspection proof."""
from pathlib import Path
import math,sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Pressureworks import names,pieces,key,origin,z
seen=set()
for k,name in enumerate(names):
    count=0
    for j,piece in enumerate(pieces[k]):
        title=key(k,j)
        path=z.out/(title+'.tri')
        data=path.read_bytes()
        assert 0<len(data)<1024**2 and data not in seen
        seen.add(data)
        colors=set()
        lines=data.splitlines()
        assert len(lines)<3900
        count+=len(lines)
        for line in lines:
            values=line.split()
            assert len(values)==12
            rgb=tuple(map(int,values[:3]));colors.add(rgb)
            assert all(0<=v<=255 for v in rgb)
            assert bool(rgb[0]!=255 or rgb==(255,53,92))
            v=list(map(float,values[3:]))
            assert all(abs(p)<1024 for p in v)
            a,b,c=[v[i:i+3] for i in [0,3,6]]
            normal=z.cross(z.sub(c,a),z.sub(b,a))
            assert z.dot(normal,normal)>1e-10
            for xyz in (a,b,c):
                x,y,h=z.add(xyz,origin[k][j])
                assert abs(x)<61 and abs(y)<57 and -.1<=h<=(162 if k==2 else 120),(title,x,y,h)
        assert (255,53,92) in colors and len(colors)<=10
    assert count<6000
    print('PASS',name,count,'triangles')
if not z.bpy:sys.exit(0)
from mathutils import Vector
bpy=z.bpy
bpy.ops.wm.open_mainfile(filepath=str(z.root/'Art'/'Pressureworks.blend'))
s=bpy.context.scene
for i,name in enumerate(names):
    root=bpy.data.objects[name+'_stand']
    assert len(root.children)==4
    obs=[bpy.data.objects[key(i,j)] for j in range(4)]
    for f in (1,24,46,63,78,99,121):
        s.frame_set(f)
        for ob in obs:
            assert ob.animation_data.action and ob.location.z>0 and min(ob.scale)>0 and not ob.data.validate()
    assert obs[2].location.x>(530 if i!=1 else 100)
    print('PASS animated launch',name)
if '--render' in sys.argv:
    s.frame_set(16)
    s.render.engine='CYCLES'
    s.cycles.samples=6;s.cycles.use_denoising=True
    s.render.resolution_x=990;s.render.resolution_y=429;s.render.resolution_percentage=100
    s.render.image_settings.file_format='PNG'
    s.world=bpy.data.worlds.new('Workshop');s.world.color=(.09,.10,.16)
    bpy.ops.mesh.primitive_plane_add(size=5000,location=(0,0,-.1))
    plane=bpy.context.object
    mat=bpy.data.materials.new('Lacquer');mat.diffuse_color=(.028,.032,.055,1)
    plane.data.materials.append(mat)
    for place,color,energy,width in [((280,-250,290),(.91,.95,1),2300000,360),((-240,200,280),(.61,.7,1),2900000,240),((60,280,270),(1,.74,.48),980000,220)]:
        bpy.ops.object.light_add(type='AREA',location=place)
        light=bpy.context.object;light.data.color=color;light.data.energy=energy;light.data.size=width
        light.rotation_euler=(Vector((0,0,67))-light.location).to_track_quat('-Z','Y').to_euler()
    bpy.ops.object.camera_add(location=(680,-351,259))
    cam=bpy.context.object;s.camera=cam
    cam.data.type='ORTHO';cam.data.ortho_scale=535;cam.data.clip_end=4000
    cam.rotation_euler=(Vector((0,0,73))-cam.location).to_track_quat('-Z','Y').to_euler()
    s.render.filepath=str(z.root/'Saved'/'Release13'/'Pressureworks.png')
    bpy.ops.render.render(write_still=True)
