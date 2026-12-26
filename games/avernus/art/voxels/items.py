# What is carried, built by the creatures' rules: an item is a small body with
# real volume, a way of resting (a pose), one part made big, and a colour run
# with a cause.
import numpy as np

import tiles as T
from kit import Body

IRON, WOOD = "slate", "gold"
C = 15  # the middle of the cell


def new():
    return Body("slate", 0.2)


def sword():
    """Driven straight into the floor and left. Straight, because a thin thing that leans breaks into
    steps on the grid. Blade 5 wide and 2 thick with a ridge down its middle that stands a voxel out
    (a real bevel for the light), rust only where it meets the ground, a guard wider and deeper than
    the blade with its ends turned down, a bound grip 3 thick, a heavy pommel."""
    b = new()
    for z in range(0, 12):  # the blade
        for x in range(13, 18):
            for y in (15, 16):
                rust = z < 2 and (x + z) % 2 == 0
                b.dot(
                    x, y, z, 1.8 if rust else 2.5 + z * 0.05 + (0.5 if x in (13, 17) else 0), "rust" if rust else IRON
                )
        b.dot(15, 17, z, 3.3 + z * 0.03, IRON)  # the ridge
    for x in range(10, 21):  # the guard
        for y in range(14, 19):
            for z in (12, 13):
                if x in (10, 20) and y in (14, 18):
                    continue
                if x in (11, 19) and z == 13:
                    continue
                b.dot(x, y, z, 2.3 + (z - 12) * 0.5 + (0.4 if y >= 17 else 0), "gold")
    for x in (10, 20):
        for y in (15, 16, 17):
            b.dot(x, y, 11, 2.0, "gold")  # its ends turned down
    for z in range(14, 18):  # the grip: a dark turn every other row
        for x in (14, 15, 16):
            for y in (15, 16, 17):
                if x != 15 and y != 16:
                    continue
                b.dot(x, y, z, 0.9 + (z % 2) * 0.7, "rust")
    for x in range(13, 18):  # the pommel
        for y in range(14, 19):
            for z in (18, 19, 20):
                if (x in (13, 17)) + (y in (14, 18)) + (z in (18, 20)) >= 2:
                    continue
                b.dot(x, y, z, 2.6 + (z - 18) * 0.4, "gold")
    return b


def axe():
    """Standing on its haft's foot, head up, as a creature would hold it. The head is the big part: a
    blade 9 wide that flares to 13 tall, 4 thick at the eye and 2 at the edge, the edge a light band 2
    wide, rust running down from the eye, a spike at the back. The haft is 3 thick, pale where hands go."""
    b = new()
    for z in range(0, 22):  # the haft
        for x in (14, 15, 16):
            for y in (15, 16, 17):
                if x != 15 and y != 16:
                    continue
                worn = 6 <= z <= 10
                b.dot(x, y, z, (2.5 if worn else 1.4) + z * 0.03, WOOD)
    for z in (2, 3):
        for x in (14, 15, 16):
            for y in (15, 16, 17):
                b.dot(x, y, z, 1.0, "rust")  # a binding at its foot
    for i, x in enumerate(range(17, 26)):  # the blade, toward +x
        half = (2, 2, 3, 3, 4, 5, 6, 6, 5)[i]
        for z in range(
            15 - half - (1 if i > 3 else 0) - (3 if i > 5 else 0), 15 + min(half, 4) + 1
        ):  # bearded: the edge hangs low
            for y in (14, 15, 16, 17, 18) if i < 2 else (15, 16, 17) if i < 6 else (16, 17):
                edge = i >= 7
                rust = i in (1, 2, 3) and z < 14 and (x + z) % 2 == 0
                b.dot(
                    x,
                    y,
                    z,
                    1.7 if rust else (3.5 if edge else 2.0 + i * 0.12 + (z - 10) * 0.04),
                    "rust" if rust else IRON,
                )
    for x in range(13, 17):  # the eye round the haft, and a spike behind
        for y in range(14, 19):
            for z in range(13, 18):
                if (x in (13,)) and (y in (14, 18)):
                    continue
                b.dot(x, y, z, 2.0 + (z - 13) * 0.1, IRON)
    for x in (10, 11, 12):
        for y in (16, 17) if x > 10 else (16,):
            for z in (15, 16) if x > 10 else (15,):
                b.dot(x, y, z, 2.6, IRON)
    return b


def scroll(seal=("rust", 2.2)):
    """A scroll lying as a scroll lies: a fat roll 6 thick along the tile with a wooden knob at each end, whose end shows
    the turns of the parchment (the camera sees it); its last turn has run out over the floor toward the camera with lines
    of writing on it, a curl at its edge and a torn corner; a ribbon of the kind's colour round the roll with a wax seal on top."""
    b = new()
    for x in range(7, 24):  # the roll
        for dy in range(6):
            for dz in range(6):
                if dy in (0, 5) and dz in (0, 5):
                    continue
                ring = max(abs(dy - 2.5), abs(dz - 2.5))
                band = x in (14, 15, 16)
                if x == 23:
                    b.dot(x, 11 + dy, dz, 3.4 if ring > 2 else 1.9 if ring > 1 else 3.0, "bone")
                    continue  # the turns, on the end the camera sees
                b.dot(
                    x,
                    11 + dy,
                    dz,
                    (seal[1] - 0.3 + dz * 0.1) if band else 2.5 + dz * 0.2 + (0.3 if dy == 5 else 0),
                    seal[0] if band else "bone",
                )
    for x0 in (5, 24):  # the knobs
        for x in (x0, x0 + 1):
            for dy in (2, 3):
                for dz in (2, 3):
                    b.dot(x, 11 + dy, dz, 1.5, WOOD)
    for x in (4, 26):
        for dy in (1, 2, 3, 4):
            for dz in (1, 2, 3, 4):
                if dy in (1, 4) and dz in (1, 4):
                    continue
                b.dot(x, 11 + dy, dz, 1.9 + dz * 0.15, WOOD)
    for x in range(9, 22):  # the last turn, run out over the floor
        for y in range(17, 26):
            if y > 22 and x >= 19 + (25 - y):
                continue  # the torn corner, in steps
            ink = (y in (19, 21, 23)) and 10 <= x <= 19 and (x * 3 + y) % 7 > 1
            b.dot(x, y, 0, 1.3 if ink else 3.2 - (y - 17) * 0.03, "dusk" if ink else "bone")
    for x in range(9, 19):
        b.dot(x, 26, 0, 2.6, "bone")
        b.dot(x, 26, 1, 3.0, "bone")
        b.dot(x, 26, 2, 3.3, "bone") if x % 5 else None  # its edge curls up
    for x in (14, 15, 16):  # the seal on the ribbon
        for y in (13, 14, 15):
            if x != 15 and y != 14:
                continue
            b.dot(x, y, 6, seal[1] + (0.9 if x == 15 and y == 14 else 0.3), seal[0])
    for y in (17, 18, 19):
        b.dot(16, y, 1 if y == 17 else 0, seal[1], seal[0])  # the ribbon's tail lies on the sheet
    return b


def rod(b, z0, z1, tone=1.4, fam=WOOD, x=15, y=16, worn=None, run=0.03):
    """A haft 3 thick: a plus in section (5 voxels), darker at its foot, pale where hands have worn it."""
    for z in range(z0, z1 + 1):
        for dx, dy in ((0, 0), (1, 0), (-1, 0), (0, 1), (0, -1)):
            w = worn and worn[0] <= z <= worn[1]
            b.dot(x + dx, y + dy, z, (tone + 1.0 if w else tone) + (z - z0) * run + (0.3 if dy == 1 else 0), fam)


def lump(b, xs, ys, zs, tone, fam, cut=2):
    """A cut box whose tone may be a function; unlike Body.box it also cuts small boxes."""
    for x in range(xs[0], xs[1] + 1):
        for y in range(ys[0], ys[1] + 1):
            for z in range(zs[0], zs[1] + 1):
                if cut and (x in xs) + (y in ys) + (z in zs) >= cut:
                    continue
                b.dot(x, y, z, tone(x, y, z) if callable(tone) else tone, fam)


def dagger():
    """The sword's small kin, driven into the floor: a blade 3 wide with a ridge, a short guard, a bound grip, a round pommel."""
    b = new()
    for z in range(0, 10):
        w = 0  # straight: a wavy blade this small reads as a broken one
        for x in (14, 15, 16):
            for y in (15, 16):
                rust = z < 2 and (x + z) % 2 == 0
                b.dot(x + w, y, z, 1.8 if rust else 2.5 + z * 0.07 + (0.5 if x != 15 else 0), "rust" if rust else IRON)
        b.dot(15 + w, 17, z, 3.4, IRON)
    for x in (11, 19):
        for y in (15, 16, 17):
            b.dot(x, y, 9, 2.0, IRON)  # the guard's ends hook down
    lump(b, (11, 19), (14, 18), (10, 11), lambda x, y, z: 2.0 + (z - 10) * 0.5 + (0.4 if y >= 17 else 0), IRON, cut=3)
    rod(b, 12, 15, 0.9, "rust", run=0.0)
    for z in (13, 15):
        for dx, dy in ((0, 0), (1, 0), (-1, 0), (0, 1), (0, -1)):
            b.dot(15 + dx, 16 + dy, z, 1.6, "rust")
    for x in range(13, 18):  # a ring for a pommel: the dagger hangs by it
        for z in range(16, 21):
            if abs(x - 15) < 2 and abs(z - 18) < 2:
                continue
            for y in (15, 16, 17):
                b.dot(x, y, z, 2.4 + (z - 16) * 0.2 + (0.4 if y == 17 else 0), IRON)
    return b


def pick():
    """A pickaxe standing on its haft: the head is the big part, a bar 3 thick that droops to two points, a block round the haft."""
    b = new()
    rod(b, 0, 21, worn=(7, 12))
    for dx in range(-11, 12):
        drop = 0 if abs(dx) < 4 else 1 if abs(dx) < 7 else 2 if abs(dx) < 9 else 3
        tall = 3 if abs(dx) < 6 else 2
        for y in (15, 16, 17) if abs(dx) < 9 else (16,):
            for z in range(tall):
                b.dot(15 + dx, y, 22 - drop + z, 2.1 + abs(dx) * 0.12 + z * 0.2 + (0.3 if y == 17 else 0), IRON)
    lump(b, (13, 17), (14, 18), (21, 25), lambda x, y, z: 1.9 + (z - 21) * 0.15, IRON, cut=3)
    for z in (20, 19):
        for dx, dy in ((1, 0), (-1, 0), (0, 1)):
            b.dot(15 + dx, 16 + dy, z, 1.7, "rust")  # rust runs down from the head
    return b


def mace():
    """A mace standing on its haft: a head 7 across with four flanges that stand out and a spike on top, a bound grip."""
    b = new()
    rod(b, 0, 14, 1.3)
    for z in (4, 5, 6):
        for dx, dy in ((0, 0), (1, 0), (-1, 0), (0, 1), (0, -1)):
            b.dot(15 + dx, 16 + dy, z, 0.9 + (z % 2) * 0.6, "rust")
    lump(b, (12, 18), (13, 19), (15, 21), lambda x, y, z: 1.9 + (z - 15) * 0.15, IRON, cut=2)
    for z in range(16, 21):  # the flanges
        for d in (0, 1):
            t = 3.0 + (z - 16) * 0.12
            b.dot(11 - (z in (17, 18, 19)) * d, 16, z, t, IRON)
            b.dot(19 + (z in (17, 18, 19)) * d, 16, z, t, IRON)
            b.dot(15, 12 - (z in (17, 18, 19)) * d, z, t - 0.4, IRON)
            b.dot(15, 20 + (z in (17, 18, 19)) * d, z, t + 0.3, IRON)
    for z in (22, 23):
        b.dot(15, 16, z, 3.4, IRON)
    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
        b.dot(15 + dx, 16 + dy, 22, 2.6, IRON)
    return b


def torch():
    """A torch standing on its haft: a head of bound rag, and a flame from flames.py."""
    b = new()
    rod(b, 0, 11, 1.2)
    lump(b, (13, 17), (14, 18), (11, 14), lambda x, y, z: 2.4 + (z % 2) * 0.7, "bone", cut=3)
    for x in (13, 17):  # an iron basket holds the rag: four bars and a hoop
        for y in (14, 18):
            for z in range(10, 16):
                b.dot(x, y, z, 1.8 + (z - 10) * 0.12, IRON)
    for x in range(13, 18):
        for y in range(14, 19):
            if x in (13, 17) or y in (14, 18):
                b.dot(x, y, 15, 2.4, IRON)
                b.dot(x, y, 10, 1.6, IRON)
    b.glow = np.zeros(b.occ.shape, bool)
    for (x, y, z), v in T.flames.tongue({}, 15, 16, 16, 12, 3.0, T.FRAME, bend=1.3).items():  # one means for every fire
        if not b.occ[x, y, z]:
            fam, tone = T.flames.colour(v)
            b.dot(x, y, z, tone, fam)
            b.glow[x, y, z] = True
    return b


def knives():
    """Three throwing knives stuck in a block of wood, each at its own depth: leaf blades 3 wide and 2 thick, ringed ends."""
    b = new()
    lump(
        b,
        (7, 23),
        (13, 19),
        (0, 4),
        lambda x, y, z: 1.2 + z * 0.18 - (0.4 if x % 5 == 0 else 0) + (0.3 if y == 19 else 0),
        WOOD,
        cut=3,
    )
    for i, (x, top) in enumerate(((10, 15), (15, 18), (20, 13))):
        for z in range(5, top + 1):
            k = top - z
            grip = k < 4
            for dx in (0,) if grip or z == 5 else (-1, 0, 1):
                for y in (15, 16):
                    b.dot(
                        x + dx,
                        y,
                        z,
                        (1.0 + (z % 2) * 0.5) if grip else 2.6 + (0.6 if dx else 0) + 0.04 * z,
                        "rust" if grip else IRON,
                    )
            if not grip and z > 5:
                b.dot(x, 17, z, 3.4, IRON)
        for dx in (-1, 0, 1):
            for y in (15, 16):
                b.dot(x + dx, y, top + 1, 2.8, IRON)
    return b


def spears(tip=IRON, n=3):
    """A bundle standing on its feet: shafts 2 x 2 of unequal height, leaf heads 4 wide with a ridge, a tie wound round them all."""
    b = new()
    for i in range(n):
        x = (11, 15, 19)[i] if n == 3 else (12, 17)[i]
        y = (15, 17, 15)[i]
        top = (22, 25, 20)[i]
        for z in range(0, top + 1):
            for dx in (0, 1):
                for dy in (0, 1):
                    b.dot(x + dx, y + dy, z, 1.1 + 0.9 * z / top + (0.3 if dy else 0), WOOD)
        for k in range(6):  # the head
            w = (1, 2, 2, 1, 1, 0)[k]
            for dx in range(-w + 1, w + 1) if w else (0, 1):
                for dy in (0, 1):
                    if w == 0 and dx == 1:
                        continue
                    b.dot(x + dx, y + dy, top + 1 + k, 2.7 + k * 0.15 + (0.5 if dx in (-w + 1, w) and w else 0), tip)
    v = np.argwhere(b.occ[:, :, 9])
    x0, y0 = v.min(0) - 1
    x1, y1 = v.max(0) + 1
    for x in range(x0, x1 + 1):  # the tie: a cord wound twice round them all, and across between them
        for y in range(y0, y1 + 1):
            if b.occ[x, y, 9]:
                continue
            rim = x in (x0, x1) or y in (y0, y1)
            if (x in (x0, x1)) and (y in (y0, y1)):
                continue
            for z in (9, 10):
                b.dot(x, y, z, (1.9 if rim else 0.8) - (z - 9) * 0.4 + (0.3 if y == y1 else 0), "rust")
    for z in (6, 7, 8):
        b.dot(x1, y1 - 1, z, 1.6, "rust")  # its loose end hangs
    return b


def quiver(fletch=("bone", 3.4)):
    """A quiver standing with five arrows in it: a leather tube 7 x 5 with a rim and a strap, shafts of unequal height, fletching in the kind's colour."""
    b = new()
    lump(
        b,
        (12, 18),
        (14, 18),
        (0, 11),
        lambda x, y, z: 1.3 + z * 0.07 - (0.5 if z in (2, 10) else 0) + (0.25 if y == 18 else 0),
        "rust",
        cut=2,
    )
    for z in range(3, 10):
        b.dot(19, 16, z, 0.9, "rust") if z in (3, 9) else b.dot(20, 16, z, 0.9, "rust")
    b.dot(20, 16, 3, 0.9, "rust")
    b.dot(20, 16, 9, 0.9, "rust")
    for i, (x, y, top) in enumerate(((13, 15, 17), (15, 16, 20), (17, 15, 16), (14, 17, 15), (16, 17, 18))):
        for z in range(12, top + 1):
            b.dot(x, y, z, 3.0, "bone")
        for z in range(top - 3, top + 1):
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                if z == top and (dx or dy) and (i % 2):
                    continue
                b.dot(x + dx, y + dy, z, fletch[1] - (0.5 if dy < 0 or dx < 0 else 0), fletch[0])
    return b


def staff(wood=("gold", 1.5), gem=("plum", 3.0), head="crook"):
    """A staff as tall as the hero: a haft 3 thick with bindings, and a head that is the kind's own silhouette. crook = the wood
    bends over into a hook and the stone hangs inside it; horns = two prongs rise and lean in, the stone held between them.
    The stone is 3 across and glows by FRAME."""
    b = new()
    rod(b, 0, 19, wood[1], wood[0], worn=(9, 13))
    for z in (5, 6, 15):
        for dx, dy in ((0, 0), (1, 0), (-1, 0), (0, 1), (0, -1)):
            b.dot(15 + dx, 16 + dy, z, 1.0, "rust")
    glow = (0, 0.3, 0.6, 0.3)[T.beat(4)]
    W = lambda x, z, t=0.4: [b.dot(x, y, z, wood[1] + t + (0.3 if y == 17 else 0), wood[0]) for y in (16, 17)]
    if head == "crook":
        for z in range(20, 27):
            W(15, z)
            W(14, z)
        for x in range(15, 21):
            W(x, 26, 0.7)
            W(x, 27, 0.9) if 15 < x < 20 else None
        for z in range(22, 26):
            W(20, z, 0.6)
            W(21, z, 0.6) if z > 23 else None
        W(19, 22, 0.6)
        for z in (24, 25):
            W(17, z, 0.5)  # what the stone hangs by
        lump(b, (16, 18), (15, 17), (21, 23), lambda x, y, z: gem[1] - 0.6 + (z - 21) * 0.4 + glow, gem[0], cut=3)
        b.dot(17, 16, 24, gem[1], gem[0])
    else:
        lump(b, (12, 18), (15, 17), (20, 21), wood[1] + 0.4, wood[0], cut=0)
        for sx, x0 in ((-1, 12), (1, 18)):
            for z in range(22, 28):
                W(x0 - sx * (1 if z > 25 else 0), z, 0.5 + (z - 22) * 0.1)
            W(x0, 26, 0.9)
            W(x0 + sx, 23, 0.4)
            W(x0 + sx, 24, 0.4)  # a barb on the outside of each prong
        for z in (22,):
            b.dot(15, 16, z, wood[1] + 0.6, wood[0])
        lump(b, (14, 16), (15, 17), (23, 25), lambda x, y, z: gem[1] - 0.6 + (z - 23) * 0.4 + glow, gem[0], cut=3)
        b.dot(15, 16, 23, gem[1] - 0.6 + glow, gem[0])
    return b


def larger(b, k=1.5):
    """The smallest things are drawn half as large again: a ring or a wand true to the hero's hand is a dot in a room. Each voxel of
    the result is a voxel of the model, taken evenly to both sides of its middle, so what was even stays even."""
    out = new()
    at = np.argwhere(np.ones(b.occ.shape, bool))
    src = np.stack(
        [np.round((at[:, 0] - 15) / k) + 15, np.round((at[:, 1] - 16) / k) + 16, np.floor((at[:, 2] + 0.5) / k)], 1
    ).astype(int)
    ok = (src < 32).all(1) & (src >= 0).all(1)
    to, frm = tuple(at[ok].T), tuple(src[ok].T)
    for name in ("occ", "rgb", "wet", "glow"):
        if getattr(b, name, None) is not None:
            if getattr(out, name, None) is None:
                setattr(out, name, np.zeros_like(getattr(b, name)))
            getattr(out, name)[to] = getattr(b, name)[frm]
    return out


def wand(metal=("gold", 2.6), tip="star"):
    """A wand standing on its butt: a short rod 3 thick of the kind's metal with a dark bound grip and two rings, and a tip that
    is the kind's own silhouette and glows by FRAME: star = a crystal with four points, orb = a ball with a ring round it."""
    b = new()
    rod(b, 0, 12, metal[1] - 0.6, metal[0], run=0.05)
    for z in range(1, 5):
        for dx, dy in ((0, 0), (1, 0), (-1, 0), (0, 1), (0, -1)):
            b.dot(15 + dx, 16 + dy, z, 0.9 + (z % 2) * 0.5, "rust")
    for z in (0, 5, 11):
        lump(b, (14, 16), (15, 17), (z, z), metal[1] + 0.6, metal[0], cut=0)
    glow = (0, 0.4, 0.8, 0.4)[T.beat(4)]
    if tip == "star":
        for z in range(13, 19):
            b.dot(15, 16, z, 3.0 + (z - 13) * 0.2 + glow, "dusk")
        for d in (1, 2):
            for dx, dy in ((d, 0), (-d, 0), (0, d), (0, -d)):
                b.dot(15 + dx, 16 + dy, 15, 3.4 - d * 0.3 + glow, "dusk")
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            b.dot(15 + dx, 16 + dy, 14, 2.8 + glow, "dusk")
            b.dot(15 + dx, 16 + dy, 16, 3.3 + glow, "dusk")
    else:
        lump(b, (14, 16), (15, 17), (13, 15), lambda x, y, z: 3.0 + (z - 13) * 0.35 + glow, "dusk", cut=3)
        for dx in range(-2, 3):
            for dy in range(-2, 3):
                if max(abs(dx), abs(dy)) == 2 and abs(dx) != abs(dy):
                    b.dot(15 + dx, 16 + dy, 14, metal[1] + 0.8, metal[0])
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            b.dot(15 + dx, 16 + dy, 14, 3.2 + glow, "dusk")
    return b


def ring(gem=("rust", 2.2), cut="cut"):
    """A ring standing on its band, drawn half as large again as it is, for it would be a dot in a room: a slim hoop 11 across
    with a hole 5 wide, and on top its stone, big, for it tells the kind. A clear stone is cut: a girdle, sides that slope and a
    flat table, held by four gold claws. One that is not clear is ground "round", as jewellers do: a smooth dome in a rim of gold;
    a pearl is a "ball" in a cup. No mark on any: a sign of a few voxels reads as a letter.
    The band is of gold, and of silver under a stone of gold's own colour."""
    b = new()
    metal = "slate" if gem[0] == "gold" else "gold"
    for x in range(10, 21):
        for z in range(0, 11):
            dx, dz = abs(x - 15), abs(z - 5)
            if dx + dz > 7 or (dx + dz < 5 and max(dx, dz) < 3):
                continue
            for y in (15, 16, 17):
                b.dot(
                    x,
                    y,
                    z,
                    1.9 + z * 0.1 + (0.4 if y == 17 else 0) - (0.5 if max(dx, dz) < 3 or dx + dz < 5 else 0),
                    metal,
                )

    def layer(z, rx, ry, off, fam, tone):
        for x in range(15 - rx, 16 + rx):
            for y in range(16 - ry, 17 + ry):
                if abs(x - 15) + abs(y - 16) <= rx + ry - off:
                    b.dot(x, y, z, tone + (x + y - 31) * 0.05, fam)

    if cut == "cut":
        for z, r, off, tone in ((11, 3, 2, -0.8), (12, 4, 2, -0.4), (13, 4, 2, 0), (14, 3, 1, 0.6)):
            layer(z, r, r, off, gem[0], gem[1] + tone)
        for x in (-1, 1):
            for y in (-1, 1):
                for z in (11, 12, 13, 14):
                    b.dot(15 + x * (3 if z < 12 else 4), 16 + y * 3, z, 1.9 + (z - 11) * 0.45, metal)
    elif cut == "round":
        layer(11, 4, 3, 2, metal, 1.9)
        layer(12, 5, 4, 3, metal, 2.7)
        for z, rx, ry, off, tone in ((13, 4, 3, 2, -0.4), (14, 4, 3, 3, -0.1), (15, 3, 2, 2, 0.4)):
            layer(z, rx, ry, off, gem[0], gem[1] + tone)
    else:
        layer(11, 3, 3, 2, metal, 2.6)
        for z, r, off, tone in (
            (12, 3, 2, -0.9),
            (13, 4, 3, -0.7),
            (14, 4, 2, -0.4),
            (15, 4, 2, -0.2),
            (16, 4, 3, 0),
            (17, 3, 2, 0.2),
        ):
            layer(z, r, r, off, gem[0], gem[1] + tone)
    return b


def key():
    """A key standing on its bit, a third of the hero's height in all: a stem 3 thick, two heavy teeth, and a bow that is the
    big part: a ring 7 across and 3 deep with a hole."""
    b = new()
    rod(b, 0, 9, 2.2, "gold", run=0.05)
    for z, n in ((1, 4), (2, 4), (4, 3), (5, 3)):
        for dx in range(2, 2 + n):
            for y in (15, 16, 17):
                b.dot(15 + dx, y, z, 2.0 + dx * 0.15, "gold")
    for y in (15, 16, 17):
        b.dot(17, y, 3, 2.0, "gold")
    for x in range(12, 19):
        for z in range(10, 17):
            d = max(abs(x - 15), abs(z - 13))
            corner = abs(x - 15) + abs(z - 13)
            if d >= 2 and corner < 6:
                for y in (15, 16, 17):
                    b.dot(x, y, z, 2.4 + (z - 10) * 0.13 + (0.4 if y == 17 else 0), "gold")
    return b


def crossbow():
    """A crossbow standing on its butt, bow up: a stock 3 thick with a dark cheek and an iron trigger, the bow a bar
    3 deep that droops to its tips and is the big part, a straight string behind it from tip to tip, an iron stirrup on top."""
    b = new()
    rod(b, 0, 19, 1.3, WOOD, worn=(5, 8))
    for z in (0, 1, 2):
        for dx in (-2, 2):
            b.dot(15 + dx, 16, z, 1.2, WOOD)  # the butt widens
    for z in (9, 10, 11):
        b.dot(17, 16, z, 2.6, IRON)  # the trigger
    b.dot(18, 16, 9, 2.6, IRON)
    for dx in range(-10, 11):  # the bow
        drop = 0 if abs(dx) < 5 else 1 if abs(dx) < 8 else 2
        for y in (15, 16, 17):
            for z in (0, 1):
                if abs(dx) == 10 and y != 16:
                    continue
                b.dot(15 + dx, y, 18 - drop + z, 2.2 + abs(dx) * 0.12 + z * 0.3 + (0.3 if y == 17 else 0), IRON)
    for dx in range(-10, 11):
        b.dot(15 + dx, 14, 16, 3.6, "bone")  # the string, straight, behind the bow
    for dx in (-10, 10):
        b.dot(15 + dx, 15, 16, 3.4, "bone")
    for dx, dz in (
        (-2, 20),
        (-2, 21),
        (-2, 22),
        (-1, 23),
        (0, 23),
        (1, 23),
        (2, 22),
        (2, 21),
        (2, 20),
        (-2, 23),
        (2, 23),
    ):
        b.dot(15 + dx, 16, dz, 2.8, IRON)  # the stirrup
    lump(b, (14, 16), (15, 17), (13, 14), 2.8, IRON, cut=0)  # the nut
    return b


def flask(shape, fam, tone=2.4):
    """Four bottles told apart by silhouette before colour, each with one feature of its own. The glass is real and
    see-through, by the same means as water (the model's `wet` voxels): the bottle is a shell of glass one voxel thick,
    inside it the liquid stands as a solid body up to its level, and above the level the bottle is empty, so the floor
    shows through it. Glass that has liquid behind it takes the liquid's light tone; a lighter row is the liquid's top;
    two bubbles climb the liquid by FRAME. round = a bulb with a long thin neck and a flared lip; tall = a slim vial
    sealed with wax that has run down its side; gourd = two bulbs with a waist between them, a cord and a tag round the
    waist; square = a squat jug with an ear to hold it by, a big cork and a label."""
    b = new()
    cx, cy = 15, 16
    b.wet = np.zeros(b.occ.shape, bool)

    def disc(r):
        return {
            (dx, dy)
            for dx in range(-r, r + 1)
            for dy in range(-r, r + 1)
            if not (r > 1 and abs(dx) == r and abs(dy) == r) and not (r > 3 and abs(dx) + abs(dy) >= 2 * r - 1)
        }

    def blown(layers, lvl):
        """layers: one set of (dx, dy) a row. What has all six neighbours inside is the inside; the rest is glass."""
        for z, lay in enumerate(layers):
            for dx, dy in lay:
                near = ((dx, dy), (dx + 1, dy), (dx - 1, dy), (dx, dy + 1), (dx, dy - 1))
                inner = 0 < z < len(layers) - 1 and all(
                    q in l for q in near for l in layers[z - 1 : z + 2]
                )  # so the shell joins face to face where the bottle steps in
                if inner and z > lvl:
                    continue  # empty
                if inner:
                    b.dot(cx + dx, cy + dy, z, tone - 0.5 + z * 0.12 + (0.8 if z == lvl else 0), fam)
                    continue
                full = z <= lvl + (0 if z else 1)
                b.dot(
                    cx + dx,
                    cy + dy,
                    z,
                    (tone + 0.1 + z * 0.1 + (0.3 if dy > 0 else 0)) if full else 3.3 + (0.4 if dy > 0 else 0),
                    fam if full else "dusk",
                )
                b.wet[
                    cx + dx, cy + dy, z
                ] = not full  # glass with liquid behind it is the liquid's colour; only the empty top is see-through

    def neck(z0, n, r=0):
        for z in range(z0, z0 + n):
            for dx in range(-r, r + 1):
                for dy in range(-r, r + 1):
                    b.dot(cx + dx, cy + dy, z, 3.6, "dusk")
                    b.wet[cx + dx, cy + dy, z] = True

    def bubbles(lvl):
        for i, dx in enumerate((-1, 1)):
            z = 1 + (T.beat(4) * (1 + i) + i * 2) % max(1, lvl - 1)
            ys = [y for y in range(32) if b.occ[cx + dx, y, z] and not b.wet[cx + dx, y, z]]
            if ys:
                b.dot(cx + dx, max(ys), z, tone + 1.6, fam)

    if shape == "round":
        lvl = 3
        blown([disc(r) for r in (3, 4, 4, 4, 4, 4, 4, 3)], lvl)
        neck(8, 4)
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1), (0, 0)):
            b.dot(cx + dx, cy + dy, 12, 3.8, "dusk")
            b.wet[cx + dx, cy + dy, 12] = True  # the flared lip
        b.dot(cx, cy, 13, 1.6, WOOD)
    elif shape == "tall":
        lvl = 5
        blown([disc(2 if 0 < z < 9 else 1) for z in range(10)], lvl)
        neck(10, 2)
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1):
                if dx and dy:
                    continue
                b.dot(cx + dx, cy + dy, 12, 2.2, "rust")  # the wax seal
        b.dot(cx, cy, 13, 2.8, "rust")
        b.dot(cx + 1, cy + 1, 11, 2.0, "rust")
        b.dot(cx + 1, cy + 2, 10, 2.0, "rust")  # wax run down the side
        for z in (9, 8):
            b.dot(cx + 1, cy + 3, z, 2.0 - (9 - z) * 0.2, "rust")
        b.dot(cx + 1, cy + 2, 11, 2.0, "rust")
        b.dot(cx + 1, cy + 3, 10, 2.0, "rust")
    elif shape == "gourd":
        lvl = 4
        blown([disc(r) for r in (3, 4, 4, 4, 3, 2, 3, 3, 3, 2)], lvl)
        neck(10, 1)
        for dx in range(-3, 4):
            for dy in range(-3, 4):
                if max(abs(dx), abs(dy)) == 3 and abs(dx) + abs(dy) < 6:
                    b.dot(cx + dx, cy + dy, 5, 1.5, "rust")  # the cord round the waist
        for z in (4, 3, 2):
            b.dot(cx + 2, cy + 4, z, 3.6, "bone")
            b.dot(cx + 3, cy + 4, z, 3.3, "bone")  # its tag hangs before the lower bulb
        b.dot(cx + 2, cy + 4, 5, 1.5, "rust")
        lump(b, (cx - 1, cx + 1), (cy - 1, cy + 1), (11, 11), 1.5, WOOD, cut=0)
        b.dot(cx, cy, 12, 2.0, WOOD)
    else:
        lvl = 4
        box = {(dx, dy) for dx in range(-4, 5) for dy in range(-3, 4)}
        blown(
            [box - {(sx * 4, sy * 3) for sx in (-1, 1) for sy in (-1, 1)} if z in (0, 6) else box for z in range(7)],
            lvl,
        )
        for dx in range(-2, 3):
            for z in (2, 3):
                b.dot(cx + dx, cy + 3, z, 3.7 if (dx + z) % 3 else 2.6, "bone")
                b.wet[cx + dx, cy + 3, z] = False  # the label
        neck(7, 2, 1)
        lump(
            b, (cx - 1, cx + 1), (cy - 1, cy + 1), (9, 10), lambda x, y, z: 1.4 + (z - 9) * 0.4, WOOD, cut=3
        )  # the big cork
        for z in (3, 4, 5, 6, 7):
            b.dot(cx + 6, cy, z, 3.5, "dusk")  # the ear
        for z in (3, 7):
            b.dot(cx + 5, cy, z, 3.5, "dusk")
    bubbles(lvl)
    return b


def meat():
    """A haunch, known by three things: it tapers to a bone with two knobs, its thick end is one clean cut, and in the cut the
    flesh lies in a rim of fat about the end of the bone. It lies with the cut to the light, and has no other mark."""
    b = new()
    b.box((C - 1, C + 1), (8, 23), (4, 6), 3.4, 0, "bone")
    for side in (C - 2, C + 2):
        b.box((side - 1, side + 1), (6, 8), (4, 6), 3.7, 3, "bone")
    for y, half in enumerate((2, 2, 3, 3, 4, 4, 4, 4, 4, 4), 13):
        middle = min(5, 8 - half)  # (the flesh hangs from the bone)
        for x in range(-half, half + 1):
            for z in range(-half, half + 1):
                corner = 2 * half - abs(x) - abs(z) - half // 2
                rim = corner == 0 or max(abs(x), abs(z)) == half
                tone, fam = (1.4 + 0.06 * z, "gold") if y < 22 else (3.4, "bone") if rim else (3.0, "blood")
                if corner >= 0:
                    b.dot(C + x, y, middle + z, tone, fam)
    return b


def sling():
    """A sling hung over a forked stick that stands in the floor: the fork is 3 thick, a strap lies over its crotch, one cord
    hangs behind with a finger loop, the other hangs before with the leather cradle on it and a stone in the cradle: the big part."""
    b = new()
    rod(b, 0, 15, 1.3, WOOD)
    for dx in (-2, 2):  # the fork
        b.dot(15 + dx, 16, 15, 1.8, WOOD)
        for z in range(16, 21):
            b.dot(15 + dx, 16, z, 1.8 + (z - 16) * 0.1, WOOD)
            b.dot(15 + dx, 17, z, 2.1 + (z - 16) * 0.1, WOOD)
        b.dot(15 + dx, 17, 15, 1.8, WOOD)
    for y in range(13, 20):
        b.dot(15, y, 16, 1.5, "rust")
        b.dot(14, y, 16, 1.2, "rust")  # the strap over the crotch
    for z in range(9, 16):
        b.dot(15, 13, z, 1.5, "rust")
        b.dot(14, 13, z, 1.2, "rust")  # the cord behind
    for x, z in ((13, 8), (14, 8), (15, 8), (16, 8), (13, 7), (16, 7), (13, 6), (14, 6), (15, 6), (16, 6)):
        b.dot(x, 13, z, 1.6, "rust")  # its finger loop
    for z in range(8, 16):
        b.dot(15, 19, z, 1.7, "rust")
        b.dot(14, 19, z, 1.4, "rust")  # the cord before
    lump(
        b, (11, 18), (18, 21), (4, 7), lambda x, y, z: 1.2 + (z - 4) * 0.25 + (0.3 if y == 21 else 0), "rust", cut=2
    )  # the cradle
    lump(b, (13, 16), (19, 21), (7, 9), lambda x, y, z: 2.4 + (z - 7) * 0.4, IRON, cut=3)  # the stone in it
    return b


def wear(kind):
    """A thing to wear is shown as it sits on a body, at the hero's own size (a plain chest piece with short sleeves on a
    stand). Torso 8 wide, 5 deep, 10 high, its skirt a voxel wider; a sleeve 2 wide hangs from each shoulder. A wooden
    stand under it gives it a reason to stand, and the knob of its post in the dark neck hole tells it from a cup. Few marks, each one the kind's: leather a belt and a stitched seam,
    scale rows of scales that overlap, banded broad iron plates that stand out, with rivets. The robe is cloth: no
    stand, it falls to the floor, long sleeves, a sash, a hood lying on the shoulders."""
    b = new()
    if kind == "robe":
        fam = "plum"
        for z in range(0, 16):
            w = 2 if z < 2 else 1 if z < 5 else 0  # the skirt flares at the hem in two steps
            for x in range(11 - w, 19 + w):
                for y in range(14 - min(w, 1), 19 + min(w, 1)):
                    if (x in (11 - w, 18 + w)) and (y in (14 - min(w, 1), 18 + min(w, 1))):
                        continue
                    if z >= 14 and x in (11, 18):
                        continue  # the shoulders slope
                    front_ = y == 18 + min(w, 1)
                    sash = z == 9
                    open_ = (
                        front_ and x in (14, 15) and z < 9
                    )  # below the sash the robe hangs open: a darker lining shows
                    trim = False
                    b.dot(
                        x,
                        y,
                        z,
                        3.0
                        if sash
                        else 0.8
                        if open_
                        else 3.1
                        if trim
                        else 1.4 + z * 0.08 + (0.25 if front_ else 0) + (0.5 if z == 0 else 0),
                        "gold" if sash or trim else fam,
                    )
        for x0 in (9, 19):  # long sleeves, wider at the cuff
            for z in range(5, 14):
                for x in (x0, x0 + 1):
                    for y in range(14 if z > 7 else 13, 19 if z > 7 else 20):
                        b.dot(x, y, z, 3.1 if z == 5 else 1.5 + z * 0.08, "gold" if z == 5 else fam)
        for x in range(12, 18):  # the hood, lying back on the shoulders
            for y in range(12, 16):
                for z in (14, 15, 16):
                    if (x in (12, 17)) + (y in (12, 15)) + (z == 16) >= 2:
                        continue
                    b.dot(x, y, z, 1.3 + (z - 14) * 0.35, fam)
        for x in (14, 15):
            for y in (11, 12):
                b.dot(x, y, 15, 1.2, fam)
                b.dot(x, 11, 14, 1.0, fam)  # the hood's point hangs back
        for x in (13, 14, 15, 16):
            for y in (16, 17):
                b.dot(x, y, 15, 0.4, fam)  # the neck's hole, the cloth's own dark
        return b
    fam = {"leather": WOOD, "scale": IRON, "banded": "dusk"}[
        kind
    ]  # plates are of a sword's steel, scales of duller iron
    for x in range(10, 20):  # the stand: a foot, a post, and its knob
        for y in range(13, 20):
            if x in (14, 15) or y in (16, 17):
                b.dot(x, y, 0, 1.3, WOOD)
    for z in (*range(1, 5), 14, 15, 16, 17):
        for x in (14, 15):
            for y in (16, 17) if z < 5 else (15, 16):
                b.dot(x, y, z, 1.2 + z * 0.08, WOOD)

    def tone(x, y, z):
        v = 1.6 + (z - 5) * 0.1 + (0.25 if y == 18 else 0)
        if kind == "leather":
            v = 1.5 + (z - 5) * 0.09 + (0.25 if y == 18 else 0)
        if kind == "scale":
            v += 0.6 if (z % 2 == 0 and (x + z) % 4 < 2) else (-0.35 if z % 2 else 0)
        if kind == "banded":
            v = (
                1.0 if z in (5, 9, 13) else 2.3 + (z - 5) * 0.07 + 0.3 * ((z - 6) % 4) + (0.25 if y == 18 else 0)
            )  # broad plates, dark where they meet
        return v

    for z in range(5, 15):  # the torso
        for x in range(11, 19):
            for y in range(14, 19):
                if (x in (11, 18)) and (y in (14, 18)):
                    continue
                if kind == "scale" and z == 5 and x % 2:
                    continue  # the hem ends in points
                f, t = fam, tone(x, y, z)
                if kind == "leather":
                    if z in (6, 7):
                        f, t = "rust", 1.0 + (z - 6) * 0.3  # the belt
                    if z in (6, 7) and y == 18 and x in (14, 15):
                        f, t = "gold", 3.2  # its buckle
                    if z > 7 and y == 18 and x == 14:
                        f, t = "rust", 1.2  # one dark seam down the front
                    if z == 13 and y == 18 and x in (13, 15):
                        f, t = "bone", 3.0  # the two ends of its thong at the throat
                if kind == "banded":
                    if z not in (5, 9, 13) and y == 18 and 12 <= x <= 17:
                        b.dot(
                            x, 19, z, *((3.3, "gold") if z in (7, 11) and x in (12, 17) else (t + 0.2, f))
                        )  # they stand out, a rivet at each end
                b.dot(x, y, z, t, f)
    for x0 in (9, 19):  # short sleeves
        for z in range(10, 15):
            for x in (x0, x0 + 1):
                for y in range(14, 19):
                    if z == 14 and x in (9, 20):
                        continue
                    hem = z == 10
                    b.dot(x, y, z, tone(x, y, z) - (0.5 if hem else 0), "rust" if (hem and kind == "leather") else fam)
    for x in (13, 14, 15, 16):  # the neck's hole about the post, and a low collar behind it
        for y in (15, 16, 17):
            if x in (13, 16) or y == 17:
                b.dot(x, y, 14, 0.5, "slate")
        b.dot(x, 14, 15, tone(x, 14, 15) + 0.2, fam)
    for x in range(10, 20):  # the skirt
        for y in range(13, 20):
            if (x in (10, 19)) + (y in (13, 19)) == 1 and (kind != "scale" or (x + y) % 2):
                for z in (3, 4, 5):
                    b.dot(
                        x,
                        y,
                        z,
                        tone(11, y - (y == 19), 6) + (z - 4) * 0.35,
                        "rust" if kind == "leather" and z == 3 else fam,
                    )
    return b


def bow(long_=False):
    """A bow standing on its lower tip: its limb is 2 wide and 3 deep with a lighter
    face toward the camera, a bound grip that stands out, and one thin string."""
    flat = curve(long_)
    b = new()
    y0 = C
    for x, z in np.argwhere(flat.occ[:, y0, :]):
        c = flat.rgb[x, y0, z]
        if x == C - 4 and 0 < z < (28 if long_ else 22):
            b.put(x, 16, z, c)
            continue  # the string
        for dx in (0, 1):
            for y in (15, 16, 17):
                b.put(x + dx, y, z, (c * (1.0 if y == 17 else 0.88 if y == 16 else 0.76)).astype(np.uint8))
    for z in (0, 28 if long_ else 22):
        for y in (15, 16, 17):
            b.dot(C - 4, y, z, 1.4, WOOD)  # the tips the string is tied to
    if not long_:  # the short bow is a horn bow: pale tips that turn out past the string
        for y in (15, 16, 17):
            for z in (0, 22):
                b.dot(C - 5, y, z, 3.3, "bone")
                b.dot(C - 6, y, z, 3.6, "bone")
            b.dot(C - 6, y, 23, 3.8, "bone")
            b.dot(C - 6, y, 1, 3.4, "bone")
    return b


def curve(long_):
    """The line of a bow, a voxel thin."""
    b = new()
    top = 28 if long_ else 22
    mid = top / 2
    last = None
    for z in range(0, top + 1):
        x = C - 4 + int(round((9 if long_ else 7) * (1 - ((z - mid) / mid) ** 2)))
        if last is not None:
            for xx in range(min(last, x), max(last, x) + 1):
                b.dot(xx, C, z, 1.6 + 0.04 * z, WOOD)
        else:
            b.dot(x, C, z, 1.6, WOOD)
        grip = abs(z - mid) <= 2
        b.dot(x, C, z, 1.2 if grip else 1.8 + 0.04 * z, "rust" if grip else WOOD)
        if grip:
            b.dot(x + 1, C, z, 1.0, "rust")
        last = x
        if 0 < z < top:
            b.dot(C - 4, C, z, 3.6, "bone")  # the string
    return b


def stones():
    """A small heap of pebbles, each about as big as the one that flies: three on the floor, one on top of them and a little one
    beside."""
    b = new()
    for xs, ys, zs, step in (
        ((9, 14), (16, 21), (0, 4), 2.1),
        ((16, 21), (14, 19), (0, 4), 1.4),
        ((11, 16), (9, 14), (0, 4), 1.7),
        ((12, 17), (13, 18), (5, 9), 2.5),
        ((18, 21), (10, 13), (0, 2), 2.3),
    ):
        lump(b, xs, ys, zs, lambda x, y, z: step + (z - zs[0]) * 0.25, "slate")
    return b


# Everything that is carried, by the names the game has for it. What a potion, a staff, a wand or a ring seems made of is
# one form with a family and a step.
THINGS = {
    "dagger": dagger,
    "sword": sword,
    "axe": axe,
    "pick": pick,
    "mace": mace,
    "torch": torch,
    "knives": knives,
    "spears": spears,
    "javelins": lambda: spears("gold", 2),
    "shortbow": bow,
    "longbow": lambda: bow(True),
    "crossbow": crossbow,
    "sling": sling,
    "arrows": quiver,
    "firearrows": lambda: quiver(("rust", 2.6)),
    "poisonarrows": lambda: quiver(("acid", 2.6)),
    "slowarrows": lambda: quiver(("dusk", 2.4)),
    "stones": stones,
    "meat": meat,
    "leather": lambda: wear("leather"),
    "robe": lambda: wear("robe"),
    "scale": lambda: wear("scale"),
    "banded": lambda: wear("banded"),
    "key": key,
}
FLASKS = {
    "round": "pink violet smoky amber cloudy silver",
    "tall": "turquoise crimson olive pale leaden mossy tawny",
    "gourd": "murky milky scarlet rusty emerald",
    "square": "golden azure inky lilac coral",
}
LIQUID = dict(
    pink=("plum", 2.9),
    turquoise=("teal", 2.8),
    murky=("marsh", 1.4),
    golden=("gold", 3.1),
    violet=("plum", 1.8),
    crimson=("rust", 1.0),
    milky=("bone", 3.7),
    azure=("dusk", 2.3),
    smoky=("slate", 1.2),
    olive=("marsh", 2.4),
    scarlet=("rust", 1.5),
    inky=("dusk", 0.8),
    amber=("gold", 2.4),
    pale=("moss", 3.6),
    rusty=("rust", 3.0),
    leaden=("slate", 2.0),
    cloudy=("dusk", 2.6),
    mossy=("moss", 1.4),
    emerald=("moss", 2.4),
    lilac=("plum", 3.6),
    silver=("slate", 3.6),
    tawny=("rust", 2.5),
    coral=("rust", 3.6),
)
WOODS = {  # name: wood, stone, head
    "oak": (("gold", 1.5), ("plum", 3.0), "crook"),
    "yew": (("rust", 2.4), ("moss", 3.0), "horns"),
    "ash": (("bone", 2.2), ("dusk", 3.0), "crook"),
    "elm": (("rust", 1.5), ("gold", 3.2), "horns"),
    "birch": (("bone", 3.5), ("rust", 2.4), "crook"),
    "ebony": (("slate", 0.7), ("acid", 3.0), "horns"),
    "willow": (("marsh", 2.6), ("teal", 3.0), "crook"),
    "rowan": (("rust", 0.9), ("bone", 3.6), "horns"),
}
METALS = {  # name: metal, tip
    "copper": (("rust", 2.4), "star"),
    "silver": (("slate", 3.4), "orb"),
    "iron": (("slate", 1.8), "star"),
    "brass": (("gold", 3.3), "orb"),
    "tin": (("dusk", 3.0), "star"),
    "bone": (("bone", 3.4), "orb"),
    "glass": (("teal", 3.4), "star"),
    "bronze": (("gold", 2.0), "orb"),
}
GEMS = {  # name: stone, cut
    "jade": (("teal", 2.2), "round"),
    "ruby": (("rust", 1.9), "cut"),
    "opal": (("dusk", 3.6), "round"),
    "garnet": (("rust", 1.1), "cut"),
    "amber": (("gold", 2.8), "round"),
    "onyx": (("slate", 0.6), "cut"),
    "topaz": (("gold", 3.7), "cut"),
    "sapphire": (("dusk", 1.8), "cut"),
    "pearl": (("bone", 3.8), "ball"),
    "emerald": (("moss", 2.3), "cut"),
    "amethyst": (("plum", 2.2), "cut"),
    "diamond": (("pool", 3.8), "cut"),
}
SEALS = (("rust", 2.2), ("plum", 2.2), ("dusk", 2.2), ("moss", 2.2))
