"""Headless Blender detail study of the procedural inspection instrument.

    blender -b --factory-startup -t 2 --python-exit-code 4 --python Art/FieldSuitLensStudio.py

The native rendering has its own moving key and live cloth. This studio
renders the same turned profiles and actual wearable shapes, with a fixed
lighting rig for comparing engraving, orientation and the three scales.
"""
from pathlib import Path
from math import radians, cos, sin, atan
import sys
sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import FieldSuitLens as design
import bpy
from mathutils import Vector, Matrix

target = design.ROOT/'Saved/Release14/Atelier53'
target.mkdir(parents=True,exist_ok=True)
assert design.HEADER.read_text(encoding='utf-8') == design.render_header()
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = 'CYCLES'
scene.render.threads_mode = 'FIXED'
scene.render.threads = 2
scene.cycles.device = 'CPU'
scene.cycles.samples = 10
scene.cycles.use_denoising = True
scene.cycles.max_bounces = 3
scene.world = bpy.data.worlds.new('Dusk')
scene.world.color = (.018,.035,.069)
if scene.world.node_tree:
    scene.world.node_tree.nodes.get('Background').inputs[0].default_value = (.012,.033,.073,1.)
scene.render.resolution_x = 1296
scene.render.resolution_y = 432
scene.render.resolution_percentage = 100
scene.view_settings.view_transform = 'AgX'
scene.view_settings.look = 'AgX - Medium High Contrast'
scene.render.filepath = str(target/'FieldSuitLens.png')
scene.render.image_settings.file_format = 'PNG'
camera = bpy.data.cameras.new('Bench')
scene.camera = bpy.data.objects.new('Bench', camera)
scene.collection.objects.link(scene.camera)
scene.camera.location = (0,-1450,0)
scene.camera.rotation_euler = (radians(90),0,0)
camera.clip_start = 5
camera.clip_end = 3000
camera.angle = 2*atan(360/1450)
for x,y,z,w,p,c in ((-310,-370,260,420,5100000,(1,.82,.63)),
                    (340,-230,100,210,2300000,(.54,.78,1.)),
                    (10,-190,-260,190,1100000,(.78,.90,1.))):
    light = bpy.data.lights.new('Studio',type='AREA')
    light.shape = 'DISK'
    light.energy,light.color,light.size = p,c,w
    obj = bpy.data.objects.new('Studio',light)
    scene.collection.objects.link(obj)
    obj.location = (x,y,z)
    obj.rotation_euler = (-obj.location).to_track_quat('-Z','Y').to_euler()


def surface(name,metallic):
    mat = bpy.data.materials.new(name)
    if mat.node_tree is None:
        mat.use_nodes = True
    nodes = mat.node_tree.nodes
    link = mat.node_tree.links.new
    p = nodes.get('Principled BSDF')
    color = nodes.new('ShaderNodeVertexColor')
    color.layer_name = 'Swatch'
    link(color.outputs['Color'],p.inputs['Base Color'])
    link(color.outputs['Color'],p.inputs['Emission Color'])
    link(color.outputs['Alpha'],p.inputs['Emission Strength'])
    p.inputs['Metallic'].default_value = metallic
    p.inputs['Roughness'].default_value = .45 if metallic>.1 else .73
    image = nodes.new('ShaderNodeTexImage')
    image.image = bpy.data.images.load(str(design.ROOT/f'Art/T_{name}.tga'))
    image.image.colorspace_settings.name = 'Non-Color'
    image.image.alpha_mode = 'CHANNEL_PACKED'
    # The original two signed channels encode tangent-space relief.
    split = nodes.new('ShaderNodeSeparateColor')
    link(image.outputs[0],split.inputs[0])
    xy = nodes.new('ShaderNodeCombineXYZ')
    xy.inputs[2].default_value = 1.
    for i in range(2):
        link(split.outputs[i],xy.inputs[i])
    normal = nodes.new('ShaderNodeNormalMap')
    normal.inputs[0].default_value = .74 if metallic>.1 else .86
    link(xy.outputs[0],normal.inputs['Color'])
    link(normal.outputs[0],p.inputs['Normal'])
    return mat


alloy = surface('Coinsmith',.57)
silk = surface('Filament',.09)


def linear(rgb,a=0):
    def f(x):
        x /= 255
        return x/12.92 if x<=.04045 else ((x+.055)/1.055)**2.4
    return (f(rgb>>16),f((rgb>>8)&255),f(rgb&255),a)


def mesh(name,data,material,offset,turn,scale):
    vertices,polygons,swatches,uvs = [],[],[],[]
    for pig,triangle in data:
        polygons.append(tuple(range(len(vertices),len(vertices)+3)))
        x,y,z = map(Vector,triangle)
        n = (z-x).cross(y-x).normalized()
        u = Vector((1,0,0) if abs(n.z)>.97 else (0,0,1)).cross(n).normalized()
        v = n.cross(u)
        step = 2.7/(286 if name.startswith('Bench') else 150)
        for pt in (x,y,z):
            if material is silk:
                uvs.append((.5+pt.y/69,-pt.z/85))
            else:
                uvs.append((pt.dot(u)*step,pt.dot(v)*step))
            q = turn @ pt * scale
            vertices.append((q.y+offset,q.x,q.z))
            swatches.append(pig)
    geo = bpy.data.meshes.new(name)
    geo.from_pydata(vertices,[],polygons)
    geo.materials.append(material)
    uv = geo.uv_layers.new()
    uv.data.foreach_set('uv',[k for q in uvs for k in q])
    colors = geo.color_attributes.new(name='Swatch',type='FLOAT_COLOR',domain='CORNER')
    colors.data.foreach_set('color',[k for q in swatches for k in q])
    assert not geo.validate()
    geo.update()
    obj = bpy.data.objects.new(name,geo)
    scene.collection.objects.link(obj)


def showcase(item,slot,offset,tier,dye,ranks):
    view = Matrix.Rotation(atan(offset/1450),3,'Z')
    tracks = ((.34,.93,.73),(.68,.44,1.),(1.,.58,.2))

    def paint(i):
        if i<10:
            return linear(design.SWATCH[i],.56 if i==7 else .14 if i==8 else 0)
        if i==10:
            return linear(tier,.81)
        row,j = divmod(i-11,3)
        return (*tracks[row],.85) if j<ranks[row] else (.047,.09,.14,0)

    for part in range(4):
        for angle in design.CLAWS if part==design.CLAW else (0,):
            spin = Matrix.Rotation(radians(angle),3,'X')
            mesh(f'Bench {item} {part}',((paint(p),t) for p,t in design.faces(part)),alloy,offset,view@spin,1)
    data = []
    points = []
    for row in (design.MODELS/f'suit_gear_{item:03d}.tri').read_bytes().splitlines():
        a,b,c,*values = map(float,row.split())
        rgb = int(a)*65536+int(b)*256+int(c)
        if rgb in (0xe61933,0x21ef4a,0xbd25eb):
            i = (0xe61933,0x21ef4a,0xbd25eb).index(rgb)
            col = (*tracks[i],.3*ranks[i]) if ranks[i] else (.035,.048,.061,0.)
        elif rgb==0xff355c:
            col = linear(tier,2.6)
        else:
            col = linear(dye if rgb==0x1655dd else rgb)
        tri = [Vector(values[i:i+3]) for i in (0,3,6)]
        points.extend(tri)
        data.append((col,tri))
    center = Vector([(min(v)+max(v))*.5 for v in zip(*points)])
    r = max((p-center).length for p in points)
    for p in points:
        p -= center
    slope = 24 if slot==14 else 1 if slot==12 else 9
    angle = Matrix.Rotation(radians(-slope),3,'Y') @ Matrix.Rotation(radians(design.YAW[slot]),3,'Z')
    mesh(f'Socket {slot}',data,silk if slot==12 else alloy,offset,view@angle,73/(r+(16 if slot==12 else 0)))


showcase(112,14,-236,0xbacada,0x267592,(0,0,0))
showcase(45,5,0,0xff6980,0xbc8b36,(3,3,0))
showcase(227,12,236,0xc78afa,0x294b90,(1,2,3))
bpy.ops.render.render(write_still=True)
print('FieldSuitLens studio PASS',len(scene.objects),scene.render.filepath)
