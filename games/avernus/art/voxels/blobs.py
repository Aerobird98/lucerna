# The creatures without limbs: a fire elemental, an acid mound, a bloat.
# Their bodies are stacks of cut slices whose size and centre follow a wave,
# so the pose is a phase and a few pushes; the motion is in the whole body.
import math

import numpy as np

import flames
from kit import Body, colour, h, standing, trim


def slice_(b, cx, cy, z, rx, ry, tone, fam=None):
    """One layer: a box with its corners cut, coloured by tone(d) where d is 0 at the core and 1 at the rim."""
    for x in range(int(cx - rx - 1), int(cx + rx + 2)):
        for y in range(int(cy - ry - 1), int(cy + ry + 2)):
            ax, ay = abs(x - cx) / max(rx, 0.5), abs(y - cy) / max(ry, 0.5)
            if ax > 1 or ay > 1 or ax + ay > 1.55:
                continue
            b.dot(x, y, z, tone(max(ax, ay), x, y), fam)


# its wave in quarters of a turn, hover lift, lean, near fist (dx, dz), far fist (dx, dz)
FIRE_IDLE = standing(
    ((0, 0, 0, (0, 0), (0, 0)), (1, 1, 0, (0, 0), (0, 1)), (2, 1, 0, (0, 1), (0, 0)), (3, 0, 0, (0, 0), (0, 0)))
)
FIRE_MOVE = (
    (0, 0, 2, (-2, 1), (2, 0)),
    (0.7, 1, 3, (-1, 0), (1, 0)),
    (1.3, 1, 3, (1, 0), (-1, 1)),
    (2, 0, 2, (2, 0), (-2, 1)),
    (2.7, 1, 3, (1, 0), (-1, 0)),
    (3.3, 1, 3, (-1, 1), (1, 0)),
)
FIRE_LASH = (
    (1, 2, -4, (-6, 9), (2, 1)),
    (2, 0, 4, (5, 7), (-2, 1)),
    (3, 0, 6, (9, 3), (-4, 2)),
    (0, 0, 4, (6, 1), (-2, 1)),
    (1, 0, 0, (0, 0), (0, 0)),
)


def fire(pose, fam="rust", metal="slate"):
    """A fire elemental: a body of flame (flames.py, the same fire as everywhere) held together by dark hard parts. No legs, a
    whirl that widens into a torso like a triangle on its point; the head is a flame with a dark face; plates of rock on chest
    and shoulders, metal rings on heavy fists. `glow` marks what burns: it is drawn by its own light."""
    ph, lift, lean, near, far = pose
    b = Body(fam, 0.25)
    heat = {}

    def cx(z):
        return 13 + lean * z / 22.0

    def burn(x, y, z, v):
        heat[(x, y, z)] = max(v, heat.get((x, y, z), -9))

    def layer(
        mx, my, z, rx, ry, v, cool=0.45
    ):  # one layer of the body: hot in the middle of the view, cooler to its sides
        for x in range(int(mx - rx) - 1, int(mx + rx) + 3):
            for y in range(int(my - ry) - 1, int(my + ry) + 3):
                ax, ay = abs(x - mx) / rx, abs(y - my) / ry
                if ax <= 1.05 and ay <= 1.05 and ax**3 + ay**3 <= 1.4:
                    burn(x, y, z, v - (abs((x - mx) - (y - my)) / (rx + ry)) ** 1.5 * cool)

    z0 = 10 + lift
    sz = z0 + 9
    for z in range(z0 + 1):  # the whirl: it sways as one tongue does, its foot stays
        t = z / z0
        s = math.sin(t * 5.2 - ph * 1.57) * 1.7 * (1 - t) * min(1, t * 3)
        r = 3.0 - 1.4 * min(1, t * 3) + 1.9 * t
        layer(cx(z) + s, 15.5 - s, z, r, r, 1.08 - 0.2 * t, 0.85)
    for z in range(z0, z0 + 11):  # the torso: a triangle standing on its point
        t = (z - z0) / 10.0
        layer(cx(z), 15.5, z, 2.9 + 2.3 * t, 2.8 + 5.0 * t - (1.6 if t > 0.92 else 0), 0.98 - 0.42 * t)
    qx = int(round(cx(sz)))
    hz = z0 + 11
    hx = int(round(cx(hz))) + 1
    flames.tongue(
        heat, hx - 1, 15.5, hz - 1, 12, 4.2, ph, 0.1, 1.5, False, -0.3
    )  # the head is a flame, and its tip the hair
    for y0, p, high in ((9, 0.35, 9), (22, 0.7, 8)):
        flames.tongue(
            heat, qx - 1, y0, sz, high, 2.6, ph, p, 1.2, False, -0.2
        )  # the shoulders burn behind their plates
    arms = (((23, 24, 25), near), ((6, 7, 8), far))
    fists = []
    for ys, (dx, dz) in arms:
        ex, ez = int(round(cx(sz) - 1 + dx * 0.4)), sz - 5 + dz // 2
        fx, fz = int(round(cx(sz) + 2 + dx)), sz - 11 + dz
        fists.append((fx, fz, ys))
        arm = Body(fam)
        arm.limb(((cx(sz), sz), (ex, ez)), ys, 2, 2)
        arm.limb(((ex, ez), (fx, fz + 4)), ys, 2, 3)
        for x, y, z in np.argwhere(arm.occ):
            burn(x, y, z, 0.62 - 0.12 * abs(y - ys[1]))
        for x in range(-1, 4):  # a fist of white fire under a cuff of metal
            for y in range(ys[0] - 1, ys[2] + 2):
                for z in range(6):
                    if (x in (-1, 3)) + (y in (ys[0] - 1, ys[2] + 1)) + (z in (0, 5)) < 2:
                        burn(fx + x, y, fz + z, 1.0 - 0.09 * z)
    b.glow = np.zeros(b.occ.shape, bool)
    for (x, y, z), v in heat.items():
        if min(x, y, z) >= 0 and max(x, y, z) < 32 and v > 0:
            f_, tone = flames.colour(v)
            b.put(x, y, z, colour(f_, tone))
            b.glow[x, y, z] = True

    def rock(x, y, z, tone, f_=None):
        x, y, z = int(x), int(y), int(z)
        if 0 <= x < 32 and 0 <= y < 32 and 0 <= z < 32:
            b.put(x, y, z, colour(f_ or metal, tone + 0.25 * h(x, y, z)))
            b.glow[x, y, z] = False

    for z in range(z0 + 2, z0 + 9):  # a plate of rock on the chest, split by one crack that opens on the heart
        zz = z - z0
        wide = 2 + zz * 0.45
        for y in range(8, 24):
            if abs(y - 15.5) > wide or abs(y - (15.5 + 1.6 * math.sin(zz * 1.4))) < (1.6 if zz in (5, 6) else 0.9):
                continue
            xs = [x for x in range(32) if b.occ[x, y, z] and abs(x - cx(z)) < 7]
            if xs:
                rock(max(xs), y, z, 0.7 + 0.09 * zz)
    for s_, ys in ((-1, (7, 8, 9, 10)), (1, (21, 22, 23, 24))):  # plates on the shoulders, a spike on each
        for x in range(qx - 2, qx + 4):
            for y in ys:
                for z in (sz, sz + 1, sz + 2):
                    if (x in (qx - 2, qx + 3)) + (y in (ys[0], ys[3])) + (z == sz + 2) < 2:
                        rock(x, y, z, 0.8 + 0.35 * (z - sz))
        outer = ys[0] if s_ < 0 else ys[3]
        for k in range(5):
            rock(qx + 1, outer - s_ * (k < 3), sz + 3 + k, 1.2 + 0.3 * k)
            if k < 3:
                rock(qx, outer - s_, sz + 3 + k, 1.0 + 0.2 * k)
        rock(qx + 1, outer - s_, sz + 6, 2.0)
    for y in range(13, 19):  # a dark face with eyes of light, a brow of rock over it
        for z in range(0, 5):
            if y in (13, 18) and z == 0:
                continue
            for x in (hx + 2, hx + 3) if z == 4 else (hx + 2,):
                eye = z == 2 and y in (14, 17)
                if eye:
                    b.put(x, y, hz + z, colour("gold", 4.0))
                    b.glow[x, y, hz + z] = True
                else:
                    rock(x, y, hz + z, 1.3 if z == 4 else 0.35)
            if not b.occ[hx + 1, y, hz + z]:
                rock(hx + 1, y, hz + z, 0.6)
    for s_, y0 in ((-1, 13), (1, 18)):  # horns of rock sweep out and up
        for k, (dy, dz) in enumerate(((0, 3), (1, 3), (2, 3), (2, 4), (3, 4), (3, 5), (3, 6), (3, 7))):
            for x in (hx, hx + 1):
                if k < 7 or x == hx:
                    rock(x, y0 + s_ * dy, hz + dz, 0.9 + 0.22 * k)
    for fx, fz, ys in fists:  # the cuff of metal, two rivets of gold
        for x in range(-1, 4):
            for y in range(ys[0] - 1, ys[2] + 2):
                for z in (3, 4):
                    if (x in (-1, 3)) + (y in (ys[0] - 1, ys[2] + 1)) < 2:
                        rock(fx + x, y, fz + z, 1.2 + 0.5 * (z - 3))
        for y in (ys[0], ys[2]):
            rock(fx + 3, y, fz + 3, 3.2, "gold")
    return trim(b)


# squash (wider and lower), lean, reach of the pseudopod, rise (rearing up)
ACID_IDLE = standing(((0, 0, 0, 0), (1, 0, 0, 0), (0, 0, 1, 0), (-1, 0, 0, 0)))
ACID_MOVE = 2 * ((1, 1, 3, 0), (0, 3, 6, 0), (-1, 1, 2, 1))
ACID_SLAM = ((-2, -2, 0, 6), (-1, 3, 4, 4), (2, 4, 8, 0), (2, 2, 6, 0), (0, 0, 1, 0))


def acid(pose, fam="acid"):
    squash, lean, reach, rise = pose
    b = Body(fam, 0.3)
    tall = 8 - squash + rise
    for z in range(0, tall):
        t = z / tall
        r = max(4.0, 7.5 + squash - 0.35 * rise) * (1 - t**1.6) ** 0.5 + (1.0 if z == 0 else 0)
        cx = 13 + lean * t * 1.2
        slice_(
            b,
            cx,
            15.5,
            z,
            max(1.0, r * 0.95),
            max(1.0, r),
            lambda d, x, y: 1.3 + 1.9 * t + 0.5 * (1 - d) + (0.5 if h(x // 2, y // 2, z // 2 + 5) > 0.3 else 0),
        )
    px0 = int(13 + max(4.0, 7.5 + squash - 0.35 * rise))
    for k in range(reach):  # a pseudopod creeps ahead
        for y in (14, 15, 16, 17) if k < reach - 1 else (15, 16):
            b.dot(px0 + k, y, 0, 2.2)
            if k < reach - 2:
                b.dot(px0 + k, y, 1, 2.8)
    for x, y, z in ((16, 12, 2), (11, 18, 3), (17, 17, 4)):  # what it has eaten shows through: bones
        if z < tall - 2:
            for d in range(3):
                q = int(round(x + lean * z / tall + d))
                if b.occ[q, y, z]:
                    b.put(q, y, z, colour("bone", 3.6 - 0.3 * d))
    top = tall - 1  # a skull rides on the top, half sunk
    sx = int(round(13 + lean * 1.1))
    for x in range(sx, sx + 4):
        for y in (14, 15, 16, 17):
            for z in (top - 1, top, top + 1):
                if (x in (sx, sx + 3)) + (y in (14, 17)) + (z == top + 1) >= 2:
                    continue
                b.put(x, y, z, colour("bone", 3.2 + 0.3 * (z - top) + 0.3 * h(x, y, z)))
    for y in (14, 17):
        b.put(sx + 3, y + (1 if y == 14 else -1), top, colour("plum", 0.4))  # its eye sockets
    for x, y in ((9, 11), (17, 20), (8, 18), (15, 10)):  # bubbles swell on the skin
        for z in range(tall, -1, -1):
            if b.occ[x, y, z]:
                if (x + y + squash + reach) % 2 == 0:
                    b.put(x, y, z + 1, colour(fam, 3.9))
                b.put(x, y, z, colour(fam, 3.6))
                break
    return b


# height of the bag, puff (bigger), the wave of the tendrils in quarters of a turn, forward drift
BLOAT_IDLE = standing(((12, 0, 0, 0), (13, 1, 1, 0), (13, 0, 2, 0), (12, -1, 3, 0)))
BLOAT_MOVE = (
    (12, 0, 0, 1),
    (12, 1, 0.7, 2),
    (13, 1, 1.3, 3),
    (13, 0, 2, 2),
    (13, -1, 2.7, 2),
    (12, -1, 3.3, 1),
)
BLOAT_BURST = ((12, 1, 0, 0), (12, 2, 1, 0), (12, 3, 2, 0), (12, 4, 3, 0))


def bloat(pose, fam="plum", gas="acid", kind=None):
    bz, puff, sway, drift = pose
    b = Body(fam, 0.25)
    r = 5.5 + puff * 0.7
    cx = 14 + drift
    for z in range(int(-r), int(r) + 1):  # the bag: a cut box, swollen in the middle
        t = abs(z) / r
        rr = r * (1 - t**2.2) ** 0.5
        slice_(
            b,
            cx,
            15.5,
            bz + 3 + z,
            rr,
            rr,
            lambda d, x, y: (
                1.4 + 1.4 * (z + r) / (2 * r) + 0.4 * (1 - d) - (0.6 if (x + y) % 5 == 0 and d > 0.7 else 0)
            ),
        )
    for y in (13, 18):  # slit eyes and a sewn mouth on the front
        for x in range(int(cx + r) + 1, int(cx) - 1, -1):
            if b.occ[x, y, bz + 4]:
                b.put(x, y, bz + 4, colour("rust", 3.8))
                b.put(x, y + (1 if y == 13 else -1), bz + 4, colour("rust", 3.2))
                break
    for y in range(13, 19):
        for x in range(int(cx + r) + 1, int(cx) - 1, -1):
            if b.occ[x, y, bz + 1]:
                b.put(x, y, bz + 1, colour(fam, 0.5 if y % 2 else 3.4))
                break
    for k, (ox, oy, long) in enumerate(
        ((-2, -2, 7), (1, 2, 9), (-1, 3, 6), (2, -3, 8), (-3, 1, 5))
    ):  # tendrils hang and sway
        px = cx + ox
        for i in range(long):
            z = bz + 3 - int(r) + 1 - i
            nx = cx + ox - round(1.2 * math.sin((i + k) * 0.8 + sway * math.pi / 2) * i / long + drift * i / long)
            for xx in range(round(min(px, nx)), round(max(px, nx)) + 1):
                b.put(xx, 15.5 + oy, z, colour(fam, 1.0 + 0.15 * i) if i < long - 1 else colour(gas, 3.4))
            px = nx

    def crown(ox, oy):  # the top voxel of the bag over a place
        x, y = int(cx + ox), int(15.5 + oy)
        zs = [z for z in range(32) if b.occ[x, y, z]]
        return (x, y, max(zs)) if zs else None

    if kind == "caustic":  # pale blisters, wet and shining
        for k, (ox, oy) in enumerate(((0, 0), (3, 2), (-3, 1), (1, -3), (-2, -3), (3, -1), (-1, 3))):
            p = crown(ox, oy)
            if p:
                b.put(*p, colour(gas, 3.6))
                b.put(p[0], p[1], p[2] + 1, colour(gas, 4.0)) if k < 3 else None
    if kind == "giddy":  # a pale spiral turns on its crown
        for i in range(14):
            a2 = i * 0.9 + sway * 1.57
            rr2 = 0.4 + i * 0.3
            p = crown(round(rr2 * math.cos(a2)), round(rr2 * math.sin(a2)))
            if p:
                b.put(*p, colour(fam, 4.0))
    if kind == "giddy":
        pass
    if kind == "marsh":  # moss and reeds grow on it, a marsh light flickers above
        for k, (ox, oy, tall) in enumerate(
            ((0, 0, 4), (2, 1, 2), (-2, 2, 3), (1, -2, 2), (-3, -1, 1), (3, -2, 1), (-1, 3, 1), (-1, -1, 1))
        ):
            p = crown(ox, oy)
            for i in range(tall):
                b.put(p[0], p[1], p[2] + 1 + i, colour("moss", 2.0 + 0.5 * i))
            if k == 0:
                for i in range(1 + int(sway) % 2):
                    b.put(p[0], p[1], p[2] + 1 + tall + i, colour("dusk", 3.6 + 0.4 * i))
    if kind == "spore":  # toadstools sprout from it, dust on their caps
        for k, (ox, oy, tall) in enumerate(((0, 1, 3), (3, -1, 2), (-3, 0, 2), (0, -3, 1))):
            p = crown(ox, oy)
            for i in range(tall):
                b.put(p[0], p[1], p[2] + 1 + i, colour("bone", 3.4))
            for dx, dy in ((0, 0), (1, 0), (-1, 0), (0, 1), (0, -1)):
                b.put(p[0] + dx, p[1] + dy, p[2] + 1 + tall, colour(gas, 3.0 + 0.6 * (dx == 0 and dy == 0)))
            if (k + int(sway)) % 4 == 0:
                b.put(p[0], p[1], p[2] + 2 + tall, colour(gas, 4.0))
    if puff > 2:  # about to burst: gas leaks from the seams
        for ox, oy in ((0, 1), (2, -2), (-3, 0)):
            for z in range(int(r), int(r) + puff - 1):
                b.put(cx + ox, 15.5 + oy, bz + 3 + z, colour(gas, 3.0 + 0.3 * (z - r)))
    return b
