# The way into a branch, made otherwise in each style: a stair as that to the next level is, but something stands about it, so one
# sees from afar that it is another. It opens to y, and the game turns it to the eye.
import math

import numpy as np

import flames
import lamps
import stone
import tiles
from kit import h
from tiles import G, N

WIDE = (8, 23)  # from where to where along the front it goes down
FRONT = 20  # how far behind the side toward the eye the front of it stands
STEPS = (2, 7, 11, 16, FRONT)  # where the steps begin, each three voxels deeper than the last
AT = N - 1 - FRONT


def stair(t, left, right, fam, frayed=0):
    """The ground opened from `left` to `right`, with four steps down to the front, each darker than the one before, and the dark
    after them. `frayed`: by how much its rim and its steps stray, where no one has cut them straight."""
    stray = lambda a, b: round(frayed * 2 * h(a // 4, b, 61))
    for d in range(STEPS[0], N - 2):
        y = N - 1 - d
        lo, hi = left + stray(d, 1), right + stray(d, 2)
        for x in range(lo, hi + 1):
            t.occ[x, y] = False
            i = max(0, sum(d + stray(x, 3) >= begins for begins in STEPS) - 1)
            if i > 3 or d >= FRONT:
                for z in range(G if d == N - 3 else 1):
                    t.put(x, y, z, 0, fam, 0)
                continue
            top, nose = G - 2 - 3 * i, d + stray(x, 3) + 1 in STEPS
            for z in range(max(0, top - 2), top + 1):
                worn = 0.35 * max(0, 1 - abs(x - 15.5) / 6)
                t.put(x, y, z, 3.0 - 0.72 * i + 0.6 * (nose and z == top) + worn - 0.6 * (top - z), fam, 0)
        for x, z in np.ndindex(N, G - 1):  # its sides
            if x in (lo - 2, lo - 1, hi + 1, hi + 2):
                joint = not frayed and (z % 4 == 3 or (d + 4 * (z // 4 % 2)) % 8 == 0)
                t.put(x, y, z, max(0, 0.5 + 1.6 * z / G - 0.4 * joint - 0.08 * max(0, d - 8)), fam, 0)


def standing(t, told):
    """What stands about the front: `told(u, d, z)` says how light it is at a place, so far along, behind the front and up, and of
    which family, or None where nothing is."""
    for u, y, z in np.ndindex(N, N, N):
        got = told(u, AT - y, z)
        if got:
            t.put(u, y, G + z, *got, 0)


def winding(seed=0):
    """The halls': a stair that winds down about a pillar, behind it a low wall of dressed stone that goes round with it, and a fire on
    a post where the wall ends."""
    fam = stone.WALLS["halls"]
    t, heat = tiles.floor(seed), {}
    middle, wide = 15.5, 13.4  # of the well it goes down in

    def seam(way, r, every):  # whether there is a joint between two stones, so far round and out
        return math.radians(way % every) * r < 1

    for x, y in np.ndindex(N, N):
        r, way = math.hypot(x - middle, y - middle), math.degrees(math.atan2(y - middle, x - middle)) % 360
        if r <= wide:
            for z in range(G):
                t.cut(x, y, z)
            t.put(x, y, 0, 0, fam, 0)
            step, on = divmod((88 - way) % 360, 30)
            top = round(G - 2 - 1.25 * step)
            if r < 2.6:  # the pillar
                for z in range(G):
                    t.put(x, y, z, 2.6 if z == G - 1 else 0.6 + 0.12 * z, fam, 0)
            elif step < 9 and top > 0:
                nose = math.radians(30 - on) * r < 1.3
                for z in range(max(0, top - 2), top + 1):
                    worn = (0.7 - 0.03 * step) * (nose and z == top)
                    t.put(x, y, z, max(0.1, 3.0 - 0.42 * step + worn - 0.75 * (top - z)), fam, 0)
        elif r <= wide + 2.3:  # the sides of the well, and the stones about it
            for z in range(G - 1):
                t.put(x, y, z, max(0, 0.2 + 1.5 * z / G - 0.4 * (z % 4 == 3)), fam, 0)
            t.put(x, y, G - 1, 1.6 if seam(way, r, 24) else 2.9, fam, 0)
        if not wide - 0.4 < r < wide + 2.6 or not 150 < way < 332:
            continue
        high = 10 if way > 172 else 6 if way > 160 else 3  # the wall, broken off in steps
        for z in range(high):
            cap = z >= high - 2
            if cap or wide - 0.1 < r < wide + 2.1:
                row = z // 4
                joint = z % 4 == 3 or seam(way + 12 * (row % 2), r, 24)
                face = 1.5 + 0.07 * z - 0.55 * joint + 0.4 * h(row, int(way // 24), 3)
                t.put(x, y, G + z, (3.3 if z == high - 1 else 2.7) if cap else face, fam, 0)

    cx, cy = 28, 10
    for a, b, z in np.ndindex(7, 7, 13):  # the post
        proud, sides = z < 2 or z > 10, (a in (0, 6)) + (b in (0, 6))
        if sides < 1 + proud:
            tone = (3.2 if z == 12 else 2.6) if proud else 1.7 + 0.07 * z - 0.5 * (z % 4 == 3)
            t.put(cx - 3 + a, cy - 3 + b, G + z, tone, fam, 0)
    for x, y, z in np.ndindex(N, N, 4):  # a bowl of embers on it, and the fire in that
        r = flames.around(x - cx, y - cy)
        if r <= 2.2 + 0.4 * z:
            embers = z == 3 and r < 2.4
            tone = 2.8 + h(x, y, 3 + tiles.FRAME // 4) if embers else 2.0 if z == 3 else 1.1 + 0.15 * z
            t.put(x, y, G + 13 + z, tone, "rust" if embers else tiles.IRON, 0, embers)
    high = 9 + lamps.HIGHER[(tiles.FRAME + 2) % 4]
    flames.tongue(heat, cx, cy, 17, high, 2.0, tiles.FRAME, 0.3, 0.9, False)
    t.burn(heat)
    return t


CANDLES = ((1, 5, 9), (4, 3, 5), (2, 8, 4), (27, 3, 7), (29, 6, 10), (26, 6, 3), (29, 2, 3))  # along, behind the front, how high


def grave(seed=0):
    """The crypt's: a grave that stands open, with the stone at its head, and a few candles beside it."""
    t = tiles.floor(seed)
    stair(t, *WIDE, stone.WALLS["crypt"])

    def told(u, d, z):
        a, round_ = u - 15.5, 0
        if z > 15:
            round_ = math.hypot(a, z - 15)
        if not 3 <= d <= 7 or abs(a) > 9 or round_ > 9.6:
            return None
        rim = abs(a) > 7 or z < 3 or round_ > 7.6
        if d == 3 and not rim:
            return None
        lines = d == 4 and z in (6, 9, 12, 15) and abs(a) < 6 - 2 * (z == 6) and h(u // 3, z, 6) > -0.42
        return (3.0 - 0.1 * d if rim else 2.2 - 0.9 * lines + 0.02 * z), "grave"

    standing(t, told)

    def put(u, d, z, tone, fam, glows=False):
        t.put(u, N - 1 - d, G + z, tone, fam, 0, glows)

    for u, d in np.ndindex(N, 14):  # the wax they stand in
        off = min(flames.around(u - a - 0.5, d - b - 0.5) for a, b, _ in CANDLES)
        if off < 2 + 0.8 * h(u // 2, d // 2, 5) and not WIDE[0] <= u <= WIDE[1]:
            put(u, d, 0, 2.6 + 0.4 * h(u // 2, d // 2, 9), "bone")
    lamps.burning(put, tiles.FRAME, CANDLES)
    return t


def den(seed=0):
    """The cave's: a hole in the rock, with teeth of dripstone, and the way down worn into it."""
    fam = stone.WALLS["cave"]
    t = tiles.floor(seed)
    t.ctx = tiles.CTX
    stair(t, 9, 22, fam, 1.6)
    for i, one in enumerate(((14, 5, 11, 6, 21), (25, 4, 6, 5, 14), (3.5, 9, 4.5, 6, 11), (28, 9, 4, 6, 8))):
        stone.block(t, 40 + i, *one)
    wide = lambda z: 7.6 + 1.2 * h(z // 3, 2, 8) - 0.13 * max(0, z - 2) ** 1.75
    for x, y, z in np.ndindex(N, AT + 9, 14):
        a, d = x - 15.5 + 1.2 * h(z // 4, 5, 8), AT - y
        if abs(a) <= wide(z):
            if d > 7:
                t.put(x, y, G + z, 0, fam, 0)
            elif d >= 0 or x in range(9, 23):
                t.cut(x, y, G + z)
        elif abs(a) <= wide(z) + 2 and t.occ[x, y, G + z] and d > 0:  # how the dark begins
            t.put(x, y, G + z, max(0, 1.1 - 0.25 * d), fam, 0)
    for u, long_ in ((10, 4), (14, 7), (18, 5)):  # they hang in it, under its brink
        for a, b in np.ndindex(3, 3):
            x, y = u + a, AT - 1 - b
            over = next((z for z in range(4, 16) if t.occ[x, y, G + z]), 0)
            for k in range(long_ - 2 * (a != 1) - 2 * (b != 1) if over > 4 else 0):
                t.put(x, y, G + over - 1 - k, 2.4 + 0.3 * k, "sinter", 0)
    stone.mossy(t, 5, 26, 5, 6)
    stone.mossy(t, 9, 6, 6, 6)
    return t


def breach(seed=0):
    """The ruin's: a gate of which one pillar stands with the beginning of its arch. The other is broken, and what fell lies about."""
    fam = stone.WALLS["ruin"]
    t = tiles.floor(seed)
    stair(t, 8, 23, fam, 0.8)
    ragged = lambda u: 3 + int(5 * (h(u // 4, seed, 71) + 0.5))

    def told(u, d, z):
        a = u - 15.5
        left, right = 0 <= u <= 7, 24 <= u <= 31
        if not 0 <= d <= 9:
            return None
        r, way = math.hypot(a, z - 11), math.degrees(math.atan2(z - 11, a))
        if 7.5 < r < 12 and z >= 11 and d < 7 and u > 7 and way > 78 + 9 * h(z // 2, d // 2, 74) + 8 * (r > 10):  # the arch
            joint = (way + 8) % 24 < 3
            return (3.0 if r > 11 else 2.4 - 0.1 * d - 0.6 * joint), fam
        if left or right:
            top = 21 if left else 8 + int(4 * (h(u // 3, 4, 72) + 0.5))
            foot, cap = z < 3, left and z > 18
            inset = 0 if foot or cap else 1
            if z >= top or d < inset or (inset and u in (0, 7, 24, 31)):
                return None
            row = z // 6
            tone = 1.3 + 0.05 * z + 0.6 * h(row, u // 8, 73) - 0.6 * (z % 6 == 5) + 0.4 * (z % 6 == 4)
            return (3.0 if z == top - 1 and (d < 2 or not left) else tone - 0.05 * d), fam
        if d > 7 and z < ragged(u):  # what is left of the wall behind it
            return (2.4 if z == ragged(u) - 1 else max(0.2, 0.9 + 0.08 * z)), fam
        return None

    standing(t, told)
    for x0, y0, a, b, c, z0 in ((25, 22, 6, 4, 4, 0), (24, 14, 4, 5, 3, 0), (17, 13, 5, 4, 3, -9), (27, 27, 3, 3, 2, 0)):
        for x, y, z in np.ndindex(a, b, c):  # the stones of the arch, where they fell
            t.put(x0 + x, y0 + y, G + z0 + z, 1.7 + 0.3 * z + 0.7 * (z == c - 1), fam, 0)
    for x0, y0, r, high in ((3, 27, 2.6, 9), (29, 18, 2.2, 7), (4, 16, 2.0, 6)):
        tiles.tuft(t, x0, y0, r, high, seed + x0)
    stone.mossy(t, 7, 2, 4, 6)
    stone.mossy(t, 8, 29, 4, 4)
    return t


MOUTHS = {"halls": winding, "crypt": grave, "cave": den, "ruin": breach}
