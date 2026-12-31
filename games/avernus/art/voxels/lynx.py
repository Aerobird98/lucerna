"""The lynx of the ruins: long legs on broad paws, a rump higher than the shoulders, a stub of a tail with a black end, and a round flat
face with a pointed beard to both sides of it and a long black tuft on each ear. A sandy coat with brown spots, pale below. It goes low,
as a cat does that stalks."""

import math

from beast import foot, leg, meal, tube
from kit import ROUND, Body, colour, h, slept, standing, trim

COAT, PALE, MARK, DARK = "tawny", "hoar", "umber", "soot"


def spotted(x, y, z):
    """Whether a voxel of the coat is of a spot: a voxel or two, in rows that run along the body, each row shifted against the last."""
    row = z // 2
    return z % 2 == 0 and (x + row * 3) % 5 < 1 + (h(x // 5, row, 7) > 0)


def coat(x, y, z, t, up, side):
    """Sandy, darker along the back, pale under the belly and the chest; the spots stand in rows on the flanks and the rump."""
    if up < -0.6:
        return 3.1, PALE
    if up > 0.75:  # the back: dashes to both sides of the spine
        return (0.6, MARK) if 0.2 < abs(side) < 0.7 and x % 4 < 2 else 2.2
    if spotted(x, y, z):
        return 0.6, MARK
    return 2.85 - 0.45 * abs(up) + 0.9 * max(0, -up) + 0.015 * (x - 14)


def head(b, hx, hy, hz, gape=0, back=0, shut=False):
    """hx, hz: the back and the foot of the skull. gape: how far its jaws are apart; back: how far its ears are laid back."""
    at = lambda x, y, z, t, fam=None: b.dot(hx + x, hy + y, hz + z, t, fam)
    put = lambda x, y, z, *c: b.put(hx + x, hy + y, hz + z, colour(*c))
    for x, top in enumerate((4, 5, 6, 6, 6, 5)):  # the skull, broad and round
        for z in range(top + 1):
            wide = 4 - (z == top) - (z == 0) - (x == 0) - (x == 5 and z == top)
            for y in range(-wide, wide):
                at(x, y, z, 2.75 - 0.08 * z + 0.05 * x)
    for y in (-2, 1):  # two dark lines run up from the eyes
        put(5, y, 5, MARK, 0.8)
        put(4, y, 6, MARK, 0.8)
        for x in (6, 7):  # a short muzzle, pale
            for z in range(3):
                for side in (y, y + (1 if y < 0 else -1)):
                    at(x, side, z, 3.5 - 0.15 * (z == 0), PALE)
    for y in (-1, 0):  # the nose, and the line of the mouth under it
        put(7, y, 2, "clay", 1.4)
        put(6, y, 3, MARK, 1.6)
        put(7, y, 0, MARK, 1.2)
    if gape:
        for y in range(-2, 2):
            put(7, y, 0, "blood", 0.6)
        for x in range(3, 8):
            for y in range(-2 + (x == 7), 2 - (x == 7)):
                at(x, y, -gape, 3.2, PALE)
                for z in range(-gape + 1, 0):
                    put(x, y, z, "blood", 2.0 if z == -gape + 1 else 0.5)
        for y in (-2, 1):
            for x, z in ((7, 0), (7, -1), (6, -gape + 1)):
                put(x, y, z, "bone", 4)
    lies = lambda k: 3 - round(back * k * 0.8)
    for side, y0 in ((1, 3), (-1, -4)):
        for y in (y0 - side, y0):  # an eye, dark above, and pale under it
            put(5, y, 3, *((DARK, 0.4) if shut else ("acid", 3.5)))
            put(5, y, 4, DARK, 0.4)
            put(5, y, 2, PALE, 3.3)
        put(4, y0, 3, DARK, 0.5)
        for x, low, high in ((1, -2, 3), (2, -4, 2), (3, -2, 1)):  # the beard, a point that hangs down
            for z in range(low, high + 1):
                at(x, y0 + side, z, *((0.6, DARK) if z <= low + (x == 2) else (3.5 - 0.1 * z, PALE)))
                if z < 1:
                    at(x, y0, z, 3.0, PALE)
        for k, wide in enumerate((3, 3, 2, 1)):  # the ear: a triangle that leans out, pale before, with a dark rim behind
            for i in range(wide):
                y = y0 + side * (k > 1) - side * i
                at(lies(k), y, 6 + k, *((0.7, DARK) if k > 1 else (2.3,)))
                at(lies(k) + 1, y, 6 + k, *((3.1, PALE) if k < 3 and i == wide // 2 else (2.7,)))
        for k in range(4, 6 + (not back)):  # and the tuft on it
            put(lies(k), y0 + side, 6 + k, DARK, 0.3)


def limb(b, points, dim, side):
    """A leg through (x, y, z), with a few bars, on a broad paw."""
    leg(b, points, (3, 3, 2), lambda x, y, z: (0.8, MARK) if z % 4 == 2 and z > 3 and (x + y) % 3 else 2.7 - dim + 0.02 * z)
    x, y, z = (round(v) for v in points[-1])
    foot(b, x, range(y - (side < 0), y + 3 + (side > 0)), z - 1, 5, 3.3 - dim, claw=(PALE, 2.6))


def lynx(pose):
    """How far it is ahead and how high, how much it slants; its head: (ahead, up, how wide its jaws are, whether its ears lie back); its
    near and its far feet: the fore and the hind one, (ahead, up) each; how high its tail is, and whether its eyes are shut."""
    shift, lift, pitch, (out, up, gape, back), near, far, wag, shut = pose
    b = Body(COAT, 0.2)
    rise = lambda x: lift + (x - 14) * pitch
    on = lambda x, z, r, y=15.5: (x + shift, y, z + rise(x), r)
    skin = lambda *a: coat(*a[:2], a[2] - round(lift), *a[3:])
    tail = ((4, 15.4, 1.3), (2.2, 16 + wag, 1.3), (1, 17.6 + wag * 1.5, 1.1))
    tube(b, [on(*point) for point in tail], lambda x, y, z, t, up, side: (0.4, DARK) if t > 0.5 else 2.5)
    trunk = (
        (5, 13.6, (2.6, 3.1, 3.2)),
        (8, 14.2, (3.2, 4.0, 4.4)),
        (13, 13.6, (3.2, 3.3, 3.4)),
        (18, 12.8, (3.4, 4.0, 4.6)),
        (20.5, 13.2, (2.4, 3.4, 3.8)),
    )
    tube(b, [on(*point) for point in trunk], skin)
    for side, y, (fore, hind), dim in ((-1, 10, far, 0.4), (1, 19, near, 0.0)):
        flank = lambda x, y, z, *_, dim=dim: (0.6, MARK) if spotted(x, y, z - round(lift)) else 2.75 - dim
        sx, sz = 18 + shift, 13 + rise(18)
        ex, ez = sx + fore[0] * 0.35, max(3.5, sz - 5 + fore[1] * 0.35)
        tube(b, ((sx, y + 1, sz, (2.6, 1.9, 3.2)), (ex, y + 1 + side * 0.5, ez, (1.9, 1.6, 2.2))), flank)
        fx, fz = sx + fore[0], 1 + fore[1]
        limb(b, ((ex - 1, y, ez), (ex - 1 + (fx - ex) * 0.4, y, fz + (ez - 1 - fore[1]) * 0.5), (fx, y, fz)), dim, side)
        hx, hz = 7.5 + shift, 13.8 + rise(7)
        kx, kz = hx + 2 + hind[0] * 0.3, max(4, hz - 5 + hind[1] * 0.3)
        tube(b, ((hx, y + 1, hz, (3.6, 2.0, 3.8)), (kx, y + 1 + side * 0.5, kz, (2.3, 1.7, 2.4))), flank)
        fx, fz = 5 + shift + hind[0], 1 + hind[1]
        limb(b, ((kx - 1, y, kz - 1), (fx - 1.6, y, max(3, fz + (kz - fz) * 0.55)), (fx, y, fz)), dim, side)
    nx, nz = 23 + out + shift, 17 + rise(20) + up  # the neck and the head
    neck = (on(19.5, 14, (2.6, 3.2, 3.4)), (nx + 0.5, 15.5, nz + 2, (2.2, 3.0, 3.0)))
    tube(b, neck, lambda x, y, z, t, up, side: (3.2, PALE) if up < -0.4 else 2.5)
    head(b, round(nx), 16, round(nz) - 1, gape, back, shut)
    return trim(slept(b) if shut else b)



LOW = (((5, 0), (4, 0)), ((6, 0), (4, 0)))  # its feet as it lies in wait, the near ones and the far
IDLE = standing(  # low, with its head up; it breathes, and its ears and its tail twitch
    (
        (-2, -7, -0.1, (2, 1, 0, 0), *LOW, 0, False),
        (-2, -7, -0.1, (2, 1, 0, 0), *LOW, 1, False),
        (-2, -6, -0.1, (2, 0, 0, 0), *LOW, 1, False),
        (-2, -6, -0.1, (2, 0, 0, 1), *LOW, 0, False),
    )
)
RUN = (  # in bounds
    (0, -4, -0.02, (1, 1, 0, 0), ((-2, 0), (7, 0)), ((0, 0), (8, 0)), 0, False),  # gathered, the hind feet under it
    (0, -3, 0.12, (1, 0, 0, 1), ((3, 5), (1, 0)), ((4, 6), (2, 0)), 1, False),  # the front rises
    (1, 1, 0.05, (0, -1, 0, 1), ((8, 6), (-5, 3)), ((9, 7), (-4, 4)), 1, False),  # in the air, stretched
    (1, 1, -0.05, (0, 0, 0, 1), ((7, 3), (-2, 6)), ((8, 4), (-1, 7)), 1, False),
    (0, -3, -0.12, (1, 1, 0, 1), ((4, 0), (3, 5)), ((5, 0), (4, 6)), 0, False),  # the fore feet land
    (0, -4, -0.05, (1, 1, 0, 0), ((0, 0), (7, 1)), ((2, 0), (8, 2)), 0, False),
)
STRIKE = (
    (-3, -8, -0.12, (2, 0, 0, 1), ((6, 0), (4, 0)), ((7, 0), (4, 0)), 0, False),  # pressed down
    (0, 1, 0.14, (0, 0, 2, 1), ((5, 10), (-1, 0)), ((6, 12), (0, 0)), 1, False),
    (0, 6, 0.0, (0, -1, 3, 0), ((7, 10), (-5, 7)), ((7, 14), (-4, 5)), 1, False),  # with its claws and its teeth
    (0, 0, -0.1, (1, -2, 2, 1), ((6, 1), (-2, 0)), ((7, 3), (-1, 0)), 1, False),
    IDLE[0],
)
EATS = meal(  # lying, it pulls at the meat between its paws
    (-2, -7, -0.1, (3, -5, 0, 0), *LOW, 0, False, (0, 0, 0)),
    (-2, -7, -0.1, (3, -5, 0, 0), *LOW, 0, False, (0, 0, 0)),
    (-2, -7, -0.1, (2, -4, 0, 1), *LOW, 1, False, (-1, 0, 1)),
    (-2, -7, -0.08, (1, -3, 0, 1), *LOW, 1, False, (-2, 0, 2)),
    (-2, -7, -0.08, (1, -3, 0, 1), *LOW, 1, False, (-2, 0, 2)),
    (-2, -7, -0.1, (2, -4, 2, 0), *LOW, 1, False, (0, 0, 0)),
    (-2, -7, -0.1, (3, -5, 1, 0), *LOW, 0, False, (0, 0, 0)),
    (-2, -7, -0.1, (3, -5, 0, 0), *LOW, 0, False, (0, 0, 0)),
)
ASLEEP = [(-3, -9 + (5 <= t < 9), -0.06, (1, 0, 0, 1), ((5, 0), (5, 0)), ((6, 0), (5, 0)), -2, True) for t in range(ROUND)]
