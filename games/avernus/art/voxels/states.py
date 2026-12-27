"""What the conditions of the game (core/stats.nox) put on a body, by one rule and with no second model.

What is drawn is worked out from the voxels of the body alone: its skin, its head, its feet, its flanks. A condition is told
by the place it takes, then by its form, then by its family, which is the family of the gas or the bolt that brings it.
Two that undo each other take the same place and do the opposite there, so they are never seen together; conditions of
different places can be worn at once. One moves at every second tick (tiles.beat), the creature under it breathes at every
fourth."""

import math

import numpy as np

import air
import flames
import kit
import tiles

N = 32
SIDES = ((1, 0, 0), (-1, 0, 0), (0, 1, 0), (0, -1, 0), (0, 0, 1), (0, 0, -1))


def grown(m):
    """A mask and all it touches face to face."""
    p = np.pad(m, 1)
    return (
        p[1:-1, 1:-1, 1:-1]
        | p[2:, 1:-1, 1:-1]
        | p[:-2, 1:-1, 1:-1]
        | p[1:-1, 2:, 1:-1]
        | p[1:-1, :-2, 1:-1]
        | p[1:-1, 1:-1, 2:]
        | p[1:-1, 1:-1, :-2]
    )


class Worn(air.Air):
    """A creature with what it is under. `body` marks the creature's own voxels: what is put on never covers them unless it says so."""

    def __init__(self, b):
        super().__init__()
        self.occ[:], self.rgb[:] = b.occ, b.rgb
        self.glow[:] = getattr(b, "glow", False)
        self.measure()

    def measure(self):
        self.body = self.occ.copy()
        v = np.argwhere(self.body)
        self.low = v.min(0)
        self.high = v.max(0)
        self.skin = self.body & ~self.deep(self.body)
        solid = self.deep(self.body)
        solid = solid if solid.any() else self.body  # held things and horns are thin: they have no inside
        self.trunk = grown(grown(solid)) & self.body  # so the body proper is what has one, and its skin
        s = np.argwhere(solid)
        near = s[np.argmax(s[:, 2] * 1.0 + s[:, 0] * 0.7)]  # the head is what is solid, high and in front
        s = s[np.abs(s - near).max(1) <= 4]
        self.head = s.mean(0)
        self.brow = max(2.5, float(np.abs(s[:, :2] - self.head[:2]).max()) + 1)
        f = v[v[:, 2] <= self.low[2] + 2]
        self.feet = f.mean(0)
        self.stand = float(max(np.ptp(f[:, 0]), np.ptp(f[:, 1])) / 2) + 1

    @staticmethod
    def deep(m):
        return ~grown(~np.pad(m, 1))[1:-1, 1:-1, 1:-1]

    def add(self, x, y, z, tone, fam, wet=False, glow=False):
        x, y, z = int(round(x)), int(round(y)), int(round(z))
        if min(x, y, z) >= 0 and max(x, y, z) < N and not self.body[x, y, z]:
            self.dot(x, y, z, tone, fam, wet, glow)

    def spots(self, n, where):
        """n places of the skin, each as far from the others as can be, always the same for one shape."""
        s = np.argwhere(self.skin & self.trunk & where)
        out = [
            s[np.argmax(s[:, 1] * 2 + s[:, 2] - s[:, 0])]
        ]  # the near flank first, never the crown: that would be a hat
        while len(out) < min(n, len(s)):
            out.append(s[np.argmax(np.min([((s - o) ** 2).sum(1) for o in out], axis=0))])
        return [tuple(map(int, o)) for o in out]

    def paint(self, mask, fam, keep=1.0, shift=0.0, glow=False):
        """Recolours voxels of the body in a family by how light each was, so its forms stay."""
        for p in np.argwhere(mask & self.body):
            p = tuple(p)
            light = self.rgb[p].astype(float) @ (0.3, 0.59, 0.11) / 255
            self.rgb[p] = kit.colour(fam, round((light * 4.4 * keep + shift) * 4) / 4)
            self.glow[p] |= glow

    def ring(self, cx, cy, z, r, tone, fam, thick=1.0, wet=False, glow=False, part=lambda a: True):
        R = int(r + 2)
        for x in range(int(cx) - R, int(cx) + R + 2):
            for y in range(int(cy) - R, int(cy) + R + 2):
                d = flames.around(x - cx, y - cy)
                if r - thick < d <= r and part(math.atan2(y - cy, x - cx)):
                    self.add(x, y, z, tone, fam, wet, glow)

    def raise_(self, dx, dz):
        for a in (self.occ, self.rgb, self.glow):
            a[:] = np.roll(a, (dx, dz), (0, 2))
        self.measure()


# ---- the skin ----


def grid():
    return np.meshgrid(*[np.arange(N)] * 3, indexing="ij")


def front(w):
    return grid()[0] > w.head[0] + 1  # the face: kept clear


def wet(w, f):
    """Darker and cooler, drops run off its undersides into a puddle."""
    w.rgb[w.body] = (w.rgb[w.body] * 0.62 + np.array([28, 62, 84]) * 0.38).astype(np.uint8)
    r = w.stand + 3.5
    for x in range(N):
        for y in range(N):
            d = flames.around(x - w.feet[0], y - w.feet[1]) + math.sin(x * 0.9 + y * 0.5) * 0.9
            if d <= r:
                w.add(x, y, 0, 3.0 if d > r - 1.2 else 2.3, "pool", True)
    x, y, z = grid()
    under = ~np.roll(w.body, 1, 2) & (z > w.low[2] + 3)
    for i, (px, py, pz) in enumerate(w.spots(7, under)):
        for k in range(2):
            w.add(px, py, pz - 1 - (f * 2 + i * 3) % 8 - k, 3.6 - k * 0.6, "pool")


def corroded(w, f):
    """Patches eaten a voxel deep, with a dark rim and a bright wet floor; a thread of vapour over two of them."""
    x, y, z = grid()
    inner = w.deep(w.body)
    for i, p in enumerate(w.spots(7, (z > w.low[2] + 2) & ~(front(w) & (z > w.head[2] - 2)))):
        d = abs(x - p[0]) + abs(y - p[1]) + abs(z - p[2])
        m = w.skin & (d <= 3)
        for q in map(tuple, np.argwhere(m)):
            e = int(d[q])
            near = [tuple(np.add(q, s)) for s in SIDES]
            under = any(max(a) < N and min(a) >= 0 and inner[a] for a in near)
            w.rgb[q] = kit.colour("acid", 0.9 if e == 3 else 3.5 - 0.4 * e + (0.4 if (f + i) % 4 == 0 else 0))
            w.glow[q] = e < 3
            if e < 2 and under:
                w.occ[q] = False
                [
                    w.rgb.__setitem__(a, kit.colour("acid", 3.1)) or w.glow.__setitem__(a, True)
                    for a in near
                    if max(a) < N and min(a) >= 0 and w.body[a] and not w.skin[a]
                ]
        if i % 3 == 0:
            for k in range(4):
                w.add(p[0] + (f + k) % 2, p[1], p[2] + 3 + k + f, 3.2 - k * 0.3, "acid", True)


def weakened(w, f):
    """The colour runs out of it from the top and trickles down as grey dust."""
    x, y, z = grid()
    half = w.low[2] + (w.high[2] - w.low[2]) * 0.4
    w.paint(z > half, "stone", 1.0, 0.0)
    for i, p in enumerate(w.spots(8, (z > half) & ~np.roll(w.body, 1, 2))):
        q = (f * 3 + i * 4) % 12
        for k in range(2):
            w.add(p[0], p[1], p[2] - 1 - q + k, 2.6 - k * 0.5, "stone")


def poisoned(w, f):
    """Sick green blotches that throb, bubbles that rise out of them and burst."""
    x, y, z = grid()
    for i, p in enumerate(w.spots(8, z > w.low[2] + 3)):
        d = abs(x - p[0]) + abs(y - p[1]) + abs(z - p[2])
        w.paint(w.skin & (d <= 2 + (f + i) % 2), "acid", 1.0, 0.7)
    for i, p in enumerate(w.spots(5, ~np.roll(w.body, -1, 2) & (z > w.low[2] + 5))):
        q = (f + i * 3) % 4
        r = (1, 1.6, 2, 0)[q]
        if r:
            [
                w.add(p[0] + a, p[1] + b, p[2] + 2 + q * 2 + c, 3.0 + c * 0.4, "acid", True)
                for a in (-1, 0, 1, 2)
                for b in (-1, 0, 1, 2)
                for c in (-1, 0, 1, 2)
                if math.dist((a, b, c), (0.5, 0.5, 0.5)) <= r
            ]


def mending(w, f):
    """A band of light climbs the body and motes of it go up round it."""
    x, y, z = grid()
    hgt = w.high[2] - w.low[2]
    at = w.low[2] + hgt * (f + 0.5) / 4
    w.paint(w.skin & (abs(z - at) < 2), "moss", 0.8, 2.0, True)
    c = (w.low + w.high) / 2
    r = max(w.high[0] - w.low[0], w.high[1] - w.low[1]) / 2 + 1.5
    for i in range(8):
        th = i * 2.4 + f * 0.5
        zz = w.low[2] + (i * 5 + f * 2) % (hgt + 5)
        for k in range(3):
            w.add(
                c[0] + math.cos(th) * min(r, 11),
                c[1] + math.sin(th) * min(r, 11),
                zz - k,
                4.0 - k * 0.7,
                "moss",
                glow=True,
            )


def radiant(w, f):
    """It shines from within: every voxel by its own light, and thin rays stand off it, long and short by turns."""
    w.rgb[w.body] = np.minimum(255, w.rgb[w.body] * 0.8 + np.array([104, 78, 14])).astype(np.uint8)
    w.glow[w.body] = True
    c = (w.low + w.high) / 2
    for i in range(8):
        th = i * math.pi / 4 + 0.39
        ux, uy, uz = math.cos(th) * 0.707, -math.cos(th) * 0.707, math.sin(th)
        d = 0
        while (
            d < 24
            and any(0 <= int(q) < N for q in (c[2] + uz * d,))
            and w.body[
                tuple(
                    np.clip(np.round(c + np.array([ux, uy, uz]) * np.arange(d, 26, 1.0)[:, None]), 0, N - 1)
                    .astype(int)
                    .T
                )
            ].any()
        ):
            d += 1
        for k in range(2, 5 + 2 * ((i + f) % 2)):
            w.add(c[0] + ux * (d + k), c[1] + uy * (d + k), c[2] + uz * (d + k), 4.0 - k * 0.12, "gold", glow=True)


# ---- the head ----


def confused(w, f):
    """Two strands, plum and teal, chase each other round the head: the bolt's own."""
    for i, fam in enumerate(("plum", "teal")):
        for dz in (0, 1):
            w.ring(
                w.head[0],
                w.head[1],
                w.head[2] + 3 + dz + i,
                w.brow + 3.2,
                2.9 + dz * 0.4,
                fam,
                1.4,
                glow=True,
                part=lambda a: (a - f * math.pi / 2 - i * math.pi) % (2 * math.pi) < 2.1 - dz * 0.5,
            )


def telepathic(w, f):
    """Rings of light go out from the brow, each wider and fainter."""
    for i in range(2):
        q = (f + i * 2) % 4
        w.ring(
            w.head[0], w.head[1], w.head[2] + 2, w.brow + 2 + q * 2, 3.8 - q * 0.5, "plum", 1.05, wet=q > 1, glow=True
        )


def fringe(w, n=3):
    """Places on an arc over the head that faces the camera: (across, up) from its crown."""
    top = max(z for x, y, z in np.argwhere(w.body) if max(abs(x - w.head[0]), abs(y - w.head[1])) <= 2)
    return [(w.head[0] + a, w.head[1] - a, top + u, a) for a, u in ((-4, 0), (0, 2), (4, 0))]


def brave(w, f):
    """Three rays stand up from the head like a crest."""
    for i, (x, y, z, a) in enumerate(fringe(w)):
        for k in range(5 + (i == 1) * 2 + (f + i) % 2):
            for d in (0, 1) if k < 3 + (i == 1) else (0,):
                w.add(
                    x + a * k * 0.12 + d,
                    y - a * k * 0.12,
                    z + k,
                    3.9 - k * 0.22,
                    "gold" if k < 4 else "rust",
                    glow=True,
                )


def frightened(w, f):
    """It trembles, pale, and drops fly off its head."""
    w.raise_((0, 1, 0, -1)[f], 0)
    w.rgb[w.body] = (w.rgb[w.body] * 0.74 + np.array([196, 206, 214]) * 0.26).astype(np.uint8)
    for i, (x, y, z, a) in enumerate(fringe(w)):
        q = (f + i) % 4
        a = a or 0.5
        x, y, z = x + a * q * 0.35, y - a * q * 0.35, z + (1, 3, 4, 3)[q]  # out, up, and falling again
        for dx, dy, dz in (
            (0, 0, 0),
            (1, 0, 0),
            (0, 1, 0),
            (1, 1, 0),
            (0, 0, 1),
            (1, 0, 1),
            (0, 1, 1),
            (1, 1, 1),
            (0, 0, 2),
            (0, 0, 3),
        ):
            w.add(x + dx, y + dy, z + dz, 3.2 + dz * 0.3, "dusk")


def gilled(w, f):
    """Teal fins open and close on the neck, bubbles leave the mouth."""
    cx, cy, cz = w.head
    for s in (-1, 1):
        for k in range(3):
            for d in range(1, 12):
                x, y, z = int(cx) - 1 - k * 2, int(round(cy + s * d)), int(cz) - 1
                if 0 <= y < N and not w.body[x, y, z]:
                    for e in range(3 + (f % 2) - (k == 2)):
                        for zz in range(3 - (e > 1)):
                            w.add(
                                x - e // 2, y + s * e, z + zz + e // 2, 3.4 - zz * 0.3 - e * 0.3 + (e > 1) * 0.6, "teal"
                            )
                    break
    for i in range(4):
        q = (f * 3 + i * 5) % 14
        [
            w.add(w.head[0] + w.brow + 2 + i % 2 + a, cy + b + (i % 3) - 1, cz + q + c, 3.8 - c * 0.4, "teal", True)
            for a in (0, 1)
            for b in (0, 1)
            for c in (0, 1)
        ]


# ---- the feet ----


def slowed(w, f):
    """Heavy rings of dusk lie round the legs, the bolt's own; they tighten by turns."""
    for i in range(3):
        w.ring(
            w.feet[0],
            w.feet[1],
            w.low[2] + 1 + i * 3,
            min(14, w.stand + 3.4 - i * 0.6 + (0.9 if (f + i) % 4 == 0 else 0)),
            2.7 + i * 0.4,
            "dusk",
            1.3,
            glow=True,
        )


def caught(w, f):
    """Whatever has hold of it: two jaws with pale teeth have closed round its feet, and bite by turns."""
    r = min(13, w.stand + 3.2 + (1.0 if f % 4 == 0 else 0))
    x, y, z = w.feet[0], w.feet[1], int(w.low[2])
    for k in range(2):
        w.ring(x, y, z + k, r, 1.8 + k * 0.7, "rust", 1.8, part=lambda a: abs(math.sin(a)) > 0.28)
    for i in range(8):
        th = (i + 0.5) * math.pi / 4
        for k in range(4):
            w.add(x + math.cos(th) * (r - 0.6 - k * 0.6), y + math.sin(th) * (r - 0.6 - k * 0.6), z + 2 + k, 2.8 + k * 0.4, "bone")


def hasted(w, f):
    """Lines of wind stream back along both flanks, long and short by turns."""
    hgt = w.high[2] - w.low[2]
    for i in range(6):
        z = w.low[2] + 2 + int(hgt * ((i * 0.37) % 0.8))
        row = np.argwhere(w.trunk[:, :, z])
        if not len(row):
            continue
        y = row[:, 1].max() + 2 if i % 2 else row[:, 1].min() - 2
        x0 = row[:, 0].mean() + 2 - (f * 4 + i * 3) % 9
        long_ = 9 + i % 3 * 3
        for k in range(long_):
            for d in (0, 1) if k < long_ * 0.5 else (0,):
                w.add(x0 - k, y, z + d, 4.0 - k * 1.8 / long_, "dusk", glow=True)


def weighted(w, f):
    """An iron ball lies on the floor behind it, and a chain runs from the ball to a shackle round its foot. The chain lies where the
    camera sees it, along the grid: first across the view, link by link, a pale one flat and a dark one between."""
    r = 3.7
    bx, by = round(max(4, w.feet[0] - w.stand - 7)), round(min(27, w.feet[1] + w.stand + 5))
    x, y, z = grid()
    dx, dy = abs(x - bx), abs(y - by)
    for p in np.argwhere(
        (z < 7) & (np.maximum(dx, dy) * 0.62 + (dx + dy) * 0.38 <= r * np.maximum(0, 1 - ((z - 3) / 4.1) ** 2) ** 0.5)
    ):
        w.add(*p, 0.8 + p[2] * 0.25, "slate")
    foot = np.argwhere(w.body & (z <= w.low[2] + 2))
    a, b, c = foot[np.argmax(foot[:, 1] * 1.0 - foot[:, 0] * 0.4)]  # the near foot, at the back
    w.ring(a - 0.5, b - 0.5, int(c), 2.6, 3.0, "slate", 1.2)
    path = [(bx + int(r) + 1, by - 1)]  # face to face from the ball to the foot
    while path[-1] != (a, b + 1) and len(path) < 40:
        p, q = path[-1]
        path.append(
            (p + (1 if a > p else -1), q) if abs(a - p) >= abs(b + 1 - q) else (p, q + (1 if b + 1 > q else -1))
        )
    for k, (p, q) in enumerate(path):
        pale = k % 4 < 2
        w.add(p, q, 0, 3.3 if pale else 1.5, "slate")
        if pale:
            w.add(p, q, 1, 3.6, "slate")
            w.add(p, q + 1, 0, 2.7, "slate")


def floating(w, f):
    """Lifted off the floor; rings of pale light go up under it."""
    up = min(6 + (0, 1, 1, 0)[f], N - 1 - int(w.high[2]))
    stand = min(8.0, w.stand + 2)
    w.raise_(0, max(0, up))
    for i in range(2):
        q = (f + i * 2) % 4
        w.ring(w.feet[0], w.feet[1], q + i, stand + 1.5 - q * 1.4, 3.7 - q * 0.3, "plum", 1.2, glow=True)


def asleep(body):
    """It has lain down: what carries it is folded away and every part comes down until it rests on what is under it, so the trunk and the
    head lie on the floor, a neck lies on its own coils, and a limb, a tail or a thing held lies flat. Its colours are a dull step darker
    and what glowed is embers; it breathes by one voxel, once in the four frames. No sign hangs over it: how low and still it is tells it."""
    w, f = Worn(body), tiles.beat(4)
    core = np.argwhere(w.deep(w.body))
    core = core if len(core) > 30 else np.argwhere(w.body)
    foot = int(w.low[2])
    down = foot + min(
        int(np.quantile(core[:, 2], 0.15)) - foot, int((w.high[2] - foot) * 0.45)
    )  # how high the trunk stood
    occ, rgb = np.zeros_like(w.occ), np.zeros_like(w.rgb)
    trunk = grown(w.trunk) & w.body
    piles = {}
    for x, y in np.argwhere(w.body.any(2)):
        zs = np.nonzero(w.body[x, y])[0]
        low = zs[zs >= down] if trunk[x, y].any() else zs[-3:]
        if len(low):
            piles[x, y] = low
    half = max(map(len, piles.values())) * 0.5
    for (x, y), low in piles.items():
        rise = f == 1 and len(low) > half
        for q in range(len(low) + rise):
            z = low[max(0, q - rise)]
            c = w.rgb[x, y, z].astype(float)
            occ[x, y, q] = True
            rgb[x, y, q] = (
                kit.colour("rust", 0.5 + (c @ (0.3, 0.59, 0.11)) / 255 * 2.0)
                if w.glow[x, y, z]
                else kit.dull(c)
            )
    w.occ[:], w.rgb[:], w.glow[:] = occ, rgb, False
    kit.trim(w)
    w.measure()
    return w
