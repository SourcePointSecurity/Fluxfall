"""UE Python. Build in the isolated material project and stage Finish/M_Fathom only."""
import unreal as u

lib = u.MaterialEditingLibrary
path = '/Game/Finish/M_Fathom'
if not u.EditorAssetLibrary.does_directory_exist('/Game/Finish'):
    u.EditorAssetLibrary.make_directory('/Game/Finish')
if u.EditorAssetLibrary.does_asset_exist(path):
    m = u.load_asset(path)
else:
    m = u.AssetToolsHelpers.get_asset_tools().create_asset(
        'M_Fathom', '/Game/Finish', u.Material, u.MaterialFactoryNew())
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


def instance(i, y):
    data = node(u.MaterialExpressionPerInstanceCustomData, -1270, y)
    data.set_editor_property('data_index', i)
    data.set_editor_property('const_default_value', .7)
    out = node(u.MaterialExpressionVertexInterpolator, -965, y)
    assert lib.connect_material_expressions(data, '', out, '')
    return out


links = [
    ('TintA', vector('TintA', (.33, .66, .93), -490)),
    ('TintB', vector('TintB', (1., .72, .4), -265)),
    ('Glyph', node(u.MaterialExpressionScalarParameter, -980, -25)),
    ('Coord', node(u.MaterialExpressionTextureCoordinate, -980, 135)),
    ('FluxGain', instance(0, 295)),
    ('HeatMix', instance(1, 465)),
]
links[2][1].set_editor_property('parameter_name', 'Glyph')
inputs = []
for name, _ in links:
    item = u.CustomInput()
    item.set_editor_property('input_name', name)
    inputs.append(item)
expr = node(u.MaterialExpressionCustom, -420, 0)
expr.set_editor_property('inputs', inputs)
expr.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT3)
expr.set_editor_property('code', '''
// Additive radiance on tiny, depth-tested quads. Branches are constant per batch.
// No texture fetches, scene-color dependency, world clock or camera jitter.
float2 p = 2.*Coord.xy-1.;
float2 a = abs(p);
float mask = 0.;
if (Glyph < .5) {
    // Fine drop or hot streak, with a slender core and broad penumbra.
    float core = saturate(1.-a.x*1.9);
    mask = (core*core+.18*(1.-a.x))*(1.-p.y*p.y);
} else if (Glyph < 1.5) {
    // Winged pollen, ice or incandescent core.
    float disc = saturate(1.-dot(p,p));
    float radial = saturate(1.-min(a.x,a.y)*7.);
    mask = disc*disc*(disc*disc*.81+.19*radial);
} else if (Glyph < 2.5) {
    // Double capillary wave. Preserve a thin traceWeight when foreshortened.
    float r = length(p);
    float w = clamp(.6*fwidth(r),.052,.21);
    mask = (.74*saturate(1.-abs(r-.76)/w)+.24*saturate(1.-abs(r-.43)/w))*(.052/w);
} else if (Glyph < 3.5) {
    // Two slipstreams in a wind-sheared ribbon.
    float arch = p.y-.37*p.x*p.x+.08;
    float traceWeight = saturate(1.-abs(arch)*3.7);
    float curl = saturate(1.-abs(arch+.31+.26*p.x)*7.);
    mask = (traceWeight*traceWeight+.42*curl*curl)*(1.-p.x*p.x)*(1.-p.y*p.y);
} else {
    // Sparse narrow ribbons of distant rain. Three falls out of phase.
    float3 traceWeight = saturate(1.-abs(p.x-float3(-.61,.01,.75))*float3(9.,12.,10.));
    float3 taper = saturate(1.-abs(p.y-float3(.09,-.31,.22))*float3(1.45,1.65,2.1));
    mask = dot(traceWeight*traceWeight,taper*float3(.51,.9,.69));
}
return max(0.,FluxGain)*saturate(mask)*lerp(TintA.rgb,TintB.rgb,saturate(HeatMix));
''')
for name, src in links:
    assert lib.connect_material_expressions(src, '', expr, name), name
assert lib.connect_material_property(expr, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
one = node(u.MaterialExpressionConstant, -390, 350)
one.set_editor_property('r', 1.)
assert lib.connect_material_property(one, '', u.MaterialProperty.MP_OPACITY)
lib.recompile_material(m)
assert u.EditorAssetLibrary.save_loaded_asset(m, False)
u.log('FLUX MATERIAL BUILT M_Fathom')

