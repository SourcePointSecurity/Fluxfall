"""Build a vertex-painted Far Shore material over an existing tile.

Executed by the Lagoon, Spindrift, Mainsail and Fairwind commandlets.
The allowlist confines edits to the four derived graphs. No automatic reimports or texture setting changes.
"""
import unreal as ue


def configure(name):
    assert name in {"M_Fairwind", "M_Lagoon", "M_Spindrift", "M_Mainsail"}
    library = ue.EditorAssetLibrary
    graph = ue.MaterialEditingLibrary
    path = "/Game/Finish"
    fabric = name == "M_Mainsail"
    side = 2048 if fabric else 4096
    texture = ue.load_asset(path + ("/T_Filament" if fabric else "/T_Whitewater"))
    assert isinstance(texture, ue.Texture2D)
    assert not texture.get_editor_property("srgb")
    assert texture.get_editor_property("compression_settings") == ue.TextureCompressionSettings.TC_BC7
    dims = str(ue.AssetRegistryHelpers.create_asset_data(texture).get_tag_value("Dimensions")).replace(" ", "")
    assert dims == f"{side}x{side}" or texture.blueprint_get_size_x() == texture.blueprint_get_size_y() == side

    # Rebuild only our graph. Preserve references when the uasset already exists.
    if library.does_asset_exist(path + "/" + name):
        sea = ue.load_asset(path + "/" + name)
        assert isinstance(sea, ue.Material)
        graph.delete_all_material_expressions(sea)
    else:
        tools = ue.AssetToolsHelpers.get_asset_tools()
        sea = tools.create_asset(name, path, ue.Material, ue.MaterialFactoryNew())
    assert sea
    sea.set_editor_property("two_sided", name == "M_Lagoon")
    sea.set_editor_property("blend_mode", ue.BlendMode.BLEND_OPAQUE)
    sea.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_DEFAULT_LIT)


    def make(kind, x, y, **props):
        node = graph.create_material_expression(sea, kind, x, y)
        assert node
        for key, value in props.items():
            node.set_editor_property(key, value)
        return node


    def wire(source, target, pin):
        if isinstance(source, tuple):
            node, output = source
        else:
            node, output = source, ""
        assert graph.connect_material_expressions(node, output, target, pin), (pin, output)


    def shade(target, title, inputs, code, y, scalar=False):
        pins = []
        for label in inputs:
            pin = ue.CustomInput()
            pin.set_editor_property("input_name", label)
            pins.append(pin)
        typ = ue.CustomMaterialOutputType
        node = make(ue.MaterialExpressionCustom, -694, y, description=title, code=code, inputs=pins,
                    output_type=typ.CMOT_FLOAT1 if scalar else typ.CMOT_FLOAT3)
        for label, source in inputs.items():
            wire(source, node, label)
        assert graph.connect_material_property(node, "", target)

    return sea, texture, make, wire, shade
