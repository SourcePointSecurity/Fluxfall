"""Author shipping-safe light and architecture materials. Run via Unreal PythonScript."""
import unreal as u
lib=u.MaterialEditingLibrary
for name in ['M_Signal','M_Cladding']:
    path='/Game/Finish/'+name
    m=u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset(name,'/Game/Finish',u.Material,u.MaterialFactoryNew())
    lib.delete_all_material_expressions(m)
    lib.set_material_usage(m,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    def make(cls,y=0):
        return lib.create_material_expression(m,cls,-690,y)
    c=make(u.MaterialExpressionVectorParameter)
    c.set_editor_property('parameter_name','Color')
    c.set_editor_property('default_value',u.LinearColor(.28,.35,.39,1))
    if name=='M_Signal':
        m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
        assert lib.connect_material_property(c,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    else:
        p=make(u.MaterialExpressionWorldPosition,230)
        n=make(u.MaterialExpressionPixelNormalWS,410)
        shader=lib.create_material_expression(m,u.MaterialExpressionCustom,-300,0)
        links=[('Tint',c),('LocationWS',p),('FaceNormal',n)]
        inputs=[]
        for key,obj in links:
            a=u.CustomInput()
            a.set_editor_property('input_name',key)
            inputs.append(a)
        shader.set_editor_property('inputs',inputs)
        shader.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
        shader.set_editor_property('code','''
// World-locked sheet metal, with distance-filtered joints, fasteners and mill marks.
float3 normalAbs=abs(FaceNormal);
float2 plane=normalAbs.z>0.65?LocationWS.xy:(normalAbs.x>normalAbs.y?LocationWS.yz:LocationWS.xz);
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
return Tint.rgb*max(.18,density+wear);
''')
        for k,o in links:
            assert lib.connect_material_expressions(o,'',shader,k)
        assert lib.connect_material_property(shader,'',u.MaterialProperty.MP_BASE_COLOR)
        for i,(prop,value) in enumerate([(u.MaterialProperty.MP_ROUGHNESS,.66),(u.MaterialProperty.MP_METALLIC,.16)]):
            v=make(u.MaterialExpressionConstant,600+i*140)
            v.set_editor_property('r',value)
            assert lib.connect_material_property(v,'',prop)
    assert u.EditorAssetLibrary.save_loaded_asset(m,False)
    u.log('FLUX MATERIAL BUILT '+name)

