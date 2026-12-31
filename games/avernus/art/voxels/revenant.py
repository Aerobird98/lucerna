"""One of the dead who go about in a crypt, as high as the hero: in a long burial shirt, brown with earth at its torn hem, with long
parted hair over a narrow green-grey face. It stands bowed with its thin arms down, and in its sockets are two cold lights. As it
walks one leg steps and the other is dragged after it."""

import math

from beast import ember, foot, leg, tube
from kit import Body, colour, h, standing, trim

LINEN, SKIN, HAIR, EYE = "hoar", "dead", "soot", "slab"
LOCK = 9  # how far its hair falls below its chin
SIDES, NAPE = (0.35, 1.05, 0.6, 0.3, 1.2, 0.5, 0.9), (0.4, 0.9, 0.35, 1.1, 0.5, 0.95, 0.4, 0.8)  # a tone for each strand


def cloth(a, z, dim=0.0):
    """Old linen: folds run down it, and earth is on its hem. a: which way it faces, in degrees."""
    fold = int((a + 6 * h(int(a) // 24, 2, 9)) // 24) % 3
    return 2.55 - dim - (0.0, 0.35, 0.9)[fold] - max(0, 7 - z) * 0.2, LINEN


def face(b, hx, hy, hz, gape):
    """hx: the back of the skull, hz: the chin."""
    dark = colour(HAIR, 0.0)
    for z in range(7):
        wide = 3 - (z <= 1)
        for x in range(6):
            for y in range(-wide, wide):
                b.dot(hx + x, hy + y, hz + z, 2.35 + 0.1 * z - 0.4 * (z <= 1))
    for y in (-2, 1):  # the sockets, a light in each
        b.put(hx + 5, hy + y, hz + 4, dark)
        ember(b, hx + 5, hy + y, hz + 3, colour(EYE, 3.7))
    for y in (-1, 0):  # the mouth is a slit, and opens long
        b.put(hx + 5, hy + y, hz + 1, colour(HAIR, 0.2))
        for z in range(1 - gape, 1):
            b.put(hx + 5, hy + y, hz + z, dark), b.put(hx + 4, hy + y, hz + z, dark)
    if gape:
        for y in (-2, -1, 0, 1):
            for x in (3, 4, 5):
                b.dot(hx + x, hy + y, hz - gape, 2.0)
        for y in (-2, 1):
            for z in range(1 - gape, 1):
                b.dot(hx + 5, hy + y, hz + z, 2.0), b.dot(hx + 4, hy + y, hz + z, 1.8)


def hair(b, hx, hy, hz, sway, behind):
    """Parted on the crown, and down both sides and the back in strands of unequal length, each of one tone from the parting to its end.
    behind(z): how far back it falls there, over the shirt."""
    side = lambda x: SIDES[x + 1]
    for x in range(-1, 6):
        for y in range(-4, 4):
            if x in (-1, 5) and y in (-4, 3) or x == 5 and y in (-1, 0):
                continue  # the brow shows where it is parted
            b.dot(hx + x, hy + y, hz + 7, side(x) + 0.4, HAIR)
            if -1 < x < 5 and -4 < y < 3:
                b.dot(hx + x, hy + y, hz + 8, 0.15 if y == -1 else side(x) + 0.7, HAIR)
    for x in range(-1, 6):
        for y in (-4, 3):
            for i in range(LOCK + 6 - int(4 * (h(x, y, 4) + 0.5)) - 3 * (x in (2, 3))):
                b.dot(hx + x - sway * max(0, i - 7) / 9, hy + y, hz + 6 - i, side(x) - 0.02 * i, HAIR)
    for y in range(-4, 4):
        last = hx - 1
        for i in range(LOCK + 6 - int(5 * (h(y, 3, 8) + 0.5))):
            x = min(last, max(last - 1, round(min(hx - 1, behind(hz + 6 - i) - sway * max(0, i - 7) / 9))))
            for at in range(x, hx + 1 if i < 7 else last + 1):
                b.dot(at, hy + y, hz + 6 - i, NAPE[y + 4] - 0.02 * i, HAIR)
            last = x
    for y, end in ((-3, 6), (2, 7)):  # and one down each cheek
        for i in range(end):
            b.dot(hx + 5, hy + y, hz + 6 - i, side(5), HAIR)


def hand(b, x, y, z, down, dim):
    """Long fingers, that hang or reach out."""
    x, y, z = round(x), round(y), round(z)
    for dx in (0, 1):
        for dy in (0, 1):
            b.dot(x + dx, y + dy, z, 1.9 - dim)
    for dx, dy, long in ((1, 1, 3), (1, 0, 3), (0, 1, 2)):
        for i in range(1, long + 1):
            b.dot(*((x + dx, y + dy, z - i) if down else (x + dx + i, y + dy, z - (i == 3))), 1.9 + 0.3 * i - dim)


def deep(z):
    """How deep the shirt is at a height: narrow at the waist, wider to the shoulders and the hem."""
    return 2.0 + 0.9 * max(0, 1 - z / 13) + 0.7 * max(0, (z - 13) / 7)


def shirt(b, at, lift, near, far, sway):
    """From the shoulders down to its torn hem. near, far: how far ahead each foot is, over which it falls."""
    trails = lambda z: sway * max(0, 1 - z / 14) ** 1.4
    for z in (z / 2 for z in range(4, 42)):
        half = 2.6 + 1.6 * max(0, 1 - z / 13) + 1.6 * max(0, (z - 13) / 7) - 0.8 * (z > 19.4)
        for a in range(0, 360, 3):
            c, s = (math.copysign(abs(v) ** 0.75, v) for v in (math.cos(math.radians(a)), math.sin(math.radians(a))))
            if z < 2 + 3.6 * (h(a // 22, 4, 6) + 0.5) - 1.0 * (c < -0.4):
                continue
            step = (near if s > 0 else far) * 0.62 * max(0, c) * max(0, 1 - z / 12)
            back = trails(z) * (1 + 0.8 * max(0, -c)) * 2
            for d in (0, 1):
                b.dot(at(15, z) + c * (deep(z) - d) + step - back, 15.5 + s * (half - d), z + lift, *cloth(a, z))


def arm(b, x, z, side, ahead, up, out, sway, dim):
    """From the shoulder: a sleeve in rags to the elbow, then bare. ahead, up, out: where the hand is."""
    y = 19.0 if side > 0 else 12.0
    ex, ey, ez = x + 0.5 + ahead * 0.45, y + side * (0.8 + out * 0.5), z - 5.5 + up * 0.5
    wx, wy, wz = x + 1.1 + ahead, y + side * (0.8 + out) - 0.5, z - 10 + up
    sleeve = lambda x, y, z, t, up, across: cloth(90 * side + 20 * x, 14, dim)
    tube(b, ((x, y, z, (1.7, 1.4, 1.5)), (ex, ey, ez, (1.4, 1.2, 1.3))), sleeve)
    leg(b, ((ex - 0.5, ey - 0.5, ez), (wx, wy, wz)), (2, 2, 1), lambda x, y, z: 1.7 - dim)
    for i in range(5):  # the end of the sleeve
        b.dot(ex - 1 - sway * i / 5, ey, ez - 1 - i, *cloth(0, 12, 0.5 + dim))
        if i < 3:
            b.dot(ex - sway * i / 5, ey, ez - 1 - i, *cloth(0, 12, 0.3 + dim))
    hand(b, wx, wy, wz - 1, up < 6, dim)


def revenant(pose):
    """How far it leans and how high it is; its head, how far ahead, how high and how wide its mouth is; each hand, the near one first,
    how far ahead, how high and how far out; each foot, how far ahead and how high; and how far its shirt trails."""
    lean, lift, out, up, gape, *hands, near, near_up, far, far_up, sway = pose
    b = Body(SKIN, 0.2)
    at = lambda x, z: x + lean * (z - 8) / 14
    for y, dx, high, dim in ((13, far, far_up, 0.5), (17, near, near_up, 0.0)):
        leg(b, ((14.5, y, 8 + lift), (14.5 + dx, y, 1 + high)), (2, 2, 1), lambda x, y, z: 1.6 - dim)
        foot(b, 14 + dx, range(y, y + 2), high, 3, 1.8 - dim, claw=(SKIN, 2.5), every=1)
    shirt(b, at, lift, near, far, sway)
    arm(b, at(15.2, 19), 19 + lift, -1, *hands[3:], sway, 0.4)
    arm(b, at(15.2, 19), 19 + lift, 1, *hands[:3], sway, 0.0)
    nx, nz = at(13.6, 21) + out, 20 + lift + up
    tube(b, ((at(15, 19), 15.5, 19.5 + lift, (1.4, 1.6, 1.2)), (nx + 2.5, 15.5, nz + 1.5, (1.4, 1.4, 1.4))), lambda *_: 1.4)  # the neck
    face(b, round(nx), 16, round(nz), gape)
    over = lambda z: at(15, z) - deep(z) - 1 - sway * max(0, 1 - z / 14) ** 1.4 * 3.6
    hair(b, round(nx), 16, round(nz), sway, lambda z: over(z - lift))
    return trim(b)


IDLE = standing(
    (
        (1.4, 0, 0.5, -1, 0, 0.6, 0, 0, 0.2, 0, 0, 0, 0, 1, 0, 0.3),
        (1.9, 0, 0.8, -2, 0, 1.0, 0, 0, 0.4, 0, 0, 0, 0, 1, 0, 0.7),
        (2.3, 0, 1.0, -2, 0, 1.5, 1, 0, 1.0, 0, 0, 0, 0, 1, 0, 0.1),
        (1.8, 0, 0.8, -1, 0, 1.0, 0, 0, 0.6, 0, 0, 0, 0, 1, 0, -0.3),
    )
)
WALK = (  # its head falls forward at every step
    (3.4, 0, 1.2, -2, 0, 3.5, 3, 0, -1.0, 0, 0, 4, 0, -3, 0, 1.1),
    (2.6, 1, 1.0, -1, 0, 2.0, 1, 0, 0.4, 0, 0, 1, 0, -2, 1, 1.4),
    (2.0, 1, 0.8, -1, 0, 0.6, 0, 0, 1.6, 1, 0, -1, 0, 1, 2, 0.8),
    (3.0, 0, 1.2, -2, 0, -1.0, 0, 0, 4.0, 4, 0, -3, 0, 4, 0, 1.1),
    (2.6, 1, 1.0, -1, 0, 0.4, 0, 0, 2.4, 2, 0, -2, 1, 1, 0, 1.4),
    (2.0, 1, 0.8, -1, 0, 2.0, 1, 0, 0.6, 0, 0, 1, 1, -1, 0, 0.8),
)
GRASP = (
    (0.4, 0, 0.0, -1, 0, -1.0, 3, 1, -1.0, 3, 1, -1, 0, 1, 0, -0.5),
    (2.6, 0, 0.8, -1, 1, 5.0, 9, 1, 4.0, 8, 1, 2, 0, -2, 0, 0.8),
    (4.4, 0, 1.2, -1, 2, 9.0, 9, 1, 8.0, 7, 1, 4, 0, -3, 0, 1.6),
    (3.6, 0, 1.0, -1, 1, 7.0, 6, 0, 6.0, 5, 0, 3, 0, -2, 0, 1.0),
    (2.2, 0, 0.8, -1, 0, 2.0, 2, 0, 1.6, 1, 0, 1, 0, 0, 0, 0.4),
)
