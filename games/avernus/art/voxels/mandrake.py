"""The mandrake of the ruins: a gnarled root, broad above and thin below, that lives in a cracked flowerpot and hops about in it, holding
on to the rim. Asleep it is a plant in a pot, and nothing else of it is seen but its fingers."""

import math

from kit import ROUND, Body, colour, h, standing, trim

HALF = (3, 3, 4, 4, 4, 5, 5)  # how wide the pot is, up to its rim
CX = 13  # where its middle is
TONE = 0.1  # the bark
# The root from the rim up: how far each slice is ahead, how far it goes back and ahead, and how wide it is to a side.
SLICES = ((0, 2, 2, 2), (-1, 2, 3, 2), (-1, 2, 4, 2), (0, 2, 4, 3), (0, 3, 4, 3), (1, 3, 4, 3), (1, 3, 3, 3), (1, 2, 2, 2), (1, 1, 1, 1))
# Its leaves, awake and asleep: the way each goes, how long it is, how high it rises, how low its tip hangs, and how light it is.
LEAVES = ((180, 9, 4, 3, 0.0), (152, 9, 3, 4, 0.4), (212, 9, 3, 4, -0.3), (100, 6, 3, 4, 0.1), (265, 6, 3, 4, 0.2))
ROSETTE = (
    (10, 7, 3, 0, 0.3),
    (65, 8, 3, 1, 0.0),
    (120, 8, 3, 0, 0.4),
    (180, 8, 3, 0, -0.2),
    (240, 8, 3, 0, 0.2),
    (300, 8, 3, 1, -0.2),
    (90, 3, 3, -4, 0.3),
)


def pot(b, lift, tilt, roll):
    rim = len(HALF) - 1
    for z, half in enumerate(HALF):
        dx, dy = round(tilt * z / rim), round(roll * z / rim)
        cut = 2 if half > 3 else 1
        for x in range(-half, half):
            for y in range(-half, half):
                u, v = max(-x - 1, x) + 1, max(-y - 1, y) + 1
                if u + v > 2 * half - cut:  # an octagon
                    continue
                edge = u + v == 2 * half - cut or half in (u, v)
                at = (CX + x + dx, 16 + y + dy, z + lift)
                if not edge and 0 < z < rim:  # the earth in it
                    b.dot(*at, 0.4 + 0.4 * (z == rim - 1), "umber")
                if not edge or (z == rim and (x, y) in ((3, 3), (3, 2), (2, 3))):  # a piece has gone from the rim
                    continue
                tone = 1.45 + 0.12 * z + 0.035 * (x + y) + {rim: 0.8, rim - 1: 0.3, rim - 2: -0.5}.get(z, 0)
                crack = y == half - 1 and (x, z) in ((1, 4), (1, 3), (0, 2), (0, 1))
                b.dot(*at, tone - 1.0 if crack else tone, "terra")


def wrinkled(y, z, t):
    """How light the root is at a place: rings run about it, broken here and there."""
    return TONE + t - (0.9 if (z + (y > 0)) % 3 == 0 and h(int(y) // 2, int(z), 7) > -0.25 else 0)


def leaf(b, x, y, z, way, long, up, down, tone, blow):
    """A leaf from the crown: it rises, bends over and hangs, broad in its middle, light along its rib and at its tip."""
    a = math.radians(way)
    ax, ay = math.cos(a), math.sin(a)
    last = None
    for i in range(4 * long + 1):
        t = i / (4 * long)
        px = round(x + ax * long * t + blow[0] * t * t * 1.5)
        py = round(y + ay * long * t)
        pz = round(z + 4 * up * t * (1 - t) - (down - blow[1]) * t * t)
        rib = tone + 2.0 + 1.4 * t
        if last and (px, py) != last[:2] and pz != last[2]:  # joined face to face
            b.dot(px, py, last[2], rib, "leaf")
        if last and px != last[0] and py != last[1]:
            b.dot(px, last[1], last[2], rib, "leaf")
        last = (px, py, pz)
        b.dot(*last, rib, "leaf")
        for k in (-1, 1) if 0.3 < t < 0.8 else ():
            b.dot(px - ay * k, py + ax * k, pz - 1, tone + 1.0 + 1.4 * t, "leaf")
            b.dot(px, py, pz - 1, tone + 0.6 + 1.0 * t, "leaf")


def arm(b, start, side, hand):
    """A side root: thin, its elbow out and up, three long fingers over the rim."""
    (sx, y, sz), (hx, hy, hz) = start, hand
    near, far = y + side * 3 - (side > 0), y + side * 7 - (side > 0)
    for d in (0, 1):
        b.line(((sx, near, sz - d), (sx - 2, far, sz + 2 - d), (hx, hy, hz + 2 - d)), TONE + 2.2 - 0.8 * d)
    for f in (-1, 0, 1):
        b.dot(hx + f, hy, hz + 1, TONE + 1.6)
        for k in range(2 + (f == 0)):
            b.dot(hx + 2 * f, hy, hz - k, TONE + 1.2 - 0.3 * k)
        b.dot(hx + 2 * f, hy, hz + 1, TONE + 1.5)


def root(b, mid, side, base, top, lean, gape):
    """The root itself, grown into a face, from `base` up; the rim of its pot is at `top`. Gives where its crown is."""
    for z in range(top - 1, base):  # what comes out of the pot as it stretches
        for x in range(-2, 2):
            for y in range(-2, 2):
                b.dot(mid + x, side + y, z, wrinkled(y, z - base, 1.6))
    at = lambda i: mid + round(SLICES[i][0] + lean * i / 5)
    front = lambda i: at(i) + SLICES[i][2] - 1
    for i, (_, back, ahead, half) in enumerate(SLICES):
        for x in range(-back, ahead) if base + i >= top - 1 else ():
            for y in range(-half, half):
                if half == 1 or x not in (-back, ahead - 1) or y not in (-half, half - 1):  # its edges cut
                    tone = 1.7 + 0.14 * x + 0.12 * i + 0.5 * (i > 5 or x == ahead - 1)
                    b.dot(at(i) + x, side + y, base + i, wrinkled(y, i, tone))
    dark = colour("umber", 0)
    for y in range(-2, 2):  # the brow, flush with the face, or it would hide the eyes
        b.dot(front(5), side + y, base + 6, 0.9)
        b.dot(front(5), side + y, base + 5, TONE + 1.7)
        for z in range(2 - gape, 3):  # the mouth, crooked
            for x in (0, -1) if gape else (0,):
                b.put(front(3) + x, side + y, base + z + (not gape and y > 0), dark)
    for y in (-2, 1):  # the eyes, a hollow beside each
        b.put(front(5), side + y, base + 5, colour("acid", 3.5))
        b.put(front(5) - 1, side + y + (1 if y > 0 else -1), base + 5, dark)
    for i, (x, z) in enumerate(((1, 5), (1, 4), (2, 4), (2, 3), (3, 3))):  # a nose like a side root
        for y in (-1, 0) if i < 3 else (-1,):
            b.dot(front(4) + x, side + y, base + z, TONE + 2.9 - 0.2 * i)
    for y, long in ((-2, 2), (0, 5), (1, 3)):  # a beard of rootlets
        for k in range(long):
            b.dot(front(2) + 1 - (k > 1), side + y, base + 1 - gape - k, TONE + 2.2 - 0.4 * k)
    for x, y, z, dx, dy, dz in ((0, 2, 5, -1, 1, 1), (2, -3, 4, 0, -1, 1), (-3, 0, 3, -1, 0, 0)):  # stumps of side roots
        for k in range(3):
            b.dot(at(4) + x + dx * (k > 0), side + y + dy * k, base + z + dz * (k > 1), TONE + 1.6 + 0.5 * k)
    for s in (-1, 1):
        arm(b, (at(2) - 1, side, base + 3), s, (mid + 2, side + s * 5 - (s > 0), top))
    return at(8), side, base + 8


def mandrake(pose):
    """How high the pot is, how far its rim is ahead of its foot and to its side, how far the root stands out of it (`None` when it is
    asleep, down in the earth), how far it bends ahead, how wide its mouth is, and how its leaves blow, (ahead, up)."""
    lift, tilt, roll, rise, lean, gape, blow = pose
    b = Body("bark", 0.2)
    pot(b, lift, tilt, roll)
    top, mid, side = len(HALF) - 1 + lift, CX + tilt - 1, 16 + roll
    if rise is None:
        crown = mid, side, top
        for s in (-1, 1):  # its fingers over the rim
            for x in (0, 2, 4):
                for k in range(2):
                    b.dot(CX + x, 16 + s * 5 - (s > 0), top - k, TONE + 1.8 - 0.4 * k)
    else:
        crown = root(b, mid, side, top + rise, top, lean, gape)
    x, y, z = crown
    for one in ROSETTE if rise is None else LEAVES:
        leaf(b, x, y - 0.5, z, *one, blow)
    return trim(b)


IDLE = standing(((0, 0, 0, 0, 0, 0, (0, 0)), (0, 0, 0, 0, 1, 0, (0, 0)), (0, 0, 0, 1, 1, 0, (0, 1)), (0, 0, 0, 1, 0, 0, (0, 0))))
HOP = (  # pressed down, up with its leaves behind it, and down again: two hops to a round
    (0, 0, 0, -2, 0, 0, (1, -2)),
    (3, 2, 1, 0, 2, 0, (-3, 1)),
    (5, 0, 0, 1, 1, 0, (-1, 2)),
    (0, 0, 0, -2, 0, 0, (1, -2)),
    (3, 2, -1, 0, 2, 0, (-3, 1)),
    (5, 0, 0, 1, 1, 0, (-1, 2)),
)
SCREAM = (  # it draws breath, stretches out of its pot and shakes
    (0, 0, 0, -2, 1, 0, (1, -1)),
    (0, 0, 0, 2, -1, 2, (-1, 1)),
    (0, 0, 0, 3, -2, 3, (-1, 3)),
    (0, 0, 0, 3, -2, 4, (0, 2)),
    (0, 0, 0, 3, -2, 3, (-1, 3)),
    (0, 0, 0, 1, 0, 1, (0, 0)),
)
ASLEEP = [(0, 0, 0, None, 0, 0, (0, 5 <= t < 9)) for t in range(ROUND)]
