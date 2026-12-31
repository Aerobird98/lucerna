"""The basilisk of the ruins: the head, the comb and the legs of a cock on the body of a serpent, whose tail winds round to its near side.
Sea green, pale at the throat and the belly; red about the eyes, which are its weapon."""

import math

from beast import ember, leg, sail, tube
from kit import Body, colour, h, standing, trim

HIDE, RED, HORN, SKIN = "teal", "blood", "gold", "pool"


def hide(x, y, z, t, up, side):
    """Scales in rows, dark along the back; the belly in pale bands."""
    if up < -0.55 and abs(side) < 0.75:
        return 3.2 + 0.4 * ((x + z) % 3 > 0), HORN
    scale = -0.35 if (x + (z % 4 > 1) * 2) % 4 == 0 and z % 2 else 0
    return 1.75 - 0.75 * max(0, up) + 0.35 * max(0, -up) + 0.015 * x + scale


def ringed(x, y, z, t, up, side):
    """The tail, in rings, lighter to its end."""
    if up < -0.6:
        return 3.2, HORN
    return (0.75 if int(t * 26) % 4 == 0 else 1.75) - 0.35 * max(0, up) + 0.5 * t


def head(b, hx, hy, hz, gape, glare):
    """hx: its back, hz: the foot of the skull. Red skin about a great eye on each side, a short hooked beak, a comb of spikes like a
    crown, two lobes at the throat."""
    at = lambda x, y, z, t, fam=None: b.dot(hx + x, hy + y, hz + z, t, fam)
    put = lambda x, y, z, *c: b.put(hx + x, hy + y, hz + z, colour(*c))
    for x, top in enumerate((3, 4, 4, 4, 4, 4, 3)):  # the skull
        for z in range(top + 1):
            wide = 3 - (z == top) - (x == 0) - (x == 6)
            for y in range(-wide, wide):
                at(x, y, z, *((2.1 + 0.1 * x, RED) if x > 1 and 1 <= z <= 3 else (1.2 + 0.08 * x,)))
    for x, (low, top) in enumerate(((1, 3), (1, 3), (0, 2), (-1, 1)), 7):  # the beak, and what is under it
        for y in (-1, 0):
            for z in range(low, top + 1):
                at(x, y, z, 3.5 - 0.35 * (z == low) - 0.1 * (x - 7), HORN)
            at(x - 1, y, -gape, 2.5, HORN) if x < 10 else None
            for z in range(-gape + 1, 1) if x < 10 else ():
                put(x - 1, y, z, RED, 0.4)
    for side, y0 in ((1, 2), (-1, -3)):  # the eyes, two by two, in a dark rim
        for x in (2, 3, 4, 5):
            for z in (0, 1, 2, 3):
                if (x in (2, 5)) + (z in (0, 3)) < 2:
                    put(x, y0, z, RED, 0.4)
        for x in (3, 4):
            for z in (1, 2):
                ember(b, hx + x, hy + y0 + side * glare, hz + z, colour("acid", 3.4 if (x, z) == (4, 1) else 4))
        for z in (-1, -2, -3):  # the lobes at its throat
            for x in (5, 6) if z > -3 else (5,):
                at(x, y0 - side, z, 2.7 - 0.12 * z, RED)
    for x, high in enumerate((2, 4, 1, 5, 2, 7, 2, 5, 1, 3), -3):  # the comb, on the neck and the skull
        on = max([z for z in range(min(32, hz + 5)) if 0 <= hx + x < 32 and b.occ[hx + x, hy, z]] + [hz + 2])
        for k in range(1, high + 1):
            for y in (-1, 0):
                b.dot(hx + x, hy + y, on + k, 2.2 + 0.3 * k, RED)


def limbs(b, lift, near, far):
    """The legs of a cock: a thigh, a shin, three toes before and one behind."""
    for side, y, (ahead, up), dim in ((-1, 11, far, 0.45), (1, 20, near, 0)):
        thigh = ((12, y, 10.5 + lift, (4, 2.6, 4)), (14, y + side, 7.5 + lift, (2.8, 2, 2.6)))
        tube(b, thigh, lambda x, y, z, t, up, side, dim=dim: 1.55 - dim - 0.25 * t)
        fx, fy = 12 + ahead, y + side
        knee, hock = (16 + ahead * 0.4, fy, 6 + lift * 0.5 + up * 0.6), (fx, fy, 2 + up)
        leg(b, (knee, hock), (2, 2, 2), lambda x, y, z, dim=dim: (2.55 - dim + 0.05 * z, HORN))
        for d in (0, 1):
            for dy in (-2, 0, 2):
                for i in range(1, 6 - (dy != 0)):
                    claw = i == (4 if dy else 5)
                    b.put(fx + i, round(fy + dy * min(1, i / 2)) + d, up, colour(*(("bone", 3.8) if claw else (HORN, 2.6 - dim))))
            for i in (1, 2):
                b.put(fx - i, fy + d, up, colour(*(("bone", 3.8) if i == 2 else (HORN, 2.6 - dim))))
            for e in (0, 1):
                b.put(fx + d, fy + e, up, colour(HORN, 2.4 - dim))
                b.put(fx + d, fy + e, up + 1, colour(HORN, 2.5 - dim))


# A wing: its points from the shoulder, as (ahead, up).
WING = dict(root=(3, 0), wrist=(0, 9), one=(-6, 13), in1=(-5, 8), two=(-10, 8), in2=(-6, 4), end=(-8, 1), back=(-3, -2))


def wing(b, side, x0, z0, up):
    """A small wing of skin, spread `up` so far. It stands, and shows its face."""
    at = {k: (x0 + x, z0 + z * up) for k, (x, z) in WING.items()}
    lies = lambda x, z: (20.5 if side > 0 else 10.5) + side * (0.5 * (z - z0) + 0.15 * (at["root"][0] - x))
    dim = 0 if side > 0 else 0.4
    skin = lambda x, z: colour(SKIN, 1.5 + 0.06 * (z - z0) + 0.05 * (at["root"][0] - x) - dim + 0.2 * h(x, side, z))
    fingers = [[at["root"], at["wrist"], at["one"]], [at["wrist"], at["two"]], [at["wrist"], at["end"]]]
    sail(b, list(at.values()), lies, skin, fingers, lambda k, f: colour(HIDE, 2.0 + 1.4 * f - dim))
    x, z = at["wrist"]
    for k in range(3):  # a claw at its bend
        b.put(x + k, lies(x, z), z + 1 + k // 2, colour("bone", 3.2 + 0.4 * k))


def ruff(b, x0, y0, z0, long=2):
    """A collar of spikes about the neck, dark with pale tips."""
    for a in range(0, 360, 30):
        dx, dy = math.cos(math.radians(a)), math.sin(math.radians(a))
        for k in range(long + 2):
            r = 1.8 + k * 0.85
            z = z0 - 0.45 * k
            c = colour(HIDE, 0.7 + 0.75 * k if k < long + 1 else 4)
            for dz in (0, 1):
                b.put(x0 + dx * r, y0 + dy * r, z + dz, c)
            b.put(x0 + dx * (r - 0.5), y0 + dy * (r - 0.5), z, c)


def basilisk(pose):
    """How high it is, how far its head is ahead and up, how wide its beak is, whether it glares, how high its wings are, where its near
    and its far foot are, (ahead, up), and how far its tail is to the side."""
    lift, out, high, gape, glare, wings, near, far, swing = pose
    b = Body(HIDE, 0.22)
    tail = (
        (8, 16, 9.5 + lift, 4),
        (4.5, 17, 7 + lift * 0.5, 3.4),
        (3, 20.5, 4, 2.9),
        (5.5, 25, 2.6, 2.5),
        (11, 27.5 + swing * 0.5, 2.2, 2.1),
        (17, 27.5 + swing, 1.7, 1.7),
        (22, 25.5 + swing, 1.3, 1.3),
        (25.5, 26.5 - swing, 1, 1),
        (28, 28 - swing, 1, 0.8),
    )
    trunk = (
        (8, 16, 10 + lift, (4, 4, 4.2)),
        (12, 16, 11 + lift, (5, 5.2, 5)),
        (16, 16, 12.5 + lift, (4.4, 4.8, 4.8)),
        (18, 16, 14.5 + lift, (3.2, 3.6, 4)),
    )
    nx, nz = 18.5 + out, 22 + high + lift
    neck = ((17.5, 16, 15 + lift, 3.5), (19.5 + out * 0.3, 16, 18 + lift + high * 0.4, 2.7), (nx, 16, nz, 2.3))

    def throat(x, y, z, t, up, side):
        if x - (18 + (nx - 18) * t) > 0.9 and abs(side) < 0.8:
            return 3.0 + 0.5 * (z % 2), HORN
        return hide(x, y, z, t, max(up, -0.4), side)

    tube(b, tail, ringed)
    wing(b, -1, 11, 14 + lift, wings)
    tube(b, trunk, hide)
    tube(b, neck, throat)
    limbs(b, lift, near, far)
    wing(b, 1, 11, 14 + lift, wings)
    ruff(b, nx, 15.5, nz - 2)
    head(b, round(nx) - 2, 16, round(nz) - 1, gape, glare)
    return trim(b)


STILL = ((0, 0), (0, 0))
IDLE = standing(  # it breathes, and looks about; the end of its tail winds
    (
        (0, 0, 0, 0, False, 1.05, *STILL, 0),
        (0, 0, 0, 0, False, 1.05, *STILL, 1),
        (1, 1, 0, 0, False, 1.1, *STILL, 1),
        (1, 1, 0, 0, False, 1.1, *STILL, 0),
    )
)


def paces(at):
    """Where a foot is at a sixth of the walk: four on the ground, going back under the body, two in the air."""
    return ((3, 0), (1, 0), (-1, 0), (-3, 0), (-1, 3), (2, 3))[at % 6]


WALK = [  # as a cock does: the head stays behind, and is thrown forward
    ((0, 1, 1)[t % 3], (3, 1, 0)[t % 3], (-1, 0, 0)[t % 3], 0, False, 1.05, paces(t), paces(t + 3), (0, 1, 1, 0, -1, -1)[t])
    for t in range(6)
]
GAZE = (  # up, with its wings, and its head goes out toward whom it looks at
    (1, -1, 1, 0, False, 1.3, *STILL, 0),
    (0, 2, -2, 1, True, 1.2, (1, 0), (-1, 0), 1),
    (0, 3, -4, 2, True, 1.15, (1, 0), (-1, 0), 1),
    (0, 3, -4, 2, True, 1.15, (1, 0), (-1, 0), 1),
    (0, 2, -2, 1, True, 1.1, (1, 0), (-1, 0), 0),
    IDLE[0],
)
STRIKE = (  # it draws its head back and pecks
    (1, -2, 2, 0, False, 1.35, (0, 0), (-1, 0), 0),
    (1, 2, -1, 2, True, 1.3, (2, 1), (-1, 0), 1),
    (0, 5, -7, 1, True, 1.2, (3, 0), (-2, 0), 1),
    (0, 3, -4, 0, False, 1.1, (3, 0), (-1, 0), 0),
    IDLE[0],
)
