# A cave bat on the wing. The body hangs upright in the air and the wings
# open sideways as standing membranes, so the creature shows the classic bat
# shape from the front and from the camera, not a blanket seen from above.
# Big head, tall ears, fangs; the wings carry the motion.
import math

from kit import ROUND, Body, colour, h, patched, slept, standing

# body height, body forward shift, wing angle (degrees: + up), sweep back (0..1), head drop
FLY = 2 * (
    (10, 0, 38, 0.2, 0),
    (9, 0, 28, 0.2, 0),
    (9, 0, 6, 0.3, 0),
    (10, 0, -16, 0.4, 0),
    (11, 0, -30, 0.4, 0),
    (11, 0, -20, 0.5, 0),
    (11, 0, 2, 0.4, 0),
    (10, 0, 24, 0.3, 0),
)
MOVE = (
    (10, 1, 42, 0.5, 0),
    (9, 2, 20, 0.6, 1),
    (9, 2, -10, 0.7, 1),
    (10, 2, -34, 0.7, 1),
    (11, 1, -14, 0.8, 0),
    (11, 1, 16, 0.6, 0),
)
BITE = (
    (13, -2, 60, 0.6, 0),
    (10, 3, 30, 1.0, 1),
    (7, 6, -10, 0.8, 2),
    (8, 4, -30, 0.4, 1),
    (10, 1, 15, 0.2, 0),
)
ASLEEP = tuple(("asleep", 5 <= t < 9) for t in range(ROUND))  # whether it draws breath
DEPTH = (4, 6, 7, 6, 7, 8, 7, 6, 6, 4, 3, 2)  # the membrane's depth: scallops between the fingers


def face(b, hx, hz, skin, eye=("rust", 3.8)):
    for x in range(0, 6):
        for y in range(13, 19):
            for z in range(0, 5):
                if (x in (0, 5)) + (y in (13, 18)) + (z in (0, 4)) >= 2:
                    continue
                b.dot(hx + x, y, hz + z, 1.5 + 0.25 * x - 0.5 * (z == 4) + 0.3 * (z == 0), patched(b.fam, x, y, z))
    for y in (15, 16):
        b.put(hx + 6, y, hz + 2, colour(skin, 2.4))
        b.put(hx + 6, y, hz + 1, colour(skin, 1.8))  # a snub nose
        b.put(hx + 5, y, hz, colour(skin, 0.6))  # the mouth's dark
    for y in (14, 17):
        b.put(hx + 5, y, hz + 3, colour(*eye))
        b.put(hx + 5, y, hz - 1, colour("bone", 4.0))
        b.put(hx + 5, y, hz, colour("bone", 3.6))  # fangs
    for s, y0 in ((-1, 14), (1, 17)):  # ears: tall, leaning out, pink inside
        for k in range(6):
            ys = (y0,) if k < 2 else (y0, y0 + s) if k == 2 else (y0 + s,)
            for y in ys:
                for x in (2, 3) if k < 5 else (2,):
                    b.put(hx + x, y, hz + 4 + k, colour(skin, 1.6 + 0.3 * k) if x == 3 else b.skin(hx, y, k, 1.0))


def asleep(breath, fam, skin):
    """On its belly with its eyes shut, and its wings folded along its sides."""
    b = Body(fam)
    for x, top in enumerate((2, 3, 4, 4, 4, 4, 4, 3, 3), 8):  # the trunk, its back arched
        top += breath and 10 <= x <= 14
        for y in range(14, 18):
            for z in range(top + (y in (15, 16))):
                b.dot(x, y, z, 0.9 + 0.16 * (x - 8) - 0.3 * (z == top), patched(fam, x, y, z + 6))
    face(b, 16, 0, skin, (skin, 0.4))
    for y in range(13, 19):  # the ruff
        for z in (1, 2, 3):
            if h(3, y, z + 77) >= -0.15 and (y not in (13, 18) or z == 2):
                b.put(16, y, z, colour(fam, 3.0 + 0.9 * h(3, y, z + 77)))
    for near, far in ((18, 19), (13, 12)):
        for x, top in enumerate((1, 2, 3, 4, 5, 6, 6, 5, 5, 4, 3, 2, 1), 4):
            top += breath and 8 <= x <= 12
            for z in range(top + 1):
                arm = z == top or z == top - 1 and x >= 9
                c = (
                    b.skin(x, near, z, 1.5 if arm else 0.7)
                    if arm or (x + z) % 4 == 0  # the fingers, folded like a fan
                    else colour(skin, 1.5 + 0.2 * z + 0.2 * h(x, 0, z))
                )
                for y in (near, far) if 6 <= x <= 14 else (near,):
                    b.put(x, y, z, c)
        b.put(10, far, 7 + breath, colour("bone", 3.0))  # the thumb claw on the wrist
    return slept(b)


def bat(pose, fam="dusk", skin="plum"):
    if pose[0] == "asleep":
        return asleep(pose[1], fam, skin)
    bz, dx, wing, sweep, drop = pose
    b = Body(fam)
    a = math.radians(wing)
    X = 12 + dx
    for z in range(0, 7):  # the body: upright, the back arched like a hook
        back = round(2.0 * math.sin(math.pi * (z + 0.5) / 7))  # the hump bulges backward at mid height
        fwd = 1 if z >= 5 else 0  # the shoulders lean forward under the head
        for x in range(-back + fwd, 4 + fwd):
            for y in range(14, 18):
                if (x in (-back + fwd, 3 + fwd)) + (y in (14, 17)) + (z in (0, 6)) >= 2:
                    continue
                front = x == 3 + fwd
                b.dot(
                    X + x,
                    y,
                    bz + z,
                    0.9 + 0.35 * (x + back) + (0.7 if front and z < 4 else 0) - (0.3 if x == -back + fwd else 0),
                    patched(fam, x, y, z + 6),
                )
    for y in range(13, 19):  # a ruff of pale fur under the neck, ragged
        for x in (3, 4, 5):
            for z in (3, 4, 5):
                tuft = h(x, y, z + 77)
                if x == 5 and (z != 4 or tuft < -0.1):
                    continue
                if y in (13, 18) and (x == 3 or z == 5 or tuft < 0):
                    continue
                if z == 3 and (y + x) % 2 == 0:
                    continue  # the lower edge hangs in tufts
                b.put(X + x, y, bz + z, colour(fam, 3.0 + 0.9 * tuft + 0.3 * (x - 3)))
    for y in (15, 16):  # feet with claws, hanging
        b.put(X + 1, y, bz - 1, colour(skin, 1.2))
        b.put(X + 2, y, bz - 1, colour(skin, 1.2))
        b.put(X + 3, y, bz - 1, colour("bone", 3.4))
    hx, hz = X + 1 + round(drop * 0.5), bz + 6 - drop  # the head: big, wide, low brow
    face(b, hx, hz, skin)
    sz = bz + 5  # the wings: standing membranes from the shoulders
    for s in (-1, 1):
        px, ptop, plo = X + 1, sz, sz - 3
        for k in range(0, 12):
            y = (14 if s < 0 else 17) + s * k
            rise = k * math.sin(a) if k <= 5 else 5 * math.sin(a) + (k - 5) * math.sin(a * 0.4 - 0.25)
            top = sz + round(rise)
            x = X + 1 - round(k * sweep * 0.45)
            lo = top - DEPTH[k]
            for z in range(min(lo, ptop - 1), max(top, plo + 1) + 1):  # reach the last column's span: no gaps
                bone = z >= top or k in (5, 8, 11)  # the arm along the top, fingers down from the wrist
                t = (top - z) / max(1, DEPTH[k])
                c = (
                    b.skin(x, y, z, 0.7 + 0.05 * k)
                    if bone
                    else colour(skin, 1.0 + 0.9 * t + 0.07 * k + 0.2 * h(x, y, z))
                )
                for xx in {x, px}:  # both columns where the wing steps back
                    b.put(xx, y, z, c)
            if k == 5:
                b.put(x, y, top + 1, colour("bone", 3.2))  # the thumb claw on the wrist
            px, ptop, plo = x, top, lo
    return b


# On the ground (its flight taken away): lift, head (dx, dz), near wrist dx, far wrist dx, elbows up
GROUND = standing(((0, (0, 0), 0, 0, 0), (0, (0, 1), 0, 0, 1), (1, (0, 1), 0, 0, 1), (0, (0, 0), 0, 0, 0)))
CRAWL = (
    (0, (1, 0), 3, -2, 0),
    (1, (1, 1), 1, 0, 2),
    (1, (0, 0), -1, 2, 1),
    (0, (1, 0), -2, 3, 0),
    (1, (1, 1), 0, 1, 2),
    (1, (0, 0), 2, -1, 1),
)
SNAP = (
    (1, (-2, 2), -1, -1, 3),
    (0, (3, 0), 3, 3, 0),
    (0, (4, -1), 3, 3, 0),
    (0, (1, 0), 1, 1, 0),
)


def grounded(pose, fam="dusk", skin="plum"):
    """The bat with its flight taken away: it crawls on its wrists, wings folded up like elbows."""
    lift, (hdx, hdz), near, far, up = pose
    b = Body(fam)
    for x in range(8, 16):  # the body: low, the back arched
        top = 4 + lift + (1 if 10 <= x <= 13 else 0)
        for y in range(14, 18):
            for z in range(1 + lift, top + 1):
                if (x in (8, 15)) + (y in (14, 17)) + (z in (1 + lift, top)) >= 2:
                    continue
                b.dot(x, y, z, 0.9 + 0.2 * (x - 8) + (0.8 if z == 1 + lift else 0) - 0.3 * (z == top), patched(fam, x, y, z - lift))
    for y in (15, 16):  # hind feet
        for x in (7, 8, 9):
            for z in range(0, 2 + lift):
                b.put(x, y, z, colour(skin, 1.1 + 0.1 * (x - 7)))
    hx, hz = 15 + hdx, 1 + lift + hdz
    for x in range(14, hx + 1):  # the neck
        for y in (15, 16):
            for z in range(2 + lift, hz + 3):
                b.dot(x, y, z, 1.4)
    face(b, hx, hz, skin)
    for y in range(13, 19):  # the ruff
        for z in (1, 2, 3):
            if h(3, y, z + 77) < -0.15 or (y in (13, 18) and z != 2):
                continue
            b.put(hx, y, hz + z - 1, colour(fam, 3.0 + 0.9 * h(3, y, z + 77)))
    for ys, dx in (((18, 19), near), ((13, 12), far)):  # folded wings: shoulder, elbow in the air, wrist on the ground
        ex, ez = 10, 9 + up + lift
        wx = 16 + dx
        b.limb(((13, 4 + lift), (ex, ez)), ys, lambda x, y, z: 1.5, 2)
        b.limb(((ex, ez), (wx, 1)), ys[1:], lambda x, y, z: 1.2, 2)
        for x in range(ex + 1, 14):  # the membrane hangs folded between arm and body
            for z in range(3 + lift, int(ez - (x - ex) * (ez - 4 - lift) / 3.0)):
                b.put(x, ys[1], z, colour(skin, 1.6 + 0.2 * (z - 3) + 0.2 * h(x, 0, z)))
        for x in (wx, wx + 1, wx + 2):
            b.put(x, ys[1], 0, colour("bone", 3.2) if x == wx + 2 else colour(skin, 1.0))
    return b
