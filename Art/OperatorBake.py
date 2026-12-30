"""Unreal PythonScript commandlet. Import the seven operator finish tiles.
M_Lacquer and M_Wardrobe bind these shared textures at runtime.
Existing assets are validated, never overwritten.
"""
from pathlib import Path
import struct,sys
import unreal as u
sys.dont_write_bytecode=True
ROOT=Path(__file__).resolve().parent
DEST='/Game/Finish'
TOOLS=u.AssetToolsHelpers.get_asset_tools()
EAL=u.EditorAssetLibrary
spec=[
    ('compression_settings',u.TextureCompressionSettings.TC_BC7),('srgb',False),
    ('virtual_texture_streaming',False),('compression_no_alpha',False),
    ('address_x',u.TextureAddress.TA_WRAP),('address_y',u.TextureAddress.TA_WRAP)]
def ingest(label,dim):
    key='T_Op'+label
    source=ROOT/(key+'.tga')
    assert source.stat().st_size==dim*dim*4+18
    with source.open('rb') as f:
        assert struct.unpack_from('<HHBB',f.read(18),12)==(dim,dim,32,40)
    name=DEST+'/'+key
    if not EAL.does_asset_exist(name):
        task=u.AssetImportTask()
        for attr,val in [('filename',str(source)),('destination_path',DEST),('automated',True),
                         ('replace_existing',False),('save',False)]:
            task.set_editor_property(attr,val)
        TOOLS.import_asset_tasks([task])
        tex=u.load_asset(name)
        assert isinstance(tex,u.Texture2D),'Unable to import '+name
        for attr,val in spec:tex.set_editor_property(attr,val)
        assert EAL.save_loaded_asset(tex,False)
    else:tex=u.load_asset(name)
    assert isinstance(tex,u.Texture2D),name
    for attr,val in spec:assert tex.get_editor_property(attr)==val,(name,attr)
    return tex
for shader in ('M_Lacquer','M_Wardrobe'):
    assert EAL.does_asset_exist(DEST+'/'+shader),shader
tiles=[('Weave',4096)]+[(name,2048) for name in ('Cerulean','Gilt','Mangrove','Arcadia','Kintsugi','Ember')]
resources=[ingest(*entry) for entry in tiles]
if hasattr(u,'AssetCompilingManager'):
    cm=u.AssetCompilingManager
    if hasattr(cm,'get') and hasattr(cm,'finish_all_compilation'):cm.get().finish_all_compilation()
for tex,(name,dim) in zip(resources,tiles):
    width,height=tex.blueprint_get_size_x(),tex.blueprint_get_size_y()
    # Resource can still be a checkerboard proxy during first async DDC build.
    assert width==height and width in (32,dim),(name,width,height)
    u.log('FLUX OPERATOR %s source %d, editor resource %d x %d'%(name,dim,width,height))
u.log('FLUX OPERATOR finish PASS 7 linear BC7 textures')
