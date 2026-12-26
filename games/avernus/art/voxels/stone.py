# The stone of a level: its ground and its walls, as each style has them (architect.STYLES). What tells one style from another is
# how the stone is worked: dressed in the halls, laid over the dead in a crypt, left as it grew in a cave, fallen in a ruin. All
# keep the same rules: one tile is one piece of the ground and the joints are the grid; a wall is as thick and as high as any
# other, dark at the foot, quiet on top, and every upper edge of it is in the light.
import math

import numpy as np

from kit import PAVING, TURF, h

N = 32
G = 12  # how deep a tile reaches under the floor
H = G + N

STONE = "slate"
ROCK = "slate"  # what is deep under the floor
EARTH = "gold"  # a band of earth between the paving and the rock
WALLS = {"halls": "crypt", "crypt": "tomb", "cave": "cave", "ruin": "old"}  # the family of each style's walls
SURFACES = (ROCK, *WALLS.values(), *sum(PAVING.values(), []), *TURF)  # stone, and the turf over it
SIDES = {"+x": lambda x, y: N - 1 - x, "-x": lambda x, y: x, "+y": lambda x, y: N - 1 - y, "-y": lambda x, y: y}


def edge(x, y):
    return min(x, N - 1 - x, y, N - 1 - y)


def patches(x, y, seed, size=8):
    """-0.5 to 0.5, running softly over so many voxels: rounded to quarters it lies in broad patches with clean rims, never as a grain."""
    i, j, u, v = x // size, y // size, x % size / size, y % size / size
    u, v = u * u * (3 - 2 * u), v * v * (3 - 2 * v)
    at = lambda a, b: h(a + 5 * seed, b, 77)
    return (at(i, j) * (1 - u) + at(i + 1, j) * u) * (1 - v) + (at(i, j + 1) * (1 - u) + at(i + 1, j + 1) * u) * v


def rounded(a, b, R):
    """How deep a place lies in what ends at some of its sides, with its corners cut round by R: `a` and `b` tell how far the
    nearest of its ends is along x and along y."""
    return min(a, b) if a >= R or b >= R else R - math.hypot(R - a, R - b)


def rock(t, lo=0):
    for x in range(N):
        for y in range(N):
            for z in range(lo, G - 2):
                if z >= G - 6:
                    t.put(x, y, z, 0.75 + (z - (G - 6)) * 0.12, EARTH, 0)
                else:
                    t.put(x, y, z, 0.9 * z / G, ROCK, 0)
    return t


# ---- the ground: how light it is at a place, how many voxels it lies lower there, and the family if it is not the floor's own


def dressed(seed):
    """A flagstone: a groove about it, and the stone's edge that catches the light."""
    base = 2.3 + h(seed, seed * 3, 9) * 0.3

    def at(x, y):
        e = edge(x, y)
        return base + patches(x, y, seed, 16) * 0.5 + (-1.1 if e == 0 else 0.45 if e == 1 else 0), e == 0

    return at


def inlaid(seed):
    """The floor over the dead: slabs with their corners cut, and a small dark stone where four of them meet."""
    base = 2.3 + h(seed, seed * 3, 9) * 0.3

    def at(x, y):
        e, corner = edge(x, y), min(x, N - 1 - x) + min(y, N - 1 - y)
        if corner < 5:
            return 1.45 + 0.4 * (corner == 4), 0
        low = e == 0 or corner == 5
        return base + patches(x, y, seed, 16) * 0.5 + (-1.1 if low else 0.45 if e == 1 or corner < 8 else 0), low

    return at


def trodden(seed):
    """The ground of a cave: hollows as shallow as a voxel, and cracks that wander along the grid, with gaps in them."""
    base = 2.2 + h(seed, seed * 3, 9) * 0.2
    hollow = lambda x, y: edge(x, y) > 3 and patches(x, y, seed, 11) < -0.24

    def at(x, y):
        rims = []
        for i, (far, along) in enumerate(((x, y), (N - 1 - x, y), (y, x), (N - 1 - y, x))):
            strays = round(1.6 * math.sin(math.pi * (along + 0.5) / N) * (1 + 2 * h(along // 5, seed + 3, i)))
            rims.append((far - strays, h(along // 6, seed, 20 + i) > -0.2))
        e, cracked = min(rims)
        crack, low = e < 0 or (e == 0 and cracked), hollow(x, y)
        lip = not low and any(hollow(x + a, y + b) for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)))
        tone = -0.9 * (e == 0 and cracked) - 0.3 * low + 0.35 * (lip or (e == 1 and cracked))
        return base + 0.5 * patches(x, y, seed, 11) + tone, crack or low

    return at


def broken(seed, hue):
    """A flagstone of a ruin: whole, or cracked across, with a part of it sunk and moss in the cracks, or with a corner gone. The
    greener the hue, the fewer are whole: so what is broken lies together, and there is calm floor between."""
    base = 2.3 + h(seed, seed * 3, 9) * 0.3
    kind = seed % 8 // 2
    kind = kind if hue >= (0, 1, 4, 2)[kind] else 0

    def at(x, y):
        e = edge(x, y)
        lines = (
            (),
            (x + y - 27 + round(1.6 * math.sin((x - y) / 6)),),
            (y - 12 - x // 5 + x // 7 % 2, x - 20 + y // 6 - y // 6 % 2 if y > 14 else 9),
            (x - y - 9 + round(1.5 * math.sin((x + y) / 5)),),
        )[kind]
        near = min([abs(line) for line in lines] or [9])
        gone = kind == 2 and x + y > 50 + 9 * h(x // 3, y // 3, 5) - abs(x - y) / 3
        if gone or near < 0.6 + (h(x // 3, y // 3, seed) > 0.1):
            green = h(x // 4, y // 4, seed + 40) > -0.1
            return (1.95, 1, "moss") if green else (1.35, 1, "loam")
        sunk = kind % 2 and lines[0] < 0
        tone = -1.1 if e == 0 else 0.45 if e == 1 else 0.3 * (near < 2)
        return base + patches(x, y, seed, 16) * 0.5 - 0.35 * sunk + tone, e == 0 or sunk

    return at


def floor(t, ctx, hue):
    """One tile is one piece of the ground, of one of the hues of its style; the joints between them are the grid."""
    rock(t)
    ground = {"halls": dressed, "crypt": inlaid, "cave": trodden, "ruin": lambda seed: broken(seed, hue)}
    at = ground[ctx.style](t.seed)
    for x, y in np.ndindex(N, N):
        tone, low, *fam = at(x, y)
        top = G - 1 - int(low)
        for z in range(G - 2, top + 1):
            t.put(
                x, y, z, tone - 0.35 - (top - z) * 0.3 - 0.3 * (ctx.damp > 0.75), *(fam or [PAVING[ctx.style][hue]]), 0
            )
    return t


# ---- the walls. A side is open where it looks on ground: at `u` along it and `d` behind it, a place of the tile is this one.
PLACE = {
    "+x": lambda u, d: (N - 1 - d, u),
    "-x": lambda u, d: (d, u),
    "+y": lambda u, d: (u, N - 1 - d),
    "-y": lambda u, d: (u, d),
}
ENDS = {"+x": ("-y", "+y"), "-x": ("-y", "+y"), "+y": ("-x", "+x"), "-y": ("-x", "+x")}  # what a side runs between
BH, BL = 8, 16  # a brick's height and length


def ordinal(k):
    return sum(map(ord, k))


def tops(t, lowest=8):
    """Whatever a wall ends in is quiet. Its rim over open ground lies in the light and draws the room, and the rim of what has
    broken out of it is a little lighter than the rest."""
    high = np.where(t.occ.any(2), H - 1 - t.occ[:, :, ::-1].argmax(2), 0)
    far = lambda x, y: min([f(x, y) for k, f in SIDES.items() if t.ctx.side(k) != "wall"] or [99])
    for x, y in np.argwhere(high >= G + lowest):
        broken = high[max(0, x - 1) : x + 2, max(0, y - 1) : y + 2].min() < high[x, y] - 1
        tone = 3.0 if far(x, y) < 4 else 2.1 if broken else 1.6
        t.put(x, y, high[x, y], tone, WALLS[t.ctx.style], 0)


def bricks(t, open_, plain, ruined):
    """Bricks 8 high and 16 long in a running bond, each with its own tone, the joints a tone darker; one capstone a tile. The
    silhouette is a foot that stands out, a body set back two voxels and a cap that hangs over it by one, with a buttress or half a
    pillar here and there. In a ruin the courses have fallen in from the top, in steps."""
    seed, fam = t.seed, WALLS["ruin" if ruined else "halls"]
    for x, y, zz in np.ndindex(N, N, N + 2):
        zz -= 2
        row = (zz + 8) // BH
        along = (x if min(y, N - 1 - y) <= min(x, N - 1 - x) else y) + (BL // 2 if row % 2 else 0)
        if zz == N - 1:
            if edge(x, y):
                # The top is quiet; its edge over open ground is in the light, and draws the room.
                t.put(x, y, G + zz, 3.1 if min([far(x, y) for far in open_.values()] or [99]) < 4 else 1.6, fam, 0)
            continue
        j = along // BL
        long_ = h(j + seed * 3, row, 31) > 0.2  # this joint is left out: a stone twice as long
        half = h(j + seed * 3, row, 32) < -0.38  # this brick is cut in two
        joint = zz >= 0 and (zz % BH == BH - 1 or along % BL == 0)
        brick = (j - (1 if long_ else 0) + seed * 3 + (50 if half and along % 8 > 4 else 0), row)
        tone = 1.0 + h(brick[0], brick[1], 3) * 0.7 + 1.3 * max(0, zz) / N
        lit = zz >= 0 and zz % BH == BH - 2  # a brick's upper edge
        t.put(x, y, G + zz, tone - 0.6 if joint else tone + 0.4 * lit, fam, 0)
    for k in open_:
        ks = ordinal(k)
        pick = 0 if plain else h(seed, ks, 83)
        butt = 10 + int((h(seed, ks, 84) + 0.5) * 7) if pick > 0.2 else None  # a buttress
        pillar = 13 if pick < -0.2 else None  # a half pillar
        pier = [end in open_ for end in ENDS[k]]  # a corner that juts out keeps its full stone
        breach, deep = (
            int((h(seed, ks, 85) + 0.5) * 4),
            (0, 3, 2, 1, 3, 0)[seed % 7],
        )  # where courses have fallen, and how many in the middle
        for u, zz in np.ndindex(N, N):
            row = (zz + 8) // BH
            b = h((u + (BL // 2 if row % 2 else 0)) // BL + seed * 3, row, 7)
            inset = 0 if zz < 4 else 1 if zz < 6 or zz >= 28 else 2 - (b > 0.45)
            if butt is not None and butt <= u < butt + 6:  # stepped back upward
                inset = min(inset, 0 if zz < 14 else 1 if zz < 19 else 2 if zz < 22 else 9)
            if pillar is not None and pillar <= u < pillar + 6:
                inset = 0 if zz < 4 or 24 <= zz < 28 else 1 if (zz < 6 or u in (pillar, pillar + 5)) else 0
            if (pier[0] and u < 6) or (pier[1] and u >= N - 6):
                inset = 0 if zz < 28 else inset
            if not plain and h(u // 8 + seed, ks, 81) > 0.4 and zz >= N - BH:
                inset = 5  # a stone of the top course lost, rarely
            fallen = deep - abs(u // 8 - breach) - (N - 1 - zz) // BH if ruined and not plain else 0
            if fallen > 0:
                inset = 5 + 6 * fallen
            for d in range(inset):
                t.cut(*PLACE[k](u, d), G + zz)
    if ruined:
        tops(t)


def column(t, ruined):
    """What stands free on all its sides is a pillar: a square foot, a round shaft with flutes, a square head. In a ruin it is
    broken off."""
    for x, y in np.ndindex(N, N):
        d, e = math.hypot(x - 15.5, y - 15.5), edge(x, y)
        flute = int((math.atan2(y - 15.5, x - 15.5) / math.pi + 1) * 8) % 2
        for z in range(N):
            foot = z < 5 and e >= (1 if z < 3 else 2)
            head = z >= 26 and e >= (1 if z >= 29 else 2)
            shaft = d <= (12.6 if 7 < z < 24 else 13.4) - (0.9 if flute and 7 < z < 24 else 0)
            if not (foot or head or shaft):
                t.cut(x, y, G + z)
                continue
            joint = 7 < z < 24 and z % 8 == 7
            tone = 1.0 + 1.3 * z / N + (0.5 if z in (4, 25, 28) else 0) - (0.5 if joint else 0)
            tone -= 0.3 if shaft and flute and 7 < z < 24 else 0
            t.put(x, y, G + z, tone + (0.6 if z == N - 1 and e < 4 else 0), WALLS[t.ctx.style], 0)
        if ruined:
            t.occ[x, y, G + 17 + round(5 * h((x + y) // 6, (x - y) // 6, 5)) :] = False
    if ruined:
        tops(t)


def niches(t, open_, plain):
    """The wall of a crypt: a foot, a cornice, and between two half pillars a round-headed niche for the dead: empty, shut with a
    slab, or with what is left of them on its shelves."""
    seed, fam = t.seed, WALLS["crypt"]
    for x, y, zz in np.ndindex(N, N, N + 2):
        zz -= 2
        tone, there = 1.0 + 1.2 * max(0, zz) / N, True
        for k, far in open_.items():
            u, d = (y if "x" in k else x), far(x, y)
            off = abs(u - 15.5)
            arch = not plain and 5 <= zz and off < 11 and (zz <= 14 or off * off + (zz - 14) ** 2 < 132)
            if zz >= 0 and d < (6 if arch else 0 if zz < 4 or zz >= 27 else 1):
                there = False
            if d < 8:
                joint = 4 <= zz < 27 and (zz % 12 == 3 or (plain and u % 16 == (zz // 12 % 2) * 8))
                tone += 0.5 if zz in (3, 26, 30) else -0.5 if arch else -0.4 * joint
        if there and (zz < N - 1 or edge(x, y)):
            t.put(x, y, G + zz, tone, fam, 0)
    tops(t)
    for k in open_ if not plain else ():
        fill = (None, "slab", "skulls", "slab", None, "bones")[(seed % 7 + ordinal(k)) % 6]
        put = lambda u, d, zz, tone, fam=fam: t.put(*PLACE[k](u, d), G + zz, tone, fam, 0)
        if fill == "slab":  # a voxel behind the face, with a ring to draw it by
            for u, zz in np.ndindex(N, N):
                off = abs(u - 15.5)
                if off < 10 and 5 <= zz and (zz <= 14 or off * off + (zz - 14) ** 2 < 108):
                    ring = 6.6 < (u - 15.5) ** 2 + (zz - 13) ** 2 < 14
                    for d in range(3 - ring, 6):
                        put(u, d, zz, 2.0 + 0.02 * zz + 0.45 * ring + 0.4 * (zz == 5), fam)
        elif fill:
            for u in range(5, 27):  # a shelf
                for d in range(2, 6):
                    put(u, d, 13, 2.2 + 0.4 * (d == 2))
            for i in range(3):
                if fill == "skulls" and i != seed % 3:
                    skull(put, 6 + 7 * i, 5 + 0)
                if fill == "bones" or i == seed % 3:
                    for q, zz in np.ndindex(3, 4):  # the ends of long bones
                        for d in range(3, 6):
                            put(6 + 7 * i + 2 * q + zz % 2, d, 5 + 2 * (zz // 2) + zz % 2, 2.4 - 0.5 * (zz % 2), "bone")
            skull(put, 9 + 7 * (seed % 2), 14)


def skull(put, u, zz):
    """A skull that looks out of a wall: five wide, five high, and two dark eyes."""
    for a, b, d in np.ndindex(5, 5, 3):
        if (b == 0 and a in (0, 4)) or (b == 4 and a in (0, 4)):
            continue
        eye = b == 2 and a in (1, 3)
        put(u + a, 3 + d, zz + b, 0.4 if eye else 2.5 + 0.25 * b - 0.6 * (b == 0), "bone")


def strips(seed, off, least=5):
    """A side of the tile cut into strips of unequal width: for each place along it where its strip begins, and where the next does."""
    out = []
    while len(out) < N:
        at = len(out)
        wide = least + int((h(at + 31 * seed, off, 17) + 0.5) * 6)
        wide = N - at if N - at - wide < least else wide
        out += [(at, at + wide)] * wide
    return out


def boulders(t, open_, plain, low=False):
    """The rock about a cave: upright blocks of unequal width, the low ones in front, each with its top in the light. It goes
    round every corner, and what stands free is a heap of them."""
    fam = WALLS["cave"]
    xs, ys = (strips(t.seed, off, 8 if low else 5) for off in (1, 2))
    for x, y in np.ndindex(N, N):
        (x0, x1), (y0, y1) = xs[x], ys[y]
        chance = lambda what: h(x0 + 40 * t.seed, y0, what)
        middle = (x0 + x1 - 1) / 2, (y0 + y1 - 1) / 2
        far = [min([f(*middle) for k, f in open_.items() if axis in k] or [99]) for axis in "xy"]
        deep = rounded(*far, 14) + 2.4 * chance(61)
        high = 5 + 2.8 * deep + 13 * chance(62) if deep < 7 else 23 + 0.9 * (deep - 7) + 8 * chance(62)
        high = N if deep >= 15 else max(0, min(N, round(high)))
        if plain:  # A face as even as any other wall's, on a foot.
            deep = min(f(x, y) for f in open_.values()) if open_ else 99
            high = 4 if deep < 2 else N
        if low:
            high = round(min(5, 2 + 0.6 * deep) + 3 * chance(66)) if high else 0
        rim = min(x - x0, x1 - 1 - x, y - y0, y1 - 1 - y) == 0
        own, seen = 0.5 * chance(63), deep < (5 if plain else 8 if low or high == N else 99)
        for zz in range(-2, high):
            if zz < 0:
                t.put(x, y, G + zz, 1.0, PAVING["cave"][2], 0)
            elif zz == high - 1:
                t.put(x, y, G + zz, 1.5 + (0.9 * zz / N + 0.45 + 0.35 * rim + own) * seen, fam, 0)
            else:
                bed = (zz + round(2 * chance(64))) // 6
                t.put(x, y, G + zz, 0.8 + 1.1 * zz / N + own + 0.35 * h(bed, 3, 65) - 0.25 * (zz < 2), fam, 0)


def wall(t, ctx, plain=False, low=False):
    """A wall by the sides at which it looks on open ground. `plain`: built for a doorway or to be cut low, whole on top, with no
    pillar and nothing in it or on it. `low`: the rock of a cave is not cut, it lies low."""
    rock(t)
    t.ctx = ctx
    open_ = {k: far for k, far in SIDES.items() if ctx.side(k) != "wall"}
    ruined = ctx.style == "ruin"
    if ctx.style == "crypt":
        niches(t, open_, plain)
    elif ctx.style == "cave":
        boulders(t, open_, plain, low)
    else:
        bricks(t, open_, plain, ruined)
        if len(open_) == 4 and not plain:
            column(t, ruined)
    for k in open_ if not plain and not low else ():
        age(t, k, ctx.damp + 0.4 * (ctx.side(k) in ("water", "grass")))
    return t


def lowered(t):
    """A wall cut low, so that what is behind it shows: the same wall without its middle, its cap on its foot. (The cap is darker than
    up there, for the lamps are near.)"""
    foot, cap = G + 3, 3
    t.occ[:, :, foot : foot + cap] = t.occ[:, :, -cap:] & t.occ[:, :, foot - 1 : foot]
    t.rgb[:, :, foot : foot + cap] = t.rgb[:, :, -cap:]
    t.rgb[:, :, foot + cap - 1] = t.rgb[:, :, foot + cap - 1] * 0.8
    t.occ[:, :, foot + cap :] = False
    return t


def low_wall(t, ctx):
    """Of a pillar stands the foot and a stump of the shaft, high enough to be known for one; its cut is stone, or it would be a well."""
    if ctx.style == "cave":
        return wall(t, ctx, low=True)
    if "wall" in map(ctx.side, SIDES):
        return lowered(wall(t, ctx, plain=True))
    wall(t, ctx, plain=ctx.style == "crypt")
    t.occ[:, :, G + 12 :] = False
    if ctx.style != "halls":
        tops(t)
        return t
    for x, y in np.argwhere(t.occ[:, :, G + 11]):
        d = math.hypot(x - 15.5, y - 15.5)
        t.put(x, y, G + 11, 2.4 if d > 10.4 else 1.5 if d > 9.4 or d % 4 > 1 else 1.25, WALLS["halls"], 0)
    return t


# Stones that fell from a wall and lie at its foot: how far along it and before it each lies, how long it still is, and whether it
# lies across. Of rock there are lumps instead, as wide as that, each a little higher than the one before.
FALLEN = (
    ((8, 2, 6, False), (20, 5, 3, True)),
    ((18, 3, 6, True),),
    ((13, 2, 3, False),),
    ((10, 6, 6, False), (21, 2, 3, False)),
)


def fallen(t, ctx, k):
    """What fell from the wall at a side of the ground."""
    fam, which = WALLS[ctx.style], t.seed // 2
    more = (
        [(u + 5, d + 4, long_, not across) for u, d, long_, across in FALLEN[which - 1]] if ctx.style == "ruin" else []
    )
    for i, (u0, d0, long_, across) in enumerate([*FALLEN[which], *more]):
        natural = ctx.style == "cave"
        high = 2 + long_ // 3 + i if natural else 3
        for a, b, z in np.ndindex(3 if across else long_, long_ if across or natural else 3, high):
            x, y = PLACE[k](u0 + a, d0 + b)
            t.put(x, y, G + z, 1.4 + (0.5 if z == high - 1 else 0) + h(u0, d0, 97) * 0.3, fam, 0)


def sill(t, ctx, k):
    """What lies at a side of the ground where that of another style begins: a row of long stones, a voxel higher than both."""
    fam = WALLS[ctx.style]
    for u, (start, end) in enumerate(strips(t.seed, 4, 8)):
        for d, z in np.ndindex(6, 2):
            joint = u == start or d == 5
            tone = 1.2 if joint else 2.5 + 0.5 * h(start, t.seed, 41) + 0.4 * (d == 4)
            t.put(*PLACE[k](u, d), G - 1 + z * (not joint), tone, fam, 0.15)


# ---- how old it is


def skin(t, k, u, z, reach=6):
    """The outermost voxel of the face `k` at (u, z above the floor), or None."""
    for d in range(reach):
        x, y = PLACE[k](u, d)
        if t.occ[x, y, G + z]:
            return (x, y, G + z)
    return None


def shade(t, p, f):
    if p is not None:
        t.rgb[p] = t.rgb[p].astype(int) * int(f * 100) // 100


def age(t, k, damp):
    """Age on a face, each as a form with a cause: streaks where water ran down, a patch of lichen where it is damp, a crack that
    steps down along the joints, moss on whatever is wet and level, and strands that hang from a broken top."""
    seed, ks, fam = t.seed, ordinal(k), WALLS[t.ctx.style]
    r = lambda i: h(seed * 7 + i, ks, 96) + 0.5
    built = t.ctx.style != "cave"
    for i in range(2 * built):  # rain streaks
        if r(i) < 0.6:
            continue
        u0 = 3 + int(r(10 + i) * 22)
        length = 10 + int(r(30 + i) * 12)
        for du in range(5):  # longest in the middle, and hardly seen where it ends
            long_ = length * (0.4, 0.8, 1, 0.7, 0.3)[du]
            for q in range(int(long_)):
                shade(t, skin(t, k, u0 + du, 27 - q), 0.72 + 0.26 * q / long_)
    if damp > 0.35:  # lichen
        for i in range(1 + (r(40) > 0.5)):
            u0 = 4 + int(r(50 + i) * 24)
            z0 = 5 + int(r(60 + i) * 16)
            rad = 2 + int(r(70 + i) * 3)
            for du in range(-rad, rad + 1):
                for dz in range(-rad, rad + 1):
                    if abs(du) + abs(dz) * 1.4 + h(du + u0, dz + z0, 98) * 2.2 > rad:
                        continue
                    p = skin(t, k, u0 + du, z0 + dz) if 0 <= u0 + du < N else None
                    if p:
                        t.put(p[0], p[1], p[2], 2.7 - (abs(du) + abs(dz)) * 0.25, "marsh", 0.15)
    if built and r(80) > 0.62:  # a crack along the joints
        u = 8 * (1 + int(r(81) * 2))
        z = 27
        side = 1 if r(82) > 0.5 else -1
        while z > 6:
            for q in range(4):
                p = skin(t, k, u, z - q)
                if p:
                    t.cut(*p)
                    p2 = skin(t, k, u, z - q)
                    t.put(p2[0], p2[1], p2[2], 0.6, fam, 0) if p2 else None
            z -= 4
            for q in range(4):
                p = skin(t, k, u + side * q, z)
                if p:
                    t.put(p[0], p[1], p[2], 0.6, fam, 0)
            u += side * 4
            if not 2 <= u < N - 2:
                break
    if damp > 0.6:  # moss on the top edge
        for u in range(N):
            for d in range(int((h(u // 3 + seed, 41, ks % 7) + 0.5) * (5 if built else 12) * damp)):
                x, y = PLACE[k](u, d + 1)
                top = np.nonzero(t.occ[x, y, G:])[0]
                if len(top) and top[-1] > (20 if built else 2):
                    t.put(x, y, G + top[-1], 1.7 + (h(u + seed, 42, ks % 7) + 0.5) * 0.9, "moss", 0.25)
    if t.ctx.style == "ruin":  # strands
        for i in range(3):
            r = lambda q: h(seed * 5 + i, ks, 120 + q) + 0.5
            u0, long_ = int(r(0) * 26), 5 + int(r(1) * 12)
            for du in range(5):
                hang = [p for p in (skin(t, k, u0 + du, z, 16) for z in range(N - 1, 4, -1)) if p]
                for j, p in enumerate(hang[: int(long_ * (0.45, 1, 0.7, 0.9, 0.35)[du])]):
                    t.put(*p, 2.3 - 1.2 * j / long_, "moss", 0.2)
