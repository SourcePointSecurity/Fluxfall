"""Publish copies of Unreal textures without local Interchange paths.

Portable copies were resaved and reopened with UE 5.9. Each manifest entry
binds the local package, public package, and the editor's payload inspection.
The public project already contains the portable files. It builds without
a staging directory. Edited textures with neutral import metadata work too.
"""
import hashlib,json,re
from pathlib import Path

HERE=Path(__file__).resolve().parent
INFO=json.loads((HERE/'TextureDelivery.json').read_text('utf8'))
if len(INFO)!=59:
    raise ValueError('Missing Highwater import records')

def personal(value):
    for pat in (b'Users/',b'Users\\',b'Documents and Settings/',b'/home/'):
        if pat in value or pat.decode().encode('utf-16le') in value:
            return True
    return False

def export_texture(path):
    data=path.read_bytes()
    pair=INFO.get(path.name)
    signature=hashlib.sha256(data).hexdigest()
    if pair and signature==pair[0]:
        public=HERE.parent/'Saved/Release13/Public121/Depot/Content/Finish'/path.name
        if not public.is_file() or public.is_symlink():
            raise ValueError('Missing portable editor export for '+path.name)
        data=public.read_bytes()
        if hashlib.sha256(data).hexdigest()!=pair[1] or not re.fullmatch('[0-9a-f]{40}',pair[2].split()[0]):
            raise ValueError('Texture or pixel receipt changed for '+path.name)
    if personal(data):
        raise ValueError('Remove private import paths in the editor before sharing '+path.name)
    return data
