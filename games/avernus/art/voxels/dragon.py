"""The dragon that keeps the end of a cave: a low body on bent legs, a long neck in an S, horns swept back, and wings that stand up. It is
crimson, dark along the back, with plates of gold from the throat to the belly. It sleeps rolled up, a wing folded over its back."""

import math

import numpy as np

from beast import ember, foot, inside, leg, sail, tube
from kit import Body, colour, trim

HIDE, PLATE, SKIN, BONE = "blood", "gold", "wine", "bone"


def hide(x, y, z, t, up, side):
    """Dark along the back, warm at the flank; plates of gold below, in bands."""
    if up < -0.62:
        return 2.6 + 0.6 * ((x + z) % 3 > 0), PLATE
    scale = -0.3 if (x + 2 * z + (y // 2)) % 4 == 0 else 0
    return 1.8 - 0.8 * max(0, up) + 0.5 * max(0, -up) + 0.018 * x + scale


def head(b, hx, hy, hz, gape=0, shut=False):
    """hx: the back of the skull, hz: its foot. An eye on each front corner, a long snout that narrows to the nose, horns swept back."""
    at = lambda x, y, z, t, fam=None: b.dot(hx + x, hy + y, hz + z, t, fam)
    put = lambda x, y, z, *c: b.put(hx + x, hy + y, hz + z, colour(*c))
    for x in range(6):  # the skull
        top = (3, 4, 5, 5, 5, 4)[x]
        for z in range(top + 1):
            wide = 3 - (z == top) - (x == 0)
            for y in range(-wide, wide):
                at(x, y, z, 1.5 + 0.1 * x + 0.1 * (z < 2) - 0.35 * (z >= top - 1))
    for x in range(6, 13):  # the snout
        top = (3, 3, 3, 2, 2, 2, 2)[x - 6]
        for z in range(1, top + 1):
            wide = 2 - (x == 12) - (z == top and x < 9)
            for y in range(-wide, wide):
                at(x, y, z, 1.9 + 0.13 * (x - 6) - 0.25 * (z == top))
    for y in (-2, 1):  # the nostrils, two small bumps, dark before
        at(11, y, 3, 2.5)
        put(12, y, 2, HIDE, 0.2)
    for x in range(1, 12):  # the lower jaw, pale beneath, dark within, and hot far back as it breathes fire
        low = -gape if x > 4 else round(-gape * x / 5)
        for y in range(-2 + (x == 11), 2 - (x == 11)):
            at(x, y, low, 2.7 + 0.05 * x, PLATE)
            for z in range(low + 1, 1) if gape and x > 2 else ():
                if gape > 2 and x < 7 and (z == low + 1 or x < 5):
                    ember(b, hx + x, hy + y, hz + z, colour("gold", 3.8) if x < 5 else colour("rust", 2.6))
                elif z == low + 1 or x < 5:
                    put(x, y, z, "rust", 0.4)
    for x in (7, 9, 11):  # its teeth
        for y in (-2, 1):
            put(x, y, 0, BONE, 4)
            if gape and x < 11:
                put(x - 1, y, 1 - gape, BONE, 4)
    for side, y0 in ((1, 2), (-1, -3)):
        for x in (3, 4, 5):  # the brow, a dark ridge that ends over the eye
            at(x, y0 - side * (x == 5), 4 + (x == 5), 0.55)
        at(4, y0, 3, 0.35)
        if shut:
            put(5, y0, 3, HIDE, 0.35)
        else:
            ember(b, hx + 5, hy + y0, hz + 3, colour(PLATE, 4))
        put(5, y0, 2, HIDE, 0.6)
        for k, (x, out, z) in enumerate(HORN):
            t = 2.2 + 0.24 * k
            for dx, dz in ((0, 0), (0, -1), (1, -1)) if k < 6 else ((0, 0), (1, 0)):
                put(x + dx, y0 + side * out, z + dz, BONE, t - 0.3 * (dz < 0))
            if k in (3, 7):
                put(x, y0 + side * (out - 1), z, BONE, t)
        for low, long in ((0, 2), (2, 3)):  # two spikes behind the jaw
            for z in (low, low + 1):
                at(1, y0 + side, z, 1.3)
            for k in range(long):
                put(-k, y0 + side, low + (k + 1) // 2, BONE, 2.4 + 0.5 * k)


HORN = ((2, 0, 5), (1, 0, 6), (0, 0, 6), (-1, 1, 7), (-2, 1, 7), (-3, 1, 8), (-4, 1, 8), (-5, 2, 9), (-6, 2, 9))


def spikes(b, points):
    """Spikes that stand on the back, two voxels wide at the foot."""
    for x, y, high in points:
        x, y = round(x), round(y)
        top = [z for z in range(len(b.occ)) if b.occ[x, y, z]]
        for dz in range(high) if top else ():
            for dx in (0, 1) if dz < high - 1 else (0,):
                b.put(x - dz // 2 + dx, y, max(top) + 1 + dz, colour(BONE, 1.6 + 0.6 * dz))
                b.put(x - dz // 2 + dx, y, max(top), colour(BONE, 1.2))


# A wing as it is held up: the arm to the wrist, four fingers from there, and between their tips the hollows of the skin's edge, each as
# (how far before the shoulder, how high over it).
OPEN = dict(
    root=(0, 0),
    elbow=(2.6, 4),
    wrist=(2.2, 10.5),
    one=(-8.5, 16.2),
    in1=(-7.4, 10.4),
    two=(-14, 9.6),
    in2=(-9.6, 4.8),
    three=(-13.2, 0.6),
    in3=(-7.2, 0),
    four=(-8, -4.5),
    end=(-2, -3),
)
TIPS = ("one", "two", "three", "four")


def wing(b, near, x0, z0, back, high):
    """Up from the shoulder and back along the body, broad to the eye from either side: an arm two voxels thick with a claw at the
    wrist, four fingers, and skin between them, dark at the bones and light where it is thin."""
    side, dim = (1, 0) if near else (-1, 0.25)
    at = {k: (x0 + x - back / 13 * max(0, z), z0 + z * high) for k, (x, z) in OPEN.items()}
    outline, fingers = list(at.values()), [[at["wrist"], at[tip]] for tip in TIPS]

    def off(x, z, a, c):
        """How far a place is from the bone between two points."""
        (xa, za), (xc, zc) = a, c
        k = max(0, min(1, ((x - xa) * (xc - xa) + (z - za) * (zc - za)) / ((xc - xa) ** 2 + (zc - za) ** 2)))
        return math.hypot(x - xa - k * (xc - xa), z - za - k * (zc - za))

    def lies(x, z):
        """How far to the side: first away from the body, then up and a little in."""
        return (20 if near else 11) + side * (min(5, 0.9 * max(0, z - z0 + 3)) - 0.13 * max(0, z - z0 - 3))

    def skin(x, z):
        far = min(off(x, z, *bone) for bone in fingers)
        rim = not all(inside(x + a + 0.01, z + c + 0.01, outline) for a, c in ((-1, 0), (0, -1)))
        return colour(SKIN, 1.2 + 0.5 * min(3, far) - 0.4 * rim - dim + 0.03 * (z - z0))

    bone = lambda k, f: colour(HIDE, 2.2 + 1.2 * f - dim)
    sail(b, outline, lies, skin, fingers, bone)
    for finger in fingers:  # they stand out on both faces of it
        for i in range(61):
            x, z = (round(u + (v - u) * i / 60) for u, v in zip(*finger))
            b.put(x, round(lies(x, z)) + side, z, bone(0, i / 60))
    for a, c in ((at["root"], at["elbow"]), (at["elbow"], at["wrist"])):
        for i in range(41):
            x, z = (u + (v - u) * i / 40 for u, v in zip(a, c))
            for dx, dy in np.ndindex(2, 3):
                b.put(x + dx, lies(x, z) + side * (dy - 1), z, colour(HIDE, 2 + 0.02 * i - dim))
    for x, z in (at[tip] for tip in TIPS):
        b.put(x, lies(x, z), z, colour(BONE, 3.6))
    x, z = at["wrist"]
    claw(b, x + 1, lies(x, z), z, 1)


def claw(b, x, y, z, way):
    """The one at the wrist of a wing, bent this way along the body."""
    for k in range(4):
        for dx in (0, 1) if k < 2 else (0,):
            b.put(x + dx + (way * k + 1) // 2, y, z + k, colour(BONE, 2.6 + 0.4 * k))


def limbs(b, lift, fores, hinds):
    for near, fore, hind in ((False, fores[1], hinds[1]), (True, fores[0], hinds[0])):
        dim, side, y = (0, 1, 19) if near else (0.4, -1, 11)
        out = lambda k: y + side * k
        row = out(2) - (not near)
        tone = lambda x, y, z: 1.05 - dim + 0.09 * z
        toes = range(20, 24) if near else range(8, 12)
        # the fore leg: a shoulder, the elbow out and back, the foot under it
        shoulder = lambda x, y, z, t, up, side: 1.7 - dim + 0.3 * up
        tube(b, ((17, out(0), 11 + lift, 2.6), (16.5, out(1.5), 8.5 + lift, 2.2)), shoulder)
        dx, up = fore
        elbow = (14.5 + dx * 0.3, row + side, 5.5 + lift * 0.5 + up * 0.7)
        leg(b, ((16, row, 9 + lift), elbow, (18 + dx, row, 1 + up)), (2, 2, 2), tone)
        foot(b, 18 + dx, toes, up, 4, 0.7 - dim, every=1 if up else 3)
        # the hind leg: a thigh, the knee forward, the hock back
        thigh = lambda x, y, z, t, up, side: 1.75 - dim + 0.35 * up
        tube(b, ((9, out(0.5), 10 + lift, (3.6, 2.6, 4.2)), (10, out(1.5), 7.5 + lift, (3, 2.2, 3.2))), thigh)
        dx, up = hind
        leg(b, ((10, row, 6 + lift), (6 + dx * 0.5, row, 4 + up * 0.7), (7 + dx, row, 1 + up)), (2, 2, 2), tone)
        foot(b, 7 + dx, toes, up, 5, 0.7 - dim, every=1 if up else 3)


def dragon(pose):
    """lift, neck (forward, up), gape, wings (up, back), the feet: near fore (dx, up), far fore, near hind, far hind, the tail's swing; or
    how far it has breathed in as it sleeps"""
    if not isinstance(pose, tuple):
        return rolled(pose)
    lift, (out, high), gape, (up, back), (near, far, *hinds), swing = pose
    b = Body(HIDE, 0.22)
    tail = (
        (7, 16, 10 + lift, 3.2),
        (3.5, 17, 7 + lift * 0.5, 2.6),
        (2, 20, 4, 2.1),
        (2.2, 24, 2, 1.8),
        (5, 27.5 + swing, 1.6, 1.4),
        (10, 29 + swing * 0.5, 1.2, 1.1),
        (14, 28.5 - swing, 1, 0.9),
    )
    tube(b, tail, hide)
    for k, wide in enumerate((1, 2, 2, 1, 0)):  # its tip a spade
        for y in range(-wide, wide + 1):
            b.dot(14 + k, round(28.5 - swing) + y, 1, 2.2 + 0.25 * k)
    trunk = (7.5, 16, 10 + lift, (3.5, 3.8, 3.8)), (13, 16, 10 + lift, (4, 4.6, 4.4)), (17.5, 16, 11.5 + lift, (4, 4.6, 5))
    tube(b, trunk, hide)
    wing(b, False, 14, 15 + lift, back, up)
    nx, nz = 21 + out, 24 + high + lift
    neck = (
        (18.5, 16, 14 + lift, 3.7),
        (20.8 + out * 0.4, 16, 17.5 + lift + high * 0.25, 3.0),
        (20 + out * 0.6, 16, 21 + lift + high * 0.6, 2.5),
        (nx, 16, nz, 2.4),
    )

    def throat(x, y, z, t, up, side):
        if x - 18.5 - (nx - 18.5) * t > 1.2 and abs(side) < 0.8:
            return 2.7 + 0.6 * (z % 2), PLATE
        return hide(x, y, z, t, max(up, -0.5), side)

    tube(b, neck, throat)
    limbs(b, lift, (near, far), hinds)
    wing(b, True, 14, 15 + lift, back, up)
    spikes(b, ((16, 16, 3), (12, 16, 2), (8, 16, 2), (4, 17, 2)))
    head(b, round(nx) - 1, 16, round(nz) - 1, gape)
    spikes(b, ((round(17.4 + out * 0.3), 16, 3), (round(nx) - 3, 16, 2)))
    return trim(b)


def ring(a, r):
    """A place about the middle of the cell: a quarter turn from the front is its near side."""
    return 16 + r * math.cos(math.radians(a)), 16 + r * math.sin(math.radians(a))


def rolled(breath):
    """Its chin beside the tip of its tail, a wing over the back. It breathes by the back."""
    b = Body(HIDE, 0.22)
    way = lambda *points: [(*ring(a, r), z, thick) for a, r, z, thick in points]
    fat = 0.6 * breath
    tail = (300, 8, 4, 3.6), (330, 10.5, 3, 2.8), (0, 12, 2.2, 2.2), (25, 13, 1.6, 1.7), (48, 13.5, 1.2, 1.3), (62, 14, 1, 1)
    tube(b, way(*tail), hide)
    trunk = (
        (305, 7.5, 4.5, (3.6, 3.6, 4)),
        (265, 7.5, 5, (4.6, 4.6, 5 + fat)),
        (215, 7.2, 5.4, (4.8, 4.8, 5.4 + fat)),
        (170, 7.8, 5.2, (4.4, 4.4, 5 + fat)),
        (140, 9.5, 4.2, 3.6),
    )
    tube(b, way(*trunk), hide)
    tube(b, way((145, 9.5, 4.2, 3.4), (122, 11.4, 3.4, 2.8), (103, 11.2, 3, 2.4)), hide)
    # From the wrist by the neck three fingers of the wing part, and they meet again in a point behind the rump, with the skin between them
    # in a deep fold, as in a shut umbrella.
    fold = (
        (150, 8.8, 6.4, (4.2, 4.2, 6.2 + fat)),
        (168, 8.2, 6.6, (5, 5, 6.6 + fat)),
        (205, 7.3, 6.4, (5.6, 5.6, 6.6 + fat)),
        (250, 7.6, 6, (5.4, 5.4, 6.4 + fat)),
        (292, 9.2, 5.2, (4, 4, 5.6)),
        (322, 12.4, 5.2, (2, 2, 2.6)),
    )
    tube(b, way(*fold), folded)
    x, y = (round(v) for v in ring(150, 8.8))
    claw(b, x, y + 1, max(z for z in range(len(b.occ)) if b.occ[x, y, z]), -1)
    head(b, 13, 26, 1, shut=True)
    return trim(b)


def folded(x, y, z, t, up, side):
    """The wing of the sleeper, by how far a voxel is round its body from the top of the back."""
    in_or_out = (math.hypot(x - 16, y - 16) - 7.7 - 3 * max(0, t - 0.8) / 0.2) / 5
    about = math.degrees(math.atan2(max(0.01, up), -in_or_out)) - 84
    fan = 60 * math.sin(math.pi * min(1, 0.1 + 0.86 * t)) ** 0.7
    if up < 0.05 or abs(about) > fan + 10:
        return None
    near = min(abs(about - finger) for finger in (-fan, 0, fan))
    if near < 10 or t > 0.93:
        return 2.5 + 0.7 * t, HIDE
    return (0.9 if abs(near - fan / 2) < 6 else 1.75) + 0.35 * t, SKIN


FIRM = ((0, 0),) * 4
FEET = ((-2, 0), (0, 2), (2, 1), (2, 0), (0, 0), (-1, 0))


def goes(k):
    """Heavy, the feet across from each other together; the neck swings the other way, the wings rise with each step."""
    one, other, beat = FEET[k], FEET[(k + 3) % 6], math.sin(2 * math.pi * k / 3)
    lift, neck = int(k % 3 == 1), (round(beat), -int(k % 3 == 2))
    return lift, neck, 0, (1 + 0.05 * beat, 0.8 * beat), (one, other, other, one), round(1.5 * math.sin(2 * math.pi * k / 6))


def rests(high, wings, swing):
    return 0, (0, high), 0, wings, FIRM, swing


WALK = [goes(k) for k in range(6)]
# The chest rises, and the wings with it; the tip of the tail goes to and fro.
IDLE = [
    *[rests(0, (1, 0), 0)] * 2,
    rests(1, (1.03, -0.5), 1),
    *[rests(1, (1.05, -1), 1)] * 2,
    rests(0, (1.03, -0.5), 0),
    *[rests(0, (1, 0), -1)] * 2,
]
AHEAD = ((1, 0), *FIRM[1:])
DRAWN, GAPES = (1, (-3, 1), 1, (1.05, -2), FIRM, 1), (0, (0, -4), 3, (1, 0), AHEAD, 1)
BITE = [DRAWN, GAPES, (0, (-1, -10), 0, (1, 1), ((2, 0), (1, 0), *FIRM[2:]), 0), (0, (-1, -4), 0, (1, 0), FIRM, 0)]
# It draws its head back and up, then down and out with the fire, and holds it.
FLAMES = [
    DRAWN,
    GAPES,
    *[(0, (1, -9), 4, (1, 1), ((2, 0), (1, 0), *FIRM[2:]), 0)] * 7,
    (0, (0, -5), 2, (1, 0), AHEAD, 0),
    (0, (0, -2), 0, (1, 0), FIRM, 0),
]
ASLEEP = [0, 0, 0, 0.3, 0.6, 1, 1, 1, 0.8, 0.5, 0.2, 0]
