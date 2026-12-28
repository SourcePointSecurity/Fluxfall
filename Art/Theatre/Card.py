"""Staged portrait camera, 49:20. Built directly in the Blender scene."""
import random
rng=random.Random(4162)
board=os.getenv('BOARD')
draft=board!='release'
scene.render.resolution_x=784 if draft else 1470
scene.render.resolution_y=320 if draft else 600
scene.cycles.use_denoising=True;scene.cycles.adaptive_threshold=.017
scene.render.film_transparent=False
scene.cycles.max_bounces=3
scene.view_settings.exposure=-.51
# Midnight blue side walls, warm moon and a glint catching stage mist.
for o in scene.objects:
    if o.type=='LIGHT' and o.location.y>0 and o.location.x<0:
        o.data.energy*=.24
m=bpy.data.materials['Enamel FF355C'].node_tree.nodes['Principled BSDF']
m.inputs['Emission Color'].default_value=color('feca76');m.inputs['Emission Strength'].default_value=5.7
light((-4330,5510,2640),(.34,.71,1.),1.82e8,433.)
light((-7190,5120,2560),(.98,.61,.28),5.22e7,560.)
light((-8150,3370,1950),(.12,.49,1.),1.14e8,416.)
light((-8060,7510,1940),(.68,.087,.24),1.05e8,371.)
light((-4110,3360,1170),(.33,.76,.92),3.25e7,388.)
light((-8340,4700,1840),(.34,.72,.98),3.22e7,338.)
light((-6250,8150,3020),(.45,.52,.88),2.65e7,521.)
# Near marine silhouettes frame the full assembly like a proscenium.
for s in (-1,1):
    place('fan',(-2370.,5120.+1450*s,1060.),(0,-32.*s,0),(2.,2.1,2.6))
    place('twig',(-2200.,5120.+1150*s,948.),(0,62.*s,0),(1.33,1.24,1.62))
    place('prism',(-2497.,5120.+1340*s,909.),(0,36.*s,0),(.75,1.,1.1))
    place('drapery',(-2080.,5120.+1370*s,2500.),(0,12.*s,0),(1.,1.,1.2))
bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=1,radius=1)
dust=bpy.context.object;dust.data.materials.append(bpy.data.materials['Enamel FF355C'])
for j in range(112):
    o=bpy.data.objects.new('Salt',dust.data);scene.collection.objects.link(o)
    o.location=(-rng.uniform(3130,8200),5120+rng.uniform(-3460,3330),rng.uniform(1105,2950))
    o.scale=Vector((1,1,1))*rng.uniform(2.,7.)
bpy.data.objects.remove(dust,do_unlink=True)
views=[((-555,5120,1570),(-5940,5120,2050),26),((-683,5120,1250),(-7100,5120,2270),22)]
for j,(eye,at,lens) in enumerate(views):
    if not draft and j!=int(os.getenv("ANGLE","0")):continue
    name=root/'Art/Theatre/Samples'/('FoyerCard%d.png'%j)if draft else root/'Content/Portraits/Departure6.png'
    cam.location=eye;cam.data.lens=lens;face(cam,at)
    scene.render.filepath=str(name);bpy.ops.render.render(write_still=True)
frames=[]
