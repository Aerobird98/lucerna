"""Cerberus in the 32-voxel cell: a watchdog as large as a bear, deep in the chest and thin in the waist, with three necks out of one pair
of shoulders. A black coat with the rust points of such a dog, a spiked collar on every neck, eyes like embers."""
import math

from beast import ember, foot, leg, meal, tube
from kit import Body, colour, standing, trim

COAT, POINT, METAL = "soot", "umber", "gold"


def coat(x, y, z, t, up, side):
    """Black along the back, a little lighter down the flank; rust under the chest."""
    if up < -0.66 and x > 13:
        return 2.0, POINT
    if x > 19 and up < 0.1 and 0.25 < abs(side) < 0.8:  # two points on the chest
        return 2.3, POINT
    return 1.25 - 0.4 * max(0, up) + 0.3 * max(0, -up) + 0.016 * x


def head(b, hx, hy, hz, gape=0, shut=False):
    """hx: its back, hz: the foot of the skull. A flat skull, a square muzzle, ears that stand up."""
    at = lambda x, y, z, t, fam=None: b.dot(hx + x, hy + y, hz + z, t, fam)
    put = lambda x, y, z, c: b.put(hx + x, hy + y, hz + z, c)
    for x in range(0, 5):  # the skull
        top = (3, 4, 4, 4, 4)[x]
        for z in range(0, top + 1):
            wide = 3 - (z == top) - (x == 0)
            for y in range(-wide, wide):
                cheek = x >= 3 and z <= 1
                at(x, y, z, *((2.3 - 0.2 * (z == 1), POINT) if cheek else (1.1 + 0.1 * x - 0.15 * (z == top), None)))
    for x in range(5, 10):  # the muzzle
        for z in range(0, 3):
            wide = 2 - (z == 2 and x > 8) * 0
            for y in range(-wide, wide):
                at(x, y, z, *((2.7 - 0.25 * z, POINT) if z < 2 and x < 9 else (1.15, None)))
    for y in (-1, 0):  # the nose
        put(10, y, 2, colour("plum", 0))
        put(9, y, 2, colour("plum", 0))
    low = -1 - gape
    for x in range(1, 9):  # the lower jaw, dark and red inside
        f = low if x > 3 else -1 - round(gape * x / 4)
        for y in range(-2 + (x == 8), 2 - (x == 8)):
            at(x, y, f, 2.0, POINT)
            for z in range(f + 1, 0):
                put(x, y, z, colour("blood", 2.2 if z == f + 1 and x > 4 else 0.5))
    if gape:
        for x in (5, 8):  # teeth above and below
            for y in (-2, 1):
                put(x, y, -1, colour("bone", 4))
        for y in (-1, 0):
            put(8, y, low + 1, colour("bone", 4))
        put(4, 1, low + 1, colour("bone", 4))
        put(4, -2, low + 1, colour("bone", 4))
    for side, y0 in ((1, 2), (-1, -3)):
        put(4, y0, 3, colour(COAT, 0.2)) if shut else ember(b, hx + 4, hy + y0, hz + 3, colour("rust", 3.3))
        put(3, y0, 3, colour(COAT, 0.1))
        put(4, y0 - side, 4, colour(POINT, 3.0))  # a point over it
        for k, (x, z) in enumerate(((0, 4), (1, 4), (0, 5), (1, 5), (0, 6), (1, 6), (0, 7), (0, 8))):  # the ear
            for d in (0, 1) if z < 7 else (0,):
                at(x, y0 - side * d, z, 0.8 + 0.12 * z)
        put(1, y0 - side * 0, 5, colour("clay", 1.2))


def collar(b, p, q):
    """A band about a neck at p, on its way to q, a spike on it here and there."""
    n = [v - u for u, v in zip(p[:3], q[:3])]
    long = math.sqrt(sum(v * v for v in n))
    n = [v / long for v in n]
    r = p[3] + 0.6
    off = lambda x, y, z: abs(sum((c - u) * v for c, u, v in zip((x, y, z), p[:3], n)))
    band = lambda x, y, z, t, up, side: (1.5 + 0.8 * up, METAL) if off(x, y, z) < 0.75 else None
    tube(b, ((*p[:3], r), (*[u + 0.3 * v for u, v in zip(p[:3], n)], r)), band, power=2.4)
    for a in range(0, 360, 60):  # square to the neck
        s, c = math.sin(math.radians(a)), math.cos(math.radians(a))
        b.put(p[0] - s * n[2] * (r + 0.7), p[1] + c * (r + 0.7), p[2] + s * n[0] * (r + 0.7), colour("bone", 3.8))


def neck(b, p, at, r, face):
    """A neck from the shoulders to a head: what `faced` lays over it when all necks are there."""
    q = (at[0] + 0.5, at[1], at[2] + 0.5)
    mid = tuple(u + (v - u) * 0.55 for u, v in zip(p, q))
    tube(b, ((*p, 3.2), (*mid, r), (*q, 2.3)), lambda x, y, z, t, up, s: 1.2 - 0.3 * max(0, up) + 0.15 * t)
    return mid, q, at, face


def faced(b, mid, q, at, face):
    """Its collar and its head: how wide the jaws are, and whether the eyes are shut."""
    collar(b, (*mid, 2.4), q)
    head(b, round(at[0]), round(at[1]), round(at[2]) - 1, *face)


def limbs(b, lift, near, far):
    """The fore legs straight as posts, the hind ones bent like a spring; near and far: (fore, hind) steps."""
    for side, y, (fore, hind), dim in ((-1, 10, far, 0.35), (1, 20, near, 0)):
        y0 = y - (side < 0)
        tone = lambda x, y, z: (2.2 - dim + 0.05 * z, POINT) if z < 5 else (1.15 - dim * 0.8 + 0.02 * z)
        thigh = lambda x, y, z, t, up, s: 1.35 - dim - 0.15 * t
        tube(b, ((16.5, y + side * 0.5, 16 + lift, (3.6, 2.2, 4.6)), (17 + fore[0] * 0.3, y + side, 11 + lift, (2.4, 1.6, 2.6))), thigh)
        fx = 17 + fore[0]
        leg(b, ((16 + fore[0] * 0.4, y0, 11 + lift), (16 + fore[0] * 0.7, y0, 6 + fore[1]), (fx, y0, 1 + fore[1])), (3, 3, 2), tone)
        foot(b, fx, range(y0 - 1, y0 + 4), fore[1], 5, 1.9 - dim, claw=("bone", 3.2), fam=POINT, every=2)
        tube(b, ((7.5, y, 14.5 + lift, (4, 2.4, 4.4)), (10 + hind[0] * 0.3, y + side, 9.5 + lift, (2.6, 1.8, 2.8))), thigh)
        hx = 5 + hind[0]
        leg(b, ((9 + hind[0] * 0.4, y0, 8 + lift), (4 + hind[0] * 0.7, y0, 5.5 + hind[1]), (hx, y0, 1 + hind[1])), (3, 3, 2), tone)
        foot(b, hx, range(y0 - 1, y0 + 4), hind[1], 5, 1.9 - dim, claw=("bone", 3.2), fam=POINT, every=2)


def cerberus(pose):
    """lift, lean; the heads, near, middle and far: each (forward, side, up, gape); the feet, near and far; the tail. Or it lies
    (lying)."""
    if pose[0] == "lies":
        return lying(pose[1:])
    lift, lean, heads, near, far, wag = pose
    b = Body(COAT, 0.16)
    tail = ((5, 16, 16.5, 2.2), (2.5, 16 + wag * 0.3, 18.5, 1.6), (1.2, 16 + wag, 22, 1.1), (1.6, 16 + wag * 1.5, 25.5, 0.8))
    tube(b, [(x, y, z + lift, r) for x, y, z, r in tail], lambda x, y, z, t, up, s: 1.1 + 0.6 * t)
    trunk = ((7, 15.5, (3.4, 3.4, 3.6)), (11, 15, (3.2, 3.0, 3.0)), (15.5, 15.5, (4.2, 5.0, 5.2)), (18 + lean * 0.5, 16, (3.4, 4.8, 4.8)))
    tube(b, [(x, 16, z + lift, r) for x, z, r in trunk], coat)
    roots, places = ((16.5, 12.5, 18.5), (17, 16, 19.5), (16.5, 19.5, 18.5)), ((20.5, 6.5, 20), (21.5, 16, 24), (20.5, 25.5, 17))
    necks = [
        neck(b, (x + lean * 0.5, y, z + lift), (at[0] + one[0] + lean, at[1] + one[1], at[2] + one[2] + lift), 2.4, one[3:])
        for one, (x, y, z), at in zip(heads[::-1], roots, places)
    ]
    limbs(b, lift, near, far)
    for one in necks:
        faced(b, *one)
    return trim(b)


def lying(pose):
    """Full, it lies before its door like a sphinx, the fore legs before it: (breath, the heads as cerberus's, the tail)."""
    breath, heads, wag = pose
    b = Body(COAT, 0.16)
    tail = ((5, 16, 6, 2.0), (2.5, 17 + wag * 0.3, 3, 1.6), (3, 21 + wag * 0.5, 1.4, 1.3), (6, 25 + wag, 1.2, 1.0))
    tube(b, tail, lambda x, y, z, t, up, s: 1.1 + 0.2 * t)
    trunk = ((7, 6.5 - breath, (4.2, 5.4, 5.6)), (11, 6.5, (3.4, 4.6, 5.0 + breath)), (15.5, 7.5, (4.2, 5.4, 5.6)), (18, 8, (3.4, 5.0, 5.4)))
    tube(b, [(x, 16, z + breath, r) for x, z, r in trunk], coat)
    for side, y, dim in ((-1, 9, 0.35), (1, 21, 0)):  # the haunches folded, the fore legs along the ground
        tone = lambda x, y, z: (2.1 - dim + 0.05 * z, POINT) if x > 19 or z < 2 else 1.2 - dim
        thigh = lambda x, y, z, t, up, s: 1.35 - dim - 0.15 * t
        tube(b, ((6, y + side, 4.5, (3.8, 2.4, 4.2)), (10, y + side * 2, 2.6, (3.4, 2.0, 2.6))), thigh)
        foot(b, 9, range(y - (side < 0) * 2, y + 4 - (side < 0) * 2), 0, 6, 1.9 - dim, claw=("bone", 3.2), fam=POINT, every=2)
        leg(b, ((15, y, 5), (17, y, 1), (24, y, 1)), (3, 3, 2), tone)
        leg(b, ((17, y, 0), (24, y, 0)), (3, 3, 1), tone)
        foot(b, 24, range(y - 1, y + 4), 0, 4, 1.9 - dim, claw=("bone", 3.2), fam=POINT, every=2)
    necks = [
        neck(b, base, [u + v for u, v in zip(at, one)], 2.5, one[3:])
        for one, base, at in zip(heads[::-1], ((17, 13, 9), (17, 16, 11), (17, 19, 9)), ((20, 8, 5), (21, 16, 14), (20, 24, 5)))
    ]
    for one in necks:
        faced(b, *one)
    return trim(b)


def eats(near, mid, far, meat, wag, lift=-1):
    """The heads down at the meat: each (back, aside, up, gape) from where it bites."""
    at = ((-3.5, -3.5, -12), (-2.5, 0, -18.5), (-3.5, 3.5, -15))
    heads = tuple((a[0] - d[0], a[1] + d[1], a[2] + d[2] - lift, d[3]) for a, d in zip(at, (near, mid, far)))
    return (lift, 1, heads, ((-4, 0), (0, 0)), ((-3, 0), (1, 0)), wag, meat)


def flat(poses):
    """Poses told in one row of numbers: lift, lean, the four of the near head, the middle one and the far one, the feet, the tail."""
    return tuple((p[0], p[1], (p[2:6], p[6:10], p[10:14]), ((p[14], p[15]), (p[16], p[17])), ((p[18], p[19]), (p[20], p[21])), p[22]) for p in poses)


# It never sleeps: while one head rests the others look about, each at its own time.
IDLE = flat(standing((
    (0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
    (0, 0, 0, 1, 1, 0, 0, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1),
    (1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0),
    (1, 0, 1, 0, -1, 1, 0, 1, 0, 0, 0, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1),
)))
WALK = flat((
    (-1, 1, 1, 0, -1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 3, 0, -2, 1, -3, 1, 3, 0, 0),
    (0, 0, 0, 0, 0, 0, 1, 0, -1, 0, 0, 0, 0, 1, 1, 0, 0, 3, -1, 3, 1, 0, 1),
    (1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, -1, 0, -1, 0, 3, 1, 3, 2, -1, 0, 1),
    (-1, 1, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, -3, 1, 3, 0, 3, 0, -2, 1, 0),
    (0, 0, 0, 0, 0, 0, 1, 0, -1, 0, 0, 0, 0, 1, -1, 3, 1, 0, 1, 0, 0, 3, -1),
    (1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, -1, 0, 3, 2, -1, 0, -1, 0, 3, 1, -1),
))
# The three snap one after the other.
BITE = flat((
    (1, -3, -1, 0, 2, 2, -1, 0, 1, 1, 0, 0, 1, 0, -1, 0, 0, 0, -1, 0, 0, 0, 1),
    (0, 1, 1, 0, 0, 3, 0, 0, 2, 3, 0, 0, 1, 2, 2, 1, -1, 0, 3, 1, -1, 0, 2),
    (-2, 3, 0, 0, -2, 0, 0, 0, -4, 3, 0, 0, 1, 3, 3, 0, -2, 0, 4, 0, -2, 0, 2),
    (-2, 3, 0, 0, -2, 1, 0, 0, -3, 0, 0, 0, -2, 3, 3, 0, -2, 0, 4, 0, -2, 0, 1),
    (0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0),
))
# It bays: the heads are thrown up, and give tongue by turns.
BAY = flat((
    (0, -1, 0, 0, 1, 0, 0, 0, 1, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
    (1, -1, 0, 0, 2, 2, -1, 0, 3, 4, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1),
    (1, -1, -1, 0, 3, 4, -1, 0, 3, 2, 0, 0, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 2),
    (1, -1, -1, 0, 3, 2, -1, 0, 2, 0, -1, 0, 3, 4, 0, 0, 0, 0, 0, 0, 0, 0, 1),
    (1, -1, 0, 0, 2, 1, -1, 0, 3, 4, -1, 0, 3, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0),
    (0, 0, 0, 0, 1, 0, 0, 0, 1, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1),
))
# They tug at it by turns, and it goes to and fro between them.
EATS = meal(
    eats((0, 0, 0, 1), (0, 0, 0, 1), (0, 0, 0, 1), (0, 0, 0), 0),
    eats((1, 1, 1, 1), (0, 0, 0, 1), (0, 0, 0, 1), (0, 1, 0), 2),
    eats((2, 1, 2, 1), (0, 1, 0, 1), (0, 1, 0, 1), (-1, 1, 1), 3),
    eats((1, 1, 1, 0), (0, 0, 0, 1), (0, 0, 0, 1), (0, 1, 0), 2),
    eats((0, 0, 0, 0), (1, 0, 2, 1), (0, 0, 0, 1), (0, 0, 0), 0),
    eats((0, 0, 0, 1), (1, 0, 4, 1), (0, 0, 0, 1), (0, 0, 1), -1),
    eats((0, 0, 0, 1), (0, 0, 1, 0), (1, -1, 1, 1), (0, -1, 0), -2),
    eats((0, -1, 0, 1), (0, -1, 0, 0), (2, -1, 2, 1), (-1, -1, 1), -3),
)
# The outer heads rest on the paws and blink by turns; the middle one watches the door.
SATED = tuple(("lies", *pose) for pose in (
    (0, ((0, 0, 0, 0, 0), (0, 0, 0, 0, 0), (0, 0, 0, 0, 1)), 0),
    (0, ((0, 0, 0, 0, 0), (0, 0, 0, 0, 0), (0, 0, 0, 0, 1)), 1),
    (1, ((0, 0, 0, 0, 0), (0, 0, 1, 0, 0), (0, 0, 0, 0, 1)), 1),
    (1, ((0, 0, 0, 0, 1), (0, 1, 1, 0, 0), (0, 0, 0, 0, 0)), 0),
    (0, ((0, 0, 0, 0, 1), (0, 1, 0, 0, 0), (0, 0, 0, 0, 0)), -1),
    (0, ((0, 0, 0, 0, 1), (0, 0, 0, 0, 0), (0, 0, 0, 0, 0)), -1),
    (1, ((0, 0, 0, 0, 1), (0, -1, 1, 2, 0), (0, 0, 0, 0, 0)), 0),
    (1, ((0, 0, 0, 0, 0), (0, -1, 1, 0, 0), (0, 0, 0, 0, 1)), 0),
))
