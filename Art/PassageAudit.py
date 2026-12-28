import unreal as u
M=u.load_asset('/Game/Finish/M_Passage')
assert M
E=u.MaterialEditingLibrary
for fn,params in [(E.get_scalar_parameter_names,['Finish','WorkshopDepth']),
       (E.get_texture_parameter_names,['WorkshopTile']),
       (E.get_vector_parameter_names,['Color','Foil','Alloy','CutProfile','Substrate'])]:
    keys=set(map(str,fn(M)))
    assert set(params)==keys,(keys,params)
assert E.get_material_default_texture_parameter_value(M,"WorkshopTile").get_name()=='T_Workshop'
for p in ('MP_BASE_COLOR','MP_NORMAL','MP_METALLIC','MP_ROUGHNESS','MP_EMISSIVE_COLOR'):
    assert E.get_material_property_input_node(M,getattr(u.MaterialProperty,p)),p
u.log("PASSAGE METAL checked channels and parameters")
