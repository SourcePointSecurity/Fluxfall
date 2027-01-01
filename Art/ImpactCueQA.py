"""Read-only check of the four -FluxImpactCue -FluxSiege -FluxShots PNGs.

    python -B Art/ImpactCueQA.py <Screenshots directory> [more directories ...]

Uses Pillow and NumPy. Geometry is measured at the original pixel centres.
No resampling, OCR, reference screenshots, engine or logs are needed.
"""
import argparse
from pathlib import Path

import numpy as np
from PIL import Image


# Logical facing vectors and sRGB stroke inks for the three staged attacks.
ARCS = {
    "Bolt": ((1, 0), (255, 91, 69)),
    "Shield": ((-1, 0), (111, 249, 255)),
    "Guard": ((0, -1), (255, 209, 97)),
}
ICE, GOLD, PAPER = (101, 248, 241), (255, 186, 97), (248, 253, 255)


def require(condition, message):
    if not condition:
        raise ValueError(message)


def ink(rgb, tone, tolerance=7):
    return np.max(np.abs(rgb - tone), axis=-1) <= tolerance


def region(image, unit, x, y, width, height):
    left, top, right, bottom = (round(z * unit) for z in (x, y, x+width, y+height))
    return image[top:bottom, left:right, :3]


def check_arc(image, unit, name):
    h, w = image.shape[:2]
    y, x = np.ogrid[:h, :w]
    x, y = (x + .5 - w/2) / unit, (y + .5 - h/2) / unit
    (dx, dy), color = ARCS[name]
    r, t = dx*x + dy*y, dx*y - dy*x
    offset = np.hypot(x, y) - 59
    face = ink(image, color)
    line = face & (r > 49) & (np.abs(t) < 27) & (np.abs(offset) < 3.6)
    require(line.sum() > 90*unit**2, "missing or misdirected arc")
    require((face & ~line).sum() < 10*unit**2, "stray arc outside impact bearing")
    for side in (-1, 1):
        wing = t*side
        middle = (r > 50) & (wing >= 8) & (wing < 19) & (np.abs(offset) < 1)
        require(face[middle].mean() > .83, "incomplete curved wing")
        tip = wing[line & (wing > 0)]
        require(tip.size and 19.5 < tip.max() < 26.5, "arc reach or taper")
        outline = (r > 50) & (wing >= 9) & (wing < 19) & (abs(abs(offset)-2.8) < .6)
        require(ink(image[outline], (6, 24, 38), 12).mean() > .6, "missing dark outline")

    white = ink(image, PAPER) & (np.abs(t) < 8) & (np.abs(r-59) < 9)
    gap = (np.abs(t) < 1) & (np.abs(r-59) < 1)
    require(face[gap].all() if name == "Bolt" else not face[gap].any(), "wrong arc split")
    if name == "Shield":
        for side in (-1, 1):
            end = (np.abs(t-5*side) < .8) & (np.abs(r-59) < 3.8)
            require(end.any() and white[end].mean() > .85, "missing white shield cap")
        require(not white[np.abs(t) < 2.4].any(), "shield gap obscured")
    elif name == "Guard":
        diamond = np.abs(t)/5 + np.abs(r-59)/6
        require(white[np.abs(diamond-1) < .16].mean() > .84 and not white[gap].any(),
                "missing or filled boss diamond")
    else:
        require(white.sum() < 4*unit**2, "unexpected shield or boss mark")


def check_health(image, unit, name):
    floor = image.shape[0]/unit
    def length(y, height, color):
        bar = region(image, unit, 48, floor+y, 274, height)
        pixels = ink(bar, color).mean(axis=0) > .55
        if not pixels.any():
            return 0
        require(pixels[:np.flatnonzero(pixels)[-1]+1].all(), "fragmented or shifted bar")
        return pixels.sum()/unit
    countdown = length(-84, 3, GOLD)
    # CombatGauges::Vitals changes the HP bar at 32%. The same colour
    # paints the exclamation mark for critical health. The held loss is
    # amber, independent of the separate blue shield and its absorbed trace.
    emergency, loss = (255,144,118), (255,215,142)
    barrier, absorbed = (144,209,255), (216,245,255)
    health = length(-77, 5, emergency if name == "Guard" else ICE)
    shield = length(-71, 3, barrier)

    def tail(y, height, tone, start):
        bar = region(image, unit, 48, floor+y, 274, height)
        pixels = np.flatnonzero(ink(bar, tone).mean(axis=0) > .55)
        if not len(pixels):
            return 0
        require(abs(pixels[0]/unit-start) <= .81 and pixels[-1]-pixels[0]+1 == len(pixels),
                "missing or disjoint damage trace")
        return len(pixels)/unit

    lost = tail(-77, 5, loss, health)
    blocked = tail(-71, 3, absorbed, shield)
    alert = ink(region(image, unit, 36, floor-100, 4, 12), emergency).mean()
    dot = ink(region(image, unit, 36, floor-85, 4, 4), PAPER).mean()
    if name == "Guard":
        require(211 <= countdown <= 244, f"escape countdown length {countdown:.1f}")
        require(1.8 <= health <= 3.6 and alert >= .85 and dot >= .8, "critical HP or warning mark missing")
        require(213 <= lost <= 218 and shield == blocked == 0, "incorrect protected damage trace")
    else:
        require(countdown == 0 and 245 <= health <= 249 and alert < .1 and dot < .1,
                "unexpected health loss, critical warning or countdown")
        if name == "Shield":
            require(43 <= shield <= 46 and 22 <= blocked <= 25 and not lost,
                    "incorrect shield absorption or HP loss")
        else:
            require(25 <= lost <= 29 and shield == blocked == 0, "incorrect projectile damage trace")


def check_card(image, unit):
    # The native campaign trial dies to a boss beam and captures ~0.57 s
    # into a 2.6 s retry. Centre on the real viewport, including letterbox.
    h, w = (v/unit for v in image.shape[:2])
    def card(x, y, width, height):
        return region(image, unit, w/2-282+x, h/2-112+y, width, height)

    require(ink(card(1, 1, 2, 43), GOLD).mean() > .93, "missing retry card accent")
    require(ink(card(7, 50, 110, 84), (21, 38, 51), 10).mean() > .90, "incorrect card body")
    require(ink(card(24, 146, 516, 54), (44, 66, 79), 9).mean() > .69, "missing advice panel")
    # Distinct ink in every text band, without assuming exact font hinting.
    for label, box, color, minimum in (
        ("mode", (20, 7, 245, 33), ICE, 185),
        ("timer", (459, 7, 88, 33), PAPER, 35),
        ("title", (129, 51, 306, 48), PAPER, 1500),
        ("gear", (130, 101, 304, 34), (191, 216, 225), 250),
        ("cause", (48, 151, 204, 44), GOLD, 115),
        ("advice", (211, 151, 304, 44), PAPER, 260),
    ):
        require(ink(card(*box), color, 17).sum() > minimum*unit**2, f"missing {label} text")
    track = card(0, 220, 564, 4)
    progress = ink(track, ICE).mean(axis=0) > .6
    n = int(progress.sum())
    require(105 < n/unit < 148 and progress[:n].all(), "incorrect retry countdown")
    require(ink(track[:, n+2:], (47, 80, 89), 9).mean() > .8, "retry track cut short")
    # A 46% dim layer caps even a white scene below 160. Check all four
    # margins for stale controls, plus contrast to reject a black backdrop.
    mx, my = w/2-285, h/2-115
    for label, rect in (("prompt", (0, 0, w, my)), ("health or powers", (0, h-my, w, my)),
                        ("mission", (0, my, mx, h-2*my)), ("map", (w-mx, my, mx, h-2*my))):
        outside = region(image, unit, *rect)
        require(outside.max() <= 165, f"live {label} or undimmed scene")
        require(int(outside.max())-int(outside.min()) >= 62, f"empty {label} margin")


def verify(directory):
    size = None
    for name in (*ARCS, "Defeat"):
        path = directory / f"Impact{name}.png"
        try:
            with Image.open(path) as im:
                w, h = im.size
                require(im.format == "PNG" and im.mode in ("RGB", "RGBA"), "expected RGB or RGBA PNG")
                require(size in (None, im.size), "inconsistent capture dimensions")
                size = im.size
                unit = min(w/1280., h/720.)
                require(unit >= 1, "below native 1280x720 test resolution")
                pixels = np.asarray(im)
                require(im.mode == "RGB" or (pixels[:, :, 3] == 255).all(), "transparent frame")
                rgb = pixels[:, :, :3]
                if name == "Defeat":
                    check_card(rgb, unit)
                else:
                    check_arc(region(rgb, unit, w/(2*unit)-76, h/(2*unit)-76, 152, 152), unit, name)
                    check_health(rgb, unit, name)
        except (OSError, ValueError) as exc:
            raise ValueError(f"{path}: {exc}") from exc
    print(f"ImpactCue PASS {w}x{h} right=bolt left=shield above=boss countdown=1 retry=1")


def challenge(directory):
    """Probe the health readings in memory without changing the originals."""
    cases = {
        "Guard": [(-100, 4, 12, 36), (-85, 4, 4, 36), (-77, 4, 5, 48),
                  (-77, 65, 5, 90), (-84, 150, 3, 48)],
        "Shield": [(-77, 26, 5, 48), (-71, 13, 3, 48), (-71, 15, 3, 95)],
        "Bolt": [(-77, 6, 5, 48), (-77, 16, 5, 296)]
    }
    total = 0
    for name, losses in cases.items():
        with Image.open(directory / f"Impact{name}.png") as im:
            rgb = np.asarray(im)[:, :, :3]
            unit = min(im.width/1280, im.height/720)
            check_health(rgb, unit, name)
            for y, w, h, x in losses:
                pixels = rgb.copy()
                region(pixels, unit, x, im.height/unit+y, w, h)[:] = 0
                try:
                    check_health(pixels, unit, name)
                except ValueError:
                    total += 1
                    continue
                raise ValueError(f"accepted missing {name} indicator at {x}, {y}")
    print(f"ImpactCue PASS rejected all {total} missing indicators")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("screenshots", type=Path, nargs="+")
    parser.add_argument("--challenge", action="store_true", help="Reject obscured HP, shield and protection cues")
    args = parser.parse_args()
    for folder in args.screenshots:
        try:
            verify(folder)
            if args.challenge:
                challenge(folder)
        except ValueError as exc:
            parser.exit(1, f"ImpactCue FAIL {exc}\n")
