"""Build the in-game UV finish shader with Unreal's Python commandlet."""
import unreal as u
lib=u.MaterialEditingLibrary
path='/Game/Finish/M_Enamel'
mat=u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset('M_Enamel','/Game/Finish',u.Material,u.MaterialFactoryNew())
assert mat
lib.delete_all_material_expressions(mat)
def expr(t,x,y):
    return lib.create_material_expression(mat,t,x,y)
uv=expr(u.MaterialExpressionTextureCoordinate,-940,-340)
def vector(name,values,y):
    node=expr(u.MaterialExpressionVectorParameter,-940,y)
    node.set_editor_property('parameter_name',name)
    node.set_editor_property('default_value',u.LinearColor(*values))
    return node
c=vector('Color',(.09,.15,.23,1),-130)
d=vector('Foil',(.99,.54,.09,1),100)
s=expr(u.MaterialExpressionScalarParameter,-940,350)
s.set_editor_property('parameter_name','Finish')
s.set_editor_property('default_value',0.0)
shader=expr(u.MaterialExpressionCustom,-450,0)
shader.set_editor_property('description','Enamel | milled metal and screen print')
inputs=[]
links=[('Coord',uv),('BasePigment',c),('AccentInk',d),('Motif',s)]
for k,obj in links:
    v=u.CustomInput()
    v.set_editor_property('input_name',k)
    inputs.append(v)
shader.set_editor_property('inputs',inputs)
shader.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
shader.set_editor_property('code','''
float2 p=Coord*25.0;
float a=p.x+0.42*p.y;
float seed=frac(sin(dot(floor(p*float2(2.1,9.0)),float2(7.19,23.78)))*4321.32);
float grain=lerp(0.88,1.08,seed);
float cut=step(0.986,frac(0.078*p.x+0.17*floor(0.11*p.y)));
float2 cell=floor(p*0.61);
float noise=frac(sin(dot(cell,float2(37.1,7.63)))*2131.33);
float mask=0;
if(Motif<0.5)mask=0;
else if(Motif<1.5)mask=step(.61,frac(a*.31));
else if(Motif<2.5)mask=step(.46,noise);
else if(Motif<3.5)mask=smoothstep(.42,.59,sin(p.y*2+sin(p.x*.87)*1.6));
else if(Motif<4.5)mask=step(.71,frac((abs(p.y)+p.x)*.27));
else if(Motif<5.5)mask=step(.77,max(frac(p.x*.36),frac(p.y*.36)));
else if(Motif<6.5)mask=step(.53,frac((a+cos(p.y*1.4))*.56));
else if(Motif<7.5)mask=step(.82,frac(length(p)*.39));
else if(Motif<8.5)mask=step(.58,noise*.42+frac(a*.16)*.7);
else if(Motif<9.5)mask=step(.64,frac(abs(p.x)*.16+abs(p.y)*.29));
else if(Motif<10.5)mask=step(.94,cos(p.x*1.13+1.2*sin(p.y*.81)+sin(p.x*.36)));
else mask=step(.02,sin(a*1.45)*cos((p.y-p.x*.4)*1.45));
float3 coat=lerp(BasePigment.rgb,AccentInk.rgb,mask*.89);
return lerp(coat*grain, float3(.34,.37,.40), min(.36,cut*.26+step(.985,seed)*.25));
''')
for k,obj in links:
    assert lib.connect_material_expressions(obj,'',shader,k),k
assert lib.connect_material_property(shader,'',u.MaterialProperty.MP_BASE_COLOR)
for i,(prop,value) in enumerate([(u.MaterialProperty.MP_ROUGHNESS,.38),(u.MaterialProperty.MP_METALLIC,.39)]):
    v=expr(u.MaterialExpressionConstant,-450,280+i*130)
    v.set_editor_property('r',value)
    assert lib.connect_material_property(v,'',prop)
# Compile the shader in the render test. The asset authoring pass uses NullRHI.
assert u.EditorAssetLibrary.save_loaded_asset(mat,False)
u.log('FLUX ENAMEL BUILT')

