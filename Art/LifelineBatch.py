"""Author a fresh squad material with the installed clothing weave.
Run as a PythonScript commandlet. Never edits an existing material or texture.
"""
from pathlib import Path
import runpy
import unreal as u

target = '/Game/Finish/M_LifelineWear'
assert not u.EditorAssetLibrary.does_asset_exist(target), 'Refusing to replace an existing squad shader'
runpy.run_path(str(Path(__file__).resolve().with_name('LacquerBake.py')), init_globals={'LifelineWear': True})
asset = u.load_asset(target)
assert isinstance(asset, u.Material)
assert asset.get_editor_property('blend_mode') == u.BlendMode.BLEND_OPAQUE
assert asset.get_editor_property('shading_model') == u.MaterialShadingModel.MSM_DEFAULT_LIT
u.log('LIFELINE WEAR PASS M_LifelineWear')
