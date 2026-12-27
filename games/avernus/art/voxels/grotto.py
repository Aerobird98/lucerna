# What there is in a cave where water is: pools that lie in steps, each behind a rim of the stone that has laid down, and what hangs over a
# lake and shines.
import math

import numpy as np

import bays
import stone
import tiles
from kit import colour, h
from stone import G, N, SIDES, patches

BASINS = "basin", "midbasin", "topbasin"  # the pools of each step, from the lowest
STEP = 6  # how much higher the pools of one step lie than those of the one below
RIM = 4  # how thick the rim of a pool is


def bow(k, u, seed):
    """From where to where the bow goes that a pool's rim hangs over in at a place along a side of its tile: there are two, seldom as wide as
    each other."""
    cut = (12, 20, 16)[(seed + stone.ordinal(k)) % 3]
    return (0, cut) if u < cut else (cut, N)


def brink(k, u, seed):
    """How far behind a side of its tile the rim of a pool begins there: it lies back where two bows meet."""
    low, high = bow(k, u, seed)
    return round(3.4 * (1 - math.sin(math.pi * (u - low + 0.5) / (high - low))) ** 1.5)


def spills(k, u, seed):
    """Whether a pool runs over its rim there: in the middle of some of the bows."""
    low, high = bow(k, u, seed)
    return abs(2 * u + 1 - low - high) < 4 and h(low, seed, stone.ordinal(k)) > -0.1


def basin(seed=0, step=0, flow=False):
    """A pool of a step. Where it does not go on it ends at a rim of pale stone, and under that lies fold beside fold of what the water has laid
    down. `flow`: only what moves of it, the water that slides down there."""
    t, top = tiles.Tile(seed), G - 1 + STEP * step  # where the water's face is
    ends = {k: far for k, far in SIDES.items() if not tiles.goes(k)}
    foot, falls = G if step == 0 else top - STEP + 1, np.zeros_like(t.occ)
    for x, y in np.ndindex(N, N):
        to = {k: far(x, y) - brink(k, y if "x" in k else x, seed) for k, far in ends.items()}
        a, b = (min([d for k, d in to.items() if axis in k] or [99]) for axis in "xy")
        deep = min(a, b) if a >= 13 or b >= 13 else 13 - math.hypot(13 - a, 13 - b)
        side, along = min(to, key=to.get, default=None), x + y if min(a, b) > 3 else y if a < b else x
        over = side is not None and 0 <= deep < RIM + 2 and spills(side, y if "x" in side else x, seed)
        bed = 1.9 + 0.7 * patches(x, y, seed, 9)
        if deep >= RIM + 0.6 * math.sin(x / 2.6 + y / 3.1):  # water over a pale bed
            low = top - 4 + (deep < RIM + 3)
            for z in range(low):
                t.put(x, y, z, 1.2, "sinter", 0)
            t.put(x, y, low, bed + 0.5 * (deep < RIM + 3), "sinter", 0)
            for z in range(low + 1, top + 1):
                t.put(x, y, z, 1.9 + 0.3 * step + 0.4 * (deep < RIM + 2), "teal", 0)
                t.wet[x, y, z] = True
        elif deep >= 0:  # the rim, higher than the water, and the folds that hang from it
            high = top + 1 if over else top + 2 + (0.8 <= deep < RIM - 1)
            own = 0.45 * h(along // 2, 3, seed) + 0.25 * (along // 2 % 2)
            for z in range(high):
                t.put(x, y, z, 1.5 + 1.2 * (z - top + 11) / 12 + own + 0.7 * (z == high - 1), "sinter", 0)
        else:  # what lies before its foot
            for z in range(foot):
                t.put(x, y, z, 1.6 + 0.6 * (z == foot - 1), "sinter", 0)
        if over and deep < RIM + 1:  # and what runs through a gap of it, and down
            for z in range(foot if deep < 1 else top, top + 1):
                run = (round(deep) if z == top else -1 - top + z) + tiles.FRAME // 2 + (x + y) // 2
                t.put(x, y, z, 2.7 + 0.2 * step + 1.0 * (run % 4 == 0), "teal", 0)
                falls[x, y, z] = True
    if flow:
        t.occ &= falls
    return t


def cusp(seed=0, step=0):
    """Where two rims meet at a corner between them ("+x+y"): a knob of the same stone."""
    t, top = tiles.Tile(seed), G - 1 + STEP * step
    for x, y in np.ndindex(N, N):
        far = math.hypot(N - 0.5 - x, N - 0.5 - y)
        if far < 7.5:
            for z in range(top + 3 + (far < 5) + (far < 2.5)):
                t.put(x, y, z, 1.7 + 1.2 * (z - top + 11) / 12 + 0.5 * (z >= top + 2), "sinter", 0)
    return t


def glowworms(seed=0):
    """Threads that hang from somewhere in the dark over a lake, with a drop at every knot: the lower the brighter, and up there they are lost.
    Each has a time of its own in which it dims, and lies in the water as a spot of light."""
    t = tiles.Tile(seed)
    t.floats = True
    for i in range(8):
        r = [h(i, 5 * seed + 3, 70 + k) + 0.5 for k in range(4)]
        x, y = 2 + 8 * (i % 4) + round(4 * r[0]), 3 + 15 * (i // 4) + round(9 * r[1])
        low, high = 5 + round(11 * r[2]), 27 + round(4 * r[3])
        dim = 0.6 * (tiles.beat(4, i) in (0, 1))
        for z in range(low, high):
            up = (z - low) / (high - low)
            drop = z == low or (z - low) % 4 == 3
            if up < 0.75 or drop:
                t.put(x, y, G + z, (4 if drop else 2.8) - 1.4 * up - dim, "teal", 0, True)
                t.wet[x, y, G + z] = not drop or up > 0.6
        for a, b in ((0, 0), (1, 0), (0, 1), (-1, 1), (1, -1)):
            t.put(min(x + a, N - 1), min(y + b, N - 1), G - 2, 2.8 - dim, "teal", 0)
            t.wet[min(x + a, N - 1), min(y + b, N - 1), G - 2] = True
    return t


# The falls of stone, each sheet before sheet: how far behind the brink of the wall the middles of its folds stand, and of each where along the
# wall it is, how wide to either side and how high.
FALLS = (
    (  # The one comes down in the middle,
        (13, ((21, 4.5, 27), (29, 5, 31), (38, 5.5, 30), (46, 4, 26))),
        (8.5, ((14, 4, 15), (21, 4.5, 19), (29, 5, 21), (38, 5, 18), (46, 4.5, 16), (53, 3.5, 12))),
        (4, ((9, 3.5, 6), (16, 4.5, 8), (25, 5, 11), (34, 5, 9), (43, 5, 10), (51, 4, 7), (57, 3, 4))),
    ),
    (  # and the other at a side, and spreads along the wall.
        (12, ((36, 4.5, 23), (45, 6, 29), (54, 4.5, 24))),
        (8, ((22, 5, 12), (31, 5.5, 16), (41, 6, 20), (51, 6, 18))),
        (3.5, ((8, 4.5, 5), (17, 5.5, 8), (28, 6, 9), (39, 6, 12), (50, 6, 9))),
    ),
)


def flowstone(sheets):
    """Stone that water has laid down over a wall, a fall that stands still: sheet before sheet, each in round folds and with the light on its
    brink, in a hollow that the water has made."""
    b = bays.Bay()
    along, back = bays.u[:, :, 0], bays.d[:, :, 0]
    high, own, tall = np.full(along.shape, -1.0), np.zeros(along.shape), np.ones(along.shape)
    for i, (d0, folds) in enumerate(sheets):
        for j, (u0, r, top) in enumerate(folds):
            far = np.where(back < d0, np.hypot(along - u0, back - d0), np.abs(along - u0)) / (r + 0.4)
            z = np.where(far <= 1, top - (far > 0.55) - 1.0 * (far > 0.8) - 0.12 * np.clip(back - d0, 0, 9), -1)
            mine = z > high
            own, tall, high = np.where(mine, h(i, j, 8), own), np.where(mine, top, tall), np.maximum(high, z)
    high, own, tall = (a[:, :, None] for a in (high, own, tall))
    hollow = np.hypot((bays.u - N + 0.5) / 29, bays.d / 19) < 1
    seam = (bays.z + np.round(20 * own)) % 7 == 0
    b.cut(hollow)
    b.put(
        hollow & (bays.z <= np.maximum(np.round(high), 0)),
        1.3 + 1.4 * bays.z / tall + 0.9 * own - 0.35 * seam,
        "sinter",
    )
    return b


def glitter():
    """What small life has grown over the rock: a film, and drops on it that are gold in whatever light comes by, now this one and now that. They
    lie the closer the nearer to its middle."""
    b = bays.Bay()
    deep = np.tile(stone.relief(stone.beds(0, "+x"))[0], (2, 1))  # (Both halves are of the same rock.)
    rock = np.zeros(b.occ.shape, bool)
    rock[:, :, :N] = bays.d[:, :, :N] >= deep[:, None, :]
    skin = rock & ~(np.roll(rock, 1, 1) & np.roll(rock, -1, 2))
    far = np.hypot((bays.u - 30) / 27, (bays.z - 14) / 14)
    for u, d, z in np.argwhere(skin & (far < 1.4)):
        v = z + d  # how far up over the rock
        near = 1 - far[u, d, z] + 0.4 * patches(u, v, 5, 8)
        on = u // 3, v // 3
        drop = (u % 3, v % 3) == tuple(int(3 * (h(*on, k) + 0.5)) % 3 for k in (1, 2)) and h(*on, 3) + 0.35 < near
        if z < N - 1 and (drop or near > 0.45 + 0.3 * h(u // 2, v // 2, 6)):
            lit = tiles.beat(4, 4 * round(99 * (h(*on, 5) + 0.5))) == 0  # (Each has its time.)
            tone = 2.9 + 1.1 * lit + 0.6 * h(*on, 4) if drop else 1.25 + 0.5 * near + 0.02 * z
            at = u, d, z
            b.told[at], b.occ[at], b.glow[at], b.rgb[at] = True, True, drop, colour("gold", tone)
    return b
