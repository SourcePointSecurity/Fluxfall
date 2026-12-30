"""Audit or remove absolute Blender File stamps in PNGs. No image re-encoding.

  python -B Rounds/PortableCredits.py                  # report Art, Content, Previews
  python -B Rounds/PortableCredits.py --check          # exit 1 on any stamped PNG
  python -B Rounds/PortableCredits.py --prepare [PNG file or directory ...]
  python -B Rounds/PortableCredits.py --embedded --check "Start Here.html" Previews

--prepare requires Pillow. Rebuild generated pages afterwards. --embedded reads
contiguous base64 PNG data URIs from HTML or binary files and never edits them.
Input or validation errors exit 2. No output includes the stored local paths.
"""
import argparse
import base64
from collections import Counter
from io import BytesIO
import mmap
import os
from pathlib import Path
import re
import stat
import struct
import sys
import tempfile
import zlib

ROOT = Path(__file__).resolve().parents[1]
SIGNATURE = b'\x89PNG\r\n\x1a\n'
# Blender uses // for *relative* paths. Do not discard those or <untitled>.
ABSOLUTE = re.compile(rb'^(?:[A-Za-z]:[\\/]|\\\\[^\\/]+[\\/][^\\/]+|/(?!/)|file://)', re.I)
URI = re.compile(rb'data:image/png(?:;[\w-]+=[^;,\s]+)*;base64,([a-zA-Z0-9+/]*={0,2})', re.I)
CHUNK_NAME = re.compile(rb'[a-zA-Z]{2}[A-Z][a-zA-Z]')

def stamps(data):
    """Check the complete PNG envelope and all CRCs. Return exact deletion spans."""
    def require(ok, message):
        if not ok:
            raise ValueError(message)
    require(data.startswith(SIGNATURE), 'bad PNG signature')
    pos, parts, hits = len(SIGNATURE), [], []
    raw = memoryview(data)
    while pos < len(raw):
        require(len(raw)-pos >= 12, 'truncated chunk')
        length, kind = struct.unpack_from('>I4s', raw, pos)
        stop = pos + 8 + length
        require(length < 2**31 and stop + 4 <= len(raw), 'invalid chunk length')
        require(CHUNK_NAME.fullmatch(kind), 'invalid chunk type')
        require(zlib.crc32(raw[pos+4:stop]) == struct.unpack_from('>I', raw, stop)[0],
                f'{kind!r} CRC mismatch at byte {pos}')
        require(parts or kind == b'IHDR', 'missing header')
        if kind == b'IHDR':
            require(not parts and length == 13, 'invalid header')
            w,h,depth,color,compression,filtering,interlace = struct.unpack_from('>IIBBBBB', raw, pos+8)
            depths = {0:(1,2,4,8,16),2:(8,16),3:(1,2,4,8),4:(8,16),6:(8,16)}
            require(0 < w < 2**31 and 0 < h < 2**31 and depth in depths.get(color,()) and
                    compression == filtering == 0 and interlace <= 1, 'invalid image parameters')
        elif kind == b'PLTE':
            require(b'PLTE' not in parts and b'IDAT' not in parts and color not in (0,4)
                    and 0 < length <= 768 and length % 3 == 0 and
                    (color != 3 or length//3 <= 2**depth), 'bad palette')
        elif kind == b'IDAT':
            require(parts[-1] == kind or kind not in parts, 'non-contiguous image data')
            require(color != 3 or b'PLTE' in parts, 'indexed PNG missing palette')
        elif kind == b'IEND':
            require(not length and stop+4 == len(raw) and b'IDAT' in parts, 'bad end or missing image data')
            return hits
        elif kind == b'tEXt' and data.startswith(b'File\0', pos+8, stop):
            if ABSOLUTE.match(raw[pos+13:stop]):
                hits.append((pos, stop+4))
        elif kind[0] < 97:
            raise ValueError(f'unrecognized critical chunk {kind!r}')
        parts.append(kind)
        pos = stop+4
    raise ValueError('missing IEND')

def verify_pixels(before, after):
    from PIL import Image
    with Image.open(BytesIO(before), formats=['PNG']) as a, Image.open(BytesIO(after), formats=['PNG']) as b:
        if a.n_frames != b.n_frames:
            raise ValueError('frame count changed')
        for frame in range(a.n_frames):
            a.seek(frame)
            b.seek(frame)
            a.load()
            b.load()
            if a.size != b.size or a.mode != b.mode or a.tobytes() != b.tobytes():
                raise ValueError(f'pixel comparison failed for frame {frame}')

def prepare(path, original, spans):
    # Copy every original byte outside the matching chunks, including all IDAT
    # streams, their original CRCs, color profiles and unrelated text.
    view = memoryview(original)
    spans = [(0,0), *spans, (len(original),len(original))]
    cleaned = b''.join(view[left[1]:right[0]] for left,right in zip(spans,spans[1:]))
    mode = path.lstat().st_mode
    if not stat.S_ISREG(mode):
        raise ValueError('refusing to replace a link or special file')
    if not mode & stat.S_IWUSR:
        raise PermissionError('source is read-only')
    stream = tempfile.NamedTemporaryFile(dir=path.parent, prefix='.png-check-', delete=False)
    scratch = Path(stream.name)
    try:
        with stream:
            stream.write(cleaned)
            stream.flush()
            os.fsync(stream.fileno())
        staged = scratch.read_bytes()
        if staged != cleaned or stamps(staged):
            raise ValueError('staged PNG has unexpected bytes or remaining stamps')
        verify_pixels(original, staged)
        if path.is_symlink() or path.read_bytes() != original:
            raise ValueError('source changed during verification')
        os.chmod(scratch, stat.S_IMODE(mode))
        os.replace(scratch, path)
    finally:
        scratch.unlink(missing_ok=True)

def inputs(roots, embedded):
    extensions = ('.html','.htm','.css','.js','.json','.svg','.bin') if embedded else ('.png',)
    for root in roots:
        if root.is_dir():
            for p in root.rglob('*'):
                if p.suffix.lower() in extensions and p.is_file():
                    yield p
        elif not root.is_file():
            raise ValueError(f'input not found: {root}')
        elif root.suffix.lower() in extensions or (embedded and root.suffix.lower() not in ('.blend','.uasset')):
            yield root
        else:
            raise ValueError(f'unsupported input: {root}')

def embedded_pngs(path):
    with path.open('rb') as stream:
        if not os.fstat(stream.fileno()).st_size:
            return
        with mmap.mmap(stream.fileno(), 0, access=mmap.ACCESS_READ) as source:
            for hit in URI.finditer(source):
                yield hit.start(), base64.b64decode(hit[1], validate=True)

def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('paths', nargs='*', type=Path)
    action = parser.add_mutually_exclusive_group()
    action.add_argument('--prepare', action='store_true', help='atomically replace each verified PNG with its cleaned copy')
    action.add_argument('--check', action='store_true', help='fail if path stamps are present')
    parser.add_argument('--embedded', action='store_true', help='read only PNG data URIs in the specified files or page directories')
    parser.add_argument('--verbose', action='store_true', help='list affected filenames and embedded offsets')
    args = parser.parse_args()
    if args.prepare and args.embedded:
        parser.error('embedded files are read-only. Prepare PNGs and regenerate the containing pages.')
    if args.prepare:
        try:
            import PIL.Image
        except ImportError:
            parser.error('--prepare needs Pillow for pixel verification')
    defaults = ('Start Here.html','Previews') if args.embedded else ('Art','Content','Previews')
    paths = args.paths or [ROOT / name for name in defaults]
    counts = Counter()
    checked = affected = removed = errors = scanned = 0
    try:
        selected = sorted(set(inputs(paths,args.embedded)))
    except (OSError,ValueError) as exc:
        print(exc, file=sys.stderr)
        return 2
    if not selected:
        parser.error('no matching files')
    for path in selected:
        display = path.absolute()
        if display.is_relative_to(ROOT):
            display = display.relative_to(ROOT)
        try:
            records = embedded_pngs(path) if args.embedded else [(0,path.read_bytes())]
            scanned += 1
            for offset, raw in records:
                checked += 1
                hits = stamps(raw)
                if not hits:
                    continue
                affected += 1
                label = display if args.embedded else display.parts[0]
                counts[label] += len(hits)
                if args.verbose:
                    print(display, f'byte {offset}' if args.embedded else '', f'stamps={len(hits)}')
                if args.prepare:
                    prepare(path, raw, hits)
                    removed += len(hits)
        except Exception as exc:
            errors += 1
            print(f'{display}: {exc}', file=sys.stderr)
    for label,n in counts.items():
        print(f'{label}: {n} path stamps')
    print(f'files={scanned} pngs={checked} affected={affected} stamps={sum(counts.values())} '
          f'removed={removed} errors={errors}')
    if errors:
        return 2
    return 1 if args.check and affected else 0

if __name__ == '__main__':
    sys.exit(main())
