"""Render the production joints and high resolution surface as a turntable plate.

Open the adjacent MechFoundry.blend in Blender with this script. All scene
changes here are transient. The native motion takes and source stay intact.
"""
from pathlib import Path
import sys,bpy,math
from mathutils import Vector
ART=Path(__file__).resolve().parent
ROOT=ART.parent
PROJECT=ROOT if (ROOT/'Rounds/VerifyMotion.py').is_file() else ROOT.parents[2]
QA=PROJECT/'Saved/Release13/MechProof'
QA.mkdir(exist_ok=True,parents=True)
scene=bpy.context.scene
assert Path(bpy.data.filepath).name=='MechFoundry.blend'
tile=bpy.data.images.get('T_MechPlate.tga')
assert tile and tile.size[:]==(4096,4096),tile
scene.frame_set(45)
for collection in bpy.data.collections:
    for obj in collection.objects:
        if obj.type!='EMPTY' or obj.name not in ('Raspjaw','Gravebell','Dreadwing','Blind Sun','Red Headsman'):continue
        pos,scale,pitch,yaw={
            'Raspjaw':((55,-272,22.1),1.26,.0,.61),
            'Gravebell':((-16,268,0),1.,0.,-.46),
            'Dreadwing':((-90,228,274),1.06,.18,-.36),
            'Blind Sun':((-45,-219,258),1.06,.01,.38),
            'Red Headsman':((7,-8,6.8),1.08,.0,-.38)
        }[obj.name]
        obj.location=pos;obj.scale=(scale,)*3;obj.rotation_euler=(0,pitch,yaw)
def look(obj,point):
    obj.rotation_euler=(Vector(point)-obj.location).to_track_quat('-Z','Y').to_euler()
def light(name,origin,rgb,size,power,aim):
    lamp=bpy.data.lights.new(name,type='AREA')
    lamp.shape='DISK';lamp.size=size;lamp.energy=power;lamp.color=rgb
    obj=bpy.data.objects.new(name,lamp)
    scene.collection.objects.link(obj)
    obj.location=origin;look(obj,aim)
light('Pearl key',(477,-277,669),(1.,.83,.72),451,6100000,(0,-36,142))
light('Dock fill',(273,472,481),(.44,.69,1.),518,4230000,(0,52,127))
light('Blue rim',(-421,-45,425),(.23,.56,1.),453,8600000,(0,3,103))
light('Warm skim',(-147,535,315),(1.,.49,.28),246,3850000,(0,138,138))
light('Eye light',(630,59,81),(.64,.79,1.),341,1730000,(0,0,142))
scene.world.color=(.017,.031,.056)
if scene.world.node_tree:
    scene.world.node_tree.nodes.get('Background').inputs['Color'].default_value=(.017,.031,.056,1.)
def floor():
    # Broad, seamless background with a curved wall and restrained reflected light.
    path=[(1900.,-85),(-310.,-85)]
    for j in range(1,18):
        a=(math.pi*.5)*j/17.
        path.append((-310.-195.*math.sin(a),110.-195.*math.cos(a)))
    path.append((-505.,1140.))
    verts=[(x,y,z) for x,z in path for y in (-1940.,1940.)]
    faces=[(2*j,2*j+1,2*j+3,2*j+2) for j in range(len(path)-1)]
    mesh=bpy.data.meshes.new('Curved studio floor');mesh.from_pydata(verts,[],faces)
    for f in mesh.polygons:f.use_smooth=True
    mesh.update()
    obj=bpy.data.objects.new(mesh.name,mesh);scene.collection.objects.link(obj)
    mat=bpy.data.materials.new('Dark basalt')
    if not mat.node_tree:mat.use_nodes=True
    p=mat.node_tree.nodes.get('Principled BSDF')
    p.inputs['Base Color'].default_value=(.008,.013,.029,1.)
    p.inputs['Metallic'].default_value=.23
    p.inputs['Roughness'].default_value=.47
    obj.data.materials.append(mat)
floor()
cam=scene.camera
cam.location=(1180.,0,427.)
look(cam,(0,0,129))
cam.data.ortho_scale=879.
scene.render.engine='CYCLES'
scene.cycles.device='CPU'
scene.cycles.samples=5 if '--final' not in sys.argv else 18
scene.cycles.use_denoising=True
scene.cycles.max_bounces=3
scene.cycles.diffuse_bounces=1
scene.cycles.glossy_bounces=2
scene.render.resolution_x=1664 if '--final' not in sys.argv else 2560
scene.render.resolution_y=1040 if '--final' not in sys.argv else 1600
scene.render.resolution_percentage=100
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
scene.view_settings.exposure=-.35
scene.render.filepath=str(QA/('FoundryCast.png' if '--final' not in sys.argv else 'FoundryHero.png'))
bpy.ops.render.render(write_still=True)
