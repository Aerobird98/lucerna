# A rat of the dungeon, not a mouse: an arched, bristling back, a long head
# carried low with bared incisors and red eyes, torn ears, clawed feet, a
# thick bare tail held up.
import math

from beast import meal
from kit import Body, colour, h, patched, standing

# lift, stretch (body longer and lower), head (dx, dz), fore feet dx, hind feet dx, the tail's wave in quarters of a turn
IDLE = standing(((0, 0, (0, 0), 0, 0, 0), (0, 0, (0, 1), 0, 0, 1), (0, 0, (1, 1), 0, 0, 2), (0, 0, (0, 0), 0, 0, 3)))
MOVE = (
    (0, 1, (1, 0), 2, 2, 0),
    (1, 0, (1, 0), 1, 1, 0.7),
    (1, -1, (0, 1), -1, -1, 1.3),
    (0, 1, (1, 0), -2, -2, 2),
    (1, 0, (1, 0), -1, -1, 2.7),
    (1, -1, (0, 1), 1, 1, 3.3),
)
BITE = (
    (1, -1, (-1, 2), -1, 0, 1),
    (1, 1, (3, 1), 2, -1, 2),
    (0, 1, (3, 0), 2, -2, 3),
    (0, 0, (1, 0), 0, 0, 0),
)


# It gnaws, quick and small, tugs once, and looks up.
EATS = meal(
    (0, 0, (1, -1), 1, 0, 0, (0, 0, 0)),
    (0, 0, (1, 0), 1, 0, 0.5, (0, 0, 0)),
    (0, 0, (1, -1), 1, 0, 1, (0, 0, 0)),
    (0, 1, (1, 0), 1, -1, 1.5, (-1, 0, 0)),
    (0, 0, (1, -1), 1, 0, 2, (0, 0, 0)),
    (0, 0, (1, 0), 1, 0, 2.5, (0, 0, 0)),
    (0, 0, (1, -1), 1, 0, 3, (0, 0, 0)),
    (1, 0, (0, 1), 1, 0, 3.5, (0, 0, 0)),
)


def rat(pose, fam="bone", bare="rust"):
    lift, stretch, (hdx, hdz), fore, hind, wave = pose
    b = Body(fam)
    x0, x1 = 9 - (stretch > 0), 17 + stretch  # the trunk's ends
    for x in range(x0, x1 + 1):  # an arch: highest behind the shoulders
        t = (x - x0) / (x1 - x0)
        top = 4 + round(3.4 * math.sin(math.pi * (0.15 + 0.75 * t))) - (stretch > 0) + (stretch < 0) + lift
        half = 3 if 0.2 < t < 0.8 else 2
        for y in range(15 - half + 1, 16 + half):
            for z in range(1 + lift, top + 1):
                side = y in (15 - half + 1, 15 + half)
                if side and (z == top or z == 1 + lift):
                    continue
                tone = 0.9 + 1.3 * (z == 1 + lift) + 0.4 * t + (0.5 if side else 0) - 0.3 * (z == top)
                b.dot(x, y, z, tone, patched(fam, x - x0, y, z - lift))
        if (x - x0) % 2 == 0 and 0.1 < t < 0.9:  # hackles: dark bristles down the spine
            for y in (15, 16):
                b.put(x, y, top + 1, colour("dusk", 0.6 + 0.4 * h(x, y, 0)))
            if (x - x0) % 4 == 0:
                b.put(x, 15, top + 2, colour("dusk", 0.4))
    hx, hz = x1 + 1 + hdx, 2 + lift + hdz  # the head: long, heavy at the brow
    for i, (half, zs) in enumerate(
        (
            (2, (0, 1, 2, 3, 4)),
            (2, (0, 1, 2, 3, 4)),
            (2, (0, 1, 2, 3)),
            (1, (1, 2, 3)),
            (1, (1, 2)),
            (0, (1, 2)),
            (0, (1, 2)),
        )
    ):
        for y in range(15 - half, 17 + half):
            for z in zs:
                if half == 2 and y in (13, 18) and z in (0, 4):
                    continue
                b.dot(hx + i, y, hz + z, 1.4 + 0.25 * i + (0.7 if z == zs[0] else 0) - 0.5 * (z == zs[-1]), patched(fam, i + 9, y, z))
    for x in range(x1 - 1, hx + 1):  # the neck keeps head and trunk together
        for y in (15, 16):
            for z in range(min(hz, 2 + lift), hz + 3):
                b.dot(x, y, z, 1.5)
    for y in (15, 16):
        b.put(hx + 7, y, hz + 2, colour(bare, 1.9))  # the nose
        b.put(hx + 6, y, hz, colour("bone", 4.0))
        b.put(hx + 6, y, hz - 1, colour("bone", 3.6))  # incisors, bared
    for x in (hx + 2, hx + 3, hx + 4):  # the lower jaw, a dark gape above it
        for y in (15, 16):
            b.dot(x, y, hz, 1.9 if x < hx + 4 else 2.3)
    for y in (13, 18):
        b.put(hx + 2, y, hz + 3, colour("rust", 3.4))
        b.put(hx + 2, y, hz + 4, colour("dusk", 0.3))  # red eyes under a dark brow
    for y0, torn in ((12, False), (18, True)):  # ears: standing plates, the near one torn
        for y in (y0, y0 + 1):
            for z in (4, 5, 6, 7):
                if z == 7 and (y in (12, 19) or torn):
                    continue
                if torn and z == 6 and y == 18:
                    continue
                b.put(hx, y, hz + z, colour(bare, 1.5 + 0.25 * (z - 4)) if z > 4 else b.skin(hx, y, z, 1.4))
    for fx, ys in (
        (x1 - 1 + fore, (14, 14)),
        (x1 - 1 - fore, (17, 17)),
        (x0 + 2 + hind, (17, 17)),
        (x0 + 2 - hind, (14, 14)),
    ):
        for y in ys[:1]:  # feet: small, bare
            b.limb(((fx - (fx - (x1 if fx > 13 else x0 + 2)) * 0.6, 1 + lift), (fx, 0)), (y,), 1.7, 1, bare)
            b.put(fx + 1, y, 0, colour(bare, 2.0))
            b.put(fx + 2, y, 0, colour("bone", 3.6))
    px, pz = x0 + 0.4, 3 + lift  # the tail: thick at the root, up and over in a hook
    for kk in range(14):
        ang = 2.4 - 0.16 * kk + 0.35 * math.sin(wave * math.pi / 2 + kk * 0.6)  # from up-and-back to hanging
        nx, nz = px + math.cos(ang), max(0, pz + math.sin(ang))
        for qx, qz in ((nx, pz), (nx, nz)):
            for y in (15, 16) if kk < 5 else (15,):
                b.put(qx, y, qz, colour(bare, 2.1 - 0.06 * kk + 0.3 * h(kk, y, 0)))
        px, pz = nx, nz
    return b
