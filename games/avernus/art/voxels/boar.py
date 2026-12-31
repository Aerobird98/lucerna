"""The boar of the ruins in the 32-voxel cell, in its winter coat: a wedge, high at the shoulders and slim behind, with a head that is a
third of it and carried low. It is near black, the tips of its hair pale, a saw of bristles along the back, its legs thin and dark, and
two tusks stand out from the jaw. It roots about, sleeps on its belly in the mud, and strikes with a toss of its head."""

import math

from beast import meal
from kit import N, ROUND, Body, colour, h, standing, trim

TRUNK = ((2, 3, 10, 14), (4, 4, 9, 16), (9, 5, 8, 17), (13, 6, 7, 20), (16, 6, 8, 21), (18, 5, 9, 19))  # x: half as wide, from where up to where
HEAD = ((0, 4, 0, 9), (3, 4, -2, 8), (6, 3, -3, 4), (9, 2, -4, 1), (11, 2, -4, 0))  # the same, from the nape on
NAPE = 18, 8  # x, and how high the foot of it is
LEG, HOOF = 0.35, 0.1


def between(rows, x):
    """What the rows say at x, the straight way from one to the next."""
    for one, two in zip(rows, rows[1:]):
        if one[0] <= x <= two[0]:
            t = (x - one[0]) / (two[0] - one[0])
            return [math.floor(u + (v - u) * t + 0.5) for u, v in zip(one[1:], two[1:])]


def hide(x, y, z, up):
    """Dark, darkest along the back and at the rump, with pale tips to the hair of the flanks."""
    t = 1.45 - 1.05 * up + 0.35 * min(1, x / 20) - (0.35 if up < 0.15 else 0)
    return t + 0.9 if up > 0.3 and h(x, y // 2, z + 7) > 0.3 else t


def leg(b, joints, y, near):
    """Thin and dark through (x, z) joints from the body down, the hoof pale at its edge."""
    dim = 0 if near else 0.25
    b.limb(joints, (y, y + 1), lambda x, y, z: LEG + 0.07 * z - dim)
    x, z = joints[-1]
    for dx in range(3):
        for dy in range(2):
            b.dot(x + dx, y + dy, z, HOOF if dx < 2 else 0.9, "slate")


def head(b, z0, tilt, ears=5, shut=False, sag=0):
    """z0: how high its nape is; tilt: how far a voxel of it goes up for one ahead; ears: how high they stand, 0 for laid back."""
    at = lambda x: (x - NAPE[0], [v + z0 for v in between(HEAD, x - NAPE[0])[1:]], between(HEAD, x - NAPE[0])[0])
    for x in range(NAPE[0], NAPE[0] + HEAD[-1][0] + 1):
        k, (low, high), half = at(x)
        k /= HEAD[-1][0]
        up = math.floor(tilt * (x - NAPE[0]) + 0.5)
        for z in range(low, high + 1):
            wide = half - {high: 1 if k > 0.55 else 2, high - 1: 0 if k > 0.55 else 1, low: 1}.get(z, 0)
            u = (z - low) / (high - low)
            t = 1.5 + 0.8 * k - 0.9 * (u > 0.72) - 0.6 * (k < 0.12) + 0.6 * (0.2 < k < 0.5 and u < 0.4)
            for y in range(N // 2 - wide, N // 2 + wide):
                b.dot(x, y, max(0, z + up), t + 0.4 * (h(x, y, z) > 0.32))
    tip = NAPE[0] + HEAD[-1][0]
    rise = lambda x: math.floor(tilt * (x - NAPE[0]) + 0.5)
    _, (low, high), half = at(tip)
    for y in range(N // 2 - half, N // 2 + half):  # the disc it digs with
        for z in range(low, high + 1):
            if (y in (N // 2 - half, N // 2 + half - 1)) + (z in (low, high)) < 2:
                b.dot(tip + 1, y, max(0, z + rise(tip)), 2.0 + 0.2 * (z - low), "clay")
    for y in (14, 17):
        b.put(tip + 1, y, max(0, low + (high - low + 1) // 2 + rise(tip)), colour("plum", 0.3))
    ex = NAPE[0] + 5  # the eye, small and high, and a dark brow over it
    _, (_, top), half = at(ex)
    for y in (N // 2 - half, N // 2 - 1 + half):
        z = top - 3 + rise(ex)
        b.dot(ex, y, z, 0.2) if shut else b.put(ex, y, z, colour("rust", 3.6))
        for dx in range(-1, 2):
            b.dot(ex + dx, y, z + 1, 0.2)
    ax = NAPE[0] + 3  # broad ears that stand up and out at the corners of the skull, pale within, or laid back
    _, (_, top), half = at(ax)
    rows = ((0, 2), (0, 3), (0, 3), (1, 3), (1, 2))[:ears] or ((0, 2), (0, 3), (1, 3), (1, 2))
    for way in (-1, 1):
        for k, (one, two) in enumerate(rows):
            for w in range(one - (k == 0), two + 1):
                y = N // 2 + half - 2 + w if way > 0 else N // 2 - half + 1 - w
                back = 0 if ears else k
                z = top - 2 + rise(ax) + (k if ears else k // 2)
                b.dot(ax - back - 1, y, z, 0.3)
                inner = 0 < k and w == one + 1
                b.dot(ax - back, y, z, 2.5 if inner else 0.55, "clay" if inner else None)
    for way in (-1, 1):  # the tusks: out of the lower jaw, up and a little ahead
        points = [
            (tip - 3 + dx, N // 2 - 1 + half0 + dy if way > 0 else N // 2 - half0 - dy, max(0, low + rise(tip - 3) + dz))
            for half0 in (HEAD[-1][1],)
            for dx, dy, dz in ((0, -1, 1), (0, 2, 1), (1, 2, 3), (1, 2, 5))
        ]
        b.line(points, 3.4, "bone")


def bristles(b, back, mane):
    """Along the middle of its back, which is so high at x, and over its nape: a saw, no wall, highest over the shoulders. `mane`: how high
    they stand, in tenths."""
    for x in range(4, 21):
        k = (x - 4) / 16
        tall = max(1, round(math.sin(math.pi * k**1.5) * mane / 10 * (1, 0.6, 0.85)[x % 3]))
        for z in range(tall):
            for y in (15, 16):
                b.dot(x - z // 2, y, back(x) + z, 2.6 if z == tall - 1 else 0.25)


def fours(lift, pitch, nape, tilt, mane, ears, tail, *feet):
    """On its feet. lift, pitch: how high its trunk is and how far it leans back; nape, tilt: how high its head is and how far it looks up;
    mane: how high the bristles stand. feet: where each is, (dx, up): the near fore one, the far one, the near hind one, the far one."""
    b = Body("bone", 0.32)
    rise = lambda x: lift + math.floor((x - 9) * pitch + 0.5)
    for x in range(TRUNK[0][0], TRUNK[-1][0] + 1):  # flat sides, the back a ridge
        half, low, high = between(TRUNK, x)
        for z in range(low, high + 1):
            wide = half - {high: 4, high - 1: 2, high - 2: 1, low: 2, low + 1: 1}.get(z, 0)
            for y in range(N // 2 - max(1, wide), N // 2 + max(1, wide)):
                b.dot(x, y, z + rise(x), hide(x, y, z, (z - low) / (high - low)))
    head(b, NAPE[1] + rise(NAPE[0]) + nape, tilt, ears)
    over = lambda x: between(HEAD, x - NAPE[0])[2] + math.floor(tilt * (x - NAPE[0]) + 0.5)
    bristles(b, lambda x: between(TRUNK, x)[2] + rise(x) if x <= TRUNK[-1][0] else NAPE[1] + rise(NAPE[0]) + nape + over(x), mane)
    x, z = TRUNK[0][0], TRUNK[0][3] - 2 + rise(TRUNK[0][0])  # a thin tail with a tassel, up as it runs
    path = ((0, 0), (-1, 0), (-2, 1), (-2, 3)) if tail else ((0, 0), (-1, 0), (-1, -2), (-2, -3), (-2, -4))
    b.line([(x + dx, 16, z + dz) for dx, dz in path], 0.4)
    b.dot(x + path[-1][0], 15, z + path[-1][1], 0.2)
    b.dot(x + path[-1][0], 15, z + path[-1][1] + 1, 0.2)
    for near, y, (fore, hind) in ((True, 19, feet[::2]), (False, 11, feet[1::2])):
        o = 0 if near else 2
        x = 14 + o
        knee = (x + (fore[0] + 1) // 2, max(5, 4 + fore[1]))
        leg(b, ((x, 9 + rise(x)), knee, (x + fore[0], fore[1])), y, near)
        x = 4 + o // 2
        hock = (x - 1 + hind[0] // 2, max(4, 3 + hind[1]))
        leg(b, ((x, 9 + rise(x)), (x + 1 + hind[0] // 2, max(6, 6 + hind[1])), hock, (x - 1 + hind[0], hind[1])), y, near)
    for cx, cz, r, t in ((5, 9, 3.4, 0.15), (15, 10, 3.6, 0.3)):  # the ham and the shoulder stand out a little
        for x in range(max(TRUNK[0][0], cx - 4), min(TRUNK[-1][0], cx + 4) + 1):
            half, low, high = between(TRUNK, x)
            for z in range(4, high - 1):
                if abs((x - cx) / r) ** 2.6 + abs((z - cz) / (r + 1)) ** 2.6 < 1:
                    for y in (15 + half, 16 - half):
                        b.dot(x, y, z + rise(x), hide(x, y, z, 0.45 - t))
    return trim(b)


def asleep(breath):
    """Down on its belly, the legs under it, the chin on the ground. All others who sleep are a step darker, but this one does so in mud,
    which is as dark: there it is known by the pale tips of its bristles and by its pale face."""
    b = Body("bone", 0.32)
    for x in range(TRUNK[0][0], TRUNK[-1][0] + 1):
        half, low, high = between(TRUNK, x)
        high += breath * (6 < x < 17) - 7
        for z in range(high + 1):
            wide = half + 1 - {high: 4, high - 1: 2, high - 2: 1}.get(z, 0)
            for y in range(N // 2 - max(1, wide), N // 2 + max(1, wide)):
                b.dot(x, y, z, hide(x, y, z, z / high))
    head(b, 4, 0, 3, shut=True)
    over = lambda x: 4 + between(HEAD, x - NAPE[0])[2]
    bristles(b, lambda x: 1 + (between(TRUNK, x)[2] - 7 + breath * (6 < x < 17) if x <= TRUNK[-1][0] else over(x)), 30)
    for x0, y in ((13, 21), (13, 9), (3, 21), (3, 9)):  # a foot shows at each corner
        for dx in range(5):
            for dy in range(2):
                b.dot(x0 + dx, y + dy, 0, HOOF + 0.3 * (dx < 3))
    return trim(b)


def boar(pose):
    """A pose is which of these it is, and what that takes."""
    figure, *how = pose
    return figure(*how)


STILL = ((0, 0), (0, 0), (0, 0), (0, 0))
IDLE = [  # it roots in the ground, and looks up now and then
    (fours, *how)
    for how in standing(
        (
            (0, 0, -1, -0.25, 40, 5, False, *STILL),
            (0, 0, -1, -0.35, 40, 5, False, *STILL),
            (0, 0, -1, -0.2, 40, 4, False, *STILL),
            (0, 0, 0, 0.05, 42, 5, False, *STILL),
        )
    )
]


def trots(at):
    """Where a foot is at a sixth of the walk: three on the ground, going back under the body, three in the air."""
    return ((3, 0), (0, 0), (-3, 0), (-2, 2), (1, 3), (3, 2))[at % 6]


WALK = [  # the feet across from each other go together
    (fours, (0, 1, 0)[t % 3], 0, (0, -1, 0)[t % 3], -0.05, 42, 5, True, trots(t), trots(t + 3), trots(t + 3), trots(t)) for t in range(6)
]
STRIKE = (  # down, and up with all its neck
    (fours, 0, -0.08, -2, -0.35, 46, 0, True, (0, 0), (0, 0), (-1, 0), (-1, 0)),
    (fours, 0, 0, 0, 0.35, 50, 0, True, (3, 0), (2, 0), (-2, 0), (-1, 0)),
    (fours, 1, 0.08, 1, 0.6, 50, 0, True, (4, 2), (3, 0), (-2, 0), (-2, 0)),
    (fours, 0, 0, 0, 0.3, 46, 0, True, (2, 0), (2, 0), (-1, 0), (-1, 0)),
    (fours, 0, 0, 0, 0, 44, 4, False, *STILL),
)
EATS = meal(*(  # it pushes the meat before its snout, and tosses it
    (fours, 0, pitch, nape, tilt, mane, ears, tail, *STILL, pull)
    for pitch, nape, tilt, mane, ears, tail, pull in (
        (-0.08, -2, -0.35, 40, 4, False, (0, 0, 0)),
        (-0.08, -2, -0.40, 41, 4, False, (0, 0, 0)),
        (-0.06, -1, -0.30, 42, 5, True, (-1, 0, 1)),
        (-0.04, -1, -0.20, 43, 5, True, (-1, 0, 2)),
        (-0.04, -1, -0.20, 43, 5, True, (-1, 0, 2)),
        (-0.06, -1, -0.30, 42, 5, False, (-1, 0, 1)),
        (-0.08, -2, -0.35, 41, 4, False, (0, 0, 0)),
        (-0.08, -2, -0.40, 40, 3, False, (0, 0, 0)),
    )
))
ASLEEP = [(asleep, 5 <= t < 10) for t in range(ROUND)]
