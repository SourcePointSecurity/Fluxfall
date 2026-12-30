"""Check the portable Fluxfall art sources without saving or rendering scenes.

From the project root, use Blender's background mode with a clean startup.
blender -b --factory-startup -t 1 --disable-autoexec --python-exit-code 1 -P Art/CheckScenes.py
"""
from array import array
from collections import Counter
from math import isfinite
from pathlib import Path
import hashlib
import bpy


def inventory():
    art = Path(__file__).resolve().parent
    root = art.parent
    totals = Counter()
    errors = []
    paths = sorted(art.rglob('*.blend'))
    if not bpy.app.background or bpy.context.preferences.filepaths.use_scripts_auto_execute:
        raise RuntimeError('Run in background with --disable-autoexec')
    if len(paths) < 201:
        raise ValueError('Incomplete set of 1.2.1 source scenes')
    for original in paths:
        filename = original.resolve(strict=True)
        name = filename.relative_to(art).as_posix()
        before = hashlib.sha256(filename.read_bytes()).digest()
        result = bpy.ops.wm.open_mainfile(filepath=str(filename), load_ui=False, use_scripts=False)
        if 'FINISHED' not in result or Path(bpy.data.filepath).resolve() != filename:
            raise RuntimeError('Failed to reopen '+name)
        if not bpy.data.scenes:
            errors.append((name, 'empty scene list'))
        for mesh in bpy.data.meshes:
            xyz = array('f', [0.0]) * (len(mesh.vertices)*3)
            mesh.vertices.foreach_get('co', xyz)
            if not all(map(isfinite, xyz)):
                errors.append((name, 'non-finite coordinates', mesh.name))
            totals['vertices'] += len(mesh.vertices)
            totals['polygons'] += len(mesh.polygons)
        for obj in bpy.data.objects:
            if not all(isfinite(f) for row in obj.matrix_world for f in row):
                errors.append((name, 'invalid placement', obj.name))
            for modifier in obj.modifiers:
                if modifier.type == 'ARMATURE' and modifier.show_render and (
                        modifier.object is None or modifier.object.type != 'ARMATURE'):
                    errors.append((name, 'unbound armature', obj.name))
        for action in bpy.data.actions:
            first, last = action.frame_range
            if not isfinite(first+last) or last < first:
                errors.append((name, 'invalid action range', action.name))
        for image in bpy.data.images:
            if image.source in ('GENERATED', 'VIEWER'):
                continue
            if image.packed_files:
                totals['packed_images'] += 1
                if Path(bpy.path.abspath(image.filepath)).stem.startswith("T_") and image.source=="FILE":
                    x,y=tuple(image.size)
                    if min(x,y)<2048:
                        errors.append((name, 'small packed surface',image.name,x,y))
                    if (art/Path(bpy.path.abspath(image.filepath)).name).is_file():
                        if image.packed_file.data!=(art/Path(bpy.path.abspath(image.filepath)).name).read_bytes():
                            errors.append((name, 'stale packed texture',image.name))
                        totals['matched_textures']+=1
                continue
            # A file present on the artist's machine may still be unusable
            # in an extracted source archive. Require a relative reference.
            path = image.filepath
            if not path.startswith('//'):
                errors.append((name, 'non-portable image', image.name))
                continue
            target = Path(bpy.path.abspath(path, library=image.library)).resolve()
            if not target.is_relative_to(root) or not target.is_file() or not target.stat().st_size:
                errors.append((name, 'unresolved image', image.name))
            else:
                totals['relative_images'] += 1
        for dep in bpy.data.libraries:
            if not dep.filepath.startswith('//'):
                errors.append((name, 'non-portable library', dep.name))
                continue
            target = Path(bpy.path.abspath(dep.filepath)).resolve()
            if not target.is_relative_to(root) or not target.is_file():
                errors.append((name, 'unresolved library', dep.name))
        if hashlib.sha256(filename.read_bytes()).digest() != before:
            raise RuntimeError('Scene changed during read-only audit '+name)
        totals.update(files=1, meshes=len(bpy.data.meshes), materials=len(bpy.data.materials),
                      objects=len(bpy.data.objects), actions=len(bpy.data.actions),
                      armatures=len(bpy.data.armatures))
        if totals['files'] % 20 == 0:
            print('Opened', totals['files'], 'of', len(paths), 'issues', len(errors), flush=True)
    for item in errors:
        print('Scene issue', item, flush=True)
    print('Scene inventory', dict(sorted(totals.items())), flush=True)
    if errors:
        raise ValueError(f'{len(errors)} scene issues')
    print('PASS All saved art scenes reopened, checked and left byte-identical.', flush=True)


if __name__ == '__main__':
    inventory()
