# What a beast leaves about the place it lives in: the strokes of its claws on a wall, the bed it lies in, and the hole in the rock that
# it comes out of.
import math

import numpy as np

import stone
import tiles
from kit import PAVING, h
from stone import G, N, WALLS, patches

# The strokes of a paw: where along the wall and how high each claw struck, and how far down it went. They lean to one side together.
STROKES = ((5, 26, 17), (10, 28, 22), (15, 28, 21), (20, 26, 15))
LEAN = 6


def scored(t, gone, fam):
    """Takes what claws took out of a stone: dark within, and pale along the one edge of each stroke where its face has broken."""
    t.occ &= ~gone
    for x, y, z in np.argwhere(gone):
        for a, b, c in ((x - 1, y, z), (x, y - 1, z), (x, y + 1, z), (x, y, z - 1)):
            if 0 <= min(a, b) and max(a, b) < N and t.occ[a, b, c]:
                bare = b > y and (a == N - 1 or not t.occ[a + 1, b, c] or not t.occ[a, b, min(c + 1, stone.H - 1)])
                t.put(a, b, c, 3.2 if bare else 0.2, fam, 0)
    return t


def rubbed(seed):
    """The rock of a cave where a beast has rubbed itself against it for years: one smooth and pale slab before the beds."""
    rough = stone.beds(seed, "+x")

    def face(u, z):
        far = (
            max(abs(u - 15.5) / 14.5, abs(z - 16.5) / 13.5) ** 4
            + 0.5 * (abs(u - 15.5) / 14.5 * abs(z - 16.5) / 13.5) ** 2
        )
        far += 0.35 * patches(u, z, seed + 3, 7)
        if far > 1:
            return rough(u, z)
        return 1 + int(2 * far), 1.75 + 0.6 * z / N - 0.35 * (far > 0.75), WALLS["cave"]

    return face


def claws(seed=0, low=False):
    """A wall some beast has sharpened its claws on: four strokes side by side from as high as it reaches. Of one cut low what is left of
    them are notches in its brink."""
    style = tiles.CTX.style
    fam, gone = WALLS[style], np.zeros((N, N, stone.H), bool)
    if low:
        t = stone.low_wall(tiles.Tile(seed), tiles.CTX)
        for u0, _, long_ in STROKES:
            for d, w in np.ndindex(long_ * 2 // 3, 2):
                x, y = stone.PLACE["+x"](u0 + 2 + w + d // 3, d)
                top = np.flatnonzero(t.occ[x, y])[-1]
                if top >= G:
                    gone[x, y, top - 1 : top + 1] = True
        return scored(t, gone, fam)
    t = tiles.Tile(seed)
    if style == "cave":
        stone.rock(t)
        t.ctx = tiles.CTX
        stone.hew(t, {"+x": rubbed(seed)}, False, False)
    else:
        t = stone.wall(t, tiles.CTX, plain=True)
    for u0, z0, long_ in STROKES:
        for q, w in np.ndindex(long_, 2):
            u, z = u0 + round(LEAN * (q / 22) ** 1.5) + w, z0 - q
            p = stone.skin(t, "+x", u, z, 24)
            if p:
                deep = 1 + (0 < q < long_ - 1) + 2 * (1 < q < long_ - 3)
                gone[p[0] - deep + 1 : p[0] + 1, p[1], p[2]] = True
    return scored(t, gone, fam)


BORE = 6.5  # how wide the way of a centipede is, from its middle


def hole(seed=0, low=False):
    """The rock of a cave where one that lives in it has come out, at every open side: a hole as round as its body, dark within, its lip
    broken and pale. Where the rock is cut low its way lies open, from the side to the middle."""
    t, sides = tiles.Tile(seed), [k for k in stone.SIDES if tiles.CTX.side(k) != "wall"]
    t = stone.low_wall(t, tiles.CTX) if low else stone.wall(t, tiles.CTX, plain=True)
    was = t.occ.copy()
    for k in sides:
        for u, d, z in np.ndindex(N, 16, 20):
            far = math.hypot(u - 15.5, max(0, d - 9), min(0, z - 7) if low else z - 9.5) + patches(u, z, seed + 7, 4)
            p = (*stone.PLACE[k](u, d), G + z)
            if z and far < BORE:
                t.cut(*p)
            elif t.occ[p] and far < BORE + 1.6:
                bare = d == 0 or not was[(*stone.PLACE[k](u, d - 1), G + z)] or low and not was[(*p[:2], G + z + 1)]
                t.put(*p, 2.9 if bare else max(0, 0.9 - 0.08 * d), WALLS["cave"], 0)
    return t


def bed(seed=0, hue=0):
    """Where a great beast sleeps: a hollow it has lain into the ground, and about that the dry grass it has dragged there, heaped behind
    its back and trodden flat where it gets in and out."""
    t = stone.floor(tiles.Tile(seed), tiles.Ctx(style="cave"), hue)
    fam, back = PAVING["cave"][hue], -2.4 + 0.8 * h(seed, 1, 60)
    for x, y in np.ndindex(N, N):
        a, b = x - 15.5, y - 15.5
        way = math.atan2(b, a)
        far = math.hypot(a, b) - 0.7 * math.cos(3 * way + seed)
        if far < 10.5:
            deep = 1 + round(3.6 * (1 - (far / 10.5) ** 2))
            for z in range(G - 1 - deep, G):
                t.cut(x, y, z)
            t.put(x, y, G - 1 - deep, 1.3 - 0.14 * deep + 0.5 * patches(x, y, seed + 5, 6), fam, 0)
            t.put(x, y, G - 2 - deep, 0.8, fam, 0)
        near = 0.5 + 0.5 * math.cos(way - back)  # 1 at its back
        up = (0.6 + 4.2 * near) * min((far - 9) / 1.6, (15.2 + patches(x, y, seed + 2, 4) - far) / 3.4, 1)
        for z in range(round(up)):
            t.put(x, y, G + z, 1.15 + 0.22 * z + 0.6 * h(int(way * 5), int(far), seed), "sand", 0)
    for i in range(44):  # stalks, along the ring or a little out of it
        r = [h(i, seed, 60 + k) + 0.5 for k in range(5)]
        way, far = back + (r[0] - 0.5) * math.tau * 0.9, 10.5 + 3.6 * r[1]
        along, long_ = way + math.pi / 2 + (r[2] - 0.5) * 1.1, 5 + int(5 * r[3])
        fam, tone = ("sand", "sand", "gold", "sand", "marsh")[i % 5], 2.2 + 1.1 * r[4]
        for q in range(long_):
            x, y = (round(15.5 + far * turn(way) + q * turn(along)) for turn in (math.cos, math.sin))
            if 0 <= min(x, y) and max(x, y) < N:
                top = np.flatnonzero(t.occ[x, y])[-1]
                if top >= G - 1:
                    t.put(x, y, top + (top < G or i % 3 == 0), tone, fam, 0)
    return t
