# The tiles of Avernus, made by the rules of the creatures (cut boxes, one family in small steps, graded tops, no painted light).
# A tile is 32 x 32 on the ground and reaches G voxels under it: the floor's
# top face is at z = G - 1 and things stand on z = G, which is z = 0 of a
# creature's cell. Banks, pit walls and shores are not drawn: they show by
# themselves where a lower tile meets a higher one.
import itertools
import math

import numpy as np

import flames
import hero
import stone
from breeds import BREEDS
from kit import PAVING, TURF, colour, h, loose, whisper
from stone import G, H, N, SIDES, STONE, SURFACES, WALLS, edge, patches, shade, skin, strata

WALL = stone.WALLS["halls"]
FLOORFAM, FLOORSHIFT = "bone", -0.45


class Ctx:
    """What a tile knows of its place, for looks only: the class of each neighbour
    ("wall", "floor", "water", "chasm", "grass"), how damp the place is (0..1), and the style it is built in."""

    def __init__(self, nb=None, damp=0.3, style="halls"):
        self.nb = nb or {}
        self.damp = damp
        self.style = style

    def side(self, s):
        return self.nb.get(s, "floor")

    def open(self):
        """The sides a wall has a face at."""
        return [k for k in SIDES if self.side(k) != "wall"]


CTX = Ctx()


def shore(x, y):
    """The distance to the land beside a water, on a side of it or (as "+x+y") about a corner of the land; 99 for none."""
    far = lambda at: math.hypot(*(SIDES[at[i : i + 2]](x, y) for i in range(0, len(at), 2)))
    return min([int(far(at)) for at, kind in CTX.nb.items() if kind == "floor"] or [99])


WOOD = "gold"
IRON = "slate"
QUIET = ("stone", "gold", "slate", "bone", "pool")


class Tile:
    def __init__(self, seed=0, high=H):
        self.rgb = np.zeros((N, N, high, 3), dtype=np.uint8)
        self.occ = np.zeros((N, N, high), dtype=bool)
        self.seed = seed
        self.wet = np.zeros((N, N, high), dtype=bool)  # water: drawn see-through
        self.glow = np.zeros((N, N, high), dtype=bool)  # gives light of its own: drawn without shade

    def put(self, x, y, z, t, fam, jitter=0.12, glow=False):
        x, y, z = int(round(x)), int(round(y)), int(round(z))
        if fam in QUIET:
            jitter = min(jitter, 0.15)  # the creatures' small jitter and no more: never speckle
        if 0 <= x < N and 0 <= y < N and 0 <= z < H:
            self.occ[x, y, z] = True
            self.glow[x, y, z] = glow
            self.rgb[x, y, z] = (
                whisper(fam, t, x + 14 * self.seed, y, z)
                if fam in SURFACES
                else colour(fam, t + h(x + 7 * self.seed, y, z) * jitter)
            )

    def cut(self, x, y, z):
        if 0 <= x < N and 0 <= y < N and 0 <= z < H:
            self.occ[x, y, z] = False

    def box(self, xs, ys, zs, tone, fam, cut=0, jitter=0.12):
        """Inclusive ranges; z counts from the floor (0 = the first voxel above it)."""
        for x in range(xs[0], xs[1] + 1):
            for y in range(ys[0], ys[1] + 1):
                for z in range(zs[0], zs[1] + 1):
                    if cut and (x in xs) + (y in ys) + (z in zs) >= cut:
                        continue
                    self.put(x, y, G + z, tone(x, y, z) if callable(tone) else tone, fam, jitter)

    def burn(self, heat):
        """The fire that flames.tongue made, z from the floor."""
        for (x, y, z), v in heat.items():
            fam, tone = flames.colour(v)
            self.put(x, y, G + z, tone, fam, 0, True)


def front(x, y):
    """0 at the far corner, 1 at the corner nearest the camera: tops are graded by it."""
    return (x + y) / 62.0


def moss(t, cx, cy, r, hgt):
    """Moss: a low lump of stalks two voxels wide, dark at the foot, and only their tops in the light."""
    for i, j in np.ndindex(2 * int(r) + 3, 2 * int(r) + 3):
        a, b = 2 * (i - int(r) - 1), 2 * (j - int(r) - 1)
        d, q = math.hypot(a, b) / r, h(cx + a + t.seed, cy + b, 71) + 0.5
        top = max(2, round(hgt * (1 - 0.75 * d**2) + q)) if d <= 1.05 else 0
        for z in range(top):
            tone = 0.9 + 1.4 * (z + 1) / (hgt + 1) * (0.75 + 0.5 * q) + 0.5 * (z == top - 1)
            for x, y in np.ndindex(2, 2):
                t.put(cx + a + x, cy + b + y, G + z, tone, "moss", 0)


def tuft(t, cx, cy, r, hgt, seed, low=False):
    """Grass: blades one voxel wide of which no two touch, the tallest in the middle. They part toward the tip, where the light is,
    and the gust bends the tall ones; over the tallest tufts stand a few seed heads. Trodden it is a third as high, and pale."""
    if low:
        hgt = max(2, hgt // 3)
    push = 0 if low else round(wind(cx, cy, 1.4))
    for a, b in np.ndindex(2 * int(r) + 1, 2 * int(r) + 1):
        a, b = a - int(r), b - int(r)
        d, q = math.hypot(a, b) / r, h(cx + a + seed, cy + b, 71) + 0.5
        if d > 1 or (a + b) % 2 or (a % 2 and h(a, b, seed + 7) > 0.1):
            continue
        top = max(2, round(hgt * (1 - 0.65 * d) * (0.75 + 0.5 * q)))
        seeds = 3 * (hgt > 11 and d < 0.5 and q > 0.7)
        parts = (np.sign(a), 0) if abs(a) >= abs(b) else (0, np.sign(b))
        for z in range(top + seeds):
            bent = top > 3 and z >= top * 0.55
            tone = 1.0 + (1.0 if low else 1.7) * (z + 1) / hgt * (0.8 + 0.4 * q) + 0.3 * (z == top - 1) + 0.4 * low
            fam = "moss"
            if z >= top:
                tone, fam = 2.4 + 0.3 * (z - top), "marsh"
            t.put(cx + a + bent * (parts[0] + push), cy + b + bent * parts[1], G + z, tone, fam, 0)


RUSHES = ((0, 0, 17, 1), (5, -3, 14, 1), (-4, 3, 12, 1), (2, 1, 10, 0), (-2, -1, 11, 0), (3, -5, 7, 0), (-5, 1, 6, 0), (6, 0, 8, 0), (0, 4, 7, 0), (-1, -4, 8, 0))


def rushes(t, cx, cy, many, seed):
    """Bulrushes: stalks that stand apart, each with its brown head under the tip, and blades about them that part toward theirs. The
    gust bends them."""
    push = round(wind(cx, cy, 1.4))
    for dx, dy, hgt, stalk in RUSHES[many:]:
        if seed % 2:
            dx, dy = dy, dx
        out = 0 if stalk else 1
        for z in range(hgt):
            tip = z / hgt
            x, y = cx + dx + push * (tip > 0.6) + out * (tip > 0.5) * np.sign(dx), cy + dy + out * (tip > 0.75) * np.sign(dy)
            head = stalk and hgt - 6 <= z < hgt - 1
            for c, d in np.ndindex(1 + head, 1 + head):
                t.put(x + c, y + d, G + z, 1.3 + 0.2 * (z - hgt + 6) if head else 1.1 + 1.9 * tip, "umber" if head else "marsh", 0)


# What gathers at the foot of a wall: cushions of moss (how far along it from the first each is, how wide and how high).
MOSS = (
    ((0, 3.2, 3), (6, 2.2, 2), (-5, 1.6, 1)),
    ((0, 2.4, 2), (4, 1.8, 1)),
    ((0, 3.8, 3), (-7, 2.4, 2), (5, 1.6, 2), (9, 1.4, 1)),
    ((0, 2.0, 2), (-4, 2.8, 2), (-9, 1.4, 1)),
)


def floor(seed=0, hue=2):
    """The ground, and what gathers on it along what is beside it."""
    t = stone.floor(Tile(seed), CTX, hue)
    # What gathers along a side gathers in one place, and leaves the rest of it bare.
    for k, f in SIDES.items():
        beside = CTX.side(k)
        ks = sum(map(ord, k))
        if beside not in ("wall", "water", "grass", "mud") or (beside == "wall" and seed % 2):
            continue
        at = lambda u, d: {"+x": (N - 1 - d, u), "-x": (d, u), "+y": (u, N - 1 - d), "-y": (u, d)}[k]
        u0 = 6 + int((h(seed, ks, 51) + 0.5) * 16)
        if beside == "wall":
            for du, r, hh in MOSS[seed // 2]:
                if 2 <= u0 + du < N - 4:
                    x, y = at(u0 + du, 3)
                    moss(t, x, y, r, hh)
        elif beside == "mud":
            rushes(t, *at(u0, 6), (0, 3, 1, 2)[seed], seed)
        else:
            for du, r, hgt in ((0, 3.0, 7), (9, 3.8, 9), (-8, 2.4, 5)):
                if 2 <= u0 + du < N - 4:
                    tuft(t, *at(u0 + du, 4), r, hgt, seed + du)
    for k in SIDES:
        if CTX.side(k) == "wall" and seed % 2:
            stone.fallen(t, CTX, k)
        if CTX.side(k) == "other":
            stone.sill(t, CTX, k)
    return t


def sward(seed=0, hue=1):
    """The turf of a meadow, one of the greens of the TURF: it creeps over the flagstones, so the grid is seen in grass too, and its
    rim is ragged where there is no more of it."""
    t = Tile(seed)
    t.floats = True  # (It lies in the stone's face.)
    for x, y in np.ndindex(N, N):
        deep = spread(x, y, seed, 6, 14) + 6 * patches(x, y, seed + 7, 4)
        if deep < 0:
            continue
        e = edge(x, y)
        tone = (0.8, 1.75)[e] if e < 2 else 1.3 + patches(x, y, seed + 3, 10) * 0.5
        t.put(x, y, G - 1 - (e == 0), tone - 0.4 * (deep < 2 and e > 1), TURF[hue], 0)
    return t


def chip(seed=0):
    """What sets one piece of the ground in eleven apart: a corner that a flagstone has lost, pebbles in a cave, and grass in
    a ruin."""
    t = Tile(seed)
    t.floats = True  # (It lies in the stone's face.)
    if CTX.style == "ruin":
        for x, y, r in ((10, 9, 2.4), (15, 12, 1.6), (8, 14, 1.4)):
            tuft(t, x, y, r, 9, seed + x, low=True)
        return t
    if CTX.style == "cave":
        for x, y, wide, high in ((8, 9, 3, 2), (12, 7, 2, 1), (22, 20, 2, 2)):
            t.box(
                (x, x + wide - 1), (y, y + wide - 1), (0, high - 1), lambda x, y, z: 1.7 + 0.5 * z, stone.WALLS["cave"]
            )
        return t
    for x, y in np.ndindex(N, N):
        if edge(x, y) and x + y < 6 + (x in (2, 3)):
            t.put(x, y, G - 1, 1.1, PAVING[CTX.style][2], 0)
    return t


def goes(k):
    """Whether what is built goes on at a side: there more of it lies beside it. (Always toward x if at one side at all, toward x
    and y if round a corner: the game turns the model.)"""
    return CTX.side(k) == "more"


def band(x, y, lo, hi, end=5):
    """Whether a place is on what runs through a tile from `lo` to `hi` wide, on to every side where it goes on, and else as far as
    `end` from the edge."""
    bent = goes("+y")
    first, last = 0 if goes("-x") else lo if bent else end, N - 1 if goes("+x") else N - 1 - end
    return (lo <= y <= hi and first <= x <= last) or (lo <= x <= hi and ((bent and y > hi) or (goes("-y") and y < lo)))


def corners(lo, hi, end=5):
    """The corners of such a thing at which it ends on both sides: where a leg stands."""
    bent = goes("+y")
    xs = [] if goes("-x") else [lo if bent else end]
    return [
        (x, y)
        for x in xs + ([] if goes("+x") else [N - 1 - end])
        for y in (lo, hi)
        if not goes("+y" if y == hi else "-y")
    ]


def wall(seed=0):
    return stone.wall(Tile(seed), CTX)


def plain(seed=0):
    return stone.wall(Tile(seed), CTX, plain=True)


def low_wall(seed=0):
    return stone.low_wall(Tile(seed), CTX)


def doorway(seed=0, low=False):
    """A wall that goes on as those beside it, along x, with an arched passage through it, or cut `low` as they are. What shuts that is
    laid over it, near its brink. So the arch comes out to there where the wall stands further back."""
    t, fam = low_wall(seed) if low else plain(seed), stone.WALLS[CTX.style]
    brink = range(3, 12) if CTX.style in stone.HEWN else (1,)
    arch = [abs(y - d) for k, y in (("-y", 0), ("+y", N - 1)) if CTX.side(k) != "wall" for d in brink]
    for x in range(N):
        ax = x - 15.5
        for z in range(0, 31):
            r2 = ax * ax + (z - 16) ** 2
            if abs(ax) <= 10.5 and (z <= 16 or r2 <= 10.5**2):
                for y in range(N):
                    t.cut(x, y, G + z)
                if z == 0:
                    for y in range(N):  # the threshold
                        t.put(x, y, G - 1, 2.1 + min(y, N - 1 - y, 9) * 0.05 - 0.8 * (y in (0, N - 1)), fam, 0.15)
            elif (z <= 16 and abs(ax) <= 13.5) or (z > 16 and r2 <= 13.6**2):
                k = z // 5 if z <= 16 else int((np.degrees(np.arctan2(z - 16, ax)) + 7) // 26)
                for y in arch if z >= 4 and not low else ():
                    t.put(x, y, G + z, 2.7 + (k % 2) * 0.5, fam, 0.15)
    return t


def stairs(seed=0):
    """The way down, known at once: a wide well in a kerb of pale stones, and four broad steps that go down into it from the eye's
    left, each darker than the last, to a mouth that is black."""
    t = floor(seed)
    X0, X1, Y0, Y1 = 3, 28, 4, 27
    for x in range(N):
        for y in range(N):
            if X0 <= x <= X1 and Y0 <= y <= Y1:
                for z in range(H):
                    t.cut(x, y, z)
                continue
            e = edge(x, y)
            along = y if x < X0 or x > X1 else x
            t.put(x, y, G - 1 - (e == 0), 1.6 if e == 0 or along % 8 == 0 else 3.0 + 0.4 * (along // 8 % 2), "crypt", 0)
    for y in range(Y0, Y1 + 1):
        for i in range(4):  # the steps, five voxels deep and three high
            for x in range(X0 + i * 5, X0 + i * 5 + 5):
                top = G - 2 - 3 * i
                nose = x == X0 + i * 5 + 4
                for z in range(max(0, top - 2), top + 1):
                    worn = 0.35 * max(0, 1 - abs(y - 15.5) / 6)
                    t.put(
                        x, y, z, 3.1 - 0.75 * i + (0.6 if nose and z == top else 0) + worn - (top - z) * 0.6, "crypt", 0
                    )
        for x in range(X0 + 20, X1 + 1):
            t.put(x, y, 0, 0, "crypt", 0)
    for x in range(X0, X1 + 1):  # the brick of the well's sides
        for z in range(0, G - 1):
            joint = z % 4 == 3 or (x + 4 * (z // 4 % 2)) % 8 == 0
            t.put(x, Y0 - 1, z, 0.5 + 1.6 * z / G - (0.4 if joint else 0), WALL, 0)
    return t


def water(seed=0, deep=False):
    """A quiet bed and see-through water over it; toward a shore it is shallow, in broad steps, and pale at the brink."""
    t = Tile(seed)
    top = G - 2
    bed = G - 11 if deep else G - 6
    for x in range(N):
        for y in range(N):
            brink = shore(x, y)
            step = 0 if brink == 99 else max(0, 3 - (brink + int((h(x // 5 + seed, y // 5, 52) + 0.5) * 3)) // 4)
            for z in range(0, bed + step + 1):
                t.put(
                    x,
                    y,
                    z,
                    0.9 + 0.12 * (z - bed) + patches(x, y, seed, 12) * 0.5 + step * 0.45,
                    "loam" if step else STONE,
                    0,
                )
            for z in range(bed + step + 1, top + 1):
                foam = z == top and brink == 0 and h(x // 4 + seed + beat(8), y // 4, 53) > -0.25
                t.put(x, y, z, 3.6 if foam else (1.35 if deep else 2.0) + step * 0.35, "pool", 0)
                t.wet[x, y, z] = True
    return t


def glint(seed=0):
    """Light on water: now and then a few short lines that lie across the view grow, part and are gone. They lie in the water's face.
    (At tick 0, as what is remembered stands, there are none.)"""
    t = Tile(seed)
    t.floats = True
    lines = (((15, 15, 6), (20, 13, 3)), ((12, 18, 5), (9, 12, 2)), ((18, 19, 7),))[seed]
    for i, (cx, cy, long_) in enumerate(lines):
        now = FRAME // 2 - 2 * i - 8
        if not 0 <= now < 7:
            continue
        reach = long_ * (0.35, 0.7, 1, 1, 1, 1, 1)[now]
        gap = (-1, -1, -1, -1, 0.35, 0.65, 0.9)[now] * long_
        for k in range(-long_, long_ + 1):
            if gap <= abs(k) <= reach:
                for x in (cx + k, cx + k + 1):
                    t.put(x, cy - k, G - 2, 2.9 if abs(k) < reach - 1 else 2.2, "pool", 0)
                    t.wet[x, cy - k, G - 2] = True
    return t


def spread(x, y, seed, bays=2.5, R=16):
    """How deep a place lies in what is spilled, burned or grown on a floor, less than 0 outside of it: it has a round rim with bays
    in it, and runs on to every side where there is more of it, but round a corner between two where there is none."""
    sides = {k: f(x, y) for k, f in SIDES.items() if not goes(k)}
    bay = lambda k, u: bays * math.sin(math.pi * (u + 0.5) / N) * (h(u // 5, seed, sum(map(ord, k))) + 0.5)
    to = lambda axis, u: min([d - 2.5 - bay(k, u) for k, d in sides.items() if axis in k] or [99])
    a, b = to("x", y), to("y", x)
    return min(shore(x, y) - 2.5, min(a, b) if a >= R or b >= R else R - math.hypot(R - a, R - b))


def puddle(seed=0):
    """Water spilled on a floor. The stone shows through."""
    t = Tile(seed)
    for x, y in np.ndindex(N, N):
        deep = spread(x, y, seed)
        if deep >= 0:
            t.put(x, y, G, 1.25 if deep < 1.5 else 1.75 + min(deep, 6) * 0.05, "pool", 0)
            t.wet[x, y, G] = True
    return t


def heave(x, y, what, seed, size):
    """How far in a place is in what lies about those corners of a tile that have it: 1 at such a corner, less than 0 outside of it. It
    goes on in all the tiles that meet there. Its rim is ragged, but crosses the sides at the same place in every model."""
    rise = lambda u: (lambda v: v * v * (3 - 2 * v))((u + 0.5) / N)
    near = {"+x": rise(x), "-x": 1 - rise(x), "+y": rise(y), "-y": 1 - rise(y)}
    inside = sum(near[at[:2]] * near[at[2:]] for at, kind in CTX.nb.items() if kind == what)
    return 2 * inside - 1.12 + 1.5 * patches(x, y, seed, size) * min(1, edge(x, y) / 7)


TRODDEN = (15, 1, 35, 18)  # lumps and hollows of these seeds are few and large


def mud(seed=0):
    """A field of mud: one mass that runs on over all its tiles, with a round rim that has begun to dry, and trodden here and there.
    Water stands in its low places, a voxel under a rim that is dark with wet."""
    t = Tile(seed)
    for x, y in np.ndindex(N, N):
        deep, pool = spread(x, y, seed), heave(x, y, "pool", seed + 3, 8)
        if deep < 0:
            continue
        if pool > 0:
            t.put(x, y, G - 1, 0.6, "mire", 0)
            t.put(x, y, G, 2.1 if pool > 0.28 else 1.7, "murk", 0)
            t.wet[x, y, G] = True
            continue
        roll = 2.4 * patches(x, y, TRODDEN[seed], 11) * min(1, edge(x, y) / 6, deep / 8)
        lump = (0.4 < roll and seed in (0, 2)) - (roll < -0.4 and seed == 1)
        wet = pool > -0.24
        tone = 0.35 if deep < 3.5 else -0.25 if wet else 0.1 * lump
        for z in range(G - 1, G - 1 + (1 if deep < 1.5 else 2 if deep < 3.5 else 3 + lump * (not wet))):
            t.put(x, y, z, 1 + 0.14 * (z - G + 1) + tone, "mire", 0)
    return t


def clod(seed=0):
    """A high place in a field of mud, which dries first: a broad flat back, laid over it."""
    t = Tile(seed)
    t.floats = True
    for x, y in np.ndindex(N, N):
        if heave(x, y, "clod", seed + 8, 9) > 0:
            t.put(x, y, G + 2, 1.52, "mire", 0)
    return t


def cracked(seed=0):
    """Mud that a fire has dried: it has shrunk into plates, each as pale as it is dry and paler at its rim, where it curls up, with
    cracks between them down to the floor. Out to that its rim is ragged, as of all that burned."""
    t = Tile(seed)
    r = lambda i, j, k: h(i, j, k + seed)
    plates = [(8 * i + 4 + 6 * r(i, j, 5), 8 * j + 4 + 6 * r(i, j, 65), r(i, j, 25)) for i, j in np.ndindex(4, 4)]
    for x, y in np.ndindex(N, N):
        deep = spread(x, y, seed) + h(x // 2 + seed, y // 2, 88) * 3
        if deep < 0:
            continue
        (one, dry), (two, _) = sorted((math.hypot(x - a, y - b), c) for a, b, c in plates)[:2]
        gap = two - one
        tone = 1.5 + 0.6 * dry + 0.4 * (gap < 3) - 0.3 * (deep < 1.5) - 0.3 * (edge(x, y) == 0)
        t.put(x, y, G - 1, tone if gap >= 1.2 else 0.35, "baked", 0)
    return t


def gold(seed=0):
    """What a dragon sleeps on: a heap of coins that goes on over all its tiles, with a ragged rim. A coin is two voxels long, and here and
    there one shines."""
    t = Tile(seed)
    for x, y in np.ndindex(N, N):
        deep = spread(x, y, seed, 5)
        high = min(4, math.ceil(deep * 0.45 + 1.6 * h(x // 3, y // 3, seed + 5) + 0.8 * h(x // 2, y, seed + 9)))
        for z in range(high):
            coin = h((x + y % 2) // 2, y, 31 + z + seed)
            tone = 2.9 + 1.5 * coin + 0.6 * (coin > 0.42) if z == high - 1 else 1.4 + 0.5 * coin
            t.put(x, y, G + z, tone, "gold", 0)
    return t


def drop(seed=0):
    """Now and then a drop falls from the roof, faster and faster. It is in the water as its round begins, and the ring that it makes
    there is the water's own."""
    t = Tile(seed)
    t.floats = True
    falls = ((31, 1), (29, 2), (24, 2), (16, 3), (5, 3))  # how high its top is, and how long it is, tick by tick
    left = SLOW - FRAME
    if left <= len(falls):
        top, long = falls[-left]
        for z in range(top - long + 1, top + 1):
            t.put(15, 15, G + z, 4.0 - (top - z) * 0.3, "pool", 0)
    return t


def lily(seed=0, stems=False):
    """Pads that lie on the water, each with a notch, and a flower on one. Over deep water they stand on `stems`, from the bed up."""
    t = Tile(seed)
    r = lambda k: h(k, 4 * seed + 3, 54) + 0.5
    for i in range(3 + stems):
        cx, cy, wide = 7 + int(r(i) * 18), 7 + int(r(i + 9) * 18), 3 - i % 2
        for dx, dy in itertools.product(range(-wide, wide + 1), repeat=2):
            if abs(dx) + abs(dy) <= wide * 1.5 and not (dx > 0 and dy == 0):
                t.put(cx + dx, cy + dy, G - 1, 2.2 + (0.5 if abs(dx) + abs(dy) < wide else 0), "moss", 0)
        for z in range(BED, G - 1) if stems else ():
            t.put(cx, cy, z, 1 + 0.12 * (z - BED), "moss", 0)
        if i == 0:
            t.put(cx, cy, G, 3.4, "plum")
            t.put(cx - 1, cy, G, 3.9, "bone")
    t.floats = True
    return t


BED = G - 10  # of deep water; its face is at G - 2, so what lives under it is no higher than G - 4


def ribbons(t, seed, fams):
    """Weed in clumps, which sways."""
    clumps = (((10, 12, 5), (22, 22, 4), (24, 8, 2)), ((21, 12, 5), (9, 23, 4)))[seed]
    for c, (cx, cy, many) in enumerate(clumps):
        for i in range(many):
            x, y = cx + (0, 3, -3, 1, -1)[i], cy + (0, 1, -1, -4, 4)[i]
            top = 7 - (0, 1, 1, 3, 2)[i] - c
            fam = fams[(i + c) % 3 == 0]
            for z in range(top):
                sway = int(round(math.sin((FRAME / 8 + c / 3 + i / 9 - z / 9) * math.pi) * 1.6 * z / 7))
                for a in (0, 1) if z < top - 1 else (0,):
                    t.put(x + sway + a, y - sway, BED + z, 1.2 + 2.0 * z / 7 + 0.3 * a, fam, 0)
                if z % 3 == 1:
                    t.put(x + sway + (2 if i % 2 else -1), y - sway, BED + z + 1, 1.8 + 1.6 * z / 7, fam, 0)


def coral(t, seed, fam, tips):
    """One that branches, with a light at every tip."""
    stems = (((12, 13, 1.0), (22, 21, 0.7), (9, 24, 0.5)), ((20, 18, 1.15), (9, 9, 0.6)))[seed]
    for i, (x, y, k) in enumerate(stems):
        many = 5 + seed * (i == 0)
        for q in range(many):
            a = q * 2 * math.pi / many + i
            last = (x, y, BED - G)
            for s in range(1, 5):
                far, up = s * 1.35 * k, min(5, s * 1.6 * k + q % 2)
                to = (x + math.cos(a) * far, y + math.sin(a) * far, BED - G + up)
                line(t, [round(v) for v in last], [round(v) for v in to], 1.3 + s * 0.45, fam)
                last = to
            tip = [int(round(v)) for v in last]
            t.put(tip[0], tip[1], G + tip[2] + 1, 3.6 + 0.4 * (beat(4, 4 * q) == 0), tips, 0, True)


def domes(t, seed, fam):
    """Round ones that breathe."""
    all_ = (
        ((12, 14, 5.2), (23, 11, 3.0), (20, 24, 3.8), (6, 24, 2.2)),
        ((21, 19, 4.6), (10, 22, 3.4), (13, 9, 2.4)),
    )[seed]
    for i, (x, y, w) in enumerate(all_):
        dome(t, x, y, BED - G, w, int(w) + (beat(4, 4 * i) == 1), 1.1, fam, light=1.7)
        for a, b in ((0, 0), (2, 1), (-1, 2), (1, -2)) if w > 3 else ():
            top = np.flatnonzero(t.occ[x + a, y + b, :G])
            t.put(x + a, y + b, top.max(), 3.8, fam, 0, True)


def tubes(t, seed, fam):
    """A stand of them, some with a light in it."""
    r = lambda k: h(seed * 7 + k, 29, 41) + 0.5
    for i in range(8 - 3 * seed):
        x, y = 9 + int(r(i) * 14), 9 + int(r(30 + i) * 14)
        top = 2 + int(r(50 + i) * 4)
        t.box((x, x + 1), (y, y + 1), (BED - G, BED - G + top), lambda x, y, z: 1.0 + (z - BED + G) * 0.35, fam)
        t.put(x, y, BED + top + 1, 3.7, fam, 0, beat(4, 2 * i) == 0)


# What lives on the bed of deep water, two kinds in every style: where there is light weed grows, and under the ground it is pale and
# cold. All of it is seen through the water, in the colour of that.
WEEDS = {
    "halls": (lambda t, s: ribbons(t, s, ("moss", "teal")), lambda t, s: coral(t, s, "rust", "gold")),
    "cave": (lambda t, s: coral(t, s, "plum", "teal"), lambda t, s: domes(t, s, "teal")),
    "crypt": (lambda t, s: tubes(t, s, "plum"), lambda t, s: domes(t, s, "lead")),
    "ruin": (lambda t, s: ribbons(t, s, ("moss", "olive")), lambda t, s: lily(s, True)),
}


def weed(kind=0, seed=0):
    """One of the kinds that live on the bed of a style's water. It moves slowly, with FRAME."""
    t = Tile(seed)
    t = WEEDS[CTX.style][kind](t, seed) or t
    t.floats = True
    return t


def gleam(t, seed=0):
    """What a torch draws: small lights that drift about it, each on a round of its own, and go out and come on again."""
    for i in range(5):
        r = lambda k: h(i + 5 * seed, 11, 50 + k) + 0.5
        a = (FRAME / DRIFT * (1 + i % 2) + r(1)) * 2 * math.pi
        x = 20 + math.cos(a) * (3 + 6 * r(2)) + 2 * math.cos(3 * a)
        y = 6 + r(3) * 20 + math.sin(a) * (3 + 4 * r(4))
        z = 8 + r(5) * 14 + 3 * math.sin(2 * a + i)
        if (FRAME + int(r(6) * 32)) % 16 < 11:
            t.put(x, y, G + z, 3.4, "acid", 0, True)
    return t


def moths(t, seed=0):
    """Two moths about a torch, each on a round of its own, and never still. Pale, for the fire is on them; the wings are up at one
    tick and level at the next."""
    for i in range(2):
        r = lambda k: h(i + 3 * seed, 23, 40 + k) + 0.5
        a = (FRAME / DRIFT * (1 + i) + r(1)) * 2 * math.pi
        x = 25 + 4 * math.cos(a) + 2 * math.cos(3 * a + i)
        y = 16 + (6 + 3 * r(2)) * math.sin(a) + 2 * math.sin(4 * a)
        z = 21 + 4 * math.sin(2 * a + 6 * r(3)) + 2 * math.sin(5 * a)
        up = (FRAME + i) % 2
        t.put(x, y, G + z, 2.2, "bone", 0)
        for side in (-1, 1):
            t.put(x, round(y) + side, G + round(z) + up, 3.8, "bone", 0)
    return t


HAZE = tuple(part * 2 // 3 for part in colour("dusk", 0))  # and what fills it


def chasm(seed=0):
    """The deep: nothing is seen of its ground but the haze over it."""
    t = Tile(seed)
    t.floats = True  # (No floor holds it.)
    t.occ[:, :, 0], t.rgb[:, :, 0] = True, HAZE
    return t


def cliff(seed=0):
    """The rock under what stands beside a chasm, toward x: the beds of a cave's walls go on down, each a step farther out than the
    one over it. The deeper it goes, the more of the haze is before it."""
    t = Tile(seed)
    t.floats = True  # (It hangs from the rock of the floor over it.)
    at = strata(seed * 7 + 3, (17, 21, 32, 36))
    out = [
        [max(1, (8, 6, 5, 3, 2)[bed] + wave) for bed, wave, _ in (at(y, z) for z in range(H))] + [N] for y in range(N)
    ]
    for y, z in np.ndindex(N, H):
        bed, _, own = at(y, z)
        for d in range(out[y][z]):
            t.put(N - 1 - d, y, z, 1.75 + 0.35 * (bed % 2) + 0.35 * own + 0.9 * (d >= out[y][z + 1]), WALLS["cave"], 0)
    left = np.arange(H)[:, None] // 4 * 4 / H  # how much of its own colour each layer has left
    t.rgb[:] = t.rgb * left + np.array(HAZE) * (1 - left)
    return t


def mist(seed=0):
    """What hangs in the haze: long flat banks that draw out, thin away and come again, each in its own time."""
    t = Tile(seed)
    t.floats = True
    for i in range(2):
        r = lambda k: h(i, 7 * seed + k, 83) + 0.5
        part = 0.5 - 0.5 * math.cos(2 * math.pi * (FRAME // 8 * 8 / SLOW + r(0)))
        for x, y in np.ndindex(N, N):
            u, v = (x - y) / 2 - (r(1) - 0.5) * 8 - 3 * part, (x + y) / 2 - 10 - 11 * i - 3 * r(2)
            d = math.hypot(u / (13 + 5 * part), v / (2.2 + 2.2 * part))
            if d < 1:
                t.put(x, y, 2 + 3 * i, part * (0.5 if d < 0.55 else 0.25), "dusk", 0)
                t.wet[x, y, 2 + 3 * i] = True
    return t


def bridge(seed=0):
    """Planks over a chasm that lead to every side but those where the chasm or a wall is: a landing in the middle, an
    arm to each side it leads to, the planks always across the way. A rope hangs from post to post along every edge
    that nobody walks over; where two arms meet, both ropes end at the post in their corner."""
    t = Tile(seed)
    t.floats = True
    A, B = 8, 23
    ways = [s for s in SIDES if CTX.side(s) not in ("chasm", "wall")]
    straight = ways in (["+x", "-x"], ["+y", "-y"])
    alongy = lambda x, y: y < A or y > B or (ways == ["+y", "-y"] and A <= x <= B)  # which way the walk goes there
    for x in range(N):
        for y in range(N):
            arm = ("-x" if x < A else "+x" if x > B else None, "-y" if y < A else "+y" if y > B else None)
            if (arm[0] and arm[1]) or not all(s is None or s in ways for s in arm):
                continue
            u, v = (y, x) if alongy(x, y) else (x, y)
            if not straight and min(x - A, B - x, y - A, B - y) in (0, 1):  # the landing is framed by beams
                t.put(
                    x,
                    y,
                    G - 1,
                    1.5 + (0.35 if min(x - A, B - x) < min(y - A, B - y) else 0) + front(x, y) * 0.3,
                    WOOD,
                    0.1,
                )
                t.put(x, y, G - 2, 1.0, WOOD)
                continue
            if u % 4 == 3 and (u // 4 + v // 5) % 3:
                t.put(x, y, G - 2, 0.9, WOOD)
                continue
            t.put(x, y, G - 1, 1.7 + h(u // 4 + seed, 0, 6) * 0.8 + front(x, y) * 0.3, WOOD, 0.2)
            t.put(x, y, G - 2, 1.0, WOOD)

    def rope(at, lo, hi):
        """From post to post, sagging by its length; stepped, never on the slant."""
        sag = lambda i: int(round((hi - lo) / 29 * 3 * (1 - ((i - (lo + hi) / 2) / ((hi - lo) / 2)) ** 2)))
        for i in (lo, hi):
            for z in range(G - 3, G + 7):
                t.put(*at(i), z, 1.2 + (z - G) * 0.08, WOOD)
        for i in range(lo + 1, hi):
            for z in range(min(sag(i - 1), sag(i)), sag(i) + 1) if i > lo + 1 else (sag(i),):
                t.put(*at(i), G + 5 - z, 2.6, "bone")
            if i < hi - 1 and sag(i + 1) < sag(i):
                t.put(*at(i + 1), G + 5 - sag(i), 2.6, "bone")

    for side, rim, axis, ends in (
        ("+x", B, 1, ("-y", "+y")),
        ("-x", A, 1, ("-y", "+y")),
        ("+y", B, 0, ("-x", "+x")),
        ("-y", A, 0, ("-x", "+x")),
    ):
        at = (lambda i, e=rim: (i, e)) if axis == 0 else (lambda i, e=rim: (e, i))
        lo, hi = 1 if ends[0] in ways else A, 30 if ends[1] in ways else B
        if side not in ways:
            rope(at, lo, hi)
        else:
            if lo < A:
                rope(at, lo, A)
            if hi > B:
                rope(at, B, hi)
    return t


def niche(seed=0):
    """A wall with a niche for a torch in every face, or where it has none toward the eye, and soot over it. The face of a crypt's
    stands too far back: there a block on its bench holds the torch."""
    t, fam = stone.wall(Tile(seed), CTX), stone.WALLS[CTX.style]
    for k in CTX.open() or ("+x", "+y"):
        at = lambda u, d, z, k=k: (*stone.PLACE[k](u, d), G + z)
        if CTX.style == "crypt" and CTX.open():
            for u, d, z in np.ndindex(14, stone.BACK, 4):
                if 2 <= u < 12 or z == 3:
                    t.put(*at(9 + u, d, stone.FOOT + z), 1.8 + 0.6 * (z == 3), fam)
            continue
        for u, z in np.ndindex(N, N):
            r2 = (u - 15.5) ** 2 + (z - 20) ** 2
            if 10 <= u < 22 and z >= 8 and (z <= 20 or r2 <= 36):
                for d in range(5):
                    t.cut(*at(u, d, z))
                t.put(*at(u, 5, z), 1.2, fam)
            elif 10 <= u < 22 and 8 <= z < 27 and (z <= 21 or r2 <= 60):
                t.put(*at(u, 0, z), 3.0, fam, 0.15)
        for u, z in np.ndindex(12, 6):  # the soot fades upward
            shade(t, skin(t, k, 10 + u, 26 + z), 0.55 + 0.07 * z + 0.05 * abs(u - 5.5) / 3)
        for u, d in np.ndindex(14, 5):
            t.put(*at(9 + u, d, 7), 2.9, fam, 0.15)  # the sill
    return t


# --- what stands on the floor -------------------------------------------------


def tub(t, cx, cy, hgt, thin, fat, open_=False, hoops=()):
    """A thing of staves: twelve of them round, each its own tone with a dark joint, bellied in the middle; hoops of iron stand a
    voxel proud and throw the only hard dark lines. The head is sunk under the rim, or there is none and one looks into the dark."""
    for z in range(hgt):
        r = thin + (fat - thin) * math.sin(math.pi * (z + 0.5) / hgt) ** 0.8
        hoop = z in hoops or z - 1 in hoops
        for x in range(int(cx - r) - 2, int(cx + r) + 4):
            for y in range(int(cy - r) - 2, int(cy + r) + 4):
                dx, dy = x - cx, y - cy
                d = flames.around(dx, dy)
                if d > r + (1 if hoop else 0):
                    continue
                turn = (math.atan2(dy, dx) / (2 * math.pi) * 12 + 0.5) % 12
                n = int(turn)
                joint = min(turn - n, n + 1 - turn) < 0.13
                own = (0, 0.25, -0.1, 0.35, 0.1, -0.15)[(n * 5 + t.seed) % 6]
                if d > r - 2.3:  # the wall, two thick
                    if hoop and d > r - 0.4:
                        t.put(x, y, G + z, 1.5 + (0.9 if z - 1 in hoops else 0) + front(x, y) * 0.4, IRON, 0.1)
                    else:
                        t.put(
                            x,
                            y,
                            G + z,
                            1.15
                            + own
                            + 0.9 * z / hgt
                            + (0.5 if z == hgt - 1 else 0)
                            - (0.55 if joint else 0)
                            - (0.9 if open_ and d < r - 1.3 and z < hgt - 1 else 0),
                            WOOD,
                            0.1,
                        )
                elif not open_ and z <= hgt - 3:
                    t.put(
                        x,
                        y,
                        G + z,
                        2.05
                        + (0.3 if int(dy + 20) // 5 % 2 else 0)
                        + front(x, y) * 0.5
                        - (0.8 if int(dy + 20) % 5 == 0 else 0),
                        WOOD,
                        0.05,
                    )  # the head, of boards along the grid
                elif open_ and z <= 2:
                    t.put(x, y, G + z, 0.25, WOOD, 0)


def barrel(seed=0, opened=False, low=False):
    """A barrel a hero could hide in. Beside another one it lies on its side, wedged with two stones, and in the corner of a stack
    a keg stands on it. Opened, what is left is stove in: the staves broken off at all heights, a gap in its side, its head and
    the hoop before it. Low: cut to a tub about the feet of whoever stands in it."""
    t = Tile(seed)
    if opened:
        tub(t, 15.5, 15.5, 7 if low else 17, 9.6 if low else 8.4, 10.6, True, (3,))
        for x, y in np.argwhere(t.occ.any(2)):  # each stave has broken where it would
            turn = int((math.atan2(y - 15.5, x - 15.5) / (2 * math.pi) * 12 + 0.5) % 12)
            top = (16, 9, 5, 4, 6, 12, 15, 17, 11, 14, 17, 13)[turn] if not low else 7 - turn % 3
            t.occ[x, y, G + top :] = False
        for x in range(16, 32):  # its head: a disc of boards with the bar across it
            for y in range(16, 32):
                d = flames.around(x - 26, y - 26)
                if d <= 5.6:
                    for z in (0, 1):
                        t.put(
                            x,
                            y,
                            G + z,
                            (1.3 if z == 0 else 2.2) + (0.3 if d > 4.6 else 0) - (0.8 if (x - 6) % 5 == 0 else 0),
                            WOOD,
                            0.1,
                        )
                    if abs(y - 26) < 2 and abs(x - 26) < 4:
                        t.put(x, y, G + 2, 1.5 + (0.4 if y > 26 else 0), WOOD, 0)
        for x, y, long_ in ((1, 25, 11), (3, 28, 9)):  # two staves
            t.box((x, x + long_), (y, y + 1), (0, 0), lambda x, y, z: 1.6 + 0.3 * (y % 2), WOOD)
        return t
    if goes("+x") and not goes("-x") and not goes("+y"):
        up = Tile(seed)
        tub(up, 15.5, 11.5, 22, 7.6, 9.6, False, (3, 17))
        for x, y, z in np.argwhere(up.occ):  # rolled over: its foot is behind, its head looks to y
            t.occ[x, z - G + 5, G + y - 1] = True
            t.rgb[x, z - G + 5, G + y - 1] = up.rgb[x, y, z]
        for y in (9, 21):
            for x in (6, 23):
                t.box((x, x + 2), (y, y + 2), (0, 1), 1.9, STONE, cut=3)
        return t
    tub(t, 15.5, 15.5, 22, 8.0, 10.6, False, (3, 17))
    for a, b in ((3, 5), (4, 5), (3, 6), (4, 6)):
        t.put(15 + a, 15 + b, G + 20, 0.7 if a + b < 10 else 1.3, "rust", 0)  # the bung
    if goes("+x"):
        keg = Tile(seed + 1)
        tub(keg, 14.5, 14.5, 12, 4.6, 6.2, False, (2, 8))
        keg.occ, keg.rgb = np.roll(keg.occ, 20, 2), np.roll(keg.rgb, 20, 2)
        t.occ[keg.occ], t.rgb[keg.occ] = True, keg.rgb[keg.occ]
    return t


def chest(seed=0, kind="chest"):
    """A sea chest, built as a frame with panels: plinth, corner posts and straps stand a voxel proud of the boards, and the lid is a
    broad vault that overhangs the body, for the lid is what is seen from above. The lock is one big plate. lockedChest: straps
    closer, iron edges, a padlock as large as a fist. openChest: the vault thrown back, its dark inside to the camera, gold heaped over the rim."""
    t = Tile(seed)
    locked, opened = kind == "lockedChest", kind == "openChest"
    X0, X1, Y0, Y1 = 5, 26, 9, 23
    straps = (8, 9, 22, 23) + ((15, 16) if locked else ())
    tall = 9

    def iron(x, y, z, up=0.0):
        t.put(x, y, G + z, 1.35 + up + front(x, y) * 0.5, IRON, 0.1)

    def wood(x, y, z, tone):
        t.put(x, y, G + z, tone, WOOD, 0.1)

    for x in range(X0, X1 + 1):
        for y in range(Y0, Y1 + 1):
            ex, ey = min(x - X0, X1 - x), min(y - Y0, Y1 - y)
            for z in range(tall):
                plinth = z < 2
                post = ex < 3 and ey < 3 or z == tall - 1
                strap = x in straps
                if not (plinth or post or strap) and (ex < 1 or ey < 1):
                    continue  # the panels lie a voxel back
                if opened and ex > 1 and ey > 1 and z > 1:
                    continue  # hollow
                if min(ex, ey) > 2 and z < tall - 1:
                    continue
                if strap and ey < 2 and not plinth:
                    iron(x, y, z, 0.05 * z)
                elif locked and ex < 2 and ey < 2:
                    iron(x, y, z, 0.1)
                elif plinth or post:
                    wood(x, y, z, 1.2 + 0.1 * z)
                else:
                    wood(x, y, z, 1.75 + 0.05 * z + (0.3 if (z - 2) // 3 % 2 else 0) - (0.6 if (z - 2) % 3 == 2 else 0))
    deep = Y1 - Y0 + 3
    vault = lambda q: 1 + 6.4 * math.sin(math.pi * (q + 0.5) / deep) ** 0.62  # how high the lid is over its q-th row
    for x in range(X0 - 1, X1 + 2):
        for q in range(deep):
            top = int(round(vault(q)))
            strap = x in straps
            rim = x in (X0 - 1, X0, X1, X1 + 1)
            proud = 1 if strap else 0
            for k in range(top + proud):
                skin = k >= top - 2 or q < 2 or q >= deep - 2 or rim
                if not skin:
                    continue
                y, z = (
                    (Y0 - 1 + q, tall + k) if not opened else (Y0 + 2 - k, tall + q)
                )  # thrown back it stands on its hinge
                inside = opened and k < 1
                if strap and k >= top - 1 + 0:
                    iron(x, y, z, 0.35 + 0.1 * k)
                elif rim:
                    (iron if locked else wood)(x, y, z, 0.3 if locked else 1.35 + 0.1 * k)
                else:
                    wood(
                        x,
                        y,
                        z,
                        0.7
                        if inside
                        else 1.7
                        + 0.12 * k
                        + (0.35 if q // 3 % 2 else 0)
                        - (0.6 if q % 3 == 2 else 0)
                        + front(x, y) * 0.4,
                    )
    if opened:  # gold in one heap, lit by a glint that wanders
        for x in range(X0 + 2, X1 - 1):
            for y in range(Y0 + 3, Y1 - 1):
                top = 5 + 6.0 * max(0, 1 - ((x - 16) / 11) ** 2 - ((y - 17) / 8) ** 2) + h(x // 2, y // 2, 9) * 1.5
                for z in range(2, int(top)):
                    t.put(x, y, G + z, 2.2 + 0.12 * z + (0.4 if (x // 2 + y // 2) % 2 else 0), "gold", 0)
                if (x // 2 * 5 + y // 2 * 3) % 23 == beat(4) * 5:
                    t.put(x, y, G + int(top) - 1, 4.0, "gold", 0, True)
        for x, y, z in ((11, 19, 11), (20, 16, 13)):  # two stones among the coins
            for a in (0, 1):
                for b in (0, 1):
                    for c in (0, 1):
                        t.put(x + a, y + b, G + z - 2 + c, 2.4 + c * 0.9, "rust" if x < 15 else "teal", 0)
        return t
    w = 3 if locked else 2  # the lock hangs over the joint of lid and body
    for x in range(16 - w, 16 + w):
        for z in range(tall - 5, tall + 2):
            if x in (16 - w, 15 + w) and z in (tall - 5, tall + 1):
                continue
            for y in (Y1 + 1, Y1 + 2) if locked and z < tall else (Y1 + 1,):
                t.put(x, y, G + z, 2.7 + 0.12 * (z - tall + 5), "gold", 0)
    y = Y1 + (2 if locked else 1)
    for x, z in ((15, tall - 2), (16, tall - 2), (15, tall - 3), (16, tall - 3)) + (
        ((15, tall - 4), (16, tall - 4)) if locked else ()
    ):
        t.put(x, y, G + z, 0.3, IRON, 0)
    if locked:  # the padlock's bow
        for z, xs in ((tall, (13, 18)), (tall + 1, (13, 18)), (tall + 2, (14, 15, 16, 17))):
            for x in xs:
                t.put(x, Y1 + 2, G + z, 2.9, IRON, 0)
                t.put(x, Y1 + 1, G + z, 2.0, IRON, 0)
    return t


def altar(seed=0):
    """A table to lay one thing on: a broad low slab on a foot, its middle empty, so that whatever lies there is seen whole. All that
    adorns it stands off the middle: the cloth lies flat and hangs in front, the candles stand at the slab's far corners."""
    t = Tile(seed)
    t.box((4, 27), (6, 25), (0, 1), 1.7, WALL, jitter=0.2)
    t.box((7, 24), (9, 22), (2, 6), lambda x, y, z: 2.0 + z * 0.05, WALL, jitter=0.2)
    t.box((5, 26), (7, 24), (7, 9), lambda x, y, z: 2.4 + front(x, y) * 0.9, WALL, jitter=0.15)
    for x in range(12, 20):  # the cloth, let into the slab
        edge = x in (12, 19)
        for y in range(7, 25):
            t.put(x, y, G + 9, 3.0 if edge else 2.0 + front(x, y) * 0.6, "gold" if edge else "plum", 0.2)
        for z in range(2, 10):
            t.put(x, 25, G + z, 3.0 if edge or z == 2 else 1.6 + z * 0.06, "gold" if edge or z == 2 else "plum", 0.2)
    for x, y in ((25, 8), (6, 23)):  # a candle to the right and to the left as the camera sees it
        for a in (0, -1 if x > 16 else 1):
            for z in range(10, 14 if a else 15):
                t.put(x + a, y, G + z, 3.6 - (0.5 if a else 0), "bone")
        t.put(x, y, G + 15, 3.8, "rust")
        t.put(x, y, G + (16 if beat(2) % 2 else 15), 2.6 if beat(2) % 2 else 3.8, "rust")
        for z in (7, 8):
            t.put(x + (2 if x > 16 else 0), y + (0 if x > 16 else 2), G + z, 3.4, "bone", 0.1)  # wax run over the edge
    for x in range(23, 27):  # a corner broken off the slab, lying at the foot
        for y in range(21, 25):
            if (x - 23) + (y - 21) >= 4:
                for z in (7, 8, 9):
                    t.cut(x, y, G + z)
    t.box((26, 29), (24, 26), (0, 1), 2.4, WALL, jitter=0.15)
    return t


# Those who live here stand about in stone too: whom one shows, and how far from the edge its plinth is and how high.
CARVED = (("jackal", 4, 6), ("hero", 7, 6), ("troll", 3, 3), ("shade", 6, 5), ("mage", 7, 7))


def carved(t, name, wide, high):
    """One of them on its plinth, looking to y. It is a frame of its own, never a pose made for it: as it stands, or the hero as he
    lifts his mace. What is light in it is light in the stone too, and moss lies on its back."""
    figure, (idle, *_), *_ = BREEDS[name]
    body = hero.hero(hero.SLASH[0], weapon="mace", armour="banded") if name == "hero" else figure(idle)
    for z, step in (((0, high - 2), 0), ((high - 1, high - 1), 1)):
        side = wide + step, 31 - wide - step
        t.box(side, side, z, lambda x, y, z: 1 + 0.15 * z + 0.8 * step + 0.4 * front(x, y), IRON, cut=2)
    occ, light = np.rot90(body.occ), np.rot90(body.rgb @ (0.3, 0.59, 0.11))
    dark, pale = np.percentile(light[occ], (6, 96))
    cells = np.argwhere(occ)
    long_, broad, _ = np.ptp(cells, 0) + 1
    for cell in cells:
        x, y, z = cell - cells.min(0) + (16 - long_ // 2, 16 - broad // 2, high)
        lit = np.clip((light[tuple(cell)] - dark) / (pale - dark), 0, 1) ** 0.8
        t.put(x, y, G + z, round((1.45 + 2.2 * lit + 0.012 * z) * 4) / 4, IRON, 0)
    for x, y, z in np.argwhere(t.occ & ~np.roll(t.occ, -1, 2)):
        if G + high <= z < G + 25 and x > 14 + 5 * h(y // 3, z // 3, 5) and y < 16 + 6 * h(x // 3, z // 3, 6):
            t.put(x, y, z, 1.7, "moss", 0.2)
    return t


def statue(seed=0):
    """Whoever was honoured here, on a plinth; it looks to y. In a few big cut boxes one hooded with folded arms, one a beast that
    sits, and one of which only the feet and the lower half are left; and one of those who live here."""
    t = Tile(seed)
    if seed > 2:
        return carved(t, *CARVED[seed - 3])
    S = lambda x, y, z: 1.3 + z * 0.06 + front(x, y) * 0.5
    t.box((6, 25), (6, 25), (0, 3), lambda x, y, z: 1.2 + z * 0.15 + front(x, y) * 0.4, IRON, cut=2)
    if seed == 0:
        t.box((9, 22), (9, 22), (4, 8), S, IRON, cut=2)
        t.box((10, 21), (10, 21), (9, 18), S, IRON, cut=2)
        t.box((7, 24), (10, 21), (15, 20), S, IRON, cut=2)  # shoulders
        t.box((9, 22), (20, 22), (13, 15), 2.6, IRON)  # the folded arms
        t.box((11, 20), (11, 21), (21, 29), S, IRON, cut=2)  # the hood
        t.box((14, 17), (11, 14), (30, 30), 3.0, IRON)
        t.box((13, 18), (21, 21), (22, 27), 0.5, IRON, jitter=0.05)  # the hollow of it
        t.box((22, 24), (11, 15), (19, 21), 2.2, "moss", jitter=0.2)
    elif seed == 1:
        t.box((10, 21), (8, 19), (4, 13), S, IRON, cut=2)  # haunches
        t.box((11, 20), (12, 21), (9, 19), S, IRON, cut=2)  # the chest
        for x in (11, 18):
            t.box((x, x + 2), (20, 23), (4, 14), lambda x, y, z: 1.6 + z * 0.06, IRON, cut=2)  # forelegs, straight
            t.box((x, x + 2), (24, 25), (4, 5), 2.3, IRON)
        t.box((11, 20), (13, 23), (19, 26), S, IRON, cut=2)  # the head
        t.box((13, 18), (23, 26), (19, 23), lambda x, y, z: 1.9 + z * 0.04, IRON, cut=2)  # its muzzle
        for x in (12, 18):
            t.box((x, x + 1), (24, 24), (24, 24), 0.4, IRON)
            t.box((x, x + 1), (14, 16), (27, 29), 2.9, IRON, cut=3)  # ears
        for x in (6, 21):  # folded wings
            t.box(
                (x, x + 4), (6, 14), (9, 22), lambda x, y, z: 1.2 + z * 0.06 - (0.5 if y % 3 == 0 else 0), IRON, cut=2
            )
    else:
        t.box((9, 22), (9, 22), (4, 8), S, IRON, cut=2)
        for x in range(10, 22):
            for y in range(10, 22):
                top = 14 + int((x - 10) * 0.45 + (h(x // 3, y // 3, 23) + 0.5) * 3)
                for z in range(9, top):
                    t.put(x, y, G + z, S(x, y, z) + (0.9 if z == top - 1 else 0), IRON, 0.1)
        t.box((9, 22), (20, 22), (4, 9), lambda x, y, z: 1.5 + z * 0.07 - (0.6 if x % 4 == 0 else 0), IRON)  # the hem
        t.box((2, 7), (20, 26), (0, 5), lambda x, y, z: 1.6 + z * 0.15, IRON, cut=2)  # its head lies beside it
        t.box((4, 6), (27, 27), (1, 3), 0.6, IRON)
        for x in range(10, 16):
            for y in range(10, 16):
                top = np.flatnonzero(t.occ[x, y, G:])
                if len(top) and (x - 10) + (y - 10) < 7:
                    t.put(x, y, G + top.max(), 2.0, "moss", 0.2)
    for x in range(18, 26):  # growth on the plinth
        for y in range(6, 14):
            if t.occ[x, y, G + 3] and not t.occ[x, y, G + 4]:
                t.put(x, y, G + 3, 1.4 + (25 - x) * 0.12, "moss", 0.2)
    for x, y, z in ((6, 24, 3), (6, 25, 3), (7, 25, 3), (6, 25, 2), (24, 24, 3), (25, 25, 3), (24, 25, 3), (25, 25, 2)):
        t.cut(x, y, G + z)  # the plinth's corners knocked off
    return t


def table(seed=0):
    """A table of boards. Tables side by side are one long one: the boards run on, and a leg stands only at a corner with no table on
    either side of it; where there is none, one post carries it."""
    t = Tile(seed)
    A, B = 8, 23
    for x in range(N):
        for y in range(N):
            if not band(x, y, A, B):
                continue
            along, over = (y, x) if y < A or y > B else (x, y)
            rim = not all(
                band(a, b, A, B)
                for a, b in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1))
                if 0 <= a < N and 0 <= b < N
            )
            tone = 1.8 + h(over // 5 + 3, seed, 12) * 0.5 - (0.5 if over % 5 == 3 and over > A else 0)
            t.put(x, y, G + 10, tone - 0.3, WOOD, 0.12)
            t.put(x, y, G + 11, tone + (0.35 if rim else 0.1), WOOD, 0.12)
    legs = corners(A, B)
    for x, y in legs:
        x, y = min(max(x, 0), 25) + (x < 16), y + (1 if y < 16 else -2)
        t.box((x, x + 1), (y, y + 1), (0, 9), lambda x, y, z: 1.05 + z * 0.05, WOOD)
    if not legs:
        t.box((14, 17), (14, 17), (0, 9), lambda x, y, z: 1.05 + z * 0.05, WOOD, cut=2)
        t.box((11, 20), (15, 16), (0, 0), 1.2, WOOD)
        t.box((15, 16), (11, 20), (0, 0), 1.2, WOOD)
    return t


def laid(seed=0):
    """What stands on a table: a mug and a plate, a jug and crumbs, or a burnt down candle and a book."""
    t = Tile(seed)
    t.floats = True
    Z = 12
    if seed == 0:
        t.box((10, 12), (12, 14), (Z, Z + 3), lambda x, y, z: 2.2 + (z - Z) * 0.3, "rust", cut=3)  # a mug
        t.put(11, 13, G + Z + 3, 0.6, "rust")
        t.put(13, 13, G + Z + 1, 2.0, "rust")
        t.put(13, 13, G + Z + 2, 2.4, "rust")
        t.box(
            (15, 20),
            (15, 20),
            (Z, Z),
            lambda x, y, z: 3.4 if min(x - 15, 20 - x, y - 15, 20 - y) else 3.0,
            "bone",
            cut=2,
        )  # a plate
        t.box((17, 18), (17, 18), (Z + 1, Z + 1), 2.2, "gold")
    elif seed == 1:
        for z in range(8):  # a jug
            r = (2.4, 3.2, 3.4, 3.2, 2.6, 1.7, 1.5, 2.2)[z]
            for x in range(9, 18):
                for y in range(9, 18):
                    if flames.around(x - 13, y - 13) <= r:
                        t.put(
                            x,
                            y,
                            G + Z + z,
                            1.3
                            + z * 0.22
                            + (0.5 if z in (3, 7) else 0)
                            - (1.2 if z == 7 and flames.around(x - 13, y - 13) < 1.2 else 0),
                            "crypt",
                            0,
                        )
        for x, y in ((19, 18), (20, 18), (17, 20), (21, 21)):
            t.put(x, y, G + Z, 2.9, "gold", 0)
    elif seed == 2:
        t.box(
            (10, 17),
            (15, 21),
            (Z, Z + 1),
            lambda x, y, z: 1.6 + 0.5 * (z > Z) + (0.7 if x == 10 else 0),
            "blood",
            cut=3,
        )  # a book
        t.box((11, 17), (15, 20), (Z, Z), 3.2, "bone")
        for x, y, top in ((19, 12, 3), (20, 12, 4), (19, 13, 4), (20, 13, 2)):  # a candle
            for z in range(top):
                t.put(x, y, G + Z + z, 3.2 + z * 0.15, "bone", 0.05)
        t.put(20, 12, G + Z + 4, 0.8, "slate", 0)
        for x, y in ((18, 12), (21, 13), (19, 14)):
            t.put(x, y, G + Z, 3.0, "bone", 0.05)
    return t


def aside(seed=0):
    """The chair shoved into the corner of its tile that the camera sees at the left, by one too big to stand on it."""
    c = chair(seed)
    t = Tile(seed)
    for x, y, z in np.argwhere(c.occ):
        t.occ[x - 10, y + 9, z] = True
        t.rgb[x - 10, y + 9, z] = c.rgb[x, y, z]
    return t


def staves(seed=0):
    """What is left of a barrel under one too big to stand in it: its staves pressed apart flat on the floor, a hoop, the head."""
    t = Tile(seed)
    for i, (x, y, long_, along) in enumerate(
        (
            (2, 4, 15, 0),
            (15, 1, 14, 0),
            (1, 11, 13, 1),
            (27, 8, 15, 1),
            (6, 26, 14, 0),
            (22, 18, 12, 1),
            (9, 9, 14, 0),
            (8, 18, 12, 0),
        )
    ):
        for a in range(long_):
            for b in range(3):
                for z in (
                    (0, 1) if 1 < a < long_ - 2 else (0,)
                ):  # bent as it was in the barrel: its ends lie, its middle stands off
                    px, py = (x + a, y + b) if along == 0 else (x + b, y + a)
                    t.put(
                        px, py, G + z, 1.5 + (0, 0.35, -0.15, 0.25)[i % 4] + z * 0.4 - (0.4 if b == 0 else 0), WOOD, 0.1
                    )
    for x in range(4, 27):
        for y in range(4, 27):
            d = flames.around(x - 15.5, y - 15.5)
            if 8.6 < d <= 10.2:
                t.put(x, y, G + 2 if t.occ[x, y, G + 1] else G, 1.8 + front(x, y) * 0.4, IRON, 0.1)
    return t


def chair(seed=0, low=False):
    """A chair that looks to x; low, of its back stand only the stumps, for someone stands on the seat. Side by side they are a
    bench: a plank on legs at its ends and here and there under it, with no back."""
    t = Tile(seed)
    if goes("+x"):
        A, B = 12, 19
        for x in range(N):
            for y in range(N):
                if band(x, y, A, B, 4):
                    rim = not all(
                        band(a, b, A, B, 4)
                        for a, b in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1))
                        if 0 <= a < N and 0 <= b < N
                    )
                    t.put(x, y, G + 6, 1.5, WOOD, 0.1)
                    t.put(x, y, G + 7, 2.0 + (0.35 if rim else 0), WOOD, 0.15)
        x = 15 if goes("-x") or goes("+y") else 7
        t.box((x, x + 1), (A + 1, B - 1), (0, 5), lambda x, y, z: 1.1 + z * 0.06, WOOD)
        return t
    for x in (11, 12, 19, 20):
        for y in (12, 13, 20, 21):
            for z in range(0, 6):
                t.put(x, y, G + z, 1.2 + z * 0.05, WOOD)
    t.box((11, 20), (12, 21), (6, 7), lambda x, y, z: 1.8 + front(x, y) * 0.7, WOOD, jitter=0.2)
    for y in range(12, 22):
        for z in range(8, 11 if low else 19):
            if y in (12, 13, 20, 21) or z in (17, 18) or z in (11, 12):
                t.put(11, y, G + z, 1.5 + z * 0.04, WOOD)
                t.put(12, y, G + z, 1.7 + z * 0.04, WOOD)
    return t


FRAME = 0  # the room's tick, 0..15: everything that moves is built for it, and after sixteen all is as it was


def beat(every, off=0):
    """Which of its four frames a thing shows that changes once in `every` ticks. Fire changes at each, what a condition or a drop
    does at every second, a breath, a glow and a cloud at every fourth: the calmer a thing, the slower."""
    return (FRAME + off) // every % 4


def cushion(t, cx=15.5, cy=16.0, r=9.0):
    """The moss a plant stands in: a low pad with a ragged rim, lighter toward the middle."""
    for x in range(N):
        for y in range(N):
            d = math.hypot(x - cx, y - cy) + h(x // 2, y // 2, 61 + t.seed) * 5
            if d < r:
                t.put(x, y, G, 1.2 + 0.9 * (1 - d / r), "moss", 0)


def gust(late=0.0):
    """The air is still but for one gust in sixteen ticks, which crosses the room; it bends what it meets fast, lets go slowly and
    lets it swing back once: -0.3..1. At any moment most of the room rests, and the eye goes to what moves for a reason."""
    t = (FRAME - late) % 16
    at = (0, 0.7, 1.0, 0.7, 0.3, -0.3, 0, 0)
    i = int(t)
    return at[i] + (at[i + 1] - at[i]) * (t - i) if i < 7 else 0.0


# ---- what grows. Every plant is one big gesture first (a leaf that arches, a head as wide as a third of the plant's height), its colour
# runs from a dark foot to a light tip, and most of the space it takes is air: the good voxel plants measured fill 4 to 13 in a hundred.


def wind(x, y, k=1.0):
    """How far the gust pushes a tip at this place of the tile, times k."""
    return gust((x + y * 0.5) / N) * k


ACROSS = -math.pi / 4  # the way that runs across the view: what bends this way shows its bend


def leafed(t, x0, y0, z0, ang, n, wide, rise, fall, fam, lo=0.9, hi=3.0, rib=0.6, peak=0.55, fold=0.35):
    """A broad leaf from (x0, y0, z0): n long, `wide` across at its middle, a lens that ends in a point. It climbs by `rise` up to
    `peak` of its length and then hangs by `fall`; its sides fold down from a darker rib. Dark at the root, light at tip and edge."""
    c, s = math.cos(ang), math.sin(ang)

    def up(u):
        return rise * (1 - (1 - u / peak) ** 2) if u < peak else rise - fall * ((u - peak) / (1 - peak)) ** 2

    for x in range(int(x0) - n - 1, int(x0) + n + 2):
        for y in range(int(y0) - n - 1, int(y0) + n + 2):
            a = (x - x0) * c + (y - y0) * s
            b = abs(-(x - x0) * s + (y - y0) * c)
            u = a / n
            if not -0.5 / n <= u <= 1:
                continue
            u = max(0, u)
            w = max(0.62, wide / 2 * math.sin(math.pi * min(1, u**0.75 * 0.97 + 0.03)) ** 0.8)
            if b > w:
                continue
            z = up(u) - b * fold
            low = min(z, up(max(0, u - 1 / n)) - b * fold, up(min(1, u + 1 / n)) - b * fold)
            v = lo + (hi - lo) * u + (0.45 if b > w - 1 and w > 1.2 else 0) - (rib if b < 0.6 and w > 1.2 else 0)
            for zz in range(int(math.floor(low + 0.5)), int(math.floor(z + 0.5)) + 1):
                t.put(x, y, G + z0 + max(-z0, zz), v, fam, 0.05)


def stem(t, pts, fam, lo, hi, thick=1):
    """A stem through the points, face to face, dark at its foot."""
    x, y, z = pts[0]
    n = sum(max(abs(b - a) for a, b in zip(p, q)) for p, q in zip(pts, pts[1:])) or 1
    k = 0

    def dot(v):
        for i in range(thick):
            for j in range(thick):
                t.put(x + i, y + j, G + z, v, fam, 0.05)

    dot(lo)
    for q in pts[1:]:
        q = [int(round(v)) for v in q]
        while (x, y, z) != tuple(q):
            d = [q[0] - x, q[1] - y, q[2] - z]
            i = max(range(3), key=lambda i: (abs(d[i]), i))
            step = 1 if d[i] > 0 else -1
            if i == 0:
                x += step
            elif i == 1:
                y += step
            else:
                z += step
            k += 1
            dot(lo + (hi - lo) * min(1, k / n))


def bloom(t, x, y, z, r, fam, tone, petals=5, turn=0.3, up=0.9, heart=("gold", 3.8), glow=False):
    """A flower as a cup: broad petals that rise and lean out, dark in the throat and light at the rim, round a bright heart."""
    for i in range(petals):
        leafed(
            t,
            x,
            y,
            z,
            turn + i * 2 * math.pi / petals,
            r,
            r * 0.95,
            r * up,
            0.5,
            fam,
            tone - 1.1,
            tone + 0.6,
            rib=0.3,
            peak=0.9,
            fold=-0.3,
        )
    for dx in (0, 1):
        for dy in (0, 1):
            for dz in (0, 1, 2):
                t.put(x + dx, y + dy, G + z + 2 + dz, heart[1] - (2 - dz) * 0.4, heart[0], 0, glow)


def rosette(t, x, y, long_, wide, rise, fall, fam, lo=0.8, hi=2.8, rib=0.6):
    """Leaves round a foot: four long ones along the grid's own ways, where an edge is clean, no two of one length, and under
    them darker short ones on the slants that close the gaps."""
    for i, k in enumerate((0.72, 0.6, 0.66, 0.55)):
        leafed(
            t,
            x,
            y,
            0,
            math.pi / 4 + i * math.pi / 2,
            int(round(long_ * k * 1.2)),
            wide * 0.9,
            rise * 0.5,
            fall * 0.4,
            fam,
            lo - 0.3,
            hi - 0.9,
            rib * 0.5,
        )
    for i, k in enumerate((1.0, 0.86, 0.7, 0.78)):
        leafed(t, x, y, 0, i * math.pi / 2, int(round(long_ * k)), wide, rise, fall, fam, lo, hi, rib)


def dome(t, cx, cy, z0, r, hgt, tone, fam, glow=False, light=1.0, cut=lambda x, y, z: None):
    """A round cap: layers of cut octagons that shrink ever faster toward the top."""
    for z in range(hgt):
        w = r * math.sqrt(max(0.05, 1 - (z / hgt) ** 2.2))
        for x in range(int(cx - r) - 1, int(cx + r) + 3):
            for y in range(int(cy - r) - 1, int(cy + r) + 3):
                if flames.around(x - cx, y - cy) > w:
                    continue
                own = cut(x, y, z)
                fm, tn = own or (fam, tone + light * z / max(1, hgt - 1) - (0.5 if z == 0 else 0))
                t.put(x, y, G + z0 + z, tn, fm, 0.05, glow)


# The tufts of a tile of grass: where, how wide and how high. A thin meadow, a middling and a thick one, and five tiles of each (a tile has
# four beside it): every one is another gesture (one tall tuft, two of a height, a gap), or a meadow would stand in rows.
MEADOW = (
    ((21, 12, 3.4, 7), (14, 9, 2.4, 4), (9, 24, 2.8, 5)),
    ((10, 25, 3.0, 6), (16, 22, 2.4, 4), (26, 15, 2.6, 4)),
    ((26, 22, 2.6, 5), (21, 25, 3.4, 7), (11, 13, 2.8, 4)),
    ((13, 18, 4.0, 7), (24, 9, 2.4, 4)),
    ((25, 10, 2.8, 5), (10, 21, 3.4, 6), (15, 26, 2.4, 4), (21, 19, 2.2, 3)),
    ((21, 21, 6.0, 10), (8, 12, 4.0, 6), (24, 7, 3.2, 5), (9, 24, 3.0, 5)),
    ((12, 21, 6.0, 9), (25, 12, 4.6, 8), (25, 26, 3.4, 6), (13, 8, 2.8, 4)),
    ((17, 13, 5.6, 8), (25, 24, 5.0, 9), (9, 25, 4.0, 6)),
    ((14, 16, 6.4, 10), (24, 23, 4.0, 7), (26, 9, 2.8, 5)),
    ((23, 15, 5.4, 9), (17, 25, 4.6, 8), (9, 9, 3.2, 5), (7, 19, 2.8, 5)),
    ((20, 19, 9.2, 13), (8, 25, 4.8, 8), (25, 7, 4.2, 7), (7, 10, 3.6, 5)),
    ((23, 22, 7.5, 14), (11, 13, 6.8, 9), (24, 8, 4.2, 7), (9, 25, 4.4, 7)),
    ((14, 20, 8.8, 12), (25, 12, 6.2, 10), (26, 26, 3.8, 7), (8, 8, 3.6, 5)),
    ((17, 23, 7.4, 13), (22, 11, 7.2, 11), (8, 13, 4.8, 7), (28, 23, 3.0, 6)),
    ((18, 16, 8.8, 12), (26, 25, 5.0, 10), (9, 26, 4.8, 8), (26, 6, 3.2, 5)),
)


def grass(seed=0, low=False):
    """Tall grass, or `low` where it is trodden, with the turf bare between its tufts and along the seams. No blade is higher than it
    stands from the two far sides of its tile: so it never hides the seam behind it, and one can count the tiles in a meadow."""
    t = Tile(seed)
    for i, one in enumerate(MEADOW[seed]):
        tuft(t, *one, seed + i, low)
    for x, y, z in np.argwhere(t.occ):
        if z - G >= min(x, y) - 2 or max(x, y) > N - 3:
            t.cut(x, y, z)
    return t


# Tall grass: where its clumps stand in a tile, how wide and how high. The same three kinds of place, five tiles of each.
STANDS = (
    ((19, 19, 4.6, 16), (9, 22, 3.0, 11)),
    ((14, 20, 4.4, 15), (23, 12, 3.4, 12)),
    ((21, 15, 4.8, 16), (12, 25, 2.8, 10), (9, 12, 2.6, 8)),
    ((17, 22, 4.6, 15), (25, 22, 2.8, 11)),
    ((22, 21, 4.4, 16), (12, 14, 3.4, 11)),
    ((20, 20, 6.2, 18), (10, 14, 4.2, 12), (24, 9, 3.2, 10)),
    ((13, 21, 5.8, 17), (24, 14, 4.8, 14), (24, 25, 3.4, 13)),
    ((21, 13, 5.6, 15), (14, 23, 5.2, 17), (8, 11, 3.0, 9)),
    ((18, 22, 6.0, 18), (24, 12, 4.4, 13), (10, 12, 3.8, 11)),
    ((23, 22, 5.4, 17), (13, 15, 5.4, 14), (10, 25, 3.4, 12)),
    ((19, 19, 8.4, 19), (8, 23, 4.4, 14), (24, 7, 4.2, 12), (8, 9, 3.6, 10)),
    ((22, 22, 7.2, 20), (11, 14, 6.4, 15), (24, 9, 4.4, 12), (9, 25, 4.2, 14)),
    ((15, 21, 7.6, 18), (25, 14, 5.6, 16), (26, 26, 3.6, 14), (9, 9, 4.2, 11)),
    ((19, 24, 6.4, 20), (22, 12, 6.6, 16), (9, 14, 5.0, 13), (27, 21, 3.4, 14)),
    ((17, 17, 8.0, 18), (26, 24, 4.8, 17), (10, 26, 4.4, 14), (25, 7, 3.4, 11)),
)


def stand(t, cx, cy, r, hgt, seed, clear):
    """A clump of tall grass: stalks one voxel wide that part toward the tip as a sheaf does, shorter and more bent the farther out, dark
    at the foot, dry and light where they end; one in four bears an ear. `clear(x, y)` is how high a stalk may be at a place."""
    push = wind(cx, cy, 2.6)
    for a, b in np.ndindex(2 * int(r) + 5, 2 * int(r) + 5):
        a, b = a - int(r) - 2, b - int(r) - 2
        q, w = h(cx + a + seed, cy + b, 71) + 0.5, h(a, b, seed + 13) + 0.5
        turn = math.atan2(b, a)
        d = math.hypot(a, b) / (r * (1 + 0.16 * math.sin(3 * turn + seed) + 0.1 * math.sin(5 * turn + 2 * seed)))
        if d > 1.05 or (a + b) % 2 or (a % 2 and w > 0.55):
            continue
        top = round(min(hgt * (1 - 0.3 * d * d) * (0.78 + 0.32 * q) * (1 if d < 0.72 else 0.45 + 0.55 * w), clear(cx + a, cy + b)))
        if top < 2:
            continue
        ear = 3 if top > 0.6 * hgt and w > 0.72 else 0
        lean = 0.3 + 0.5 * q
        at = (cx + a, cy + b)
        for z in range(top + ear):
            f = z / hgt
            out = lean * max(0, z / top - 0.3) ** 1.6 * 0.95
            x, y = round(cx + a + a * out + push * f * f * 2), round(cy + b + b * out)
            tone = 0.65 + 2.0 * f * (0.8 + 0.4 * q) + 0.25 * (z == top - 1)
            fam = "moss" if z < top * (0.6 + 0.3 * w) else "marsh"
            if z >= top:
                tone, fam = 2.1 + 0.35 * (z - top), "lichen"
            for way in {at, (x, at[1]), (x, y)}:  # joined face to face where it bends
                t.put(*way, G + z, tone, fam, 0)
            at = (x, y)


def tallgrass(seed=0, low=False):
    """Tall grass, with the turf bare between its clumps and along the seams, so one can count the tiles in a meadow. Where someone stands
    in it (`low`) it is trodden flat in the middle, and stands on about them: high behind, and in front no higher than leaves them seen."""
    t = Tile(seed)

    def clear(x, y):
        if min(x, y) < 3 or max(x, y) > N - 4:
            return 0
        if not low:
            return min(x, y) + 7
        far = max(abs(x - 15.5), abs(y - 15.5))
        return 0 if far < 9 else 13 if x + y < 26 else 8 - 0.12 * (x + y - 26)

    for i, one in enumerate(STANDS[seed]):
        stand(t, *one, seed + i, clear)
    if low:
        for x, y in np.ndindex(N, N):  # stalks that lie, their tips outward
            a, b = x - 15.5, y - 15.5
            if 3 < math.hypot(a, b) < 12 and h(int(math.atan2(b, a) * 5), seed, 3) > 0.1 and h(x, y, seed) > -0.25:
                t.put(x, y, G, 1.6 + 0.1 * math.hypot(a, b), "marsh" if h(x // 2, y // 2, seed) > 0 else "moss", 0)
    return t


# Where flowers stand in a tile and how high: three tiles of pale stars, three of bells.
FLOWERS = (
    ((9, 17, 5), (15, 27, 7), (26, 16, 6), (18, 8, 5)),
    ((22, 23, 7), (27, 19, 4), (11, 12, 6)),
    ((12, 24, 6), (8, 19, 4), (16, 20, 8), (25, 9, 5)),
    ((24, 24, 7), (7, 9, 4), (13, 20, 9)),
    ((17, 15, 9), (21, 19, 6)),
    ((10, 25, 8), (24, 11, 9), (27, 15, 5)),
)


def flowers(seed=0):
    """Where a meadow is in flower: a few pale stars on thin stalks, or spikes of bells."""
    t = Tile(seed)
    bells = seed > 2
    for x, y, z in FLOWERS[seed]:
        for k in range(z):
            t.put(x, y, G + k, 1.4 + k * 0.1, "moss", 0)
        for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            t.put(x + a, y + b, G + z, 3.4, "plum" if bells else "bone", 0)
        t.put(x, y, G + z, 3.6, "gold", 0)
        if bells and z > 6:
            for k in range(2, z - 1, 2):
                t.put(x + 1 - k % 4, y + 1, G + k + 1, 2.4 + k * 0.15, "plum", 0)
    return t


def toadstool(t, cx, cy, hgt, r, fam, tone, glow=False, warts=True, lift=0):
    """A stem that swells at its foot, dark gills under an overhang, a round cap with a few pale warts two voxels wide."""
    fat = r >= 3.5
    for z in range(hgt + 1):
        w = (1.5 if z == 0 else 1.0) if fat else (0.9 if z == 0 and r > 2 else 0.4)
        for dx in range(-2, 4):
            for dy in range(-2, 4):
                if flames.around(dx - 0.5 * fat, dy - 0.5 * fat) <= w + 0.1:
                    t.put(cx + dx, cy + dy, G + z, 2.0 + 1.3 * z / hgt, "bone", 0.05)
    for z in range(lift):
        t.put(cx, cy, G + hgt + z, 3.4, fam, 0, True)
    z0 = hgt + lift
    if r >= 2:
        dome(t, cx + 0.5 * fat, cy + 0.5 * fat, z0 - 1, r - 1, 1, tone - 0.7, fam, glow)
    dome(t, cx + 0.5 * fat, cy + 0.5 * fat, z0, r, max(2, int(round(r * 0.85))), tone, fam, glow, 0.9)
    for sx, sy in ((-0.1, 0.1), (0.72, 0.05), (0.1, 0.75), (-0.62, 0.35), (0.35, -0.6)) if warts and r >= 4 else ():
        for i in range(2):
            for j in range(2):  # a wart lies on the skin, it never runs down the side
                x, y = int(round(cx + sx * r)) + i, int(round(cy + sy * r)) + j
                top = np.flatnonzero(t.occ[x, y, G + z0 :])
                if len(top):
                    t.put(x, y, G + z0 + top.max(), 3.8, "bone", 0, glow)


def fungus(seed=0):
    """Cold light: teal toadstools that breathe with FRAME, the tall ones behind, nothing in the middle: what lies or walks there
    is seen. A ring of them, a troop of small ones about one that leans, or two giants."""
    t = Tile(seed)
    g = (0, 0.2, 0.35, 0.2)[beat(4)]
    troop = (
        ((7, 7, 8, 5.4), (24, 6, 5, 3.4), (5, 23, 4, 2.8), (28, 16, 2, 1.6), (13, 28, 2, 1.8), (25, 27, 1, 1.4)),
        (
            (25, 6, 6, 4.2),
            (17, 4, 3, 2.6),
            (28, 14, 3, 2.4),
            (6, 10, 2, 1.8),
            (4, 18, 3, 2.2),
            (8, 27, 4, 3.0),
            (16, 28, 2, 1.6),
            (27, 25, 2, 1.8),
            (22, 21, 1, 1.2),
        ),
        ((8, 8, 11, 6.6), (22, 5, 7, 4.4), (5, 20, 3, 2.4), (28, 13, 2, 1.8), (9, 27, 1, 1.4)),
    )[seed]
    for cx, cy, hgt, r in troop:
        toadstool(t, cx, cy, hgt, r, "teal", 2.1 + g, True)
    return t


def cage(seed=0, low=False):
    """An altar whose thing is shut away: the same altar, and bars let down round the slab. They are one voxel thick and wide apart,
    with no roof, so that what is lost is still seen from above. Low: the bars cut short round whoever stands there."""
    t = altar(seed)
    X0, X1, Y0, Y1, F, R = 5, 26, 7, 24, 10, 16 if low else 32
    for x in range(X0, X1 + 1):
        for y in range(Y0, Y1 + 1):
            if x not in (X0, X1) and y not in (Y0, Y1):
                continue
            corner = x in (X0, X1) and y in (Y0, Y1)
            bar = (
                corner or (y in (Y0, Y1) and (x - X0) % 7 == 0) or (x in (X0, X1) and (y - Y0) % 6 == 0 and y < Y1 - 2)
            )
            for z in range(F, R):
                if z == F or z == R - 1 or bar:
                    t.put(
                        x, y, G + z, (1.5 if z == F else 2.0) + (z - F) * 0.05, "rust" if z == F and bar else IRON, 0.1
                    )
    t.box((17, 20), (Y1 + 1, Y1 + 1), (F + 1, F + 5), 3.0, "gold", jitter=0.1)
    t.put(18, Y1 + 1, G + F + 3, 0.6, IRON, 0)
    t.put(19, Y1 + 1, G + F + 3, 0.6, IRON, 0)
    return t


def barricade(seed=0):
    """Thrown up in haste: five logs driven in shoulder to shoulder, no two of one height or thickness, each cut off in two
    broad steps with its pale heart bare, and two beams lashed across them with rope. The fresh cuts are the palest thing on it."""
    t = Tile(seed)
    r = lambda k: h(seed * 3 + k, 7, 41 + k) + 0.5
    for i, (cx, hgt, w) in enumerate(
        ((3.5, 21, 2.6), (9.6, 25, 3.0), (16.0, 20, 2.7), (22.3, 27, 3.1), (28.2, 19, 2.5))
    ):
        hgt += int(r(i) * 3)
        cy = 12.5 + (i % 2) * 1.6
        own = (0, 0.35, -0.15, 0.25, 0.1)[i]
        for x in range(int(cx - 4), int(cx + 5)):
            for y in range(int(cy - 4), int(cy + 5)):
                d = flames.around(x - cx, y - cy)
                if d > w:
                    continue
                top = hgt - (
                    4 if y > cy + 0.5 else 0
                )  # two broad steps along the grid: a plane on the slant reads as knobs
                for z in range(top + 1):
                    if z == top and d <= w - 0.9:
                        t.put(x, y, G + z, 3.3, "bone", 0)  # the heart; the bark keeps its dark rim
                    else:
                        t.put(
                            x,
                            y,
                            G + z,
                            1.25 + own + 0.035 * z - (0.45 if d > w - 0.9 and (x < cx - 1 or x > cx + 1.5) else 0),
                            WOOD,
                            0.1,
                        )
    for z0, x0, x1, tone in ((3, 1, 28, 1.6), (11, 3, 31, 1.9)):  # two beams, neither as wide as the tile
        for x in range(x0, x1 + 1):
            for y in (16, 17, 18, 19):
                for z in range(4):
                    if (y in (16, 19)) + (z in (0, 3)) == 2:
                        continue
                    end = x in (x0, x1)
                    t.put(
                        x,
                        y,
                        G + z0 + z,
                        3.3 if end else tone + z * 0.2 + (0.15 if y == 19 else 0),
                        "bone" if end else WOOD,
                        0.05,
                    )
    for cx, z0 in ((8, 11), (21, 11), (15, 3)):  # rope: three turns round log and beam
        for k in range(3):
            for z in range(-1, 5):
                y = 20 if 0 <= z <= 3 else 19
                t.put(cx + k, y, G + z0 + z, 2.7 + 0.25 * (z == 4) - (0.8 if k == 1 else 0), "marsh", 0)
            for y in (17, 18):
                t.put(cx + k, y, G + z0 + 4, 3.0 - (0.8 if k == 1 else 0), "marsh", 0)
        for z in range(-5 if z0 > 5 else -2, -1):
            t.put(cx + 2, 20, G + z0 + z, 2.4 + 0.1 * z, "marsh", 0)  # its loose end
        t.put(cx + 2, 20, G + z0 - 1, 2.5, "marsh", 0)
    return t


def line(t, a, b, tone, fam="bone"):
    """A thread from one voxel to another, in steps that hang together face to face."""
    n = int(max(abs(q - p) for p, q in zip(a, b)) * 2) + 1
    last = tuple(a)
    for i in range(n + 1):
        to = [int(round(p + (q - p) * i / n)) for p, q in zip(a, b)]
        for axis in (2, 0, 1):
            if to[axis] != last[axis]:
                last = tuple(to[k] if k == axis else last[k] for k in range(3))
                t.put(last[0], last[1], G + last[2], tone, fam, 0)
        t.put(*to[:2], G + to[2], tone, fam, 0)


def web(seed=0):
    """An old web. Where a wall stands it is spun from the wall: rays from high on it, or from the corner of two, down to the floor
    and out along the stone, and between them threads that sag. In the open it lies on the floor. Dull thread, barely lighter than
    the stone, with a wrapped thing hung in it; a glint runs along the rays with FRAME."""
    t = Tile(seed)
    if not goes("+x"):
        r = lambda k: h(seed * 5 + k, 17, 73) + 0.5
        hub = (15, 16, 1)
        rays = [((i + r(10 + i) * 0.7) * 2 * math.pi / 7, 9 + r(20 + i) * 6) for i in range(7)]
        ends = [(hub[0] + math.cos(a) * d, hub[1] + math.sin(a) * d, 0) for a, d in rays]
        ends.append(ends[0])
    elif goes("+y"):  # from the corner of the two walls at the largest x and y
        hub = (30, 30, 25)
        ends = [(31, 8, 27), (31, 11, 14), (29, 19, 3), (24, 24, 0), (19, 29, 3), (11, 31, 14), (8, 31, 27)]
    else:
        hub = (30, 15, 22)
        ends = [(31, 1, 25), (31, 3, 10), (26, 7, 0), (20, 14, 0), (25, 23, 0), (31, 27, 9), (31, 30, 24)]
    for i, end in enumerate(ends):
        line(t, hub, end, 3.5 if i == beat(4) * 2 else 2.9)
    for i, (a, b) in enumerate(zip(ends, ends[1:])):
        for k, f in enumerate((0.35, 0.62, 0.9)):
            if h(i, k, 74 + seed) < -0.36:
                continue  # a thread gone
            p, q = ([h_ + (e - h_) * f for h_, e in zip(hub, end)] for end in (a, b))
            mid = [(u + v) / 2 + (w - (u + v) / 2) * 0.16 for u, v, w in zip(p, q, hub)]
            if hub[2] > 5:
                mid[2] = max(0, (p[2] + q[2]) / 2 - 1.5 * f)
            line(t, [round(v) for v in p], [round(v) for v in mid], 2.4)
            line(t, [round(v) for v in mid], [round(v) for v in q], 2.4)
    x, y, z = (18, 17, 0) if not goes("+x") else (25, 25, 12) if goes("+y") else (27, 14, 9)
    t.box(
        (x, x + 2),
        (y, y + 2),
        (z, z + (1 if z == 0 else 5)),
        lambda x, y, z: 2.7 + (z % 2) * 0.4,
        "bone",
        cut=2,
        jitter=0.1,
    )
    return t


def vent(seed=0):
    """A grate in the floor: a square shaft, dark, under iron bars; a breath of vapour rises with FRAME."""
    t = Tile(seed)
    for x in range(8, 24):
        for y in range(8, 24):
            rim = x in (8, 23) or y in (8, 23)
            bar = (x - 9) % 4 < 2
            t.put(
                x,
                y,
                G - 1,
                2.9 + front(x, y) * 0.3 if rim else 1.5 + front(x, y) * 0.5 if bar else 0.1,
                STONE if rim or not bar else IRON,
                0.1,
            )
    for i in range(3):  # vapour: small diamonds, paler upward
        z = 2 + ((beat(4) * 3 + i * 5) % 12)
        x = 12 + i * 4
        y = 12 + (i * 5) % 9
        for dx, dy, dz in ((0, 0, 0), (1, 0, 0), (0, 1, 0), (0, 0, 1), (1, 1, 0)):
            t.put(x + dx, y + dy, G + z + dz, 3.0 + z * 0.05, "slate", 0.05)
    t.floats = True  # gas may float
    return t


def jaws(seed=0, shut=False):
    """A hunter's trap of iron: two bows with teeth, open about a plate, or shut on what trod on it. A chain pegs it to the floor."""
    t = Tile(seed)
    c, r = 15.5, 6.5
    for x in range(6, 26):
        for y in range(5, 27):
            u, v = x - c, y - c
            far = math.hypot(u, v)
            if not shut and r - 1.0 < far <= r + 0.45:
                t.put(x, y, G, 1.7 + 0.25 * (u < 0), "slate", 0.1)
            elif max(abs(u), abs(v)) < 2 and not shut:
                t.put(x, y, G, 2.9, "rust", 0.1)
            elif abs(u) < 1 and abs(v) < r + 3 - 2 * shut:  # the bar, and a spring at either end
                t.put(x, y, G, 2.5, "slate", 0.1)
            elif abs(u) < 2 and r < abs(v) < r + 3:
                t.put(x, y, G, 2.1, "slate", 0.1)
                if abs(v) < r + 2:
                    t.put(x, y, G + 1, 2.7, "slate", 0.1)
    for k in range(5):
        a = math.radians(26 + 32 * k)
        for side in (1, -1):
            if shut:
                continue
            x, y = round(c + side * r * math.sin(a) - 0.01 * side), round(c + r * math.cos(a))
            for z in range(4):
                t.put(x, y, G + z, 2.2 + 0.6 * z, "slate" if z < 2 else "hoar", 0)
    if shut:
        for y in range(7, 25):
            for z in range(0, 9):
                far = math.hypot(y - c, z * 0.95)
                if r - 1.0 < far <= r + 0.5:
                    for x in (14, 15, 16, 17):
                        if x in (14, 17) and z == 0:
                            continue
                        tooth = (y + (x > 15)) % 2 == 0
                        if x in (15, 16) and not tooth and z > 1:
                            t.put(x, y, G + z, 3.8, "hoar", 0)
                        else:
                            t.put(x, y, G + z, 1.7 + 0.12 * z, "slate", 0.1)
    for k, (x, y) in enumerate(((15, 25), (16, 25), (17, 26), (18, 26), (19, 27), (20, 27), (21, 28))):  # its chain
        t.put(x, y, G, 2.8 if k % 2 else 1.5, "slate", 0)
        t.put(x, y - 1, G, 2.0 if k % 2 else 1.5, "slate", 0)
    for z in range(3):
        t.put(22, 28, G + z, 1.3 + 0.4 * z, "slate", 0)
        t.put(22, 27, G + z, 1.3 + 0.4 * z, "slate", 0)
    return t


def trap(seed=0, fam="rust", tone=2.2, holds="fire"):
    """A pressure plate: a square stone a voxel proud of the floor, with three slots sunk in it. One model for every trap; which one
    it is, is told by a breath of what it holds leaking from the slots, in the form that thing has in the air (see air.py): never by
    colour alone, for from the game's distance seven colours in a slot are one. The alarm holds no gas but a bell."""
    t = Tile(seed)
    for x in range(7, 25):
        for y in range(7, 25):
            e = min(x - 7, 24 - x, y - 7, 24 - y)
            if e == 0:
                t.put(x, y, G - 1, 1.2, STONE, 0.1)
                continue  # the gap around the plate
            ring = (
                y in (11, 12, 15, 16, 19, 20) and 10 <= x <= 21
            )  # three inlaid slots, dull: a mechanism found, not a sign
            if ring:
                t.put(
                    x, y, G - 1, tone * 0.6, fam, 0.1
                )  # sunk a voxel and dark: holes with the kind's colour deep in them
            else:
                t.put(x, y, G, 2.5 + FLOORSHIFT + min(e, 5) * 0.06 + front(x, y) * 0.3, FLOORFAM, 0.1)
    b = beat(4)

    def lump(cx, cy, z, r, up=0.0, clear=True):
        for dx in range(-r, r + 1):
            for dy in range(-r, r + 1):
                for dz in range(-r, r + 1):
                    if flames.around(dx, dy) + abs(dz) * 0.8 <= r + 0.2 and z + dz > 0:
                        t.put(cx + dx, cy + dy, G + z + dz, tone + up + dz * 0.2, fam, 0)
                        t.wet[cx + dx, cy + dy, G + z + dz] = clear

    if holds == "fire":
        heat = {}
        for cx, cy, hgt, r in ((13, 15, 10, 2.3), (19, 19, 7, 1.8)):
            flames.tongue(heat, cx, cy, 0, hgt + (0, 1, 0, -1)[FRAME % 4], r, FRAME % 4, 0.3 * (cx > 15), 0.8, False)
        t.burn(heat)
    elif holds == "billow":
        lump(15, 15, 3, 4)
        lump(20, 19, 2 + b % 2, 3, 0.3)
    elif holds == "rings":
        for i in range(4):
            a = (i + b / 4) * math.pi / 2
            lump(int(round(15.5 + math.cos(a) * 6)), int(round(15.5 + math.sin(a) * 6)), 4, 2)
    elif holds == "sheets":  # crystals grown out of the slots, still
        for i, (cx, cy, hgt) in enumerate(
            ((13, 11, 5), (18, 12, 3), (11, 16, 3), (17, 16, 7), (13, 20, 4), (20, 19, 3))
        ):
            for z in range(hgt):
                for dx, dy in ((0, 0), (1, 0), (0, 1), (1, 1)) if z < hgt - 1 else ((0, 0),):
                    t.put(cx + dx, cy + dy, G + z, tone - 0.8 + z * 0.22 + (0.6 if b == i % 4 else 0), fam, 0)
    elif holds == "column":
        lump(15, 15, 2, 2)
        lump(15 + b % 2, 16, 6, 3, 0.4)
        lump(17, 14, 10, 3, 0.8)
    elif holds == "motes":
        for i in range(11):
            t.put(9 + i * 5 % 14, 9 + i * 9 % 14, G + 2 + (i * 3 + b * 2) % 8, tone - (i % 3) * 0.5, fam, 0)
        t.floats = True
    else:  # a bell under a yoke
        for z in range(8):
            w = (4.4, 3.4, 3.2, 3.0, 2.8, 2.2, 1.2, 0.6)[z]
            for x in range(10, 23):
                for y in range(10, 23):
                    if flames.around(x - 16, y - 16) <= w:
                        t.put(x, y, G + 1 + z, tone - 0.9 + z * 0.22 + (0.5 if z == 0 else 0), fam, 0.05)
    if holds in ("billow", "rings", "column"):
        t.floats = True
    return t


def trapdoor(seed=0):
    """A hatch of boards flush with the floor, in a frame of stone, with two iron hinges and a ring."""
    t = Tile(seed)
    for x in range(6, 26):
        for y in range(6, 26):
            if x in (6, 25) or y in (6, 25):
                t.put(x, y, G - 1, 2.9, STONE, 0.1)
                continue
            iron = x in (9, 10, 21, 22) and y < 13
            t.put(
                x,
                y,
                G - 1,
                1.6 if iron else 1.9 + front(x, y) * 0.5 - (0.6 if (y - 7) % 5 == 4 else 0),
                IRON if iron else WOOD,
                0.15,
            )
    for x, y in ((14, 21), (15, 21), (16, 21), (17, 21), (14, 22), (17, 22), (14, 23), (15, 23), (16, 23), (17, 23)):
        t.put(x, y, G, 1.8, IRON, 0.1)
    return t


def stones(seed=0):
    """Stepping stones, flush with the floor they lead to: one in the middle of the water, as broad as a beast that stands on it,
    and one on the way to each side that can be walked on, each a flat slab with a corner off, dark where the water wets it."""
    t = Tile(seed)
    r = lambda i: h(seed * 9 + i, 13, 57) + 0.5
    at = [(15 + int(r(1) * 2), 15 + int(r(2) * 2), 9, 8)]
    for i, k in enumerate(SIDES):
        if goes(k):
            u, v = 28, 14 + int(r(9 + i) * 4)
            x, y = {"+x": (u, v), "-x": (N - 1 - u, v), "+y": (v, u), "-y": (v, N - 1 - u)}[k]
            along, across = 2, 3 + int(r(13 + i) * 1.6)
            at.append((x, y) + ((along, across) if k[1] == "x" else (across, along)))
    for i, (cx, cy, rx, ry) in enumerate(at):
        lost = (int(r(20 + i) * 4)) % 4  # a corner broken off further
        cut = max(1, ry // 3)
        for x in range(cx - rx, cx + rx + 1):
            for y in range(cy - ry, cy + ry + 1):
                out = rx + ry - abs(x - cx) - abs(y - cy) - cut * (1 + 2 * ((x > cx) + 2 * (y > cy) == lost))
                if out < 0:
                    continue
                rim = min(rx - abs(x - cx), ry - abs(y - cy), out) == 0
                for z in range(2, G):
                    t.put(
                        x,
                        y,
                        z,
                        2.35 + 0.35 * rim + patches(x, y, seed, 7) * 0.5 if z == G - 1 else 0.7 + 0.1 * z,
                        STONE,
                        0,
                    )
    return t


def scorch(seed=0):
    """What burned: the stone blackened in a patch that runs on to every side where more of it did, with charred stubs in it. Of a
    field they stand where its tufts did; of one thing alone in the middle, in its pale ash."""
    t = Tile(seed)
    alone = not any(map(goes, SIDES))
    for x in range(N):
        for y in range(N):
            deep = 12 - flames.around(x - 15.5, y - 15.5) if alone else spread(x, y, seed)
            deep += h(x // 2 + seed, y // 2, 88) * 5
            if deep > 0:
                e = edge(x, y)
                tone = 1.5 - 0.1 * min(deep, 8.5) + patches(x, y, seed, 12) * 0.6 - 0.4 * (e == 0) + 0.35 * (e == 1)
                ash = max(0, deep - 5) * 0.3 if alone else 0
                t.put(x, y, G - 1 - (e == 0), tone + ash, "loam", 0)
    stubs = ((15, 15),) if alone else (((20, 18), (9, 23), (24, 7)), ((21, 23), (11, 12), (26, 11)))[seed]
    for i, (cx, cy) in enumerate(stubs):
        for k, (dx, dy) in enumerate(((0, 0), (3, -1), (-2, 3), (-3, -2), (1, 4))[: 5 - i]):
            if alone or spread(cx + dx, cy + dy, seed) > 3:
                for x, y, z in np.ndindex(2, 2, (4, 2, 1, 3, 2)[k] - i // 2):
                    t.put(cx + dx + x, cy + dy + y, G + z, 0.5 + 0.35 * z, "slate", 0.05)
    return t


def bones(seed=0):
    """Of three: the ribs of something big, a few limbs, or a gnoll's skull at the size of the gnoll's own head (11 long, 6 wide, 7 high), with two of its
    long bones, 2 thick like a creature's limb. Few, clean forms: a braincase with a low crest, a muzzle
    that steps down to the nose, one dark socket a side, a thin cheek arch with a gap behind it, the
    nose's hole, two fangs it rests on. Remains are no bigger than the creature they came from: a
    skull that fills the tile does not fit the creatures beside it."""
    if seed:
        return (ribs, limbs)[seed - 1](seed)
    t = Tile(seed)

    def B(x, y, z, tone, fam="bone"):
        t.put(x, y, G + z, tone, fam, 0.08)

    for x in range(11, 16):  # the braincase
        for y in range(13, 19):
            for z in range(0, 6):
                if (x in (11, 15)) + (y in (13, 18)) + (z in (0, 5)) >= 2 and not (x == 15 and z < 5):
                    continue
                B(x, y, z, 2.3 + z * 0.25 + (0.25 if y == 18 else 0))
    for x in range(11, 16):
        for y in (15, 16):
            B(x, y, 6, 2.5 - (0.4 if x == 13 else 0))  # the crest
    for x in range(16, 22):  # the muzzle, a step down toward the nose
        top = 4 if x < 19 else 3
        for y in range(14, 18):
            for z in range(1, top + 1):
                if y in (14, 17) and z == top:
                    continue
                if x == 21 and y in (15, 16) and z == 3:
                    continue  # the nose's hole is a real notch at the tip
                B(x, y, z, (1.6 if x == 21 and y in (15, 16) and z == 2 else 2.4 + z * 0.25) + (0.25 if y == 17 else 0))
    for y in (18, 13):  # a socket each side, and the brow over it
        for z in (2, 3):
            B(15, y, z, 0.5, "slate")
        B(15, y, 4, 3.5)
    for x in range(14, 18):
        B(x, 19, 2, 3.0)
        B(x, 12, 2, 2.6)  # the cheek arches
    for y in (19, 12):
        B(14, y, 1, 2.6)
    B(17, 18, 2, 2.8)
    B(17, 13, 2, 2.5)
    for x in (17, 19):
        B(x, 17, 0, 3.7)
        B(x, 14, 0, 3.4)  # cheek teeth
    for y in (14, 17):
        B(21, y, 0, 3.9)
        B(20, y, 0, 2.2)  # the fangs
    for q in range(12):  # a long bone lying before it
        for dy in (0, 1):
            for z in (0, 1):
                B(7 + q, 23 + dy, z, 2.3 + z * 0.5 - (0.4 if q in (3, 4) else 0))
    for q in range(7):  # a shorter one, broken, lying across the far side
        for dx in (0, 1):
            for z in (0, 1):
                B(7 + dx, 8 + q, z, 2.2 + z * 0.5)
    return t


# Dressed stones that lie about, each by its near corner and its size: beside two drums of a pillar, heaped, before what is left of
# a wall, and trodden flat.
LYING = (
    ((24, 8, 0, 5, 4, 3), (15, 27, 0, 4, 3, 2), (27, 28, 0, 3, 3, 2)),
    (
        *((6, 7, 0, 12, 9, 7), (18, 9, 0, 9, 11, 6), (9, 17, 0, 10, 8, 5), (19, 20, 0, 7, 6, 4), (10, 10, 6, 11, 8, 6)),
        *((3, 17, 0, 4, 5, 3), (13, 26, 0, 5, 3, 2), (27, 14, 0, 3, 4, 2), (26, 25, 0, 3, 3, 2)),
    ),
    ((15, 17, 0, 9, 6, 5), (4, 18, 0, 6, 8, 4), (24, 23, 0, 5, 5, 3), (14, 26, 0, 4, 3, 2)),
    (
        (8, 8, 0, 9, 8, 2),
        (18, 9, 0, 7, 9, 2),
        (7, 17, 0, 8, 7, 2),
        (16, 19, 0, 9, 6, 2),
        (3, 12, 0, 3, 4, 2),
        (25, 22, 0, 4, 4, 2),
    ),
)


def rubble(seed=0):
    """What has fallen in: two drums of a pillar, one on its side and one that stands; big stones on one another; or the end of a
    wall, its courses broken off in steps, and before it what came down."""
    t = Tile(seed)
    if seed == 0:
        for x, y, z in np.ndindex(N, N, 18):
            lies, stands = flames.around(x - 11.5, z - 7.5), flames.around(x - 25, y - 21)
            groove = int((math.atan2(z - 7.5, x - 11.5) / math.pi + 1) * 6 + 0.5) % 2
            if lies <= 7.9 and y == 24:  # the end it shows: a rim, and the hole of its peg
                t.put(x, y, G + z, 2.8 if lies > 5.6 else 1.2 if lies < 2 else 2.2, WALL, 0.05)
            elif lies <= (6.6 if groove else 7.9) and 3 <= y < 24:
                t.put(x, y, G + z, 1.35 + z * 0.1 - 0.35 * groove, WALL, 0.05)
            if stands <= 5.6 and z < 5:
                t.put(x, y, G + z, (2.8 if stands > 3.6 else 2.1) if z == 4 else 1.4 + 0.1 * z, WALL, 0.05)
    if seed == 2:
        for i, courses in enumerate((2, 3, 4, 4, 3, 3, 1)):  # how many are left over each half stone
            for course, a, d, z in np.ndindex(courses, 4, 7, 5):
                joint, top = z == 0 or (a == 0 and (i + course) % 2 == 0), z == 4
                tone = 1.45 + 0.12 * course + 0.6 * h((i + course) // 2, course, 7) - 0.5 * joint
                tone += (1.0 if course == courses - 1 else 0.3) * top
                t.put(2 + 4 * i + a, 6 + d, G + 5 * course + z, tone, WALL, 0)
    for x, y, z, a, b, c in LYING[seed]:
        own = 1.6 + 0.04 * z + 0.3 * h(x, y, 90)
        tone = lambda i, j, k, own=own, top=z + c - 1: (
            own + 0.35 * (k - top + c - 1) / c + 0.9 * (k == top) + 0.25 * front(i, j)
        )
        t.box((x, x + a - 1), (y, y + b - 1), (z, z + c - 1), tone, WALL, cut=2, jitter=0.05)
    return t


def bone(t, x, y, z, long_, along, tone=2.4):
    """A long bone as thick as a limb, a knob at each end."""
    for q in range(long_):
        knob = q in (0, long_ - 1)
        for d in range(-1, 3) if knob else (0, 1):
            for up in (0, 1):
                p = (x + q, y + d) if along == 0 else (x + d, y + q)
                t.put(*p, G + z + up, tone + up * 0.5 + 0.3 * knob, "bone", 0.08)


def ribs(seed=0):
    """The ribs of something bigger than a man, half sunk in the floor: a spine and four pairs that arch up from it, each lower
    than the one before; a long bone beside."""
    t = Tile(seed)
    for x in range(5, 26):
        t.box((x, x), (14, 16), (0, 1), lambda x, y, z: 2.2 + z * 0.5 + 0.35 * (x % 3 == 0), "bone", jitter=0.08)
    for i, x in enumerate((7, 12, 17, 22)):
        top = (10, 9, 7, 4)[i]
        for way in (-1, 1):
            broken = 0.55 if (i, way) == (1, 1) else 0.8 if (i, way) == (2, -1) else 1.0
            last = (x, 15, 1)
            for q in range(1, 13):
                a = q / 12 * broken * math.pi * 0.8
                to = (
                    x + (q > 8),
                    int(round(15 + way * math.sin(a) * 8.4)),
                    int(round(1 + (1 - math.cos(a)) / 1.8 * top)),
                )
                line(t, last, to, 2.4 + 0.14 * to[2])
                last = to
    bone(t, 8, 26, 0, 13, 0)
    return t


def limbs(seed=0):
    """A few long bones as they were dropped, one across another, and the crown of a small skull."""
    t = Tile(seed)
    bone(t, 6, 12, 0, 15, 0)
    bone(t, 14, 7, 2, 14, 1, 2.6)
    bone(t, 21, 20, 0, 8, 0, 2.2)
    dome(t, 8, 21, 0, 3.6, 5, 2.4, "bone", light=1.0)
    for x, y in ((11, 20), (11, 22)):
        for z in (1, 2):
            t.put(x, y, G + z, 0.5, "slate", 0)
    return t


def shrub(seed=0):
    """A bush: a dark inside, and over it pads of leaves, one small cluster used again and again, set apart so the dark shows
    between them. Low pads are dark and hang, high ones are light; a few red berries sit in pairs on the near side."""
    t = Tile(seed)
    cushion(t)
    cx, cy = 15.5, 16.0
    for x in range(N):
        for y in range(N):
            for z in range(12):
                if ((x - cx) / 8.5) ** 2 + ((y - cy) / 7.5) ** 2 + ((z - 3) / 8.0) ** 2 < 1:
                    t.put(x, y, G + z, 0.5 + z * 0.05, "moss", 0.05)
    n = 46
    for i in range(n):
        u = 1 - (i + 0.5) / n * 1.12
        a = i * 2.39996 + seed
        w = math.sqrt(max(0, 1 - u * u))  # points spread evenly over a dome
        k = 1 + h(i, seed, 51) * 0.22
        x, y, z = cx + math.cos(a) * w * 11 * k, cy + math.sin(a) * w * 10 * k, max(1, 3 + u * 11 * k)
        tone = 1.1 + max(0, u) * 1.5 + h(i, 3, 52) * 0.5
        for dx in range(-2, 3):
            for dy in range(-2, 3):
                d = abs(dx) + abs(dy)
                if d > 2:
                    continue
                out = dx * math.cos(a) + dy * math.sin(a)  # the pad tips away from the bush's middle
                zz = z - out * 0.5 * w - (0.5 if d == 2 else 0)
                t.put(x + dx, y + dy, G + int(round(zz)), tone + (0.5 if d < 2 else 0.1) + out * 0.12, "moss", 0.05)
        if math.cos(a) + math.sin(a) > 0.8 and 0.05 < u < 0.6 and i % 2:
            for d in (0, 1):
                for e in (0, 1):
                    t.put(x + d, y + e, G + int(round(z)) + 1, 2.2 + e * 0.5, "rust", 0)
                    t.put(x + d, y + e, G + int(round(z)), 1.8, "rust", 0)
    return t


def bloodwort(seed=0):
    """A red cup on a thick stem over broad dark leaves with red ribs, and a bud that has yet to open."""
    t = Tile(seed)
    cushion(t)
    rosette(t, 15, 16, 13, 6, 5, 4, "moss", 0.9, 2.8)
    stem(t, [(15, 15, 0), (15, 15, 9), (15, 15, 13)], "rust", 0.9, 1.7, 2)
    bloom(t, 15, 15, 13, 6, "rust", 2.1, 5, 0.5)
    stem(t, [(14, 17, 1), (11, 20, 6), (10, 21, 10)], "rust", 0.9, 1.6)
    dome(t, 10, 21, 10, 1.7, 4, 1.6, "rust", light=1.2)
    return t


def fern(t, x0, y0, ang, n, rise, fall, fam, lo, hi, side=4, z0=0):
    """A frond: an arching rib with leaflets on both sides, long at its middle and short at its ends, a gap between each two."""
    c, s = math.cos(ang), math.sin(ang)
    last = None
    for q in range(n + 1):
        u = q / n
        z = rise * (1 - (1 - u / 0.6) ** 2) if u < 0.6 else rise - fall * ((u - 0.6) / 0.4) ** 2
        p = (int(round(x0 + c * q)), int(round(y0 + s * q)), z0 + max(0, int(round(z))))
        stem(t, [last or p, p], fam, lo + (hi - lo) * u - 0.3, lo + (hi - lo) * u - 0.3)
        last = p
        if q >= 2 and q % 2 == 0:
            m = max(1, int(round(side * math.sin(math.pi * min(1, u * 0.85 + 0.12)))))
            for sg in (1, -1):
                for k in range(1, m + 1):
                    x, y = p[0] - s * k * sg + c * k * 0.45, p[1] + c * k * sg + s * k * 0.45
                    t.put(x, y, G + max(0, p[2] - k // 3), lo + (hi - lo) * u + 0.25 * k, fam, 0.05)


def hemlock(seed=0):
    """Tall and airy: a spotted stem that forks into three, each with a wide pale umbel, over two ferny leaves."""
    t = Tile(seed)
    cushion(t)
    for a, n in ((0.2, 10), (2.0, 11), (4.1, 9)):
        fern(t, 15, 15, a, n, 5, 4, "moss", 0.9, 2.6)
    stem(t, [(15, 15, 0), (15, 15, 15)], "moss", 1.2, 2.2, 2)
    for z in (4, 9, 13):
        t.put(16, 16, G + z, 1.6, "rust", 0)
        t.put(15, 16, G + z + 1, 1.6, "rust", 0)
    for x, y, z, r in ((15, 15, 22, 4.6), (22, 13, 18, 3.4), (12, 22, 16, 3.4)):
        o = 0
        stem(t, [(15, 15, 12), ((15 + x) // 2, (15 + y) // 2, z - 4), (x + o, y, z - 1)], "moss", 1.8, 2.3)
        for dx in range(-5, 6):
            for dy in range(-5, 6):
                d = flames.around(dx, dy)
                if d > r:
                    continue
                if (dx % 2 == 0 and dy % 2 == 0) or d < 1:
                    t.put(x + o + dx, y + dy, G + z + (1 if d < r * 0.6 else 0), 3.9 - d * 0.08, "bone", 0)  # florets
                t.put(x + o + dx, y + dy, G + z - (0 if d < r * 0.6 else 1), 2.3, "moss", 0) if (
                    dx + dy
                ) % 2 == 0 or d < 1.5 else None
    return t


def nettle(seed=0):
    """One stalk like a tower: three storeys of toothed leaves in crossed pairs, near one size (a taper makes a fir of it), clear air
    between them, pale tassels under the crown. One sprout at its foot, nothing else, or the storeys tangle."""
    t = Tile(seed)
    cushion(t)
    for x, y, top, storeys in ((12, 12, 24, ((4, 10, 5), (12, 9, 5), (19, 8, 4))), (24, 23, 9, ((5, 6, 4),))):
        o = 0
        stem(t, [(x, y, 0), (x, y, top - 4), (x + o, y, top)], "moss", 0.8, 2.0, 2 if top > 12 else 1)
        for z, n, wide in storeys:
            for q in range(4):
                leafed(t, x, y, z, q * math.pi / 2, n - q % 2, wide, 1.6, 2.4, "acid", 0.9, 2.7, 0.6, 0.5, 0.15)
            if z > 8:  # tassels hang in the corner that faces the camera
                for dz in range(4):
                    t.put(x + 2, y + 2, G + z - dz, 3.0 - dz * 0.25, "marsh", 0)
                    t.put(x + 1, y + 2, G + z, 2.4, "marsh", 0)
        for q in range(4):
            leafed(t, x + o, y, top, q * math.pi / 2, 4, 3, 1.5, 0.5, "acid", 1.9, 3.2, 0)
    return t


def gillwort(seed=0):
    """A water fern: fronds that spring from one foot and arch over, combed like gills, pale at the tips, which hang and never
    touch the ground (a tip that stands on the ground is a leg)."""
    t = Tile(seed)
    cushion(t)
    for a, n, up in (
        (ACROSS - 1.9, 9, 13),
        (ACROSS + 2.35, 12, 11),
        (ACROSS + 0.75, 12, 10),
        (ACROSS + math.pi, 13, 7),
        (ACROSS, 13, 8),
        (ACROSS + 1.57, 9, 6),
    ):
        fern(t, 15, 15, a, n, up, up * 0.45, "teal", 0.8, 3.5, 4)
    return t


def shadewort(seed=0):
    """Heavy dark bells hung from stems bowed over like a crook: a pale lip, and a light like an ember that hangs out of the mouth
    (the camera looks down, so what is inside a bell is never seen). Broad moss leaves at the foot, so that the bells stand out."""
    t = Tile(seed)
    cushion(t)
    rosette(t, 14, 15, 11, 6, 3, 3, "moss", 0.6, 2.0)
    for pts, r in (
        (((14, 14, 0), (13, 13, 12), (14, 13, 17), (17, 14, 19), (20, 14, 19), (21, 14, 17)), 3.6),
        (((13, 16, 0), (12, 19, 11), (12, 22, 14), (11, 25, 13)), 2.8),
    ):
        stem(t, pts, "dusk", 0.8, 2.0, 1)
        x, y, z = pts[-1]
        hgt = int(r * 1.9)
        for dz in range(hgt + 2):
            clapper = dz >= hgt
            w = 0.9 if clapper else (1.4, r * 0.72, r * 0.8, r * 0.84, r * 0.9, r + 0.7)[min(5, int(dz * 6 / hgt))]
            for dx in range(-5, 6):
                for dy in range(-5, 6):
                    if flames.around(dx, dy) > w:
                        continue
                    lip = dz == hgt - 1
                    t.put(
                        x + dx,
                        y + dy,
                        G + z - 1 - dz,
                        3.6 if clapper or lip else 2.0 + dz * 0.12,
                        "gold" if clapper else "dusk",
                        0,
                        clapper,
                    )
    return t


def cap(seed=0, fam="plum", tone=2.4, tall=9, wide=5, mark="spots"):
    """A troop of toadstools as they grow: five of unequal size standing close and off the middle. The mark: pale warts, a glow
    that breathes with FRAME, or a cap that floats off its stem on a thread."""
    t = Tile(seed)
    cushion(t)
    g = (0, 0.2, 0.35, 0.2)[beat(4)] if mark == "glow" else 0
    for i, (cx, cy, k) in enumerate(((13, 14, 1.0), (21, 18, 0.7), (10, 22, 0.5), (19, 10, 0.4), (20, 25, 0.3))):
        toadstool(
            t,
            cx,
            cy,
            max(2, int(round(tall * k))),
            wide * k + 0.4,
            fam,
            tone - 0.3 + g,
            mark == "glow",
            mark != "float",
            (1 + beat(4, i * 4) // 2) if mark == "float" else 0,
        )
    return t


def swiftroot(seed=0):
    """Fronds still rolled up: springy stalks that rise from one foot and all lean one way, each ending in a wide curl, light at
    its heart."""
    t = Tile(seed)
    cushion(t)
    for i, (y, reach, top, r) in enumerate(((14, 3, 15, 4.6), (18, 7, 9, 3.8), (11, -4, 8, 3.4))):
        x = 13 + reach
        way = 1 if reach > 0 else -1
        pts = [(13, 15, 0), (13 + reach // 3, (15 + y) // 2, top * 0.4), (x, y, top)]
        cx = x + way * r
        for q in range(1, 23):
            a = math.pi - q / 22 * 1.45 * 2 * math.pi
            rr = r * (1 - q / 22 * 0.8)
            pts.append((cx + way * math.cos(a) * rr, y, top + math.sin(a) * rr))
        stem(t, [tuple(int(round(v)) for v in p) for p in pts], "pool", 1.3, 4.0, 1)
        stem(t, [(int(round(p[0])), int(round(p[1])) + 1, int(round(p[2]))) for p in pts[:4]], "pool", 1.5, 2.4, 1)
    return t


def leadroot(seed=0):
    """Broad grey leaves too heavy for the plant, a dark rib in each: they arch a little off a brass knob and lie on the ground."""
    t = Tile(seed)
    cushion(t)
    rosette(t, 15, 15, 14, 8, 3.5, 3.5, "slate", 0.8, 3.1, 1.0)
    dome(t, 15, 15, 0, 3.0, 8, 1.0, "gold", light=1.6)
    return t


def ball(seed=0, fam="gold"):
    """Puffballs as they crowd: lumps of unequal size pressed together; the biggest has burst open at its top and breathes out dust."""
    t = Tile(seed)
    cushion(t)
    for i, (cx, cy, r) in enumerate(((14, 14, 5.6), (22, 18, 3.8), (11, 22, 3.4), (19, 25, 2.2))):
        hgt = int(r * 1.25) + (1 if i == 0 and beat(4) == 2 else 0)
        hole = lambda x, y, z: (fam, 0.6) if i == 0 and z >= hgt - 1 and flames.around(x - cx, y - cy) < 2 else None
        dome(t, cx, cy, 0, r, hgt, 1.7, fam, light=1.5, cut=hole)
    if beat(4) == 3:
        for dx, dy, dz in ((0, 0, 2), (1, 0, 3), (0, 1, 4), (-1, 1, 3)):
            t.put(14 + dx, 14 + dy, G + 6 + dz, 3.7, fam, 0)
    return t


def pods(seed=0, fam="rust", tone=3.0, shape="round"):
    """What a herb has shed: four pods on short stems over a patch of moss, each a small cut box, light on top."""
    t = Tile(seed)
    cushion(t)
    for i, (cx, cy, hgt) in enumerate(((11, 12, 3), (19, 10, 5), (21, 20, 2), (12, 21, 4))):
        bob = beat(4, i * 4) == 0
        for z in range(hgt + bob):
            t.put(cx, cy, G + z, 1.5 + z * 0.1, "moss", 0.1)
        if shape == "tall":  # a seed head: slim and long, split at its top
            t.box(
                (cx - 1, cx + 1),
                (cy - 1, cy + 1),
                (hgt + bob, hgt + 4 + bob),
                lambda x, y, z: tone - 1.0 + (z - hgt) * 0.35,
                fam,
                cut=2,
                jitter=0.1,
            )
            t.cut(cx, cy, G + hgt + 4 + bob)
        elif shape == "flat":  # a bulb that sits low and wide
            t.box(
                (cx - 2, cx + 2),
                (cy - 2, cy + 2),
                (hgt + bob, hgt + 1 + bob),
                lambda x, y, z: tone - 0.7 + (z - hgt) * 0.6,
                fam,
                cut=2,
                jitter=0.1,
            )
            t.put(cx, cy, G + hgt + 2 + bob, tone + 0.3, fam, 0.05)
        elif shape == "cap":  # a button: a small cap over a neck
            t.box(
                (cx - 2, cx + 2), (cy - 2, cy + 2), (hgt + 1 + bob, hgt + 1 + bob), tone - 0.3, fam, cut=2, jitter=0.1
            )
            t.box((cx - 1, cx + 1), (cy - 1, cy + 1), (hgt + 2 + bob, hgt + 2 + bob), tone + 0.2, fam, jitter=0.1)
            t.put(cx, cy, G + hgt + bob, 3.0, "bone", 0.05)
        else:
            t.box(
                (cx - 1, cx + 1),
                (cy - 1, cy + 1),
                (hgt + bob, hgt + 2 + bob),
                lambda x, y, z: tone - 0.8 + (z - hgt) * 0.5,
                fam,
                cut=3,
                jitter=0.1,
            )
    return t


# How each plant lives, as a creature's pose table does: how far its crown swings across the view, how much later the crown moves
# than the foot, how much it swells and sinks (a part of its height). Each has its own temper, told by its name.
LIFE = {
    "shrub": (1.2, 0.8, 0.05),
    "fungus": (0.0, 0.0, 0.12),
    "bloodwort": (2.2, 1.0, 0.10),
    "gillwort": (1.0, 0.5, 0.16),
    "floatcap": (2.4, 1.2, 0.10),
    "puffball": (0.0, 0.0, 0.22),
    "hemlock": (3.2, 1.3, 0.0),
    "shadewort": (2.4, 0.9, 0.0),
    "glowcap": (0.8, 0.8, 0.12),
    "nettle": (2.6, 1.4, 0.0),
    "sleepcap": (0.8, 1.6, 0.2),
    "swiftroot": (3.6, 2.2, 0.0),
    "leadroot": (0.0, 0.0, 0.14),
}


def living(name, build):
    """Moves a plant as one body while the gust is on it: its layers slide across the view, the higher the later and the further, and it
    ducks a little. Between two gusts it stands still."""
    if name not in LIFE:
        return build
    swing, lag, breath = LIFE[name]

    def f(seed=0):
        t = build(seed)
        own = t.occ.copy()
        own[:, :, :G] = False
        hgt = int(np.argwhere(own)[:, 2].max()) - G + 1
        duck = 1 - breath * 0.7 * max(0.0, gust(0.5))
        occ, rgb, glow = own.copy(), t.rgb.copy(), t.glow.copy()
        t.occ &= ~own
        t.glow &= ~own
        tall = max(2, int(round(hgt * duck)))
        for z in range(min(tall, H - G)):
            src = min(hgt - 1, int(z * hgt / tall))
            s_ = 0.6 * swing * (z / hgt) ** 1.5 * gust(0.5 + lag * z / hgt)
            dx, dy = int(math.floor(s_ + 0.7)), -int(math.floor(s_ + 0.3))
            for x, y in np.argwhere(occ[:, :, G + src]):
                a, b = x + dx, y + dy
                if 0 <= a < N and 0 <= b < N:
                    t.occ[a, b, G + z] = True
                    t.rgb[a, b, G + z] = rgb[x, y, G + src]
                    t.glow[a, b, G + z] = glow[x, y, G + src]
        return t

    return f


def seated(build):
    """The grid's rule for every tile, as for the creatures: a part joins the rest face to face. A piece
    that only touches by an edge gets the one voxel that joins it (in its own colour, on the lower of the
    two places); a piece that touches nothing is dropped. What lies on the floor it will be laid on is joined
    by that. Gas is the one thing that may float: a tile names it by `t.floats = True`."""

    def f(seed=0):
        t = build(seed)
        if getattr(t, "floats", False):
            return t
        bare = ~t.occ[:, :, G - 1]
        t.occ[:, :, G - 1] = True
        for _ in range(4):
            parts = loose(t.occ)
            if not parts:
                break
            for c in parts:
                mine = set(c)
                done = False
                for x, y, z in sorted(c, key=lambda v: v[2]):
                    for a, b in ((0, 1), (0, 2), (1, 2)):
                        for da in (-1, 1):
                            for db in (-1, 1):
                                r = [x, y, z]
                                r[a] += da
                                r[b] += db
                                r = tuple(r)
                                if not all(0 <= r[i] < t.occ.shape[i] for i in range(3)) or not t.occ[r] or r in mine:
                                    continue
                                u = [x, y, z]
                                u[a] += da
                                v = [x, y, z]
                                v[b] += db
                                w = tuple(min((u, v), key=lambda k: k[2]))
                                t.occ[w] = True
                                t.rgb[w] = t.rgb[x, y, z]
                                done = True
                                break
                            if done:
                                break
                        if done:
                            break
                    if done:
                        break
                if not done:
                    for v in c:
                        t.occ[v] = False
        t.occ[:, :, G - 1] &= ~bare
        return t

    return f


# The plants by the names the game has for them: how each grows, the name of what it sheds, the family and the step of that.
HERBS = {
    "bloodwort": (bloodwort, "pods", "rust", 2.4),
    "gillwort": (gillwort, "gillpods", "pool", 3.4),
    "floatcap": (lambda s=0: cap(s, "plum", 2.6, 11, 4, "float"), "floatpods", "plum", 2.3),
    "puffball": (ball, "puffpods", "gold", 3.6),
    "hemlock": (hemlock, "hempods", "moss", 3.6),
    "shadewort": (shadewort, "shadepods", "dusk", 2.4),
    "glowcap": (lambda s=0: cap(s, "gold", 2.5, 7, 5, "glow"), "glowpods", "gold", 3.9),
    "nettle": (nettle, "nettlepods", "acid", 3.4),
    "sleepcap": (lambda s=0: cap(s, "plum", 3.3, 6, 6, "spots"), "sleeppods", "plum", 3.9),
    "swiftroot": (swiftroot, "swiftpods", "pool", 3.9),
    "leadroot": (leadroot, "leadpods", "slate", 3.2),
}


def shed(herb):
    """The pods of a herb take after the plant."""
    _, _, fam, tone = HERBS[herb]
    form = "cap" if "cap" in herb else "flat" if "root" in herb else "round" if herb == "puffball" else "tall"
    return lambda seed=0: pods(seed, fam, tone, form)


# Every tile but the walls, by the name the game has for it. ("low": cut low, for someone or something is there.)
TILES = {
    "floor": floor,
    "stairs": stairs,
    "water": water,
    "deep": lambda s=0: water(s, True),
    "chip": chip,
    "chasm": chasm,
    "cliff": cliff,
    "mist": mist,
    "bridge": bridge,
    "stones": stones,
    "puddle": puddle,
    "mud": mud,
    "clod": clod,
    "drop": drop,
    "glint": glint,
    "lily": lily,
    "sward": sward,
    "niche": niche,
    "doorway": doorway,
    "passage": doorway,
    "lowdoorway": lambda seed=0: doorway(seed, low=True),
    "lowpassage": lambda seed=0: doorway(seed, low=True),
    "barrel": barrel,
    "broken": lambda s=0: barrel(s, True),
    "lowbroken": lambda s=0: barrel(s, True, True),
    "flatbroken": staves,
    "chest": chest,
    "lockedChest": lambda s=0: chest(s, "lockedChest"),
    "openChest": lambda s=0: chest(s, "openChest"),
    "altar": altar,
    "statue": statue,
    "table": table,
    "chair": chair,
    "laid": laid,
    "lowchair": lambda s=0: chair(s, True),
    "asidechair": aside,
    "cage": cage,
    "lowcage": lambda s=0: cage(s, True),
    "barricade": barricade,
    "web": web,
    "vent": vent,
    "scorch": scorch,
    "cracked": cracked,
    "gold": gold,
    "bones": bones,
    "dripstone": lambda s=0: stone.dripstones(Tile(s), stone.GROWN[s]),
    "torchstone": lambda s=0: stone.dripstones(Tile(s), stone.FLAT),
    "boulder": lambda s=0: stone.boulders(Tile(s), stone.BOULDERS[s]),
    "rubble": rubble,
    "lowrubble": lambda s=0: rubble(3),
    "grass": grass,
    "lowgrass": lambda s=0: grass(s, True),
    "tallGrass": tallgrass,
    "trodden": lambda s=0: tallgrass(s, True),
    "flowers": flowers,
    "fungus": fungus,
    "shrub": shrub,
    "trap-fire": lambda s=0: trap(s, "rust", 2.4, "fire"),
    "trap-caustic": lambda s=0: trap(s, "acid", 2.7, "billow"),
    "trap-confusion": lambda s=0: trap(s, "plum", 2.7, "rings"),
    "trap-paralysis": lambda s=0: trap(s, "gold", 3.1, "sheets"),
    "trap-smoke": lambda s=0: trap(s, "slate", 1.2, "column"),
    "trap-spores": lambda s=0: trap(s, "plum", 3.5, "motes"),
    "trap-alarm": lambda s=0: trap(s, "gold", 2.6, "bell"),
    "trap-jaws": jaws,
    "jaws": lambda s=0: jaws(s, True),
    "trapdoor": trapdoor,
    **{herb: made[0] for herb, made in HERBS.items()},
    **{made[1]: shed(herb) for herb, made in HERBS.items()},
}
TILES = {name: seated(living(name, build)) for name, build in TILES.items()}
SLOW, DRIFT = 64, 32  # ticks: the round of drops that fall and of light on water, and of what flies about a torch
JOINED = {
    "table": 1,
    "chair": 1,
    "barrel": 1,
    "puddle": 1,
    "mud": 4,
    "stones": 2,
    "web": 1,
    "scorch": 2,
    "cracked": 2,
    "gold": 2,
}  # what goes on where more of it lies beside it, and how many there are of each form
SPREAD = ("puddle", "mud", "scorch", "cracked", "gold")  # and what of that has a ragged rim, as turf has
MANY = {
    "statue": 3 + len(CARVED),
    "fungus": 3,
    "bones": 3,
    "dripstone": len(stone.GROWN),
    "boulder": len(stone.BOULDERS),
    "rubble": 3,
    "laid": 3,
    "glint": 3,
    "lily": 3,
    "cliff": 4,
    "mist": 3,
    "mud": 4,
    "scorch": 2,
    "cracked": 2,
    "gold": 2,
}  # how many there are of the others, if they vary
