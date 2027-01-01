"""Offline validation of the six actual Lifeline rigs and their wardrobe data."""
from __future__ import annotations

import argparse
from functools import lru_cache
from pathlib import Path
import math
import re
import struct

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "Source" / "Flux"
MODELS = ROOT / "Content" / "Models"
PILOTS = (SOURCE / "OperatorModels.inl").read_text(encoding="utf-8")
FURNACE = (SOURCE / "FurnaceMotion.inl").read_text(encoding="utf-8")
RULES = (SOURCE / "LifelineRules.h").read_text(encoding="utf-8")


def names(line):
    return re.findall(r'TEXT\("([^"]+)"\)', line)[:18]


def key(value):
    return [int(n) for n in re.search(value + r"\[\]=\{([0-9,]+)\}", RULES)[1].split(",")]


def color_error(channel):
    x = channel / 255.0
    linear = x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4
    # Even the half-precision UV path must round back to the original sRGB byte.
    half = struct.unpack("<e", struct.pack("<e", linear))[0]
    srgb = 12.92 * half if half <= .0031308 else 1.055 * half ** (1 / 2.4) - .055
    assert round(srgb * 255) == channel
    return abs(half - linear)


@lru_cache(None)
def mesh(name, lamps):
    seen = set()
    lit = count = 0
    with (MODELS / (name + ".tri")).open("rb") as rows:
        for line in rows:
            if not line.strip():
                continue
            r, g, b, vertices = line.split(maxsplit=3)
            r, g, b = int(r), int(g), int(b)
            code = (r << 16) | (g << 8) | b
            seen.add(code)
            lit += code in lamps
            x, y, z, a, b, c, d, e, f = map(float, vertices.split())
            u, v, w = a - x, b - y, c - z
            i, j, k = d - x, e - y, f - z
            normal = (j * w - k * v, k * u - i * w, i * v - j * u)
            square = sum(q * q for q in normal)
            assert math.isfinite(square) and square >= 1.e-8, (name, count)
            count += 1
    assert seen and count
    return count, len(seen), lit


def compare(first, second):
    """Measure aligned frames from two otherwise identical rendered trials."""
    from PIL import Image
    import numpy as np

    if first.resolve() == second.resolve():
        raise ValueError("Supply separate batched and classic capture folders")
    for index in range(1, 9):
        label = f"Lifeline-{index:02}-*.png"
        images = []
        for folder in (first, second):
            found = list(folder.glob(label))
            if len(found) != 1:
                raise ValueError(f"Expected one {label} in {folder}")
            with Image.open(found[0]) as frame:
                images.append(np.asarray(frame.convert("RGB"), dtype=np.int16))
        if images[0].shape != images[1].shape:
            raise ValueError(f"Different sizes in capture {index}")
        delta = np.abs(images[0] - images[1])
        mean, changed = delta.mean(), (delta.max(axis=2) > 12).mean() * 100
        print(f"frame={index:02} mean_RGB_delta={mean:.5f} delta_gt_12={changed:.4f}%")
        if mean > .1 or changed > .2:
            raise ValueError(f"Inspect rig colors, timing and layout in capture {index}")
    print("Lifeline armor comparison PASS frames=8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compare", nargs=2, type=Path, metavar=("BATCHED", "CLASSIC"),
                        help="Compare the first eight shared screenshots from two synchronized runs")
    args = parser.parse_args()
    roster = [names(line) for line in PILOTS.splitlines() if '{TEXT("deck_' in line]
    signals = [int(v, 16) for v in re.findall(r"0x[\da-f]+", PILOTS.split("Signals[]={", 1)[1].split("};", 1)[0])]
    cairn = names(next(line for line in FURNACE.splitlines() if "FoundryMesh1[] =" in line))
    stock, reserve = key("Main"), key("Reserve")
    assert len(stock) == len(reserve) == 3 and len(set(stock + reserve)) == 6
    guns = ("kestrel_preview", "reed_preview", "chased_sniper_preview")
    assert "Role==0?0:Role==1?2:5" in RULES, "Update equipped weapon meshes to match squad roles"
    results = {}
    for role, hero in enumerate(stock + reserve):
        lamps = (0x96ffe0,) if hero == 17 else (0xfff3ce, signals[hero - 22])
        body = cairn if hero == 17 else roster[hero - 22]
        assert len(body) == len(set(body)) == 18
        parts = [mesh(path, lamps) for path in body] + [mesh(guns[role % 3], ())]
        lit = sum(row[2] for i, row in enumerate(parts) if i not in (1, 18))
        before = sum(row[1] for row in parts)
        after = parts[1][1] + parts[18][1] + 17
        faces = sum(row[0] for row in parts)
        assert lit > 0 and after < .35 * before, (hero, before, after, lit)
        results[hero] = (faces, lit, before, after)
    for player in [0] + stock:
        active = [reserve[i] if hero == player else hero for i, hero in enumerate(stock)]
        faces, lit, before, after = (sum(col) for col in zip(*(results[hero] for hero in active)))
        assert after <= 145 and before > 410 and faces > 70000
        print(f"player={player:02d} allies={active} triangles={faces} light_faces={lit} sections={before}->{after}")
    error = max(color_error(code) for code in range(256))
    print(f"Lifeline armor PASS rigs=6 parts={mesh.cache_info().currsize} worst_linear_error={error:.8f}")
    if args.compare:
        compare(*args.compare)


if __name__ == "__main__":
    main()
