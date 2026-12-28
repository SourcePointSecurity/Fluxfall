"""UE Python. Build in the isolated material project and stage Finish/M_StarGlass only."""
import unreal as u

lib = u.MaterialEditingLibrary
path = '/Game/Finish/M_StarGlass'
if not u.EditorAssetLibrary.does_directory_exist('/Game/Finish'):
    u.EditorAssetLibrary.make_directory('/Game/Finish')
if u.EditorAssetLibrary.does_asset_exist(path):
    m = u.load_asset(path)
else:
    m = u.AssetToolsHelpers.get_asset_tools().create_asset(
        'M_StarGlass', '/Game/Finish', u.Material, u.MaterialFactoryNew())
assert m
lib.delete_all_material_expressions(m)
m.set_editor_property('blend_mode', u.BlendMode.BLEND_ADDITIVE)
m.set_editor_property('shading_model', u.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property('two_sided', True)
lib.set_material_usage(m, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)


def node(cls, x, y):
    result = lib.create_material_expression(m, cls, x, y)
    assert result
    return result


def vector(key, rgb, y):
    param = node(u.MaterialExpressionVectorParameter, -980, y)
    param.set_editor_property('parameter_name', key)
    param.set_editor_property('default_value', u.LinearColor(*rgb, 1.))
    return param


links = [
    ('TintA', vector('TintA', (.032,.48,.38), -540)),
    ('TintB', vector('TintB', (1., .63, .17), -325)),
    ('Plate', node(u.MaterialExpressionScalarParameter, -980, -125)),
    ('Coord', node(u.MaterialExpressionTextureCoordinate, -980, 25)),
    ('Face', node(u.MaterialExpressionPixelNormalWS, -980, 185)),
    ('ViewRay', node(u.MaterialExpressionCameraVectorWS, -980, 365)),
    ('State', vector('State', (0.,0.,0.), 530)),
]
links[2][1].set_editor_property('parameter_name','Plate')
inputs = []
for name, _ in links:
    item = u.CustomInput()
    item.set_editor_property('input_name', name)
    inputs.append(item)
expr = node(u.MaterialExpressionCustom, -420, 0)
expr.set_editor_property('inputs', inputs)
expr.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT3)
expr.set_editor_property('code', '''

// One shared emissive-only parent for Lyra and Beryl.
// The narrow rim and timer segments leave center-screen sights unobstructed.
float2 uv = Coord.xy;
float energy = saturate(State.g);
float clock = State.r;
float stored = saturate(State.b);
float mask=0.;
float heat=0.;
if (Plate < .5) {
    // Crossed, warped lines under a latitudinal pressure wave.
    float fresnel = 1.-saturate(abs(dot(normalize(Face),normalize(ViewRay))));
    float rim = fresnel*fresnel;
    float2 weave = uv*float2(36.,15.);
    float2 s = float2(weave.x+weave.y,weave.x-weave.y);
    float2 d=abs(frac(s)-.5);
    float2 aa=clamp(fwidth(s)*.85,.028,.24);
    float2 edge=saturate(1.-d/aa)*(.028/aa);
    float nodes=edge.x*edge.y;
    float sweep = saturate(1.-abs(frac(uv.y*1.6+clock*.29)-.5)*25.);
    float arc = saturate(1.-abs(uv.y-.53)*176.);
    float fade = smoothstep(.04,.19,uv.y)*(1.-smoothstep(.81,.96,uv.y));
    float pressed = saturate(stored*1.1-frac(uv.x*4.));
    mask = (.048*rim + rim*rim*.21 + fade*(.014+.125*max(edge.x,edge.y)+nodes*.32+sweep*.073+arc*.19));
    mask *= .72 + .36*stored + energy*1.9;
    heat = saturate(.28+energy+pressed*.54+arc*.4+nodes*.3);
} else {
    // Surveyor's compass beneath a marked enemy. Four long notches, 32 ticks.
    float2 p = uv*2.-1.;
    float r = length(p);
    float scale = clamp(fwidth(r),.01,.135);
    float turn = atan2(p.y,p.x)*.15915494+clock*.082;
    float corner = abs(frac(turn*4.+.5)-.5);
    float phase = abs(frac(turn*32.+.5)-.5);
    float ring = saturate(1.-abs(r-.78)/scale);
    float inner = saturate(1.-abs(r-.57)/scale);
    float ticks = saturate(1.-phase*5.)*saturate(1.-abs(r-.72)*17.);
    float beak = saturate(1.-(corner*6.+abs(r-.82)*5.5)*1.4);
    float bars = saturate(1.-abs(r-.66)/scale)*saturate(1.-abs(frac(turn*8.)-.5)*2.9);
    heat = saturate(.19+corner+beak+bars+energy);
    mask = (ring*.73+inner*.35+ticks*.8+beak*1.38+bars*.8)*(.0175/scale);
    mask *= saturate((1.-r)*6.)*(1.+stored*.4);
}
return max(0.,mask)*lerp(TintA.rgb,TintB.rgb,heat);
''')
for name, src in links:
    assert lib.connect_material_expressions(src, '', expr, name), name
assert lib.connect_material_property(expr, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
one = node(u.MaterialExpressionConstant, -390, 350)
one.set_editor_property('r', 1.)
assert lib.connect_material_property(one, '', u.MaterialProperty.MP_OPACITY)
lib.recompile_material(m)
assert u.EditorAssetLibrary.save_loaded_asset(m, False)
u.log('FLUX MATERIAL BUILT M_StarGlass')



