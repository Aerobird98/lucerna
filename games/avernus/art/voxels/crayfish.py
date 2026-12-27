"""The blind crayfish of the lake shores: slender, pale as milk, with long thin claws. It lies flat with its claws shut before it, rears and
opens them, and shuts them on whatever is there. It sleeps with its claws and feelers folded back, and dead it lies on its back. It is
small enough to sit in a pool with a rim about it.
"""

import math

import numpy as np

from kit import ROUND, Body, slept, standing, trim

SHELL, JOINT = "hoar", "clay"
# How far forward and up it is, how much its front is raised, its claws (how far forward and how high the wrists are, and whether they
# are open), how far on it is in its walk (-1: it stands), where its feelers are, and whether it lies "over" or "asleep".
REST = (0, 1, False)
IDLE = standing(((0, 0, 0, REST, -1, 0, 0), (0, 0, 0, (0, 2, False), -1, 1, 0), (0, 0, 1, (0, 2, True), -1, 0, 0), (0, 0, 0, REST, -1, -1, 0)))
WALK = tuple((0, 0, 0, (i % 2, 2, i % 3 == 0), i, i % 2, 0) for i in range(6))
GRIP = (
    (-2, 0, 2, (-4, 6, True), -1, 2, 0),
    (0, 0, 2, (-2, 4, True), -1, 2, 0),
    (1, 0, 0, (0, 2, False), -1, 0, 0),
    (0, 0, 0, (0, 2, False), -1, 1, 0),
    (0, 0, 0, REST, -1, 0, 0),
)
FALL = (GRIP[0], (0, 3, 2, (-2, 5, True), -1, 2, 0), (0, 1, 0, (-2, 1, True), -1, 2, "over"), (0, -2, 0, (-2, 1, False), -1, 2, "over"))
ASLEEP = tuple((0, 5 <= i < 9, 0, (-6, 1, False), -1, 2, "asleep") for i in range(ROUND))
# Half how wide and how high it is at each x, from where the body is hinged to the snout.
BACK = {11: (4, 5), 12: (4, 6), 13: (5, 6), 14: (5, 6), 15: (4, 6), 16: (4, 5), 17: (3, 5), 18: (2, 4)}
# A claw as it is seen from above, the outer finger first: `a` its palm and fingers, `b` their tips.
OPEN = ("...aaaabb..", "..aaa...bb.", ".aaa.......", "aaa........", ".aaaa......", "..aaaabbb..")
SHUT = ("..aaaaabb.", "aaaaaaaabb", "..aaaaaab.")


def row(side, k):
    """The k-th row from the middle, on the near side (1) or the far one (-1)."""
    return 15 + k if side > 0 else 16 - k


def claw(b, side, x0, k0, z0, open_):
    """Two voxels high, with its wrist at x0: open and raised to the tip, or shut and turned in."""
    rows = OPEN if open_ else SHUT
    rise = lambda u: math.floor(0.25 * max(0, u)) if open_ else 0
    for r, u in np.ndindex(len(rows), len(rows[0])):
        if rows[r][u] == ".":
            continue
        y = row(side, k0 + (len(rows) - 1) // 2 - r - (0 if open_ else math.floor(0.12 * u)))
        for z in range(rise(u - 1), rise(u) + 2):  # (it holds on to what is before it)
            top = z == rise(u) + 1
            b.dot(x0 + u, y, z0 + z, *((2.3 + 0.4 * top, JOINT) if rows[r][u] == "b" else (3.1 + 0.6 * top + 0.03 * u, SHELL)))


def crayfish(pose):
    forward, up, rear, (reach, high, open_), step, sway, lies = pose
    b = Body(SHELL, 0.18)
    for i in range(5):  # the tail: three rings, a dark seam between them
        dark = 0.9 * (i % 2)
        b.slab(10 - i, 4 - i // 4, 1, 4 - i // 3, lambda x, y, z, far, dark=dark: 2.7 + 0.8 * far - dark * (far > 0.4))
    for k0, long_ in ((1, 4), (3, 4), (5, 3)):  # its fan, flat on the ground
        for side in (-1, 1):
            for q, w in np.ndindex(long_, 2):
                k = k0 + w + (max(0, q - 1) // 2 if k0 > 1 else 0)
                b.dot(6 - q, row(side, k), q < 2, 2.4 + 0.15 * q - 0.7 * (w == 1 and k0 < 5), JOINT)
    for x, (half, top) in BACK.items():
        up_ = (rear > 0 and x > 13) + (rear > 1 and x > 15)
        b.slab(x, half, 1, top + up_, lambda x, y, z, far: 2.5 + 1.3 * far - 1.0 * (x == 15 and far > 0.5))
    for i, side in np.ndindex(3, 2):
        side, x = 2 * side - 1, 10 + 3 * i
        go = 2 * math.pi * (step / 6 + i / 3 + side / 4)
        swing, lift = (1.5 * math.sin(go), math.cos(go) > 0.4) if step >= 0 else (0, 0)
        out = x + (i - 1) + swing  # the first pair is set back, the last forward
        knee = ((x + out) / 2, row(side, 6), 4)
        b.line(((x, row(side, 4), 2), knee, (out, row(side, 8), 3), (out, row(side, 8), lift)), 2.5 - 0.35 * (side < 0), JOINT)
    for side in (-1, 1):
        z = 4 + rear
        tip = ((2, 4, 1), (3, 7, 2), (0, 10, 2), (-7, 12, 1)) if sway > 1 else ((3, 2, 0), (7, 3 + sway, -1), (9, 2 + sway, -2))
        b.line([(18 + dx, row(side, k), z + dz) for dx, k, dz in ((0, 2, 0), *tip)], 3.3, JOINT)
        x, k = 18 + reach - open_, 8 + open_
        for w in (0, 1):
            b.line(((16, row(side, 4), 2 + rear + w), (16 + reach / 2, row(side, 7), high + w), (x, row(side, k), high + w)), 2.5, JOINT)
        claw(b, side, x, k, high, open_)
    trim(b)
    if lies == "asleep":
        slept(b)
    for part in (b.occ, b.rgb):
        if lies == "over":
            part[:, :, :9] = part[:, :, 8::-1].copy()
        part[:] = np.roll(part, (forward, up), (0, 2))
    return b
