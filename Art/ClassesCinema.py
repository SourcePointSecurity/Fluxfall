"""Compile the native class viewer for offline browsers.

The source package includes the checked class renderer. Rebuild it only
when its C++ inputs change. Use --zig with the path to Zig 0.14.1.
No WASI host, network, compiler or server is required at playback time.
"""
from __future__ import annotations
import argparse
import hashlib
import os
from pathlib import Path
import re
import shutil
import subprocess
import zlib

ART = Path(__file__).resolve().parent
ROOT = ART.parent
SOURCE = ROOT / "Source/Flux"
BRIDGE = ART / "ClassesCinema.cpp"
CACHE = ART / "ClassesCinema.z"
MAGIC = b"FLC96W1\0"


def inputs():
    """Hash transitively included project files, independent of line endings."""
    seen = {}
    stack = [BRIDGE]
    while stack:
        path = stack.pop()
        if path in seen:
            continue
        text = path.read_text(encoding="utf-8-sig")
        seen[path] = text.encode("utf-8")
        for name in re.findall(r'^\s*#include\s+"(\w+\.(?:inl|h|cpp))"', text, re.M):
            stack.append(SOURCE / name)
    code = hashlib.sha256()
    for path in sorted(seen, key=lambda p: p.relative_to(ROOT).as_posix().lower()):
        code.update(path.relative_to(ROOT).as_posix().encode("ascii") + b"\0")
        code.update(seen[path] + b"\0")
    return code.digest()


def unpack(path=CACHE):
    raw = path.read_bytes()
    if raw[:8] != MAGIC or raw[8:40] != inputs():
        raise ValueError(f"Rebuild {path.name} from current class sources with ClassesCinema.py --zig PATH")
    wasm = zlib.decompress(raw[72:])
    if wasm[:8] != b"\0asm\x01\0\0\0" or hashlib.sha256(wasm).digest() != raw[40:72]:
        raise ValueError(f"Damaged class renderer in {path.name}")
    return wasm


def build(zig, work, target):
    work = work.resolve()
    work.mkdir(parents=True, exist_ok=True)
    env = dict(os.environ, ZIG_GLOBAL_CACHE_DIR=str(work / "global"),
               ZIG_LOCAL_CACHE_DIR=str(work / "local"))
    version = subprocess.check_output([zig, "version"], env=env, text=True).strip()
    if version != "0.14.1":
        raise ValueError(f"Use Zig 0.14.1 for the packaged viewer, got {version}")
    lib = Path(zig).resolve().parent / "lib"
    if not (lib / "libcxx/include").is_dir():
        raise ValueError("Pass the actual zig executable next to the bundled lib directory")
    obj, out = work / "Cinema.o", work / "Cinema.wasm"
    # Use Zig's Clang frontend with its distributed C++ standard headers.
    # Avoid pulling runtime files, services or a dynamic allocator into the page.
    flags = ["-target", "wasm32-wasi", "-std=c++20", "-fno-exceptions", "-fno-rtti",
             "-O3", "-ffunction-sections", "-fdata-sections", "-mbulk-memory",
             "-msimd128", "-mnontrapping-fptoint", "-DNDEBUG", "-nostdinc",
             "-D_LIBCPP_HAS_MUSL_LIBC", "-D_LIBCPP_DISABLE_VISIBILITY_ANNOTATIONS",
             "-D_LIBCPP_HAS_NO_VENDOR_AVAILABILITY_ANNOTATIONS",
             "-D_LIBCXXABI_DISABLE_VISIBILITY_ANNOTATIONS", "-D_LIBCPP_HAS_NO_THREADS",
             "-D_LIBCPP_PSTL_BACKEND_SERIAL", "-D_LIBCPP_ABI_VERSION=1",
             "-D_LIBCPP_ABI_NAMESPACE=__1", "-D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_NONE"]
    for sub in ("libcxx/include", "libcxxabi/include", "include",
                "libc/include/wasm-wasi-musl", "libc/include/generic-musl"):
        flags.extend(["-isystem", lib / sub])
    subprocess.run([zig, "clang", "-c", BRIDGE, "-I", SOURCE, *flags, "-o", obj],
                   env=env, check=True)
    imports = work / "Math.txt"
    imports.write_bytes(b"sinf\ncosf\n")
    subprocess.run([zig, "wasm-ld", obj, "--export=clip_key", "--export=render_frame",
                    "--no-entry", "--strip-all", "--initial-memory=8388608",
                    "--max-memory=8388608", f"--allow-undefined-file={imports}",
                    "-o", out], env=env, check=True)
    wasm = out.read_bytes()
    if not 100_000 <= len(wasm) < 800_000:
        raise ValueError("Unexpected class cinema payload size")
    packed = MAGIC + inputs() + hashlib.sha256(wasm).digest() + zlib.compress(wasm, 9)
    if not target.is_file() or packed != target.read_bytes():
        target.write_bytes(packed)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--zig", default="zig")
    cli.add_argument("--work", type=Path, default=ROOT / "Saved/Release13/ClassPlanner/Wasm")
    cli.add_argument("--out", type=Path, default=CACHE)
    cli.add_argument("--check", action="store_true")
    args = cli.parse_args()
    if not args.check:
        compiler = shutil.which(args.zig)
        if compiler is None:
            cli.error("Supply --zig PATH to Zig 0.14.1 or use --check to verify the cached renderer")
        build(compiler, args.work, args.out)
    viewer = unpack(args.out)
    print("Classes cinema OK", len(viewer), "WebAssembly bytes,", args.out.stat().st_size,
          "packed bytes", hashlib.sha256(viewer).hexdigest())
