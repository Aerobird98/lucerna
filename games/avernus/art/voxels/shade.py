# A shade: a hooded, torn cloak with nothing in it but two pale eyes. It
# hovers, and glides head first with the cloak streaming behind; the cloak
# ends in rags that sway, the arms are thin and far too
# long, with claws of bone. The smoke shade is the same body in a paler
# family with wisps rising from it.
import math

from kit import Body, colour, standing, trim

# the wave of the cloak in quarters of a turn, hover, lean, near hand (dx, dz), far hand (dx, dz)
IDLE = standing(
    ((0, 0, 0, (0, 0), (0, 0)), (1, 1, 0, (0, 1), (0, 0)), (2, 1, 1, (1, 1), (0, 1)), (3, 0, 1, (0, 0), (0, 0)))
)
MOVE = (
    (0, 0, 7, (3, 6), (1, 3)),
    (0.7, 1, 8, (3, 7), (0, 2)),
    (1.3, 2, 8, (2, 5), (2, 4)),
    (2, 2, 7, (1, 3), (3, 6)),
    (2.7, 1, 8, (0, 2), (3, 7)),
    (3.3, 0, 8, (2, 4), (2, 5)),
)
CLAW = (
    (1, 2, -2, (-3, 8), (-1, 3)),
    (2, 0, 4, (5, 5), (2, 2)),
    (3, 0, 6, (8, 0), (4, 1)),
    (0, 0, 3, (4, 0), (2, 0)),
    (1, 0, 0, (0, 0), (0, 0)),
)


def shade(pose, fam="dusk", smoke=False):
    ph, hover, lean, near, far = pose
    b = Body(fam, 0.2)
    base = 0.2 if not smoke else 1.2
    hand = "slate" if not smoke else "dusk"

    def cx(z):  # the further it leans, the more its lower half trails behind
        return 13 + lean * (z - 10) / 16.0 - max(0, lean) * (0.25 + max(0, 18 + hover - z) ** 2 / 110.0)

    bot, top = 8 + hover, 21 + hover
    for z in range(bot, top + 1):  # the cloak: gaunt, draped shoulders, thin waist
        t = (z - bot) / float(top - bot)
        ry = 2.0 + 0.9 * t + (2.4 if 0.72 < t < 0.95 else 0) + (1.2 if smoke else 0)
        rx = 1.4 + 1.0 * t + (0.8 if smoke else 0)
        sway = math.sin(z * 0.6 + ph * 1.57) * (1 - t) * 1.0
        for x in range(int(cx(z) - rx - 2), int(cx(z) + rx) + 3):
            for y in range(7, 25):
                ax, ay = abs(x - cx(z) + sway * 0.5) / rx, abs(y - 15.5 - sway) / ry
                if ax > 1 or ay > 1 or ax**3 + ay**3 > 1.3:
                    continue
                fold = (y + int(sway)) % 3 == 0  # folds run down the cloth
                b.dot(
                    x,
                    y,
                    z,
                    base
                    + 0.4
                    + 1.0 * t
                    - (0.4 if fold else 0)
                    + 0.3 * (x > cx(z))
                    + (1.5 * (1 - t) ** 2 if smoke else 0),
                )
    strips = ((12, 2, 9), (15, 2, 11), (18, 2, 8), (14, 1, 5), (17, 1, 6), (20, 1, 4), (11, 1, 5))
    for k, (y0, wide, long) in enumerate(strips):  # the hem: long tatters trailing back
        if smoke:
            break
        x = int(round(cx(bot))) - (k % 2)
        for i in range(long):
            z = bot - 1 - i
            if z < 0:
                break
            nx = int(
                round(cx(bot) - (k % 2) - i * (0.45 + 0.07 * max(0, lean)) - math.sin((i + ph * 1.5 + k) * 0.8) * 0.9)
            )
            if i == 0 and not any(b.occ[nx, y, z + 1] for y in range(y0, y0 + wide)):
                nx = int(round(cx(bot)))
            for xx in sorted({x, nx}):
                for y in range(y0, y0 + wide):
                    for dx in (0, -1) if wide == 2 and i < long - 2 else (0,):
                        b.dot(xx + dx, y, z, base + 0.3 + (0.22 if smoke else 0.07) * i - 0.3 * (y == y0 and wide == 2))
            x = nx
    hz = top - 2  # the hood: a deep cowl hanging over the face
    hx = int(round(cx(hz))) + 1
    for x in range(-3, 5):
        for y in range(12, 20):
            for z in range(0, 8):
                if (x in (-3, 4)) + (y in (12, 19)) + (z in (0, 7)) >= 2:
                    continue
                if y in (12, 19) and (z >= 4 or x == 4):
                    continue  # the cowl narrows upward
                if y in (13, 18) and z >= 6:
                    continue
                if x == 4 and z < 2:
                    continue  # the brow juts out over the hole
                hole = x >= 3 and 13 < y < 18 and 0 < z < 5
                b.put(
                    hx + x,
                    y,
                    hz + z,
                    colour("plum", 0.1 + 0.3 * (x == 3 and z == 1))
                    if hole
                    else b.skin(x, y, z, base + 0.9 + 0.13 * z - 0.2 * (x < 0)),
                )
    for y in (14, 17):
        b.put(hx + (4 if smoke else 3), y, hz + 3, colour("bone", 2.2 if not smoke else 4.0))  # two dim eyes far inside
    for z, (x0, x1, y0, y1) in enumerate(((-2, 2, 14, 17), (-3, 0, 15, 16), (-4, -2, 15, 16), (-5, -4, 15, 15))):
        for x in range(x0, x1 + 1):  # the hood's peak tips back
            for y in range(y0, y1 + 1):
                b.dot(hx + x, y, hz + 8 + z, base + 1.6 - 0.25 * z)
    sz = top - 4
    if smoke:  # the smoke shade has no arms: its hem boils away in pale puffs
        puffs = (
            (-2, -4, 1, 1),
            (-3, 3, 3, 1),
            (-1, 4, -1, 1),
            (-3, -2, 6, 1),
            (-2, 0, -3, 1),
            (1, -3, -2, 1),
            (-4, 1, 9, 1),
            (0, 2, -4, 0),
            (-3, -1, -6, 0),
            (-4, 3, -5, 0),
            (-5, -2, 3, 0),
            (1, 4, 2, 0),
        )
        for k, (ox, oy, oz, r) in enumerate(puffs):
            z0 = bot + oz + int(ph * 0.75 + k) % 3
            for x in range(-r, r + 1):
                for y in range(-r, r + 1):
                    for z in range(-r, r + 1):
                        if r and abs(x) + abs(y) + abs(z) > 2:
                            continue
                        if z0 + z >= 0:
                            b.put(
                                int(cx(bot)) + ox + x,
                                15 + oy + y,
                                z0 + z,
                                colour(fam, 3.2 + 0.1 * (k % 6) + 0.3 * (z > 0)),
                            )
        reach = near[0] + 2  # it strikes with a tongue of smoke that thins and breaks up
        if reach > 5:
            for i in range(reach + 5):
                x, z = int(cx(top - 5)) + 2 + i, top - 5 + round(math.sin(i * 0.9 + ph) * 1.5)
                wide = 2 if i < 3 else (1 if i < reach + 2 else 0)
                for y in range(15 - wide + 1 - (i % 2), 16 + wide + 1 - (i % 2)):
                    for zz in range(z - wide, z + wide + 1):
                        if wide == 2 and abs(y - 15.5) > 1 and abs(zz - z) > 1:
                            continue
                        b.put(x, y, zz, colour(fam, base + 0.9 + 0.25 * i))
                if i % 3 == 2:
                    b.put(x, 15, z + wide + 1, colour(fam, 4.0))
    for side, (dx, dz) in () if smoke else ((1, near), (-1, far)):  # the arms: thin, long, sleeves in tatters
        y0 = 22 if side > 0 else 9
        sx = int(round(cx(sz)))
        ex, ez = int(round(sx + 2 + dx * 0.4)), int(round(sz - 4 + dz * 0.5))
        fx, fz = int(round(sx + 6 + dx)), int(round(sz - 6 + dz))
        b.limb(((sx, sz), (ex, ez), (fx, fz)), (y0,), lambda x, y, z: base + 0.8, 2)
        for i, x in enumerate(range(sx, fx)):  # cloth hangs from the arm
            zs = [z for z in range(32) if b.occ[x, y0, z]]
            for j in range(1, 2 + (i * 3 + int(ph)) % 4):
                if min(zs) - j >= 0:
                    b.dot(x, y0, min(zs) - j, base + 0.4 + 0.1 * j)
        for y in (y0 - 1, y0, y0 + 1):
            b.dot(fx, y, fz, 1.6, hand)
            b.dot(fx + 1, y, fz, 1.9, hand)  # a grey, bony hand
        for y, long in ((y0 - 1, 3), (y0, 2), (y0 + 1, 3)):  # long fingers that curl down
            for k in range(long):
                b.dot(fx + 2 + k, y, fz, 2.2 + 0.3 * k, hand)
            b.dot(fx + 1 + long, y, fz - 1, 3.2, hand)
        for y in range(min(y0, 15), max(y0, 16) + 1):  # the sleeve joins the shoulder
            if not b.occ[sx, y, sz]:
                for z in (sz, sz + 1):
                    b.dot(sx, y, z, base + 0.8)
    return trim(b)  # a rag that hangs from nothing is dropped
