"""Build and verify the 64 fitted Breakshore pieces. Units are local cm.

The four gauges below use the game's actual 24 pivots and dye channels.
Run with --write to publish just suit_gear_256 through suit_gear_319.
With no flags the comparison is read-only.
"""
from __future__ import annotations

from math import pi, sin, cos, radians
from pathlib import Path
import argparse
import sys

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import FieldSuitGeometry as gear
import Zephyr as z
from FieldSuitGeometry import block, coin, shield, skin, spin, tracks
from Zephyr import D, M, A, I, G, F, B, S, Q, arc, ball, beam, add, mul, sub, cross, dot, spokes

DEST = HERE.parent / 'Content' / 'Models'
SETS = ('Waveglass', 'Redwake', 'Foamlark', 'Stormfin')
# Ivory thread and metal rims stay visible under the player's dye.
WEFT = ('a6f3e4', 'f0c7ab', 'f5e9cd', 'abc8f2')
RIM = ('dba564', 'd59352', 'a9ced5', 'b89bce')
SHAPE = (6, 1, 7, 3)
GAUGE = (1., .84, .92, 1.09)
GARDEN = (-1, 1)


def profile(point, family, radius, axis='x', *, halo=False):
    """A compass, keel, gliding bird or forked storm with raised enamel."""
    start = len(z.pts)
    def at(x, y, h):
        return add(point, mul((x, y, h), radius))
    def stitch(points, paint=I, size=.082):
        for a, b in zip(points, points[1:]):
            beam(at(.27, *a), at(.27, *b), radius*size, paint, 5)

    n = (16, 6, 9, 8)[family]
    coin(point, radius, radius*.32, D, n)
    coin(at(.116, 0, 0), radius*.926, radius*.14, G, n)
    coin(at(.18, 0, 0), radius*.807, radius*.099, A, n)
    if family == 0:
        for s in GARDEN:
            stitch([(-.21*s, .26*s), (-.49*s, .51*s), (-.23*s, -.15*s), (.18*s, -.07*s)])
            stitch([(.36*s, .38*s), (.53*s, .18*s), (.59*s, -.12*s)], G)
    elif family == 1:
        for s in GARDEN:
            stitch([(.58*s, .39), (.39*s, -.28), (0, -.63)])
            stitch([(.14*s, .52), (.27*s, .09), (.13*s, -.21)], G)
    elif family == 2:
        for s in GARDEN:
            stitch([(0, -.19), (.35*s, .29), (.68*s, .31)])
            stitch([(.12*s, -.41), (.4*s, -.08), (.6*s, .02)], G)
    else:
        stitch([(-.54, .39), (-.26, .59), (.32, .52), (.56, .13)])
        stitch([(-.36, .49), (-.5, .01), (-.22, .01), (-.39, -.62)], G)
        stitch([(.25, .43), (.14, -.11), (.43, -.11), (.21, -.58)])
    if halo:
        for t in spokes(6+family):
            coin(at(.18, .859*cos(t), .859*sin(t)), .051*radius, .18*radius, I, 5)
    coin(at(.353, 0, 0), radius*.188, radius*.19, Q, n)
    if axis == 'side':
        spin(start, 90, point, 'z')
    elif axis == 'back':
        spin(start, 180, point, 'z')
    elif axis == 'top':
        spin(start, -90, point, 'y')


def vane(p, d, k, r=1):
    """Swept dorsal housing with unique silhouette and moving rank lights."""
    start = len(z.pts)
    def at(x, y, h):
        return add(p, mul((x, y, h), r))
    if k == 0:
        coin(p, 2.54*r, 1.3*r, D, 16, 'y')
        coin(at(0, .76, 0), 2.13*r, .45*r, G, 16, 'y')
        coin(at(0, 1.12, 0), 1.67*r, .6*r, A, 16, 'y')
        for t in spokes(5):
            beam(at(1.84*cos(t), 1.41, 1.84*sin(t)),
                 at(2.89*cos(t), 1.89, 2.89*sin(t)), r*.39, I, 5, r*.18)
        ball(at(0, 1.45, 0), (r*1.03, r*.61, r*1.03), Q, 8, 4)
    elif k == 1:
        for i in range(2):
            root = at(1.35-2*i, 0, 0)
            tip = at(.1-2.29*i, 1+.44*i, 4.18-1.29*i)
            beam(root, tip, 1.23*r, A, 5, .16*r)
            beam(add(root, (0, .96*r, 0)), tip, .36*r, G, 5, .12*r)
        beam(at(2.43, 0, .28), at(-2.43, 0, .28), .45*r, I)
    elif k == 2:
        for i in range(3):
            a = at(1.22, 0, i*.63-.62)
            b = at(-2.3-.73*i, 1.4, .7*i*i-1.6)
            beam(a, b, .88*r, (G, A, I)[i], 7, .18*r)
        coin(at(1, .47, 0), .84*r, 1.38*r, D, 7, 'y')
        coin(at(1, 1.22, 0), .46*r, .16*r, Q, 7, 'y')
    else:
        for t in GARDEN:
            a = at(t*1.55, 0, -1.)
            b = at(t*1.84, .93, 1.1)
            c = at(t*1.25, .93, 3.66)
            beam(a, b, .82*r, A)
            beam(b, c, .78*r, G, 8, .34*r)
            coin(c, r*.63, r*.72, Q, 8, 'y')
        beam(at(-1.7, .9, 1.3), at(1.7, .9, 1.3), .34*r, M)
    if d < 0:
        spin(start, 180, p, 'z')


def hood(k):
    h = (25.1, 27.6, 24.9, 26.1)[k]
    skin([(19.1, -.7, 0, 12.2, 11.8), (20.3, -.7, 0, 13.72, 13.71),
          (h-1.7, -1.1, 0, 11.03, 10.87), (h, -2.11, 0, 7.94, 7.92)], A, 20, GAUGE[k])
    for s in GARDEN:
        block((-4.7, s*11.8, 17.6), (9.74, 4.65, 8.8), D, 1.1, s*12)
        block((-3.6, s*13.55, 17.33), (8.93, 2.5, 6.9), A, .61, s*12)
        vane((-3, s*14.41, 18.33), s, k, 1.17)
        beam((-8, s*6.7, h-1.2), (8, s*7.3, 22.86), .88, G, 7, .56)
        beam((-8.9, s*10.1, 18.8), (-11, s*6., 10.2), 2.1, M, 9, 1.1)
        beam((-10.2, s*5.36, h-.4), (-13.4, s*7.2, h+2.4+k*.61), 1.1, A, 6, .17)
    block((10.39, 0, 21.37), (5.93, 16.73, 3.54), G, .79)
    shield((12.14, 0, 22.87), 8.83, 6.62, 3.4, A, SHAPE[k])
    profile((13.97, 0, 23.04), k, 2.24)
    tracks((14., 0, 20.52), .97)


def lens(k):
    z0 = 13.1+.31*k
    for s in GARDEN:
        beam((-1.1, s*14., z0), (7.8, s*13.5, z0+.7), 1.09, D, 7)
        beam((7.8, s*13.5, z0+.7), (15, s*8.24, z0), 1.17, A, 7)
        beam((7.3, s*13.72, z0+1.63), (14.9, s*8.01, z0+.91), .36, I)
        coin((0, s*14.4, z0), 1.83, 1.45, G, 8+k, 'y')
        coin((0, s*15.32, z0), 1.08, .44, Q, 8+k, 'y')
        c = (15.2, s*5.9, z0)
        shield(c, 9.4, 5.91, 2.12, D, SHAPE[k], tilt=s*12)
        shield(add(c, (1.02, 0, .2)), 8.3, 4.65, 1.39, A, SHAPE[k], tilt=s*12)
        if k == 0:
            coin((16.9, s*5.9, z0), 2.62, 1.14, G)
            coin((17.54, s*5.9, z0), 2.18, .48, Q)
            coin((17.87, s*5.9, z0), 1.48, .19, D)
        else:
            for j in range(k+1):
                a = z0+(j-k*.5)*.84
                beam((17.4, s*2.78, a), (16.81, s*(9.-.33*j), a+.28*(k-2)), .31,
                     Q if j == 1 else I, 5)
    block((15.19, 0, z0), (3.77, 5.46, 2.59), M)
    tracks((17.19, 0, z0), .85)


def collar(k):
    for i in range(10):
        a = 2*pi*i/10
        arc((0, 0, .45), 10.64, a-.313, a+.313, 2.85, 5.57, A if i%2 else D, 4)
        arc((0, 0, 2.76), 10.94, a-.313, a+.313, 2.51, 1.29, G, 4)
    for s in GARDEN:
        block((-1, s*10.44, -.42), (10.83, 4.9, 8.46), D, .79, -s*13.)
        vane((-1.3, s*12.21, 1.2), s, k, .82)
        beam((9.24, s*5.24, 1.69), (2.62, s*10.7, .21), .54, I)
    shield((10.78, 0, 0), 10.62, 8.51, 2.68, A, SHAPE[k])
    profile((12.38, 0, .16), k, 2.34)
    tracks((12.58, 0, -2.46), .91)


def shoulder(k):
    skin([(-9, 0, 4.57, 8.29, 8.68), (-6, 0, 4.43, 9.7, 10.49),
          (3.6, 0, 4.22, 10.55, 11.61), (9.26, -.94, 4.01, 8.21, 8.74),
          (10.67, -1.8, 3.62, 5.96, 6.68)], A, 16, GAUGE[k])
    shield((9.68, 4.4, .86), 13.86, 13.43, 3.7, D, SHAPE[k])
    profile((11.6, 4.31, 1.22), k, 3.91, halo=True)
    tracks((11.7, 4.3, -3.62), 1.07)
    vane((-1., 14.98, 3.64), 1, k, 1.97)
    for j in range(3):
        block((-.6, 14.07+.58*j, -4.6-2.84*j), (15.3-j*2.1, 3.3, 3.45),
              (D, A, G)[j], .63)
    for s in GARDEN:
        beam((s*6.1, 7.81, 7.2), (s*6.76, 12.92, 8.1), 1.32, G, 6, 1.13)


def mail(k):
    skin([(-10.35, 0, 0, 11.46, 15.21), (-.47, 0, 0, 12.68, 16.07),
          (10.4, 0, 0, 14.23, 18.41), (12.48, 0, 0, 14.45, 18.86)], D, 20, GAUGE[k])
    for j in range(4):
        for i in range(10):
            a = i*pi*.2+(j%2)*.31
            p = ((12.+.68*j)*cos(a), (15.71+.71*j)*sin(a), -7.45+5.25*j)
            shield(p, 7.1+.42*j, 6.1, 1.29, A if (i+j+k)%5 else G, SHAPE[k], tilt=a*180/pi)
    profile((14.19, 0, 1.44), k, 2.)
    tracks((14.84, 0, -1.61))


def breastplate(k):
    skin([(-8, 0, 0, 12., 15.4), (0, .41, 0, 15.29, 18.2),
          (11, -.36, 0, 15.81, 19.85), (17.8, -.97, 0, 14.51, 18.87),
          (21, -.74, 0, 11.61, 16.24)], D, 20, GAUGE[k])
    for s in GARDEN:
        center = (14.16, s*9.11, 8.8)
        shield(center, 18.2, 23.41, 5.98, A, SHAPE[k], tilt=s*16.)
        shield(add(center, (1.64, 0, 1.9)), 16.58, 18.67, 3.59, G, SHAPE[k], tilt=s*16.)
        shield(add(center, (2.71, 0, 2.3)), 15.44, 17.33, 2.68, A, SHAPE[k], tilt=s*16.)
        for j in range(3):
            beam((20.4, s*5.05, 6.2+2.5*j), (16.89, s*15.6, 10.26+2.87*j),
                 .48, (G, I, G)[j], 7, .37)
        beam((13.34, s*13.7, 16.6), (3.72, s*15.89, 22.66), 1.91, G)
        beam((3.72, s*15.89, 22.66), (-9.61, s*13.21, 20.95), 1.67, A)
        vane((-9, s*14.05, 13.71), s, k, 1.22)
        for j in range(3):
            block((-13.24, s*(8.81+j*.5), 1.8+5.53*j), (5.44, 6.72, 5.37), M if j == 1 else A, 1.1)
    shield((18.1, 0, 6.1), 15.24, 23.3, 5.26, D, SHAPE[k])
    shield((20.04, 0, 6.42), 13.19, 21.33, 3.42, A, SHAPE[k])
    profile((21.69, 0, 8.91), k, 5.48, halo=True)
    tracks((22., 0, 1.68), 1.59)


def sleeve(k):
    skin([(-23.51, 2.4, 1.89, 5.71, 5.51), (-19.36, 2.67, 2.2, 6.18, 6.14),
          (-11.4, 1.21, 1.67, 7.54, 7.74), (-3.19, .72, 1., 7.94, 7.55)],
         A, 16, GAUGE[k])
    shield((3.28, 10.32, -12.07), 13.71, 20.2, 4.1, D, SHAPE[k], 0)
    shield((3.17, 11.83, -11.87), 12.15, 18.7, 2.92, A, SHAPE[k], 0)
    profile((3.44, 13.49, -11.78), k, 3.6, 'side', halo=True)
    tracks((3.37, 13.78, -16.92), 1., 'y')
    for j in range(2):
        beam((8.03, -.58+4.71*j, -4.5), (10.05, 1.34+3.08*j, -21.12), .81, G, 9)
    vane((1.12, 11.99, -4.93), 1, k, .92)


def glove(k):
    skin([(-8.31, 1.22, .31, 5.08, 4.54), (-1.62, .57, .41, 5.47, 4.73),
          (3.01, .14, .19, 5.26, 4.44)], D, 12, GAUGE[k])
    shield((1.24, 4.28, -4.14), 10.77, 8.72, 2.3, G, SHAPE[k], 0)
    shield((1.18, 5.19, -4.18), 10., 7.58, 1.64, A, SHAPE[k], 0)
    profile((1.22, 6.02, -4.2), k, 2.09, 'side')
    tracks((1.28, 6.25, -6.71), .83, 'y')
    for j in range(4):
        x = 5.12-2.67*j
        block((x, 3.49, -7.81+.27*abs(j-1.46)), (2.08, 2.25, 2.31), A if j != k else G, .45)
        beam((x, 4.68, -8.32), (x, 4.68, -7.12), .19, I)
    vane((1.21, 4.35, .59), 1, k, .69)


def belt(k):
    skin([(-4.13, 0, 0, 14.74, 19.21), (-2.42, 0, 0, 15.38, 19.9),
          (3.27, 0, 0, 15.53, 19.51), (4.32, 0, 0, 14.32, 18.86)], D, 24, GAUGE[k])
    for i in range(12):
        t = (i+.5)*pi/6
        point = (15.31*cos(t), 19.1*sin(t), 0)
        block(point, (2.65, 5.42, 7.03), A if i%3 else G, .67, t*180/pi)
        trim = (17.05*cos(t), 20.48*sin(t), .5)
        block(trim, (.83, 1.8, 4.42), M, .21, t*180/pi)
    for s in GARDEN:
        p = (8.68, s*17.75, -3.52)
        block(p, (8.63, 4.27, 12.66), D, .88, s*26.)
        block(add(p, (.69, 1.64*s, 1.26)), (7.43, 2.33, 8.23), A, .92, s*26.)
        vane((8.87, s*20.42, -1.93), s, k, .68)
    shield((16.17, 0, .57), 14.94, 10.39, 4.47, G, SHAPE[k])
    shield((17.34, 0, .58), 13.76, 8.93, 2.77, A, SHAPE[k])
    profile((18.94, 0, 1.21), k, 2.88)
    tracks((19.06, 0, -2.13), 1.06)


def thigh(k):
    skin([(-34.4, 7.21, .63, 7.18, 7.16), (-23.8, 3.21, 1.37, 8.72, 8.53),
          (-12.1, 1.69, 1.21, 9.54, 9.41), (-4.76, .14, .73, 9.38, 9.64)],
         D, 16, GAUGE[k])
    shield((13.22, 1.27, -19.84), 16.18, 28.05, 4.86, G, SHAPE[k])
    shield((15.03, 1.27, -19.23), 14.64, 26.19, 4.06, A, SHAPE[k])
    for s in GARDEN:
        beam((15.37, 6.67*s+1.27, -9.3), (15.93, 5.01*s+1.27, -29.28), .43, I)
    profile((17.16, 1.24, -15.24), k, 3.96, halo=True)
    tracks((17.27, 1.37, -26.33), 1.35)
    shield((2.82, 10.4, -18.2), 14.39, 23.37, 4.18, A, SHAPE[k], 0)
    vane((3.82, 12., -17.38), 1, k, 1.42)
    for j in range(3):
        block((4., 12.1, -20.33-2.33*j), (10.56-1.5*j, 1.56, 1.07), G, .21)


def shin(k):
    skin([(-35.31, -4.6, 1.72, 6.34, 6.27), (-33.12, -4.3, 1.48, 6.74, 6.42),
          (-12, -2.18, .7, 8.02, 7.81), (-6.4, -1, .16, 7.91, 7.29)], D, 18, GAUGE[k])
    shield((6.3, .62, -19.2), 13.59, 26.61, 4.32, A, SHAPE[k])
    shield((8.19, .62, -18.7), 6.53, 21.93, 2.57, G, SHAPE[k])
    for s in GARDEN:
        beam((9.16, 5.59*s+.62, -8.7), (6.79, 4.08*s+.62, -28.89), .58, I)
    shield((7.61, .14, .03), 17.74, 14.91, 5.03, D, SHAPE[k])
    shield((9.44, .14, -.07), 16.03, 13.79, 4.7, A, SHAPE[k])
    profile((11.86, .1, -.09), k, 4.24, halo=True)
    tracks((9.68, .62, -19.38), 1.21)
    vane((-1.2, 7.63, -13.33), 1, k, 1.38)


def boot(k):
    block((5.18, 0, -7.21), (26.61, 14.11, 2.64), D, .92)
    block((5.12, 0, -5.59), (25.6, 14.27, 1.19), G, .52)
    block((13.78, 0, -2.55), (10.32, 14.36, 6.89), D, 1.16)
    block((14.49, 0, -1.76), (9.42, 13.67, 6.92), A, 1.14)
    for j in range(3):
        x = 11.86-3.4*j
        block((x, 0, 1.24+1.68*j), (3.62, 11.04, 1.88), (I, G, A)[j], .59)
    block((-4.57, 0, -.84), (6.13, 13.58, 10.93), D, 1.22)
    shield((6.19, 0, 2.08), 11.44, 9.86, 3.27, A, SHAPE[k])
    profile((8.14, 0, 2.38), k, 2.81)
    tracks((19.37, 0, -1.66), 1.42)
    vane((1.35, 6.27, .11), 1, k, .84)
    for s in GARDEN:
        block((-4.47, s*6.89, -1.68), (3.91, .87, 4.14), M, .3)


def mantle(k):
    """Woven strip surfaces and bound edges on the fitted cloth lattice."""
    columns, rows = 22, 16
    length = (110., 96., 87., 116.)[k]
    def sail(u, t, depth=0.):
        edge = abs(u)
        extent = (1-.2*edge+.057*sin(u*pi*3.),
                  .84+.12*abs(sin(u*2.4*pi))-.11*edge,
                  .94-.24*edge+.1*cos(edge*pi*3.5)+.08*u,
                  .97-.19*(1-abs(u))**3-.08*sin(u*4*pi)**2)[k]
        y = u*(18.6+(11.+1.52*k)*t)
        x = -6.41-12.36*t+5.33*u*u*(1.-t)-3.76*sin(t*pi)
        x += (.72+1.32*t)*cos(u*(4.+k*.5)*pi+1.21*t+.7*k)
        x += 1.07*u*sin(6.28*t+1.07*k)
        return x-depth, y, -t*length*(1.+(extent-1.)*t*t)
    for i in range(columns):
        a, b = -1.+2*i/columns, -1.+2*(i+1)/columns
        position = min(i, columns-i-1)
        cloth = []
        for j in range(rows, -1, -1):
            t = j/rows
            cloth.extend((sail(a,t), sail(a,t,-.39), sail(b,t,-.39), sail(b,t)))
        paint = G if position == 1 else D if position in (0,3,8) else A
        z.extrusion(cloth, rows+1, 4, paint)
        beam(sail(a,1.), sail(b,1.), .4, G, 5)
    for s in GARDEN:
        for strand in (0,1):
            def hem(t):
                u = (.64-.26*t if strand == 0 else .925-.13*t)
                return sail(s*(u+.054*sin(4.*pi*t+1.2*k)), t, .28)
            for j in range(rows):
                beam(hem(j/rows), hem((j+1)/rows), .36, I if strand == 0 else G, 6)
        for j in range(4):
            center = sail(s*(.23+.14*j), .56+.046*j, .62)
            shield(center, 2.89, 5.41, .94, G, SHAPE[k], -1)
        beam((-5.64,s*15.,-7.), (-1.32,s*12.4,1.), 2.17, G)
    shield((-10.32,0,-13.7), 21.8, 24.09, 3.37, D, SHAPE[k], -1)
    profile((-12.2,0,-12.81), k, 6.94, 'back', halo=True)
    tracks((-12.47,0,-21.1), 1.7)


def pendant(k):
    for s in GARDEN:
        last = (-8.6, s*5., 6.2)
        for j in range(13):
            t = (j+1)/13
            point = (-8.6+18.41*t, s*(5.+5.02*sin(t*pi)-4.32*t), 6.2-15.48*t*t)
            beam(last, point, .32, G, 7)
            ball(point, .68 if j%3 == 0 else .46, A if j%3 == 0 else I, 7, 4)
            last = point
        vane((7.04,s*3.61,-7.22), s, k, .57)
    shield((9.6,0,-12.6), 8.82, 11.67, 3.76, D, SHAPE[k])
    shield((10.77,0,-12.48), 8.27, 10.52, 2.85, A, SHAPE[k])
    profile((12.21,0,-12.17), k, 2.42, halo=True)
    tracks((12.31,0,-16.52), .81)


def ring(n):
    k = n%4
    high = -1.96 if n<4 else -2.46
    slices = (6, 8, 7, 5)[k]
    for j in range(slices):
        a = 2*pi*j/slices
        b = 2*pi*(j+1)/slices
        arc((0,0,high), 1.34, a, b, .26, 1.31, A if j%3 else G, 5)
    for s in GARDEN:
        arc((0,0,high+s*.59), 1.37, 0, 2*pi, .31, .26, I, 24)
    coin((0,1.37,high), 1.29, .71, G, (12,6,9,8)[k], 'y')
    profile((0,1.86,high), k, 1.04, 'side')
    if n >= 4:
        for s in GARDEN:
            coin((s*.87,1.74,high+.77), .314, .47, M, 6, 'y')
            coin((s*.87,2.02,high+.77), .183, .13, Q, 6, 'y')
    tracks((0,2.24,high-.94), .37, 'y')


SLOTS = (hood, lens, collar, shoulder, mail, breastplate, sleeve, glove, belt, thigh, shin, boot, mantle, pendant, ring)
LIMITS = (3936,2592,2988,3340,6100,5228,2752,3516,5384,2948,2896,3488,8608,5092,2260)


def encode(slot):
    assert 140 < len(z.faces) <= LIMITS[slot], (z.stem, len(z.faces), LIMITS[slot])
    assert len(set(z.groups))<=10 and {A, F, B, S, Q}<=set(z.groups), (z.stem, set(z.groups))
    rows, volume = [], 0.
    points = [tuple(round(v, 3) for v in p) for p in z.pts]
    for face, co in zip(z.faces, z.groups):
        a,b,c = (points[i] for i in face)
        n = cross(sub(b,a), sub(c,a))
        assert dot(n,n) >= 1.e-9, (z.stem, face)
        volume += dot(a,n)
        xyz = [f'{value:.3f}'.rstrip('0').rstrip('.') if value else '0'
               for p in (c,b,a) for value in p]
        rows.append(' '.join([str(v) for v in bytes.fromhex(z.colors[co])] + xyz))
    assert volume>0 and all(abs(v)<130 for p in points for v in p), (z.stem, volume)
    text = ('\n'.join(rows)+'\n').encode('ascii')
    assert len(text) < 1024*1024, z.stem
    return text, frozenset(points)


def build(write=False):
    shapes, pending, totals = set(), {}, [0]*4
    for i, make in enumerate(SLOTS):
        for n in range(4 if i < 14 else 8):
            k = n%4
            gear.begin(f'gear_{256+4*i+n:03}')
            z.colors[I], z.colors[G] = WEFT[k], RIM[k]
            make(n)
            data, shape = encode(i)
            assert shape not in shapes, z.stem
            shapes.add(shape)
            pending[DEST/(z.stem+'.tri')] = data
            totals[k] += len(z.faces)
    assert len(shapes)==len(pending)==64
    for path, raw in pending.items():
        if write:
            path.write_bytes(raw)
        assert path.read_bytes()==raw, path
    print('BreakshorePlate PASS', len(shapes), 'models', sum(totals), 'triangles',
          dict(zip(SETS,totals)), sum(map(len,pending.values())), 'bytes')


if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--write',action='store_true')
    build(parser.parse_args().write)
