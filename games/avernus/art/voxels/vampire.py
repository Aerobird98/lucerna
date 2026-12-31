"""The vampire that keeps the end of a crypt: tall and thin, a dead man's face between the points of a high collar, in a black cloak whose
lining is like fresh blood. At rest the cloak is shut about it like a pillar, and trails behind it as it glides; as it strikes it throws
it open like the wings of a bat."""

import math

from beast import ember, inside, tube
from kit import ROUND, Body, colour, trim

CLOAK, LINING, SKIN, HAIR = "soot", "blood", "grave", "soot"


def head(b, hx, hy, hz, gape=0):
    """hx: the back of the skull, hz: the chin. A long pale face, hair combed back from a peak on the brow, pointed ears, two fangs."""
    at = lambda x, y, z, t, fam=SKIN: b.dot(hx + x, hy + y, hz + z, t, fam)
    put = lambda x, y, z, *c: b.put(hx + x, hy + y, hz + z, colour(*c))
    for z in range(9):
        for x in range(6):
            if (z == 8 and x in (0, 5)) or (x == 5 and z == 0 and gape):
                continue
            wide = 3 - (z <= 1 and x > 3) - (x == 0) - (z == 7) - 2 * (z == 8)
            for y in range(-wide, wide):
                if z >= 7 or (z == 6 and (x < 5 or y in (-3, -1, 0, 2))) or (x < 2 and z > 1) or (x == 2 and z > 3):
                    at(x, y, z, 0.35 + 0.12 * x + 0.5 * (z >= 7 and y in (-2, 1)), HAIR)
                else:
                    at(x, y, z, 3.35 + 0.1 * z - 0.7 * (x == 4 and z == 2) - 0.25 * (x < 5))
    for y, side in ((2, 1), (-3, -1)):
        ember(b, hx + 5, hy + y - side, hz + 4, colour(LINING, 3.1))  # the eyes, each under a brow that falls to the nose
        put(5, y, 4, SKIN, 1.7)
        put(5, y, 5, HAIR, 0.2)
        put(5, y - side, 5, HAIR, 0.2)
        for x, z in ((2, 3), (2, 4), (1, 5), (1, 6)):  # the ears
            at(x, y + side, z, 3.0)
    for y in (-1, 0):  # the nose
        at(6, y, 3, 3.7)
    for y in (-2, -1, 0, 1):  # the mouth
        for z in range(1 - gape, 2) if gape else (1,):
            put(5, y, z, LINING, 0.8)
    for y in (-2, 1):  # the fangs
        put(5, y, 1 if gape else 0, "bone", 4)
        if gape:
            put(5, y, 0, "bone", 3.6)
    if gape:
        for y in (-2, -1, 0, 1):
            for x in (3, 4, 5):
                at(x, y, -gape, 3.3)
        for y in (-1, 0):
            put(5, y, 0, LINING, 1.6)


def collar(b, hx, hy, hz, wide=0.0):
    """It stands behind the head to the height of the eyes and runs out in two points; red within."""
    for a in range(-150, 151, 3):  # 0 is behind, and what is over it the near side
        for z in range(-3, 6):
            if z > (5 - abs(a) / 30 * 1.6 if a > 0 else 7 - abs(a) / 30 * 0.9):
                continue
            out = 0.28 * max(0, z)
            for k, (fam, t) in enumerate(((LINING, 2.2 + 0.1 * z), (CLOAK, 0.7 + 0.08 * z))):
                x = hx + 2.5 - math.cos(math.radians(a)) * (3.6 + k * 0.9 + out)
                if x < hx + 4.2:
                    b.put(x, hy - 0.5 + math.sin(math.radians(a)) * (4.2 + k * 0.9 + out + wide), hz + z, colour(fam, t))


def suit(b, lean):
    """What is under the cloak: a black coat, a white breast, a red stone at the neck, thin legs."""
    for z in range(22):
        shift = round(lean * z / 22)
        for x in range(12, 19):
            for y in range(12, 20):
                off = abs(y - 15.5)
                if off > (4 if z > 9 else 3) - (x in (12, 18)) or (z < 9 and (off < 1 or x in (12, 18))):
                    continue
                if x == 18 and off < 1 and z > 11:
                    b.dot(x + shift, y, z, 3.4, "hoar")
                else:
                    b.dot(x + shift, y, z, 0.75 + 0.1 * (x - 12) / 6 + 0.25 * (x == 18 and off < 3 and z > 11))
    for y in (15, 16):
        ember(b, 19 + round(lean), y, 20, colour(LINING, 3))


def hand(b, x, y, z, claws):
    """Pale and thin, with long nails that point the ways of `claws`."""
    for dx in (0, 1):
        for dy in (0, 1):
            for dz in (0, 1):
                b.dot(x + dx, y + dy, z + dz, 3.0, SKIN)
    for way in claws:
        for k in (1, 2):
            b.put(*(at + d * k + (d > 0) for at, d in zip((x, y, z), way)), colour("bone", 3.0 + 0.4 * k))


def shut(sway, lift, lean):
    """The cloak shut about it. sway: how far its hem trails; lift: how high its head is; lean: how far the shoulders are before the
    feet."""
    b = Body(CLOAK, 0.16)
    suit(b, lean)
    for z in range(23):
        f = z / 22
        narrows = max(0, f - 0.88) * 8  # at the neck
        rx = 4.2 + 2.6 * (1 - f) ** 2.4 - 1.4 * narrows
        ry = 6.4 + 1.6 * (1 - f) ** 2.4 - 1.3 * math.sin(f * math.pi) - 2.0 * narrows
        gap = 3.4 - 2.4 * math.sin(min(1, (22 - z) / 9) * math.pi / 2) if z > 12 else 1.0 + 0.09 * (12 - z)
        cx = 15 + 0.6 * (1 - f) - sway * (1 - f) ** 1.5 + round(lean * f)
        for a in range(360):
            c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
            fold = math.cos(math.radians(a) * 10 + z * 0.05 + 0.5 * sway)
            for k in (0, 1, 1.8):
                x, y = cx + c * (rx + 0.5 * fold * (1 - f) - k), 15.5 + s * (ry + 0.5 * fold * (1 - f) - k)
                off = abs(y - 15.5) if c > 0 else 99
                if off < gap:
                    continue
                if k == 1.8 or (off < gap + 1.1 and z < 22):  # the lining, and its edge that shows in front
                    b.dot(x, y, z, 2.0 + 0.5 * f + 0.2 * (s < 0), LINING)
                else:
                    b.dot(x, y, z, 0.75 + 0.42 * fold * (1 - 0.6 * f) + 0.2 * c + 0.25 * f)
    collar(b, 12 + lean, 16, 23 + lift)
    head(b, 12 + lean, 16, 23 + lift)
    hand(b, 19 + round(lean * 0.7), 18, 15 + lift, ((0, -1, 0), (0, -1, 1)))
    return trim(b)


def spread(gape, up, wide, lean):
    """The cloak in its hands, thrown open: its red side to whom it is at. gape: how wide its mouth is; up: how high its hands are; wide:
    how far it is open, from 0 to 1."""
    b = Body(CLOAK, 0.16)
    reach, top = 0.42 + 0.58 * wide, 28 + up - round(6 * (1 - wide))
    shape = ((0, 22), (6, min(22.5, top)), (13.5, top), (15.8, min(23, top - 2)), (13, 17), (15, 10), (10.5, 8), (10.5, 1), (6.5, 3), (4, 0), (0, 0))
    shape = [(d * reach, z) for d, z in shape]
    for side in (1, -1):
        for d in range(17):
            for z in range(31):
                if not inside(d + 0.01, z + 0.01, shape):
                    continue
                x = 11.5 + 0.026 * d * d + lean * z / 22 * 0.8 + 3 * (1 - wide) * d / 10
                fold = math.cos(d * 1.25 + z * 0.08)
                rim = not inside(d + 1.2, z - 0.8, shape) or not inside(d + 0.01, z - 1.01, shape)
                y = 16 + d if side > 0 else 15 - d
                for k in (0, 1):
                    b.dot(x + k, y, z, 0.7 + 0.35 * fold)
                b.dot(x + 2, y, z, 2.0 + 0.45 * fold + 0.02 * z - 0.3 * rim, LINING)
    suit(b, lean)
    for side in (1, -1):  # the arms, along the upper edge
        y = 16 if side > 0 else 15
        elbow = (15.5 + lean, y + side * (3 + 5 * reach), 20 + (top - 25.5) * 0.9 if top > 25 else 20, 1.3)
        path = ((14 + lean, y + side * 3, 20, 1.6), elbow, (18.5 + lean, y + side * 12.5 * reach, top - 1.5, 1.1))
        tube(b, path, lambda x, y, z, t, up, side: 1.0 + 0.2 * up)
        hand(b, 19 + lean, round(y + side * 13 * reach) - (side < 0), top - 1, ((1, 0, 0), (1, side, 0), (1, 0, 1)))
    collar(b, 12 + lean, 16, 23, 0.6)
    head(b, 13 + lean, 16, 23, gape)
    return trim(b)


def vampire(pose):
    """`shut` or `spread`, and what that is told."""
    how, *told = pose
    return how(*told)


IDLE = [((shut, 0, 0, 0), (shut, 0.4, 0, 0), (shut, 0.8, 1, 0), (shut, 0.4, 1, 0))[t // 4] for t in range(ROUND)]
GLIDE = ((shut, 1.6, 0, 2), (shut, 2.4, 0, 2), (shut, 3.0, 1, 3), (shut, 2.6, 1, 3), (shut, 2.0, 0, 2), (shut, 1.4, 0, 2))
OPEN = ((shut, -0.6, 0, 0), (spread, 0, 0, 0.35, 1), (spread, 1, 0, 1.0, 2), (spread, 1, -2, 0.7, 2), (shut, 1.0, 0, 1))
# It puts out a lamp: the cloak opens like a night that falls, and it is silent.
GLOOM = ((shut, -0.6, 0, 0), (spread, 0, 0, 0.35, 0), (spread, 0, 0, 0.8, 0), (spread, 0, 1, 1.0, 0), (spread, 0, 0, 0.8, 0), (spread, 0, 0, 0.35, 0))
