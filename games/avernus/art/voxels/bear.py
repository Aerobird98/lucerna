"""A cave bear in the 32-voxel cell, built as the true one was: a hump over the shoulders higher than the head, a back that falls off
to slim hips, a domed skull with a steep brow and a pale muzzle held low before it. One coat in many small steps, dark along the back
and pale at the tips of the hair. It walks on all fours, rears to strike and to roar, and sleeps curled up, its head on a paw.
"""

import math

from kit import ROUND, Body, colour, dull, h, standing, trim

DARK, LIGHT = 0.35, 1.3  # the coat along the back, and under the belly
LEG, FOOT, FACE = 0.5, 0.15, 0.95
NOSE, CLAW = ("plum", 0), ("bone", 3.6)
WIDE = (  # x: half as wide as it is there, and from where to where it is high
    (2, 3, 9, 13),
    (4, 5, 7, 16),
    (8, 5, 7, 17),
    (11, 5, 8, 18),
    (15, 7, 6, 23),
    (18, 7, 6, 23),
    (20, 6, 8, 21),
    (22, 4, 10, 19),
)


def coat(x, y, z, up, dim=0):
    """Dark along the back, lighter to the belly and toward the front, the tips of the hair pale on the back."""
    t = LIGHT - (LIGHT - DARK) * up**1.4 + 0.45 * min(1, max(0, (x - 3) / 20)) * up - dim
    return t + 0.9 if up > 0.8 and h(x, y, z + 50) > 0.22 else t


def head(b, hx, hz, gape=0, shut=False, dy=0):
    """hx, hz: the back and the foot of the skull. dy: how far it lies to the side."""
    at = lambda x, y, z, *tone: b.dot(x, y + dy, z, *tone)
    put = lambda x, y, z, c: b.put(x, y + dy, z, c)
    for x in range(6):  # the skull, its edges cut
        for z in range(9):
            wide = 5 - (3 if z == 8 else z in (7, 0)) - (x == 0 or (x == 5 and z >= 7))
            for y in range(16 - wide, 16 + wide):
                at(hx + x, y, hz + z, FACE + 0.3 * (1 - z / 8) + 0.08 * x - (0.35 if z >= 7 else 0))
    for x in range(4):  # a ruff behind the jaws
        for z in range(1, 6):
            for y in (10, 21):
                if (x in (0, 3)) + (z in (1, 5)) < 2:
                    at(hx + x, y, hz + z, FACE - 0.15)
    for x in range(6, 10):  # the muzzle
        for z in range(1 if gape else 0, 5):
            wide = 3 - (z == 4) - (x == 9 and z in (0, 4))
            for y in range(16 - wide, 16 + wide):
                at(hx + x, y, hz + z, 2.8 + 0.25 * (z < 2) - 0.2 * (z == 4), "sinter")
    for y in range(14, 18):
        for z in (3, 4):
            put(hx + 9, y, hz + z, colour(*NOSE))
    for y in (15, 16):
        put(hx + 10, y, hz + 3, colour(*NOSE))
    if gape:  # the lower jaw is down, red behind the teeth
        for x in range(4, 9):
            for y in range(14, 18):
                at(hx + x + 1, y, hz - gape, 2.3, "sinter")
                for z in range(-gape + 1, 1):
                    if x < 7 or z == -gape + 1:
                        put(hx + x, y, hz + z, colour("blood", 1.4 if z == -gape + 1 else 0.5))
        for y in (14, 17):
            put(hx + 9, y, hz - gape + 1, colour("bone", 4))
            put(hx + 9, y, hz, colour("bone", 4))
    else:
        for y in (13, 18):  # the corner of the mouth
            at(hx + 8, y, hz + 1, 0.5)
    for y in (12, 19):  # the eyes, under the brow
        at(hx + 5, y, hz + 5, 0.2) if shut else put(hx + 5, y, hz + 5, colour("gold", 3.8))
        at(hx + 5, y, hz + 6, FACE - 0.7)
    for ear in ((13, 12, 11, 10), (18, 19, 20, 21)):  # round, clear of the skull
        for k, y in enumerate(ear):
            for z in range(4):
                if (k in (0, 3)) + (z in (0, 3)) < 2:
                    at(hx, y, hz + 6 + z, FACE - 0.35)
                    inner = k in (1, 2) and z in (1, 2)
                    at(hx + 1, y, hz + 6 + z, *((2.3, "clay") if inner else (FACE - 0.35,)))


def rod(b, points, size, tone):
    """A limb through points in space, with a square brush."""
    for p, q in zip(points, points[1:]):
        steps = int(2 * max(abs(u - v) for u, v in zip(p, q))) + 1
        for i in range(steps + 1):
            x, y, z = (round(u + (v - u) * i / steps) for u, v in zip(p, q))
            for dx in range(size[0]):
                for dy in range(size[1]):
                    for dz in range(size[2]):
                        b.dot(x + dx, y + dy, z + dz, tone(x + dx, y + dy, z + dz))


def paw(b, x, ys, z, long=5):
    """Flat on the ground, the claws before it."""
    for y in ys:
        for k in range(long):
            b.dot(x + k, y, z, FOOT)
            if k < long - 1:
                b.dot(x + k, y, z + 1, FOOT + 0.25)
    for y in ys[::2]:
        b.put(x + long, y, z, colour(*CLAW))


def fours(lift, pitch, nod, gapes, *feet):
    """On all fours. nod: how far its head is down. feet: where each is, (dx, up): the near fore one, the far one, the near hind one, the
    far one."""
    b = Body("gold")
    rise = lambda x: lift + round((x - 6) * pitch)
    for (xa, *one), (xb, *other) in zip(WIDE, WIDE[1:]):  # the trunk, a slice at each x: flat sides, its long edges cut
        for x in range(xa, xb + 1):
            half, low, high = (round(u + (v - u) * (x - xa) / (xb - xa)) for u, v in zip(one, other))
            for z in range(low, high + 1):
                wide = half - {high: 3, high - 1: 1, low: 1}.get(z, 0)
                for y in range(16 - wide, 16 + wide):
                    b.dot(x, y, z + rise(x), coat(x, y, z, (z - low) / (high - low)))
    for near, (fore, hind) in ((True, feet[::2]), (False, feet[1::2])):
        dim = 0 if near else 0.35
        tone = lambda x, y, z: LEG - dim + 0.09 * z
        ys = list(range(19, 23) if near else range(9, 13))
        x = 16 if near else 18
        rod(b, ((x - 1, ys[0], 8 + rise(x)), (x + fore[0], ys[0], 1 + fore[1])), (4, 4, 2), tone)
        paw(b, x + fore[0], ys, fore[1])
        ys = [y - 1 if near else y + 1 for y in ys]
        for tx in range(3, 10):  # the thigh
            for z in range(4, 12):
                if (tx in (3, 9)) + (z in (4, 11)) < 2:
                    for y in ys:
                        b.dot(tx, y, z + rise(5), LEG + 0.3 - dim + 0.06 * z)
        x = 4 if near else 3
        rod(b, ((5, ys[0], 6 + rise(5)), (x + hind[0], ys[0], 1 + hind[1])), (4, 4, 2), tone)
        paw(b, x + hind[0], ys, hind[1])
    for z in range(10, 13):  # the stub of a tail
        for y in (15, 16):
            b.dot(1, y, z + rise(1), DARK + 0.2)
    head(b, 21, 9 + rise(21) - nod, 2 if gapes else 0)
    return trim(b)


def reared(lean, nod, gape, arms):
    """Up on its hind legs, with the arms so high and the jaws so far apart."""
    b = Body("gold")
    for near, x in ((True, 8), (False, 9)):
        ys = list(range(18, 22) if near else range(10, 14))
        dim = 0 if near else 0.3
        rod(b, ((x, ys[0], 8), (x + 1, ys[0], 1)), (5, 4, 2), lambda x, y, z: LEG - dim + 0.05 * z)
        paw(b, x, ys, 0, 7)
    for z in range(6, 24):  # the trunk, a slice at each height
        t = (z - 6) / 17
        cx = 10.5 + (1.5 + lean) * t
        deep = 4.5 + 1.2 * math.sin(math.pi * min(1, t * 1.15)) - (t > 0.9)
        wide = 5 + 2.2 * t - 2 * (t > 0.94)
        for x in range(round(cx - deep), round(cx + deep) + 1):
            for y in range(round(15.5 - wide), round(15.5 + wide) + 1):
                if abs((x - cx) / deep) ** 4 + abs((y - 15.5) / wide) ** 4 <= 1.25:
                    front = (x - cx + deep) / (2 * deep)
                    b.dot(x, y, z, DARK + (LIGHT - DARK) * front + (0.2 if t < 0.6 and front > 0.7 else 0))
    for near, way in ((True, 1), (False, -1)):  # the arms out and up, the claws spread and bent forward
        y0, dim = (20, 0) if near else (9, 0.3)
        up = 17 + arms
        rod(
            b,
            ((10, y0, 17), (12 + lean, y0 + 5 * way, 18), (14 + lean, y0 + 6 * way, up)),
            (4, 3, 4),
            lambda x, y, z: LEG + 0.5 - dim + 0.02 * z,
        )
        ys = [y0 + 6 * way + k for k in range(-1, 4)]
        for y in ys:
            for x in range(6):
                for z in range(1, 6):
                    if (x in (0, 5)) + (z in (1, 5)) + (y in (ys[0], ys[-1])) < 2:
                        b.dot(13 + lean + x, y, up + z, FOOT + 0.4)
        for y in ys[::2]:
            z = up + (3 if y in (ys[0], ys[-1]) else 4)
            b.dot(18 + lean, y, z + 1, FOOT + 0.4)
            b.put(19 + lean, y, z, colour("bone", 3.8))
            b.put(19 + lean, y, z + 1, colour("bone", 3.4))
    head(b, 10 + lean, 21 - nod, gape)
    return trim(b)


def asleep(breath):
    """Curled up: a rump, the hump, a thigh and a shoulder, dark where one lies against another, and the head on a paw. It is a step darker, as
    all who sleep."""
    b = Body("gold")
    lumps = (  # the middle x, y, half as long, as wide, and how high
        (9.0, 13.0, 8.5, 9.5, 11.5 + breath),
        (17.5, 12.0, 8.0, 8.5, 13.5 + breath),
        (8.0, 20.5, 6.5, 5.5, 7.5),
        (19.0, 18.5, 5.5, 5.0, 8.5),
    )
    for x in range(32):
        for y in range(32):
            tops = []
            for mx, my, long, wide, high in lumps:
                far = abs((x - mx) / long) ** 2.5 + abs((y - my) / wide) ** 2.5
                if far < 1:
                    tops.append((high * (1 - far) ** 0.42, high))
            if not tops:
                continue
            tops.sort(reverse=True)
            top, high = tops[0]
            creased = len(tops) > 1 and top - tops[1][0] < 1.2
            for z in range(int(top) + 1):
                pale = z == int(top) and h(x, y, 50) > 0.24
                b.dot(
                    x,
                    y,
                    z,
                    LIGHT
                    - 0.15
                    - (LIGHT - DARK) * (z / high) ** 1.2
                    - (0.45 if creased and z >= int(top) - 1 else 0)
                    + 0.02 * x
                    + 0.8 * pale,
                )
    paw(b, 20, list(range(24, 28)), 1, 8)
    head(b, 18, 3, shut=True, dy=7)
    b.rgb[b.occ] = dull(b.rgb[b.occ].astype(float))
    return trim(b)


def bear(pose):
    """A pose is which of these it is, and what that takes: on all fours or reared or asleep."""
    figure, *how = pose
    return figure(*how)


STILL = ((0, 0), (0, 0), (0, 0), (0, 0))
IDLE = [  # it breathes, and swings its head over the ground
    (fours, *how)
    for how in standing(
        ((0, 0, 0, False, *STILL), (0, 0, 1, False, *STILL), (1, 0, 1, False, *STILL), (1, 0, 0, False, *STILL))
    )
]


def paces(at):
    """Where a foot is at a sixth of the walk: four on the ground, going back under the body, two in the air."""
    return ((3, 0), (1, 0), (-1, 0), (-3, 0), (-1, 3), (2, 2))[at % 6]


WALK = [  # the two feet of a side go one shortly after the other
    (
        fours,
        (0, 1, 1)[t % 3],
        (0.03, 0, -0.03)[t % 3],
        (1, 0, 2)[t % 3],
        False,
        paces(t + 4),
        paces(t + 1),
        paces(t),
        paces(t + 3),
    )
    for t in range(6)
]
RISING = (fours, 2, 0.3, -2, True, (4, 9), (3, 5), (1, 0), (0, 0))
STRIKE = (
    RISING,
    (reared, 0, -1, 3, 6),
    (fours, 0, -0.12, 3, True, (8, 2), (6, 0), (-2, 0), (-1, 0)),  # it comes down with all its weight
    (fours, 0, -0.08, 2, False, (5, 0), (4, 0), (-1, 0), (-1, 0)),
    (fours, 0, 0, 1, False, *STILL),
)
ROAR = (
    RISING,
    (reared, 0, 0, 2, 3),
    (reared, 0, -1, 3, 5),
    (reared, 1, 0, 4, 6),
    (reared, 0, -1, 4, 5),
    (reared, 1, 0, 3, 6),
    (reared, 0, 0, 2, 3),
    (fours, 1, 0.12, 0, False, (3, 4), (2, 0), (0, 0), (0, 0)),
)
ASLEEP = [(asleep, 5 <= t < 9) for t in range(ROUND)]
