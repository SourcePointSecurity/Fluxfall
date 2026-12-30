"""Highcourt Blender portrait schedule and portable PNG checks.

Use --ready while rendering to check every completed image. By default
all 36 portraits named in HighcourtPortraits.tsv must be present.
"""
from pathlib import Path
import csv,hashlib,struct,sys,zlib
sys.dont_write_bytecode=True
from HighcourtRoster import ART,PROOF,NAMES,DESIGN
TARGET=PROOF/'HighcourtPortraits'
def album():
    with (ART/'HighcourtPortraits.tsv').open('r',encoding='utf-8-sig') as src:
        rows=list(csv.DictReader(src,delimiter='\t'))
    assert len(rows)==36
    for i,row in enumerate(rows):
        frame=int(row['frame'])
        label=f'Highcourt{i:02d}_{frame:03d}_portrait.png'
        assert 1<=frame<=151 and int(row['id'])==i
        assert (row['name'],row['element'])==DESIGN[i][1:3]
        assert row['file']==label
        yield i,frame,TARGET/label
def inspect_png(path):
    raw=path.read_bytes()
    if not raw.startswith(b'\x89PNG\r\n\x1a\n') or len(raw)<200000:return None
    start=8
    packed=[]
    header=False
    while start<len(raw):
        if len(raw)-start<12:return None
        length,tag=struct.unpack_from('>I4s',raw,start)
        end=start+8+length
        if end+4>len(raw):return None
        if zlib.crc32(raw[start+4:end])!=struct.unpack_from('>I',raw,end)[0]:return None
        payload=raw[start+8:end]
        start=end+4
        if tag==b'IHDR':
            if header or len(payload)!=13:return None
            if struct.unpack('>IIBBBBB',payload)!=(1920,1920,8,2,0,0,0):return None
            header=True
        elif tag==b'IDAT':
            if not header:return None
            packed.append(payload)
        elif tag==b'IEND':
            if start!=len(raw) or payload or not packed:return None
            try:
                decoder=zlib.decompressobj()
                stride=1+1920*3
                stream=decoder.decompress(b''.join(packed),stride*1920+1)
            except zlib.error:return None
            if not decoder.eof or decoder.unused_data or len(stream)!=stride*1920:return None
            if max(stream[::stride])>4:return None
            return hashlib.sha256(stream).hexdigest()
    return None
def verify(ready=False):
    paths=list(album())
    digests=set()
    failures=[]
    expected=[]
    n=0
    total=0
    for i,frame,path in paths:
        if ready and not path.exists():continue
        digest=inspect_png(path) if path.is_file() else None
        if not digest or digest in digests:
            failures.append(path.name)
            continue
        n+=1
        total+=path.stat().st_size
        digests.add(digest)
        expected.append(f'{i:02} {NAMES[i]}')
    assert not failures,failures
    if not ready:assert n==len(paths)
    print('Highcourt portfolio',n,'of',len(paths),'distinct 1920 x 1920 PNGs verified,',total,'bytes')
    if ready:print('Verified',', '.join(expected))
if __name__=='__main__':verify('--ready' in sys.argv)
