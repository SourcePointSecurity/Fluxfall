"""Build the portable minimap exercise from its controls, projection model and real UE frames."""
import argparse
import base64
import json
import os
from pathlib import Path
import struct
import tempfile

ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'Rounds'
OUTPUT=ROOT/'Previews'/'Bearings.html'
ART=('ScopeNorth130.png','ScopeEast130.png','ScopeFixedEast130.png')

def compile_page():
    template=(SRC/'Bearings.html.in').read_text(encoding='utf8')
    images=[]
    for name in ART:
        data=(ROOT/'Previews'/name).read_bytes()
        if len(data)<24 or data[:8]!=b'\x89PNG\r\n\x1a\n' or data[12:16]!=b'IHDR':
            raise ValueError('Missing native image '+name)
        # The enlarged view locates the map in the original 16:9 frame.
        width,height=struct.unpack('>II',data[16:24])
        if width<1280 or width*9!=height*16:
            raise ValueError('Expected a native 16:9 map capture '+name)
        images.append('data:image/png;base64,'+base64.b64encode(data).decode('ascii'))
    for tag,contents in [
        ('MODEL',(SRC/'BearingsModel.js').read_text(encoding='utf8')),
        ('PAD',(SRC/'BearingsPad.js').read_text(encoding='utf8')),
        ('PHOTOS',json.dumps(images,separators=(',',':'))),
    ]:
        key='/*__'+tag+'__*/'
        if template.count(key)!=1 or not contents.strip() or '</script' in contents.lower() or '\0' in contents:
            raise ValueError('Invalid include '+tag)
        template=template.replace(key,contents)
    return template

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check',action='store_true',help='Fail on missing or stale output')
    args=parser.parse_args()
    page=compile_page().encode('utf8')
    if args.check:
        if not OUTPUT.is_file() or OUTPUT.read_bytes()!=page:
            raise ValueError('Refresh the minimap exercise before packaging')
    else:
        part=None
        try:
            with tempfile.NamedTemporaryFile(dir=OUTPUT.parent,prefix='Bearings-',suffix='.tmp',delete=False) as f:
                part=Path(f.name)
                f.write(page)
                f.flush()
                os.fsync(f.fileno())
            os.replace(part,OUTPUT)
        finally:
            if part:part.unlink(missing_ok=True)
    print('PASS',OUTPUT.name,len(page),'bytes with',len(ART),'native screenshots')

if __name__=='__main__':main()
