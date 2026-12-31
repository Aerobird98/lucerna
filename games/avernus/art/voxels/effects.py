"""What passes through a cell for a moment: things in flight, the fifteen bolts of the game, bursts, blows, blood.
Overlays like fire and gas (air.py), strictly on the grid, moving by tiles.FRAME (0..3); a thing that flies goes from cell to cell.

Every shape is a rule in the thing's own space, asked for each voxel, so one rule gives all eight ways and no slant has holes:
    s    how far behind its nose (0 at the nose, larger toward the tail)
    lat  to the side as the camera sees it
    dep  toward the camera

What makes an effect read (from the games' own style guides): one clear head with the brightest value at the leading edge, a tail
that thins and cools; its peak in the first quarter of its time and a quick end; few big shapes, no speckle. A bolt is told by the
SHAPE of its head before its colour. What is light glows (is drawn without shade); what is wet or solid does not."""

import numpy as np

import flames
import tiles as T
from air import Air, N

Z = 13  # the height things fly at: a creature's chest
VIEW = np.array([1.0, 1.0, 0.816])  # toward the camera


class Space:
    """The cell's voxels in the thing's own space. back = how many cells behind the head this cell is (-1: before it)."""

    def __init__(self, dx=1, dy=0, back=0, nose=11.0):
        e = np.array([dx, dy, 0.0])
        step = np.linalg.norm(e) * 32
        e /= np.linalg.norm(e)
        l = np.cross(e, VIEW)
        l /= np.linalg.norm(l)
        m = np.cross(l, e)
        m *= np.sign(m @ VIEW)
        g = np.stack(np.meshgrid(np.arange(N), np.arange(N), np.arange(N), indexing="ij"), -1) - np.array(
            [15.5, 15.5, Z]
        )
        # (Rounded: the last digits are not the same on every system, and a voxel on an edge goes by them.)
        self.s, self.lat, self.dep = (np.round(v, 9) for v in (nose - g @ e + back * step, g @ l, g @ m))
        self.z = g[..., 2]
        self.a = Air()

    def paint(self, mask, fam, tone, glow=True, wet=False):
        for x, y, z in np.argwhere(mask):
            self.a.dot(x, y, z, float(tone[x, y, z]) if isinstance(tone, np.ndarray) else tone, fam, wet, glow)

    def burn(self, v):
        for x, y, z in np.argwhere(v > 0):
            self.a.dot(x, y, z, *flames.colour(v[x, y, z])[::-1], glow=True)


def oct_(a, b):
    return np.maximum(abs(a), abs(b)) * 0.62 + (abs(a) + abs(b)) * 0.38  # a cut octagon's radius


def ball(c, s0, lat0, dep0, r):
    return np.sqrt((c.s - s0) ** 2 + (c.lat - lat0) ** 2 + (c.dep - dep0) ** 2) <= r


# ---- things thrown and shot ----


def missile(kind="arrow", dx=1, dy=0, fam=("bone", 3.4)):
    """arrow (fam = its fletching), knife, spear, stone: its own model, point first, a little larger than life so it is seen."""
    c = Space(dx, dy, 0, 14.0)
    s, lat, dep = c.s, abs(c.lat), abs(c.dep)
    if kind == "arrow":
        c.paint((s > 4) & (s < 27) & (oct_(lat, dep) < 1.1), "gold", 2.4 - s * 0.04, False)
        c.paint((s >= 0) & (s < 6) & (lat < 0.4 + s * 0.6) & (dep <= 1.0), "slate", 3.7 - s * 0.12, False)
        c.paint(
            (s > 19)
            & (s < 28)
            & (
                ((lat < (s - 18) * 0.75) & (lat < 3.8) & (dep < 0.7))
                | ((dep < (s - 18) * 0.75) & (dep < 3.8) & (lat < 0.7))
            ),
            fam[0],
            fam[1] - (s - 19) * 0.05,
            False,
        )
    elif kind == "knife":
        c.paint(
            (s >= 0) & (s < 15) & (lat < np.minimum(2.3, 0.4 + s * 0.4)) & (dep <= 1.0),
            "slate",
            3.9 - s * 0.05 - (c.lat < -0.6) * 0.8,
            False,
        )
        c.paint((s >= 15) & (s < 17) & (lat < 3.9) & (dep < 1.5), "gold", 2.6, False)
        c.paint((s >= 17) & (s < 24) & (oct_(lat, dep) < 1.5), "rust", 1.1 + (np.floor(s) % 2) * 0.6, False)
        c.paint((s >= 24) & (s < 26) & (oct_(lat, dep) < 2.1), "gold", 3.0, False)
    elif kind == "spear":
        c.paint((s > 7) & (s < 32) & (oct_(lat, dep) < 1.2), "gold", 2.3 - s * 0.03, False)
        c.paint((s > 9) & (s < 12) & (oct_(lat, dep) < 1.9), "rust", 1.4, False)
        c.paint(
            (s >= 0) & (s < 9) & (lat < np.where(s < 6, 0.4 + s * 0.55, 3.4 - (s - 6) * 0.9)) & (dep < 1.1),
            "slate",
            3.8 - s * 0.1 - (c.lat < -0.6) * 0.7,
            False,
        )
    else:
        c.paint(
            (abs(s - 12) + lat + dep < 6.4) & (np.maximum(np.maximum(abs(s - 12), lat), dep) < 3.6),
            "slate",
            2.3 + (c.dep + c.z) * 0.12,
            False,
        )
    return c.a


# ---- the bolts ----


def _drop(c, length, r, f, off=0.0, sway=1.6, lean=0.0):
    """A flame that flies: a round nose and a tail that thins, waves and breaks off."""
    s = c.s
    u = s / length
    mid = off * (1 - u) + np.sin(s * 0.3 - f * np.pi / 2 + lean) * sway * u * 1.6
    w = np.where(s < 6, r * np.sqrt(np.clip(s, 0, 6) / 6), r * np.clip(1 - (s - 6) / (length - 6), 0, 1) ** 0.8)
    gap = abs(u - 0.62 - f * 0.05) < 0.035
    inside = (s >= 0) & (u < 1) & (oct_(c.lat - mid, c.dep) <= w + 0.2) & ~gap
    return np.where(inside, np.maximum(0.02, 1.15 - u * 0.95 - (abs(c.lat - mid) / (w + 0.6)) ** 1.6 * 0.55), -9)


def _zig(c, f, seed, step, wide, length=96):
    """The bent line of a lightning in this frame, as its offset at every s; it is new each frame. (It bends to the side and,
    half a step later, in depth, so that it is bent from wherever it is seen.)"""
    rng = np.random.RandomState(seed * 31 + f * 7)
    k = np.arange(-1, length // step + 2)
    return k * step, np.array([rng.uniform(0.45, 1) * wide * (1 if i % 2 else -1) for i in k])


def bolt(kind, dx=1, dy=0, back=0):
    c = Space(dx, dy, back)
    s, lat, dep = c.s, c.lat, c.dep
    f = T.FRAME % 4
    R = np.sqrt(lat**2 + dep**2)
    if kind == "firebolt":
        c.burn(_drop(c, 42, 4.4, f))
    elif kind == "flames":  # a jet: tongues that leave one point and spread
        c.burn(
            np.max(
                [
                    _drop(c, 58 - abs(o) * 1.5, r, f, o, 1.2, ln)
                    for o, r, ln in ((0, 4.6, 0), (7, 3.4, 2), (-7, 3.4, 4))
                ],
                axis=0,
            )
        )
    elif kind == "fireball":  # a ball twice as wide as a firebolt, with three tails
        v = np.max(
            [_drop(c, L, r, f, o, 2.4, ln) for o, r, L, ln in ((0, 6.0, 44, 0), (5, 3.6, 34, 2), (-5, 3.6, 38, 4))],
            axis=0,
        )
        b = ball(c, 7.5, 0, 0, 7.6)
        c.burn(np.where(b, 1.12 - (abs(lat) / 8) ** 2 * 0.5 - np.clip(s - 7, 0, 9) * 0.045, v))
    elif kind in ("lightning", "jolt"):
        big = kind == "lightning"
        fam = "dusk" if big else "gold"
        ks, off = _zig(c, f, 3 if big else 8, 8 if big else 6, 6.5 if big else 3.6)
        mid = np.interp(s + 24, ks, off)
        deep = np.interp(s + 24 + (8 if big else 6) / 2, ks, off) * (0.5 if big else 1)
        d = np.hypot((lat - mid) * 0.8, (dep - deep) * 0.8)
        r = 1.25 - s * 0.01 if big else 0.85
        if big:  # a halo behind the white core, never over it: from the eye it is a rim on both sides
            c.paint((d < r + 1.6) & (dep < deep - 0.4), fam, 2.7, True, True)
            for i in range(2, len(ks) - 2, 3):  # forks that die out
                a = s + 24 - ks[i]
                way = np.sign(off[i]) or 1
                c.paint(
                    (a <= 0) & (a > -9) & (np.hypot(lat - off[i] - way * -a * 0.8, dep - deep) < 1.15 + a * 0.06),
                    fam,
                    3.6 + a * 0.1,
                )
        c.paint(d < r, "bone" if big else fam, 4.0)
        if not big:
            c.paint((d < 1.7) & (np.floor(s + f * 3) % 12 < 2), fam, 3.2)
    elif kind == "slowness":  # heavy rings, one behind the other, that open as they go
        for i, s0 in enumerate((4, 13, 21, 28, 34)):
            r = 7.6 - i * 1.4 + (0.6 if (f + i) % 4 == 0 else 0)
            c.paint((abs(R - r) < 0.95) & (abs(s - s0) < (1.3 if i == 0 else 0.8)), "dusk", 3.6 - i * 0.4)
        c.paint(ball(c, 5, 0, 0, 2.6), "dusk", 1.6)
    elif kind == "gaze":  # two rays side by side, from two eyes, and the slit of a pupil where they strike
        apart = np.clip(3.6 - s * 0.05, 1.6, 4)
        thin = np.clip(1.5 - s * 0.018, 0.55, 2)
        c.paint((s >= 4) & (s < 50) & (np.hypot(abs(lat) - apart, dep) < thin), "acid", 3.8 - s * 0.04)
        eye = np.hypot((s - 3) / 3.2, lat / 6.4)
        c.paint((eye < 1) & (abs(dep) < 1.6), "acid", 4.0)
        c.paint((np.hypot((s - 3) / 3.0, lat / 1.5) < 1) & (abs(dep) < 2.0), "moss", 0.0, False)
    elif kind == "negation":  # a white lance with straight edges and four blunt fins: nothing in it flickers
        w = np.where(s < 9, 0.6 + s * 0.45, 4.6 * np.clip(1 - (s - 9) / 40, 0, 1))
        near = np.minimum(abs(lat), abs(dep))
        c.paint((s >= 0) & (s < 42) & (oct_(lat, dep) <= w), "bone", np.where(near <= 1.0, 4.0, 3.1))
        fin = 8.5 - (f % 2) - (s - 12) * 0.35
        c.paint((s > 11) & (s < 22) & (near <= 1.0) & (R < fin), "dusk", 4.0 - (s - 11) * 0.12)
    elif kind == "confusion":  # two strands that wind round nothing
        r = 6.2 * np.clip(1 - s / 52, 0, 1) * np.clip(s / 5, 0, 1)
        th = s * 0.36 - f * np.pi / 2
        for k, (fam, tone) in enumerate((("plum", 3.2), ("teal", 2.9))):
            c.paint(
                (s >= 0)
                & (s < 46)
                & (
                    np.hypot(lat - r * np.cos(th + k * np.pi), dep - r * np.sin(th + k * np.pi))
                    < np.clip(2.0 - s * 0.022, 0.9, 2)
                ),
                fam,
                tone - s * 0.02,
            )
    elif kind == "blink":  # what flies leaves itself behind, smaller and fainter
        for i, s0 in enumerate((6, 20, 31, 39)):
            r = (6.6, 5.2, 3.8, 2.4)[i]
            d = abs(s - s0) * 0.9 + abs(lat) + abs(dep) * 0.9
            c.paint(d < r, "dusk", 4.0 - i * 0.35, True, i > 0 and (i + f) % 4 != 0)
            if i == 0:
                c.paint(d < 2.6, "bone", 4.0)
    elif kind == "beckon":  # a chain with an open claw at its end
        ring = np.hypot(s - 7, lat)
        c.paint((abs(ring - 5.4) < 1.2) & ((s > 6) | (abs(lat) > 2.4)) & (abs(dep) < 1.4), "plum", 3.7 - s * 0.05)
        for i in range(5):
            q, o = (lat, dep) if i % 2 else (dep, lat)
            s0 = 16.5 + i * 7
            e = np.hypot((s - s0) / 4.6, q / 2.7)
            c.paint((abs(e - 0.8) < 0.24) & (abs(o) < 0.9), "plum", 2.9 - i * 0.2 + (0.8 if (i + f) % 4 == 0 else 0))
    elif kind == "repel":  # shields of force, bowed forward
        for i, (s0, r) in enumerate(((0, 9.5), (13, 7.0), (24, 4.8))):
            c.paint(
                (abs(s - s0 - R**2 / 15) < (1.3 if i == 0 else 0.95)) & (R < r + (f % 2) * 0.5),
                "gold" if i == 0 else "rust",
                3.9 - R * 0.06 if i == 0 else 3.4 - i * 0.5,
            )
    elif kind == "banish":  # a hole with a crown of rays, and lines that fall into it
        th = np.arctan2(dep, lat)
        ray = abs(((th / (np.pi / 4) + f * 0.25) % 1) - 0.5) < 0.2
        c.paint(ray & (R > 4) & (R < 9 - (f % 2)) & (abs(s - 7) < 1.2), "plum", 3.6 - R * 0.1)
        c.paint((abs(R - 5.2) < 1.0) & (abs(s - 7) < 1.8), "plum", 3.3)
        c.paint(ball(c, 7, 0, 0, 5.0), "plum", 0.0, False)
        for i, (a, b) in enumerate(((1, 0), (-1, 0), (0, 1), (0, -1))):
            q = (s - 14) / 26
            c.paint(
                (q > 0)
                & (q < 1)
                & (((s + f * 4 + i * 3) % 14) < 8)
                & (np.hypot(lat - a * (2 + q * 5), dep - b * (2 + q * 5)) < 0.95),
                "plum",
                2.8 - q * 1.2,
            )
    elif kind == "polymorph":  # a cluster that cannot settle on a colour
        for i, (s0, l0, d0, r) in enumerate(
            ((5, 0, 1, 4.8), (10, 4, 0, 3.8), (11, -4, 2, 3.6), (18, 1, 0, 3.2), (24, -2, 0, 2.4), (31, 2, 0, 1.7))
        ):
            fam, tone = (("plum", 3.4), ("acid", 2.9), ("rust", 3.1), ("pool", 3.2))[(i + f) % 4]
            c.paint(ball(c, s0, l0, d0, r), fam, tone)
            c.paint(ball(c, s0 - r * 0.25, l0 - r * 0.3, d0 + r * 0.8, r * 0.34), "bone", 3.9)
    elif kind == "venom":  # a wet glob that drips
        w = np.where(s < 6, 5.2 * np.sqrt(np.clip(s, 0, 6) / 6), 5.2 * np.clip(1 - (s - 6) / 16, 0, 1) ** 0.8)
        c.paint((s >= 0) & (oct_(lat, dep) < w), "acid", 2.5 + c.z * 0.13, False)
        c.paint(ball(c, 4.5, -1.6, 4.4, 1.5), "bone", 3.8, False)
        for i in range(4):
            s0 = 18 + i * 7
            fall = (f * 2 + i * 3) % 9
            c.paint(
                ((s - s0) ** 2 + lat**2 * 1.2 + (c.z + 1 + fall) ** 2 * 0.6) < (2.5 - i * 0.35) ** 2,
                "acid",
                2.7 + c.z * 0.05,
                False,
            )
    elif kind == "smoke":  # billows, the gas's own stuff
        for i, (s0, l0, r) in enumerate(((7, 0, 7.4), (16, 3, 6.2), (25, -3, 5.4), (34, 2, 4.2), (41, -1, 3.0))):
            c.paint(ball(c, s0, l0 + (f + i) % 2, 0, r), "slate", 1.0 + i * 0.25 + c.z * 0.05, False, True)
    return c.a


BOLTS = (
    "firebolt",
    "flames",
    "fireball",
    "lightning",
    "jolt",
    "venom",
    "smoke",
    "slowness",
    "gaze",
    "negation",
    "confusion",
    "blink",
    "beckon",
    "repel",
    "banish",
    "polymorph",
)


# ---- where they end ----

LUMPS = (
    (0, 0, 0, 1.0),
    (0.8, -0.3, 0.2, 0.7),
    (-0.7, 0.5, 0.1, 0.75),
    (0.2, 0.8, -0.2, 0.65),
    (-0.3, -0.8, 0.3, 0.7),
    (0.1, 0.1, 0.95, 0.72),
    (0.65, 0.6, 0.6, 0.5),
    (-0.6, -0.3, 0.8, 0.5),
)


def burst(frame=None):
    """A fireball's end: 0 a white flash with spikes, at its height at once; 1 one heap of fire lumps; 2 the lumps part, cool and
    rise; 3 smoke and a few embers."""
    f = (T.FRAME if frame is None else frame) % 4
    c = Space()
    x, y, z = np.meshgrid(*[np.arange(N) - 15.5] * 2, np.arange(N) - 11.0, indexing="ij")
    if f == 0:
        c.burn(np.where(np.sqrt(x * x + y * y + z * z) < 7.5, 1.0, -9))
        star(c, (13, 9, 12, 9, 14, 9, 12, 9), 5.2, ("gold", 3.8), ("gold", 3.2))
        return c.a
    big, far, rise = ((0, 0, 0), (8.6, 7.0, 0), (6.4, 10.0, 3), (5.4, 10.5, 8))[f]
    v = np.full(x.shape, -9.0)
    for i, (lx, ly, lz, r) in enumerate(LUMPS):
        d = np.sqrt((x - lx * far) ** 2 + (y - ly * far) ** 2 + (z - lz * far * 0.8 - rise) ** 2)
        r *= big
        if f == 3:
            c.paint(d < r, "slate", 0.9 + (i % 3) * 0.35 + z * 0.02, False, True)
            continue
        side = abs((x - lx * far) - (y - ly * far)) / (2 * r)
        v = np.where(
            d < r,
            np.maximum(v, (0.93 if f == 1 else 0.6) - side**1.6 * 0.5 - (z - lz * far * 0.8 - rise) / r * 0.22),
            v,
        )
    if f < 3:
        c.burn(np.where(v > -9, np.maximum(v, 0.02), v))
    if f == 3:
        for ex, ey, ez in ((-7, 4, 2), (6, -6, 6), (3, 8, -3), (-3, -7, 9), (9, 3, 1)):
            c.a.dot(16 + ex, 16 + ey, 11 + ez, 3.0, "rust", glow=True)
    return c.a


def star(c, arms, wide, heart, tip, inner=0.0):
    """A flash as a drawn star that faces the camera: spikes of unequal length, broad at the heart and sharp at the end."""
    g = np.stack(np.meshgrid(*[np.arange(N)] * 3, indexing="ij"), -1) - np.array([15.5, 15.5, Z])
    v = VIEW / np.linalg.norm(VIEW)
    r_ = np.array([1, -1, 0]) / 2**0.5
    u_ = np.cross(r_, v)
    u_ *= np.sign(u_[2])
    a, b, d = g @ r_, g @ u_, g @ v
    for i, L in enumerate(arms):
        th = i * 2 * np.pi / len(arms) + 0.2
        q = a * np.cos(th) + b * np.sin(th)
        p = abs(-a * np.sin(th) + b * np.cos(th))
        m = (q >= inner * L) & (q < L) & (p < wide * (1 - q / L) + 0.35) & (abs(d) < 1.3)
        c.paint(m & (q >= L * 0.45), tip[0], tip[1])
        c.paint(m & (q < L * 0.45), *heart)


def blow(kind="hit", frame=None):
    """A blow that lands (hit = orange, hurt = red, with drops): 0 the full star at once, 1 longer and thinner, 2 only its points,
    3 a few sparks. current = short bent sparks over water."""
    f = (T.FRAME if frame is None else frame) % 4
    c = Space()
    if kind == "current":
        rng = np.random.RandomState(f + 1)
        for x, y, dx, dy in ((5, 8, 1, 0), (20, 5, 0, 1), (9, 22, 1, 0), (24, 20, 0, 1)):
            x += rng.randint(-2, 3)
            y += rng.randint(-2, 3)
            side = 0
            for q in range(9):
                if q % 3 == 2:
                    side += rng.choice((-2, 2))
                for w in range(2):
                    c.a.dot(
                        x + dx * q + dy * (side + w),
                        y + dy * q + dx * (side + w),
                        0 if q % 4 else 1,
                        4.0 if 1 < q < 7 else 3.2,
                        "gold",
                        glow=True,
                    )
        return c.a
    hot, cool = (("gold", 4.0), ("rust", 3.3)) if kind == "hit" else (("rust", 3.3), ("rust", 1.9))
    if f == 0:
        star(c, (9, 5, 8, 5, 10, 5, 7, 5), 3.6, hot, cool)
    elif f == 1:
        star(c, (13, 7, 11, 6, 14, 7, 10, 6), 2.6, hot, cool)
    elif f == 2:
        star(c, (15, 8, 12, 7, 15, 8, 12, 7), 2.4, cool, cool, 0.55)
    else:
        for x, z in ((-9, 5), (8, 7), (10, -4), (-6, -7), (0, 11)):
            c.a.dot(15 + x // 2, 16 - x // 2, Z + z, 2.4, "rust", glow=True)
    if kind == "hurt" and f:
        for i, (x, y) in enumerate(((-4, 3), (5, 1), (1, 6), (-2, -5))):
            for k in range(2):
                c.a.dot(
                    16 + x + (x > 0) * f, 16 + y + (y > 0) * f, max(0, Z + 2 - f * f * (1 + i % 2) + k), 1.8, "rust"
                )
    return c.a


def blood(seed=0):
    """A stain, as blood falls: thrown one way, never round. A long pool with a waist, from its far end two or three strings that
    thin out along the grid, and before each a few drops, the smaller the further. The rim is dark (it dries there first), the
    middle a tone lighter, one short wet light on it. Laid with its four turns no two stains of a trail are alike."""
    a = Air()
    rng = np.random.RandomState(seed * 7 + 3)
    q = np.full((N, N), 9.0)
    U = lambda lo, hi: rng.uniform(lo, hi)
    x, y = np.meshgrid(np.arange(N), np.arange(N), indexing="ij")

    def pool(cx, cy, rx, ry):
        q[:] = np.minimum(
            q,
            (np.maximum(abs(x - cx) / rx, abs(y - cy) / ry) * 0.55 + (abs(x - cx) / rx + abs(y - cy) / ry) * 0.45 - 1)
            * min(rx, ry),
        )

    cy = 15 + U(-2, 2)
    pool(9 + U(-1, 1), cy, 5.5, 4.2 + U(-0.5, 0.8))
    pool(15 + U(-1, 1), cy + U(-2, 2), 4.6, 2.8)
    lobes = [cy + d + U(-1, 1) for d in ((-6, 1, 4) if seed % 2 else (-2, 5))]
    for i, ly in enumerate(lobes):
        long = (3, 11, 6)[(i + seed // 2) % 3] + U(-1, 1.5)
        pool(14 + U(0, 2), (ly + cy) / 2, 3.6, 2.6)
        for k in range(int(long)):  # a string: three wide, then two, then one; it moves aside in whole steps
            w = 1.6 if k < long * 0.35 else 1.0 if k < long * 0.7 else 0.55
            pool(16 + k, round(ly + (ly - cy) * 0.09 * k), 1.0, w)
        end, far = 16 + long, ly + (ly - cy) * 0.09 * long
        for k, size in enumerate((1.5, 1.0, 0.55)):
            end += U(1.6, 2.8) + size
            pool(end, far + (ly - cy) * 0.12 * (k + 1) + U(-0.6, 0.6), size + 0.35, size)
    pool(3 + U(-1, 1), cy + U(-5, 5), 1.3, 1.0)
    pool(9 + U(-2, 2), cy + (7.5 if seed % 2 else -7.5), 1.2, 1.0)  # what fell back
    for i, j in np.argwhere(q <= 0):
        a.dot(i, j, 0, 1.15 if q[i, j] > -0.95 else 1.65 if q[i, j] > -2.4 else 1.9, "blood")
    wx, wy = np.unravel_index(np.argmin(q), q.shape)
    for k in range(3):
        a.dot(wx - 1 + k, wy - 1, 0, 3.0, "blood")
    return a


DROPS = 11
SPRAY = 7  # frames of a spray, one a pose (outputs/poses.nox)


def spray(fam="blood", tone=2.1, frame=None, seed=1):
    """What flies off someone who is struck, toward +x, away from the blow: it leaves the body as a few strings, thick at the root,
    which tear into drops, the big ones slow and near, the small ones fast and far; each falls as things fall and is gone where it
    meets the ground. Starts at the cell's near edge: the game lays it half a cell before the one struck."""
    f = T.FRAME if frame is None else frame
    a = Air()
    rng = np.random.RandomState(seed * 13 + 5)
    for i in range(DROPS):
        big = 1 - i / DROPS
        way = (i % 5 - 2) * 0.36 + rng.uniform(-0.15, 0.15)
        speed = (3.0 + 4.2 * (1 - big)) * rng.uniform(0.85, 1.15)
        up = rng.uniform(0.4, 3.6)
        z0 = 10 + rng.uniform(-3, 3)
        at = lambda t: (1.0 + speed * t * (1 - 0.06 * t), 15.5 + way * speed * t * 0.8, z0 + up * t - 0.55 * t * t)
        t1 = f + 0.8
        tail = (0.8, 1.7, 1.3, 0.8, 0.4, 0, 0)[f] * (0.5 + big)
        size = 2 if big > 0.6 and f < 5 else 1
        if at(t1)[2] < 0:
            continue
        if f == SPRAY - 1 and i % 2:
            continue
        for k in range(8):  # the string behind the drop, thinner toward its root as it tears
            x, y, z = map(int, map(round, at(max(0, t1 - tail * k / 7))))
            w = size if k < 3 or f == 0 else 1
            for dx in range(w):
                for dy in range(w):
                    for dz in range(w):
                        a.dot(
                            x + dx, y + dy, z + dz, tone + (0.9 if k == 0 and f < 3 else 0) + dz * 0.3 - f * 0.08, fam
                        ) if z + dz >= 0 else None
    return a


# What flies off someone struck: blood, or what one that has none is made of; and off a flask that breaks, for the game to tint.
SPRAYS = dict(
    blood=("blood", 2.1),
    fireelemental=("rust", 3.4),
    acidmound=("acid", 2.8),
    bloat=("acid", 3.4),
    giddy=("plum", 3.3),
    marsh=("marsh", 2.8),
    spore=("dusk", 2.8),
    smokeshade=("slate", 2.6),
    shade=("dusk", 1.2),
    moth=("bark", 1.9),
    revenant=("hoar", 2.2),
    vampire=("blood", 1.1),
    flask=("bone", 3.0),
)
# What is made to be thrown or shot, as it flies.
MISSILES = dict(
    arrows=("arrow", ("bone", 3.4)),
    firearrows=("arrow", ("rust", 2.8)),
    poisonarrows=("arrow", ("acid", 2.8)),
    slowarrows=("arrow", ("dusk", 3.0)),
    knives=("knife",),
    spears=("spear",),
    javelins=("spear",),
    stones=("stone",),
)
