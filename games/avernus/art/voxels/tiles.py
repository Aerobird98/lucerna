# The tiles of Avernus, made by the rules of the creatures (cut boxes, one family in small steps, graded tops, no painted light).
# A tile is 32 x 32 on the ground and reaches G voxels under it: the floor's
# top face is at z = G - 1 and things stand on z = G, which is z = 0 of a
# creature's cell. Banks, pit walls and shores are not drawn: they show by
# themselves where a lower tile meets a higher one.
import math

import numpy as np

import flames
from kit import colour, h, loose

N = 32
G = 12  # how deep a tile reaches under the floor
H = G + N


STONE = "slate"
ROCK = "slate"  # what is deep under the floor
EARTH = "gold"  # a band of earth between the paving and the rock
WALL = "slate"
BH, BL = 8, 16  # a brick's height and length
# The floor is warm and the wall cool and darker, so that the two stand apart.
FLOORFAM, FLOORSHIFT = "bone", -0.45
WALLSHIFT = -0.25


class Ctx:
    """What a tile knows of its place, for looks only: the class of each neighbour
    ("wall", "floor", "water", "chasm", "grass"), and how damp the place is (0..1)."""

    def __init__(self, nb=None, damp=0.3):
        self.nb = nb or {}
        self.damp = damp

    def side(self, s):
        return self.nb.get(s, "floor")


CTX = Ctx()
SIDES = {"+x": lambda x, y: N - 1 - x, "-x": lambda x, y: x, "+y": lambda x, y: N - 1 - y, "-y": lambda x, y: y}


def near(x, y, kinds):
    """The distance to the nearest side whose neighbour is one of `kinds`, or 99."""
    return min([f(x, y) for k, f in SIDES.items() if CTX.side(k) in kinds] or [99])


WOOD = "gold"
IRON = "slate"
QUIET = ("stone", "gold", "slate", "bone", "pool")


class Tile:
    def __init__(self, seed=0):
        self.rgb = np.zeros((N, N, H, 3), dtype=np.uint8)
        self.occ = np.zeros((N, N, H), dtype=bool)
        self.seed = seed
        self.wet = np.zeros((N, N, H), dtype=bool)  # water: drawn see-through
        self.glow = np.zeros((N, N, H), dtype=bool)  # gives light of its own: drawn without shade

    def put(self, x, y, z, t, fam, jitter=0.12, glow=False):
        x, y, z = int(round(x)), int(round(y)), int(round(z))
        if fam in QUIET:
            jitter = min(jitter, 0.15)  # the creatures' small jitter and no more: never speckle
        if 0 <= x < N and 0 <= y < N and 0 <= z < H:
            self.occ[x, y, z] = True
            self.glow[x, y, z] = glow
            self.rgb[x, y, z] = colour(fam, t + h(x + 7 * self.seed, y, z) * jitter)

    def cut(self, x, y, z):
        if 0 <= x < N and 0 <= y < N and 0 <= z < H:
            self.occ[x, y, z] = False

    def box(self, xs, ys, zs, tone, fam, cut=0, jitter=0.12):
        """Inclusive ranges; z counts from the floor (0 = the first voxel above it)."""
        for x in range(xs[0], xs[1] + 1):
            for y in range(ys[0], ys[1] + 1):
                for z in range(zs[0], zs[1] + 1):
                    if cut and (x in xs) + (y in ys) + (z in zs) >= cut:
                        continue
                    self.put(x, y, G + z, tone(x, y, z) if callable(tone) else tone, fam, jitter)


def front(x, y):
    """0 at the far corner, 1 at the corner nearest the camera: tops are graded by it."""
    return (x + y) / 62.0


def rock(t, lo=0):
    for x in range(N):
        for y in range(N):
            for z in range(lo, G - 2):
                if z >= G - 6:
                    t.put(x, y, z, 0.75 + (z - (G - 6)) * 0.12, EARTH, 0)
                else:
                    t.put(x, y, z, 0.9 * z / G, ROCK, 0)
    return t


def edge(x, y):
    return min(x, N - 1 - x, y, N - 1 - y)


def breaks(seed):
    """How a flagstone has aged: a map of cells -> (drop, darker). No cracks across the stone: an edge is chipped instead, a notch 4 to 7 long and 2 or 3 deep where the groove
    widens, on one edge of two stones in five and on two edges of a few."""
    out = {}
    r = lambda k: h(seed * 3 + k, seed, 61 + k) + 0.5
    for i in range((r(0) > 0.6) + (r(1) > 0.85)):
        side = int(r(2 + i) * 4) % 4
        a0 = 4 + int(r(6 + i) * 18)
        n = 4 + int(r(10 + i) * 4)
        deep = 2 + (r(14 + i) > 0.5)
        for q in range(n):
            for d in range(1, 1 + deep - (q in (0, n - 1))):
                out[{0: (a0 + q, d), 1: (a0 + q, N - 1 - d), 2: (d, a0 + q), 3: (N - 1 - d, a0 + q)}[side]] = (1, 0.9)
    return out


def floor(seed=0, t=None, carpet=0.0):
    """One tile is one flagstone; the joints between the stones are the grid. Rules of looks:
    moss gathers along a wall and a shore and in the joints of a damp place, reeds stand at a shore,
    the stone crumbles toward a chasm. `carpet` (0..1) covers the stone with moss (under grass)."""
    t = rock(t or Tile(seed))
    base = 2.0 + (h(seed, seed * 3, 9) + 0.5) * 0.4
    broken = breaks(seed)
    damp = CTX.damp
    for x in range(N):
        for y in range(N):
            e = edge(x, y)
            top = G - 1 - (e == 0)
            run = -0.2 + min(e, 4) * 0.05  # lighter toward the middle; a short, mild run in the chosen look
            tone = base + run + front(x, y) * 0.35 - (0.9 if e == 0 else 0)
            if (x, y) in broken:
                top -= broken[(x, y)][0]
                tone -= broken[(x, y)][1]
            tone -= 0.55 * max(0, 1 - near(x, y, ("water",)) / 9.0) + 0.4 * max(
                0, 1 - near(x, y, ("wall",)) / 5.0
            )  # damp by the water, dirt at a wall's foot
            dc = near(x, y, ("chasm",))
            if dc < 4 and h(x // 2 + seed, y // 2, 31) + 0.5 > 0.25 + dc * 0.2:
                top -= 2 + (dc == 0)
                tone -= 0.5
            for z in range(G - 2, top + 1):
                t.put(x, y, z, tone + FLOORSHIFT - (top - z) * 0.3, FLOORFAM, 0.15)
            # Moss: by the wall, by the water, in the joints.
            dw, da = near(x, y, ("wall",)), near(x, y, ("water", "grass"))
            reach = h(x // 3 + seed, y // 3, 32) + 0.5
            mossy = (
                (dw < 1 + reach * 5 * (0.4 + damp))
                or (da < 2 + reach * 7)
                or (e == 0 and reach < damp)
                or (carpet and abs(x - 15.5) + abs(y - 15.5) < carpet * 30 + h(x // 3 + seed, y // 3, 33) * 4)
            )  # one patch of moss, ragged at its rim in steps of 3
            if mossy and top >= G - 2:
                lush = max(0, 1 - min(dw, da) / 5.0)
                t.put(x, y, top, 1.5 + lush * 0.8 + h(x // 2, y // 2, 34) * 0.7, "moss", 0.25)
                if lush > 0.6 and reach > 0.7 and e > 0:
                    t.put(x, y, top + 1, 2.4 + reach * 0.6, "moss", 0.25)
            if near(x, y, ("water",)) in (1, 2) and h(x + seed, y, 35) > 0.38:  # reeds
                top = int(3 + (h(x, y, 36) + 0.5) * 6)
                lean = int(round(wind(x, y)))
                for z in range(top):
                    if z == top - 2 and lean and 0 <= x + lean < N:
                        t.put(x + lean, y, G + z, 1.6 + z * 0.3, "moss", 0.2)
                    if 0 <= x + (lean if z == top - 1 else 0) < N:
                        t.put(x + (lean if z == top - 1 else 0), y, G + z, 1.6 + z * 0.3, "moss", 0.2)
    r = lambda i: h(seed * 11 + i, 5, 97) + 0.5
    if damp > 0.75 and not carpet:  # lichen on the stone, only where it is really damp
        for i in range(2 if r(1) > 0.55 else 0):  # two diamonds that overlap: a patch, not a stamp
            cx, cy, rad = 9 + int(r(2) * 12) + i * 3, 9 + int(r(4) * 12) + i * 2, 3 - i + int(r(6) * 2)
            for dx in range(-rad, rad + 1):
                for dy in range(-rad, rad + 1):
                    if (
                        abs(dx) * 1.3 + abs(dy) + h(dx + cx, dy + cy, 99) * 2.2 <= rad
                        and t.occ[cx + dx, cy + dy, G - 1]
                        and not t.occ[cx + dx, cy + dy, G]
                    ):
                        t.put(cx + dx, cy + dy, G - 1, 2.8 - (abs(dx) + abs(dy)) * 0.25, "marsh", 0.15)
    for k, f in SIDES.items():  # bricks fallen from a wall lie at its foot
        if CTX.side(k) != "wall" or r(10 + sum(map(ord, k))) < 0.6:
            continue
        for i in range(1 + (r(20 + sum(map(ord, k))) > 0.6)):
            u0 = 3 + int(r(30 + i + sum(map(ord, k))) * 22)
            d0 = 2 + int(r(40 + i) * 4)
            turned = r(50 + i) > 0.5
            for a in range(2 if turned else 4):
                for b in range(4 if turned else 2):
                    for z in range(2):
                        x, y = {
                            "+x": (N - 1 - d0 - b, u0 + a),
                            "-x": (d0 + b, u0 + a),
                            "+y": (u0 + a, N - 1 - d0 - b),
                            "-y": (u0 + a, d0 + b),
                        }[k]
                        t.put(x, y, G + z, 1.7 + r(60 + i) * 0.5 + z * 0.35, STONE, 0.15)
    return t


PLAIN = False  # a wall built for a doorway: whole top, no pillar, no weather on its faces


def wall(seed=0, fam=WALL, t=None):
    """Bricks 4 high and 8 long in a running bond, each with its own tone, the joints a tone darker;
    one capstone a tile. Rules of looks: a face that looks on open ground gets moss on its top edge
    and vines hanging from it, longer where it is damp; the foot is dark and mossy by water."""
    t = rock(t or Tile(seed))
    damp = CTX.damp
    for x in range(N):
        for y in range(N):
            for z in range(G - 2, H):
                zz = z - G
                row = (zz + 8) // BH
                yface = min(y, N - 1 - y) <= min(x, N - 1 - x)
                along = (x if yface else y) + (BL // 2 if row % 2 else 0)
                if z == H - 1:
                    e = edge(x, y)
                    if e == 0:
                        continue
                    t.put(
                        x, y, z, 2.3 + (h(seed, 2, 4) * 0.3) + min(edge(x, y), 9) * 0.05 + front(x, y) * 0.5, fam, 0.15
                    )
                    continue
                j = along // BL
                long_ = h(j + seed * 3, row, 31) > 0.2  # this joint is left out: a stone twice as long
                half = h(j + seed * 3, row, 32) < -0.38  # this brick is cut in two
                joint = zz >= 0 and (zz % BH == BH - 1 or along % BL == 0)
                brick = (j - (1 if long_ else 0) + seed * 3 + (50 if half and along % 8 > 4 else 0), row)
                tone = 1.2 + WALLSHIFT + h(brick[0], brick[1], 3) * 0.6 + 1.3 * max(0, zz) / N
                k = h(x + y, z, seed + 5)
                t.put(x, y, z, tone - 0.65 if joint else tone, fam, 0.15)
    # Relief on the sides that look on open ground: the silhouette of a wall is a foot that stands out,
    # a body set back two voxels, a cap that hangs over it by one; a brick stands out or is gone here
    # and there; an old wall has lost stones of its top.
    AT = {
        "+x": lambda u, d: (N - 1 - d, u),
        "-x": lambda u, d: (d, u),
        "+y": lambda u, d: (u, N - 1 - d),
        "-y": lambda u, d: (u, d),
    }
    ruined = not PLAIN
    for k in SIDES:
        if CTX.side(k) == "wall":
            continue
        ks = sum(map(ord, k))
        pick = 0 if PLAIN else h(seed, ks, 83)
        butt = 10 + int((h(seed, ks, 84) + 0.5) * 7) if pick > 0.2 else None  # a buttress
        pillar = 13 if pick < -0.2 else None  # a half pillar
        ends = {"+x": ("-y", "+y"), "-x": ("-y", "+y"), "+y": ("-x", "+x"), "-y": ("-x", "+x")}[k]
        pier = (CTX.side(ends[0]) != "wall", CTX.side(ends[1]) != "wall")  # a corner that juts out keeps its full stone
        for u in range(N):
            gone = h(u // 8 + seed, ks, 81) + 0.5 if ruined else 0
            for zz in range(0, N):
                row = (zz + 8) // BH
                b = h((u + (BL // 2 if row % 2 else 0)) // BL + seed * 3, row, 7)
                inset = 0 if zz < 4 else 1 if zz < 6 or zz >= 28 else 2 + (b < -0.46) - (b > 0.45)
                if butt is not None and butt <= u < butt + 6:
                    inset = min(
                        inset, 0 if zz < 14 else 1 if zz < 19 else 2 if zz < 22 else 9
                    )  # a buttress, stepped back upward
                if pillar is not None and pillar <= u < pillar + 6:
                    inset = 0 if zz < 4 or 24 <= zz < 28 else 1 if (zz < 6 or u in (pillar, pillar + 5)) else 0
                if (pier[0] and u < 6) or (pier[1] and u >= N - 6):
                    inset = 0 if zz < 28 else inset
                if gone > 0.9 and zz >= N - BH:
                    inset = 9  # a stone of the top course lost, rarely
                for d in range(inset):
                    x, y = AT[k](u, d)
                    t.cut(x, y, G + zz)
                if 6 <= zz < 28 and b < -0.46:
                    x, y = AT[k](u, inset)
                    if t.occ[x, y, G + zz]:
                        t.put(x, y, G + zz, 0.9, fam, 0.1)  # the dark of a hole
    # Growth on the sides that look on open ground.
    for k, f in SIDES.items():
        nbk = CTX.side(k)
        if nbk == "wall":
            continue
        wetter = damp + (0.4 if nbk in ("water", "grass") else 0)
        if not PLAIN:
            weather(t, k, seed, wetter)
        for u in range(N):
            x, y = {"+x": (N - 1, u), "-x": (0, u), "+y": (u, N - 1), "-y": (u, 0)}[k]
            ix, iy = {"+x": (-1, 0), "-x": (1, 0), "+y": (0, -1), "-y": (0, 1)}[k]
            n1 = h(u // 3 + seed, 41, sum(map(ord, k)) % 7) + 0.5
            n2 = h(u + seed, 42, sum(map(ord, k)) % 7) + 0.5
            depth = int(n1 * 5 * wetter) if wetter > 0.6 else 0  # moss on the top edge, only where it is damp
            for d in range(depth):
                px, py = x + ix * (d + 1), y + iy * (d + 1)
                tops = np.nonzero(t.occ[px, py, G:])[0]
                if len(tops) and tops[-1] > 20:
                    t.put(px, py, G + tops[-1] + (0 if d else 0), 1.7 + n2 * 0.9, "moss", 0.25)
    return t


def skin(t, k, u, z, reach=6):
    """The outermost stone voxel of the face `k` at (u, z above the floor), or None."""
    for d in range(reach):
        x, y = {"+x": (N - 1 - d, u), "-x": (d, u), "+y": (u, N - 1 - d), "-y": (u, d)}[k]
        if t.occ[x, y, G + z]:
            return (x, y, G + z)
    return None


def shade(t, p, f):
    if p is not None:
        t.rgb[p] = t.rgb[p].astype(int) * int(f * 100) // 100


def weather(t, k, seed, damp):
    """Age on a face, each as a form with a cause: a rain streak under the top (dark, fading down),
    a patch of lichen where it is damp, a crack that steps down along the joints."""
    ks = sum(map(ord, k))
    r = lambda i: h(seed * 7 + i, ks, 96) + 0.5
    for i in range(2):  # rain streaks
        if r(i) < 0.45:
            continue
        u0 = 2 + int(r(10 + i) * 26)
        w = 2 + int(r(20 + i) * 3)
        length = 8 + int(r(30 + i) * 14)
        for du in range(w):
            for q in range(length - du * 2):
                shade(t, skin(t, k, u0 + du, 27 - q), 0.42 + 0.55 * q / length)
    if damp > 0.35:  # lichen
        for i in range(1 + (r(40) > 0.5)):
            u0 = 4 + int(r(50 + i) * 24)
            z0 = 5 + int(r(60 + i) * 16)
            rad = 2 + int(r(70 + i) * 3)
            for du in range(-rad, rad + 1):
                for dz in range(-rad, rad + 1):
                    if abs(du) + abs(dz) * 1.4 + h(du + u0, dz + z0, 98) * 2.2 > rad:
                        continue
                    p = skin(t, k, u0 + du, z0 + dz)
                    if p:
                        t.put(p[0], p[1], p[2], 2.7 - (abs(du) + abs(dz)) * 0.25, "marsh", 0.15)
    if r(80) > 0.62:  # a crack along the joints
        u = 8 * (1 + int(r(81) * 2))
        z = 27
        side = 1 if r(82) > 0.5 else -1
        while z > 6:
            for q in range(4):
                p = skin(t, k, u, z - q)
                if p:
                    t.cut(*p)
                    p2 = skin(t, k, u, z - q)
                    t.put(p2[0], p2[1], p2[2], 0.6, WALL, 0) if p2 else None
            z -= 4
            for q in range(4):
                p = skin(t, k, u + side * q, z)
                if p:
                    t.put(p[0], p[1], p[2], 0.6, WALL, 0)
            u += side * 4
            if not 2 <= u < N - 2:
                break


def frame(seed=0):
    """A doorway: a wall as thick as any other, along x, with an arched passage through it.
    The leaf sits near the face the camera sees (the camera never sees the other one)."""
    global PLAIN
    PLAIN = True
    t = wall(seed)
    PLAIN = False
    for x in range(N):
        ax = x - 15.5
        for z in range(0, 31):
            r2 = ax * ax + (z - 16) ** 2
            if abs(ax) <= 10.5 and (z <= 16 or r2 <= 10.5**2):
                for y in range(N):
                    t.cut(x, y, G + z)
                if z == 0:
                    for y in range(N):
                        t.put(
                            x,
                            y,
                            G - 1,
                            2.1 + min(y, N - 1 - y, 9) * 0.05 - (0.8 if y in (0, N - 1) else 0),
                            STONE,
                            0.15,
                        )  # the threshold
            elif (z <= 16 and abs(ax) <= 13.5) or (z > 16 and r2 <= 13.6**2):
                k = z // 5 if z <= 16 else int((np.degrees(np.arctan2(z - 16, ax)) + 7) // 26)
                for y in (1, N - 2):  # the arch stones stand a voxel out of the wall's body
                    if z >= 4:
                        t.put(x, y, G + z, 2.7 + (k % 2) * 0.5, WALL, 0.15)
    return t


def leaf(t, kind, open_=False):
    fam, base = (WOOD, 1.7) if kind == "door" else (IRON, 1.6)
    for u in range(-10, 11):
        for z in range(0, 27):
            if not (z <= 16 or (u + 0.5) ** 2 + (z - 16) ** 2 <= 10.5**2):
                continue
            band = z in (4, 5, 19, 20)
            plank = (u + 10) % 5 == 0 or u == 0  # the two leaves meet in the middle
            for d in range(2):
                if open_:
                    far = u + 10 if u < 0 else 10 - u  # how far from its hinge
                    if far > 9:
                        continue
                    x, y = (5 + d if u < 0 else 26 - d), 26 - far  # folded back into the passage, along its side
                else:
                    x, y = 16 + u, 25 + d
                if band:
                    t.put(x, y, G + z, 1.3 if kind == "door" else 2.6, IRON, 0.15)
                else:
                    t.put(x, y, G + z, base - (0.6 if plank else 0) + z * 0.02, fam, 0.25)
            if band and (u + 10) % 5 == 2 and not open_:
                t.put(16 + u, 27, G + z, 3.2 if kind == "door" else 2.6, "gold" if kind != "door" else IRON)
    if not open_:
        if kind == "door":
            for dx, dz in ((0, 1), (0, -1), (1, 0), (-1, 0), (1, 1), (-1, 1), (1, -1), (-1, -1)):
                t.put(22 + dx, 27, G + 12 + dz, 3.0, "gold", 0.1)  # the ring
        else:
            t.box((20, 24), (27, 27), (9, 14), 3.0, "gold", jitter=0.15)  # the lock
            t.put(22, 27, G + 12, 0.6, IRON)
            t.put(22, 27, G + 11, 0.6, IRON)
    return t


def lowdoor(kind, open_=False):
    """A doorway in a wall cut low, or with someone in it: the frame is cut as the wall is, and of the leaves stands so much
    that one sees whether it is shut, open or locked."""

    def f(seed=0):
        t = frame(seed)
        t.occ[:, :, G + 3 :] = False
        for x in range(N):
            for y in range(N):
                if t.occ[x, y, G + 2]:
                    t.rgb[x, y, G + 2] = colour("slate", 0.65)
        leaf(t, kind, open_)
        t.occ[:, :, G + 15 :] = False
        for x, y in np.argwhere(t.occ[:, :, G + 14]):
            t.put(x, y, G + 14, 2.4, IRON if kind == "locked" else WOOD, 0.1)
        return t

    return f


def door(seed=0):
    return leaf(frame(seed), "door")


def open_door(seed=0):
    return leaf(frame(seed), "door", True)


def locked(seed=0):
    return leaf(frame(seed), "locked")


def stairs(seed=0):
    """A shaft lined with brick, five steps going down toward the camera's side into the dark. Each step is
    one stone with a lighter nosing, worn lighter along the middle where feet go; a frame of kerb stones,
    flush with the floor, marks the opening."""
    t = floor(seed)
    X0, X1, Y0, Y1 = 4, 29, 4, 27
    for x in range(X0 - 2, X1 + 1):  # the kerb: stones 4 long, flush
        for y in range(Y0 - 2, Y1 + 3):
            if X0 <= x and Y0 <= y <= Y1:
                continue
            along = y if x < X0 else x
            t.put(x, y, G - 1, 2.9 + ((along // 4) % 2) * 0.35 - (0.9 if along % 4 == 0 else 0), STONE, 0.1)
    for x in range(X0, X1 + 1):
        i = (x - X0) // 6
        last = (x - X0) % 6 >= 4
        top = G - 2 - 3 * i
        for y in range(Y0, Y1 + 1):
            for z in range(0, H):
                t.cut(x, y, z)
            side = y in (Y0, Y1)
            if side:  # the shaft's lining: brick courses 3 high
                for z in range(0, G - 1):
                    joint = z % 3 == 0 or (x + (4 if (z // 3) % 2 else 0)) % 8 == 0
                    t.put(x, y, z, 0.5 + 1.5 * z / G - (0.5 if joint else 0), WALL, 0.1)
                continue
            if i >= 4:
                continue  # the dark the steps lead into
            worn = max(0, 1 - abs(y - (Y0 + Y1) / 2) / 6.0)  # lighter along the middle
            tone = 2.8 - 0.4 * i + worn * 0.4 + (0.8 if last else 0)
            for z in range(max(0, top - 2), top + 1):
                t.put(x, y, z, tone - (top - z) * 0.5 - (0.5 if (y - Y0) % 12 == 0 and not last else 0), STONE, 0.1)
    for y in range(Y0, Y1 + 1):  # the back of the shaft, under the kerb
        for z in range(0, G - 1):
            t.put(X0 - 1, y, z, 0.6 + 1.2 * z / G, WALL, 0.1)
    return t


def water(seed=0, deep=False, frame=None):
    frame = FRAME if frame is None else frame
    """A bed of stones with weeds, and see-through water over it. Rules of looks: foam at a shore,
    lily pads only where no shore is near."""
    t = Tile(seed)
    top = G - 2
    bed = G - 11 if deep else G - 6
    for x in range(N):
        for y in range(N):
            lump = int((h(x // 4 + seed, y // 4, 5) + 0.5) * 3)
            for z in range(0, bed + lump + 1):
                t.put(x, y, z, 1.0 + 0.2 * (z - bed) + h(x // 4 + seed, y // 4, 6) * 0.8, STONE, 0.15)
            shore = near(x, y, ("floor", "wall", "grass"))
            for z in range(0, top + 1):
                if t.occ[x, y, z]:
                    continue
                foam = z == top and (
                    (shore == 0 and h(x // 2 + seed + beat(8), y // 2, 53) > -0.2)
                    or (shore == 1 and h(x // 2 + seed, y // 2 + beat(8), 53) > 0.2)
                )
                wave = (
                    z == top
                    and y % 8 == 3 + (seed % 3)
                    and (x + (frame + y // 8) // 2 * 2 + (y // 8) * 5 + seed * 3) % 16 < 6
                )  # ripples: bars along the grid that travel slowly, one row after the other
                t.put(
                    x,
                    y,
                    z,
                    3.6 if foam else (1.5 if deep else 2.2) + (0.9 if wave else 0) + front(x, y) * 0.2,
                    "pool",
                    0.06,
                )
                t.wet[x, y, z] = not foam
    far = near(0, 0, ("floor", "wall", "grass")) == 99 or seed % 4 == 0
    if not deep and far:
        for i in range(2 + seed % 2):
            cx = 7 + int((h(i, seed, 54) + 0.5) * 18)
            cy = 7 + int((h(i, seed, 55) + 0.5) * 18)
            r = 2 + (i + seed) % 2
            for dx in range(-r, r + 1):
                for dy in range(-r, r + 1):
                    if abs(dx) + abs(dy) <= r * 1.5 and not (dx > 0 and dy == 0):
                        t.put(cx + dx, cy + dy, top, 2.2 + front(cx + dx, cy + dy) * 0.6, "moss", 0.15)
                        t.wet[cx + dx, cy + dy, top] = False
            if i == 0:
                t.put(cx, cy, top + 1, 3.4, "plum")
                t.put(cx - 1, cy, top + 1, 3.9, "bone")
    return t


def chasm(seed=0):
    """Nothing: an empty black. The neighbours' rock, darkening to black, is all that shows of it."""
    return Tile(seed)


def bridge(seed=0):
    """Planks over a chasm that lead to every side but those where the chasm or a wall is: a landing in the middle, an
    arm to each side it leads to, the planks always across the way. A rope hangs from post to post along every edge
    that nobody walks over; where two arms meet, both ropes end at the post in their corner."""
    t = chasm(seed)
    A, B = 8, 23
    ways = [s for s in SIDES if CTX.side(s) not in ("chasm", "wall")]
    straight = ways in (["+x", "-x"], ["+y", "-y"])
    alongy = lambda x, y: y < A or y > B or (ways == ["+y", "-y"] and A <= x <= B)  # which way the walk goes there
    for x in range(N):
        for y in range(N):
            arm = ("-x" if x < A else "+x" if x > B else None, "-y" if y < A else "+y" if y > B else None)
            if (arm[0] and arm[1]) or not all(s is None or s in ways for s in arm):
                continue
            u, v = (y, x) if alongy(x, y) else (x, y)
            if not straight and min(x - A, B - x, y - A, B - y) in (0, 1):  # the landing is framed by beams
                t.put(
                    x,
                    y,
                    G - 1,
                    1.5 + (0.35 if min(x - A, B - x) < min(y - A, B - y) else 0) + front(x, y) * 0.3,
                    WOOD,
                    0.1,
                )
                t.put(x, y, G - 2, 1.0, WOOD)
                continue
            if u % 4 == 3 and (u // 4 + v // 5) % 3:
                t.put(x, y, G - 2, 0.9, WOOD)
                continue
            t.put(x, y, G - 1, 1.7 + h(u // 4 + seed, 0, 6) * 0.8 + front(x, y) * 0.3, WOOD, 0.2)
            t.put(x, y, G - 2, 1.0, WOOD)

    def rope(at, lo, hi):
        """From post to post, sagging by its length; stepped, never on the slant."""
        sag = lambda i: int(round((hi - lo) / 29 * 3 * (1 - ((i - (lo + hi) / 2) / ((hi - lo) / 2)) ** 2)))
        for i in (lo, hi):
            for z in range(G - 3, G + 7):
                t.put(*at(i), z, 1.2 + (z - G) * 0.08, WOOD)
        for i in range(lo + 1, hi):
            for z in range(min(sag(i - 1), sag(i)), sag(i) + 1) if i > lo + 1 else (sag(i),):
                t.put(*at(i), G + 5 - z, 2.6, "bone")
            if i < hi - 1 and sag(i + 1) < sag(i):
                t.put(*at(i + 1), G + 5 - sag(i), 2.6, "bone")

    for side, edge, axis, ends in (
        ("+x", B, 1, ("-y", "+y")),
        ("-x", A, 1, ("-y", "+y")),
        ("+y", B, 0, ("-x", "+x")),
        ("-y", A, 0, ("-x", "+x")),
    ):
        at = (lambda i, e=edge: (i, e)) if axis == 0 else (lambda i, e=edge: (e, i))
        lo, hi = 1 if ends[0] in ways else A, 30 if ends[1] in ways else B
        if side not in ways:
            rope(at, lo, hi)
        else:
            if lo < A:
                rope(at, lo, A)
            if hi > B:
                rope(at, B, hi)
    return t


def torch(seed=0):
    """A wall with a niche in the two faces the camera sees, a torch standing in each."""
    t = wall(seed)
    for face in (0, 1):
        P = (
            (lambda u, d, z, *a: t.put(u, N - 1 - d, G + z, *a))
            if face == 0
            else (lambda u, d, z, *a: t.put(N - 1 - d, u, G + z, *a))
        )
        C = (lambda u, d, z: t.cut(u, N - 1 - d, G + z)) if face == 0 else (lambda u, d, z: t.cut(N - 1 - d, u, G + z))
        for u in range(10, 22):
            au = u - 15.5
            for z in range(8, 27):
                if z <= 20 or au * au + (z - 20) ** 2 <= 36:
                    for d in range(0, 5):
                        C(u, d, z)
                    P(u, 5, z, 1.2, WALL)
                elif z <= 21 or au * au + (z - 20) ** 2 <= 60:
                    P(u, 0, z, 3.0, WALL, 0.15)
        kk = "+y" if face == 0 else "+x"
        for u in range(10, 22):  # soot above the flame, fading upward
            for z in range(26, 32):
                shade(t, skin(t, kk, u, z), 0.55 + 0.07 * (z - 26) + 0.05 * abs(u - 15.5) / 3)
        for u in range(9, 23):
            for d in range(0, 5):
                P(u, d, 7, 2.9, WALL, 0.15)  # the sill
        for z in range(8, 15):
            for u in (15, 16):
                for d in (2, 3):
                    P(u, d, z, 1.2, WOOD)
        for u in range(14, 18):
            for d in range(1, 5):
                P(u, d, 15, 1.6, IRON)
        x, y = (15.5, N - 3.5) if face == 0 else (N - 3.5, 15.5)
        for (fx, fy, fz), v in flames.tongue(
            {}, x, y, 16, 11 + (0, 1, 0, -1)[(FRAME + face) % 4], 2.3, FRAME, face * 0.4, 0.9, False
        ).items():
            t.put(fx, fy, G + fz, flames.colour(v)[1], flames.colour(v)[0], 0, True)
    return t


# --- what stands on the floor -------------------------------------------------


def tub(t, cx, cy, hgt, thin, fat, open_=False, hoops=()):
    """A thing of staves: twelve of them round, each its own tone with a dark joint, bellied in the middle; hoops of iron stand a
    voxel proud and throw the only hard dark lines. The head is sunk under the rim, or there is none and one looks into the dark."""
    for z in range(hgt):
        r = thin + (fat - thin) * math.sin(math.pi * (z + 0.5) / hgt) ** 0.8
        hoop = z in hoops or z - 1 in hoops
        for x in range(int(cx - r) - 2, int(cx + r) + 4):
            for y in range(int(cy - r) - 2, int(cy + r) + 4):
                dx, dy = x - cx, y - cy
                d = flames.around(dx, dy)
                if d > r + (1 if hoop else 0):
                    continue
                turn = (math.atan2(dy, dx) / (2 * math.pi) * 12 + 0.5) % 12
                n = int(turn)
                joint = min(turn - n, n + 1 - turn) < 0.13
                own = (0, 0.25, -0.1, 0.35, 0.1, -0.15)[(n * 5 + t.seed) % 6]
                if d > r - 2.3:  # the wall, two thick
                    if hoop and d > r - 0.4:
                        t.put(x, y, G + z, 1.5 + (0.9 if z - 1 in hoops else 0) + front(x, y) * 0.4, IRON, 0.1)
                    else:
                        t.put(
                            x,
                            y,
                            G + z,
                            1.15
                            + own
                            + 0.9 * z / hgt
                            + (0.5 if z == hgt - 1 else 0)
                            - (0.55 if joint else 0)
                            - (0.9 if open_ and d < r - 1.3 and z < hgt - 1 else 0),
                            WOOD,
                            0.1,
                        )
                elif not open_ and z <= hgt - 3:
                    t.put(
                        x,
                        y,
                        G + z,
                        2.05
                        + (0.3 if int(dy + 20) // 5 % 2 else 0)
                        + front(x, y) * 0.5
                        - (0.8 if int(dy + 20) % 5 == 0 else 0),
                        WOOD,
                        0.05,
                    )  # the head, of boards along the grid
                elif open_ and z <= 2:
                    t.put(x, y, G + z, 0.25, WOOD, 0)


def barrel(seed=0, opened=False, low=False):
    """A barrel a hero could hide in. Opened: the same barrel, so it is known at once, with its head off and lying before it. Low:
    cut to a tub about the feet of whoever stands in it."""
    t = floor(seed)
    if not opened:
        tub(t, 15.5, 15.5, 22, 8.0, 10.6, False, (3, 17))
        for a, b in ((3, 5), (4, 5), (3, 6), (4, 6)):
            t.put(15 + a, 15 + b, G + 20, 0.7 if a + b < 10 else 1.3, "rust", 0)  # the bung
        return t
    if low:
        tub(t, 15.5, 15.5, 7, 9.6, 10.6, True, (3,))
    else:
        tub(t, 15.5, 15.5, 22, 8.0, 10.4, True, (3, 17))  # (in the middle, for what it held stands in it)
    for x in range(16, 32):  # its head: a disc of boards with the bar across it
        for y in range(16, 32):
            dx, dy = x - 26, y - 26
            d = flames.around(dx, dy)
            if d > 5.6:
                continue
            for z in (0, 1):
                t.put(
                    x,
                    y,
                    G + z,
                    (1.3 if z == 0 else 2.2) + (0.3 if d > 4.6 else 0) - (0.8 if int(dx + 20) % 5 == 0 else 0),
                    WOOD,
                    0.1,
                )
            if abs(dy) < 1.2 and abs(dx) < 4:
                t.put(x, y, G + 2, 1.5 + (0.4 if dy > 0 else 0), WOOD, 0)
    return t


def chest(seed=0, kind="chest"):
    """A sea chest, built as a frame with panels: plinth, corner posts and straps stand a voxel proud of the boards, and the lid is a
    broad vault that overhangs the body, for the lid is what is seen from above. The lock is one big plate. lockedChest: straps
    closer, iron edges, a padlock as large as a fist. openChest: the vault thrown back, its dark inside to the camera, gold heaped over the rim."""
    t = floor(seed)
    locked, opened = kind == "lockedChest", kind == "openChest"
    X0, X1, Y0, Y1 = 5, 26, 9, 23
    straps = (8, 9, 22, 23) + ((15, 16) if locked else ())
    tall = 9

    def iron(x, y, z, up=0.0):
        t.put(x, y, G + z, 1.35 + up + front(x, y) * 0.5, IRON, 0.1)

    def wood(x, y, z, tone):
        t.put(x, y, G + z, tone, WOOD, 0.1)

    for x in range(X0, X1 + 1):
        for y in range(Y0, Y1 + 1):
            ex, ey = min(x - X0, X1 - x), min(y - Y0, Y1 - y)
            for z in range(tall):
                plinth = z < 2
                post = ex < 3 and ey < 3 or z == tall - 1
                strap = x in straps
                if not (plinth or post or strap) and (ex < 1 or ey < 1):
                    continue  # the panels lie a voxel back
                if opened and ex > 1 and ey > 1 and z > 1:
                    continue  # hollow
                if min(ex, ey) > 2 and z < tall - 1:
                    continue
                if strap and ey < 2 and not plinth:
                    iron(x, y, z, 0.05 * z)
                elif locked and ex < 2 and ey < 2:
                    iron(x, y, z, 0.1)
                elif plinth or post:
                    wood(x, y, z, 1.2 + 0.1 * z)
                else:
                    wood(x, y, z, 1.75 + 0.05 * z + (0.3 if (z - 2) // 3 % 2 else 0) - (0.6 if (z - 2) % 3 == 2 else 0))
    deep = Y1 - Y0 + 3
    vault = lambda q: 1 + 6.4 * math.sin(math.pi * (q + 0.5) / deep) ** 0.62  # how high the lid is over its q-th row
    for x in range(X0 - 1, X1 + 2):
        for q in range(deep):
            top = int(round(vault(q)))
            strap = x in straps
            rim = x in (X0 - 1, X0, X1, X1 + 1)
            proud = 1 if strap else 0
            for k in range(top + proud):
                skin = k >= top - 2 or q < 2 or q >= deep - 2 or rim
                if not skin:
                    continue
                y, z = (
                    (Y0 - 1 + q, tall + k) if not opened else (Y0 + 2 - k, tall + q)
                )  # thrown back it stands on its hinge
                inside = opened and k < 1
                if strap and k >= top - 1 + 0:
                    iron(x, y, z, 0.35 + 0.1 * k)
                elif rim:
                    (iron if locked else wood)(x, y, z, 0.3 if locked else 1.35 + 0.1 * k)
                else:
                    wood(
                        x,
                        y,
                        z,
                        0.7
                        if inside
                        else 1.7
                        + 0.12 * k
                        + (0.35 if q // 3 % 2 else 0)
                        - (0.6 if q % 3 == 2 else 0)
                        + front(x, y) * 0.4,
                    )
    if opened:  # gold in one heap, lit by a glint that wanders
        for x in range(X0 + 2, X1 - 1):
            for y in range(Y0 + 3, Y1 - 1):
                top = 5 + 6.0 * max(0, 1 - ((x - 16) / 11) ** 2 - ((y - 17) / 8) ** 2) + h(x // 2, y // 2, 9) * 1.5
                for z in range(2, int(top)):
                    t.put(x, y, G + z, 2.2 + 0.12 * z + (0.4 if (x // 2 + y // 2) % 2 else 0), "gold", 0)
                if (x // 2 * 5 + y // 2 * 3) % 23 == beat(4) * 5:
                    t.put(x, y, G + int(top) - 1, 4.0, "gold", 0, True)
        for x, y, z in ((11, 19, 11), (20, 16, 13)):  # two stones among the coins
            for a in (0, 1):
                for b in (0, 1):
                    for c in (0, 1):
                        t.put(x + a, y + b, G + z - 2 + c, 2.4 + c * 0.9, "rust" if x < 15 else "teal", 0)
        return t
    w = 3 if locked else 2  # the lock hangs over the joint of lid and body
    for x in range(16 - w, 16 + w):
        for z in range(tall - 5, tall + 2):
            if x in (16 - w, 15 + w) and z in (tall - 5, tall + 1):
                continue
            for y in (Y1 + 1, Y1 + 2) if locked and z < tall else (Y1 + 1,):
                t.put(x, y, G + z, 2.7 + 0.12 * (z - tall + 5), "gold", 0)
    y = Y1 + (2 if locked else 1)
    for x, z in ((15, tall - 2), (16, tall - 2), (15, tall - 3), (16, tall - 3)) + (
        ((15, tall - 4), (16, tall - 4)) if locked else ()
    ):
        t.put(x, y, G + z, 0.3, IRON, 0)
    if locked:  # the padlock's bow
        for z, xs in ((tall, (13, 18)), (tall + 1, (13, 18)), (tall + 2, (14, 15, 16, 17))):
            for x in xs:
                t.put(x, Y1 + 2, G + z, 2.9, IRON, 0)
                t.put(x, Y1 + 1, G + z, 2.0, IRON, 0)
    return t


def altar(seed=0):
    """A table to lay one thing on: a broad low slab on a foot, its middle empty, so that whatever lies there is seen whole. All that
    adorns it stands off the middle: the cloth lies flat and hangs in front, the candles stand at the slab's far corners."""
    t = floor(seed)
    t.box((4, 27), (6, 25), (0, 1), 1.7, WALL, jitter=0.2)
    t.box((7, 24), (9, 22), (2, 6), lambda x, y, z: 2.0 + z * 0.05, WALL, jitter=0.2)
    t.box((5, 26), (7, 24), (7, 9), lambda x, y, z: 2.4 + front(x, y) * 0.9, WALL, jitter=0.15)
    for x in range(12, 20):  # the cloth, let into the slab
        edge = x in (12, 19)
        for y in range(7, 25):
            t.put(x, y, G + 9, 3.0 if edge else 2.0 + front(x, y) * 0.6, "gold" if edge else "plum", 0.2)
        for z in range(2, 10):
            t.put(x, 25, G + z, 3.0 if edge or z == 2 else 1.6 + z * 0.06, "gold" if edge or z == 2 else "plum", 0.2)
    for x, y in ((25, 8), (6, 23)):  # a candle to the right and to the left as the camera sees it
        for a in (0, -1 if x > 16 else 1):
            for z in range(10, 14 if a else 15):
                t.put(x + a, y, G + z, 3.6 - (0.5 if a else 0), "bone")
        t.put(x, y, G + 15, 3.8, "rust")
        t.put(x, y, G + (16 if beat(2) % 2 else 15), 2.6 if beat(2) % 2 else 3.8, "rust")
        for z in (7, 8):
            t.put(x + (2 if x > 16 else 0), y + (0 if x > 16 else 2), G + z, 3.4, "bone", 0.1)  # wax run over the edge
    for x in range(23, 27):  # a corner broken off the slab, lying at the foot
        for y in range(21, 25):
            if (x - 23) + (y - 21) >= 4:
                for z in (7, 8, 9):
                    t.cut(x, y, G + z)
    t.box((26, 29), (24, 26), (0, 1), 2.4, WALL, jitter=0.15)
    return t


def statue(seed=0):
    """A hooded figure with folded arms, in a few big cut boxes; turned to +x as a creature is."""
    t = floor(seed)
    S = lambda x, y, z: 1.3 + z * 0.06 + front(x, y) * 0.5
    t.box((6, 25), (6, 25), (0, 3), lambda x, y, z: 1.2 + z * 0.15 + front(x, y) * 0.4, IRON, cut=2)
    t.box((9, 22), (9, 22), (4, 8), S, IRON, cut=2)
    t.box((10, 21), (10, 21), (9, 18), S, IRON, cut=2)
    t.box((10, 21), (7, 24), (15, 20), S, IRON, cut=2)  # shoulders
    t.box((20, 22), (9, 22), (13, 15), lambda x, y, z: 2.6, IRON)  # the folded arms
    t.box((11, 21), (11, 20), (21, 29), S, IRON, cut=2)  # the hood
    t.box((11, 14), (14, 17), (30, 30), 3.0, IRON)
    for y in range(13, 19):
        for z in range(22, 28):
            t.put(21, y, G + z, 0.5, IRON, 0.05)  # the hollow of the hood
    for x in range(6, 14):  # growth on the plinth, climbing a shoulder
        for y in range(18, 26):
            if t.occ[x, y, G + 3] and not t.occ[x, y, G + 4]:
                t.put(x, y, G + 3, 1.4 + (x - 6) * 0.12, "moss", 0.2)
    t.box((11, 15), (22, 24), (19, 21), 2.2, "moss", jitter=0.2)
    for z in range(4, 21):  # rain off the hood has run down the near side
        for x in (15, 16, 17):
            for y in range(25, 8, -1):
                if t.occ[x, y, G + z]:
                    c = t.rgb[x, y, G + z]
                    if tuple(c) not in MOSSY:
                        t.rgb[x, y, G + z] = (c * (0.62 + 0.02 * (20 - z))).astype(c.dtype)
                    break
    for x, y, z in ((24, 6, 3), (25, 6, 3), (25, 7, 3), (25, 6, 2), (24, 24, 3), (25, 25, 3), (25, 24, 3), (25, 25, 2)):
        t.cut(x, y, G + z)  # the plinth's corners knocked off
    return t


def table(seed=0):
    t = floor(seed)
    for x in (6, 7, 24, 25):
        for y in (9, 10, 21, 22):
            for z in range(0, 10):
                t.put(x, y, G + z, 1.2 + z * 0.04, WOOD)
    t.box(
        (5, 26),
        (8, 23),
        (10, 11),
        lambda x, y, z: 1.7 + (z - 10) * 0.3 + front(x, y) * 0.6 - (0.4 if y % 5 == 3 else 0),
        WOOD,
        jitter=0.2,
    )
    for x in range(22, 27):  # one board broken short
        for y in (19, 20, 21, 22, 23):
            if x >= 26 - (y - 19) // 2 - (1 if y > 21 else 0):
                t.cut(x, y, G + 10)
                t.cut(x, y, G + 11)
    for dx in range(-2, 3):  # the ring a wet mug left
        for dy in range(-2, 3):
            if max(abs(dx), abs(dy)) == 2 and abs(dx) + abs(dy) < 4:
                t.put(14 + dx, 19 + dy, G + 11, 1.1, WOOD, 0)
    for z in (4, 5):
        for x in (24, 25):
            for y in (21, 22):
                t.put(x, y, G + z, 1.4, IRON, 0.1)  # a leg bound with iron
    t.box((9, 11), (12, 14), (12, 14), 3.2, "bone", cut=3)  # a mug
    t.box((17, 22), (15, 19), (12, 12), 3.4, "bone", cut=2)  # a plate
    return t


def aside(seed=0):
    """The chair shoved into the corner of its tile that the camera sees at the left, by one too big to stand on it."""
    c = chair(seed)
    t = floor(seed)
    up = c.occ[:, :, G:].copy()
    for x, y, z in np.argwhere(up):
        t.occ[x - 10, y + 9, G + z] = True
        t.rgb[x - 10, y + 9, G + z] = c.rgb[x, y, G + z]
    return t


def staves(seed=0):
    """What is left of a barrel under one too big to stand in it: its staves pressed apart flat on the floor, a hoop, the head."""
    t = floor(seed)
    for i, (x, y, long_, along) in enumerate(
        (
            (2, 4, 15, 0),
            (15, 1, 14, 0),
            (1, 11, 13, 1),
            (27, 8, 15, 1),
            (6, 26, 14, 0),
            (22, 18, 12, 1),
            (9, 9, 14, 0),
            (8, 18, 12, 0),
        )
    ):
        for a in range(long_):
            for b in range(3):
                for z in (
                    (0, 1) if 1 < a < long_ - 2 else (0,)
                ):  # bent as it was in the barrel: its ends lie, its middle stands off
                    px, py = (x + a, y + b) if along == 0 else (x + b, y + a)
                    t.put(
                        px, py, G + z, 1.5 + (0, 0.35, -0.15, 0.25)[i % 4] + z * 0.4 - (0.4 if b == 0 else 0), WOOD, 0.1
                    )
    for x in range(4, 27):
        for y in range(4, 27):
            d = flames.around(x - 15.5, y - 15.5)
            if 8.6 < d <= 10.2:
                t.put(x, y, G + 2 if t.occ[x, y, G + 1] else G, 1.8 + front(x, y) * 0.4, IRON, 0.1)
    return t


def chair(seed=0, low=False):
    """Low: of the back stand only the stumps, for someone stands on the seat."""
    t = floor(seed)
    for x in (11, 12, 19, 20):
        for y in (12, 13, 20, 21):
            for z in range(0, 6):
                t.put(x, y, G + z, 1.2 + z * 0.05, WOOD)
    t.box((11, 20), (12, 21), (6, 7), lambda x, y, z: 1.8 + front(x, y) * 0.7, WOOD, jitter=0.2)
    for y in range(12, 22):
        for z in range(8, 11 if low else 19):
            if y in (12, 13, 20, 21) or z in (17, 18) or z in (11, 12):
                t.put(11, y, G + z, 1.5 + z * 0.04, WOOD)
                t.put(12, y, G + z, 1.7 + z * 0.04, WOOD)
    return t


MOSSY = set()
FRAME = 0  # the room's tick, 0..15: everything that moves is built for it, and after sixteen all is as it was


def beat(every, off=0):
    """Which of its four frames a thing shows that changes once in `every` ticks. Fire changes at each, what a condition or a drop
    does at every second, a breath, a glow and a cloud at every fourth: the calmer a thing, the slower."""
    return (FRAME + off) // every % 4


def gust(late=0.0):
    """The air is still but for one gust in sixteen ticks, which crosses the room; it bends what it meets fast, lets go slowly and
    lets it swing back once: -0.3..1. At any moment most of the room rests, and the eye goes to what moves for a reason."""
    t = (FRAME - late) % 16
    at = (0, 0.7, 1.0, 0.7, 0.3, -0.3, 0, 0)
    i = int(t)
    return at[i] + (at[i + 1] - at[i]) * (t - i) if i < 7 else 0.0


# ---- what grows. Every plant is one big gesture first (a leaf that arches, a head as wide as a third of the plant's height), its colour
# runs from a dark foot to a light tip, and most of the space it takes is air: the good voxel plants measured fill 4 to 13 in a hundred.


def wind(x, y, k=1.0):
    """How far the gust pushes a tip at this place of the tile, times k."""
    return gust((x + y * 0.5) / N) * k


ACROSS = -math.pi / 4  # the way that runs across the view: what bends this way shows its bend


def blade(t, x, y, hgt, reach, ang, tone, fam="moss", light=1.9, wide=1):
    """A blade of grass: straight at first, then it bends over, the more the taller it is, and the tip of a tall one hangs. `wide`
    voxels across and one at its tip. Each step shares a face with the last. It leans more while the gust is on it."""
    reach += wind(x, y, 0.13 * hgt) * (hgt > 5)
    c, s = math.cos(ang), math.sin(ang)
    px, py = x, y
    pts = [(reach * (z / (hgt - 1)) ** 2.6, z) for z in range(hgt)] + (
        [(reach + 1, hgt - 1), (reach + 2, hgt - 2)] if hgt > 7 else []
    )

    def dot(z, v, i):
        for k in range(wide if i < len(pts) * 0.7 else 1):
            t.put(px, py + k, G + z, v + 0.35 * k, fam, 0)

    for i, (o, z) in enumerate(pts):
        nx, ny = int(round(x + c * o)), int(round(y + s * o))
        v = tone + light * (i / len(pts)) ** 1.2
        while (px, py) != (nx, ny):
            if abs(nx - px) >= abs(ny - py):
                px += 1 if nx > px else -1
            else:
                py += 1 if ny > py else -1
            dot(z, v, i)
        dot(z, v, i)


def leafed(t, x0, y0, z0, ang, n, wide, rise, fall, fam, lo=0.9, hi=3.0, rib=0.6, peak=0.55, fold=0.35):
    """A broad leaf from (x0, y0, z0): n long, `wide` across at its middle, a lens that ends in a point. It climbs by `rise` up to
    `peak` of its length and then hangs by `fall`; its sides fold down from a darker rib. Dark at the root, light at tip and edge."""
    c, s = math.cos(ang), math.sin(ang)

    def up(u):
        return rise * (1 - (1 - u / peak) ** 2) if u < peak else rise - fall * ((u - peak) / (1 - peak)) ** 2

    for x in range(int(x0) - n - 1, int(x0) + n + 2):
        for y in range(int(y0) - n - 1, int(y0) + n + 2):
            a = (x - x0) * c + (y - y0) * s
            b = abs(-(x - x0) * s + (y - y0) * c)
            u = a / n
            if not -0.5 / n <= u <= 1:
                continue
            u = max(0, u)
            w = max(0.62, wide / 2 * math.sin(math.pi * min(1, u**0.75 * 0.97 + 0.03)) ** 0.8)
            if b > w:
                continue
            z = up(u) - b * fold
            low = min(z, up(max(0, u - 1 / n)) - b * fold, up(min(1, u + 1 / n)) - b * fold)
            v = lo + (hi - lo) * u + (0.45 if b > w - 1 and w > 1.2 else 0) - (rib if b < 0.6 and w > 1.2 else 0)
            for zz in range(int(math.floor(low + 0.5)), int(math.floor(z + 0.5)) + 1):
                t.put(x, y, G + z0 + max(-z0, zz), v, fam, 0.05)


def stem(t, pts, fam, lo, hi, thick=1):
    """A stem through the points, face to face, dark at its foot."""
    x, y, z = pts[0]
    n = sum(max(abs(b - a) for a, b in zip(p, q)) for p, q in zip(pts, pts[1:])) or 1
    k = 0

    def dot(v):
        for i in range(thick):
            for j in range(thick):
                t.put(x + i, y + j, G + z, v, fam, 0.05)

    dot(lo)
    for q in pts[1:]:
        q = [int(round(v)) for v in q]
        while (x, y, z) != tuple(q):
            d = [q[0] - x, q[1] - y, q[2] - z]
            i = max(range(3), key=lambda i: (abs(d[i]), i))
            step = 1 if d[i] > 0 else -1
            if i == 0:
                x += step
            elif i == 1:
                y += step
            else:
                z += step
            k += 1
            dot(lo + (hi - lo) * min(1, k / n))


def bloom(t, x, y, z, r, fam, tone, petals=5, turn=0.3, up=0.9, heart=("gold", 3.8), glow=False):
    """A flower as a cup: broad petals that rise and lean out, dark in the throat and light at the rim, round a bright heart."""
    for i in range(petals):
        leafed(
            t,
            x,
            y,
            z,
            turn + i * 2 * math.pi / petals,
            r,
            r * 0.95,
            r * up,
            0.5,
            fam,
            tone - 1.1,
            tone + 0.6,
            rib=0.3,
            peak=0.9,
            fold=-0.3,
        )
    for dx in (0, 1):
        for dy in (0, 1):
            for dz in (0, 1, 2):
                t.put(x + dx, y + dy, G + z + 2 + dz, heart[1] - (2 - dz) * 0.4, heart[0], 0, glow)


def rosette(t, x, y, long_, wide, rise, fall, fam, lo=0.8, hi=2.8, rib=0.6):
    """Leaves round a foot: four long ones along the grid's own ways, where an edge is clean, no two of one length, and under
    them darker short ones on the slants that close the gaps."""
    for i, k in enumerate((0.72, 0.6, 0.66, 0.55)):
        leafed(
            t,
            x,
            y,
            0,
            math.pi / 4 + i * math.pi / 2,
            int(round(long_ * k * 1.2)),
            wide * 0.9,
            rise * 0.5,
            fall * 0.4,
            fam,
            lo - 0.3,
            hi - 0.9,
            rib * 0.5,
        )
    for i, k in enumerate((1.0, 0.86, 0.7, 0.78)):
        leafed(t, x, y, 0, i * math.pi / 2, int(round(long_ * k)), wide, rise, fall, fam, lo, hi, rib)


def dome(t, cx, cy, z0, r, hgt, tone, fam, glow=False, light=1.0, cut=lambda x, y, z: None):
    """A round cap: layers of cut octagons that shrink ever faster toward the top."""
    for z in range(hgt):
        w = r * math.sqrt(max(0.05, 1 - (z / hgt) ** 2.2))
        for x in range(int(cx - r) - 1, int(cx + r) + 3):
            for y in range(int(cy - r) - 1, int(cy + r) + 3):
                if flames.around(x - cx, y - cy) > w:
                    continue
                own = cut(x, y, z)
                fm, tn = own or (fam, tone + light * z / max(1, hgt - 1) - (0.5 if z == 0 else 0))
                t.put(x, y, G + z0 + z, tn, fm, 0.05, glow)


def grass(seed=0, low=False):
    """Tall grass: four big tufts off a square and bare dark moss between them, so each is seen. A tuft is one foot: broad
    blades that bend over with the wind along the grid (on a slant every step is a knob), one that bends back, and low ones that stand out
    round the foot. The gust crosses it with FRAME.
    Low: the same tufts trodden apart. Each lies outward from whoever stands in the middle, the far one half up, for it hides no one."""
    t = floor(seed, carpet=0.8)
    for i in range(4):
        q = lambda k: h(i * 5 + seed, i + 1, 20 + k) + 0.5  # 0..1, the tuft's own
        cx, cy = ((7, 8), (20, 11), (5, 24), (18, 27))[i]
        cx += int(q(1) * 4 - 2)
        cy = min(28, cy + int(q(2) * 5 - 2))
        big = 0.75 + q(3) * 0.45
        tone = 1.0 + q(4) * 0.4
        if low:
            out = 0.0 if abs(cx - 16) > abs(cy - 16) else math.pi / 2
            out += math.pi * ((cx if out == 0 else cy) < 16)
            far = i == 0
            for (dx, dy), hgt, side in (
                ((0, 0), 8, 0),
                ((1, -3), 6, -0.5),
                ((-1, 3), 6, 0.5),
                ((2, 1), 5, 0.25),
                ((-2, -1), 4, -0.25),
            ):
                blade(
                    t,
                    cx + dx,
                    cy + dy,
                    int((hgt + 4 * far) * big),
                    (5 + hgt * 0.4 - 2 * far) * big,
                    out + side,
                    tone + (0.5 if dy > 0 else 0),
                    "moss",
                    1.9,
                    2,
                )
            continue
        for j in range(4):
            a = j * 1.57 + q(6) * 6
            blade(
                t,
                cx + int(round(math.cos(a) * 2.4)),
                cy + int(round(math.sin(a) * 2.4)),
                3 + (j * 2 + i) % 4,
                2.0,
                a,
                tone,
                "moss",
                1.2,
            )
        for (dx, dy), hgt, way in (
            ((-2, 0), 9, math.pi),
            ((0, -1), 19, 0),
            ((2, 2), 13, 0),
            ((-1, 4), 9, 0),
            ((1, -4), 14, -math.pi / 2),
        ):
            blade(
                t,
                cx + dx,
                cy + dy,
                int(hgt * big),
                (1.5 + hgt * 0.2) * big,
                way,
                tone + (0.5 if dy > 0 else -0.1),
                "moss",
                2.1,
                2,
            )  # the nearer one lighter, so two read apart
        if q(7) > 0.7:  # a seed head on a straight stalk over the tuft
            top = int(15 * big)
            o = int(round(wind(cx, cy)))
            stem(t, [(cx - 2, cy - 1, 0), (cx - 2, cy - 1, top - 3), (cx - 2 + o, cy - 1, top)], "marsh", 1.6, 2.8)
            for z in range(5):
                for dx, dy in ((0, 0), (1, 0), (0, 1)):
                    if z < 4 or not (dx or dy):
                        t.put(cx - 2 + o + dx, cy - 1 + dy, G + top + z, 2.8 + z * 0.25, "marsh", 0)
    return t


def toadstool(t, cx, cy, hgt, r, fam, tone, glow=False, warts=True, lift=0):
    """A stem that swells at its foot, dark gills under an overhang, a round cap with a few pale warts two voxels wide."""
    fat = r >= 3.5
    for z in range(hgt + 1):
        w = (1.5 if z == 0 else 1.0) if fat else (0.9 if z == 0 and r > 2 else 0.4)
        for dx in range(-2, 4):
            for dy in range(-2, 4):
                if flames.around(dx - 0.5 * fat, dy - 0.5 * fat) <= w + 0.1:
                    t.put(cx + dx, cy + dy, G + z, 2.0 + 1.3 * z / hgt, "bone", 0.05)
    for z in range(lift):
        t.put(cx, cy, G + hgt + z, 3.4, fam, 0, True)
    z0 = hgt + lift
    if r >= 2:
        dome(t, cx + 0.5 * fat, cy + 0.5 * fat, z0 - 1, r - 1, 1, tone - 0.7, fam, glow)
    dome(t, cx + 0.5 * fat, cy + 0.5 * fat, z0, r, max(2, int(round(r * 0.85))), tone, fam, glow, 0.9)
    for sx, sy in ((-0.1, 0.1), (0.72, 0.05), (0.1, 0.75), (-0.62, 0.35), (0.35, -0.6)) if warts and r >= 3 else ():
        for i in range(2):
            for j in range(2):  # a wart lies on the skin, it never runs down the side
                x, y = int(round(cx + sx * r)) + i, int(round(cy + sy * r)) + j
                top = np.flatnonzero(t.occ[x, y, G + z0 :])
                if len(top):
                    t.put(x, y, G + z0 + top.max(), 3.8, "bone", 0, glow)


def fungus(seed=0):
    """Cold light: a ring of teal toadstools that breathe with FRAME, the tall ones behind, nothing in the middle: what lies or walks
    there is seen."""
    t = floor(seed)
    g = (0, 0.2, 0.35, 0.2)[beat(4)]
    for cx, cy, hgt, r in (
        (7, 7, 8, 5.4),
        (24, 6, 5, 3.4),
        (5, 23, 4, 2.8),
        (28, 16, 2, 1.6),
        (13, 28, 2, 1.8),
        (25, 27, 1, 1.4),
    ):
        toadstool(t, cx, cy, hgt, r, "teal", 2.1 + g, True)
    return t


def cage(seed=0, low=False):
    """An altar whose thing is shut away: the same altar, and bars let down round the slab. They are one voxel thick and wide apart,
    with no roof, so that what is lost is still seen from above. Low: the bars cut short round whoever stands there."""
    t = altar(seed)
    X0, X1, Y0, Y1, F, R = 5, 26, 7, 24, 10, 16 if low else 32
    for x in range(X0, X1 + 1):
        for y in range(Y0, Y1 + 1):
            if x not in (X0, X1) and y not in (Y0, Y1):
                continue
            corner = x in (X0, X1) and y in (Y0, Y1)
            bar = (
                corner or (y in (Y0, Y1) and (x - X0) % 7 == 0) or (x in (X0, X1) and (y - Y0) % 6 == 0 and y < Y1 - 2)
            )
            for z in range(F, R):
                if z == F or z == R - 1 or bar:
                    t.put(
                        x, y, G + z, (1.5 if z == F else 2.0) + (z - F) * 0.05, "rust" if z == F and bar else IRON, 0.1
                    )
    t.box((17, 20), (Y1 + 1, Y1 + 1), (F + 1, F + 5), 3.0, "gold", jitter=0.1)
    t.put(18, Y1 + 1, G + F + 3, 0.6, IRON, 0)
    t.put(19, Y1 + 1, G + F + 3, 0.6, IRON, 0)
    return t


def barricade(seed=0):
    """Thrown up in haste: five logs driven in shoulder to shoulder, no two of one height or thickness, each cut off in two
    broad steps with its pale heart bare, and two beams lashed across them with rope. The fresh cuts are the palest thing on it."""
    t = floor(seed)
    r = lambda k: h(seed * 3 + k, 7, 41 + k) + 0.5
    for i, (cx, hgt, w) in enumerate(
        ((3.5, 21, 2.6), (9.6, 25, 3.0), (16.0, 20, 2.7), (22.3, 27, 3.1), (28.2, 19, 2.5))
    ):
        hgt += int(r(i) * 3)
        cy = 12.5 + (i % 2) * 1.6
        own = (0, 0.35, -0.15, 0.25, 0.1)[i]
        for x in range(int(cx - 4), int(cx + 5)):
            for y in range(int(cy - 4), int(cy + 5)):
                d = flames.around(x - cx, y - cy)
                if d > w:
                    continue
                top = hgt - (
                    4 if y > cy + 0.5 else 0
                )  # two broad steps along the grid: a plane on the slant reads as knobs
                for z in range(top + 1):
                    if z == top and d <= w - 0.9:
                        t.put(x, y, G + z, 3.3, "bone", 0)  # the heart; the bark keeps its dark rim
                    else:
                        t.put(
                            x,
                            y,
                            G + z,
                            1.25 + own + 0.035 * z - (0.45 if d > w - 0.9 and (x < cx - 1 or x > cx + 1.5) else 0),
                            WOOD,
                            0.1,
                        )
    for z0, x0, x1, tone in ((3, 1, 28, 1.6), (11, 3, 31, 1.9)):  # two beams, neither as wide as the tile
        for x in range(x0, x1 + 1):
            for y in (16, 17, 18, 19):
                for z in range(4):
                    if (y in (16, 19)) + (z in (0, 3)) == 2:
                        continue
                    end = x in (x0, x1)
                    t.put(
                        x,
                        y,
                        G + z0 + z,
                        3.3 if end else tone + z * 0.2 + (0.15 if y == 19 else 0),
                        "bone" if end else WOOD,
                        0.05,
                    )
    for cx, z0 in ((8, 11), (21, 11), (15, 3)):  # rope: three turns round log and beam
        for k in range(3):
            for z in range(-1, 5):
                y = 20 if 0 <= z <= 3 else 19
                t.put(cx + k, y, G + z0 + z, 2.7 + 0.25 * (z == 4) - (0.8 if k == 1 else 0), "marsh", 0)
            for y in (17, 18):
                t.put(cx + k, y, G + z0 + 4, 3.0 - (0.8 if k == 1 else 0), "marsh", 0)
        for z in range(-5 if z0 > 5 else -2, -1):
            t.put(cx + 2, 20, G + z0 + z, 2.4 + 0.1 * z, "marsh", 0)  # its loose end
        t.put(cx + 2, 20, G + z0 - 1, 2.5, "marsh", 0)
    return t


def web(seed=0):
    """An old web over the floor, as a spider leaves it: a hub off the middle, seven spokes of unequal
    length at uneven angles running out to the tile's rim, and between each pair of spokes threads strung
    straight from one to the other, so the rings sag into chords and some are missing. Dull thread,
    barely lighter than the stone; two cocoons hang in it. A glint runs along a spoke with FRAME."""
    t = floor(seed)
    r = lambda k: h(seed * 5 + k, 17, 73) + 0.5
    hx, hy = 13 + int(r(0) * 6), 13 + int(r(1) * 6)

    def line(x0, y0, x1, y1, tone):
        n = int(max(abs(x1 - x0), abs(y1 - y0)) * 2) + 1
        last = None
        for i in range(n + 1):
            x, y = int(round(x0 + (x1 - x0) * i / n)), int(round(y0 + (y1 - y0) * i / n))
            if (
                last
                and last[0] != x
                and last[1] != y
                and 1 <= x < N - 1
                and 1 <= last[1] < N - 1
                and t.occ[x, last[1], G - 1]
            ):
                t.put(x, last[1], G, tone, "bone", 0.05)  # no diagonal steps
            if 1 <= x < N - 1 and 1 <= y < N - 1 and t.occ[x, y, G - 1]:
                t.put(x, y, G, tone, "bone", 0.05)
            last = (x, y)

    spokes = []
    for i in range(7):
        a = (i + r(10 + i) * 0.7) * 2 * math.pi / 7
        length = 9 + r(20 + i) * 9
        spokes.append((a, length))
        ex, ey = hx + math.cos(a) * length, hy + math.sin(a) * length
        line(hx, hy, ex, ey, 2.9 + (0.5 if i % 7 == beat(4) else 0))
    for i in range(7):  # threads from spoke to spoke
        (a0, l0), (a1, l1) = spokes[i], spokes[(i + 1) % 7]
        for k, f in enumerate((0.3, 0.55, 0.8)):
            if r(40 + i * 3 + k) < 0.22:
                continue  # a thread gone
            f0, f1 = f + (r(60 + i + k) - 0.5) * 0.12, f + (r(80 + i + k) - 0.5) * 0.12
            line(
                hx + math.cos(a0) * l0 * f0,
                hy + math.sin(a0) * l0 * f0,
                hx + math.cos(a1) * l1 * f1,
                hy + math.sin(a1) * l1 * f1,
                2.5,
            )
    for cx, cy, n in ((hx + 4, hy + 3, 3), (hx - 5, hy - 2, 2)):  # cocoons: wrapped things, long and lumpy
        t.box(
            (cx, cx + n + 1),
            (cy, cy + 1),
            (0, 1),
            lambda x, y, z: 2.6 + z * 0.4 - (0.4 if x % 2 else 0),
            "bone",
            cut=3,
            jitter=0.1,
        )
    return t


def vent(seed=0):
    """A grate in the floor: a square shaft, dark, under iron bars; a breath of vapour rises with FRAME."""
    t = floor(seed)
    for x in range(8, 24):
        for y in range(8, 24):
            rim = x in (8, 23) or y in (8, 23)
            if rim:
                t.put(x, y, G - 1, 2.9 + front(x, y) * 0.3, STONE, 0.1)
                continue
            for z in range(G - 6, G):
                t.cut(x, y, z)
            t.put(x, y, G - 7, 0.3, STONE, 0)
            if (x - 9) % 4 < 2:
                t.put(x, y, G - 1, 1.5 + front(x, y) * 0.5, IRON, 0.1)
    for i in range(3):  # vapour: small diamonds, paler upward
        z = 2 + ((beat(4) * 3 + i * 5) % 12)
        x = 12 + i * 4
        y = 12 + (i * 5) % 9
        for dx, dy, dz in ((0, 0, 0), (1, 0, 0), (0, 1, 0), (0, 0, 1), (1, 1, 0)):
            t.put(x + dx, y + dy, G + z + dz, 3.0 + z * 0.05, "slate", 0.05)
    t.floats = True  # gas may float
    return t


def trap(seed=0, fam="rust", tone=2.2, holds="fire"):
    """A pressure plate: a square stone a voxel proud of the floor, with three slots sunk in it. One model for every trap; which one
    it is, is told by a breath of what it holds leaking from the slots, in the form that thing has in the air (see air.py): never by
    colour alone, for from the game's distance seven colours in a slot are one. The alarm holds no gas but a bell."""
    t = floor(seed)
    for x in range(7, 25):
        for y in range(7, 25):
            e = min(x - 7, 24 - x, y - 7, 24 - y)
            if e == 0:
                t.put(x, y, G - 1, 1.2, STONE, 0.1)
                continue  # the gap around the plate
            ring = (
                y in (11, 12, 15, 16, 19, 20) and 10 <= x <= 21
            )  # three inlaid slots, dull: a mechanism found, not a sign
            if ring:
                t.put(
                    x, y, G - 1, tone * 0.6, fam, 0.1
                )  # sunk a voxel and dark: holes with the kind's colour deep in them
            else:
                t.put(x, y, G, 2.5 + FLOORSHIFT + min(e, 5) * 0.06 + front(x, y) * 0.3, FLOORFAM, 0.1)
    b = beat(4)

    def lump(cx, cy, z, r, up=0.0, clear=True):
        for dx in range(-r, r + 1):
            for dy in range(-r, r + 1):
                for dz in range(-r, r + 1):
                    if flames.around(dx, dy) + abs(dz) * 0.8 <= r + 0.2 and z + dz > 0:
                        t.put(cx + dx, cy + dy, G + z + dz, tone + up + dz * 0.2, fam, 0)
                        t.wet[cx + dx, cy + dy, G + z + dz] = clear

    if holds == "fire":
        heat = {}
        for cx, cy, hgt, r in ((13, 15, 10, 2.3), (19, 19, 7, 1.8)):
            flames.tongue(heat, cx, cy, 0, hgt + (0, 1, 0, -1)[FRAME % 4], r, FRAME % 4, 0.3 * (cx > 15), 0.8, False)
        for (x, y, z), v in heat.items():
            f_, tn = flames.colour(v)
            t.put(x, y, G + z, tn, f_, 0, True)
    elif holds == "billow":
        lump(15, 15, 3, 4)
        lump(20, 19, 2 + b % 2, 3, 0.3)
    elif holds == "rings":
        for i in range(4):
            a = (i + b / 4) * math.pi / 2
            lump(int(round(15.5 + math.cos(a) * 6)), int(round(15.5 + math.sin(a) * 6)), 4, 2)
    elif holds == "sheets":  # crystals grown out of the slots, still
        for i, (cx, cy, hgt) in enumerate(
            ((13, 11, 5), (18, 12, 3), (11, 16, 3), (17, 16, 7), (13, 20, 4), (20, 19, 3))
        ):
            for z in range(hgt):
                for dx, dy in ((0, 0), (1, 0), (0, 1), (1, 1)) if z < hgt - 1 else ((0, 0),):
                    t.put(cx + dx, cy + dy, G + z, tone - 0.8 + z * 0.22 + (0.6 if b == i % 4 else 0), fam, 0)
    elif holds == "column":
        lump(15, 15, 2, 2)
        lump(15 + b % 2, 16, 6, 3, 0.4)
        lump(17, 14, 10, 3, 0.8)
    elif holds == "motes":
        for i in range(11):
            t.put(9 + i * 5 % 14, 9 + i * 9 % 14, G + 2 + (i * 3 + b * 2) % 8, tone - (i % 3) * 0.5, fam, 0)
        t.floats = True
    else:  # a bell under a yoke
        for z in range(8):
            w = (4.4, 3.4, 3.2, 3.0, 2.8, 2.2, 1.2, 0.6)[z]
            for x in range(10, 23):
                for y in range(10, 23):
                    if flames.around(x - 16, y - 16) <= w:
                        t.put(x, y, G + 1 + z, tone - 0.9 + z * 0.22 + (0.5 if z == 0 else 0), fam, 0.05)
    if holds in ("billow", "rings", "column"):
        t.floats = True
    return t


def trapdoor(seed=0):
    """A hatch of boards flush with the floor, in a frame of stone, with two iron hinges and a ring."""
    t = floor(seed)
    for x in range(6, 26):
        for y in range(6, 26):
            if x in (6, 25) or y in (6, 25):
                t.put(x, y, G - 1, 2.9, STONE, 0.1)
                continue
            iron = x in (9, 10, 21, 22) and y < 13
            t.put(
                x,
                y,
                G - 1,
                1.6 if iron else 1.9 + front(x, y) * 0.5 - (0.6 if (y - 7) % 5 == 4 else 0),
                IRON if iron else WOOD,
                0.15,
            )
    for x, y in ((14, 21), (15, 21), (16, 21), (17, 21), (14, 22), (17, 22), (14, 23), (15, 23), (16, 23), (17, 23)):
        t.put(x, y, G, 1.8, IRON, 0.1)
    return t


def stones(seed=0):
    """Stepping stones: three flat stones that stand a voxel out of the water, wet and dark at the waterline."""
    t = water(seed)
    for i, (cx, cy, rx, ry) in enumerate(((8, 9, 4, 3), (17, 18, 5, 4), (25, 8, 3, 3))):
        cx += seed % 3 - 1
        for dx in range(-rx, rx + 1):
            for dy in range(-ry, ry + 1):
                if abs(dx) == rx and abs(dy) == ry:
                    continue  # cut corners
                for z in range(0, G):
                    top = z == G - 1
                    t.put(
                        cx + dx,
                        cy + dy,
                        z,
                        (2.4 + front(cx + dx, cy + dy) * 0.5 if top else 1.0 + 0.1 * z),
                        STONE,
                        0.15,
                    )
                    t.wet[cx + dx, cy + dy, z] = False
    return t


def scorch(seed=0):
    """Where something burned: the stone blackened in a patch darkest in the middle, and a few charred sticks."""
    t = floor(seed)
    for x in range(N):
        for y in range(N):
            d = abs(x - 16) + abs(y - 15) * 1.3 + h(x // 2 + seed, y // 2, 88) * 3
            if d < 12:
                for z in (G - 1, G - 2):
                    if t.occ[x, y, z] and not t.occ[x, y, z + 1]:
                        t.rgb[x, y, z] = (t.rgb[x, y, z] * (0.3 + 0.055 * max(0, d))).astype(np.uint8)
    for dx in range(-3, 4):  # a low heap of ash in the middle, an ember in it
        for dy in range(-3, 4):
            if abs(dx) + abs(dy) <= 3:
                t.put(16 + dx, 15 + dy, G, 0.5 + (abs(dx) + abs(dy)) * 0.2, "slate", 0.05)
    t.put(16, 15, G + 1, 0.6, "slate", 0.05)
    t.put(17, 15, G, 2.0 if beat(2) % 2 else 1.4, "rust", 0)
    return t


def bones(seed=0):
    """A gnoll's skull at the size of the gnoll's own head (11 long, 6 wide, 7 high), with two of its
    long bones, 2 thick like a creature's limb. Few, clean forms: a braincase with a low crest, a muzzle
    that steps down to the nose, one dark socket a side, a thin cheek arch with a gap behind it, the
    nose's hole, two fangs it rests on. Remains are no bigger than the creature they came from: a
    skull that fills the tile does not fit the creatures beside it."""
    t = floor(seed)

    def B(x, y, z, tone, fam="bone"):
        t.put(x, y, G + z, tone, fam, 0.08)

    for x in range(N):  # the dirt under it
        for y in range(N):
            if abs(x - 15) * 0.9 + abs(y - 17) * 1.2 + h(x // 3 + seed, y // 3, 71) * 3 < 10:
                c = t.rgb[x, y, G - 1]
                t.rgb[x, y, G - 1] = (c * 0.78).astype(np.uint8)
    for x in range(11, 16):  # the braincase
        for y in range(13, 19):
            for z in range(0, 6):
                if (x in (11, 15)) + (y in (13, 18)) + (z in (0, 5)) >= 2 and not (x == 15 and z < 5):
                    continue
                B(x, y, z, 2.3 + z * 0.25 + (0.25 if y == 18 else 0))
    for x in range(11, 16):
        for y in (15, 16):
            B(x, y, 6, 2.5 - (0.4 if x == 13 else 0))  # the crest
    for x in range(16, 22):  # the muzzle, a step down toward the nose
        top = 4 if x < 19 else 3
        for y in range(14, 18):
            for z in range(1, top + 1):
                if y in (14, 17) and z == top:
                    continue
                if x == 21 and y in (15, 16) and z == 3:
                    continue  # the nose's hole is a real notch at the tip
                B(x, y, z, (1.6 if x == 21 and y in (15, 16) and z == 2 else 2.4 + z * 0.25) + (0.25 if y == 17 else 0))
    for y in (18, 13):  # a socket each side, and the brow over it
        for z in (2, 3):
            B(15, y, z, 0.5, "slate")
        B(15, y, 4, 3.5)
    for x in range(14, 18):
        B(x, 19, 2, 3.0)
        B(x, 12, 2, 2.6)  # the cheek arches
    for y in (19, 12):
        B(14, y, 1, 2.6)
    B(17, 18, 2, 2.8)
    B(17, 13, 2, 2.5)
    for x in (17, 19):
        B(x, 17, 0, 3.7)
        B(x, 14, 0, 3.4)  # cheek teeth
    for y in (14, 17):
        B(21, y, 0, 3.9)
        B(20, y, 0, 2.2)  # the fangs
    for q in range(12):  # a long bone lying before it
        for dy in (0, 1):
            for z in (0, 1):
                B(7 + q, 23 + dy, z, 2.3 + z * 0.5 - (0.4 if q in (3, 4) else 0))
    for q in range(7):  # a shorter one, broken, lying across the far side
        for dx in (0, 1):
            for z in (0, 1):
                B(7 + dx, 8 + q, z, 2.2 + z * 0.5)
    return t


def rubble(seed=0):
    """Fallen masonry: whole bricks and two big lumps heaped, the heap highest in the middle."""
    t = floor(seed)
    t.box((10, 19), (11, 20), (0, 4), lambda x, y, z: 1.6 + z * 0.2 + front(x, y) * 0.4, STONE, cut=2, jitter=0.15)
    t.box((16, 23), (15, 22), (0, 2), lambda x, y, z: 1.5 + z * 0.25 + front(x, y) * 0.4, STONE, cut=2, jitter=0.15)
    for i, (x, y, along, z) in enumerate(
        ((5, 14, 1, 0), (12, 22, 0, 0), (21, 9, 1, 0), (12, 13, 1, 5), (24, 23, 0, 0), (7, 7, 0, 0))
    ):
        tone = 1.8 + h(i, seed, 90) * 0.6
        for a in range(4):
            for b2 in range(2):
                for c in range(2):
                    t.put(x + (a if along else b2), y + (b2 if along else a), G + z + c, tone + c * 0.3, WALL, 0.15)
    return t


def shrub(seed=0):
    """A bush: a dark inside, and over it pads of leaves, one small cluster used again and again, set apart so the dark shows
    between them. Low pads are dark and hang, high ones are light; a few red berries sit in pairs on the near side."""
    t = floor(seed, carpet=0.4)
    cx, cy = 15.5, 16.0
    for x in range(N):
        for y in range(N):
            for z in range(12):
                if ((x - cx) / 8.5) ** 2 + ((y - cy) / 7.5) ** 2 + ((z - 3) / 8.0) ** 2 < 1:
                    t.put(x, y, G + z, 0.5 + z * 0.05, "moss", 0.05)
    n = 46
    for i in range(n):
        u = 1 - (i + 0.5) / n * 1.12
        a = i * 2.39996 + seed
        w = math.sqrt(max(0, 1 - u * u))  # points spread evenly over a dome
        k = 1 + h(i, seed, 51) * 0.22
        x, y, z = cx + math.cos(a) * w * 11 * k, cy + math.sin(a) * w * 10 * k, max(1, 3 + u * 11 * k)
        tone = 1.1 + max(0, u) * 1.5 + h(i, 3, 52) * 0.5
        for dx in range(-2, 3):
            for dy in range(-2, 3):
                d = abs(dx) + abs(dy)
                if d > 2:
                    continue
                out = dx * math.cos(a) + dy * math.sin(a)  # the pad tips away from the bush's middle
                zz = z - out * 0.5 * w - (0.5 if d == 2 else 0)
                t.put(x + dx, y + dy, G + int(round(zz)), tone + (0.5 if d < 2 else 0.1) + out * 0.12, "moss", 0.05)
        if math.cos(a) + math.sin(a) > 0.8 and 0.05 < u < 0.6 and i % 2:
            for d in (0, 1):
                for e in (0, 1):
                    t.put(x + d, y + e, G + int(round(z)) + 1, 2.2 + e * 0.5, "rust", 0)
                    t.put(x + d, y + e, G + int(round(z)), 1.8, "rust", 0)
    return t


def bloodwort(seed=0):
    """A red cup on a thick stem over broad dark leaves with red ribs, and a bud that has yet to open."""
    t = floor(seed, carpet=0.35)
    rosette(t, 15, 16, 13, 6, 5, 4, "moss", 0.9, 2.8)
    stem(t, [(15, 15, 0), (15, 15, 9), (15, 15, 13)], "rust", 0.9, 1.7, 2)
    bloom(t, 15, 15, 13, 6, "rust", 2.1, 5, 0.5)
    stem(t, [(14, 17, 1), (11, 20, 6), (10, 21, 10)], "rust", 0.9, 1.6)
    dome(t, 10, 21, 10, 1.7, 4, 1.6, "rust", light=1.2)
    return t


def fern(t, x0, y0, ang, n, rise, fall, fam, lo, hi, side=4, z0=0):
    """A frond: an arching rib with leaflets on both sides, long at its middle and short at its ends, a gap between each two."""
    c, s = math.cos(ang), math.sin(ang)
    last = None
    for q in range(n + 1):
        u = q / n
        z = rise * (1 - (1 - u / 0.6) ** 2) if u < 0.6 else rise - fall * ((u - 0.6) / 0.4) ** 2
        p = (int(round(x0 + c * q)), int(round(y0 + s * q)), z0 + max(0, int(round(z))))
        stem(t, [last or p, p], fam, lo + (hi - lo) * u - 0.3, lo + (hi - lo) * u - 0.3)
        last = p
        if q >= 2 and q % 2 == 0:
            m = max(1, int(round(side * math.sin(math.pi * min(1, u * 0.85 + 0.12)))))
            for sg in (1, -1):
                for k in range(1, m + 1):
                    x, y = p[0] - s * k * sg + c * k * 0.45, p[1] + c * k * sg + s * k * 0.45
                    t.put(x, y, G + max(0, p[2] - k // 3), lo + (hi - lo) * u + 0.25 * k, fam, 0.05)


def hemlock(seed=0):
    """Tall and airy: a spotted stem that forks into three, each with a wide pale umbel, over two ferny leaves."""
    t = floor(seed, carpet=0.3)
    for a, n in ((0.2, 10), (2.0, 11), (4.1, 9)):
        fern(t, 15, 15, a, n, 5, 4, "moss", 0.9, 2.6)
    stem(t, [(15, 15, 0), (15, 15, 15)], "moss", 1.2, 2.2, 2)
    for z in (4, 9, 13):
        t.put(16, 16, G + z, 1.6, "rust", 0)
        t.put(15, 16, G + z + 1, 1.6, "rust", 0)
    for x, y, z, r in ((15, 15, 22, 4.6), (22, 13, 18, 3.4), (12, 22, 16, 3.4)):
        o = 0
        stem(t, [(15, 15, 12), ((15 + x) // 2, (15 + y) // 2, z - 4), (x + o, y, z - 1)], "moss", 1.8, 2.3)
        for dx in range(-5, 6):
            for dy in range(-5, 6):
                d = flames.around(dx, dy)
                if d > r:
                    continue
                if (dx % 2 == 0 and dy % 2 == 0) or d < 1:
                    t.put(x + o + dx, y + dy, G + z + (1 if d < r * 0.6 else 0), 3.9 - d * 0.08, "bone", 0)  # florets
                t.put(x + o + dx, y + dy, G + z - (0 if d < r * 0.6 else 1), 2.3, "moss", 0) if (
                    dx + dy
                ) % 2 == 0 or d < 1.5 else None
    return t


def nettle(seed=0):
    """One stalk like a tower: three storeys of toothed leaves in crossed pairs, near one size (a taper makes a fir of it), clear air
    between them, pale tassels under the crown. One sprout at its foot, nothing else, or the storeys tangle."""
    t = floor(seed, carpet=0.35)
    for x, y, top, storeys in ((12, 12, 24, ((4, 10, 5), (12, 9, 5), (19, 8, 4))), (24, 23, 9, ((5, 6, 4),))):
        o = 0
        stem(t, [(x, y, 0), (x, y, top - 4), (x + o, y, top)], "moss", 0.8, 2.0, 2 if top > 12 else 1)
        for z, n, wide in storeys:
            for q in range(4):
                leafed(t, x, y, z, q * math.pi / 2, n - q % 2, wide, 1.6, 2.4, "acid", 0.9, 2.7, 0.6, 0.5, 0.15)
            if z > 8:  # tassels hang in the corner that faces the camera
                for dz in range(4):
                    t.put(x + 2, y + 2, G + z - dz, 3.0 - dz * 0.25, "marsh", 0)
                    t.put(x + 1, y + 2, G + z, 2.4, "marsh", 0)
        for q in range(4):
            leafed(t, x + o, y, top, q * math.pi / 2, 4, 3, 1.5, 0.5, "acid", 1.9, 3.2, 0)
    return t


def gillwort(seed=0):
    """A water fern: fronds that spring from one foot and arch over, combed like gills, pale at the tips, which hang and never
    touch the ground (a tip that stands on the ground is a leg)."""
    t = floor(seed, carpet=0.35)
    for a, n, up in (
        (ACROSS - 1.9, 9, 13),
        (ACROSS + 2.35, 12, 11),
        (ACROSS + 0.75, 12, 10),
        (ACROSS + math.pi, 13, 7),
        (ACROSS, 13, 8),
        (ACROSS + 1.57, 9, 6),
    ):
        fern(t, 15, 15, a, n, up, up * 0.45, "teal", 0.8, 3.5, 4)
    return t


def shadewort(seed=0):
    """Heavy dark bells hung from stems bowed over like a crook: a pale lip, and a light like an ember that hangs out of the mouth
    (the camera looks down, so what is inside a bell is never seen). Broad moss leaves at the foot, so that the bells stand out."""
    t = floor(seed, carpet=0.3)
    rosette(t, 14, 15, 11, 6, 3, 3, "moss", 0.6, 2.0)
    for pts, r in (
        (((14, 14, 0), (13, 13, 12), (14, 13, 17), (17, 14, 19), (20, 14, 19), (21, 14, 17)), 3.6),
        (((13, 16, 0), (12, 19, 11), (12, 22, 14), (11, 25, 13)), 2.8),
    ):
        stem(t, pts, "dusk", 0.8, 2.0, 1)
        x, y, z = pts[-1]
        hgt = int(r * 1.9)
        for dz in range(hgt + 2):
            clapper = dz >= hgt
            w = 0.9 if clapper else (1.4, r * 0.72, r * 0.8, r * 0.84, r * 0.9, r + 0.7)[min(5, int(dz * 6 / hgt))]
            for dx in range(-5, 6):
                for dy in range(-5, 6):
                    if flames.around(dx, dy) > w:
                        continue
                    lip = dz == hgt - 1
                    t.put(
                        x + dx,
                        y + dy,
                        G + z - 1 - dz,
                        3.6 if clapper or lip else 2.0 + dz * 0.12,
                        "gold" if clapper else "dusk",
                        0,
                        clapper,
                    )
    return t


def cap(seed=0, fam="plum", tone=2.4, tall=9, wide=5, mark="spots"):
    """A troop of toadstools as they grow: five of unequal size standing close and off the middle. The mark: pale warts, a glow
    that breathes with FRAME, or a cap that floats off its stem on a thread."""
    t = floor(seed, carpet=0.25)
    g = (0, 0.2, 0.35, 0.2)[beat(4)] if mark == "glow" else 0
    for i, (cx, cy, k) in enumerate(((13, 14, 1.0), (21, 18, 0.7), (10, 22, 0.5), (19, 10, 0.4), (20, 25, 0.3))):
        toadstool(
            t,
            cx,
            cy,
            max(2, int(round(tall * k))),
            wide * k + 0.4,
            fam,
            tone - 0.3 + g,
            mark == "glow",
            mark != "float",
            (1 + beat(4, i * 4) // 2) if mark == "float" else 0,
        )
    return t


def swiftroot(seed=0):
    """Fronds still rolled up: springy stalks that rise from one foot and all lean one way, each ending in a wide curl, light at
    its heart."""
    t = floor(seed, carpet=0.3)
    for i, (y, reach, top, r) in enumerate(((14, 3, 15, 4.6), (18, 7, 9, 3.8), (11, -4, 8, 3.4))):
        x = 13 + reach
        way = 1 if reach > 0 else -1
        pts = [(13, 15, 0), (13 + reach // 3, (15 + y) // 2, top * 0.4), (x, y, top)]
        cx = x + way * r
        for q in range(1, 23):
            a = math.pi - q / 22 * 1.45 * 2 * math.pi
            rr = r * (1 - q / 22 * 0.8)
            pts.append((cx + way * math.cos(a) * rr, y, top + math.sin(a) * rr))
        stem(t, [tuple(int(round(v)) for v in p) for p in pts], "pool", 1.3, 4.0, 1)
        stem(t, [(int(round(p[0])), int(round(p[1])) + 1, int(round(p[2]))) for p in pts[:4]], "pool", 1.5, 2.4, 1)
    return t


def leadroot(seed=0):
    """Broad grey leaves too heavy for the plant, a dark rib in each: they arch a little off a brass knob and lie on the ground."""
    t = floor(seed, carpet=0.3)
    rosette(t, 15, 15, 14, 8, 3.5, 3.5, "slate", 0.8, 3.1, 1.0)
    dome(t, 15, 15, 0, 3.0, 8, 1.0, "gold", light=1.6)
    return t


def ball(seed=0, fam="gold"):
    """Puffballs as they crowd: lumps of unequal size pressed together; the biggest has burst open at its top and breathes out dust."""
    t = floor(seed, carpet=0.25)
    for i, (cx, cy, r) in enumerate(((14, 14, 5.6), (22, 18, 3.8), (11, 22, 3.4), (19, 25, 2.2))):
        hgt = int(r * 1.25) + (1 if i == 0 and beat(4) == 2 else 0)
        hole = lambda x, y, z: (fam, 0.6) if i == 0 and z >= hgt - 1 and flames.around(x - cx, y - cy) < 2 else None
        dome(t, cx, cy, 0, r, hgt, 1.7, fam, light=1.5, cut=hole)
    if beat(4) == 3:
        for dx, dy, dz in ((0, 0, 2), (1, 0, 3), (0, 1, 4), (-1, 1, 3)):
            t.put(14 + dx, 14 + dy, G + 6 + dz, 3.7, fam, 0)
    return t


def pods(seed=0, fam="rust", tone=3.0, shape="round"):
    """What a herb has shed: four pods on short stems over a patch of moss, each a small cut box, light on top."""
    t = floor(seed, carpet=0.3)
    for i, (cx, cy, hgt) in enumerate(((11, 12, 3), (19, 10, 5), (21, 20, 2), (12, 21, 4))):
        bob = beat(4, i * 4) == 0
        for z in range(hgt + bob):
            t.put(cx, cy, G + z, 1.5 + z * 0.1, "moss", 0.1)
        if shape == "tall":  # a seed head: slim and long, split at its top
            t.box(
                (cx - 1, cx + 1),
                (cy - 1, cy + 1),
                (hgt + bob, hgt + 4 + bob),
                lambda x, y, z: tone - 1.0 + (z - hgt) * 0.35,
                fam,
                cut=2,
                jitter=0.1,
            )
            t.cut(cx, cy, G + hgt + 4 + bob)
        elif shape == "flat":  # a bulb that sits low and wide
            t.box(
                (cx - 2, cx + 2),
                (cy - 2, cy + 2),
                (hgt + bob, hgt + 1 + bob),
                lambda x, y, z: tone - 0.7 + (z - hgt) * 0.6,
                fam,
                cut=2,
                jitter=0.1,
            )
            t.put(cx, cy, G + hgt + 2 + bob, tone + 0.3, fam, 0.05)
        elif shape == "cap":  # a button: a small cap over a neck
            t.box(
                (cx - 2, cx + 2), (cy - 2, cy + 2), (hgt + 1 + bob, hgt + 1 + bob), tone - 0.3, fam, cut=2, jitter=0.1
            )
            t.box((cx - 1, cx + 1), (cy - 1, cy + 1), (hgt + 2 + bob, hgt + 2 + bob), tone + 0.2, fam, jitter=0.1)
            t.put(cx, cy, G + hgt + bob, 3.0, "bone", 0.05)
        else:
            t.box(
                (cx - 1, cx + 1),
                (cy - 1, cy + 1),
                (hgt + bob, hgt + 2 + bob),
                lambda x, y, z: tone - 0.8 + (z - hgt) * 0.5,
                fam,
                cut=3,
                jitter=0.1,
            )
    return t


def aged(build):
    """A thing that stands in the ruin shares its age: worn patches, chipped corners, and moss
    creeping up its foot where the place is damp. One rule for every prop."""

    def f(seed=0):
        t = build(seed)
        base = floor(seed)
        prop = t.occ & ~base.occ
        prop[:, :, :G] = False
        o = np.zeros((N + 2, N + 2, H + 2), bool)
        o[1:-1, 1:-1, 1:-1] = t.occ
        for x, y, z in np.argwhere(prop):
            free = sum(
                not o[x + 1 + a, y + 1 + b, z + 1 + c]
                for a, b, c in ((1, 0, 0), (-1, 0, 0), (0, 1, 0), (0, -1, 0), (0, 0, 1))
            )
            if z - G < 1 + int((h(x // 3 + seed, y // 3, 93) + 0.5) * 5 * CTX.damp) and free >= 1:
                t.put(x, y, z, 1.5 + (z - G) * 0.25, "moss", 0.25)
        return t

    return f


# How each plant lives, as a creature's pose table does: how far its crown swings across the view, how much later the crown moves
# than the foot, how much it swells and sinks (a part of its height). Each has its own temper, told by its name.
LIFE = {
    "shrub": (1.2, 0.8, 0.05),
    "fungus": (0.0, 0.0, 0.12),
    "bloodwort": (2.2, 1.0, 0.10),
    "gillwort": (1.0, 0.5, 0.16),
    "floatcap": (2.4, 1.2, 0.10),
    "puffball": (0.0, 0.0, 0.22),
    "hemlock": (3.2, 1.3, 0.0),
    "shadewort": (2.4, 0.9, 0.0),
    "glowcap": (0.8, 0.8, 0.12),
    "nettle": (2.6, 1.4, 0.0),
    "sleepcap": (0.8, 1.6, 0.2),
    "swiftroot": (3.6, 2.2, 0.0),
    "leadroot": (0.0, 0.0, 0.14),
}


def living(name, build):
    """Moves a plant as one body while the gust is on it: its layers slide across the view, the higher the later and the further, and it
    ducks a little. Between two gusts it stands still. The floor under it stays."""
    if name not in LIFE:
        return build
    swing, lag, breath = LIFE[name]

    def f(seed=0):
        t = build(seed)
        own = t.occ & ~floor(seed).occ
        own[:, :, :G] = False
        hgt = int(np.argwhere(own)[:, 2].max()) - G + 1
        duck = 1 - breath * 0.7 * max(0.0, gust(0.5))
        occ, rgb, glow = own.copy(), t.rgb.copy(), t.glow.copy()
        t.occ &= ~own
        t.glow &= ~own
        tall = max(2, int(round(hgt * duck)))
        for z in range(min(tall, H - G)):
            src = min(hgt - 1, int(z * hgt / tall))
            s_ = 0.6 * swing * (z / hgt) ** 1.5 * gust(0.5 + lag * z / hgt)
            dx, dy = int(math.floor(s_ + 0.7)), -int(math.floor(s_ + 0.3))
            for x, y in np.argwhere(occ[:, :, G + src]):
                a, b = x + dx, y + dy
                if 0 <= a < N and 0 <= b < N:
                    t.occ[a, b, G + z] = True
                    t.rgb[a, b, G + z] = rgb[x, y, G + src]
                    t.glow[a, b, G + z] = glow[x, y, G + src]
        return t

    return f


def seated(build):
    """The grid's rule for every tile, as for the creatures: a part joins the rest face to face. A piece
    that only touches by an edge gets the one voxel that joins it (in its own colour, on the lower of the
    two places); a piece that touches nothing is dropped. Gas is the one thing that may float: a tile
    names it by `t.floats = True`."""

    def f(seed=0):
        t = build(seed)
        if getattr(t, "floats", False):
            return t
        for _ in range(4):
            parts = loose(t.occ)
            if not parts:
                break
            for c in parts:
                mine = set(c)
                done = False
                for x, y, z in sorted(c, key=lambda v: v[2]):
                    for a, b in ((0, 1), (0, 2), (1, 2)):
                        for da in (-1, 1):
                            for db in (-1, 1):
                                r = [x, y, z]
                                r[a] += da
                                r[b] += db
                                r = tuple(r)
                                if not all(0 <= r[i] < t.occ.shape[i] for i in range(3)) or not t.occ[r] or r in mine:
                                    continue
                                u = [x, y, z]
                                u[a] += da
                                v = [x, y, z]
                                v[b] += db
                                w = tuple(min((u, v), key=lambda k: k[2]))
                                t.occ[w] = True
                                t.rgb[w] = t.rgb[x, y, z]
                                done = True
                                break
                            if done:
                                break
                        if done:
                            break
                    if done:
                        break
                if not done:
                    for v in c:
                        t.occ[v] = False
        return t

    return f


# The plants by the names the game has for them: how each grows, the name of what it sheds, the family and the step of that.
HERBS = {
    "bloodwort": (bloodwort, "pods", "rust", 2.4),
    "gillwort": (gillwort, "gillpods", "pool", 3.4),
    "floatcap": (lambda s=0: cap(s, "plum", 2.6, 11, 4, "float"), "floatpods", "plum", 2.3),
    "puffball": (ball, "puffpods", "gold", 3.6),
    "hemlock": (hemlock, "hempods", "moss", 3.6),
    "shadewort": (shadewort, "shadepods", "dusk", 2.4),
    "glowcap": (lambda s=0: cap(s, "gold", 2.5, 7, 5, "glow"), "glowpods", "gold", 3.9),
    "nettle": (nettle, "nettlepods", "acid", 3.4),
    "sleepcap": (lambda s=0: cap(s, "plum", 3.3, 6, 6, "spots"), "sleeppods", "plum", 3.9),
    "swiftroot": (swiftroot, "swiftpods", "pool", 3.9),
    "leadroot": (leadroot, "leadpods", "slate", 3.2),
}


def shed(herb):
    """The pods of a herb take after the plant."""
    _, _, fam, tone = HERBS[herb]
    form = "cap" if "cap" in herb else "flat" if "root" in herb else "round" if herb == "puffball" else "tall"
    return lambda seed=0: pods(seed, fam, tone, form)


# Every tile but the walls, by the name the game has for it. ("low": cut low, for someone or something is there.)
TILES = {
    "floor": floor,
    "stairs": stairs,
    "water": water,
    "deep": lambda s=0: water(s, True),
    "bridge": bridge,
    "stones": stones,
    "torch": torch,
    "door": door,
    "openDoor": open_door,
    "locked": locked,
    "lowdoor": lowdoor("door"),
    "lowopenDoor": lowdoor("door", True),
    "lowlocked": lowdoor("locked"),
    "barrel": aged(barrel),
    "broken": lambda s=0: barrel(s, True),
    "lowbroken": lambda s=0: barrel(s, True, True),
    "flatbroken": staves,
    "chest": aged(chest),
    "lockedChest": aged(lambda s=0: chest(s, "lockedChest")),
    "openChest": aged(lambda s=0: chest(s, "openChest")),
    "altar": aged(altar),
    "statue": aged(statue),
    "table": aged(table),
    "chair": aged(chair),
    "lowchair": lambda s=0: chair(s, True),
    "asidechair": aside,
    "cage": aged(cage),
    "lowcage": lambda s=0: cage(s, True),
    "barricade": aged(barricade),
    "web": web,
    "vent": vent,
    "scorch": scorch,
    "bones": bones,
    "rubble": rubble,
    "grass": grass,
    "lowgrass": lambda s=0: grass(s, True),
    "fungus": fungus,
    "shrub": shrub,
    "trap-fire": lambda s=0: trap(s, "rust", 2.4, "fire"),
    "trap-caustic": lambda s=0: trap(s, "acid", 2.7, "billow"),
    "trap-confusion": lambda s=0: trap(s, "plum", 2.7, "rings"),
    "trap-paralysis": lambda s=0: trap(s, "gold", 3.1, "sheets"),
    "trap-smoke": lambda s=0: trap(s, "slate", 1.2, "column"),
    "trap-spores": lambda s=0: trap(s, "plum", 3.5, "motes"),
    "trap-alarm": lambda s=0: trap(s, "gold", 2.6, "bell"),
    "trapdoor": trapdoor,
    **{herb: made[0] for herb, made in HERBS.items()},
    **{made[1]: shed(herb) for herb, made in HERBS.items()},
}
TILES = {name: seated(living(name, build)) for name, build in TILES.items()}
