"""The knocker of the caves, a white spirit of the rock with long pointed ears. It is seen only as it leans out of a wall, whose face is at
FACE: what is behind that no one sees. One hand holds on to the rock, the other knocks on it with a crooked finger."""

from kit import Body, colour, trim

SKIN, INSIDE, NAIL = "slab", "wine", "slate"
FACE = 18


def head(b, x0, y0, z0, ears, shut):
    """A skull that narrows to the chin, a brow over two eyes like embers, a long nose that hangs, and the ears."""
    for x in range(8):
        for z in range(8):
            half = (2, 3, 3, 4, 4, 4, 3, 2)[z]
            low, high = ((3, 7), (1, 7), (1, 7), (0, 7), (0, 7), (0, 7), (1, 6), (2, 5))[z]
            if not low <= x <= high:
                continue
            for y in range(-half, half):
                if y in (-half, half - 1) and x in (low, high) and z > 0:
                    continue
                t = 2.75 + 0.13 * x + 0.05 * z
                if x == high and z == 1:  # the mouth
                    t = 0.8
                if x == high and z == 5 and y in (-4, -3, -2, 1, 2, 3):  # the brow
                    t = 1.3
                if x == high and z == 4 and y in (-3, 2):
                    if not shut:
                        b.put(x0 + x, y0 + y, z0 + z, colour("rust", 4.0))
                        continue
                    t = 1.6
                if x == high and z == 4 and y in (-4, -2, 1, 3):
                    t = 2.1
                b.dot(x0 + x, y0 + y, z0 + z, t)
    for i, z in enumerate((4, 3, 3, 2)):  # the nose
        for y in (-1, 0) if i < 3 else (-1,):
            for zz in range(z - (i < 2), z + (i < 3)):
                b.dot(x0 + 8 + max(0, i - 1), y0 + y, z0 + zz, 3.2 + 0.15 * i)
    for side, up in zip((1, -1), ears):
        base, dim = y0 + (4 if side > 0 else -5), 0.35 if side < 0 else 0
        for k, (low, high, back) in enumerate(EAR):
            low, high = round(low + up * k), round(high + up * k)
            for z in range(low, high + 1):
                b.dot(x0 + 2 - back, base + side * k, z0 + z, 2.5 - dim - 0.06 * k)
                if k < len(EAR) - 2:
                    b.dot(x0 + 3 - back, base + side * k, z0 + z, (3.3 if z == high else 1.35 if z > low else 2.4) - dim)


# An ear from its root to its tip: from how high to how high it is there, and how far back.
EAR = ((2, 5, 0), (1, 6, 0), (1, 6, 0), (1, 6, 1), (2, 6, 1), (3, 6, 1), (4, 6, 2), (5, 6, 2), (6, 6, 3))


def hand(b, at, fingers, dim):
    """A palm, and each finger as a way from it."""
    x, y, z = at
    for dx in (0, 1):
        for dy in (0, 1):
            for dz in (0, 1):
                b.dot(x + dx, y + dy, z - 1 + dz, 3.2 - dim)
    for way in fingers:
        way = [(x + p[0], y + p[1], z + p[2]) for p in way]
        b.line(way, 3.3 - dim)
        b.dot(*way[-1], 1.0, NAIL)


def knocker(pose):
    """How far out it is, its head (to its side, up), how far up the ears stand (near, far), what the near hand does, whether its eyes are shut."""
    out, (aside, up), ears, does, shut = pose
    b = Body(SKIN, 0.16)
    for x in range(9, 20 + out):  # the trunk: thin, out of the rock and up
        k = (x - 9) / (10 + out)
        low, half = round(6 + 2 * k), 3 if k < 0.6 else 4
        for z in range(low, low + 6):
            for y in range(16 - half, 16 + half):
                rim = y in (16 - half, 15 + half)
                if z in (low, low + 5) and rim:
                    continue
                t = 2.5 + 0.18 * (z - low)
                if z == low + 5 and y in (15, 16) and x % 2:
                    t = 2.0  # the knots of its spine
                if rim and x % 2 == 0:
                    t -= 0.95  # its ribs
                b.dot(x, y, z, t)
    head(b, 18 + out, 16 + aside, 9 + up, ears, shut)
    for (at, fingers), shoulder, (x, y, z), dim in ((NEAR[does], 19, (22, 22, 5), 0), (HOLD, 12, (20, 8, 5), 0.45)):
        for low in (0, 1):
            b.line(((17 + out, shoulder, 12 - low), (x, y, z - low), (*at[:2], at[2] - low)), 3 - dim)
        hand(b, at, fingers, dim)
    return trim(b)


# Where a hand is, and its fingers. The far one is flat on the rock, spread like a spider's legs. The near one is there at rest, and it is
# drawn back and knocks with a crooked finger.
HOLD = (FACE + 1, 7, 6), (
    ((0, -1, 1), (1, -2, 2), (-1, -3, 3), (-1, -5, 4)),
    ((0, -1, 0), (1, -1, 0), (1, -3, 0), (0, -3, 0), (-1, -6, 0)),
    ((0, 0, -1), (1, -1, -2), (-1, -3, -4)),
)
BENT = ((0, 1, -1), (0, 3, -1), (-1, 3, -2)), ((1, 0, -1), (1, 1, -1), (0, 1, -3))
NEAR = dict(
    rests=((22, 27, 11), (((0, 1, 1), (-1, 3, 3), (-3, 3, 5)), ((0, 2, 0), (1, 3, 1), (-3, 3, 1)), ((0, 1, -1), (-1, 3, -3), (-3, 3, -4)))),
    draws=((23, 24, 10), (((0, 1, 1), (1, 2, 2), (4, 6, 2), (3, 7, 2), (1, 7, 2)), *BENT)),
    knocks=((22, 24, 10), (((0, 1, 1), (1, 2, 2), (1, 6, 2), (-1, 7, 2), (-4, 7, 1)), *BENT)),
)


def looks(out=1, aside=0, near=0.95, far=0.7):
    return out, (aside, 0), (near, far), "rests", False


# It looks about, and an ear turns after a sound.
IDLE = (
    [looks()] * 4
    + [looks(aside=-1), looks(aside=-1, near=1.15), looks(aside=-1)]
    + [looks()] * 2
    + [looks(0)] * 2
    + [looks(0, 1), looks(0, 1, far=1.0), looks(0, 1)]
    + [looks(0)] * 2
)
# Three knocks, and it listens, its eyes shut.
DRAWN, HITS = (0, (0, 0), (1.15, 0.7), "draws", False), (0, (1, 0), (0.95, 0.8), "knocks", False)
KNOCK = [DRAWN] + [HITS] * 2 + ([DRAWN] * 3 + [HITS] * 2) * 2 + [(0, (1, -1), (1.15, 0.6), "rests", True)] * 11
