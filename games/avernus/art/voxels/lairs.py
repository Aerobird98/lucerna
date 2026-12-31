# The hole in the rock of a cave that one who lives in it comes out of.
import math

import numpy as np

import stone
import tiles
from stone import G, N, WALLS, patches

BORE = 6.5  # how wide the way of a centipede is, from its middle


def hole(seed=0, low=False):
    """The rock of a cave where one that lives in it has come out, at every open side: a hole as round as its body, dark within, its lip
    broken and pale. Where the rock is cut low its way lies open, from the side to the middle."""
    t = tiles.Tile(seed)
    t = stone.low_wall(t, tiles.CTX) if low else stone.wall(t, tiles.CTX, plain=True)
    was = t.occ.copy()
    for k in tiles.CTX.open():
        for u, d, z in np.ndindex(N, 16, 20):
            far = math.hypot(u - 15.5, max(0, d - 9), min(0, z - 7) if low else z - 9.5) + patches(u, z, seed + 7, 4)
            p = (*stone.PLACE[k](u, d), G + z)
            if z and far < BORE:
                t.cut(*p)
            elif t.occ[p] and far < BORE + 1.6:
                bare = d == 0 or not was[(*stone.PLACE[k](u, d - 1), G + z)] or low and not was[(*p[:2], G + z + 1)]
                t.put(*p, 2.9 if bare else max(0, 0.9 - 0.08 * d), WALLS["cave"], 0)
    return t
