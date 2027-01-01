"""Load a portable copy of each cloth scene and compare the packed sheet.
python -B Rounds/CheckWovenScene.py --blender "path/to/blender.exe"
The temporary Art directory has no shared image files or user preferences.
"""
from pathlib import Path
import hashlib
import argparse
import subprocess
import sys
import tempfile

ROOT=Path(__file__).resolve().parents[1]
SCENES=('Operators48','Operators60','Keelworks')
WEAVE='7c3f479bbc9ce48750d502e71fd565c2f2cce2fc4bf11f8e5012092bf9a52504'


def inspect(directory):
    import bpy
    for name in SCENES:
        scene=directory/(name+'.blend')
        bpy.ops.wm.open_mainfile(filepath=str(scene),load_ui=False,use_scripts=False)
        assert Path(bpy.data.filepath).resolve()==scene.resolve()
        weave=[im for im in bpy.data.images if im.name.startswith('T_OpWeave') and im.packed_file]
        assert len(weave)==1,(name,len(weave))
        image=weave[0]
        assert list(image.size)==[4096,4096] and len(image.packed_files)==1
        assert hashlib.sha256(image.packed_file.data).hexdigest()==WEAVE
        assert image.filepath=='//T_OpWeave.tga' and image.packed_files[0].filepath=='//T_OpWeave.tga'
        if name!='Operators48':
            ref=image.library_weak_reference
            assert ref and ref.filepath=='//Operators48.blend' and ref.id_name=='IMT_OpWeave.tga'
        assert len(bpy.data.meshes)>0 and len(bpy.data.materials)>0
        print('WOVEN PASS',name,len(bpy.data.meshes),'meshes',len(bpy.data.materials),'materials',len(bpy.data.actions),'actions')


def main():
    from PortableScenes import portable_scene
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--blender',type=Path,required=True)
    args=parser.parse_args()
    with tempfile.TemporaryDirectory(prefix='Fluxfall-Art-') as folder:
        art=Path(folder)/'Art'
        art.mkdir()
        for name in SCENES:
            scene=art/(name+'.blend')
            raw=portable_scene(ROOT/'Art'/scene.name)
            scene.write_bytes(raw)
            assert portable_scene(scene)==raw,'export must be idempotent'
            assert not (art/'T_OpWeave.tga').exists()
        subprocess.run([str(args.blender),'--background','--factory-startup','--disable-autoexec','-t','2',
                        '--python-exit-code','1','--python',str(Path(__file__).resolve()),'--','--inspect',str(art)],
                       check=True,cwd=folder,timeout=240)


if __name__=='__main__':
    if '--inspect' in sys.argv and 'bpy' in sys.modules:
        inspect(Path(sys.argv[-1]))
    else:
        main()
