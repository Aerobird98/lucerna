# A jackal: a body 5 thick, legs 2 by 2, the colour running along it in many
# small steps.
import math

import numpy as np

from kit import colour, h, solid

RUN = (  # lift, pitch, fore foot (dx, up), hind foot (dx, up), tail streams
    (0, 0.00, (-2, 0), (3, 0), False),  # gathered: the feet under the body
    (1, 0.12, (1, 3), (-1, 0), False),  # pushing off: the front rises
    (3, 0.05, (5, 4), (-5, 3), True),  # in the air, stretched
    (3, -0.05, (4, 2), (-3, 4), True),  # in the air, the hind legs tuck
    (1, -0.14, (2, 0), (0, 4), True),  # the fore feet land
    (0, 0.00, (-1, 0), (4, 1), False),  # the hind feet land
)


BITE = (  # as RUN, and by how much the head is up, and whether the jaws gape
    (0, 0.06, (0, 0), (2, 0), False, 2, True),  # drawn back, the head high
    (1, 0.14, (2, 3), (1, 0), False, 3, True),  # rearing
    (2, 0.02, (5, 3), (-3, 0), True, 0, True),  # the spring
    (1, -0.12, (5, 0), (-4, 1), True, -3, False),  # the jaws shut, low
    (1, -0.10, (4, 0), (-3, 0), True, -2, False),  # it tears
    (0, 0.00, (1, 0), (0, 0), False, 0, False),
)


def jackal(frame=None, gait="walk"):
    # The trunk is a box with its long edges cut
    # (a row of 3, then 5, then the full width), narrowing to both ends; the
    # legs stand apart, two voxels thick; the neck is 3 wide; flat sides.
    n = 32
    rgb = np.zeros((n, n, n, 3), dtype=np.uint8)
    occ = np.zeros((n, n, n), dtype=bool)
    j = lambda x, y, z: h(x, y, z) * 0.3
    bite = BITE[frame] if gait == "bite" else None
    run = RUN[frame] if gait == "run" and frame is not None else bite
    lift, pitch = (run[0], run[1]) if run else ((0, 1, 0, 1)[frame] if frame is not None else 0, 0)
    idle = (
        gait == "idle" and frame is not None
    )  # it stands and breathes, dips its nose to a scent, and the tail follows late
    if idle:
        lift = (0, 1, 1, 0)[frame % 4]
    nod = (0, 0, -1, -1)[frame % 4] if idle else 0
    neck = lambda x: (nod if x >= 23 else 0) if not bite else int(round(bite[5] * min(1, max(0, (x - 19) / 5.0))))
    rise = lambda x: lift + int(round((x - 15) * pitch)) + neck(x)

    def put(x, y, z, c, raw=False):
        if not raw:
            z += rise(x)
        if 0 <= x < n and 0 <= y < n and 0 <= z < n:
            occ[x, y, z] = True
            rgb[x, y, z] = c

    def coat(x, y, z, top, bottom):
        if z >= top - 1 or (z == top - 2 and h(x, y, 7) > 0.1):
            return colour("rust", 1.0 + j(x, y, z))  # the saddle, its edge ragged
        if z <= bottom:
            return colour("bone", 3.3 + j(x, y, z))
        return colour("rust", 3.5 - (z - bottom) * 0.35 + j(x, y, z))

    def trunk(x0, x1, half, zb, zt, shade=coat):
        # A slice across: full width in the middle rows, one voxel in at the
        # row above and below, two in at the top row.
        for x in range(x0, x1):
            b, t = zb(x), zt(x)
            for z in range(b, t + 1):
                cut = 2 if z == t else 1 if z in (t - 1, b) else 0
                hw = max(0, half(x) - cut)
                for y in range(16 - hw, 16 + hw + 1):
                    put(x, y, z, shade(x, y, z, t, b + 1))

    # trunk: chest deep, the belly tucked up towards the hind legs
    trunk(
        7,
        23,
        lambda x: 1 if x in (7, 22) else 2 if x in (8, 21) else 3 if 17 <= x <= 20 else 2,
        lambda x: 8 if x >= 17 else 9 if x >= 14 else 10 if x >= 10 else 9,
        lambda x: 16 if 18 <= x <= 21 else 15,
    )
    # neck, rising forward, 3 wide; pale throat
    for k in range(5):
        for x in range(21 + k, 24 + k):
            for z in range(14 + k, 18 + k):
                for y in (15, 16, 17):
                    put(
                        x,
                        y,
                        z,
                        colour("bone", 3.4)
                        if x == 23 + k and z < 17 + k and y == 16
                        else colour("rust", 1.2 + j(x, y, z))
                        if x == 21 + k and y == 16
                        else colour("rust", 3.2 + j(x, y, z)),
                    )
    # head: 5 wide, the snout 3 wide and lower
    for x in range(24, 29):
        for z in range(19, 24):
            for y in range(14, 19):
                if (z == 23 and y in (14, 18)) or (x == 28 and z == 23):
                    continue
                put(x, y, z, colour("rust", 3.4 - (z - 19) * 0.3 + j(x, y, z)))
    for x in range(29, 32):
        for z in (19, 20, 21):
            for y in (15, 16, 17):
                if z == 21 and x > 29:
                    continue
                put(x, y, z, colour("bone", 3.8) if z == 19 else colour("rust", 3.4 + j(x, y, z)))
    if bite and bite[6]:  # the lower jaw drops, the mouth dark between
        for x in (29, 30, 31):
            for y in (15, 16, 17):
                put(x, y, 18, colour("bone", 3.8) if x < 31 or y != 16 else colour("bone", 4.0))
                put(x, y, 19, colour("rust", 0.3) if y == 16 or x == 30 else colour("bone", 4.0))
    put(31, 16, 20, colour("plum", 0))
    put(31, 15, 20, colour("plum", 0))
    put(31, 17, 20, colour("plum", 0))
    for y in (14, 18):
        put(27, y, 21, (20, 20, 24))
        put(27, y, 22, colour("rust", 1.2))
        put(26, y, 22, colour("rust", 1.2))
        put(27, y, 20, colour("bone", 3.6))
        put(28, y, 20, colour("bone", 3.6))
    for y in (15, 17):  # ears: a triangle, 3 tall
        for x, z in ((24, 24), (25, 24), (24, 25), (25, 25), (24, 26)):
            put(x, y, z, colour("plum", 0.8) if z == 26 else colour("rust", 1.4))
    # legs: two thick, standing apart; a leg is a hip, a joint and a foot,
    # and a step of the walk moves the foot: forward, under, back, lifted.
    STEP = ((3, 0), (0, 0), (-3, 0), (0, 2))

    def limb(points, y0):
        for (xa, za), (xb, zb) in zip(points, points[1:]):
            steps = int(2 * max(abs(xb - xa), abs(zb - za))) + 1
            for i in range(steps + 1):
                t = i / steps
                x = int(round(xa + (xb - xa) * t))
                z = int(round(za + (zb - za) * t))
                for dx in (0, 1):
                    for y in (y0, y0 + 1):
                        put(x + dx, y, z, colour("rust", 1.3 + (z - points[-1][1]) * 0.27 + j(x + dx, y, z)), True)
        fx, fz = points[-1]
        for dx in (0, 1, 2):
            for y in (y0, y0 + 1):
                put(int(fx) + dx, y, int(fz), colour("rust", 0.3), True)

    for y0, phase in ((13, 0), (18, 2)):
        dx, up = (
            (run[2][0] - (phase > 0), run[2][1])
            if run
            else (phase // 2, 0)
            if idle
            else STEP[(frame + phase) % 4]
            if frame is not None
            else (0, 0)
        )
        limb(((19, 8 + rise(19)), (19 + dx * 0.4, 4 + up + rise(19) // 2), (19 + dx, up)), y0)  # fore
        dx, up = (
            (run[3][0] - (phase > 0), run[3][1])
            if run
            else (phase // 2 - 1, 0)
            if idle
            else STEP[(frame + phase + 2) % 4]
            if frame is not None
            else (0, 0)
        )
        for x in (8, 9, 10, 11):  # thigh
            for z in range(6, 11):
                put(x, 14 if y0 == 13 else 18, z, colour("rust", 2.6 + j(x, y0, z)))
                put(x, y0 if y0 == 13 else 19, z, colour("rust", 2.4 + j(x, y0, z))) if z < 9 and x < 11 else None
        limb(((8, 6 + rise(8)), (7 + dx * 0.5, 3 + up + rise(8) // 2), (8 + dx, up)), y0)  # hind, bent at the hock
    sway = 0 if frame is None else (0, 1, 0, -1)[frame % 4]
    swing = lambda k: (
        (0 if k < 2 else round(math.sin(frame * math.pi / 2 - k * 0.5) * (0.6 + k * 0.35)))
        if idle
        else sway
        if k > 2
        else 0
    )
    # tail: bushy, hanging back and down, dark at the tip
    hang = ((6, 13, 1), (5, 12, 1), (4, 11, 2), (3, 9, 2), (3, 7, 2), (3, 5, 1), (3, 4, 1))
    out = ((6, 13, 1), (5, 13, 1), (4, 13, 2), (2, 13, 2), (1, 12, 2), (0, 12, 1), (0, 11, 1))
    for k, (x, z, r) in enumerate(out if run and run[4] else hang):
        for dx in range(-(r > 1), 2):
            for dy in range(-((r + 1) // 2), (r + 1) // 2 + 1):
                for dz in range(0, 2):
                    put(
                        x + dx,
                        16 + dy + swing(k),
                        z + dz,
                        colour("rust", 0.5) if k >= 5 else colour("rust", 2.9 - k * 0.3 + j(x + dx, dy, z + dz)),
                    )
    return solid(occ, rgb)
