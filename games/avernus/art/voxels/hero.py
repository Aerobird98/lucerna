# The hero: a wanderer in a hooded cloak. Taller and straighter than a goblin,
# a pale face deep in the hood, a cloak that swings behind, a sword in the far
# hand and a lantern on the near hip: the one warm light it carries down.
import math

import numpy as np

from kit import Body, colour, standing, trim

# lift, lean, head drop, near foot (dx, up), far foot (dx, up), near hand (dx, dz), sword angle (degrees forward from upright), cloak swing
IDLE = standing(
    (
        (0, 0, 0, (0, 0), (0, 0), (0, 0), 15, 0),
        (1, 0, 0, (0, 0), (0, 0), (0, 0), 15, 0),
        (1, 0, 1, (0, 0), (0, 0), (0, 1), 20, 1),
        (0, 0, 1, (0, 0), (0, 0), (0, 0), 18, 0),
    )
)
WALK = (
    (-1, 3, 0, (5, 0), (-4, 1), (-4, 1), 30, 3),
    (1, 2, 0, (2, 0), (-1, 4), (-2, 0), 20, 4),
    (3, 0, 0, (-1, 0), (3, 3), (2, 1), 8, 2),
    (-1, 3, 0, (-4, 1), (5, 0), (4, 2), 30, 3),
    (1, 2, 0, (-1, 4), (2, 0), (2, 0), 20, 4),
    (3, 0, 0, (3, 3), (-1, 0), (-3, 1), 8, 2),
)
SLASH = (
    (2, -2, 0, (-2, 0), (0, 0), (-2, 2), -55, -1),
    (1, 2, 0, (3, 0), (-1, 0), (2, 1), 40, 3),
    (-1, 5, 1, (6, 0), (-3, 1), (4, 0), 105, 5),
    (0, 3, 1, (4, 0), (-1, 0), (2, 0), 125, 3),
    (0, 0, 0, (1, 0), (0, 0), (0, 0), 40, 1),
)
# It shoots: the far arm holds the bow out, the near hand draws the string (the last two: how far, and where a sling is in its round).
SHOT = (
    (0, 0, 0, (-1, 0), (2, 0), (0, 0), 90, 0, 1, -20),
    (0, -1, 0, (-2, 0), (3, 0), (0, 0), 90, 0, 3, -120),
    (0, -1, 0, (-2, 0), (3, 0), (0, 0), 90, 0, 5, -220),
    (0, 0, 0, (-2, 0), (3, 0), (0, 0), 90, 1, 0, 60),
    (0, 1, 0, (-2, 0), (3, 0), (0, 0), 90, 2, 0, 110),
    (0, 0, 0, (-1, 0), (2, 0), (0, 0), 90, 1, 0, 130),
)


# ---- what it holds ----
# A weapon is told in its own space, voxel by voxel, so it has no hole at any angle: k along it from the hand, e across it (the way
# it cuts is e < 0, down when it is swung), d to the side. Each gives (family, tone) or None. None is longer than the hero is high.

THIN = 0.5  # half as thick as a line must be to go from voxel to voxel by their faces, at the angle it is held


def haft(k, e, d, long, tone=2.1):
    return (
        ("gold", tone - 0.05 * k + (0.5 if -1 < k < 1.5 else 0))
        if -2 <= k <= long and abs(e) <= THIN and d == 0
        else None
    )


def dagger(k, e, d):
    if d:
        return None
    if 1 <= k < 2 and abs(e) <= 1.6:
        return "slate", 2.0
    if -1.5 <= k < 1 and abs(e) <= THIN:
        return "rust", 1.4
    if 2 <= k <= 7.5 and -1.6 * min(1, (7.8 - k) / 2.5) <= e <= THIN:
        return "slate", 3.0 + k * 0.12


def sword(k, e, d):
    if d:
        return None
    if -2.5 <= k < -1 and abs(e) <= 1:
        return "gold", 3.0  # as the one on the floor: pommel, bound grip, guard, blade
    if -1 <= k < 1 and abs(e) <= THIN:
        return "rust", 1.2
    if 1 <= k < 2.4 and abs(e) <= 2.6:
        return "gold", 3.4
    if 2 <= k <= 12 and -1.6 * min(1, (12.4 - k) / 2.5) <= e <= THIN:
        return "slate", 2.9 + 0.08 * k + (0.3 if e < -0.6 else 0)


def axe(k, e, d):
    if 6.5 <= k <= 12 and -5.4 <= e <= -0.6 and abs(k - 9.2) <= 1.3 + (-e - 0.6) * 0.42 and d == 0:
        return "slate", 2.0 + (-e) * 0.36
    if 7.6 <= k <= 10.8 and 0.6 < e <= 1.8 and d == 0:
        return "slate", 1.7
    return haft(k, e, d, 12)


def mace(k, e, d):
    if (
        7 <= k <= 11.4
        and max(abs(k - 9.2), abs(e), abs(d) * 1.4) * 0.6 + (abs(k - 9.2) + abs(e) + abs(d) * 1.4) * 0.4 <= 2.6
    ):
        return "slate", 1.7 + (k - 7) * 0.25 + (0.7 if round(e) % 2 == 0 and round(k) % 2 else 0)
    return haft(k, e, d, 9)


def pick(k, e, d):
    if d == 0 and abs(e) <= 6 and abs(k - (11 - e * e * 0.075)) <= (1.3 if abs(e) < 3.4 else 0.8):
        return "slate", 1.9 + abs(e) * 0.28
    return haft(k, e, d, 11)


def torch(k, e, d):
    if 6 <= k < 8 and abs(e) <= 1.2:
        return "bone", 1.6
    if 8 <= k <= 13 and abs(e) + abs(d) * 0.8 <= 2.3 - (k - 8) * 0.38 + 0.3:
        return ("gold", 4.0 - (k - 8) * 0.25) if k < 10.5 else ("rust", 3.6 - (k - 10.5) * 0.4)
    return haft(k, e, d, 7)


def spear(k, e, d, long=15.0, back=-9, tip="slate"):
    if d:
        return None
    if long - 4 <= k <= long and abs(e) <= min(1.7, 0.5 + (long - k) * 0.55):
        return tip, 3.0 + (k - long + 4) * 0.2
    if long - 5 <= k < long - 4 and abs(e) <= 0.9:
        return "rust", 1.8
    if back <= k < long - 5 and abs(e) <= THIN:
        return "gold", 2.4 - abs(k) * 0.03


# What it shoots with: k along it, e across (forward is e < 0), d to the side. The string is DRAWN back by so much, with an arrow on it.

DRAWN = 0


def bow(k, e, d, long=8.5, bend=3.0, horn=False):
    if d:
        return None
    t = abs(k) / long
    if t <= 1 and abs(e - bend * t * t) <= 0.55 + 0.45 * (1 - t):
        return ("rust", 1.5) if abs(k) <= 1.5 else ("bone", 3.4) if horn and t > 0.75 else ("gold", 1.9 + 1.2 * t)
    if t <= 1 and abs(e - bend - DRAWN * (1 - t)) <= 0.5 + 0.5 * DRAWN / long:
        return "bone", 3.4
    if DRAWN and abs(k) < 0.5 and -4 <= e <= bend + DRAWN:
        return ("slate", 3.2) if e < -2 else ("gold", 2.8)


def crossbow(k, e, d):
    """k along the stock, d along the bow's arms."""
    if abs(d) <= 6 and abs(e) < 0.6 and abs(k - (6 - abs(d) * 0.4)) <= 0.8:
        return "slate", 2.2 + abs(d) * 0.15
    if abs(d) <= 5 and abs(e) < 0.6 and abs(k - (3.4 - DRAWN * 0.7 * (1 - abs(d) / 6))) <= 0.6:
        return "bone", 3.4
    if -6 <= k <= 7 and abs(e) <= (1.0 if k < -2 else 0.6) and d in (0, 1):
        return "gold", 1.6 + 0.08 * k


def sling(k, e, d):
    if d:
        return None
    if 7 <= k <= 9.5 and abs(e) <= 1.6:
        return ("slate", 3.0) if abs(k - 8.2) < 0.9 and abs(e) < 0.9 else ("rust", 1.8)
    if 0 <= k < 7 and abs(abs(e) - 0.5 * min(1, k / 3)) <= THIN:
        return "rust", 2.4


RANGED = dict(
    shortbow=lambda k, e, d: bow(k, e, d, horn=True),
    longbow=lambda k, e, d: bow(k, e, d, 12.0, 3.2),
    crossbow=crossbow,
    sling=sling,
)


def aim(b, what, gx, gz, drawn, whirl):
    """What it shoots with, held out in the far hand."""
    global THIN, DRAWN
    DRAWN = drawn
    a = math.radians(whirl) if what == "sling" else math.pi / 2 if what == "crossbow" else 0.0
    s, c = math.sin(a), math.cos(a)
    THIN = 0.5 * (abs(s) + abs(c)) + 0.03
    for x in range(32):
        for z in range(32):
            for d in range(-6, 7):
                dx, dz = x - gx - (what != "sling"), z - gz
                got = RANGED[what](dx * s + dz * c, -(dx * c - dz * s), d)
                if got:
                    b.put(x, 10 + d, z, colour(*got))
    DRAWN = 0
    for y in (10, 11):
        b.dot(gx, y, gz, 3.0, "bone")


def sling_on(b, what, back):
    """What it shoots with, slung aslant over its back; `back` gives the x behind the cloak at a height."""
    global THIN
    s = c = math.sqrt(0.5)
    THIN = 0.74
    for y in range(32):
        for z in range(32):
            dy, dz = y - 15.5, z - (15 if what != "sling" else 12)
            k, e = dy * s + dz * c, dy * c - dz * s
            got = (
                RANGED[what](k, 0, round(e))
                if what == "crossbow"
                else RANGED[what](k if what != "sling" else k + 5, e + 1.5 * (what != "sling"), 0)
            )
            if got:
                for x in range(back(z), max(back(z), back(z + 1)) + 1):
                    b.put(x, y, z, colour(*got))  # where it leans it steps by faces


WEAPONS = dict(
    dagger=dagger,
    sword=sword,
    axe=axe,
    mace=mace,
    pick=pick,
    torch=torch,
    knives=dagger,
    spears=spear,
    javelins=lambda k, e, d: spear(k, e, d, 13.0, -7, "gold"),
)


def hold(b, what, gx, gz, a):
    """A weapon in the far hand, a voxel before it, turned by the angle a from upright."""
    global THIN
    form = WEAPONS[what]
    s, c = math.sin(a), math.cos(a)
    THIN = 0.5 * (abs(s) + abs(c)) + 0.03
    b.glow = np.zeros(b.occ.shape, bool)
    for x in range(32):
        for z in range(32):
            dx, dz = x - gx, z - gz - 1
            if abs(dx) + abs(dz) > 26:
                continue
            for d in (-1, 0, 1):
                got = form(dx * s + dz * c, -(dx * c - dz * s), d)
                if got is None:
                    continue
                b.put(x, 9 + d, z, colour(*got))
                b.glow[x, 9 + d, z] = what == "torch" and dx * s + dz * c >= 8
    for y in (9, 10):
        b.dot(gx, y, gz + 1, 3.0, "bone")


# ---- what it wears: the trunk (part "trunk"), the sleeves, and for a robe what falls to its feet ----


def clad(what, part, x, y, z):
    """(family, tone) of a voxel of the clothes, as those of the thing on the floor (items.wear); z from the belt up, 0 to 8;
    x is 2 on the chest, and 3 on what stands out before it (None: nothing does)."""
    if x == 3 and (what != "banded" or z in (0, 4, 8) or not 13 <= y <= 18):
        return None
    if what == "leather":
        if part == "trunk" and z in (1, 2):
            return ("gold", 3.2) if x == 2 and y in (15, 16) else ("rust", 1.0 + 0.3 * (z - 1))  # its belt and buckle
        if part == "trunk" and x == 2 and y == 15:
            return "rust", 1.2  # a seam down the front
        return "gold", 1.5 + 0.09 * z
    if what == "scale":
        return ("slate", 1.7 + 0.12 * z + (0.75 if (z + (y // 2) % 2) % 2 else 0))
    if what == "banded":  # two broad plates that stand out, dark where they meet, a rivet at each end
        if z in (0, 4, 8) and part == "trunk":
            return "slate", 1.0 + 0.06 * z
        if x == 3 and z in (2, 6) and y in (13, 18):
            return "gold", 3.2
        return "dusk", 2.5 + 0.06 * z + 0.3 * ((z - 1) % 4)  # the steel of a sword: scales are the duller iron
    if what == "robe":
        return ("plum", 1.5 + 0.11 * z + (0.4 if y % 4 == 0 else 0)) if z != 2 else ("gold", 3.0)


def sleeve(b, what, points, ys):
    """The upper arm in the armour, with a plate on the shoulder; a robe's sleeve goes to the hand."""
    if what is None:
        return
    fam, tone = clad(what, "sleeve", 0, 1, 7)
    b.limb(
        points[:2]
        if what != "robe"
        else (points[0], points[1], ((points[1][0] + points[2][0]) / 2, (points[1][1] + points[2][1]) / 2)),
        ys,
        lambda x, y, z: tone,
        2,
        fam,
    )
    if what != "robe":
        (x, z) = points[0]
        for i in range(-1, 3):
            for y in ys:
                b.dot(x + i, y, z + 1, tone + 0.7, fam)


class Gear:
    """Only what a thing worn or held adds to the figure without it, at its place in every pose: the game lays it over the figure."""

    def __init__(self, pose, **gear):
        bare, clothed = hero(pose, weapon=None), hero(pose, **{"weapon": None, **gear})
        self.occ = clothed.occ & (~bare.occ | (clothed.rgb != bare.rgb).any(-1))
        self.rgb = clothed.rgb
        self.glow = getattr(clothed, "glow", np.zeros(self.occ.shape, bool)) & self.occ


def hero(pose, cloak="blood", cloth="dusk", weapon="sword", armour=None, ranged=None):
    """`weapon` is in its hand, `ranged` on its back; when it shoots (a pose of SHOT) that is in its hand."""
    lift, lean, drop, nfoot, ffoot, (ndx, ndz), sword, swing = pose[:8]
    shoots = len(pose) > 8
    b = Body(cloak, 0.25)

    def cx(z):
        return 14 + lean * (z - 8) / 10.0

    for ys, (dx, up) in (((17, 18), nfoot), ((13, 14), ffoot)):  # legs: straight, in dark breeches, boots
        far = 0.5 if ys[0] < 15 else 0
        b.limb(
            ((14, 9 + lift), (14.5 + dx * 0.5, 5 + up * 0.5 + lift * 0.5), (14 + dx, 2 + up)),
            ys,
            lambda x, y, z: 1.6 - far,
            2,
            cloth,
        )
        for x in range(3):
            for y in ys:
                b.dot(14 + dx + x, y, up, 0.9 - far + 0.4 * (x == 2), "bone")
                b.dot(14 + dx + min(x, 1), y, up + 1, 1.2 - far, "bone")
    for z in range(9, 18):  # the trunk: a tunic, belted
        c = int(round(cx(z)))
        for x in range(c - 2, c + 3):
            for y in range(12, 20):
                edge = (x in (c - 2, c + 2)) + (y in (12, 19)) + (z == 17)
                if edge >= 2 or (y in (12, 19) and z < 12):
                    continue
                if z == 11:
                    b.dot(
                        x,
                        y,
                        z + lift,
                        1.2 + 2.6 * (x == c + 2 and y in (15, 16)),
                        "bone" if not (x == c + 2 and y in (15, 16)) else "gold",
                    )
                else:
                    b.dot(x, y, z + lift, 1.6 + 0.2 * (z - 9) * 0.5 + 0.5 * (x >= c + 1), cloth)
                if armour:
                    fam, tone = clad(armour, "trunk", x - c, y, z - 9)
                    b.dot(x, y, z + lift, tone + 0.4 * (x >= c + 1), fam)
                if armour and x == c + 2 and clad(armour, "trunk", 3, y, z - 9):
                    fam, tone = clad(armour, "trunk", 3, y, z - 9)
                    b.dot(x + 1, y, z + lift, tone + 0.4, fam)
    if armour == "robe":  # it falls to the feet, and parts a little at the step
        for z in range(2, 9):
            c = int(round(cx(9)))
            wide = (8 - z) // 3
            step = round(max(nfoot[0], ffoot[0], 0) * (9 - z) / 14)
            back = round(min(nfoot[0], ffoot[0], 0) * (9 - z) / 14)
            for x in range(c - 2 + back, c + 3 + step):
                for y in range(12 - (wide > 1), 20 + (wide > 0)):
                    if (x in (c - 2 + back, c + 2 + step)) and y in (12 - (wide > 1), 19 + (wide > 0)):
                        continue
                    b.dot(
                        x, y, z + lift, 0.9 + 0.1 * z + (0.4 if y % 4 == 0 else 0) + 0.3 * (x >= c + 2 + step), "plum"
                    )
    for z in range(3, 19):  # the cloak: from the shoulders down the back, swinging
        t = (18 - z) / 15.0
        c = int(round(cx(max(z, 9)))) - 3 - round(swing * t * t * 1.5 + t * 1.5)
        wide = 3 + round(3 * t)
        for y in range(15 - wide + 1, 16 + wide):
            ragged = z < 5 and (y + z) % 3 == 0
            if ragged:
                continue
            for x in (c - 1, c, c + 1):
                if x == c - 1 and (z > 12 or abs(y - 15.5) > wide - 2):
                    continue  # the cloak thickens and flares toward the hem
                if abs(y - 15.5) > wide - 1 and x == c:
                    continue
                b.dot(x, y, z + lift, 1.2 + 1.0 * (1 - t) - 0.35 * (y % 3 == 0) + 0.3 * (x == c + 1))
            for x in range(c + 2, int(round(cx(max(z, 9)))) - 1):  # it stays joined to the back
                if z >= 9 and 13 <= y <= 18:
                    b.dot(x, y, z + lift, 1.0)
    hz = 18 + lift - drop  # the head in its hood
    hx = int(round(cx(18))) - 1
    for x in range(0, 6):
        for y in range(12, 20):
            for z in range(0, 7):
                if (x in (0, 5)) + (y in (12, 19)) + (z in (0, 6)) >= 2:
                    continue
                face = x == 5 and 13 < y < 18 and 0 < z < 5
                if face:
                    c = (
                        colour("bone", 3.4 - 0.5 * (z == 4)) if z < 4 else colour("gold", 0.8)
                    )  # the face, a fringe of hair above
                else:
                    c = b.skin(x, y, z, 1.1 + 0.15 * z + 0.2 * x - 0.4 * (x == 0))
                b.put(hx + x, y, hz + z, c)
    for y in (14, 17):
        b.put(hx + 5, y, hz + 3, colour("dusk", 0.6))  # the eyes
    for x, z in ((1, 7), (0, 7), (-1, 7), (-1, 6)):  # the hood's point falls back
        for y in (15, 16):
            b.dot(hx + x, y, hz + z, 1.8 - 0.3 * (1 - x))
    for y in range(13, 19):
        b.dot(hx + 6, y, hz + 5, 2.2) if y not in (13, 18) else None  # the hood's brim shades the face
    sz = 16 + lift  # the near arm swings by the lantern
    sx = int(round(cx(16)))
    ndx = ndx * 0.7  # the lantern is no weight to swing far
    kx, kz = int(round(sx + 2 + ndx)), int(round(sz - 5 + ndz))
    gx, gz = sx + 9, sz - 1  # where it holds a bow out
    if shoots:  # the near arm reaches across to the string; the lantern hangs on the belt
        near = ((sx, sz), (sx + 1, sz - 3))
        hand = max(sx + 3, gx - 2 - pose[8])
        b.limb(near, (20, 21), lambda x, y, z: 2.0, 2, cloth)
        sleeve(b, armour, near + (near[1],), (20, 21))
        for i in range(17):
            t = i / 16.0
            x, y, z = near[1][0] + 1 + (hand - near[1][0] - 1) * t, 20 - 8 * t, near[1][1] + (gz - near[1][1]) * t
            for dx in (0, 1):
                for dy in (0, 1):
                    for dz in (0, 1):
                        b.dot(
                            x + dx - (t == 1),
                            y + dy,
                            z + dz - 1,
                            3.3 if t > 0.85 else 2.0,
                            "bone" if t > 0.85 else cloth,
                        )
        kx, kz = sx - 1, sz - 6
        for y in (19, 20, 21):
            b.put(kx + 1, y, kz, colour("bone", 1.0))
    else:
        b.limb(((sx, sz), (sx + ndx * 0.4, sz - 3), (kx, kz)), (20, 21), lambda x, y, z: 2.0, 2, cloth)
        sleeve(b, armour, ((sx, sz), (sx + ndx * 0.4, sz - 3), (kx, kz)), (20, 21))
        for x in (0, 1):
            for y in (20, 21):
                b.dot(kx + x, y, kz - 1, 3.3, "bone")
    for z in range(0, 5):  # the lantern hangs from the near hand
        for x in (-1, 0, 1):
            for y in (22, 23):
                if z == 4:
                    c = colour("bone", 1.0) if x == 0 else None  # the ring
                elif z in (0, 3):
                    c = colour("bone", 0.9)
                else:
                    c = colour("gold", 4.0 if x == 0 else 3.3)
                if c is not None and kz - 6 + z >= 0:
                    b.put(kx + 1 + x, y, kz - 6 + z, c)
    for y in (21, 22):
        b.put(kx + 1, y, kz - 1, colour("bone", 1.0))
    b.put(kx + 1, 22, kz - 2, colour("bone", 1.0))
    a = math.radians(sword)  # the far arm and the sword
    if not shoots:
        gx, gz = (
            int(round(sx + 3 + 2 * math.sin(a))),
            int(round(sz - 5 + (4 if sword > 60 else 0) + (6 if sword < 0 else 0))),
        )
    far = ((sx, sz), (sx + 4, sz - 1) if shoots else (sx + 1, sz - 3 + (3 if sword < 0 else 0)), (gx, gz))
    b.limb(far, (10, 11), lambda x, y, z: 2.0, 2, cloth)
    sleeve(b, armour, far, (10, 11))
    for x in (0, 1):
        for y in (10, 11):
            b.dot(gx + x, y, gz, 3.3, "bone")
    if weapon and not shoots:
        hold(b, weapon, gx, gz, a)
    if ranged and shoots:
        aim(b, ranged, gx, gz, *pose[8:])
    if ranged and not shoots:
        rows = b.occ[:, 14:18].any(1)
        behind = [int(np.argmax(rows[:, z])) - 1 if rows[:, z].any() else 0 for z in range(32)]
        top, low = (
            16 + lift,
            9 + lift,
        )  # a straight thing: it leans as the cloak does and stands free over the shoulders
        sling_on(b, ranged, lambda z: round(behind[top] + (behind[low] - behind[top]) * max(0, top - z) / 7.0))
    return trim(b)
