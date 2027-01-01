"""Read-only checks for the Bold minimap on a native ScopeMap trial.

    python -B Art/BoldMapQA.py [--north] [--hazards] <screenshots-directory> [...]

The three ScopeBold (or ScopeBoldFixed) views must include both live hazards.
Uses the same trial geometry and logical coordinates as ScopeMapQA.
"""
import argparse
from pathlib import Path
import sys

import numpy as np

if __package__:
    from . import ScopeMapQA as scope
else:
    import ScopeMapQA as scope

require = scope.require


def luminance(samples):
    # Convert the measured sRGB pixels back to linear light.
    rgb = np.median(samples, axis=0) / 255.
    linear = np.where(rgb <= .04045, rgb / 12.92, ((rgb + .055) / 1.055)**2.4)
    return float(linear @ [.2126, .7152, .0722])


def fit(pixels, expected, label):
    overlap = np.count_nonzero(pixels & expected)
    require(overlap > .91 * max(pixels.sum(), expected.sum()),
            f"{label} incorrect shape, weight or position ({overlap}/{expected.sum()} pixels)")


def contacts(points, colors, turn, unit):
    """Verify seven distinct markers without relying on the native renderer or log."""
    coral = scope.near(colors, (255, 149, 129), 10)
    ink = scope.near(colors, (6, 22, 34), 4)
    paper = scope.near(colors, (245, 254, 255), 15)
    require(coral.any(), "no Bold enemy color in the map")
    require(not scope.near(colors, (255, 80, 76), 12).any(), "standard enemy color under Bold overlay")

    targets = scope.NORTH @ turn
    for i in (4, 5):
        targets[i] = scope.rim(targets[i], [71, 59])
    seen, ratios = [], []
    claimed = np.zeros(len(points), dtype=bool)
    for i, center in enumerate(targets[:7]):
        # Native discs are regular octagons with a vertex on each cardinal.
        # Sample pixel centres on the original lattice, including 1.25x and 1.5x.
        x, y = (points - center).T
        a, b = abs(x), abs(y)
        octagon = np.maximum(a, b) + (np.sqrt(2)-1)*np.minimum(a, b)
        if i < 4:
            label = f"contact {i+1}"
            interior = octagon <= 4.25
            halo = ~interior & (octagon <= 5.7)
            require(coral[octagon < 2.9].all(), f"{label} hollow or double dot")
            if i == 3:
                # The upward chevron overlaps the very top of the ink halo.
                halo &= y > -4.
                high = (a < 4) & (y < -4) & (y > -9.5) & paper
                scope.shape(points[high], 6, 26, unit, "rise chevron")
                require(x[high].min() < -1 and x[high].max() > 1 and
                        np.median(abs(y[high]+8-a[high])) < 1.1, "rise chevron reversed or flattened")
        elif i < 6:
            label = f"edge arrow {i-3}"
            dx, dy = center / np.linalg.norm(center)
            forward, side = dx*x + dy*y, abs(dx*y - dy*x)
            # Outward tip at R, base at -.486R with half-width .90R.
            triangle = np.maximum(-forward/.486, forward + side*(1.486/.90))
            interior = triangle <= 5.2
            halo = ~interior & (triangle <= 6.8)
        else:
            label = "boss ring"
            jewel = a + b <= 4.4
            fit(paper & (octagon < 6), jewel, "boss diamond")
            interior = (octagon > 5.45) & (octagon <= 7.6)
            halo = ~interior & ~jewel & (octagon <= 9.3)
            require(ink[(octagon < 5.3) & (a + b > 4.5)].mean() > .90,
                    "boss diamond missing inner ink separation")

        colored = coral & (octagon < (10 if i == 6 else 7))
        require(not (claimed & colored).any(), "overlapping markers")
        claimed |= colored
        fit(colored, interior, label)
        require(ink[halo].mean() > .84, f"{label} missing ink outline")
        # Account for all of the adjacent ink band when measuring contrast,
        # not just hand-picked darkest pixels.
        ratio = (luminance(colors[colored])+.05) / (luminance(colors[halo])+.05)
        require(ratio >= 7.5, f"{label} weak separation from outline ({ratio:.2f}:1)")
        ratios.append(ratio)
        if i in (4, 5):
            scope.check_arrow(points[colored], center, unit, label, 5.2)
        seen.append(points[colored].mean(axis=0))
    for hidden in targets[7:]:
        require(not (np.linalg.norm(points[coral] - hidden, axis=1) < 4.5).any(), "hidden contact revealed")
    require(np.array_equal(claimed, coral), "extra enemy dot or stray Bold mark")
    return np.array(seen), min(ratios)


def landmarks(rgb, xy, playing, turn, angle, unit, north):
    """Other symbols remain readable when the foreground and terrain change."""
    scope.check_hazards(rgb, xy, turn)
    points = xy[playing]
    colors = rgb[playing]
    mint = scope.near(colors, (101, 252, 236), 10)
    paper = scope.near(colors, (245, 254, 255), 20)
    gold = scope.near(colors, (255, 207, 96), 22)
    nick = scope.rim(scope.NICK @ turn, [75, 63])
    notch = points[mint & (np.linalg.norm(points - nick, axis=1) < 5)]
    scope.shape(notch, 7, 26, unit, "north tick")
    require(np.linalg.norm(notch.mean(axis=0)-nick) < 1., "north tick misplaced")

    # Project the two halves back onto the player's local forward axis.
    local = points @ scope.rotate(angle) if north else points
    for mask, sign in ((mint, -1), (paper, 1)):
        half = local[mask & (np.linalg.norm(local, axis=1) < 9.5)]
        scope.shape(half, 21, 47, unit, "split player arrow")
        require(np.linalg.norm(half.mean(axis=0)-[sign*5.9/3, 2/3]) < 1. and
                (sign*half[:, 0] >= -.35).mean() > .9 and
                half[:, 1].min() < -4 and half[:, 1].max() > 4, "player arrow misaligned")
    pin = scope.rim(scope.LAUNCH @ turn, [65, 53])
    dist = np.sum(abs(points-pin), axis=1)
    rim = points[gold & (dist > 3.4) & (dist < 8.4)]
    scope.shape(rim, 33, 76, unit, "climb diamond")
    require(np.linalg.norm(rim.mean(axis=0)-pin) < 1., "climb diamond misplaced")
    scope.shape(points[paper & (np.linalg.norm(points-pin, axis=1) < 3.4)], 3, 16, unit, "climb chevron")
    scope.climb_arrow(points, gold, pin, turn, unit)
    scope.check_route(points, colors, turn, pin, unit)


def check(rgb, size, origin, unit, angle, north=False):
    x = (np.arange(rgb.shape[1]) + origin[0] + .5 - size[0])/unit + 109.
    y = (np.arange(rgb.shape[0]) + origin[1] + .5)/unit - 117.
    xy = np.stack(np.meshgrid(x, y), axis=-1)
    playing = (abs(xy[:, :, 0]) < 78) & (abs(xy[:, :, 1]) < 66)
    turn = scope.rotate(0 if north else angle)
    seen, ratio = contacts(xy[playing], rgb[playing], turn, unit)
    landmarks(rgb, xy, playing, turn, angle, unit, north)

    # The icon beside the seven is independently drawn. The header remains
    # attached at the top right even if the playing surface is darker.
    header = (y[:, None] < -67) & (y[:, None] >= -89)
    counter = header & (abs(x[None, :]+13) < 6) & scope.near(rgb, (255, 149, 129), 10)
    scope.shape(xy[counter], 43, 60, unit, "Bold counter")
    heading = header & (x[None, :] < -20) & (x[None, :] >= -72) & scope.near(rgb, (101, 252, 236), 30)
    scope.shape(xy[heading], 36, 180, unit, "heading")
    _, count, meters = scope.check_header(rgb, xy, unit, bold=True)
    return seen, ratio, heading, count, meters


def verify(folder, north=False):
    prefix = "ScopeBoldFixed" if north else "ScopeBold"
    worst, minimum = 0., np.inf
    for key, angle in scope.FRAMES:
        name = key.replace("Scope", prefix, 1)
        try:
            rgb, size, origin, unit = scope.read(folder / f"{name}.png")
            seen, ratio, heading, count, meters = check(rgb, size, origin, unit, angle, north)
            minimum = min(minimum, ratio)
            if angle == 0:
                initial, base, original = size, seen, heading
                base_count, base_meters = count, meters
                continue
            require(size == initial, "inconsistent image dimensions")
            # The offscreen marks clamp on each heading. Their direction and
            # size are verified against each projected rim position in contacts.
            indices = range(7) if north else [0, 1, 2, 3, 6]
            expected = base if north else base @ scope.rotate(angle)
            error = np.linalg.norm(seen[indices] - expected[indices], axis=1).max()
            require(error < 1.5, f"turn disagrees with north view by {error:.1f} pixels")
            require((heading ^ original).sum() > .15 * (heading | original).sum(), "stale compass text")
            for label, current, reference in (("count", count, base_count), ("distance", meters, base_meters)):
                require((current ^ reference).sum() <= .15 * (current | reference).sum(),
                        f"unexpected change to Bold {label}")
            worst = max(worst, error)
        except ValueError as exc:
            raise ValueError(f"{name}: {exc}") from exc
    print(f"{prefix} PASS {initial[0]}x{initial[1]} views=3 contacts=7 hidden=3 edges=2 boss=1 "
          f"pin=1 blast=1 quake=1 min contrast={minimum:.2f}:1 max turn error={worst:.2f}px")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("screenshots", type=Path, nargs="+")
    parser.add_argument("--north", action="store_true", help="Check the ScopeBoldFixed triplet")
    parser.add_argument("--hazards", action="store_true", help="Accepted for parity with ScopeMapQA. Both rings are required.")
    args = parser.parse_args()
    try:
        for directory in args.screenshots:
            verify(directory, args.north)
    except (OSError, ValueError) as exc:
        sys.exit(f"ScopeBold FAIL {exc}")
