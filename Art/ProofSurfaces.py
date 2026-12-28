"""UE Python. Creates only the opaque instanced arena material, independent of M_Cladding."""
import unreal as u

lib = u.MaterialEditingLibrary
path = '/Game/Finish/M_ProofSurface'
if not u.EditorAssetLibrary.does_directory_exist('/Game/Finish'):
    u.EditorAssetLibrary.make_directory('/Game/Finish')
if u.EditorAssetLibrary.does_asset_exist(path):
    m = u.load_asset(path)
else:
    m = u.AssetToolsHelpers.get_asset_tools().create_asset(
        'M_ProofSurface', '/Game/Finish', u.Material, u.MaterialFactoryNew())
assert m
lib.delete_all_material_expressions(m)
lib.set_material_usage(m, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)

def node(cls, x, y):
    return lib.create_material_expression(m, cls, x, y)

def vector(key, rgb, y):
    param = node(u.MaterialExpressionVectorParameter, -980, y)
    param.set_editor_property('parameter_name', key)
    param.set_editor_property('default_value', u.LinearColor(*rgb, 1.))
    return param

links = [
    ('Tint', vector('Color', (.28,.35,.39), -260)),
    ('LocationWS', node(u.MaterialExpressionWorldPosition, -980, -40)),
    ('FaceNormal', node(u.MaterialExpressionPixelNormalWS, -980, 160)),
    ('Profile', vector('Sheet', (1.,1.,.66), 350)),
]
inputs = []
for key, _ in links:
    item = u.CustomInput()
    item.set_editor_property('input_name', key)
    inputs.append(item)
expr = node(u.MaterialExpressionCustom, -570, 0)
expr.set_editor_property('inputs', inputs)
expr.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT4)
expr.set_editor_property('code', '''
// World-locked sheet metal, with distance-filtered joints, fasteners and mill marks.
float3 normalAbs=abs(FaceNormal);
float2 plane=normalAbs.z>0.65?LocationWS.xy:(normalAbs.x>normalAbs.y?LocationWS.yz:LocationWS.xz);
plane*=Profile.x;
float2 w=fwidth(plane);
float filterWidth=max(w.x,w.y);
float2 uv=plane/float2(248.,124.);
float2 edge=abs(frac(uv+0.5)-0.5)*float2(248.,124.);
float edgeDistance=min(edge.x,edge.y);
float joint=1.-smoothstep(.44,1.15+filterWidth,edgeDistance);
float lip=smoothstep(.7,1.8,edgeDistance)*(1.-smoothstep(1.8,2.9+filterWidth,edgeDistance));
float bolt=1.-smoothstep(.67,1.5+filterWidth,length(edge-float2(6,6)));
float cell=frac(sin(dot(floor(uv),float2(32.999,75.223)))*4873.24);
float metal=frac(sin(dot(floor(plane*float2(.26,1.5)),float2(53.58,14.61)))*2451.);
float grunge=.045*sin(plane.x*.027+cos(plane.y*.016))+.029*sin(plane.y*.055+sin(plane.x*.094));
float density=lerp(.927,1.05,cell)+grunge+(metal-.5)*.115*(1.-smoothstep(.32,1.95,filterWidth));
float wear=(1.-smoothstep(1.,10.,filterWidth))*(lip*.16-joint*.54-bolt*.53);
// Keep stem/fabric noise broad, with no trace of a manufactured sheet grid.
float base=lerp(1.+grunge*.7,density,Profile.y);
float3 albedo=Tint.rgb*max(.18,base+Profile.y*wear);
float glossBreak=(base-1.)*.31+max(-wear,0.)*.07*Profile.y;
return float4(albedo,clamp(Profile.z+glossBreak,.32,.95));
''')
for key, src in links:
    assert lib.connect_material_expressions(src, '', expr, key), key

def output(alpha, prop, y):
    mask = node(u.MaterialExpressionComponentMask, -240, y)
    for channel in 'rgba':
        mask.set_editor_property(channel, (channel == 'a') == alpha)
    assert lib.connect_material_expressions(expr, '', mask, '')
    assert lib.connect_material_property(mask, '', prop)

output(False, u.MaterialProperty.MP_BASE_COLOR, 0)
output(True, u.MaterialProperty.MP_ROUGHNESS, 196)
# Nonconductive painted surfaces use the engine default metallic value of zero.
lib.recompile_material(m)
assert u.EditorAssetLibrary.save_loaded_asset(m, False)
u.log('FLUX MATERIAL BUILT M_ProofSurface')
