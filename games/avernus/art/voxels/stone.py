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
SURFACES = (ROCK, *WALLS.values(), "sinter", *sum(PAVING.values(), []), "grave", *TURF)  # stone, and the turf over it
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
    base = 2.3 + h(seed, seed * 3, 9) * 0.12

    def at(x, y):
        e, corner = edge(x, y), min(x, N - 1 - x) + min(y, N - 1 - y)
        if corner < 7:
            return 1.25 + 0.4 * (corner == 6) + 0.2 * (corner < 3), 0, WALLS["crypt"]
        low = e == 0 or corner == 7
        return base + patches(x, y, seed, 16) * 0.35 + (-1.1 if low else 0.4 if e == 1 or corner < 10 else 0), low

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
OVER = ("halls", "crypt", "cave")  # the styles whose walls an eye among them sees go on, as high again: those of a ruin have fallen in
BH, BL = 8, 16  # a brick's height and length
FOOT, BACK = 4, 8  # how high the bench is along the walls of a crypt, and how far behind its brink they stand


def ordinal(k):
    return sum(map(ord, k))


# An open side of a wall is a face: a function that tells of a place, so far along it and so high, how deep behind the side the
# stone begins there, how light it is and of which family. (The engine lights the level in blocks of four voxels, and what has air
# over it is in the shade of what stands about. So what shall be seen as it is painted lies no deeper than 2, or from 4 to 6, and
# what shall be dark is painted dark.)
def light(z):
    """How much of the light there is so high on a wall: the more the higher, and over where the walls end for an eye above them the
    less again."""
    return min(max(0, z), 2 * N - z) / N


def relief(face, over):
    """All that a face tells, as three arrays, from so high over the floor."""
    return [np.array([[face(u, over + z)[i] for z in range(N)] for u in range(N)]) for i in range(3)]


def behind(deep, nook):
    """How far every place of a tile lies behind the faces of its wall, by how deep each of them begins; less than 0 before them. Of
    a wall that looks on open ground at two sides what is behind both of them stands, of a nook what is behind one."""
    x, y = np.indices((N, N))
    far = [SIDES[k](x, y)[..., None] - begins[y if "x" in k else x] for k, begins in deep.items()]
    return np.max(far, 0) if nook else np.min([np.full((N, N, N), N), *far], 0)


def hew(t, faces, nook, low, over):
    """What its faces leave of a wall. Its top is quiet, but its brink lies in the light and draws the room; so does every ledge
    under that, the lower the less."""
    told, fam, high = {k: relief(face, over) for k, face in faces.items()}, WALLS[t.ctx.style], 6 if low else N
    far = behind({k: deep for k, (deep, *_) in told.items()}, nook)
    far[:, :, high - 1] -= low  # (The brink of a low one is worn.)
    far[:, :, high:] = -1
    for x, y, z in np.ndindex(N, N, 0 if over else 2):
        t.put(x, y, G - 1 - z, 1.0, fam, 0)  # what the ground before its foot shows
    for x, y, z in np.argwhere(far >= 0):
        tone, hue = 1.0 + 1.1 * light(over + z), fam
        for k, (deep, tones, hues) in told.items():
            u = y if "x" in k else x
            if SIDES[k](x, y) - deep[u, z] <= far[x, y, z]:
                tone, hue = tones[u, z], hues[u, z]
        if z == high - 1:
            tone = (3.0 if far[x, y, z] < 3 else 1.6) * (0.9 if low else 1)
        elif far[x, y, z + 1] < 0:
            tone = 1.7 + 1.2 * light(over + z) + 0.5 * (far[x, y, z] < 2)
        t.put(x, y, G + z, tone, hue, 0)


def tops(t, low=G + BH):
    """Whatever a wall ends in is quiet, but for what is as `low` as its foot. Its rim over open ground lies in the light and draws
    the room, and the rim of what has broken out of it is a little lighter than the rest."""
    high = np.where(t.occ.any(2), H - 1 - t.occ[:, :, ::-1].argmax(2), 0)
    for x, y in np.argwhere(high >= low):
        broken = high[max(0, x - 1) : x + 2, max(0, y - 1) : y + 2].min() < high[x, y] - 1
        tone = 3.0 if t.rim[x, y] else 2.1 if broken else 1.6
        t.put(x, y, high[x, y], tone, WALLS[t.ctx.style], 0)


def bricks(t, over):
    """Bricks 8 high and 16 long in a running bond, each with its own tone, the joints a tone darker; one capstone a tile."""
    seed, fam = t.seed, WALLS[t.ctx.style]
    for x, y, zz in np.ndindex(N, N, N if over else N + 2):
        zz -= 0 if over else 2
        row = (zz + over + 8) // BH
        along = (x if min(y, N - 1 - y) <= min(x, N - 1 - x) else y) + (BL // 2 if row % 2 else 0)
        if zz == N - 1:
            if edge(x, y):
                # The top is quiet; its edge over open ground is in the light, and draws the room.
                t.put(x, y, G + zz, 3.1 if t.rim[x, y] else 1.6, fam, 0)
            continue
        j = along // BL
        long_ = h(j + seed * 3, row, 31) > 0.2  # this joint is left out: a stone twice as long
        half = h(j + seed * 3, row, 32) < -0.38  # this brick is cut in two
        joint = zz >= 0 and (zz % BH == BH - 1 or along % BL == 0)
        brick = (j - (1 if long_ else 0) + seed * 3 + (50 if half and along % 8 > 4 else 0), row)
        tone = 1.0 + h(brick[0], brick[1], 3) * 0.7 + 1.3 * light(zz + over)
        lit = zz >= 0 and zz % BH == BH - 2  # a brick's upper edge
        t.put(x, y, G + zz, tone - 0.6 if joint else tone + 0.4 * lit, fam, 0)


def set_back(seed, k, pier, plain, ruined, over):
    """How deep a side of bricks begins at each place: a foot that stands out, a body set back two voxels and a cap that hangs over
    it by one, with a buttress or half a pillar here and there. A corner that juts out (`pier`: at which ends) keeps its full stone.
    In a ruin the courses have fallen in from the top, in steps."""
    ks, deep = ordinal(k), np.zeros((N, N), int)
    pick = 0 if plain else h(seed, ks, 83)
    butt = 10 + int((h(seed, ks, 84) + 0.5) * 7) if pick > 0.2 else None  # a buttress
    pillar = 13 if pick < -0.2 else None  # a half pillar
    # Where courses have fallen, and how many in the middle.
    breach, lost = int((h(seed, ks, 85) + 0.5) * 4), (0, 3, 2, 1, 3, 0)[seed % 7] if ruined and not plain else 0
    for u, zz in np.ndindex(N, N):
        row = (zz + over + 8) // BH
        b = h((u + (BL // 2 if row % 2 else 0)) // BL + seed * 3, row, 7)
        inset = 1 if zz >= 28 else 2 - (b > 0.45) if zz >= 6 or over else 0 if zz < 4 else 1
        if butt is not None and butt <= u < butt + 6 and not over:  # stepped back upward
            inset = min(inset, 0 if zz < 14 else 1 if zz < 19 else 2 if zz < 22 else 9)
        if pillar is not None and pillar <= u < pillar + 6 and not over:
            inset = 0 if zz < 4 or 24 <= zz < 28 else 1 if (zz < 6 or u in (pillar, pillar + 5)) else 0
        if (pier[0] and u < 6) or (pier[1] and u >= N - 6):
            inset = 0 if zz < 28 else inset
        if not plain and h(u // 8 + seed, ks, 81) > 0.4 and zz >= N - BH:
            inset = 5  # a stone of the top course lost, rarely
        fallen = lost - abs(u // 8 - breach) - (N - 1 - zz) // BH
        deep[u, zz] = 5 + 6 * fallen if fallen > 0 else inset
    return deep


def tombs(seed, k):
    """The wall of a crypt, behind the bench at its foot: rows of big stones, quiet, under a cornice."""
    r = lambda *at: h(13 * (seed + 9 * ordinal(k)) + at[0], at[1] + 5, 77) + 0.5
    joints = [[8 + int(12 * r(i, 1)), *([25 + int(4 * r(i, 2))] if r(i, 3) > 0.6 else [])] for i in range(7)]

    def face(u, z):
        if z < FOOT or z % N >= N - FOOT:
            return (0, 1.15, WALLS["crypt"]) if z < FOOT else (BACK - 1, 2.1, WALLS["crypt"])
        row, up = divmod(z - FOOT, 8)
        own = r(row, 40 + sum(u >= joint for joint in joints[row])) - 0.5
        tone = 1.25 + 0.7 * light(z) - (0.45 if u in joints[row] or up == 0 else -0.28 * own - 0.25 * (up == 7))
        return BACK, tone, WALLS["crypt"]

    return face


def strata(seed, feet):
    """Rock as it was laid down, in beds of unequal thickness that begin at these heights: what tells of a place along it which bed
    it is in, by how much the brink swings out of line there, and how light the rock is among the others. At its ends it is in line
    with its neighbour."""
    r = lambda i: h(seed, i, 9) + 0.5
    ends = 5 + int(3 * r(1)), 15 + int(4 * r(2)), 26 + int(2 * r(4))

    def at(u, z):
        i, bed = sum(u >= end for end in ends), sum(z >= foot for foot in feet)
        return bed, int(6 * r(10 + 5 * bed + i)) - 2 if i in (1, 2) else 0, r(40 + 5 * bed + i) - 0.5

    return at


def beds(seed, k):
    """The rock about a cave: each bed a step back over the one under it."""
    feet = 11, 15, 26, N, N + 13, N + 25
    at = strata(seed * 7 + ordinal(k), feet)

    def face(u, z):
        bed, wave, own = at(u, z)
        tone = 0.95 + 1.05 * light(z) + 0.45 * (bed == 1) + 0.3 * own - 0.4 * (z in feet)
        return max(0, (1, 4, 6, 9, 11, 13, 14)[bed] + wave), tone, WALLS["cave"]

    return face


# What the faces of a wall are cut to; the others are laid of bricks.
HEWN = {"crypt": tombs, "cave": beds}


def wall(t, ctx, plain=False, low=False, over=0):
    """A wall by the sides at which it looks on open ground; or a nook, which that touches only at the corner "+x+y". `plain`: built
    for a doorway or to be cut low, whole on top, with no pillar and nothing in it or on it. `low`: the rock of a cave is not cut,
    it lies low. `over`: what goes on from so high over the floor, for an eye among the walls."""
    if not over:
        rock(t)
    t.ctx, nook = ctx, "+x+y" in ctx.nb
    open_ = ["+x", "+y"] if nook else ctx.open()
    t.rim = behind({k: np.zeros((N, N)) for k in open_}, nook)[:, :, 0] < 4
    if ctx.style in HEWN:
        faces = {k: HEWN[ctx.style](t.seed, k) for k in open_}
        if nook:  # It goes on as the walls beside it end.
            faces = {k: lambda u, z, face=face: face(N - 1, z) for k, face in faces.items()}
        hew(t, faces, nook, low, over)
    else:
        ruined, plain = ctx.style == "ruin", plain or nook
        piers = {k: [end in open_ and not nook for end in ENDS[k]] for k in open_}
        bricks(t, over)
        t.occ[:, :, G:] &= behind({k: set_back(t.seed, k, piers[k], plain, ruined, over) for k in open_}, nook) >= 0
        if ruined:
            tops(t)
    for k in open_ if not (plain or low or nook or over) else ():
        age(t, k, ctx.damp + 0.4 * (ctx.side(k) in ("water", "grass")))
    return t


def brink(t, ctx):
    """The pale line along the top of a wall at the side "+x", alone. It is laid over one that something is built into, where what is
    beside that is cut low: there it has no face."""
    for x, y in np.ndindex(3 if ctx.style in HEWN else 4, N):
        t.put(N - 1 - x, y, H - 1, 3.1 if ctx.style == "halls" else 3.0, WALLS[ctx.style], 0)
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


def stump(t, ctx):
    """What stands free on all its sides is a pillar: the square foot of one and a stump of its shaft with the flutes, high enough to be
    known for one. Its cut is stone, or it would be a well."""
    rock(t)
    t.ctx = ctx
    for x, y, z in np.ndindex(N, N, 14):
        z -= 2
        d, e = math.hypot(x - 15.5, y - 15.5), edge(x, y)
        flute = z > 7 and int((math.atan2(y - 15.5, x - 15.5) / math.pi + 1) * 8) % 2
        shaft = d <= (12.6 if z > 7 else 13.4) - 0.9 * flute
        if shaft or (z < 5 and e >= (z >= 0) + (z > 2)):
            tone = 1.0 + 1.3 * max(0, z) / N + 0.5 * (z == 4) - 0.3 * (shaft and flute)
            if z == 11:
                tone = 2.4 if d > 10.4 else 1.5 if d > 9.4 or d % 4 > 1 else 1.25
            t.put(x, y, G + z, tone, WALLS[ctx.style], 0)
    for k in SIDES:
        age(t, k, ctx.damp)
    return t


def low_wall(t, ctx):
    """A wall that would hide the ground behind it."""
    if ctx.style == "cave":
        return wall(t, ctx, low=True)
    return lowered(wall(t, ctx, plain=True)) if "wall" in map(ctx.side, SIDES) else stump(t, ctx)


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
    fam, starts = WALLS[ctx.style], [0]
    while starts[-1] < N - 15:  # none is shorter than eight
        starts.append(starts[-1] + 8 + int((h(starts[-1] + 31 * t.seed, 4, 17) + 0.5) * 6))
    starts = [start for start in starts if start <= N - 8]
    for u, d, z in np.ndindex(N, 6, 2):
        start = max(start for start in starts if start <= u)
        joint = u == start or d == 5
        tone = 1.2 if joint else 2.5 + 0.5 * h(start, t.seed, 41) + 0.4 * (d == 4)
        t.put(*PLACE[k](u, d), G - 1 + z * (not joint), tone, fam, 0.15)


# ---- what has grown in a cave. A drop leaves stone where it falls, in growths that lie on one another as the beds of the rock do,
# the last of them the palest. How the drops come tells the shape: seldom, and it is a candle, as wide all the way down; often, a cone;
# from many places at once, a dome; from high up, now more of them and now fewer, a pile of plates.

# How wide each is so far under its tip, and how thick its growths are, at least and at most.
SHAPES = {
    "candle": (lambda d, wide, high: wide * math.sqrt(1 - max(0, 1 - d / wide / 1.6) ** 2), 4, 8),
    "cone": (lambda d, wide, high: 1 + wide * math.tanh(0.35 * d / wide), 3, 6),
    "dome": (lambda d, wide, high: wide * math.sqrt(1 - (1 - d / high) ** 2), 3, 5),
    "plates": (lambda d, wide, high: min(1 + d, wide * (0.5 + 0.5 * d / high)), 5, 7),
}
# What stands on a cell: where each has grown, its shape, how wide and how high it is.
GROWN = (
    ((14, 14, "cone", 10, 28), (23, 22, "cone", 6, 10)),
    ((12, 12, "candle", 3.9, 28), (20, 16, "candle", 3.5, 17), (12, 22, "candle", 3, 9)),
    ((15, 15, "plates", 9.5, 27),),
    ((15, 16, "dome", 12, 12), (12, 13, "cone", 6, 24), (20, 20, "candle", 3, 16)),
    ((12, 13, "cone", 7.5, 25), (21, 11, "cone", 6, 17), (19, 21, "cone", 6.5, 13), (9, 23, "cone", 5, 7)),
    ((20, 12, "plates", 7.5, 25), (11, 20, "plates", 6.5, 15)),
    ((18, 13, "cone", 8, 20), (11, 18, "candle", 3.3, 26), (22, 23, "cone", 5, 8)),
    ((16, 15, "dome", 10.5, 9), (17, 13, "candle", 4.2, 23), (9, 22, "cone", 5, 11)),
    ((13, 14, "candle", 4.6, 21), (21, 12, "candle", 3.4, 28), (22, 21, "dome", 6.5, 6)),
    ((11, 12, "cone", 7, 15), (20, 12, "cone", 6, 11), (13, 21, "cone", 6, 10), (22, 21, "cone", 7, 17)),
    ((13, 13, "plates", 8, 21), (22, 21, "candle", 3.2, 14), (12, 24, "cone", 5, 7)),
    ((16, 16, "cone", 13, 19), (18, 13, "candle", 3, 26)),
)
FLAT = ((15.5, 15.5, "dome", 11, 6),)  # low and broad: a torch stands on it


def growths(seed, high, least, most):
    """How far under the tip of a dripstone each of its growths begins, and its foot: the tip is rounded in two thin ones, and of the
    others no two that follow are as thick."""
    ends = [0, 2, 4]
    while high - ends[-1] >= least + most:
        thick = least + round((h(seed, len(ends), 5) + 0.5) * (most - least))
        ends.append(ends[-1] + thick + (thick == ends[-1] - ends[-2]))
    return [*ends, high]


def lay(t, z, deep, above, high, own, fam):
    """One level of what stands free, by how deep each place lies in it and in the one above it: what shows from above is light, its
    brink the most, and its sides are lighter the higher they are."""
    for at in map(tuple, np.argwhere(deep >= 0)):
        tone = 2.2 + 1.2 * z / high + 0.45 * (deep[at] < 1.5) if above[at] < 0 else 1.2 + 1.5 * z / high + own
        t.put(*at, G + z, tone, fam, 0)


def drip(t, seed, x0, y0, shape, wide, high):
    """One dripstone, from its tip down. No growth lies quite in the middle, or is quite round."""
    width, least, most = SHAPES[shape]
    ends, above = growths(seed, high, least, most), np.full((N, N), -1.0)
    for i, (top, foot) in enumerate(zip(ends, ends[1:])):
        own, strays = [h(seed, i, n) for n in range(4)], (0.5 if shape == "plates" else 0.26) * wide * (foot < high)
        x, y = np.indices((N, N)) - np.reshape((x0 + strays * own[0], y0 + strays * own[1]), (2, 1, 1))
        way = np.arctan2(y, x)
        uneven = 1 + 0.07 * np.cos(2 * way - 6 * own[2]) + 0.06 * np.cos(3 * way + 12 * own[2])
        for d in range(top, foot):
            z, neck = high - 1 - d, (1, 1, 0.78, 0.66)[min(3, d - top)] if shape == "plates" else 1
            deep = (width((top + 2 * foot) / 3, wide, high) * neck + 1.2 * (z < 2)) * uneven - np.hypot(x, y)
            lay(t, z, deep, above, high, 0.6 * own[3] - 0.35 * (d == foot - 1), "sinter")
            above = deep


def dripstones(t, grown):
    for i, one in enumerate(grown):
        drip(t, 17 * t.seed + 5 * i, *one)
    return t


# What has come down where grass grows, for that needs light and a dripstone the dark: blocks of the walls' rock, each by where its
# middle is, half as wide along x and along y, and how high.
BOULDERS = (
    ((18, 18, 10, 9, 12), (11, 12, 8, 8, 19)),
    ((23, 18, 7, 10, 12), (9, 14, 6, 10, 18)),
    ((12, 19, 9, 9, 10), (18, 12, 9, 8, 15)),
    ((19, 12, 9, 8, 9), (13, 20, 9, 8, 17)),
    ((13, 18, 10, 9, 11), (20, 13, 8, 8, 18)),
    ((19, 20, 10, 8, 8), (14, 13, 11, 9, 13)),
    ((9, 21, 7, 8, 11), (20, 11, 9, 8, 18)),
    ((20, 13, 8, 10, 11), (12, 19, 9, 8, 16)),
    ((14, 22, 11, 7, 10), (18, 11, 10, 8, 15)),
)


def block(t, seed, x0, y0, a, b, high):
    """A block in the beds it was laid down in. A bed lies back from the one under it at some of its sides, and the last at one end by
    more; corners are broken off, of the whole block and of each bed."""
    r = lambda i, j: h(seed, i, j) + 0.5
    broken = lambda i: [sides[p] // 2 + sides[q] // 2 - int(1.2 + 1.8 * r(40 + i, 2 * p + q)) for p in (0, 1) for q in (2, 3)]
    x, y = np.indices((N, N))
    sides, feet, beds = [x - x0 + a, x0 + a - x, y - y0 + b, y0 + b - y], [0, 5 + int(3 * r(1, 1))], []
    if high > 13:
        feet.append(feet[1] + 5 + int(3 * r(1, 2)))
    whole = broken(9)
    for i in range(len(feet)):
        if i:
            sides = [side - 2 * (r(20 + i, k) > 0.55) for k, side in enumerate(sides)]
        if i == len(feet) - 1:
            sides[2 * (b > a) + (r(30, 1) > 0.5)] -= 3 + int(3 * r(30, 2))
        beds.append(np.minimum.reduce([*sides, *whole, *broken(i)]) + 0.5)
    beds.append(np.full((N, N), -1))  # over it there is none
    bed = lambda z: sum(z >= foot for foot in (*feet[1:], high))
    for z in range(high):
        lay(t, z, beds[bed(z)], beds[bed(z + 1)], N, 0.4 * h(seed, 5, bed(z)) - 0.35 * (z in feet[1:]), WALLS["cave"])


def mossy(t, seed, x0, y0, far):
    """Moss about a place, on whatever lies highest there, and down from its brink in strands, the longer the thicker it is."""
    for x, y in np.ndindex(N, N):
        thick, top = 1 - math.hypot(x - x0, y - y0) / far + 0.7 * patches(x, y, seed, 6), t.occ[x, y].nonzero()[0]
        if thick < 0 or not len(top) or top[-1] < G + 4:
            continue
        tone = 2 + 0.5 * patches(x, y, seed + 1, 5)
        for q in range(2 + int(9 * thick * (h(x // 2, y // 2, seed) + 0.7))):
            if t.occ[x, y, top[-1] - q]:
                t.put(x, y, top[-1] - q, tone - (0.2 + 0.07 * q) * (q > 0), "moss", 0)


def boulders(t, blocks):
    for i, one in enumerate(blocks):
        block(t, 17 * t.seed + 3 * i, *one)
    for i, (x0, y0, a, b, _) in enumerate(blocks):  # some on each, at its brink
        way = 6.28 * h(t.seed, i, 61)
        mossy(t, 9 * t.seed + i, x0 + 0.7 * a * math.cos(way), y0 + 0.7 * b * math.sin(way), 6.5 + 2 * i)
    return t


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
    built, laid = t.ctx.style != "cave", t.ctx.style not in HEWN
    for i in range(2 * laid):  # rain streaks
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
    if laid and r(80) > 0.62:  # a crack along the joints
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
