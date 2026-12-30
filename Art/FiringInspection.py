"""Audit the projected small fittings at rest and fully activated.

Run python -B Art/FiringInspection.py from the project root. No output
assets or player files are created. Coordinates are 1280x720 HUD units.
"""
from pathlib import Path
from itertools import product
from math import sin, cos, radians, tan
import sys

import numpy as np

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import FiringHardware as hardware
import TrinketSeat as charm
import WorkshopSeat as workshop


CORNERS = np.array(list(product((-1, 1), repeat=3)))
HALF_LENS = tan(radians(40))
DEPTH = 21.


def rotation(yaw, roll):
    """The Unreal camera looks along +X and banks clockwise."""
    y, r = map(radians, (yaw, roll))
    return np.array([[cos(y), -sin(y), 0], [sin(y), cos(y), 0], [0, 0, 1]]) @ np.array(
        [[1, 0, 0], [0, cos(r), sin(r)], [0, -sin(r), cos(r)]])


RESET = rotation(-82, -11)
REVERSE = rotation(77, -11)


def bounds(points):
    lo, hi = points.min(axis=0), points.max(axis=0)
    return (lo + hi) * .5, (hi - lo) * .5


def assembly():
    """Exact local AABBs per named fitting, matching the mesh bounds in UE."""
    hardware.make()
    return [[bounds(np.array([p for _, _, pts, _ in hardware.library[hardware.name(slot, part)]
                              for p in pts])) for part in range(1, 9)] for slot in range(5)]


def pose(pivot, radius, part, slot, travel):
    # The sign in workshop.axes is opposite Unreal pitch.
    angle = (-7, 8, 0, 0, 24)[slot] * travel
    size = np.array([1 - .16 * travel if slot == 2 else 1, 1, 1])
    q = workshop.axes(-angle)
    mid, half = part
    return pivot + ((mid + half * CORNERS) * size) @ q.T * radius


def project(box, corners, aspect, focus, q):
    # Independent vectorized equivalent of FBenchStudio::Pose and Locate.
    unit = min(1., (16 / 9) / aspect)
    focal = 640 / (unit * HALF_LENS)
    x = .822 * unit * HALF_LENS
    y = .525 * unit * HALF_LENS * 9 / 16
    origin = np.array([DEPTH, 0., DEPTH * y * .10])
    mid, extent = box
    center = corners.mean(axis=0)
    pivot = center if focus else mid
    rotated = (extent * CORNERS) @ q.T
    limits = np.abs(rotated[:, 1:]) - rotated[:, :1] * [x, y]
    scale = min(DEPTH * x / max(1., extent[0]),
                np.min([DEPTH * x, DEPTH * y - origin[2]] / np.maximum(.01, limits)))
    bound = 17.9 / max(.001, np.abs(rotated[:, 0] + q[0] @ (mid - pivot)).max())
    scale = min(bound, scale * (1. + 1.55 * focus))
    eye = pivot - q.T @ origin / scale
    face = -(eye - center)[1] / np.linalg.norm(eye - center)
    line = origin + (corners - pivot) @ q.T * scale
    assert line[:, 0].min() > 2
    xy = [640, 360] + line[:, 1:] * [focal, -focal] / line[:, :1]
    return xy.min(axis=0), xy.max(axis=0), face


def check():
    parts = assembly()
    seats = np.array(charm.rows('FiringSeats.inl')).reshape(-1, 5, 4)
    assert len(seats) == len(workshop.N) == 67
    measurements = []
    for i, row in enumerate(seats):
        _, body = charm.profile(i)
        # Stress the fit with a conservative union of all fitting variants.
        points = [p[:3] + p[3] * (mid + half * CORNERS)
                  for s, p in enumerate(row) for mid, half in parts[s]]
        box = bounds(np.vstack([body.min(axis=0), body.max(axis=0)] + points))
        for s, j, a, zoom, travel in product(range(5), range(8), (16/9, 3440/1440), (0, 1), (0, 1)):
            p = row[s]
            corners = pose(p[:3], p[3], parts[s][j], s, travel)
            lo, hi, face = project(box, corners, a, zoom, RESET)
            _, _, back = project(box, corners, a, zoom, REVERSE)
            assert face > .50 and back < -.50, (i, s, j, face, back)
            assert np.all(lo > [120, 129]) and np.all(hi < [1163, 534]), (i, s, j, lo, hi)
            measurements.append([*(hi-lo), face, -back])
    assert len(measurements) == 21440
    w, h, front, back = np.min(measurements, axis=0)
    print(f'PASS {len(measurements):,} visible poses and reverse checks. '
          f'Smallest projected dimensions {w:.1f} by {h:.1f}, facing margins {front:.3f}, {back:.3f}.')


if __name__ == '__main__':
    check()
