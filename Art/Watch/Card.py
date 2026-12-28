"""Board cinematography. Only the actual C++ site geometry is used."""
setup()
# The generator, field devices and monsters are player-owned game state.
# No mock geometry, picture planes or additional scenery.
cameras=[
    [
        ((2830,-2740,1150),(8500,3000,1195),26),
        ((3400,-1790,1650),(9440,3030,1190),30),
        ((1790,-2570,1490),(9940,3610,1250),34),
        ((2700,2150,1374),(5720,-8700,1190),29)
    ],[
        ((3040,2450,1393),(-600,10110,1730),23),
        ((-2300,-1370,1370),(-320,-9740,1460),27),
        ((2450,2520,1130),(-80,9430,1640),25),
        ((-1070,2440,888),(9970,-382,1636),29)
    ],[
        ((2990,1030,1260),(9710,-4540,1254),23),
        ((2900,800,1380),(9850,-4810,1380),24),
        ((2880,5070,919),(9880,-5370,1150),30),
        ((-2370,2800,1200),(-8850,4700,1530),23)
    ]
]
# Horizon falloff approximates the two UE atmospheric lights, with a warmer
# afterglow on the drydock horizon. No fog overlays over the focal point.
tree=scene.world.node_tree
n=tree.nodes
links=tree.links
coord=n.new('ShaderNodeTexCoord')
sep=n.new('ShaderNodeSeparateXYZ')
links.new(coord.outputs['Normal'],sep.inputs[0])
height=n.new('ShaderNodeMapRange')
height.inputs[1].default_value=-.66
height.inputs[2].default_value=.115
links.new(sep.outputs['Z'],height.inputs['Value'])
ramp=n.new('ShaderNodeValToRGB')
for i,q in enumerate(ramp.color_ramp.elements):
    q.color=color([('328eba','f5edd1'),('061826','518975'),('392246','ffac5b')][dst][i])
ramp.color_ramp.elements.new(.595).color=color(['6cbed7','257b83','d06355'][dst])
links.new(height.outputs[0],ramp.inputs['Fac'])
sky=tree.nodes.new('ShaderNodeBackground')
links.new(ramp.outputs['Color'],sky.inputs[0])
sky.inputs[1].default_value=[1.12,.84,1.46][dst]
path=n.new('ShaderNodeLightPath')
mix=n.new('ShaderNodeMixShader')
links.new(path.outputs[0],mix.inputs[0])
links.new(bg.outputs[0],mix.inputs[1])
links.new(sky.outputs[0],mix.inputs[2])
links.new(mix.outputs[0],tree.nodes['World Output'].inputs['Surface'])
# Selected instant of the actual animation.
for ob in list(scene.objects):
    key=ob.name.split('.')[0]
    if key=='crown':ob.rotation_euler.x=math.radians([22,7,-13][dst])
    if key=='bearing':ob.rotation_euler.x=math.radians([-35,-11,17][dst])
    if key=='drop':ob.location.z-=[12,504,362][dst]*ob.scale.z*.5
    if key=='banner':ob.rotation_euler.x=math.radians([14,-5,8][dst])
# Slight sunlit glints on glazing, focused shadow fills from practicals.
if dst==1:
    light((121,3710,3190),(.34,1.,.86),7.2e8,3660,'AREA',(26,8700,1710))
    light((-2770,-1120,2950),(.99,.66,.29),4.4e8,2950,'AREA',(180,-9100,1780))
    light((1790,-1200,3100),(.39,.91,.71),9.2e8,3800,'AREA',(9660,0,1600))
if dst==2:
    light((1300,1400,2560),(.42,.67,.85),4e8,3400,'AREA',(6780,-2380,266))
fw=os.getenv('BOARD')=='release'
scene.render.resolution_x,scene.render.resolution_y=(1280,800) if fw else (480,300)
for i,(eye,look,lens) in enumerate(cameras[dst]):
    if fw and i!=[2,1,0][dst]:continue
    if not fw and os.getenv('VIEW') and i not in [int(a) for a in os.getenv('VIEW').split(',')]:continue
    output=root/'Content'/'Portraits'/f'Watch{dst}.png' if fw else root/'Art/Watch/Samples'/f'Card{dst}_{i}.png'
    render(output,eye,look,lens)
