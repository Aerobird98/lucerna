# What there is in a cave where water is: pools that lie in steps, each behind a rim of the stone that has laid down, and what hangs over a
# lake and shines.
import math

import numpy as np

import stone
import tiles
from kit import h
from stone import G, N, SIDES, patches

BASINS = "basin", "midbasin", "topbasin"  # the pools of each step, from the lowest
FACE = G + 1  # where the water of the lowest ends: it lies on the floor, dammed up by its rim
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
    """A pool of a step. Where it does not go on it ends at a rim of pale stone, also round a corner between two sides where it does, and
    under that lies fold beside fold of what the water has laid down. `flow`: only what moves of it, the water that slides down there."""
    t, top = tiles.Tile(seed), FACE + STEP * step
    ends = {k: far for k, far in SIDES.items() if not tiles.goes(k)}
    falls = np.zeros_like(t.occ)
    for x, y in np.ndindex(N, N):
        to = {k: far(x, y) - brink(k, y if "x" in k else x, seed) for k, far in ends.items()}
        a, b = (min([d for k, d in to.items() if axis in k] or [99]) for axis in "xy")
        round_ = tiles.shore(x, y) - brink("", 0, seed) if not ends else 13 - math.hypot(13 - a, 13 - b)
        deep = round_ if not ends or max(a, b) < 13 else min(a, b)
        about = x - y if (x < N / 2) == (y < N / 2) else x + y
        side, along = min(to, key=to.get, default=None), about if min(a, b) > 3 else y if a < b else x
        over = side is not None and 0 <= deep < RIM + 2 and spills(side, y if "x" in side else x, seed)
        bed = 1.9 + 0.7 * patches(x, y, seed, 9)
        if deep >= RIM + 0.6 * math.sin(x / 2.6 + y / 3.1):  # water over a pale bed
            low = max(top - 4, G - 1) + (deep < RIM + 3)
            for z in range(low):
                t.put(x, y, z, 1.2, "sinter", 0)
            t.put(x, y, low, bed + 0.5 * (deep < RIM + 3), "sinter", 0)
            for z in range(low + 1, top + 1):
                t.put(x, y, z, 1.9 + 0.3 * step + 0.4 * (deep < RIM + 2), "pool", 0)
                t.wet[x, y, z] = True
        elif deep >= 0:  # the rim, higher than the water, and the folds that hang from it
            high = top + 1 if over else top + 2 + (0.8 <= deep < RIM - 1)
            own = 0.45 * h(along // 2, 3, seed) + 0.25 * (along // 2 % 2)
            for z in range(high):
                t.put(x, y, z, 1.5 + 1.2 * (z - top + 11) / 12 + own + 0.7 * (z == high - 1), "sinter", 0)
        if over and deep < RIM + 1:  # and what runs through a gap of it, and down
            for z in range(G if deep < 1 else top, top + 1):
                run = (round(deep) if z == top else -1 - top + z) + tiles.FRAME // 2 + (x + y) // 2
                t.put(x, y, z, 2.7 + 0.2 * step + 1.0 * (run % 4 == 0), "teal", 0)
                falls[x, y, z] = True
    if flow:
        t.occ &= falls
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
