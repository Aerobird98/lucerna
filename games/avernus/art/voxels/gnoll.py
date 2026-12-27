# A gnoll: jackal kin walking upright, built like a hyena. A sloping back
# under a dark mane, a heavy head on a thick neck with a long jaw, round
# ears, dog legs that bend back at the hock, a spotted hide, a short tuft
# of a tail. A spear in the far hand.
import math

from kit import Body, colour, h, patched, standing

# lift, lean, head drop, near foot (dx, up), far foot (dx, up), near hand (dx, dz), spear angle (degrees forward from upright), spear thrust
IDLE = standing(
    (
        (0, 0, 0, (0, 0), (0, 0), (0, 0), 8, 0),
        (1, 0, 0, (0, 0), (0, 0), (0, 0), 8, 0),
        (1, 0, 1, (0, 0), (0, 0), (1, 0), 12, 0),
        (0, 0, 1, (0, 0), (0, 0), (0, 0), 10, 0),
    )
)
WALK = (
    (0, 3, 1, (5, 0), (-4, 1), (-4, 1), 22, 0),
    (1, 2, 2, (2, 0), (-1, 4), (-2, 0), 14, 0),
    (3, 0, 0, (-2, 0), (3, 3), (2, 1), 2, 0),
    (0, 3, 1, (-4, 1), (5, 0), (4, 2), 22, 0),
    (1, 2, 2, (-1, 4), (2, 0), (2, 0), 14, 0),
    (3, 0, 0, (3, 3), (-2, 0), (-2, 1), 2, 0),
)
STAB = (
    (1, -2, 0, (-1, 0), (0, 0), (-2, 2), 80, -7),
    (0, 2, 1, (3, 0), (-1, 0), (2, 0), 90, -4),
    (0, 3, 2, (4, 0), (-1, 0), (3, 0), 92, -2),
    (0, 2, 1, (2, 0), (0, 0), (1, 0), 80, -4),
    (0, 0, 0, (0, 0), (0, 0), (0, 0), 30, 0),
)
# the quack rears up, brings its staff down and shakes it
SHAKE = (
    (3, -3, 0, (-1, 0), (0, 0), (-1, 6), -14, 0),
    (3, 0, 0, (1, 0), (0, 0), (1, 7), 14, 2),
    (0, 4, 1, (4, 0), (-1, 0), (3, 4), 40, 4),
    (1, 1, 0, (2, 0), (0, 0), (0, 6), 6, 1),
    (0, 0, 0, (0, 0), (0, 0), (0, 1), 8, 0),
)


def gnoll(pose, fam="gold", mane="dusk", quack=False):
    lift, lean, drop, nfoot, ffoot, (ndx, ndz), spear, thrust = pose
    b = Body(fam)
    for ys, (dx, up) in (((17, 18), nfoot), ((13, 14), ffoot)):  # dog legs: knee forward, hock back
        far = 0.6 if ys[0] < 15 else 0  # the far leg is darker: the two read apart
        b.limb(
            (
                (11 + lean * 0.3, 11 + lift),
                (13 + dx * 0.5, 7 + up * 0.5 + lift * 0.5),
                (10 + dx, 3 + up),
                (11 + dx, 1 + up),
            ),
            ys,
            lambda x, y, z: 1.5 + 0.08 * z - far,
        )
        for x in range(4):
            for y in ys:
                b.dot(11 + dx + x, y, up, 1.0 + 0.5 * (x == 3) - far)

    def centre(z):
        t = (z - 10) / 9
        return 11.5 + 4.5 * t + lean * t, t

    for z in range(10, 20):  # the trunk: slim hips, deep chest, leaning forward
        cx, t = centre(z)
        hx, hy = 2.2 + 1.3 * t - (0.8 if t > 0.9 else 0), 2.4 + 1.6 * t - (1.0 if t > 0.9 else 0)
        for x in range(int(cx - hx), int(cx + hx) + 2):
            for y in range(11, 21):
                ax, ay = abs(x - cx) / hx, abs(y - 15.5) / hy
                if ax > 1 or ay > 1 or ax**4 + ay**4 > 1.25:
                    continue
                front = (x - (cx - hx)) / (2 * hx)
                tone = 1.3 + 1.6 * front * (1 - 0.4 * t)
                spot = (
                    front < 0.5 and ay > 0.25 and (y + 2 * z) % 4 == 0 and (y // 2 + z // 2) % 2 == 0
                )  # dark spots on the flanks
                b.put(x, y, z + lift, colour(fam, 0.5) if spot else b.skin(x, y, z, tone, patched(fam, x - cx, y, z)))
    for x in (-1, 0, 1, 2):  # a tuft of a tail
        for y in (15, 16):
            b.put(centre(11)[0] - 3 - x, y, 11 + lift - (x > 0), colour(mane, 0.8) if x == 2 else b.skin(x, y, 0, 1.3))
            b.put(centre(11)[0] - 3 - x, y, 12 + lift - (x > 0), b.skin(x, y, 1, 1.2))
    nx, nz = centre(19)[0], 19 + lift  # the neck and the head, carried low and forward
    hx, hz = int(round(nx + 3)), nz - 1 - drop
    for x in range(int(nx) - 1, hx + 1):
        for y in (14, 15, 16, 17):
            for z in range(min(nz, hz) - 1, max(nz, hz + 3) + 1):
                b.dot(x, y, z, 1.8)
    for x in range(0, 5):  # the skull
        for y in range(13, 19):
            for z in range(0, 5):
                if (x in (0, 4)) + (y in (13, 18)) + (z in (0, 4)) >= 2:
                    continue
                b.dot(hx + x, y, hz + z, 1.9 + 0.2 * x - 0.5 * (z == 4), patched(fam, x, y, z + 2))
    for x in range(5, 9):  # the muzzle: long, dark at the end
        for y in (14, 15, 16, 17):
            for z in (1, 2, 3):
                if (y in (14, 17)) and (z == 3 or x == 8):
                    continue
                b.put(
                    hx + x,
                    y,
                    hz + z,
                    colour(mane, 0.9 + 0.2 * (8 - x)) if x >= 7 else b.skin(x, y, z, 2.6 + 0.2 * (z == 1)),
                )
    for x in range(3, 8):  # the jaw hangs open
        for y in (15, 16):
            b.dot(hx + x, y, hz - 1, 2.2)
            if x > 4 and drop > 0:
                b.dot(hx + x, y, hz - 2, 2.0)
    for y in (14, 17):
        b.put(hx + 7, y, hz, colour("bone", 4.0))
        b.put(hx + 5, y, hz, colour("bone", 3.6))  # teeth
        b.put(hx + 4, y - (1 if y == 14 else -1), hz + 3, colour("rust", 4.0))  # eyes
    for s, y0 in ((-1, 13), (1, 17)):  # round ears
        for y in (y0, y0 + 1):
            for z in (5, 6, 7):
                if z == 7 and y in (13, 18):
                    continue
                b.put(hx + 1, y, hz + z - 1, colour(mane, 1.2) if z == 7 else b.skin(hx, y, z, 1.6))
    for k, z in enumerate(range(13, 21)):  # the mane: a dark crest from the brow down the back
        cx, t = centre(min(z, 19))
        bx = int(round(cx - (2.2 + 1.3 * t))) if z <= 19 else hx - 1 + (z - 20)
        zz = z + lift if z <= 19 else hz + 4 + (z - 20) * 0 + (1 if z > 20 else 0)
        for y in (15, 16):
            b.put(bx - 1 if z <= 19 else bx, y, zz, colour(mane, 0.5 + 0.3 * h(k, y, 0)))
            b.put(bx if z <= 19 else bx, y, zz + (0 if z <= 19 else -1), colour(mane, 0.8))
            if k % 2 == 0 and z <= 19:
                b.put(bx - 2, y, zz, colour(mane, 0.4))
    sx, sz = centre(18)[0], 18 + lift  # arms: the near one hangs, the far one holds the spear
    b.limb(((sx, sz), (sx - 1 + ndx * 0.4, sz - 5), (sx + 1 + ndx, sz - 8 + ndz)), (19, 20), 1.9)
    kx, kz = int(round(sx + 1 + ndx)), int(round(sz - 8 + ndz))
    for x in (0, 1, 2):
        for y in (19, 20):
            b.dot(kx + x, y, kz - 1, 2.6)
            b.dot(kx + min(x, 1), y, kz, 2.4)
    a = math.radians(spear)
    gx, gz = sx + 2 + thrust * 0.6 + 2 * math.sin(a), sz - 6 + (4 if spear > 45 else 0)
    b.limb(((sx, sz), (sx - 1 + thrust * 0.3, sz - 3 + (2 if spear > 45 else -1)), (gx, gz)), (11, 12), 1.9)
    for k2 in range(-10, 25):  # the spear: a dark shaft, a bone point
        k = k2 / 2
        cx, cz = gx + math.sin(a) * k, gz + math.cos(a) * k
        tip = k > 9.5
        if quack and tip:
            continue
        for dz in (0, 1):
            for dx_ in (0, 1):
                b.put(
                    cx + dx_,
                    10,
                    cz + dz,
                    colour("bone", 3.4 + 0.2 * (k - 9.5)) if tip else colour("bone", 0.9 + 0.3 * h(k2, 0, 0)),
                )
    for y in (10, 11):
        b.dot(gx, y, gz, 2.6)
        b.dot(gx + 1, y, gz, 2.6)
        b.dot(gx, y, gz + 1, 2.4)  # the hand closes on it
    if quack:  # the quack: a skull and herbs on the staff, a rag cowl, a satchel
        tx, tz = int(round(gx + math.sin(a) * 9.5)), int(round(gz + math.cos(a) * 9.5))
        for x in range(-1, 3):
            for y in (9, 10, 11):
                for z in range(0, 4):
                    if (x in (-1, 2)) + (y in (9, 11)) + (z in (0, 3)) >= 3:
                        continue
                    if tz + z < 32:
                        b.put(
                            tx + x,
                            y,
                            tz + z,
                            colour("plum", 3.6 if thrust > 0 else 0.3)
                            if (x == 2 and z == 2 and y != 10)
                            else colour("bone", 3.2 + 0.2 * z),
                        )
        if thrust > 0:  # sparks leap off the skull
            for k, (ox, oz) in enumerate(((3, 3), (4, 1), (3, -1), (5, 3))[: 1 + thrust]):
                if tz + oz < 32:
                    b.put(tx + ox, 10, tz + oz, colour("plum", 3.2 + 0.3 * k))
                    b.put(tx + ox - 1, 10, tz + oz, colour("plum", 2.6))
        for k, dy in enumerate((9, 11)):  # bunches of herbs hang under it
            for z in range(1, 4 + k):
                if b.occ[tx, dy, tz - z + 1] or z == 1:
                    b.put(tx, dy, tz - z, colour("moss", 2.0 + 0.4 * z))
        cx, t = centre(17)  # a satchel on the near hip, strap across the chest
        for x in (0, 1, 2):
            for z in (0, 1, 2):
                b.put(int(cx) - 2 + x, 21, 12 + lift + z, colour("plum", 1.6 + 0.3 * z)) if b.occ[
                    int(cx) - 2 + x, 20, 12 + lift + z
                ] else None
        for z in range(13, 20):
            c2, t2 = centre(z)
            fx = int(round(c2 + 2.2 + 1.3 * t2))
            for x in range(fx + 1, fx - 6, -1):
                if b.occ[x, 14 + (z - 13), z + lift]:
                    b.put(x, 14 + (z - 13), z + lift, colour("plum", 2.2))
                    break
    return b
