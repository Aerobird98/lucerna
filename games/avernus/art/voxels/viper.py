"""The viper of the high grass: silver, with a dark zigzag down its back and red eyes. It lies in loops with its head before it, rears its
neck to strike, and its fangs show then.
"""

import math

from kit import ROUND, Body, colour, slept, standing, trim
from worms import worm

DARK = "plum"
# How far forward, to its side and up its head is, how far on it is in its winding (-1: it lies in loops), whether its tongue is out (1) or
# its mouth open (2), and whether it is "reared", "asleep" or on its "back".
IDLE = standing(((0, 0, 0, -1, 0, None), (0, 1, 0, -1, 1, None), (0, 0, 1, -1, 0, None), (0, -1, 0, -1, 1, None)))
MOVE = tuple((0, 0, 0, i, i % 3 == 1, None) for i in range(6))
STRIKE = (
    (-5, 0, 3, -1, 2, "reared"),
    (-1, 0, 1, -1, 2, "reared"),
    (2, 0, -3, -1, 2, "reared"),
    (0, 0, -1, -1, 2, "reared"),
    (0, 0, 0, -1, 0, None),
)
FALL = ((-4, 0, 2, -1, 2, "reared"), (-3, 2, -8, -1, 2, "reared"), (0, 3, -1, -1, 2, "back"), (0, 3, -1, -1, 2, "back"))
ASLEEP = tuple((0, 0, 0, -1, 0, "asleep") for t in range(ROUND))
# The rows of its head from the neck to the snout, a blunt spade: half how wide and how high.
HEAD = ((2, 1), (3, 2), (3, 2), (3, 2), (3, 2), (2, 2), (2, 1), (1, 1))


def ring(x, y, r, z, start, turn, many):
    """A loop on the ground about a place."""
    at = [start + turn * i / many for i in range(many + 1)]
    return [(x + r * math.cos(a), y + r * math.sin(a), z) for a in at]


def way(pose):
    forward, side, up, step, _, lies = pose
    if step >= 0:  # it winds along
        at = lambda i: 3.4 * math.sin(math.pi * (i * 0.62 + step / 3)) * min(1, 0.35 + i / 4)
        return [(22 - 3.4 * i, 16 + at(i), 2 if i < 5 else 1) for i in range(7)]
    if lies == "reared":
        neck = [(21, 15, 12), (17, 15, 15), (12, 15, 13), (12, 15, 7)]
        moved = [(x + forward * k, y + side * k, z + up * k) for (x, y, z), k in zip(neck, (1, 0.9, 0.5, 0.1))]
        return [*moved, (18, 14, 3), *ring(13, 15, 8.4, 2, -0.5, -5.2, 12), (16, 27, 1), (20, 30, 1)]
    if lies == "asleep":
        return [(19, 14, 6), (16, 13, 6), *ring(14, 15, 4.6, 5, -0.9, -4.6, 8)[1:], *ring(14, 15, 9.4, 2, -6.0, -5.2, 13), (16, 28, 1)]
    rest = [(21, 11), (18, 12), (15, 16), (18, 22), (13, 25), (8, 21), (10, 15), (9, 9), (5, 7), (2, 11), (2, 16)]
    return [(x + forward * (i < 2), y + side * (i < 2), (2 if i < 9 else 1) + up * (i < 1)) for i, (x, y) in enumerate(rest)]


def head(b, at, mouth):
    """Wider than its neck, looking along x: a dark V on it, an eye on each side, and the tongue, or the fangs in a rose mouth."""
    x, y, z = (math.floor(v + 0.5) for v in at)
    open_ = mouth == 2
    for u, (half, high) in enumerate(HEAD):
        lift = 2 * u // 5 if open_ else 0
        for v in range(1 - half, half + 1):
            for w in range(-1, high + 1):
                if w == high and v in (1 - half, half) and half > 1:
                    continue
                dark = w == high and (v in (0, 1) and u < 2 or v in (-1, 2) and u in (2, 3) or v in (-2, 3) and u == 4)
                b.dot(x + u, y + v, z + w + lift, *((0.25, DARK) if dark else (2.7 + 0.06 * u + 0.5 * (w < 1), None)))
            if open_ and -1 <= v <= 2:  # the lower jaw, and the mouth over it
                b.dot(x + max(0, u - 1), y + v, z - 2, 3.1)
                for w in range(-1, lift):
                    if u > 2:
                        b.put(x + u - 1, y + v, z + w, colour("clay" if w > -1 else "blood", 2.1))
    lift = 1 if open_ else 0
    for v in (-2, 3):
        b.put(x + 4, y + v, z + 1 + lift, colour("blood", 3.0))
        b.dot(x + 4, y + v, z + 2 + lift, 0.2, DARK)
    if open_:
        for v in (-1, 2):
            b.put(x + 7, y + v, z, colour("bone", 4))
            b.put(x + 7, y + v, z + 1, colour("bone", 4))
    elif mouth:
        for u, v in ((8, 0), (9, 0), (9, 1), (10, 1), (9, -1), (10, -1)):
            b.put(x + u, y + v, z, colour("blood", 2.4 + 0.2 * (u == 10)))


def viper(pose):
    b = Body("slate", 0.14)
    points, lies = way(pose), pose[5]

    def girth(s):
        big = 2.6 * (0.55 + 0.45 * min(1, s / 0.12)) if s < 0.62 else max(0.75, 2.6 * (1 - (s - 0.62) / 0.42))
        return big, big

    def skin(far, w, up, wide, at):
        if lies == "back":
            up = -up
        swing = abs((far / 6) % 2 - 1) * 2 - 1  # from side to side and back
        if up > -0.1 and abs(w - swing * wide * 0.34) < wide * 0.36:
            return 0.25 + 0.15 * up, DARK
        if -0.35 < up < 0.35 and (far + 3 * (w > 0)) % 6 < 1.6:
            return 0.6, DARK
        return 2.75 + 0.45 * up if up > -0.4 else 2.0 + 0.9 * (lies == "back"), None

    worm(b, points, girth, skin)
    head(b, points[0], pose[4])
    trim(b)
    return slept(b) if lies == "asleep" else b
