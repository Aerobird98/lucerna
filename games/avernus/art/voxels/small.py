# Small life, only to be seen: what flies about a light, what trickles from a ceiling, what runs off from under a foot. A few voxels
# each, and quick: it is for the corner of the eye. What is only now and then rests for most of its round.
import math

import numpy as np

import tiles
from air import Air
from kit import h
from tiles import G, Tile


def moths(t, seed=0):
    """Two moths about a light, which is at the side toward x: each on a round of its own, and never still. Pale, for the fire is on
    them; the wings are up at one tick and level at the next."""
    for i in range(2):
        r = lambda k: h(i + 3 * seed, 23, 40 + k) + 0.5
        a = (tiles.FRAME / tiles.DRIFT * (1 + i) + r(1)) * 2 * math.pi
        x = 25 + 4 * math.cos(a) + 2 * math.cos(3 * a + i)
        y = 16 + (6 + 3 * r(2)) * math.sin(a) + 2 * math.sin(4 * a)
        z = 21 + 4 * math.sin(2 * a + 6 * r(3)) + 2 * math.sin(5 * a)
        up = (tiles.FRAME + i) % 2
        t.put(x, y, G + z, 2.2, "bone", 0)
        for side in (-1, 1):
            t.put(x, round(y) + side, G + round(z) + up, 3.8, "bone", 0)
    return t


def dust(seed=0):
    """What still comes down where a ceiling fell in: a stone, a thread of grains after it, and a breath of dust where they strike."""
    t = Tile(seed)
    t.floats = True
    for i in range(18):
        r = lambda k: h(i + 19 * seed, 31, 60 + k)
        x, y, begins = 13 + 6 * seed + 4 * r(1), 14 + 4 * r(2), 8 + i // 2
        fallen = tiles.FRAME - begins
        z = 31 + 2 * r(3) - 2 * fallen - 0.9 * fallen * fallen
        if fallen < 0:
            continue
        if z >= 0:
            for a, b, c in np.ndindex(*((2, 2, 2) if i == 0 else (1, 1, 1 + min(fallen, 3)))):
                t.put(x + a, y + b, G + z + c, 3.0 - 0.4 * c * (i > 0), "slate", 0)
        elif fallen < 11 and i % 3 == 1:
            for a, b in ((1, 0), (0, 1), (-1, 0), (0, -1)):
                t.put(x + a * (fallen - 4), y + b * (fallen - 4), G + (fallen > 7), 3.0 - 0.12 * fallen, "slate", 0)
    return t


RUN = 14  # ticks


def beetles():
    """What runs off from under a foot, toward x, as the model is moved along: two of them, each with a shine on its back. They dart
    aside at every other step, and one after the other finds a crack."""
    a = Air()
    for i, (ahead, beside, last) in enumerate(((19, 12, RUN), (11, 20, 9))):
        if tiles.FRAME >= last:
            continue
        x, y = ahead + (0, 1, 0, -1)[(tiles.FRAME + i) % 4], beside + (0, 1, 1, 0, -1, -1)[(tiles.FRAME + 2 * i) % 6]
        for k in range(4):
            for side in range(2):
                a.dot(x + k, y + side, 0, (1.0, 1.4, 1.2, 0.8)[k], "umber")
        a.dot(x + 1, y + 1, 1, 3.6, "umber")
        a.dot(x + 2, y, 1, 1.8, "umber")
        for k in range(3):
            a.dot(x + k, y - 1 if (k + tiles.FRAME) % 2 else y + 2, 0, 0.6, "umber")
    return a
