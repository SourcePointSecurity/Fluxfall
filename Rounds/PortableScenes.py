"""Make an in-memory, relocatable copy of a Fluxfall Blender 5.3 art scene.

This is deliberately specific to the saved 64-bit 5.3 schema in Art. It never
writes to disk. A new format, different DNA or a path in an unrecognized
field requires review. Git for Windows
already supplies libzstd. On other platforms use the system libzstd.
"""
from functools import lru_cache
from hashlib import sha256
from pathlib import Path
from struct import Struct
import ctypes as ct
import ctypes.util
import os
import re


_HEADER = b'BLENDER17-01v0503'
_BLOCK = Struct('<4sIQQII')   # Blender 17 BHead, little endian, 64-bit
_DNA = '2efec01e546c78b40e05a8bf8ae36c68eadc48d24e1891936c0ad7edfb92235a'
_ENTRY = Struct('<II')
_FOOTER = Struct('<IBI')
_USER = re.compile(br':[\\/]+users[\\/]+', re.I)
_HOME = re.compile(br'[a-z]:[\\/]+users[\\/]+', re.I)
# Exact offsets and extents from this SDNA. These are fixed-width fields,
# not file references to textures, libraries, linked data or source meshes.
_FIELDS = {
    (b'DATA', 854, 2280): (96, 1282),          # FileSelectParams.dir
    (b'SC\0\0', 772, 7152): (624 + 652, 1024),  # Scene.r + RenderData.pic
}


def _require(condition, detail):
    if not condition:
        raise ValueError('Portable Blender scene: ' + detail)


@lru_cache(maxsize=1)
def _codec():
    if os.name == 'nt':
        dll = Path(os.environ['ProgramFiles']) / 'Git/mingw64/bin/libzstd.dll'
        _require(dll.is_absolute() and dll.is_file(), 'install Git for Windows with libzstd')
        lib = ct.CDLL(str(dll))
    else:
        name = ctypes.util.find_library('zstd')
        _require(bool(name), 'install libzstd')
        lib = ct.CDLL(name)
    buf, size = ct.c_void_p, ct.c_size_t
    for fn, args in (
        (lib.ZSTD_compressBound, [size]),
        (lib.ZSTD_compress, [buf, size, buf, size, ct.c_int]),
        (lib.ZSTD_decompress, [buf, size, buf, size]),
    ):
        fn.argtypes = args
        fn.restype = size
    return lib


def _unpack(frame, size):
    _require(frame.startswith(b'\x28\xb5\x2f\xfd'), 'invalid Zstandard frame')
    dest = ct.create_string_buffer(size)
    written = _codec().ZSTD_decompress(dest, size, frame, len(frame))
    _require(written == size, 'corrupt frame or incorrect decompressed size')
    return dest.raw


def _pack(raw):
    lib = _codec()
    buf = ct.create_string_buffer(lib.ZSTD_compressBound(len(raw)))
    n = lib.ZSTD_compress(buf, len(buf), raw, len(raw), 3)
    _require(0 < n <= len(buf), 'recompression failed')
    frame = buf.raw[:n]
    _require(_unpack(frame, len(raw)) == raw, 'changed frame did not round-trip')
    return frame


def _frames(blob):
    # Blender uses the seekable Zstandard format with no per-frame checksums.
    count, flags, magic = _FOOTER.unpack_from(blob, -_FOOTER.size)
    # HighcourtArt has 256 frames. Keep the seek table bounded and retain
    # the 2 MiB limit below on each decompressed frame (640 MiB total).
    _require(magic == 0x8F92EAB1 and flags == 0 and 1 <= count <= 320,
             'unrecognized seek table')
    table_size = count * _ENTRY.size + _FOOTER.size
    start = len(blob) - table_size
    _require(start >= _ENTRY.size and _ENTRY.unpack_from(blob, start - _ENTRY.size)
             == (0x184D2A5E, table_size), 'bad seek table length or marker')
    cursor = 0
    for packed, plain in _ENTRY.iter_unpack(blob[start:-_FOOTER.size]):
        _require(0 < plain <= 2**21 and 0 < packed <= start - _ENTRY.size - cursor,
                 'invalid frame boundaries')
        yield blob[cursor:cursor + packed], plain
        cursor += packed
    _require(cursor == start - _ENTRY.size, 'unexpected data before seek table')


def _packed_image_paths(raw, pos, end, source):
    """Match the Image and its embedded pixels before relocating either path."""
    # DNA 238 ImagePackedFile.filepath[1024] follows the 32-byte link, view
    # and tile fields. These single-file textures immediately follow the Image.
    name = source.replace(b'\\', b'/').rsplit(b'/', 1)[-1]
    _require(len(source) < 1024 and re.fullmatch(br'T_[A-Za-z0-9_]+\.tga', name),
             'unexpected packed texture name')
    image = pos - _BLOCK.size - 1776
    _require(image >= _BLOCK.size and end + _BLOCK.size <= len(raw), 'truncated packed image')
    code, sdna, _, size, count, _ = _BLOCK.unpack_from(raw, image - _BLOCK.size)
    _require((code, sdna, size, count) == (b'IM\0\0', 242, 1776, 1), 'missing packed image owner')
    # DNA 242 Image.name[1024]. A few scenes were first saved in a staging
    # tree. Both file names must already refer to the same embedded sheet.
    current = raw[image + 416:image + 1440].split(b'\0', 1)[0].replace(b'\\', b'/')
    _require(current in (b'//' + name, b'//../../../../Art/' + name), 'packed texture name mismatch')
    code, sdna, pixels, size, count, _ = _BLOCK.unpack_from(raw, end)
    record = end + _BLOCK.size + size
    _require((code, sdna, count) == (b'DATA', 0, 1) and size > 18 and pixels and
             record + _BLOCK.size + 24 <= len(raw), 'missing packed image bytes')
    code, sdna, handle, length, count, _ = _BLOCK.unpack_from(raw, record)
    # DNA 709 PackedFile holds the byte length and the original data pointer.
    stored, _, data = Struct('<iiQ').unpack_from(raw, record + _BLOCK.size)
    _require((code, sdna, length, count) == (b'DATA', 709, 24, 1) and handle and
             handle == Struct('<Q').unpack_from(raw, pos + 16)[0] and
             stored == size and data == pixels, 'unverified packed texture links')
    path = (b'//' + name).ljust(1024, b'\0')
    return [(image + 416, path), (pos + 32, path)]


def _edits(raw):
    """Validate the whole file before allowing any metadata to change."""
    _require(raw.startswith(_HEADER), 'expected Blender 5.3 file format 17')
    pos = len(_HEADER)
    edits = []
    while pos + _BLOCK.size <= len(raw):
        code, sdna, _, length, count, _ = _BLOCK.unpack_from(raw, pos)
        pos += _BLOCK.size
        end = pos + length
        _require(end <= len(raw), 'truncated data block')
        if code == b'DNA1':
            _require(sha256(raw[pos:end]).hexdigest() == _DNA, 'unrecognized Blender DNA')
            _require(end + _BLOCK.size == len(raw) and raw[end:end + 4] == b'ENDB',
                     'unexpected end marker')
            return edits
        if (code, sdna, length, count) == (b'DATA', 238, 1056, 1):
            source = raw[pos + 32:end].split(b'\0', 1)[0]
            if _HOME.match(source):
                edits.extend(_packed_image_paths(raw, pos, end, source))
        field = _FIELDS.get((code, sdna, length))
        if field and count == 1:
            offset, capacity = field
            begin = pos + offset
            value = raw[begin:begin + capacity].split(b'\0', 1)[0]
            if _HOME.match(value):
                _require(len(value) < capacity, 'unterminated output path')
                replacement = b'//'
                if code == b'SC\0\0':
                    name = value.replace(b'\\', b'/').rsplit(b'/', 1)[-1]
                    _require(re.fullmatch(br'[-_. A-Za-z0-9]+\.png', name),
                             'unrecognized render filename')
                    replacement += b'Renders/' + name
                _require(len(replacement) < capacity, 'output path too long')
                edits.append((begin, replacement.ljust(capacity, b'\0')))
        pos = end
    raise ValueError('Portable Blender scene: missing DNA block')


def portable_scene(path) -> bytes:
    """Return a portable .blend, preserving all geometry, rig and external references."""
    blob = Path(path).read_bytes()
    frames = list(_frames(blob))
    raw = bytearray()
    for frame, size in frames:
        raw.extend(_unpack(frame, size))
    edits = _edits(raw)
    for pos, replacement in edits:
        raw[pos:pos + len(replacement)] = replacement
    _require(not _USER.search(raw), 'unrecognized user path remains in scene')
    if not edits:
        return blob

    # Reuse every untouched compressed frame and the existing footer. Only
    # the compressed sizes in the seek table can change. Block offsets and
    # the decompressed size of each frame remain invariant.
    output = bytearray()
    sizes = bytearray()
    pos = 0
    for frame, size in frames:
        end = pos + size
        if any(i < end and pos < i + len(value) for i, value in edits):
            frame = _pack(bytes(raw[pos:end]))
        output.extend(frame)
        sizes.extend(_ENTRY.pack(len(frame), size))
        pos = end
    output.extend(_ENTRY.pack(0x184D2A5E, len(sizes) + _FOOTER.size))
    output.extend(sizes)
    output.extend(blob[-_FOOTER.size:])
    return bytes(output)
