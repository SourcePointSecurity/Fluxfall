"""Open every Far Shore rendering asset through the editor, without editing it.

Run from the project root with UnrealEditor-Cmd Flux.uproject -run=pythonscript
-script=Art/CheckFinish.py -EnablePlugins=PythonScriptPlugin -unattended.
This verifies saved graphs and the Python API names available to editor tools.
The game thread still has its own geometry and render-path tests.
"""
from collections import Counter
from pathlib import Path
import unreal as ue

base = Path(__file__).resolve().parents[1] / "Content/Finish"
registry = ue.AssetRegistryHelpers.get_asset_registry()
registry.scan_paths_synchronous(["/Game/Finish"], True)
links = ue.AssetRegistryDependencyOptions()
links.set_editor_property("include_soft_package_references", False)
links.set_editor_property("include_hard_package_references", True)
counts = Counter()
detail = Counter()
four = {"T_Coinsmith", "T_Highcourt", "T_Lacquer", "T_MechPlate", "T_OpWeave", "T_Whitewater"}
textures = set()
materials = {}
required = {"M_Fairwind": "T_Whitewater", "M_Lagoon": "T_Whitewater",
            "M_Spindrift": "T_Whitewater", "M_LifelineWear": "T_Lacquer", "M_Mainsail": "T_Filament"}
for file in sorted(base.glob("*.uasset")):
    name = file.stem
    kind = name.split("_", 1)[0]
    cls = {"M": ue.Material, "T": ue.Texture2D, "TC": ue.TextureCube, "NS": ue.NiagaraSystem}[kind]
    obj = ue.load_asset("/Game/Finish/" + name)
    assert isinstance(obj, cls), (file, cls, obj)
    assert obj.get_path_name() == "/Game/Finish/" + name + "." + name
    counts[kind] += 1
    get = obj.get_editor_property
    if kind == "T":
        data = ue.AssetRegistryHelpers.create_asset_data(obj)
        dims = str(data.get_tag_value("Dimensions")).replace(" ", "")
        size = 4096 if name in four else 2048
        assert dims == f"{size}x{size}" or obj.blueprint_get_size_x() == obj.blueprint_get_size_y() == size, (name, dims)
        detail[size] += 1
        textures.add(name)
    if kind == "TC":
        assert not get("srgb") and get("never_stream") and get("max_texture_size") == 512, name
    if kind == "M":
        number = ue.MaterialEditingLibrary.get_num_material_expressions(obj)
        assert number > 0, name
        materials[name] = number
        if name in required:
            # GetUsedTextures enumerates a *rendered* shader map, which
            # doesn't exist on NullRHI. Inspect hard disk references instead.
            refs = registry.get_dependencies("/Game/Finish/" + name, links)
            used = sorted(str(dep).split("/")[-1] for dep in refs if str(dep).startswith("/Game/Finish/"))
            ue.log(f"Finish bindings {name} {number} nodes {used}")
            assert required[name] in used, (name, required[name], used)
            if name == "M_Spindrift":
                assert get("two_sided") and get("blend_mode") == ue.BlendMode.BLEND_TRANSLUCENT
                assert get("shading_model") == ue.MaterialShadingModel.MSM_UNLIT
            else:
                assert get("blend_mode") == ue.BlendMode.BLEND_OPAQUE
                assert get("shading_model") == ue.MaterialShadingModel.MSM_DEFAULT_LIT

assert set(required) <= set(materials) and four <= textures
assert counts["M"] >= 52 and counts["T"] >= 55 and counts["NS"] >= 20 and counts["TC"] >= 4, counts
ue.log(f"Finish assets materials={len(materials)} nodes={sum(materials.values())} "
       f"2k={detail[2048]} 4k={detail[4096]} probes={counts['TC']} effects={counts['NS']}")
assert ue.FluxField.static_class().get_path_name() == "/Script/Flux.Field"
assert ue.Field.static_class().get_path_name() == "/Script/CoreUObject.Field"
assert issubclass(ue.FluxField, ue.Character)
ue.log("FAR SHORE Finish PASS editor API and rendering assets")
