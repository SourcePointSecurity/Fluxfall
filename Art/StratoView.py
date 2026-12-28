"""Unreal PythonScript check for the compiled Strato surfaces. Use commandlet rendering on SM6."""
import unreal as u
lib=u.MaterialEditingLibrary
u.SystemLibrary.execute_console_command(None,'Editor.AsyncTextureCompilation 0')
for name in ('Celeste','Ember','Rime','Lichen'):
    t=u.load_asset('/Game/Finish/T_Str_'+name)
    assert t and t.blueprint_get_size_x()==t.blueprint_get_size_y()==2048
    assert t.get_editor_property('compression_settings')==u.TextureCompressionSettings.TC_BC7
    assert not t.get_editor_property('srgb') and not t.get_editor_property('compression_no_alpha')
m=u.load_asset('/Game/Finish/M_Strato')
assert isinstance(m,u.Material) and not m.get_editor_property('tangent_space_normal')
assert lib.has_material_usage(m,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
assert set(map(str,lib.get_texture_parameter_names(m)))=={'Surface'}
assert set(map(str,lib.get_vector_parameter_names(m)))=={'Color','Finish'}
for which in ('BASE_COLOR','METALLIC','SPECULAR','NORMAL','ROUGHNESS'):
    assert lib.get_material_property_input_node(m,getattr(u.MaterialProperty,'MP_'+which)),which
lib.recompile_material(m)
stats=lib.get_statistics(m)
u.log('Strato STATS '+str(stats))
u.log('Strato CHECKED 4 climate textures and 5 connected properties')
