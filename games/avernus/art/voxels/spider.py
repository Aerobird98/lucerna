"""The great spider of the caves, after the one that lives in ours: glossy red brown, with a pale leaf on its round belly and long ringed
legs, whose knees stand higher than its head. It taps about it with its first legs, rears them before it pounces, and dead it lies on its
back with all of them drawn in.
"""

import math

import numpy as np

from kit import N, ROUND, Body, slept, standing, trim

MID, REACH, KNEE = (N - 1) / 2, 14.4, 9.5
# How far forward and up its body is, how far its fore part is reared, how far on it is in its walk (-1: it stands), how far its legs are
# drawn in, which of the first two is off the ground (1 the near one, -1 the far one), whether its fangs are open, and whether it lies
# "asleep" or "over".
IDLE = standing(((0, 0, 0, -1, 0, 0, 0, None), (0, 1, 0, -1, 0, 1, 0, None), (0, 0, 0, -1, 0, 0, 0, None), (0, 1, 0, -1, 0, -1, 0, None)))
MOVE = tuple((0, i % 3 == 1, 0, i, 0, 0, 0, None) for i in range(6))
STRIKE = (
    (-3, 1, 1, -1, 0, 0, 1, None),
    (0, 3, 0.8, -1, 0, 0, 1, None),
    (4, -1, 0.15, -1, 0, 0, 1, None),
    (2, 0, 0, -1, 0, 0, 1, None),
    (0, 0, 0, -1, 0, 0, 0, None),
)
FALL = ((-3, 1, 1, -1, 0, 0, 1, None), (-2, 2, 0.5, -1, 0.5, 0, 1, None), (0, 0, 0, -1, 0.7, 0, 1, "over"), (0, 0, 0, -1, 1, 0, 1, "over"))
ASLEEP = tuple((0, 5 <= i < 9, 0, -1, 0.6, 0, 0, "asleep") for i in range(ROUND))
# Its legs from the first on: the way each goes, in degrees from straight ahead, and how much of the rearing it does.
LEGS = ((24, 1), (62, 0.62), (112, 0), (152, 0))


def egg(b, at, half, tone, tilt=0.0):
    """A rounded part about a place, so far to each side of it, its front tipped up by `tilt`; `tone` gives the step and the family of a
    voxel by where it is in the part, -1 to 1 along it, across it and up."""
    for voxel in np.ndindex(N, N, N):
        dx, dy, dz = (v - c for v, c in zip(voxel, at))
        u = (dx * math.cos(tilt) + dz * math.sin(tilt)) / half[0], dy / half[1], (dz * math.cos(tilt) - dx * math.sin(tilt)) / half[2]
        if sum(abs(v) ** 2.2 for v in u) <= 1:
            b.dot(*voxel, *tone(*u))


def leg(b, points):
    """Through its hip, knee, shin and foot, two voxels wide to the knee, with a pale ring at every third of a voxel in ten."""
    whole, gone = sum(math.dist(p, q) for p, q in zip(points, points[1:])), 0
    for part, (p, q) in enumerate(zip(points, points[1:])):
        parts = math.ceil(math.dist(p, q))
        for i in range(parts):
            ends = [tuple(a + (c - a) * k / parts for a, c in zip(p, q)) for k in (i, i + 1)]
            far = (gone + math.dist(p, q) * (i + 0.5) / parts) / whole
            tone = (2.9 - 0.4 * far, "gold") if int(far * 10) % 3 == 1 else (1.35, "umber")
            b.line(ends, *tone)
            if part == 0:
                b.line([(x + 1, y, z) for x, y, z in ends], *tone)
        gone += math.dist(p, q)


def spider(pose):
    forward, up, rear, step, draw, taps, fangs, lies = pose
    b = Body("rust", 0.18)
    high = 7 + up - 4 * (lies == "asleep")
    x0 = 16.5 + forward
    for i, side in np.ndindex(len(LEGS), 2):
        side = 2 * side - 1
        way, rears = LEGS[i]
        way = math.radians(way + (5 if (i + (side > 0)) % 2 else -4))
        ahead, across = math.cos(way), side * math.sin(way)
        raised = max(rears * rear, 0.2 * (i == 0 and side == taps))
        go = (step / 6 + ((i + (side > 0)) % 2) / 2) % 1 if step >= 0 else 0.25  # half its round it is on the ground and goes back
        swing, lift = (2.5 - 10 * go, 0) if go < 0.5 else (-7.5 + 10 * (go - 0.25), 3.5 * math.sin(2 * math.pi * (go - 0.5)))
        swing *= step >= 0
        far = REACH * (1 - 0.7 * draw)
        hip = (x0 + 2.4 * ahead, MID + 2.4 * across, high - 1 + rear * 4 * (i < 2))
        bent = 0.6 * REACH * (1 - 0.35 * draw - 0.2 * raised)
        knee = (x0 + bent * ahead + swing / 2, MID + bent * across, KNEE - 3 * draw + raised * 13 + lift)
        foot = (16.5 + forward * raised + far * (1 - 0.15 * raised) * ahead + swing, MID + far * across, raised * (28 if i == 0 else 18) + lift)
        foot = tuple(min(N - 1, max(0, v)) for v in foot)
        shin = [(k + f) / 2 for k, f in zip(knee, foot)]
        leg(b, (hip, knee, (shin[0] + 1.3 * ahead, shin[1] + 1.3 * across, shin[2] + 0.6), foot))

    egg(b, (17.6 + forward, MID, high + 0.5 + 3 * rear), (4.2, 3.5, 2.7), lambda u, v, w: (1.9 + 0.7 * w - 0.6 * (abs(v) < 0.18 and u < 0.3), "rust"), -0.5 * rear)

    def belly(u, v, w):
        leaf = w > 0.15 and 0.16 < abs(v) < 0.62 - 0.25 * abs(math.sin(u * 5.2 + 0.4))
        if not leaf and w > 0.55 and v > 0.1 and -0.45 < u < 0.1:
            return 3.7, "rust"  # it is glossy
        return (2.9 - 0.8 * abs(v), "gold") if leaf else (1.15 + 0.75 * w + 0.35 * v, "rust")

    egg(b, (8.4 + forward, MID, high + 5 - 3.4 * rear), (6.6, 5.9, 5.9), belly)
    head(b, 21.4 + forward, high + 0.6 + 5 * rear, fangs)
    trim(b)
    if lies == "asleep":
        slept(b)
    if lies == "over":
        top = np.argwhere(b.occ)[:, 2].max() + 1
        for part in (b.occ, b.rgb):
            part[:, :, :top] = part[:, :, top - 1 :: -1].copy()
    return b


def head(b, x, z, fangs):
    """Its jaws, each with a pale fang that stands out when they are open, and four eyes over them."""
    for k, side in np.ndindex(4, 2):
        side = 2 * side - 1
        for out in (1, 2):
            y = MID + side * (out - 0.5 + k * fangs * (0.25 if out == 2 else 0.1))
            b.dot(math.floor(x + 0.9 + 0.25 * fangs * k), math.floor(y + 0.5), math.floor(z - 0.5 - k), *((1.4 - 0.2 * k, "umber") if k < 2 or out == 2 else (3, "bone")))
    for side, (out, up) in ((side, at) for side in (-1, 1) for at in ((1.5, 1), (0.5, 2))):
        y, high = math.floor(MID + side * out + 0.5), math.floor(z + up)
        row = np.flatnonzero(b.occ[:, y, high]) if high < N else []
        if len(row):
            b.dot(row[-1], y, high, 3.4, "bone")
