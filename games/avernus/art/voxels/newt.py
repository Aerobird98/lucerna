"""The blind newt of the cave lakes: as thin as an eel, in a long bend on four small legs, as pale as what never saw the light. It has a long
blunt snout, where its eyes would be only a shade under the skin, and behind its cheeks three red gills on each side, thin stalks with
threads, which stand up when it hears something."""

import math

from beast import tube
from kit import Body, colour, trim

SKIN, GILL = "pale", "blood"
NECK = 12.5  # how far to its near side the neck is as it goes


def hide(x, y, z, t, up, side):
    """Pale, paler below; a groove between every two ribs, as its skin is thin."""
    rib = -0.4 if 0.4 < t < 0.85 and abs(side) > 0.5 and up < 0.7 and int(t * 40) % 2 else 0
    return 2.7 - 0.45 * max(0, up) * (t < 0.9) + 0.3 * max(0, -up) + 0.3 * t + rib


def lying(side, up, far):
    """The line of its body at rest, from the tip of the tail to the neck: once round, the tail beside it."""
    return (
        (25.5, 30.4 - far, 1.4, (1, 0.6, 1)),
        (22, 29.4 - far * 0.7, 1.8, (1.2, 0.6, 1.6)),
        (18, 27.6 - far * 0.3, 2.3, (1.4, 0.7, 2.3)),
        (13.5, 26.6, 2.5, (1.5, 0.9, 2.5)),
        (9, 25.4, 2.4, (1.7, 1.2, 2.4)),
        (6, 22, 2.3, 1.7),
        (4.6, 18, 2.6, 1.9),
        (5.4, 14, 3, 2.1),
        (8.6, 11.2 - far * 0.5, 3.2, 2.2),
        (12.6, 11 - far, 3.4, 2.3),
        (16, 12.8 - far * 0.3 + side * 0.4, 4 + up * 0.35, 2.1),
    )


def going(turn, side, up):
    """The line of its body as it goes, from the tip of the tail to the neck, as long in every pose: back from the neck, round to the near
    side with the tail, and a wave that runs back along it. The tail is as high as a ribbon set on edge."""
    x, y, way, many = 18.0, NECK + side * 0.4, [], 18
    for i in range(many + 1):
        s = i / many
        thin = 1.8 - (s - 0.55)
        fat = (2.2, 2.2 - abs(s - 0.3), 2.3 - 0.8 * abs(s - 0.3)) if s < 0.55 else (thin, thin, 2.1 - 1.3 * (s - 0.55))
        way.append((x, y, 2.3 + 1.8 * max(0, 1 - s * 1.6) + up * 0.3 * max(0, 0.4 - s), fat))
        turned = math.radians(112 * s**1.7 + 30 * (0.45 + 0.55 * s) * math.sin(2 * math.pi * (turn + 0.75 * s)))
        x, y = x - math.cos(turned) * 29 / many, y + math.sin(turned) * 29 / many
    return way[::-1]


def newt(pose):
    """(how far forward, to its side and up its head is), how far the mouth is open, how far forward each foot is and how far up (near fore,
    far fore, near hind, far hind), the line of its body: a turn of its going from 0 to 1, or how far round it lies; how far up the gills stand"""
    (out, side, up), gape, feet, line, flare = pose
    b = Body(SKIN, 0.12)
    goes = isinstance(line, tuple)
    fx, fy, fz = 19 + out, (NECK if goes else 15) + side, 6 + up
    path = going(line[0], side, up) if goes else lying(side, up, line)
    path = (*path, (fx - 0.5, fy, fz, 1.8))
    if goes:
        fore, hind = path[-4], path[-10]
        limb(b, (hind[0], hind[1] + 1.2, 2.6), 1, feet[2], 0, 1)
        limb(b, (hind[0], hind[1] - 1.2, 2.6), -1, feet[3], 0.5, 1)
        tube(b, path, hide)
        limb(b, (fore[0], fore[1] + 1.4, 3.2 + up * 0.2), 1, feet[0], 0, 0)
        limb(b, (fore[0], fore[1] - 1.4, 3.2 + up * 0.2), -1, feet[1], 0.5, 0)
    else:
        limb(b, (6.5, 20, 2), 1, feet[2], 0, 1)
        limb(b, (6.5, 15.5, 2), -1, feet[3], 0.5, 1)
        tube(b, path, hide)
        limb(b, (14.5, 13.4 - line * 0.4 + side * 0.4, 3 + up * 0.25), 1, feet[0], 0, 0)
        limb(b, (14.5, 10 - line * 0.4 + side * 0.4, 3 + up * 0.25), -1, feet[1], 0.5, 0)
    hx, hy, hz = round(fx), round(fy), round(fz)
    gills(b, hx, hy, hz, flare)
    head(b, hx, hy, hz, gape)
    return trim(b)


def limb(b, at, s, step, dim, hind):
    """A small thin leg: out from its side, an elbow, and down to three long toes."""
    step, high = step if isinstance(step, tuple) else (step, 0)
    x, y, z = at
    way = [(x, y, z), (x + step * 0.4 - hind, y + 2.4 * s, z + 0.4 + high * 0.5), (x + step, y + 4 * s, high)]
    b.line(way, 2.2 - dim)
    b.line([(p[0] + 1, p[1], p[2]) for p in way], 2.4 - dim)
    fx, fy = round(x + step), round(y + 4 * s)
    for dx, dy, long in ((1, 0, 3), (0, s, 2), (1, s, 1)):
        for k in range(1, long + 1):
            b.dot(fx + dx * k, fy + dy * k if dx == 0 else fy + dy, high, 2.3 + 0.35 * k - dim)


def head(b, hx, hy, hz, gape):
    """Long and flat, broad at the jaws and blunt before; a dark thin line of a mouth along it, and no eye."""
    end = hx + 10

    def tone(x, y, z, t, up, side):
        k = x - hx
        t = 2.75 + 0.03 * k + 0.25 * (up > 0.5)
        if k in (4, 5) and z == hz + 1 and abs(side) > 0.45:
            return 1.9
        if not gape and z == hz - 1 and k > 1 and (abs(side) > 0.6 or x >= end - 1):
            return 0.7
        return t

    lift = 0.6 if gape else 0
    neck, jaws = (hx, hy, hz, (1.4, 2.2, 1.8)), (hx + 3, hy, hz + lift / 2, (1.6, 3.2, 1.9))
    tube(b, (neck, jaws, (hx + 6, hy, hz + lift, (1.6, 2.9, 1.6)), (end - 1, hy, hz + lift, (1.2, 2.3, 1.3))), tone)
    if gape:
        for k in range(3, 10):
            half = (3, 3, 3, 3, 2, 2, 2)[k - 3]
            low = hz - 1 - round(gape * (k - 2) / 7)
            for y in range(-half, half + 1):
                rim = abs(y) == half or k == 9
                b.put(hx + k, hy + y, low - 1, b.skin(hx + k, hy + y, low, 2.9))
                if not rim:
                    b.put(hx + k, hy + y, low, colour(GILL, 1.8))
                    b.put(hx + k, hy + y, hz, colour(GILL, 0.9))
                if k == 3:
                    for w in range(low, hz):
                        b.put(hx + k, hy + y, w, colour(GILL, 0.6))


# The gills of a side, each as the way of its stalk: how far back, out and up it goes a step.
STALKS = ((-0.35, 0.45, 1.0), (-0.75, 0.9, 0.55), (-0.8, 1.0, 0.0))


def gills(b, hx, hy, hz, flare):
    """`flare`: how far up they stand."""
    for s in (1, -1):
        dim = 0 if s > 0 else 0.3
        for k, (back, out, up) in enumerate(STALKS):
            x, y, z = hx + 1 - k * 0.6, hy + s * 2.2, hz + 0.8 - 0.7 * k
            long = 5 if k < 2 else 4
            up = up * (0.55 + 0.25 * flare) + 0.12 * flare
            last = None
            for i in range(long + 1):
                p = (x + back * i, y + s * out * i, z + up * i)
                if last:
                    b.line([last, p], 1.3 + 0.35 * i - dim, GILL)
                last = p
                if i > 1:  # the threads on it
                    b.dot(p[0] - 1, p[1], p[2], 2.2 + 0.3 * i - dim, GILL)


STILL, SNAP = ((0, 0, 0), 0, (1, 1, 0, 0), 0, 1), ((2, 0, 2), 3, (-2, -1, -1, 0), 1, 2)


def rests(k):
    """It lies, and its gills go up and down as it breathes; now and then the head turns a little and the tip of its tail stirs."""
    side, up, tail = ((0, 0, 0), (0, 0, 0), (0, 1, 0), (1, 1, 0.6), (1, 1, 1), (1, 0, 1), (0, 0, 0.6), (0, 0, 0))[k]
    return (0, side, up), 0, (1, 1, 0, 0), tail, 1 + 0.5 * math.sin(2 * math.pi * k / 8)


def listens(side, tail, flare):
    """Its head is up, turned to a side, and so are its gills."""
    return (0, side, 5), 0, (0, 1, 0, 0), tail, flare


IDLE = [rests(k) for k in range(8)]
LISTENS = [listens(2, 0.5, 2.2)] * 5 + [listens(1, 0.5, 2)] * 3 + [listens(-1, 0, 2.2)] * 5 + [listens(1, 0, 1.9)] * 3
STRIKE = [
    ((-2, 0, 3), 1, (1, 2, 0, 0), 0, 1.6),
    ((0, 0, 3), 3, (0, 0, -1, 0), 0.5, 2),
    SNAP,
    ((1, 0, 1), 1, (-1, 0, -1, 0), 0.6, 1.6),
    ((0, 0, 0), 0, (0, 1, 0, 0), 0, 1.2),
]
# A round of its walk: the feet across from each other go together, and the one that goes forward is in the air.
STEP = ((-2, 0), (-1, 1), (1, 2), (2, 0), (1, 0), (-1, 0))


def goes(k):
    one, other = STEP[k], STEP[(k + 3) % 6]
    way = round(1.2 * math.sin(2 * math.pi * (k / 6 + 0.1)))
    return (0, way, -1 if k % 3 else 0), 0, (one, other, other, one), (k / 6,), 0.6 + 0.4 * (k % 3 == 0)


WALK = [goes(k) for k in range(6)]
