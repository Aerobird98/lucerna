# A cave troll in the 32-voxel cell: a hunched hill of a back higher than the
# head, no neck, a long drooping nose over an underbite with tusks, flap ears,
# arms as long as the body that walk on their fists, short bent legs.
# Same rules as the jackal and the goblin: cut boxes, one family in many
# steps, a pose is a few numbers, every frame one piece.
import math

import numpy as np

from kit import colour, h, solid, standing

GROW = 0.2

# lift, lean, head drop, near foot (dx, up), far foot (dx, up), near fist (x, up), far fist (x, up)
IDLE = standing(
    (
        (0, 0, 0, (0, 0), (0, 0), (8, 0), (21, 0)),
        (1, 0, 0, (0, 0), (0, 0), (8, 0), (21, 0)),
        (2, 0, -1, (0, 0), (0, 0), (9, 1), (21, 0)),
        (2, 0, -1, (0, 0), (0, 0), (9, 1), (21, 1)),
        (1, 1, 0, (0, 0), (0, 0), (9, 0), (22, 2)),
        (1, 1, 1, (0, 0), (0, 0), (9, 0), (22, 1)),
        (0, 2, 2, (0, 0), (0, 0), (8, 0), (22, 0)),
        (0, 1, 1, (0, 0), (0, 0), (8, 0), (22, 0)),
    )
)
WALK = (
    (0, 2, 0, (-3, 1), (3, 0), (21, 0), (13, 1)),
    (1, 1, 2, (-1, 3), (1, 0), (18, 0), (15, 5)),
    (2, 0, 1, (2, 2), (-1, 0), (14, 0), (20, 4)),
    (0, 2, 0, (3, 0), (-3, 1), (11, 1), (23, 0)),
    (1, 1, 2, (1, 0), (-1, 3), (14, 5), (20, 0)),
    (2, 0, 1, (-1, 0), (2, 2), (18, 4), (16, 0)),
)
HIT = (
    (3, -2, -1, (-1, 0), (0, 0), (21, 23), (24, 26)),
    (0, 3, 2, (2, 0), (0, 0), (24, 7), (27, 9)),
    (0, 4, 3, (3, 0), (0, 0), (24, 0), (27, 0)),
    (0, 2, 1, (1, 0), (0, 0), (17, 0), (23, 0)),
)


def troll(pose, fam="slate", growth="moss"):
    lift, lean, drop, nfoot, ffoot, nfist, ffist = pose
    n = 32
    rgb = np.zeros((n, n, n, 3), dtype=np.uint8)
    occ = np.zeros((n, n, n), dtype=bool)
    j = lambda x, y, z: h(int(x), int(y), int(z)) * 0.18

    def put(x, y, z, c):
        x, y, z = int(round(x)), int(round(y)), int(round(z))
        if 0 <= x < n and 0 <= y < n and 0 <= z < n:
            occ[x, y, z] = True
            rgb[x, y, z] = c

    def skin(x, y, z, t):
        return colour(fam, min(4, max(0, t + j(x, y, z))))

    def limb(points, ys, t0, thick):
        for (xa, za), (xb, zb) in zip(points, points[1:]):
            steps = int(2 * max(abs(xb - xa), abs(zb - za))) + 1
            for i in range(steps + 1):
                t = i / steps
                x = xa + (xb - xa) * t
                z = za + (zb - za) * t
                for dx in range(thick):
                    for y in ys:
                        put(x + dx, y, z, skin(x, y, z, t0 + (0.5 if y in (ys[0], ys[-1]) and y in (7, 24) else 0)))

    # legs: short, bent, three thick; long dark feet
    for ys, (dx, up) in (((18, 19, 20), nfoot), ((11, 12, 13), ffoot)):
        limb(((9, 8 + lift), (11 + dx * 0.5, 4 + up), (9 + dx, 1 + up)), ys, 1.5, 3)
        for x in range(6):
            for y in ys:
                put(9 + dx + x, y, up, skin(x, y, 0, 0.8))
                if x < 4:
                    put(9 + dx + x, y, up + 1, skin(x, y, 1, 1.2))

    # trunk: slices that climb forward into the hump; boxes with the corners cut
    def centre(z):
        t = (z - 6) / 17
        return 9.0 + 8 * t + lean * t, t

    for z in range(6, 24):
        cx, t = centre(z)
        hx = 3.0 + 2.2 * math.sin(math.pi * t) - (1.5 if t > 0.92 else 0.7 if t > 0.8 else 0)
        hy = 3.5 + 3.2 * t - (2.5 if t > 0.92 else 1 if t > 0.8 else 0)
        for x in range(int(cx - hx), int(cx + hx) + 1):
            for y in range(8, 24):
                ax, ay = abs(x + 0.5 - cx - 0.5) / hx, abs(y - 15.5) / hy
                if ax > 1 or ay > 1 or ax**4 + ay**4 > 1.2:
                    continue
                front = (x - (cx - hx)) / (2 * hx)
                tone = 1.0 + 2.0 * front * (1 - 0.7 * t)
                c = skin(x, y, z, tone)
                if front > 0.75 and abs(y - 15.5) < 3.5 and t < 0.6:
                    c = colour("bone", 2.4 + j(x, y, z))  # the pale belly
                elif (front < 0.6 or t > 0.78) and t > 0.4 and h(x // 2, y // 2, z // 2 + 40) > GROW:
                    c = colour(growth, 1.6 + 0.5 * h(x * 3, y, z) + 1.2 * front)  # growth on the back
                put(x, y, z + lift, c)
    for z in range(11, 21, 3):  # knobs down the spine
        cx, t = centre(z)
        bx = cx - (3.0 + 2.2 * math.sin(math.pi * t))
        for y in (15, 16):
            put(bx - 1, y, z + lift, colour("bone", 1.0))
            put(bx - 1, y, z + lift + 1, colour("bone", 1.6))
            put(bx, y, z + lift, colour("bone", 1.0))
            put(bx, y, z + lift + 1, colour("bone", 1.2))
    # head: low on the chest, no neck
    hz = 11 + lift - drop
    ox = round(lean * 0.6)
    for x in range(17, 25):
        for y in range(12, 20):
            for z in range(0, 7):
                edge = (y in (12, 19)) + (x == 24) + (z in (0, 6))
                if edge >= 2:
                    continue
                t = 1.2 + 0.2 * (x - 17) if z == 6 else 2.9 if x == 24 else 2.1
                put(x + ox, y, hz + z, skin(x, y, z, t))
    for y in range(13, 19):
        put(24 + ox, y, hz + 5, skin(0, y, 0, 0.9))  # the brow
    for y in (13, 18):
        put(24 + ox, y, hz + 4, colour("rust", 4.0))  # small eyes
    for x in range(19, 27):  # the jaw, an underbite
        for y in range(11, 21):
            for z in (-1, 0, 1):
                edge = (y in (11, 20)) + (x == 26) + (z == -1)
                if edge >= 2 or (z == 1 and x < 25):
                    continue
                put(x + ox, y, hz + z, skin(x, y, z, 2.6 if z < 1 else 3.1))
    for y in range(13, 19):
        put(25 + ox, y, hz + 1, skin(0, y, 0, 0.3))  # the mouth's dark
    for y in (12, 19):
        put(26 + ox, y, hz + 2, colour("bone", 4.0))
        put(26 + ox, y, hz + 1, colour("bone", 3.4))  # tusks
    for x, zs in ((25, (2, 3, 4, 5)), (26, (1, 2, 3, 4)), (27, (0, 1, 2, 3)), (28, (0, 1))):  # the nose droops
        for y in (15, 16):
            for z in zs:
                put(x + ox, y, hz + z, skin(x, y, z, 2.7 + 0.3 * (x - 25)))
    for s_, y0 in ((-1, 11), (1, 20)):  # flap ears, hanging
        for k in range(3):
            y = y0 + s_ * k
            for x in (19, 20, 21):
                for z in ((2, 3, 4), (1, 2, 3), (1, 2))[k]:
                    if x == 21 and k == 2:
                        continue
                    put(x + ox, y, hz + z, skin(x, y, z, 2.3 - 0.4 * k) if k < 2 else colour("plum", 1.6))
    # arms: from the top of the shoulders down to the fists
    sx, sz = centre(19)[0] + 1, 19 + lift
    for ys, (fx, up) in (((23, 24, 25), nfist), ((6, 7, 8), ffist)):
        raised = up > 12
        elbow = (sx + 1, sz + 5) if raised else ((sx + fx) / 2 - 2, 11 + up * 0.5 + lift * 0.5)
        inner = ys if raised else (ys[:2] if ys[0] > 15 else ys[1:])
        limb(((sx, sz), elbow), inner, 1.9, 3)
        limb((elbow, (fx, 3 + up)), inner, 2.3, 3)
        for y in (22, 23, 24) if ys[0] > 15 else (7, 8, 9):  # a shoulder lump joins arm and trunk
            for x in range(-1, 4):
                for z in range(-2, 2):
                    if (x in (-1, 3)) + (z in (-2, 1)) + (y in (24, 7)) >= 2:
                        continue
                    put(sx + x, y, sz + z, skin(x, y, z, 1.4 + 0.3 * (z + 2)))
        yy = (22, 23, 24, 25) if ys[0] > 15 else (6, 7, 8, 9)
        for x in range(4):
            for y in yy:
                for z in range(4):
                    put(fx + x, y, up + z, skin(x, y, z, 2.6 if z >= 2 else 1.2 + 0.4 * (x == 3)))
    # the shoulders reach the trunk
    return solid(occ, rgb)
