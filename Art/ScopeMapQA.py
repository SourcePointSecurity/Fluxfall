"""Check a native ScopeMap trial's three PNGs without modifying them.

Run python -B Art/ScopeMapQA.py [--north] [--hazards] <screenshots-directory> [more-directories ...]
after -FluxTrial -FluxCombatHUD -FluxScopeMap -RenderOffscreen -FluxShots.
For a trial captured with -FluxScopeFixed, use --north for the fixed triplet.
Use --hazards to require the live solid blast and dashed quake in every view.
The expected locations are independent of any C++ diagnostic or log file.
Requires Pillow and NumPy.
"""
import argparse
from pathlib import Path
import sys

import numpy as np
from PIL import Image


FRAMES = (("ScopeNorth", 0), ("ScopeEast", 90), ("ScopeNotices", 28))

# Logical pixels on the 0 degree map. Four ordinary contacts (the last is
# airborne), two beyond the displayed area, a boss, and three hidden slots.
NORTH = np.array([
    [-7.35, -26.75], [15.2, -23.5], [-24.925, 33.5], [28.25, -41.25],
    [82.75, -95.0], [61.75, 107.75], [-28.0, -47.75],
    [-35.0, -31.0], [-44.5, -28.25], [-40.75, -21.0]
])
# Seed 757, Far Shore sector 4. The operator is at world (0, 0). The
# launch lies 26.20 m north and 47.35 m east. Keep these reference
# coordinates independent of the image and of any log supplied at test time.
LAUNCH_CM = np.array([2620., 4735.])
LAUNCH = np.array([LAUNCH_CM[1], -LAUNCH_CM[0]]) / 40.
METRES = int(np.linalg.norm(LAUNCH_CM) / 100 + .5)
# The visible gold leg runs slightly east of the launch bearing. The
# pathfinder steers to a turn beyond the inset, not straight to the pin.
APPROACH = np.array([1., -.493])
NICK = np.array([0., -1.])


def require(ok, message):
    if not ok:
        raise ValueError(message)


def rotate(angle):
    c, s = np.cos(np.radians(angle)), np.sin(np.radians(angle))
    return np.array([[c, -s], [s, c]])


def rim(vector, bounds):
    return vector / np.max(np.abs(vector) / bounds)


def near(rgb, tone, tolerance):
    return np.max(np.abs(rgb - tone), axis=-1) <= tolerance


def read(file):
    with Image.open(file) as im:
        require(im.format == "PNG" and im.mode in ("RGB", "RGBA"),
                "expected RGB or RGBA PNG")
        width, height = im.size
        unit = min(width / 1280., height / 720.)
        require(unit >= .75, f"too small to resolve markers at {width}x{height}")
        # Work at native pixel centers. No interpolation of small HUD shapes.
        left, top = int(width - 394*unit), int(24*unit)
        roi = np.asarray(im.crop((left, top, width, int(294*unit))), dtype=np.int16)
        require(im.mode == "RGB" or np.all(roi[:, :, 3] == 255), "transparent HUD pixels")
        rgb = roi[:, :, :3]
        rgb.flags.writeable = False
    return rgb, (width, height), (left, top), unit


def shape(points, minimum, maximum, unit, name):
    area = len(points) / unit**2
    require(minimum <= area <= maximum, f"{name} has {area:.1f} square pixels, expected {minimum:.1f} to {maximum:.1f}")


def check_arrow(points, center, unit, label, radius):
    # An outward triangle has a broad tangential base behind its center and
    # a taper towards the edge. A dot or a reversed marker must not pass.
    points = (points - center) / radius
    heading = center / np.linalg.norm(center)
    forward = points @ heading
    side = np.abs(points @ [-heading[1], heading[0]])
    pad = .65 / (unit * radius)
    inside = (forward >= -.5-pad) & (side + .61*forward <= .62+pad)
    # Compare both windings at the pixel centroid. A coarse raster can
    # give either winding two points on both sides of the midline.
    centered = points - points.mean(axis=0)
    signed = centered @ heading
    across = np.abs(centered @ [-heading[1], heading[0]])

    def overflow(height):
        return (np.maximum(-.486-height, 0) + np.maximum(across + .606*height - .606, 0)).sum()

    require(inside.mean() > .84 and forward.max() > .34 and
            overflow(signed) < overflow(-signed) and
            np.count_nonzero((forward < .05) & (side > .4)) >= 2,
            f"{label} clipped, flattened or reversed")


def fixed_view(rgb, xy, playing, mint, paper, notch, angle, unit):
    """Measure fixed north and the moving player in separate coordinate frames."""
    width, height = np.ptp(notch, axis=0) + 1/unit
    require(6.4 <= width <= 9.6 and height <= 3.2 and
            np.linalg.norm(notch.mean(axis=0) - [0, -63]) < 1., "north notch moved or rotated")
    if angle:
        stale = rim(NICK @ rotate(angle), [75, 63])
        require(not np.any(mint & playing & (np.linalg.norm(xy - stale, axis=-1) < 4.5)),
                "second north notch follows camera")

    # Undo the player's clockwise rotation. In local coordinates the mint
    # and white halves share a tip at (0,-7.6) and meet again at (0,3.6).
    local = xy @ rotate(angle)
    center = np.sum(local**2, axis=-1) < 9.5**2
    for mask, sign in ((mint, -1), (paper, 1)):
        points = local[mask & center]
        shape(points, 21, 47, unit, "rotating player arrow")
        x, y = points.T
        side = x*sign
        pad = .5/unit
        inside = (side >= -pad) & (side <= (y+7.6)*5.9/13.6+pad) & (y <= 3.6+side*2.4/5.9+pad)
        require(inside.mean() > .90 and y.min() < -4 and y.max() > 4 and
                np.linalg.norm(points.mean(axis=0) - [sign*5.9/3, 2/3]) < 1.,
                f"player arrow split or bearing wrong at {angle} degrees")

    # Trace both cyan borders in camera space. The fixed beam extends past
    # the viewport, from (+/-4,-6) to (+/-114,-130) before clipping.
    # Contrast with adjacent strips rejects bright terrain and stray icons.
    r, g, b = rgb.transpose(2, 0, 1)
    cyan = (g >= 97) & (g <= 207) & (b >= 104) & (b-g >= 2) & (b-g <= 26) & (g-r >= 34)
    depth = -local[:, :, 1]
    sample = playing & (depth >= 12) & (depth < 53)
    slope = 110/124
    for side in (-1, 1):
        offset = np.abs(side*local[:, :, 0] - 4 - (depth-6)*slope) / np.hypot(1, slope)
        edge = sample & (offset < .56)
        adjacent = sample & (offset > 1.8) & (offset < 3.5)
        strength = cyan[edge].mean()
        require(strength > .40 and strength > cyan[adjacent].mean()+.22 and
                cyan[edge & (depth < 31)].mean() > .20 and cyan[edge & (depth >= 31)].mean() > .20,
                f"aim cone edge {side:+} not facing {angle} degrees ({strength:.0%} visible)")
    return local


def check_ring(points, painted, center, radius, sides, broken):
    """Measure the projected stroke, counting only chords in the visible rectangle."""
    label = "quake" if broken else "blast"
    rel = points - center
    pitch = 2*np.pi/sides
    angle = np.arctan2(rel[:, 1], rel[:, 0]) % (2*np.pi)
    sector = np.floor(angle/pitch).astype(int) % sides
    # A chord faces its midpoint. Test the actual 1.65-wide stroke, not
    # just circles of a similar size or a cluster of pixels near the centre.
    local = angle - (sector + .5)*pitch
    distance = np.linalg.norm(rel, axis=1)
    if not broken:
        # The last .34 s adds an X in two diagonal strokes. Check its
        # coverage and weight separately from the 28-segment outline.
        diag = np.abs(rel @ np.array([[1., 1.], [1., -1.]])) / np.sqrt(2.)
        core = (diag.min(axis=1) < .725) & (diag.max(axis=1) < 2.5*np.sqrt(2.))
        center_ink = painted & (distance < 4.)
        matched = (center_ink & core).sum()
        require(core.sum() > 10 and matched > .84*core.sum() and matched > .85*center_ink.sum(),
                "late blast cross missing or misaligned")
        painted = painted & ~center_ink
    depth = np.abs(distance*np.cos(local) - radius*np.cos(pitch/2))
    along = np.abs(distance*np.sin(local))
    path = (depth < .825) & (along < radius*np.sin(pitch/2))
    expected = path & (sector % 2 == 0) if broken else path
    good = expected & painted
    require(good.sum() > .71*expected.sum(), f"missing or displaced {label} ring")
    require(good.sum() > .82*painted.sum(), f"extra or oversized {label} stroke")

    # The climb route can cover one or two pieces. Every other visible
    # segment should be present. A continuous quake must fail even if it
    # also covers every required dash, starting with 0 to 9 degrees.
    total = np.bincount(sector[expected], minlength=sides)
    hits = np.bincount(sector[good], minlength=sides)
    require(np.count_nonzero((total >= 3) & (hits < total*.45)) <= 2, f"gaps in {label} outline")
    if broken:
        gaps = path & (sector % 2 == 1)
        require(np.count_nonzero(painted & gaps) < .10*gaps.sum(), "quake dashes merged or out of phase")


def check_aid(path, north, bold):
    """Locate the secondary 45 m med kit at 29% HP, separately from the active climb."""
    rgb, size, origin, unit = read(path)
    x = (np.arange(rgb.shape[1]) + origin[0] + .5 - size[0])/unit + 109.
    y = (np.arange(rgb.shape[0]) + origin[1] + .5)/unit - 117.
    xy = np.stack(np.meshgrid(x, y), axis=-1)
    target = rim(np.array([-4500., 0.]) @ rotate(0 if north else 28), [65., 53.])
    offset = xy-target
    radius = np.linalg.norm(offset, axis=-1)
    # The white cross and its teal circle must be separate. Both arms run
    # through the centre, including on the smallest 1280 x 720 render.
    cross = offset[near(rgb, (245, 254, 255), 22) & (radius < 4.6)]
    shape(cross, 19, 42, unit, "first aid cross")
    require(np.max(np.abs(cross.mean(axis=0))) < .8 and
            (cross.max(axis=0) >= 2.45).all() and (cross.min(axis=0) <= -2.45).all() and
            (np.min(abs(cross), axis=1) <= 1.25).mean() > .93, "malformed first aid cross")
    mint = near(rgb, (101, 252, 236), 14)
    ring = offset[mint & (radius > 4.35) & (radius <= 7)]
    shape(ring, 24 if not bold else 42, 54 if not bold else 79, unit, "first aid circle")
    require(np.linalg.norm(ring.mean(axis=0)) < 1., "first aid rim drift")
    tip = target + target/np.linalg.norm(target)*9.
    arrow = xy[mint & (radius > 7.) & (np.linalg.norm(xy-tip,axis=-1) < 3.3)]
    shape(arrow, 6., 20., unit, "first aid direction")
    check_arrow(arrow, tip, unit, "first aid direction", 3.)


def check_hazards(rgb, xy, turn):
    # One logical pixel spans 40 cm. Exclude the outermost pixels where
    # the crop, compass marks and corner ticks can truncate a chord.
    inside = (np.abs(xy[:, :, 0]) < 76) & (np.abs(xy[:, :, 1]) < 64)
    points, colors = xy[inside], rgb[inside]
    check_ring(points, near(colors, (255, 99, 44), 9), np.array([1320., -680.]) @ turn / 40,
               420/40, 28, False)
    # QuakeRadius(1.27) = 100 + (2.60 - 1.27) * 1000 cm.
    check_ring(points, near(colors, (255, 173, 87), 9), np.array([-700., 1760.]) @ turn / 40,
               1430/40, 40, True)


def check_header(rgb, xy, unit, bold=False):
    """Validate the seven contacts and the 54 m launch range in both palettes."""
    x, y = xy[0, :, 0], xy[:, 0, 1]

    def box(x1, y1, x2, y2):
        return ((x >= x1) & (x < x2))[None, :] & ((y >= y1) & (y < y2))[:, None]

    # Unreal's linear HUD palette after framebuffer conversion to sRGB.
    gold = near(rgb, (255, 207, 96), 26)
    mint = near(rgb, (101, 252, 236), 10)
    paper = near(rgb, (245, 254, 255), 28)
    ink = np.max(rgb, axis=2) < 69
    band = box(-79, -89, 79, -67)
    require(ink[band].mean() > .55, "header obscured")
    require(mint[box(-78.6, -88, -76.4, -68)].mean() > .78, "map not anchored at top right")
    if bold:
        coral = near(rgb, (255, 149, 129), 10)
        shape(xy[coral & band & (abs(x[None, :]+13) < 6)], 43, 60, unit, "Bold counter")
    else:
        red = near(rgb, (255, 79, 76), 26)
        shape(xy[red & box(-19, -84, -7, -72)], 23, 52, unit, "hostile counter icon")
    shape(xy[gold & box(25, -84, 37, -72)], 29, 62, unit, "destination counter icon")
    heading = near(rgb, (101, 252, 236), 30) & box(-72, -88, -20, -68)
    count = paper & box(-6, -88, 15, -68)
    meters = paper & box(39, -88, 76, -68)
    if bold:
        shape(xy[heading], 36, 180, unit, "Bold heading")
    for words, width, text in ((heading, 23., "heading"), (count, 3., "contact count"),
                               (meters, 15., "distance")):
        glyphs = xy[words]
        shape(glyphs, width*1.6, max(42., width*8), unit, text)
        w, h = np.ptp(glyphs, axis=0) + 1/unit
        require(w >= width and 6 <= h <= 15, f"{text} missing or clipped")
        require(len(glyphs) < .82*w*h*unit**2, f"{text} flooded")

    # The seven count has one broad top stroke and a stem that descends
    # to the left. A 54 m reading has two full-height numerals and a shorter
    # three-stem suffix. They should not turn into icons or bogus "10 m".
    seven = xy[count] - [-5., -85.]
    top = seven[seven[:, 1] < 2.3, 0]
    tail = seven[seven[:, 1] > 5.6, 0]
    require(len(top) and len(tail) and np.ptp(top)+1/unit >= 4. and
            1.2 <= tail.mean() <= 4.5 and np.ptp(tail) < 3.5, "expected numeral 7")
    glyphs = xy[meters] - [40., -85.]
    suffix = glyphs[glyphs[:, 0] >= 14.]
    require(len(suffix) and suffix[:, 1].min() >= 1.5 and
            np.ptp(suffix[:, 0])+1/unit > 7., "clipped metre suffix")
    digits = glyphs[glyphs[:, 0] < 14.]
    early = digits[digits[:, 1] < 2.4, 0]
    require(len(early) and np.ptp(early) > 8. and np.ptp(digits[:, 1])+1/unit > 6.,
            "expected a two-digit distance")
    # Test both strokes and open counters. A glyph bounding box alone
    # would also accept the earlier district's 39 m reading. The points
    # are in logical pixels in the 14 px distance-field label.
    printed = xy[near(rgb, (245, 254, 255), 60) & box(39, -87, 66, -71)] - [40., -85.]
    # FluxText snaps the label anchor (viewport right - 69U, 30U)
    # to physical pixels. At 1.25x the baseline moves 0.4 logical px.
    anchor = np.array([-69., 30.]) * unit
    printed -= (np.floor(anchor + .5) - anchor) / unit

    def nearest(pattern):
        return np.linalg.norm(printed[None, :, :] - np.array(pattern)[:, None, :], axis=-1).min(axis=1)

    five = [(1.8,1.1),(4.3,1.1),(1.8,2.5),(1.8,3.9),(3.6,3.9),
            (5.6,4.4),(5.7,5.8),(5.2,7.4),(3.7,7.9),(2.,7.5)]
    four = [(11.5,1.3),(10.5,2.5),(9.5,3.5),(8.5,4.9),(8.5,6.1),
            (10.2,6.1),(12.3,6.1),(11.7,4.2),(11.7,7.8)]
    metre = [(15.5,3.7),(16.,7.5),(19.,3.7),(19.,7.5),(22.5,3.7),(22.8,7.5)]
    require(METRES == 54 and nearest(five).max() < .78 and nearest(four).max() < .78 and
            nearest([(4.6,2.6),(2.6,5.7),(8.6,1.5),(8.6,7.9)]).min() > .74,
            "expected the climb's 54 m distance")
    require(nearest(metre).max() < .78 and nearest([(17.3,6.4),(21.1,6.4),(16.4,1.2)]).min() > .74,
            "malformed metre suffix")
    return heading, count, meters


def climb_arrow(points, gold, pin, turn, unit):
    """Separate the pin arrow from the same-color route passing beside it."""
    heading = pin / np.linalg.norm(pin)
    tip = pin + heading*9.
    relative = points - tip
    forward = relative @ heading
    across = abs(relative @ [-heading[1], heading[0]])
    # FSheet::Arrow uses vertices (+1,0), (-.486,+/-.90). Test every
    # interior pixel, allowing .01 px at a subpixel edge for rasterization.
    side = across - .90/1.486 * (3.1-forward)
    base = -.486*3.1 - forward
    edge = np.maximum(side, base)
    require(gold[edge < -.01].all(), "climb arrow incomplete or reversed")
    leg = (APPROACH @ turn) / np.linalg.norm(APPROACH)
    beside = abs(points @ [-leg[1], leg[0]]) <= .96
    region = (np.linalg.norm(relative, axis=1) < 3.6) & (np.sum(abs(points-pin), axis=1) >= 7.)
    # Only a pixel on the narrow approach may sit outside the arrow.
    require(not (gold & region & ~beside & (edge > .01)).any(), "climb arrow protrusion")
    arrow = points[gold & region & (edge <= .01)]
    shape(arrow, 6, 24, unit, "climb edge arrow")
    check_arrow(arrow, tip, unit, "climb edge arrow", 3.1)
    return arrow


def check_route(points, colors, turn, pin, unit):
    """The actual approach leg and the direct bearing differ in this district."""
    # Geography paints the gold 1.8 px line before the translucent cyan
    # view cone. Its red and blue channels shift together under the cone.
    red, green, blue = colors.T
    tint = ((red >= 223) & (green >= 205) & (green <= 211) & (blue >= 94) &
            (blue <= 124) & (abs(.8*(red-255) + blue-96) < 4))
    yellow = points[tint]
    aim = (APPROACH @ turn) / np.linalg.norm(APPROACH)
    depth = yellow @ aim
    end = np.linalg.norm(pin) - 9.
    route = (depth > 10.) & (depth < end)
    stem = route & (abs(yellow @ [-aim[1], aim[0]]) < 1.1)
    shape(yellow[stem], 48., 111., unit, "gold approach leg")
    require(stem.sum() > .95*route.sum(), "gold line to the climb misdirected")
    # A hazard ring can obscure a short stretch, but all four quarters
    # must contain an identifiable section of the line.
    areas = np.histogram(depth[stem], bins=4, range=(10., end))[0] / unit**2
    require(areas.min() > 6., "gold line to the climb broken")


def check(rgb, size, origin, unit, angle, north=False, hazards=False):
    x = (np.arange(rgb.shape[1]) + origin[0] + .5 - size[0])/unit + 109.
    y = (np.arange(rgb.shape[0]) + origin[1] + .5)/unit - 117.
    xy = np.stack(np.meshgrid(x, y), axis=-1)

    def box(x1, y1, x2, y2):
        return ((x >= x1) & (x < x2))[None, :] & ((y >= y1) & (y < y2))[:, None]

    heading, count, meters = check_header(rgb, xy, unit)
    red = near(rgb, (255, 79, 76), 26)
    gold = near(rgb, (255, 207, 96), 26)
    mint = near(rgb, (101, 252, 236), 10)
    paper = near(rgb, (245, 254, 255), 28)
    playing = box(-78, -66, 78, 66)
    turn = rotate(0 if north else angle)
    if hazards:
        check_hazards(rgb, xy, turn)
    nick = rim(NICK @ turn, [75, 63])
    compass = xy[mint & playing]
    notch = compass[np.linalg.norm(compass - nick, axis=1) < 5]
    shape(notch, 7, 26, unit, "north tick")
    if north:
        sight = fixed_view(rgb, xy, playing, mint, paper, notch, angle, unit)
    else:
        sight = xy
        for mask, sign in ((mint, -1), (paper, 1)):
            player = xy[mask & box(-6, -8, 6, 7)]
            shape(player, 21, 47, unit, "split player arrow")
            require((sign*player[:, 0] > -.35).mean() > .90 and
                    player[:, 1].min() < -4 and player[:, 1].max() > 4, "player facing or colors")

    clay = xy[red & playing]
    white = xy[paper & playing]
    targets = NORTH @ turn
    for i in (4, 5):
        targets[i] = rim(targets[i], [71, 59])
    gaps = np.linalg.norm(clay[:, None] - targets, axis=-1)
    for j in range(7, 10):
        require(not (gaps[:, j] < 4.5).any(), f"hidden slot {j} visible")
    require((gaps.min(1) < 8.).all(), "stray red mark away from all expected contacts")

    seen = []
    for j in range(4):
        points = clay[gaps[:, j] < 4.8]
        shape(points, 18, 48, unit, f"contact {j+1}")
        center = points.mean(0)
        require(np.linalg.norm(center - targets[j]) < 1.2, f"contact {j+1} drifted")
        seen.append(center)
    high = white - targets[3]
    high = high[(abs(high[:, 0]) < 4) & (high[:, 1] < -4) & (high[:, 1] > -9.5)]
    shape(high, 6, 26, unit, "airborne chevron")
    require(high[:, 0].min() < -1 and high[:, 0].max() > 1 and
            np.median(abs(high[:, 1]+8-abs(high[:, 0]))) < 1.1, "up chevron reversed or flattened")

    for j in (4, 5):
        points = clay[gaps[:, j] < 5.8]
        shape(points, 12, 31, unit, f"edge arrow {j-3}")
        check_arrow(points, targets[j], unit, f"edge arrow {j-3}", 4.)
        if north:
            seen.append(points.mean(0))
    ring = clay[gaps[:, 6] < 7.5]
    shape(ring, 39, 81, unit, "boss ring")
    require((gaps[:, 6] > 3.9).all(), "boss center filled red")
    for axis in range(2):
        require(np.ptp(ring[:, axis]) >= 10., "boss outline clipped")
    diamond = white - targets[6]
    shape(diamond[np.sum(abs(diamond), axis=1) < 4.6], 14, 38, unit, "boss core")
    seen.append(ring.mean(0))
    require(np.linalg.norm(seen[-1] - targets[6]) < 1.2, "boss drifted")

    pin = rim(LAUNCH @ turn, [65, 53])
    yellow = xy[gold & playing]
    radius = np.sum(abs(yellow - pin), axis=1)
    rim_pixels = yellow[(radius > 3.4) & (radius < 8.4)] - pin
    shape(rim_pixels, 33, 76, unit, "climb diamond")
    for sign in (-1, 1):
        for axis in range(2):
            require((sign*rim_pixels[:, axis] > 3.5).sum()/unit**2 >= 3, "climb diamond clipped")
    shape(white[np.linalg.norm(white-pin, axis=1) < 3.4], 3, 16, unit, "climb chevron")
    point = climb_arrow(xy[playing], gold[playing], pin, turn, unit)
    if north:
        seen.extend((notch.mean(0), rim_pixels.mean(0)+pin, point.mean(0), high.mean(0)+targets[3]))
    check_route(xy[playing], rgb[playing], turn, pin, unit)

    if angle == 28:
        # The two receipts have separate gold rails and clear the map by 4 px.
        for top in (188, 240):
            bar = box(-282.6, top-116, -280.4, top-70)
            require(gold[bar].mean() > .75, f"receipt at {top} missing or behind map")
    # K2_DrawTriangle can ignore vertex alpha. A full-intensity view cone
    # hides cover, approach lines and the compass tick even with markers present.
    cone = (sight[:, :, 1] < -16) & (sight[:, :, 1] >= -60) & (abs(sight[:, :, 0]) < -.76*sight[:, :, 1])
    if north:
        cone &= playing
    bright = rgb[:, :, 1:].min(axis=2) > 179
    require(bright[cone].mean() < .19, "view cone obscures terrain under the sights")
    # The 10 m grid must survive both pixel-aligned and oblique camera
    # headings. Subpixel strokes can disappear entirely on a cardinal turn.
    grid = xy[playing & near(rgb, (51, 75, 87), 14)] @ turn.T
    strokes = [np.sum(abs(grid[:, i]-k) <= 1.25) / unit**2
               for i in (0, 1) for k in (-50, -25, 25, 50)]
    require(min(strokes) > 15 and np.median(strokes) > 47, "10 m map grid clipped or invisible")
    return np.asarray(seen), heading, count, meters


def verify(folder, north=False, hazards=False):
    base = None
    worst = 0.
    for name, angle in FRAMES:
        if north:
            name = name.replace("Scope", "ScopeFixed", 1)
        try:
            rgb, size, origin, unit = read(folder / f"{name}.png")
            frame = check(rgb, size, origin, unit, angle, north, hazards)
            if base is None:
                base, initial = frame, size
                continue
            require(size == initial, "inconsistent image dimensions")
            expected = base[0] if north else base[0] @ rotate(angle)
            error = np.linalg.norm(frame[0] - expected, axis=1).max()
            require(error < 1.5, f"turn disagrees with north view by {error:.1f} pixels")
            worst = max(worst, error)
            for i, text in enumerate(("heading", "count", "distance"), 1):
                difference = (frame[i] ^ base[i]).sum() / (frame[i] | base[i]).sum()
                require(difference > .15 if i == 1 else difference <= .15,
                        f"unexpected change or stale {text} in map header")
        except ValueError as exc:
            raise ValueError(f"{name}: {exc}") from exc
    trial = "ScopeFixed" if north else "ScopeMap"
    extra = ' blast=1 quake=1' if hazards else ''
    print(f"{trial} PASS {initial[0]}x{initial[1]} views=3 contacts=7 hidden=3 "
          f"edges=2 boss=1 elevation=1 pin=1 receipts=2 max turn error={worst:.2f}px{extra}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("screenshots", type=Path, nargs="+")
    parser.add_argument("--north", action="store_true", help="Only check ScopeFixedNorth, East and Notices")
    parser.add_argument("--hazards", action="store_true", help="Require the solid blast and alternating quake chords")
    args = parser.parse_args()
    try:
        for directory in args.screenshots:
            verify(directory, args.north, args.hazards)
    except (OSError, ValueError) as exc:
        sys.exit(f"{'ScopeFixed' if args.north else 'ScopeMap'} FAIL {exc}")
