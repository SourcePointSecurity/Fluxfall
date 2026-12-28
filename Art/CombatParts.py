"""Pack the small Folded Court, Vanguard, Maelstrom, Witness and Aether
meshes for one bounded read. Run after exporting any of those meshes.
Use --verify to compare every byte with source without writing anything.

FFGCOM01 has a 16-byte header, sorted zero-padded ASCII keys, absolute
offset/size pairs, then concatenated original .tri bytes. All integers
are little-endian uint32. A new set of keys needs a format review and
matching changes in Source/Flux/CombatParts.cpp.
"""
import argparse
from pathlib import Path
import re
import struct
import zlib


ROOT = Path(__file__).resolve().parents[1] / "Content" / "Models"
PREFIXES = ("fold_", "guild_", "mael_", "witness_", "aegisguard_")
COUNT, KEY, KEYS_CRC = 312, 48, 0x5741AB45
HEADER = struct.Struct("<8sII")
SPAN = struct.Struct("<II")
MAX_FILE, MAX_PART = 12 << 20, 1 << 20


def checked_read(path, limit):
    with path.open("rb") as stream:
        data = stream.read(limit + 1)
    if not data or len(data) > limit:
        raise ValueError(f"{path.name} empty or over {limit} bytes")
    return data


def encode(root):
    paths = sorted((p for p in root.glob("*.tri") if p.stem.startswith(PREFIXES)),
                   key=lambda p: p.stem)
    names = bytearray()
    for path in paths:
        if not re.fullmatch(r"[a-z0-9_]+", path.stem) or len(path.stem) >= KEY:
            raise ValueError(f"Invalid model key {path.stem!r}")
        names.extend(path.stem.encode("ascii").ljust(KEY, b"\0"))
    if len(paths) != COUNT or zlib.crc32(names) != KEYS_CRC:
        raise ValueError(f"Expected the {COUNT} approved keys, got {len(paths)} "
                         f"with name CRC {zlib.crc32(names):08x}")
    first = HEADER.size + COUNT * (KEY + SPAN.size)
    data = bytearray(first)
    data[HEADER.size:HEADER.size + len(names)] = names
    for i, path in enumerate(paths):
        part = checked_read(path, MAX_PART)
        if len(data) + len(part) > MAX_FILE:
            raise ValueError("CombatParts.ffg would exceed 12 MiB")
        SPAN.pack_into(data, HEADER.size + len(names) + i * SPAN.size, len(data), len(part))
        data.extend(part)
    crc = zlib.crc32(memoryview(data)[HEADER.size:])
    HEADER.pack_into(data, 0, b"FFGCOM01", COUNT, crc)
    return data


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--verify", action="store_true", help="check without writing")
    args = parser.parse_args()
    destination = ROOT / "CombatParts.ffg"
    try:
        expected = encode(ROOT)
        if not args.verify:
            temporary = destination.with_suffix(".ffg.tmp")
            try:
                temporary.write_bytes(expected)
                temporary.replace(destination)
            finally:
                temporary.unlink(missing_ok=True)
        if checked_read(destination, MAX_FILE) != expected:
            raise ValueError("CombatParts.ffg differs from approved index or .tri bytes. "
                             "Run python Art/CombatParts.py to regenerate.")
    except (OSError, ValueError) as exc:
        parser.error(str(exc))
    print(f"Verified {COUNT} meshes, {len(expected)} bytes, "
          f"index + payload CRC32 {HEADER.unpack_from(expected)[2]:08x}")


if __name__ == "__main__":
    main()
