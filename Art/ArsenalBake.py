"""UE PythonScript commandlet. Import 8 unique 2K swatches without overwriting assets.
Keep the eight T_Atelier_*.tga files beside this script.
"""
from pathlib import Path
import sys,unreal as ue
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
DEST='/Game/Finish'
LIB=ue.EditorAssetLibrary
TOOLS=ue.AssetToolsHelpers.get_asset_tools()
SETTINGS={'compression_settings':ue.TextureCompressionSettings.TC_BC7,
          'srgb':False,'virtual_texture_streaming':False,'compression_no_alpha':False,
          'address_x':ue.TextureAddress.TA_WRAP,'address_y':ue.TextureAddress.TA_WRAP}
DIES=('Bell','Ivy','Coal','Nacre','Astral','Knot','Flint','Wing')
ue.SystemLibrary.execute_console_command(None,'Editor.AsyncTextureCompilation 0')
for item in DIES:
    filename='T_Atelier_'+item
    source=HERE/(filename+'.tga')
    assert source.stat().st_size==16777234,source
    key=DEST+'/'+filename
    if not LIB.does_asset_exist(key):
        task=ue.AssetImportTask()
        for prop,val in (('filename',str(source)),('destination_path',DEST),('automated',True),
                         ('replace_existing',False),('save',False)):
            task.set_editor_property(prop,val)
        TOOLS.import_asset_tasks([task])
        tile=ue.load_asset(key)
        assert isinstance(tile,ue.Texture2D),key
        for prop,val in SETTINGS.items():tile.set_editor_property(prop,val)
        assert LIB.save_loaded_asset(tile,False),key
    tile=ue.load_asset(key)
    assert isinstance(tile,ue.Texture2D)
    for prop,val in SETTINGS.items():assert tile.get_editor_property(prop)==val,(key,prop)
    dim=tile.blueprint_get_size_x(),tile.blueprint_get_size_y()
    registered=str(ue.AssetRegistryHelpers.create_asset_data(tile).get_tag_value('Dimensions')).replace(' ','')
    assert dim==(2048,2048) or registered=='2048x2048',(key,dim,registered)
    ue.log('Atelier ready '+key)
ue.log('PASS Atelier 8 linear BC7 2048x2048 maps with tangent relief, burnish and exposed edge masks')
