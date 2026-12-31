"""What every model is made with: the families of colours, one value of chance a voxel, and a body to build in.

A family is five colours from dark to light that turn in hue: the dark is cool, the light is warm. A colour is a family
and a step from 0 to 4, in quarters."""

import functools
import math

import numpy as np

N = 32  # a cell is so many voxels wide, deep and high
ROUND = 16  # ticks after which everything is as it was
FAMILIES = {
    "bone": ("3b2f3a", "6e5a5c", "a38f7f", "d4c4a4", "f4ecd0"),
    "moss": ("1f2d33", "2f5148", "4f7d52", "8fb061", "d3d98a"),
    "rust": ("3a1f2e", "7a3038", "b8523a", "e58a4a", "f7c873"),
    "dusk": ("1c1b33", "33365e", "4f5f96", "7d98c4", "b9d4e4"),
    "plum": ("2a1a33", "56306a", "8a4c9a", "c07cc0", "eab8dc"),
    "slate": ("1d1c2b", "3a3d52", "5f6b78", "93a39a", "d0d8b8"),
    "marsh": ("1b2630", "2c4a44", "55713f", "9c9a4c", "e0d28c"),
    "gold": ("2e1f2b", "6b4636", "b07a3c", "dfb45a", "f6e3a0"),
    "blood": ("240f20", "57152c", "96222f", "cf4a3e", "f0957a"),
    "acid": ("1c2b2a", "2f5a3a", "5f9a3a", "b4d44a", "f0f39a"),
    "stone": ("171c22", "3a4146", "6e7570", "a3a590", "d6d2b0"),  # what is turned to stone
    "teal": ("17283a", "1d5560", "2f9690", "74d2b4", "d2f5d6"),  # what glows cold
    "loam": ("343039", "635a53", "968a72", "cac195", "eee9c5"),  # a floor's stone, toward the ochre
    "clay": ("3b2939", "72525c", "a97e78", "d8b59e", "f5e4cd"),  # and toward the rose
    "hoar": ("4c414d", "8c7c80", "bfb0a2", "e2d7c0", "faf4e2"),  # the pale coat of an old gnoll
    "crypt": ("1f1b32", "383f60", "5a7487", "92aea5", "d6e2c2"),  # a wall: violet at its foot, sea grey at its top
    "pool": ("14202e", "1f4660", "2f7896", "6fb3c2", "c8e6e0"),  # water
    "tomb": ("1b1a2f", "39395a", "636585", "9a9bab", "d6d5cb"),  # the wall of a crypt: violet
    "cave": ("231c26", "4b3a36", "79604a", "ab8e64", "ddc897"),  # the rock of a cave: brown
    "sinter": ("241d27", "54423b", "8e7459", "c6ab80", "f1e4c1"),  # and what water has laid down in it: paler
    "slab": ("2a303f", "4c5a6d", "788b99", "afbcb9", "e0e4d4"),  # a crypt's floor, toward the grey
    "grave": ("2d2c43", "555671", "838599", "b6b5b8", "e5e0d2"),  # and toward the plum
    "silt": ("302b2e", "5b4d43", "8c775d", "bfa781", "e8d8ae"),  # a cave's floor, toward the earth
    "chalk": ("292d30", "4e564c", "7e856f", "b0b392", "e2e1bf"),  # and toward the green
    "sand": ("33333a", "615c4e", "968e6d", "cbc393", "eee9c6"),  # a ruin's floor, toward the sand
    "lichen": ("2b3236", "50584a", "82865f", "b9b886", "e6e3b8"),  # and toward the green
    "umber": ("2e2128", "5a3b33", "8f6243", "c4955f", "ecd6a6"),  # a coat: a warm brown
    "soot": ("1b1a24", "34343f", "57595f", "8c8e88", "cfcfbe"),  # near black
    "dun": ("3a2a2c", "705643", "a98a5c", "d9bd82", "f4e6bd"),  # a dry yellow
    "ash": ("26262f", "4a4c55", "777b7c", "a9aca0", "dddccb"),  # grey
}


def mixed(one, other, share):
    """A family between two others, by how much it has of the second."""
    mix = lambda a, b: "".join(
        "%02x" % round(int(a[j : j + 2], 16) * (1 - share) + int(b[j : j + 2], 16) * share) for j in (0, 2, 4)
    )
    return tuple(map(mix, FAMILIES[one], FAMILIES[other]))


# What runs over many tiles: a floor is laid of six hues from the ochre to the rose, a meadow of three from a cool green to a warm.
FLOORS = {"halls": ("loam", "clay"), "crypt": ("slab", "grave"), "cave": ("silt", "chalk"), "ruin": ("sand", "lichen")}
PAVING = {style: {"%s%d" % (style, i): mixed(*two, i / 5) for i in range(6)} for style, two in FLOORS.items()}
FAMILIES["old"] = mixed("crypt", "loam", 0.55)  # the wall of a ruin
FAMILIES["drift"] = mixed("gold", "stone", 0.5)  # wood that has stood in the weather
FAMILIES |= {"mire": mixed("umber", "marsh", 0.3), "murk": mixed("pool", "umber", 0.4)}  # mud, and the water that stands in it
FAMILIES["baked"] = mixed("mire", "silt", 0.6)  # and what is left of it when that is gone
FAMILIES |= {"olive": mixed("moss", "gold", 0.45), "mould": mixed("moss", "slate", 0.6)}  # the hides of goblins
FAMILIES |= {"wine": mixed("plum", "rust", 0.5), "lead": mixed("plum", "slate", 0.5)}  # and the wings of bats
FAMILIES["tawny"] = mixed("rust", "dun", 0.67)  # the coat of a lynx
FAMILIES |= {"terra": mixed("rust", "umber", 0.3), "bark": mixed("umber", "slate", 0.3)}  # a flowerpot, and the root in it
FAMILIES["leaf"] = mixed("moss", "teal", 0.12)
FAMILIES |= {"dead": mixed("mould", "hoar", 0.22), "pale": mixed("slab", "clay", 0.4)}  # flesh long dead, and what never saw the light
FAMILIES["squall"] = mixed("teal", "tomb", 0.45)  # a storm cloud
TURF = {"turf0": mixed("moss", "teal", 0.14), "turf1": FAMILIES["moss"], "turf2": mixed("moss", "marsh", 0.45)}
for hues in (*PAVING.values(), TURF):
    FAMILIES |= hues
PAVING, TURF = {style: list(hues) for style, hues in PAVING.items()}, list(TURF)


COAT = {}  # What the creature being made wears in another coat: families in the place of its own, and that of its "patches".


def colour(fam, t):
    return shown(COAT.get(fam, fam), round(min(4, max(0, t)) * 4))


def patched(fam, x, y, z):
    """The family of a hide at a place of the body: in a patched coat, here and there, that of the patches."""
    wave = math.sin(x * 0.62 + 0.4) + math.sin(y * 0.7 + x * 0.3 + 0.5) + math.sin(z * 0.6 - x * 0.35 + 1.2)
    return COAT["patches"] if "patches" in COAT and wave > 0.7 else fam


@functools.lru_cache(None)
def shown(fam, quarters):
    a = [tuple(int(c[i : i + 2], 16) for i in (0, 2, 4)) for c in FAMILIES[fam]]
    i = min(3, quarters // 4)
    f = quarters / 4 - i
    return tuple(int(round(a[i][k] * (1 - f) + a[i + 1][k] * f)) for k in range(3))


def whisper(fam, t, x, y, z):
    """The colour of a surface: beside its neighbours each two by two voxels are a shade lighter or darker, by half a step of a
    family's quarters. It is felt as stuff, not seen as a grain: in Fugl six neighbours in ten differ by so little."""
    return eighth(fam, round(min(4, max(0, t + 0.36 * h(x // 2, y // 2, z // 2 + 91))) * 8))


@functools.lru_cache(None)
def eighth(fam, eighths):
    a = [tuple(int(c[i : i + 2], 16) for i in (0, 2, 4)) for c in FAMILIES[fam]]
    i = min(3, eighths // 8)
    f = eighths / 8 - i
    return tuple(int(round(a[i][k] * (1 - f) + a[i + 1][k] * f)) for k in range(3))


def dull(rgb):
    """The colours of one asleep, a step darker."""
    return rgb * 0.62 + (4, 5, 12)


def h(x, y, z):
    """Chance that is always the same at one place: -0.5 to 0.5."""
    v = (int(x) * 73856093) ^ (int(y) * 19349663) ^ (int(z) * 83492791)
    v = ((v ^ (v >> 13)) * 1274126177) & 0xFFFFFFFF
    return ((v ^ (v >> 16)) & 0xFF) / 255.0 - 0.5


class Body:
    """A 32 cell to build in. `fam` is the creature's own family."""

    def __init__(self, fam, jitter=0.3):
        self.fam = fam
        self.jitter = jitter
        self.rgb = np.zeros((N, N, N, 3), dtype=np.uint8)
        self.occ = np.zeros((N, N, N), dtype=bool)

    def put(self, x, y, z, c):
        x, y, z = int(round(x)), int(round(y)), int(round(z))
        if 0 <= x < N and 0 <= y < N and 0 <= z < N:
            self.occ[x, y, z] = True
            self.rgb[x, y, z] = c

    def skin(self, x, y, z, t, fam=None):
        return colour(fam or self.fam, t + h(int(x), int(y), int(z)) * self.jitter)

    def dot(self, x, y, z, t, fam=None):
        self.put(x, y, z, self.skin(x, y, z, t, fam))

    def box(self, xs, ys, zs, tone, cut=2, fam=None):
        """A box with its edges cut: a voxel on `cut` or more outer faces is left out.
        `tone` is a step or a function of (x, y, z)."""
        for x in range(xs[0], xs[1] + 1):
            for y in range(ys[0], ys[1] + 1):
                for z in range(zs[0], zs[1] + 1):
                    edge = (x in xs) + (y in ys) + (z in zs)
                    if cut and edge >= cut and (xs[1] - xs[0] > 1 and ys[1] - ys[0] > 1):
                        continue
                    self.dot(x, y, z, tone(x, y, z) if callable(tone) else tone, fam)

    def slab(self, x, half, low, high, tone, top=(1,), fam=None):
        """A slice across the body at x, so far to both sides of its middle: flat, with its long edges cut, above by `top` a row from
        the highest down, and below by one. `tone` is a step or a function of (x, y, z, how far up it is)."""
        for z in range(low, high + 1):
            wide = half - (top[high - z] if high - z < len(top) else z == low)
            for y in range(N // 2 - wide, N // 2 + wide):
                self.dot(x, y, z, tone(x, y, z, (z - low) / max(1, high - low)) if callable(tone) else tone, fam)

    def line(self, points, tone, fam=None):
        """A limb a voxel thick through (x, y, z) points. Where it slants it goes along one axis at a time, so that it holds together."""
        for p, q in zip(points, points[1:]):
            steps = int(2 * max(abs(u - v) for u, v in zip(p, q))) + 1
            last = [math.floor(u + 0.5) for u in p]
            for i in range(steps + 1):
                for axis in range(3):
                    last[axis] = math.floor(p[axis] + (q[axis] - p[axis]) * i / steps + 0.5)
                    self.dot(*last, tone, fam)

    def limb(self, points, ys, tone, thick=2, fam=None):
        """A limb through (x, z) points, `thick` along x, on the rows `ys`; no diagonal steps."""
        for (xa, za), (xb, zb) in zip(points, points[1:]):
            steps = int(2 * max(abs(xb - xa), abs(zb - za))) + 1
            for i in range(steps + 1):
                t = i / steps
                x = xa + (xb - xa) * t
                z = za + (zb - za) * t
                for dx in range(thick):
                    for y in ys:
                        self.dot(x + dx, y, z, tone(x, y, z) if callable(tone) else tone, fam)


def loose(occ):
    """The pieces of a tile that are not joined face to face to its biggest piece, as lists of voxels."""
    seen = np.zeros(occ.shape, bool)
    out = []
    for p in map(tuple, np.argwhere(occ)):
        if seen[p]:
            continue
        st = [p]
        seen[p] = True
        c = []
        while st:
            q = st.pop()
            c.append(q)
            for a in range(3):
                for d in (-1, 1):
                    r = list(q)
                    r[a] += d
                    r = tuple(r)
                    if 0 <= r[a] < occ.shape[a] and occ[r] and not seen[r]:
                        seen[r] = True
                        st.append(r)
        out.append(c)
    out.sort(key=len)
    return out[:-1]


def trim(body):
    """Drops what is not joined to the biggest piece: a rag or a crumb that hangs from nothing."""
    for part in loose(body.occ):
        for voxel in part:
            body.occ[voxel] = False
    return body


def solid(occ, rgb):
    """A body of what is already built."""
    body = Body("slate")
    body.occ, body.rgb = occ, rgb
    return body


def slept(body):
    """A body in the colours of one asleep."""
    body.rgb[body.occ] = dull(body.rgb[body.occ].astype(float))
    return body


def standing(poses):
    """The poses a figure stands in, tick by tick for a ROUND, told by a few of them. They do not change all at once: each number
    goes over to its next a little after the one told before it, and as a pose is told from the trunk outward, what hangs and what is
    held comes late. A number that climbs evenly is a wave, and runs on from tick to tick."""
    many, each = len(poses[0]), ROUND / len(poses)

    def at(i, t):
        told = [pose[i] for pose in poses]
        if told[1] and told == [told[1] * k for k in range(len(poses))]:
            return told[1] * t / each
        return told[math.floor(t / each - i / many) % len(poses)]

    return [tuple(at(i, t) for i in range(many)) for t in range(ROUND)]
