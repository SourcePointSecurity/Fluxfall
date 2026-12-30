"""Read-only Skystep visual regression, using the UE -FluxSkystep -FluxShots trial.

    python -B Art/SkystepSigns.py PATH/TO/Saved/Screenshots

Requires Pillow, NumPy and 15 native 1280x720 RGB or RGBA PNGs. The trial
cycles through routes in seed order. This check locates double chevrons on
the first map and identifies selections from the rendered cargo labels.
It measures geometry, color, stroke coverage and local contrast.
"""
import argparse
from collections import Counter
from pathlib import Path
import sys

import numpy as np
from PIL import Image


DEFAULT = Path(__file__).resolve().parents[1] / "Saved/Release13/High54SkyUser/Saved/Screenshots"
# Expected display colors, with a small tolerance for UE's framebuffer conversion.
HUES = {"ALLOY": (255, 211, 115), "GUN": (126, 255, 239), "TOME": (232, 199, 255)}
INK, PAPER, GLOW = (8, 23, 39), (240, 250, 255), (104, 248, 246)
CENTER = np.array([274, 274])  # player is at the world origin for every chart
CARDINALS = np.array([[0, 1], [0, -1], [1, 0], [-1, 0]])


def require(ok, message):
    if not ok:
        raise ValueError(message)


def read(folder, stage, phase):
    file = folder / f"Skystep{stage}_{phase}.png"
    with Image.open(file) as im:
        require(im.format == "PNG" and im.mode in ("RGB", "RGBA") and im.size == (1280, 720),
                f"{file.name}: expected native 1280x720 RGB(A) PNG, found {im.format} {im.mode} {im.size}")
        pixels = np.asarray(im, dtype=np.int16)
        require(im.mode == "RGB" or np.all(pixels[:, :, 3] == 255), f"{file.name}: transparent frame")
        pixels.flags.writeable = False
        return pixels[:, :, :3]


def near(rgb, target, tolerance=9):
    return np.max(np.abs(rgb - target), axis=-1) <= tolerance


def linear(rgb):
    v = np.asarray(rgb) / 255.
    return np.where(v <= .04045, v / 12.92, ((v + .055) / 1.055)**2.4)


def luminance(rgb):
    return linear(rgb) @ np.array([.2126, .7152, .0722])


def contrast(strokes, background):
    # A conservative foreground/background percentile pair ignores a few edge pixels.
    return (np.percentile(luminance(strokes), 10) + .05) / (np.percentile(luminance(background), 75) + .05)


def components(mask, gap):
    """Sparse 8-neighbor flood, allowing a small break between strokes."""
    require(np.count_nonzero(mask) < 3500, "map flooded with marker-colored pixels")
    todo = set(zip(*np.nonzero(mask)[::-1]))
    offsets = [(i, j) for i in range(-gap, gap+1) for j in range(-gap, gap+1)]
    while todo:
        group = [todo.pop()]
        for x, y in group:
            for i, j in offsets:
                pt = x+i, y+j
                if pt in todo:
                    todo.remove(pt)
                    group.append(pt)
        yield np.array(group)


def outline_of(pixels):
    """Index the one-pixel outer boundary in the original, unsampled image."""
    outline = {tuple(p + delta) for p in pixels for delta in CARDINALS} - set(map(tuple, pixels))
    return tuple(np.array(list(outline)).T[::-1])


def find_sign(chart, name):
    # The strongbox shares the alloy color. Require two 10x4 sawteeth, six
    # pixels apart, both facing the same way, and all four wings visible.
    found = []
    for pixels in components(near(chart, HUES[name]), 2):
        if not 72 <= len(pixels) <= 111 or np.any(abs(np.ptp(pixels, axis=0) - 11) > 2):
            continue
        middle = (pixels.max(0) + pixels.min(0) + 1) / 2
        xy = pixels + .5 - middle
        for axis in CARDINALS:
            side = xy @ axis[::-1]
            ridge = xy @ axis + .8 * abs(side)
            error = np.abs(ridge[:, None] - [5, -1]).min(1)
            wings = [(s*side > 1.5) & (t*(ridge-2) > 0) for s in (-1, 1) for t in (-1, 1)]
            if error.mean() < 1.27 and max(error) < 3.2 and min(w.sum() for w in wings) >= 10:
                found.append((middle, axis, pixels))
    require(len(found) == 1, f"{name}: expected one complete double chevron, found {len(found)}")
    middle, axis, pixels = found[0]
    require(np.all((pixels > 0) & (pixels < len(chart)-1)), f"{name}: clipped at map edge")
    return middle, axis, tuple(pixels.T[::-1]), outline_of(pixels)


def sign_state(chart, pin, sign, name, state):
    middle, _, points, edge = sign
    unpinned, pinned = chart[points], pin[points]
    where = f"{name} {state} at {tuple(map(int, middle + (586, 86)))}"
    if state == "claimed":
        for sample in (unpinned, pinned):
            require(np.max(luminance(sample)) < .19 and near(sample, INK).mean() < .2,
                    f"{where}: spent sign remains on map")
        return None
    require(near(unpinned, HUES[name]).mean() >= .95, f"{where}: missing or discolored Chart sign")
    factor = .42 if state == "dim" else 1.
    expected = 255 * (1.055 * (linear(HUES[name]) * factor)**(1/2.4) - .055)
    require(near(pinned, expected).mean() >= .95, f"{where}: wrong Pin brightness or hue")
    ratio = np.median(luminance(pinned)) / np.median(luminance(unpinned))
    require(abs(ratio - factor) < .055, f"{where}: luminance ratio {ratio:.2f}, expected {factor:.2f}")
    for view in (chart, pin):
        require(near(view[edge], INK).mean() >= .72, f"{where}: missing dark keyline")
    score = min(contrast(view[points], view[edge]) for view in (chart, pin))
    require(score >= 3, f"{where}: symbol contrast {score:.1f}:1")
    white = near(pin[edge], PAPER).sum()
    require(near(chart[edge], PAPER).sum() < 3 and (white >= 3) == (state == "selected"),
            f"{where}: incorrect white connector")
    return score


def lettering(region, color, label, min_width):
    mask = near(region, color, 32)
    y, x = np.nonzero(mask)
    require(len(x) >= min_width*1.6 and np.ptp(y) >= 7 and np.ptp(x) >= min_width-1,
            f"{label}: missing, too small or wrong color")
    require(len(x) < .52 * (np.ptp(y)+1) * (np.ptp(x)+1), f"{label}: filled or fused text")
    score = contrast(region[mask], region[~mask])
    require(score >= 4.5, f"{label}: text contrast {score:.1f}:1")
    return np.unique(x), score


def digit(pixels, start, expected, field):
    # Only the four single-digit counts occur in this HUD. Examine the eight
    # solid scanlines, omitting the faint antialiasing above and below.
    ink = pixels[7:15, start:start+6]
    require(ink.shape == (8, 6) and ink.any(axis=1).all(), f"{field}: clipped digit")
    if ink[5].sum() >= 5:                 # 4 has a broad raised crossbar
        actual = 4
    elif ink[-1].sum() >= 4:              # 2 descends left, 3 curves right
        actual = 3 if ink[5:7, -2:].sum() >= 2 else 2
    else:
        actual = 1 if ink[1:, -2:].sum() >= 10 else None
    require(actual == expected, f"{field}: expected {expected}, found {actual}")


def header(chart, pin, stage):
    # Independent visible runs for controller action, selection number, prize,
    # step count and distance. The three cargo words have distinct widths.
    legend = np.s_[55:79, 790:950]
    active = 3-stage
    auto, jump_text = lettering(chart[legend], GLOW, "Chart jump legend", 93)
    digit(near(chart[legend], GLOW, 32), auto[-1]-5, active, "Chart jump count")
    _, control = lettering(pin[55:79, 580:735], GLOW, "Pin clear control", 85)
    white = pin[55:79, 980:1125]
    info, detail = lettering(white, PAPER, "Pin steps and distance", 70)
    require(max(np.diff(info)) >= 7, "Pin steps and distance overlap")
    choice = [name for name, color in HUES.items() if near(pin[legend], color).sum() > 155]
    require(len(choice) == 1, "Pin missing a unique colored reward label")
    name = choice[0]
    columns, score = lettering(pin[legend], HUES[name], f"Pin {name}", 96)
    runs = np.split(columns, np.where(np.diff(columns) >= 9)[0]+1)
    expected = {"ALLOY": 38, "GUN": 24, "TOME": 33}[name]
    require(len(runs) == 3 and len(runs[0]) >= 19 and len(runs[1]) >= 9 and
            abs(np.ptp(runs[2])+1-expected) <= 2 and len(runs[2]) >= .7*expected,
            f"Pin {name}: unreadable controls, fraction or cargo word")
    digit(near(pin[legend], HUES[name], 32), runs[1][-1]-5, active, "Pin denominator")
    return name, min(jump_text, control, score, detail), near(white, PAPER, 32), info[0]


def path(chart, pin, sign, name, steps):
    # Predict the launch from the direction of the two rendered teeth, using
    # the tread count independently read from the Jump progress strip.
    middle, axis, _, _ = sign
    length = (335 + 360*(steps-1)) * 548/21000
    launch = middle - axis*(length-5)
    changed = np.max(abs(pin-chart), axis=-1) > 35
    color = near(pin, HUES[name]) & changed
    paper = near(pin, PAPER) & changed
    white = np.argwhere(paper)[:, ::-1] + .5 - launch
    along = white @ axis
    stem = (abs(white @ axis[::-1]) <= 1.6) & (along > 1) & (along < length-7)
    require(stem.sum() >= 1.45*(length-9) and np.ptp(along[stem]) >= length-12,
            f"{name}: incomplete white stem or wrong step count")
    ink = np.argwhere(color)[:, ::-1] + .5 - launch
    bar = ink[abs(ink @ axis) <= 1.6] @ axis[::-1]
    require(len(bar) >= 13 and bar.min() <= -2 and bar.max() >= 2 and np.ptp(bar) >= 9,
            f"{name}: missing launch crossbar")
    distance = np.linalg.norm(launch - CENTER)
    require(1.4*distance <= color.sum() <= 3000, f"{name}: colored route too thin or flooded")
    for other in HUES.keys() - {name}:
        require((near(pin, HUES[other]) & changed).sum() < 8, f"{name}: stray {other} trail")
    route = color | paper
    pixels = np.argwhere(route)[:, ::-1]
    require(np.all((pixels > 0) & (pixels < len(pin)-1)), f"{name}: route clipped")
    outline = pin[outline_of(pixels)]
    require(near(outline, INK).mean() > .75 and contrast(pin[color], outline) >= 3,
            f"{name}: path missing its contrasting outline")
    require(sum(len(group) >= 12 for group in components(route, 1)) >= 3,
            f"{name}: missing separate dashes")

    # Bridge dash gaps and white bends. Allow an 8px supply icon to interrupt
    # the line only where the same icon actually appears on both maps.
    supplies = near(pin, (137, 255, 184)) & ~changed
    def joins(points):
        return all(np.min(np.linalg.norm(points+.5 - end, axis=1)) < 10 for end in (launch, CENTER))
    require(any(joins(g) for g in components(route | supplies, 5)), f"{name}: disconnected path to launch")
    return int(color.sum())


def tread(region, name, width):
    # Check the shaded 3D arrow separately from the solid HUD colors. The
    # active first step is almost white after tone mapping and bloom.
    r, g, b = region.transpose(2, 0, 1)
    mask = {
        "ALLOY": (r > 210) & (g > 156) & (g-b > 75),
        "GUN": (g > 180) & (b > 175) & (g-r > 18) & (b-r > 13),
        "TOME": (b > 190) & (b-g > 14) & (r-g > 8) & (b >= r)
    }[name]
    y, x = np.where(mask)
    require(.045*width**2 < len(x) < .15*width**2, f"{name}: missing {width}px tread arrow")
    # Compensate for the sideways stagger of the second tread. Both wings
    # should rise to the center, not form a flat line or two loose lights.
    side = x - np.median(x)
    residual = y - .30*abs(side)
    wings = [np.median(y[s*side > .32*width]) for s in (-1, 1) if np.any(s*side > .32*width)]
    require(len(wings) == 2 and (abs(side) < .12*width).mean() > .13 and
            min(wings)-np.median(y[abs(side) < .12*width]) >= .06*width and
            np.percentile(abs(residual-np.median(residual)), 90) <= .061*width,
            f"{name}: distorted {width}px tread arrow")
    require(contrast(region[mask], region[~mask]) >= 3, f"{name}: poor tread contrast")
    return np.median(luminance(region[mask]))


def world(folder, stage, name):
    approach = read(folder, stage, "Approach")
    jump = read(folder, stage, "Jump")
    reward = read(folder, stage, "Reward")
    color = HUES[name]
    lettering(approach[234:249, 540:740], color, "Approach title", 125)
    lettering(jump[472:487, 535:745], color, "Jump title", 118)
    lettering(reward[474:490, 490:790], color, "Reward notice", 115)
    require(near(reward[499:504, 511:542], color).mean() < .4, "Reward still showing Jump progress")
    first = tread(approach[465:525, 550:730], name, 160)
    second = tread(approach[336:375, 520:760], name, 78)
    require(first > second * 1.12, f"{name}: active tread does not stand out")
    bars = [jump[499:504, x:x+31] for x in range(511, 623, 37)]
    require(near(bars[0], color).mean() >= .90, f"{name}: first Jump bar not filled")
    remaining = [near(b, (101, 124, 132)).mean() >= .90 for b in bars[1:]]
    require(remaining[0] and remaining == sorted(remaining, reverse=True) and
            all(near(b, color).mean() < .05 for b in bars[1:]), f"{name}: Jump progress strip")
    return 1 + sum(remaining)


def verify(folder):
    done = set()
    counts = Counter()
    scores = []
    for stage in range(3):
        try:
            chart = read(folder, stage, "Chart")
            pin = read(folder, stage, "Pin")
            selected, label_score, details, start = header(chart, pin, stage)
            require(selected not in done, f"{selected}: duplicate pin")
            chart, pin = (rgb[86:634, 586:1134] for rgb in (chart, pin))
            if stage == 0:
                signs = {name: find_sign(chart, name) for name in HUES}
            for name, sign in signs.items():
                state = "selected" if name == selected else "claimed" if name in done else "dim"
                score = sign_state(chart, pin, sign, name, state)
                counts[state] += 1
                if score is not None:
                    scores.append(score)
            steps = world(folder, stage, selected)
            digit(details, start, steps, "Pin step count versus Jump bars")
            pixels = path(chart, pin, signs[selected], selected, steps)
            _, _, points, _ = signs[selected]
            rgb = np.median(pin[points], axis=0).astype(int)
            print(f"Skystep{stage} {selected} #{bytes(rgb.tolist()).hex()} marker={len(points[0])}px "
                  f"steps={steps} route={pixels}px label={label_score:.1f}:1")
            done.add(selected)
        except ValueError as exc:
            raise ValueError(f"Skystep{stage}: {exc}") from exc
    # The third claim ends the trial. Only the first two retired signs
    # are observable on later charts (twice for the first, once for the second).
    print(f"Skystep signs PASS views=15 rewards={len(done)} pins={counts['selected']} "
          f"dim_checks={counts['dim']} spent_checks={counts['claimed']} "
          f"minimum marker contrast={min(scores):.1f}:1")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("screenshots", nargs="?", type=Path, default=DEFAULT,
                        help="directory containing Skystep0_Chart.png through Skystep2_Reward.png")
    try:
        verify(parser.parse_args().screenshots)
    except (OSError, ValueError) as exc:
        sys.exit(f"Skystep signs FAIL {exc}")
