# What shuts a doorway: a door made otherwise in each style, and one that is barred and locked, the same in all.
import itertools
import math

import numpy as np

from tiles import G, H, HIGH, IRON, SPRING, WOOD, Tile


def hung(face, cap, deep=2, two=False, plain=SPRING):
    """What shuts a doorway, near the face of it the camera sees (it never sees the other one). `face(u, z)` tells of a place of it how
    far it stands out, its tone and its family, or None for a gap; it goes in as `deep`. Shut, or swung back: as one along the side of
    the passage that the camera looks on, or as `two` leaves along both. In a wall cut low, or with someone in it, so much of it stands
    that one sees which it is, with a `cap` on top. An eye among the walls sees a `high` one, from both sides: it is drawn out where it
    is `plain`, hangs in the middle, and is so thick that both its faces are in the light."""

    def made(open_=False, low=False, high=False):
        def f(seed=0):
            spring = HIGH if high else SPRING
            t = Tile(seed, max(H, G + spring + 11))
            for u, z in itertools.product(range(-10, 11), range(spring + 11)):
                within = z <= spring or (u + 0.5) ** 2 + (z - spring) ** 2 <= 10.5**2
                got = face(u, max(min(z, plain), z - spring + SPRING)) if within else None
                if not got or (two and open_ and u == 0):
                    continue
                out, tone, fam = got
                for d in range(-1, 1) if two and open_ else range(-deep - high, out + 1):
                    if not open_:
                        x, y = 16 + u, (17 if high else 25) + d
                    elif two:
                        x, y = (6 + d if u < 0 else 25 - d), 16 + abs(u)
                    else:
                        x, y = 7 + d, 16 - u
                    t.put(x, y, G + z, tone, fam, 0.15)
            if low:
                t.occ[:, :, G + 15 :] = False
                for x, y in np.argwhere(t.occ[:, :, G + 14]):
                    t.put(x, y, G + 14, *cap, 0.1)
            return t

        return f

    return made


def planks(u, z, base, fam, fitting):
    """Upright planks under two straps of iron, with studs in them."""
    if z in (4, 5, 19, 20):
        return (2, *fitting) if (u + 10) % 5 == 2 else (1, 1.3 if fam == WOOD else 2.6, IRON)
    return 1, base - 0.6 * ((u + 10) % 5 == 0) + 0.02 * z, fam


def oak(u, z):
    """The halls': oak, with a ring to pull at."""
    return (2, 3.0, "gold") if max(abs(u - 6), abs(z - 12)) == 1 else planks(u, z, 1.7, WOOD, (3.2, IRON))


def iron(u, z):
    """One that is barred: the same everywhere, for one looks for its key."""
    if 4 <= u <= 8 and 9 <= z <= 14:
        return (2, 0.6, IRON) if u == 6 and z in (11, 12) else (2, 3.0, "gold")
    return planks(u, z, 1.6, IRON, (2.6, "gold"))


def slab(u, z):
    """The crypt's: one pale stone in a frame that stands out, and two rings of bronze that hang on it."""
    a, b = abs(u) - 4, z - 11
    if max(abs(a), abs(b)) == 2 and abs(a) + abs(b) < 4:
        return 2, 1.95 + 0.14 * b, "gold"
    if a == 0 and b == 3:
        return 2, 1.3, "gold"
    rim = max(abs(u) - 7, math.hypot(u, z - 16) - 7.5 if z > 16 else -9, 2 - z)
    if rim >= 0:
        return 1, 2.45 - 0.5 * (rim > 1.5) + 0.01 * z, "grave"
    return 0, 1.85 - 0.35 * (rim > -1.2) + 0.012 * z, "grave"


LOGS = (
    (-10, 15, 1.35),
    (-6, 21, 1.65),
    (-2, 25, 1.45),
    (2, 22, 1.7),
    (6, 18, 1.4),
)  # where each begins, how high it is, its tone


def logs(u, z):
    """The cave's: five logs as they were cut, tied with rope."""
    k = min(4, (u + 10) // 4)
    first, high, tone = LOGS[k]
    side = u in (first, first + 3 + (k == 4))
    if z > high:
        return None
    if z in (5, 6, 14, 15):
        return 2 - side, 2.35 - 0.6 * (z in (5, 14)) - 0.6 * side, "bone"
    knot = (k, z) in ((1, 10), (3, 18), (0, 10), (4, 11), (2, 20)) and u - first in (1, 2)
    return 1 - side, 2.8 if z == high else tone - 0.7 * side - 0.7 * knot + 0.015 * z, WOOD


def boards(u, z):
    """The ruin's: weathered boards that hang askew from one hinge, one of them broken off, and a patch nailed across."""
    a = math.radians(6)  # about the upper hinge at the left
    p, q = (u + 10) * math.cos(a) - (z - 20) * math.sin(a), (u + 10) * math.sin(a) + (z - 20) * math.cos(a) + 20
    off = q - 8.5 - 0.42 * (p - 10)  # from the middle of the patch
    if abs(off) < 2.1 and 2 < p < 19:
        nail = abs(off) < 0.6 and round(p) in (4, 17)
        return (2, 0.9, IRON) if nail else (2, 2.3 - 0.45 * (off < -1), WOOD)
    k = min(4, int(p // 4))
    if p < 0 or p > 20.5 or not (0.5, 1.5, 3, 0, 1)[k] <= q <= (24, 24, 17, 25, 25)[k]:
        return None
    if 19 <= q < 21 and p < 11:
        return 1, 1.55 + 0.3 * (int(p) % 4 == 1), "rust"
    return 0, (1.75, 2.0, 1.6, 1.95, 1.7)[k] - 0.7 * (p % 4 < 1) + 0.02 * q, "drift"


CUTS = {"": {}, "low": dict(low=True), "high": dict(high=True)}  # how a door is made, and what that is named
BARRED = hung(iron, (2.4, IRON), 0, True)
DOORS = {
    "halls": hung(oak, (2.4, WOOD), 0, True),
    "crypt": hung(slab, (2.7, "grave")),
    "cave": hung(logs, (2.8, WOOD), plain=13),
    "ruin": hung(boards, (2.7, "drift"), plain=14),
}
