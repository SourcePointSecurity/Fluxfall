"""Run in an isolated Unreal material study after python -B Art/Boreal.py --write.
Use one 512 px cube per climate from a 4096 by 2048 RGBE panorama.
"""
from pathlib import Path
import unreal as u

home=Path(__file__).resolve().parents[1]/'Saved'/'Boreal'/'Radiance'
eal=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
for name in ('TC_Meridian','TC_Smelter','TC_Firn','TC_Cobalt'):
    source=home/(name+'.hdr')
    target='/Game/Finish/'+name
    assert source.stat().st_size>500000 and not eal.does_asset_exist(target)
    with source.open("rb") as src:
        assert b"-Y 2048 +X 4096" in src.read(100)
    task=u.AssetImportTask()
    for key,val in (('filename',str(source)),('destination_path','/Game/Finish'),('automated',True),
                    ('replace_existing',False),('save',False)):
        task.set_editor_property(key,val)
    tools.import_asset_tasks([task])
    tex=u.load_asset(target)
    assert isinstance(tex,u.TextureCube),(target,tex)
    tex.set_editor_property('srgb',False)
    tex.set_editor_property('never_stream',True)
    tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_HDR)
    tex.set_editor_property('max_texture_size',512)
    assert eal.save_loaded_asset(tex,False)
    assert tex.get_editor_property('never_stream') and not tex.get_editor_property('srgb')
    assert int(tex.get_editor_property('max_texture_size'))==512
    u.log('BOREAL READY '+name)
u.log('BOREAL READY 4')
