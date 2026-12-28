"""Blender event board beauty cameras. Reuses every wall and authored fixture from Study."""
import random
preview=os.environ.get("BOARD")=="draft"
scene.render.resolution_x=648 if preview else 972;scene.render.resolution_y=256 if preview else 384
scene.render.image_settings.color_depth="8";scene.render.image_settings.color_mode="RGBA";scene.render.film_transparent=False
scene.cycles.max_bounces=3;scene.cycles.use_denoising=True
scene.view_settings.look='AgX - Medium High Contrast'
scene.cycles.use_adaptive_sampling=True;scene.cycles.adaptive_threshold=.018
# Sky shading based on world-space altitude.
tree=scene.world.node_tree
def node(kind):return tree.nodes.new("ShaderNode"+kind)
def hook(a,b):tree.links.new(a,b)
tex=node('TexCoord');sep=node('SeparateXYZ');hook(tex.outputs['Normal'],sep.inputs[0])
grad=node('MapRange');grad.inputs['From Min'].default_value=.08;grad.inputs['From Max'].default_value=-.48
hook(sep.outputs[2],grad.inputs[0])
ramp=node('ValToRGB');hook(grad.outputs[0],ramp.inputs[0]);hook(ramp.outputs[0],bg.inputs[0])
stops=ramp.color_ramp.elements
stops.new(.38);stops.new(.72)
bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=1,radius=1)
lampMesh=bpy.context.object.data
m=bpy.data.materials.new('Motes');m.use_nodes=True
glint=m.node_tree.nodes['Principled BSDF'];glint.inputs['Emission Strength'].default_value=6
lampMesh.materials.append(m)
bpy.data.objects.remove(bpy.context.object,do_unlink=True)
rng=random.Random(273)
for i,(pos,focus,lens,palette,sky,key,keyColor,energy,tint,boost) in enumerate([
  ((-80,-5660,320),(0,-8820,569),27,'fff1b4 88e7ed 4bbddb 21507d',1.34,(-3200,2200,5200),(1,.78,.61),5,'9cffff',2.4),
  ((5700,4990,783),(5260,7650,982),29,'ffe98d f59e68 ac667e 41447d',1.1,(8200,2900,3100),(1,.64,.28),6,'ffe488',3.4),
  ((-4970,4160,1300),(-7300,6600,1435),34,'b4a1fa 4554ad 2a3767 0d1443',.82,(-3800,8300,4600),(.42,.65,1),5.4,'abedff',6)
]):
    if os.getenv('PICK') and str(i) not in os.environ['PICK'].split(','):continue
    for stop,c in zip(stops,palette.split()):stop.color=color(c)
    bg.inputs[1].default_value=sky
    sun.location=key;sun.data.energy=energy;sun.data.color=keyColor;sun.data.angle=.125;face(sun,(0,0,0))
    cam.location=pos;cam.data.lens=lens;face(cam,focus)
    for label in ['FF355C','FFF0FF']:
        n=bpy.data.materials['Enamel '+label].node_tree.nodes['Principled BSDF']
        n.inputs['Emission Color'].default_value=color(tint);n.inputs['Emission Strength'].default_value=boost
    glint.inputs['Emission Color'].default_value=color(tint)
    forward=(Vector(focus)-Vector(pos)).normalized()
    right=forward.cross(Vector((0,0,1))).normalized()
    fill=practical(Vector(focus)-forward*440+right*170+Vector((0,0,40)),[(.4,1,.8),(1,.6,.19),(.26,.52,1)][i],[3.5e6,5.5e6,8.5e6][i],230)
    # small windborne motes over the pad and dew at the rail
    motes=[]
    for j in range(70):
        m=bpy.data.objects.new('Spore',lampMesh);scene.collection.objects.link(m);motes.append(m)
        m.location=Vector(focus)+right*(rng.uniform(450,1800)*(-1 if j%2 else 1))+forward*rng.uniform(-880,460)+Vector((0,0,rng.uniform(-290,590)))
        m.scale=Vector((1,1,1))*rng.uniform(1.5,4.4)
    folder=root/('Art/Estuary/Route' if preview else 'Content/Portraits');folder.mkdir(exist_ok=True)
    scene.render.filepath=str(folder/('Estuary%d.png'%i))
    bpy.ops.render.render(write_still=True)
    for obj in motes+[fill]:bpy.data.objects.remove(obj,do_unlink=True)
frames=[]

