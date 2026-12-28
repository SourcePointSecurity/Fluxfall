"""Build original shaped Niagara sprite materials and short bursts with the Unreal 5.9 editor.
Use -run=pythonscript in an empty editor project with Niagara and Python enabled.
The editor supplies the lightweight one-shot emitter's module graph. Custom materials,
motion, colors, spawn and bounds are authored here. See Aether.md for the export paths.
"""
import math
import unreal as u
from pathlib import Path

lib = u.EditorAssetLibrary
edit = u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
folder = '/Game/Finish'
template = '/Niagara/DefaultAssets/Templates/Systems/DirectionalBurstLightweight'
if not lib.does_directory_exist(folder):
    lib.make_directory(folder)

def prop(obj, key):
    return obj.get_editor_property(key)

def change(obj, key, val):
    obj.set_editor_property(key, val)

def ref(name):
    asset = folder + '/' + name
    return u.load_asset(asset) if lib.does_asset_exist(asset) else None

SHAPES = {
    'Quill': """
    // A tapered conductor with a hot central wire.
    float v = saturate(0.5+p.y*0.5);
    float w = 0.10+0.32*v;
    float2 d = float2(a.x/w,(p.y-0.29)*1.41);
    float head = saturate(1.-dot(d,d));
    float tail = saturate(1.-a.x/(0.18+0.63*v));
    return (head*head + 0.39*tail*tail*(0.4+0.6*v))*saturate(6.-6.*a.y);
""",
    'Foil': """
    // Slivers of two-sided foil with a scored edge.
    float m=dot(float2(abs(p.x+0.16*p.y),a.y),float2(1.55,1.1));
    float shard=saturate((1.-m)*5.0);
    float gleam=saturate(1.-abs(0.38-m)*8.);
    return shard*(0.26+0.42*saturate(0.5+p.x*7.0)+gleam*0.49)+0.15*saturate(1.-dot(p,p));
""",
    'Pearl': """
    // Soft sparks, fine halo and caustic.
    float d=dot(p,p);
    float core=saturate(1.-d*4.);
    float aura=saturate(1.-d);
    float rim=saturate(1.-abs(d-0.38)*10.);
    return 0.62*core*core+0.31*aura*aura+0.35*rim;
""",
    'Petal': """
    // Paired curved scales with a translucent vein.
    float2 q=p;
    q.x+=0.17*(1.-q.y*q.y);
    float d=abs(q.x)*1.45+q.y*q.y;
    float cut=saturate(1.1-d);
    return cut*(0.30+0.6*abs(q.y)+0.25*saturate(1.-abs(q.x-0.14)*13.))+0.31*saturate(1.-abs(d-0.76)*7.);
""",
    'Crown': """
    // Small four-pointed navigation glyph with a hole and a soft outer ring.
    float d=length(p);
    float w=abs(a.x-a.y);
    float arm=saturate(1.-8.*min(a.x,a.y))*saturate((1.-d)*1.6);
    float band=saturate(1.-abs(d-0.49)*11.);
    float ray=saturate(1.-w*14.)*saturate(1.2-d*1.8);
    return (arm+band*0.68+ray*0.41)*saturate(8.*d-0.8);
""",
}

def ink(key):
    name = 'M_Aether' + key
    m = ref(name) or tools.create_asset(name, folder, u.Material, u.MaterialFactoryNew())
    edit.delete_all_material_expressions(m)
    change(m, 'blend_mode', u.BlendMode.BLEND_ADDITIVE)
    change(m, 'shading_model', u.MaterialShadingModel.MSM_UNLIT)
    change(m, 'two_sided', True)
    edit.set_base_material_usage(m, u.MaterialUsage.MATUSAGE_NIAGARA_SPRITES)
    def node(cls, x, y):
        result = edit.create_material_expression(m, cls, x, y)
        assert result
        return result
    def wire(a, b, key='', output=''):
        assert edit.connect_material_expressions(a, output, b, key), (name,key,output)
    param = u.CustomInput()
    change(param, 'input_name', 'Coord')
    mask = node(u.MaterialExpressionCustom, -755, -430)
    change(mask, 'inputs', [param])
    change(mask, 'output_type', u.CustomMaterialOutputType.CMOT_FLOAT1)
    change(mask, 'code', 'float2 p=2.*Coord.xy-1.; float2 a=abs(p);\n' + SHAPES[key])
    wire(node(u.MaterialExpressionTextureCoordinate, -1010, -430), mask, 'Coord')
    tint = node(u.MaterialExpressionParticleColor, -740, -70)
    radiance = node(u.MaterialExpressionMultiply, -315, -380)
    wire(tint, radiance, 'A', 'RGB')
    wire(mask, radiance, 'B')
    assert edit.connect_material_property(radiance, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert edit.connect_material_property(tint, 'A', u.MaterialProperty.MP_OPACITY)
    edit.recompile_material(m)
    assert lib.save_loaded_asset(m, False)
    return m

# generation parameters in centimetres and seconds
# name        glyph      count   lifetime     cone   velocity     gravity  drag   width    height    HDR ink                 spin
EMITTERS = [
    ('Lock',    'Quill',  18, (.19,.46),  56, (160,414), -710, 1.03, (2,5),  (12,32), (2.75,1.1,.22),  0),
    ('Vent',    'Foil',   29, (.29,.70),  76, (220,517), -785, 1.46, (4,12), (9,27),  (3.1,.64,.15), 227),
    ('Receipt', 'Crown',  14, (.52,.90),  41, (140,288),  -93, 1.85, (7,18), (8,18),  (2.3,1.79,.58),45),
    ('Fence',   'Quill',   9, (.16,.36),  24, (141,323), -465, 1.81, (3,6),  (9,26),  (2.7,.55,.82),  0),
    ('Parry',   'Foil',   13, (.23,.58), 104, (155,443), -891, .86,  (3,9),  (8,23),  (2.95,.43,.76),191),
    ('Press',   'Pearl',  10, (.21,.44),  40, (128,390),-1285, .81,  (5,10), (4,10),  (2.6,.72,.21),  0),
    ('Anvil',   'Quill',  41, (.27,.71),  88, (157,600), -969, .76,  (2,6),  (13,41), (3.1,.94,.17),  0),
    ('Bank',    'Petal',  10, (.26,.51),  40, (128,257),  182, 1.77, (5,12), (12,26), (.24,1.67,2.4),112),
    ('Shear',   'Quill',  31, (.29,.66),  97, (168,588), -567, 1.03, (3,7),  (15,48), (.28,1.58,2.6), 0),
    ('Shatter', 'Crown',  27, (.38,.87),  99, (120,322), -342, 1.18, (4,17), (4,17),  (.81,2.1,1.57),91),
    ('Skip',    'Quill',   7, (.09,.26),  82, (110,325), -970, 1.13, (1,4),  (5,23),  (2.9,1.57,.42), 0),
    ('Crit',    'Foil',   15, (.16,.40), 103, (114,374), -823, 1.24, (4,10), (6,25),  (2.6,1.71,.36),267),
    ('Bloom',   'Petal',  21, (.41,.92),  71, (155,317), -227, 1.50, (6,17), (11,31), (.33,1.96,1.1),151),
    ('Spark',   'Quill',  23, (.17,.46), 128, (218,576), -503, 1.24, (2,6),  (10,39), (.48,1.62,2.7), 0),
    ('Coal',    'Pearl',  28, (.26,.78),  95, (111,382),  188, 1.42, (4,12), (5,14),  (2.68,.5,.13), 0),
    ('Ice',     'Foil',   25, (.26,.68),  97, (138,409), -873, 1.37, (5,13), (7,27),  (.4,1.89,2.45),219),
    ('Mote',    'Crown',  22, (.44,.92),  83, (100,261),   53, 2.52, (5,14), (5,14),  (1.75,.52,2.82),107),
    ('Brine',   'Petal',  27, (.36,.75),  68, (167,436), -956, 1.38, (6,12), (7,20),  (.37,1.43,2.34),193),
    ('Thorn',   'Quill',  18, (.23,.64),  53, (254,481), -667, 1.46, (3,7),  (15,42), (1.1,2.05,.35),  0),
    ('Sun',     'Crown',  17, (.36,.75), 102, (117,314), -142, 1.75, (7,20), (8,20),  (2.71,1.46,.25),134),
]

def pair(node, key, lo, hi):
    d = prop(node, key)
    if key != 'amount':
        change(d, 'mode', u.NiagaraDistributionMode.UNIFORM_RANGE)
        change(d, 'channel_constants_and_ranges', [float(lo),float(hi)])
    change(d,'min',lo)
    change(d,'max',hi)
    change(node,key,d)

def forge(line, mats):
    key,glyph,number,life,angle,speed,gravity,drag,width,height,rgb,spin = line
    name = 'NS_Aether'+key
    system = ref(name) or tools.duplicate_asset(name,folder,u.load_asset(template))
    assert system and len(prop(system,'emitter_handles'))==1
    emitter=prop(prop(system,'emitter_handles')[0],'stateless_emitter')
    modules={m.get_class().get_name().split('_')[-1]:m for m in prop(emitter,'modules')}
    birth=modules['InitializeParticle']
    pair(birth,'lifetime_distribution',*life)
    d=prop(birth,'sprite_size_distribution')
    lo,hi=zip(width,height)
    change(d,'channel_constants_and_ranges',list(lo+hi))
    change(d,'min',u.Vector2f(*lo))
    change(d,'max',u.Vector2f(*hi))
    change(birth,'sprite_size_distribution',d)
    color=prop(birth,'color_distribution')
    change(color,'values',[u.LinearColor(*rgb,0.93),u.LinearColor(*rgb,0.93)])
    change(birth,'color_distribution',color)
    # Preserve the template's alpha envelope. No loop and no collision or light spawning.
    vel=modules['AddVelocity']
    change(vel,'cone_angle',float(angle))
    pair(vel,'cone_velocity_distribution',*speed)
    pair(modules['Drag'],'drag_distribution',drag*0.79,drag*1.21)
    g=modules['GravityForce']
    d=prop(g,'gravity_distribution')
    change(d,'channel_constants_and_ranges',[0.,0.,float(gravity)])
    change(d,'min',u.Vector3f(0.,0.,gravity))
    change(d,'max',u.Vector3f(0.,0.,gravity))
    change(g,'gravity_distribution',d)
    turns=modules['SpriteRotationRate']
    change(turns, 'module_enabled', bool(spin))
    if spin:
        pair(birth,'sprite_rotation_distribution',-170.,170.)
        pair(turns,'rotation_rate_distribution',float(-spin),float(spin))
    change(modules['ScaleSpriteSizeBySpeed'],'module_enabled',False)
    render=prop(emitter,'renderer_properties')[0]
    change(render,'alignment',u.NiagaraSpriteAlignment.UNALIGNED if spin else u.NiagaraSpriteAlignment.VELOCITY_ALIGNED)
    change(render,'material',mats[glyph])
    si=prop(emitter,'spawn_infos')
    assert len(si)==1
    # Array element wrappers may be copies. Write the edited struct back explicitly.
    step=si[0]
    pair(step,'amount',number,number)
    si[0]=step
    change(emitter,'spawn_infos',[step])
    total=prop(prop(prop(emitter,'spawn_infos')[0],'amount'),'min')
    assert total==number, (key, 'write spawn', number, total)
    # Conservative bounds, including a worst-case fall in the absence of drag.
    fall=abs(gravity)*life[1]**2/2
    extent=math.ceil((speed[1]*life[1]+fall+max(width[1],height[1]))/10)*10
    bounds=prop(emitter,'fixed_bounds')
    change(bounds,'min',u.Vector(-extent,-extent,-extent))
    change(bounds,'max',u.Vector( extent, extent, extent))
    change(emitter,'fixed_bounds',bounds)
    assert lib.save_loaded_asset(system,False)
    u.log('Aether %s %s %d particles across %d cm'%(name,glyph,number,2*extent))
    return system

def export():
    mats={name:ink(name) for name in SHAPES}
    built=[forge(row,mats) for row in EMITTERS]
    assert len({s.get_name() for s in built})==len(EMITTERS)
    u.log('Aether library PASS %d systems %d materials'%(len(built),len(mats)))

if __name__=='__main__':
    export()
