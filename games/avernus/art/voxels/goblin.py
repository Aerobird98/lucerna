# A goblin in the 32-voxel cell, by the rules found on the jackal: cut boxes,
# limbs of two voxels, one colour family running in many steps, one accent;
# a pose is a few numbers. Slow, strong, hunched: a big head carried low and
# forward, long arms, short bowed legs, a club.
import math

import numpy as np

from kit import colour, h, patched, solid, standing

# lift, lean, head drop, far foot (dx, up), near foot (dx, up), near hand dx, club angle (degrees from upright, forward)
IDLE = standing(
    (
        (0, 0, 0, (0, 0), (0, 0), 0, 20),
        (0, 0, 1, (0, 0), (0, 0), 0, 26),
        (1, 1, 1, (0, 0), (0, 0), 1, 32),
        (1, 0, 0, (0, 0), (0, 0), 0, 26),
    )
)
WALK = (
    (0, 2, 1, (4, 0), (-3, 1), -3, 5),
    (1, 1, 2, (2, 0), (-1, 3), -1, 15),
    (2, 0, 0, (-1, 0), (3, 2), 2, 35),
    (0, 2, 1, (-3, 1), (4, 0), 4, 45),
    (1, 1, 2, (-1, 3), (2, 0), 2, 35),
    (2, 0, 0, (3, 2), (-1, 0), -1, 15),
)
# A strike, here and in all others: drawn back, on the way, the pose in which it hits, and one or two back.
HIT = (
    (2, -2, 0, (-1, 0), (0, 0), -2, -35),
    (0, 2, 1, (3, 0), (0, 0), 2, 55),
    (0, 3, 3, (4, 0), (-1, 0), 3, 105),
    (0, 2, 2, (3, 0), (0, 0), 2, 80),
    (0, 0, 0, (1, 0), (0, 0), 0, 30),
)

SHOOT = (
    (1, -2, 0, (2, 0), (-2, 0), -3, 80),
    (1, -2, 0, (2, 0), (-2, 0), -4, 85),
    (0, 1, 1, (2, 0), (-1, 0), 1, 85),
    (0, 0, 0, (1, 0), (0, 0), 0, 60),
)
CAST = (
    (2, -2, 0, (-1, 0), (0, 0), -1, -25),
    (0, 2, 1, (2, 0), (0, 0), 2, 70),
    (0, 3, 2, (3, 0), (-1, 0), 3, 95),
    (0, 0, 0, (1, 0), (0, 0), 0, 30),
)
# What one with a torch does to blow a jet of flame: it draws back, and leans out over its torch for as long as the jet lasts.
BLOWS = ((0, 3, 2, (4, 0), (-1, 0), 2, 62), (0, 3, 1, (4, 0), (-1, 0), 2, 58))
FLAMES = (
    (2, -2, 0, (-1, 0), (0, 0), -2, 15),
    (0, 2, 2, (3, 0), (0, 0), 1, 50),
    *(BLOWS * 4)[:7],
    (0, 1, 1, (2, 0), (0, 0), 0, 40),
    (0, 0, 0, (1, 0), (0, 0), 0, 30),
)
ATTACK = {"bow": SHOOT, "orb": CAST, "staff": CAST}
KIN = ("staff", "torch", "orb", "dagger", "bow")  # what those hold who are more than a goblin with a club


def goblin(pose, kit="club", cloth=("dusk", 0.9)):
    lift, tilt, drop, lfoot, rfoot, lhand, club = pose
    off = [0]
    n = 32
    rgb = np.zeros((n, n, n, 3), dtype=np.uint8)
    occ = np.zeros((n, n, n), dtype=bool)
    j = lambda x, y, z: h(int(x), int(y), int(z)) * 0.35

    def put(x, y, z, c):
        x, y, z = int(round(x + off[0])), int(round(y)), int(round(z))
        if 0 <= x < n and 0 <= y < n and 0 <= z < n:
            occ[x, y, z] = True
            rgb[x, y, z] = c

    def skin(x, y, z, t):
        return colour(patched("moss", x, y, z), t + j(x, y, z))

    def limb(points, ys, t0, thick=2):
        for (xa, za), (xb, zb) in zip(points, points[1:]):
            steps = int(2 * max(abs(xb - xa), abs(zb - za))) + 1
            for i in range(steps + 1):
                t = i / steps
                x = xa + (xb - xa) * t
                z = za + (zb - za) * t
                for dx in range(thick):
                    for y in ys:
                        put(x + dx, y, z, skin(x, y, z, t0 + z * 0.06))

    # legs: short, bowed; the feet long and dark
    for ys, (dx, up) in (((12, 13), lfoot), ((18, 19), rfoot)):
        inner = (13, 14) if ys[0] == 12 else (17, 18)
        limb(((14, 5 + lift), (14 + dx * 0.5, 3 + up)), inner, 1.6)
        limb(((14 + dx * 0.5, 3 + up), (14 + dx, 1 + up)), ys, 1.5)
        for x in range(4):
            for y in ys:
                put(14 + dx + x, y, up, colour("moss", 0.7))
    # trunk: leaning forward, rags round the hips, the belly pale, a hump on the back
    for z in range(5, 13):
        lean = (z - 5) // 3 + round(tilt * (z - 5) / 7)
        for x in range(11 + lean, 18 + lean):
            for y in range(13, 19):
                edge = (y in (13, 18)) + (x in (11 + lean, 17 + lean)) + (z == 12)
                if edge >= 2:
                    continue
                zz = z + lift
                if z <= 6:
                    c = colour(cloth[0], cloth[1] + j(x, y, z) + (0.5 if (x + y) % 3 == 0 else 0))
                elif x >= 16 + lean and 14 <= y <= 17:
                    c = skin(x, y, z, 3.1)
                else:
                    c = skin(x, y, z, 2.3 - (0.9 if x <= 12 + lean else 0))
                put(x, y, zz, c)
    if kit in KIN:  # they wear a short cape: the camera sees a back first, so the cloth that tells them apart is there
        for z in range(3, 13):
            lean = (max(z, 5) - 5) // 3 + round(tilt * (max(z, 5) - 5) / 7)
            out = 1 if z < 6 else 0
            for y in range(12, 20):
                tone = cloth[1] + 0.35 + 0.09 * (z - 3) - (0.5 if y % 3 == 0 else 0)  # folds hang from the shoulder
                for x in range(10 + lean - out, 12 + lean - out):
                    put(x, y, z + lift, colour(cloth[0], tone))
                if z >= 11 and 12 < y < 19:
                    for x in range(12 + lean, 16 + lean):
                        put(x, y, 13 + lift, colour(cloth[0], cloth[1] + 0.9 + 0.12 * (x - 12)))
            for x in range(12 + lean, 15 + lean) if z > 5 else ():
                put(x, 19, z + lift, colour(cloth[0], cloth[1] + 0.45 + 0.09 * (z - 3)))
    # head: big, forward of the trunk; the brow dark, the face lighter
    hz = 12 + lift - drop
    off[0] = tilt
    for x in range(15, 22):
        for y in range(12, 20):
            for z in range(0, 7):
                edge = (y in (12, 19)) + (x in (15, 21)) + (z in (0, 6))
                if edge >= 2:
                    continue
                front = x == 21
                t = (
                    1.3 + 0.22 * (x - 15)
                    if z == 6
                    else 1.7
                    if z == 5
                    else 3.0
                    if front
                    else 2.2 - (0.6 if x <= 16 else 0)
                )
                put(x, y, hz + z, skin(x, y, z, t))
    for y in range(13, 19):
        put(21, y, hz + 5, colour("moss", 0.9))  # the brow
    for y in (14, 17):
        put(21, y, hz + 4, colour("rust", 4.0))  # the eyes under it
    for x in (22, 23):  # the nose
        for y in (15, 16):
            for z in (2, 3, 4):
                if x == 23 and z == 4:
                    continue
                put(x, y, hz + z, skin(x, y, z, 3.3 if x == 22 else 3.7))
    for y in range(14, 18):
        put(21, y, hz + 1, colour("moss", 0.3))  # the mouth
    put(21, 14, hz + 2, colour("bone", 4))
    put(21, 17, hz + 2, colour("bone", 4))  # two teeth
    for s_, y0 in ((-1, 11), (1, 20)):  # the ears: long, straight out
        for k in range(4):
            y = y0 + s_ * k
            for x in (18, 19) if k < 3 else (18,):
                put(x, y, hz + 3, colour("plum", 1.5) if k == 3 else skin(x, y, 3, 2.6 - k * 0.3))
                if k < 2:
                    put(x, y, hz + 4, skin(x, y, 4, 2.2 - k * 0.3))
    # arms: long, to the knees; the near one hangs and swings, the far one holds the club
    sz = 10 + lift
    limb(((15, sz), (14 + lhand * 0.5, 6 + lift), (15 + lhand, 3 + lift)), (19, 20), 1.9)
    for x in (0, 1, 2):
        for y in (19, 20):
            put(15 + lhand + x, y, 2 + lift, skin(x, y, 0, 3.2))
            put(15 + lhand + x, y, 3 + lift, skin(x, y, 0, 3.0))
    a = math.radians(club)
    hx, hzz = 17 + 3 * math.sin(a) * 0.6 + 1, 7 + lift + (2 if abs(club) > 45 else 0) + (7 if club < 0 else 0)
    limb(((15, sz), (15.5, 8 + lift), (hx, hzz)), (11, 12), 1.9)
    for x in (0, 1):
        for y in (11, 12):
            put(hx + x, y, hzz, skin(x, y, 0, 3.2))
            put(hx + x, y, hzz - 1, skin(x, y, 0, 3.0))

    def shaft(k0, k1, fam, tone, wide=1):  # a line from the hand along the angle
        for k2 in range(int(k0 * 2), int(k1 * 2) + 1):
            kk = k2 / 2
            cx, cz = hx + math.sin(a) * kk, hzz + math.cos(a) * kk
            for dx in range(wide):
                for dz in range(2):
                    put(cx + dx, 10, cz + dz, colour(fam, tone + j(cx, 0, cz)))

    def head(kk, size, fam, tone):  # a block at a point of the shaft
        cx, cz = hx + math.sin(a) * kk, hzz + math.cos(a) * kk
        for dx in range(size[0]):
            for dy in range(size[1]):
                for dz in range(size[2]):
                    put(cx + dx, 10 - dy, cz + dz, colour(fam, tone(dx, dy, dz) if callable(tone) else tone))

    if kit == "club":
        shaft(-1, 6, "bone", 1.2)
        head(6, (2, 2, 4), "bone", lambda dx, dy, dz: 1.8 + 0.2 * dz)
    elif kit == "staff":  # the shaman: a skull on a long staff, feathers
        shaft(-5, 9, "bone", 1.0)
        head(9, (2, 2, 2), "bone", lambda dx, dy, dz: 3.4 + 0.4 * dz)
        head(8, (1, 1, 1), "rust", 2.6)
        head(7.4, (1, 2, 1), "plum", 2.8)
    elif kit == "torch":  # the fire eater: a brand that burns
        shaft(-1, 5, "bone", 0.9)
        head(5, (2, 2, 2), "rust", 2.6)
        shaft(5, 7.5, "rust", 3.4, 2)
        shaft(7.5, 9, "rust", 4.0)
    elif kit == "orb":  # the mage: a light held up
        shaft(0, 1.5, "plum", 2.0)
        head(2, (2, 2, 2), "plum", lambda dx, dy, dz: 3.4 + 0.5 * dz)
        head(3.6, (1, 1, 1), "plum", 4.0)
    elif kit in ("dagger", "knife"):  # the thief, and the cook: a short blade
        shaft(-0.5, 1, "bone", 1.0)
        shaft(1, 5, "dusk", 3.6)
    elif kit == "bow":  # the archer: a bow held upright before it
        for t in range(-6, 7):
            bx = hx + 3 - (t * t) / 9.0
            for dz in (0, 1):
                put(bx, 10, hzz + t + dz, colour("bone", 1.4))
                put(round(bx) + 1, 10, hzz + t + dz, colour("bone", 1.2)) if abs(t) > 3 else None
            pull = max(0, -lhand - 1) * (1 - abs(t) / 6.0)  # the string, drawn back by the near hand
            put(hx - 1 - round(pull), 10, hzz + t, colour("bone", 3.6))
            put(hx - 1 - int(pull), 10, hzz + t, colour("bone", 3.6))
        if lhand < -1:
            for x in range(-1 + lhand + 1, 6):  # an arrow on the string
                put(hx + x, 10, hzz, colour("bone", 4.0) if x == 5 else colour("bone", 1.6))
        for x in range(-1, 4):
            put(hx + x, 10, hzz, colour("bone", 2.6))
            put(hx + x, 10, hzz + 6, colour("bone", 1.4))
            put(hx + x, 10, hzz - 6, colour("bone", 1.4))
    hood = {"orb": 1.0, "dagger": 1.0}.get(kit)  # headgear tells the kin apart from above
    off[0] = tilt
    if hood:
        for x in range(14, 21):
            for y in range(12, 20):
                for z in (5, 6, 7):
                    if z == 7 and (x in (14, 20) or y in (12, 19)):
                        continue
                    if (x in (14, 20)) + (y in (12, 19)) >= 2:
                        continue
                    if z < 7 and not (x <= 15 or y in (12, 19)):
                        if z == 6 and x < 21:
                            put(x, y, hz + z, colour(cloth[0], cloth[1] + 0.3 + 0.15 * (x - 14)))
                        continue
                    put(x, y, hz + z, colour(cloth[0], cloth[1] + 0.15 * (x - 14) + j(x, y, z)))
        put(15, 15, hz + 8, colour(cloth[0], cloth[1] + 0.8))
        put(15, 16, hz + 8, colour(cloth[0], cloth[1] + 0.8))
        put(14, 15, hz + 8, colour(cloth[0], cloth[1] + 1.2))
        put(13, 15, hz + 8, colour(cloth[0], cloth[1] + 1.4))
    if kit == "staff":
        for y, top, fam in (
            (14, 10, "rust"),
            (15, 11, "plum"),
            (16, 11, "rust"),
            (17, 10, "plum"),
        ):  # a crown of feathers
            for z in range(7, top):
                put(16, y, hz + z, colour(fam, 1.8 + 0.4 * (z - 7)))
    if kit == "torch":
        for z in (5, 6):  # a stripe of war paint over the skull
            for x in range(15, 22):
                put(x, 15, hz + min(z + 1, 6), colour("rust", 2.4))
                put(x, 16, hz + min(z + 1, 6), colour("rust", 2.4))
    if kit == "bow":
        off[0] = 0
        back = lambda z: 11 + (z - 5) // 3 + round(tilt * (z - 5) / 7) - 1  # just behind the trunk
        for y in (14, 15, 16, 17):  # a quiver on the back, arrows in it
            for z in (8, 9, 10, 11):
                put(back(z), y, z + lift, colour(cloth[0], cloth[1]))
                put(back(11), y, z + lift, colour(cloth[0], cloth[1]))
        for y in (14, 16, 17):
            for z in range(12, 15):
                put(back(11), y, z + lift, colour("bone", 1.2) if z < 14 else colour("rust", 2.8))
    off[0] = 0
    return solid(occ, rgb)
