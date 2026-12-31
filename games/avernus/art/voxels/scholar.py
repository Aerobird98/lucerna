"""The garabonciás of the halls: a wandering scholar who carries a storm about him. A wind that is only his blows his cloak and his hair and
turns loose leaves about him, and a small lightning stands on the open pages he reads."""
import math

from kit import Body, h, standing, trim

# lift, lean, nod, near foot (dx, up), far foot (dx, up), how far the arm is raised (0 it holds the book, 1 it points), wind (quarters), storm
IDLE = standing(
    (
        (0, 0, 1, (0, 0), (0, 0), 0, 0, 0),
        (0, 0, 1, (0, 0), (0, 0), 0, 1, 0),
        (1, 0, 0, (0, 0), (0, 0), 0, 2, 0),
        (1, 0, 0, (0, 0), (0, 0), 0, 3, 0),
    )
)
WALK = (
    (-1, 2, 0, (4, 0), (-3, 1), 0, 0, 1),
    (0, 1, 0, (2, 0), (-1, 3), 0, 1, 1),
    (1, 0, 0, (-1, 0), (3, 2), 0, 2, 1),
    (-1, 2, 0, (-3, 1), (4, 0), 0, 3, 1),
    (0, 1, 0, (-1, 3), (2, 0), 0, 4, 1),
    (1, 0, 0, (3, 2), (-1, 0), 0, 5, 1),
)
# He calls the lightning down: the arm goes up, the cloak flies, and he points.
CAST = (
    (1, -1, 0, (-1, 0), (1, 0), 0.5, 0, 2),
    (2, -2, 0, (-2, 0), (2, 0), 1, 1, 3),
    (2, -2, 0, (-2, 0), (2, 0), 1, 2, 3),
    (0, 3, 0, (3, 0), (-2, 0), 2, 3, 3),
    (0, 3, 0, (3, 0), (-2, 0), 2, 4, 3),
    (0, 1, 0, (1, 0), (-1, 0), 0.5, 5, 1),
)
CLOAK, HAIR, SKIN, PAGE, COVER, GLOW = "squall", "tawny", "clay", "bone", "wine", "teal"
HEM = (7, 4, 2, 3, 7, 5, 2, 1, 4, 6, 3, 7)  # how low each row of the cloak hangs: it is in tatters


def scholar(pose):
    lift, tilt, nod, near, far, arm, wind, storm = pose
    b = Body(CLOAK, 0.25)
    turn = wind * math.pi / 2
    lean = lambda z: round(tilt * max(0, z - 8) / 12)
    for ys, (dx, up) in (((13, 14), far), ((17, 18), near)):  # thin legs in boots
        b.limb(((15, 9 + lift), (15 + dx * 0.6, 5 + up), (15 + dx, 1 + up)), ys, 0.9, fam="soot")
        for x in range(4):
            for y in ys:
                for z in (0, 1, 2):
                    if z == 0 or x < 3:
                        b.dot(14 + dx + x, y, up + z, 1.4 if z else 0.8, "umber")
    for z in range(8, 19):  # a lean trunk in a pale shirt with a sash
        half = 3 if z < 17 else 2
        for x in range(14, 18):
            for y in range(16 - half, 16 + half):
                if (x in (14, 17)) + (y in (16 - half, 15 + half)) >= 2:
                    continue
                sash = z in (9, 10)
                b.dot(x + lean(z), y, z + lift, 1.9 if sash else 2.0 + 0.09 * (z - 8), "rust" if sash else "sand")
    # The cloak: it hangs from the shoulders and is blown out behind him in two broad folds, its hem in tatters.
    for i, hem in enumerate(HEM):
        y = 10 + i
        side = abs(y - 15.5)
        for z in range(hem + storm, 20):
            down = (19 - z) / 17
            fold = math.sin(turn + y * 0.8 - down * 1.5)
            if side > 3.5 + 7 * down:
                continue
            back = 12 - down * (4.5 + 2 * storm) - 1.6 * fold * min(1, 1.5 * down)
            tone = 1.1 + 0.6 * fold + 0.4 * (1 - down)
            for x in range(3 if side < 4 else 2):
                b.dot(round(back) + x + lean(z), y, z + lift, tone, CLOAK)
            if side > 3 and z > 10 and down < 0.55:  # round the shoulders
                for x in range(round(back), 16):
                    b.dot(x + lean(z), y, z + lift, 1.5 + 0.3 * (1 - down), CLOAK)
    for y in range(12, 20):  # its collar
        for x in range(12, 18):
            if (x < 14 or y in (12, 13, 18, 19)) and not (x == 12 and y in (12, 19)):
                b.dot(x + lean(19), y, 19 + lift, 2.1, CLOAK)
    # The head, a little bent over the page, and the hair that the wind blows back.
    hx, hz = 14 + lean(20) + (1 if nod else 0), 20 + lift - nod
    for z in range(17, 22):
        for x in (15, 16):
            for y in (15, 16):
                b.dot(x + lean(20), y, z + lift, 2.2, SKIN)
    for x in range(6):
        for y in range(13, 19):
            for z in range(6):
                if (x in (0, 5)) + (y in (13, 18)) + (z in (0, 5)) >= 2:
                    continue
                hair = z == 5 or x < 2 or y in (13, 18) and x < 4 - (z < 2)
                b.dot(hx + x, y, hz + z, 1.9 + 0.25 * x if hair else 2.9, HAIR if hair else SKIN)
    for y in (14, 17):
        b.dot(hx + 5, y, hz + 3, 3.9 if storm > 1 else 0.3, GLOW if storm > 1 else "soot")
    for y in (15, 16):
        b.dot(hx + 6, y, hz + 2, 3.2, SKIN)
    for row, (y, long, up) in enumerate(((13, 5, 0), (14, 7, 2), (15, 8, 3), (16, 6, 3), (17, 8, 2), (18, 5, 0))):  # its locks fly
        for k in range(long):
            z = hz + 2 + up + round(1.2 * math.sin(turn + row * 1.1 - k * 0.6) * k / 5 - k * 0.15)
            for dz in (0, 1) if k < long - 2 else (0,):
                b.dot(hx - k + 1, y, z - dz, 1.6 + 0.6 * math.sin(row * 2.1) + 0.12 * k, HAIR)
    # The open book on his arms: two pale leaves that rise from the fold, and what flickers on them.
    bx, bz, by = (20 + lean(16), 13 + lift, 0) if not arm else (18 + lean(16), 12 + lift, -round(3 + 2 * min(1, arm)))
    for x in range(7):
        for y in range(10, 22):
            leaf = abs(y - 15.5)
            z = bz + (leaf > 1) + (leaf > 4) + round(x * 0.4)
            edge = x in (0, 6) or leaf > 5
            b.dot(bx + x, y + by, z, 1.7, COVER)
            if not edge:
                b.dot(bx + x, y + by, z + 1, 1.6 if leaf < 1 else 2.9 if x % 2 == 0 and 1 < leaf < 4 else 3.9, PAGE)
    leap = 7 if storm > 1 else 6 if int(wind * 4) in (5, 6, 11) else 1
    x, y = 3, 15 + by
    for k in range(leap):  # the lightning in it only glimmers, and leaps now and then
        b.dot(bx + x, y, bz + 3 + k, 3.6 + 0.1 * k, GLOW)
        if k == 0:
            for d in (1, 2, 4, 5):
                b.dot(bx + d, 15 + by + d % 2, bz + 2 + (d > 2), 3.3, GLOW)
        elif k < leap - 1:
            step = h(k, int(wind * 4), 3)
            if abs(step) > 0.2:
                x += 1 if step > 0 else -1
            else:
                y += 1 if step > 0 else -1
            b.dot(bx + x, y, bz + 3 + k, 3.6 + 0.1 * k, GLOW)
    b.limb(((14 + lean(17), 17 + lift), (17 + lean(14), 13 + lift), (bx + 1, bz)), (11 + (by < 0) * -1, 12), 1.6, fam=CLOAK)
    shoulder = (14 + lean(17), 17 + lift)
    if arm > 1:  # the near one points, the fingers spread
        reach = ((17 + lean(17), 18 + lift), (24 + lean(17), 19 + lift))
    elif arm:  # or it is raised to call the lightning down
        reach = ((14 + lean(17) + round(2 - 4 * arm), 18 + round(4 * arm) + lift), (15 + lean(17), 20 + round(8 * arm) + lift))
    else:
        reach = ((17 + lean(14), 13 + lift), (bx + 1, bz))
    if arm:  # the sleeve falls back from it
        b.limb((shoulder, reach[0]), (19, 20), 1.8, fam=CLOAK)
        b.limb(reach, (19, 20), 2.7, fam=SKIN)
    else:
        b.limb((shoulder, *reach), (19, 20), 1.8, fam=CLOAK)
    if arm:
        ex, ez = reach[-1]
        for y, k in ((18, 1), (19, 2), (20, 3), (21, 2)):
            for d in range(k + 1):
                b.dot(ex + 1 + (d if arm > 1 else 0), y, ez + 1 + (0 if arm > 1 else d) + (arm > 1 and y == 18), 3.0, SKIN)
        for y, d in ((19, 0), (20, 0), (20, 1), (21, 0)) if arm >= 1 else ():
            if arm > 1:
                b.dot(ex + 4 + d, y, ez + 1, 4.0, GLOW)
            else:
                b.dot(ex + 1, y, ez + 5 + d, 4.0, GLOW)
    else:
        for y in (19, 20):
            for x in (0, 1, 2):
                b.dot(bx + x, y, bz, 3.0, SKIN)
    trim(b)
    for k, (r, z, at) in enumerate(((13, 7, 0.4), (13, 14, 2.5), (12, 21, 4.6))):  # leaves in the wind
        a = turn / 4 * (1 + (storm > 1)) + at
        x, y = 15.5 + r * math.cos(a), 15.5 + r * math.sin(a)
        for u in range(-1, 2):
            for v in range(-1, 2):
                if k % 2:  # one lies flat, the next stands on its edge
                    b.dot(x + u, y + v, z, 3.7, PAGE)
                elif v < 1:
                    b.dot(x - u * math.sin(a), y + u * math.cos(a), z + v, 3.4 - 0.4 * v, PAGE)
    return b
