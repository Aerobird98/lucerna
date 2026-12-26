# What is built into the walls of a crypt: few things, each a big one, in bays two tiles wide, with columns between (forms.nox tells
# which is where). The wall stands back behind a bench (stone.tombs). Under a lintel all is dim, so a chapel is open above, as the
# rooms are. What is deep is cut out of the wall, and so a bay lies in its stead and not over it.
import numpy as np

import stone
import tiles
from kit import colour, whisper
from stone import BACK, FOOT, G, N

TOP = 44  # how high over the floor a bay may rise, higher than its wall
# How far along the wall a place is, how far behind the brink of the bench and how high over the floor; how far from the middle.
u, d, z = np.indices((2 * N, N, TOP))
off = np.abs(u - N + 0.5)


class Bay:
    """What is another than in a bare wall: where something is cut out of it (`told`, and not `occ`), and what is put there."""

    def __init__(self):
        self.told, self.occ, self.glow = np.zeros((3, *u.shape), bool)
        self.rgb = np.zeros((*u.shape, 3), np.uint8)

    def cut(self, where):
        self.told |= where
        self.occ &= ~where

    def put(self, where, tone, fam="tomb", glow=False):
        """Of stone every upper edge lies in the light."""
        dressed = fam in stone.SURFACES
        tone = tone + 0.7 * (dressed & where & ~np.roll(where, -1, 2))
        for p in map(tuple, np.argwhere(where)):
            self.rgb[p] = whisper(fam, tone[p], *p) if dressed else colour(fam, tone[p])
        self.told |= where
        self.occ |= where
        self.glow = np.where(where, glow, self.glow)

    def box(self, us, ds, zs, tone, fam="tomb", glow=False):
        self.put(between(us, ds, zs), tone, fam, glow)

    def column(self, u0, d0, wide, low, high, tone):
        """A round shaft so wide to either side, with a square foot and a square head."""
        for part, reach, first, last in (
            (0.4, wide + 1.6, low, low + 1),
            (0, wide, low + 2, high - 3),
            (0.3, wide + 1.6, high - 2, high),
        ):
            a, b = np.abs(u - u0), np.abs(d - d0)
            light = tone + part + 0.3 * (z - first) / N + 0.35 * np.clip((d0 - d) / 6, -1, 1)
            self.put(((np.maximum(a, b) if part else np.hypot(a, b)) <= reach) & (first <= z) & (z <= last), light)

    def skull(self, u0, d0, z0, wide, look=0):
        """Round above and behind, over a small jaw. It looks out of the wall, or slantwise to a side: then a corner is its nose."""
        a, b, c = u - u0 if look >= 0 else u0 + wide - 1 - u, d - d0, z - z0
        third, jaw = wide // 3, wide // 4
        ends = [np.minimum(t, wide - 1 - t) for t in (a, b)]
        round_ = sum(np.clip(2 - end, 0, 2) for end in ends) + np.clip(c - wide + 3, 0, 2) < 3
        # How far a place is from the middle of the face, along it; and whether it is on it.
        along = np.abs(np.where(b < 1, a - wide + 0.5, b + 0.5) if look else a - (wide - 1) / 2)
        face = (b < 1) | bool(look) & (a == wide - 1)
        whole = (np.minimum(*ends) >= 0) & (c >= 0) & (c < wide)
        whole &= np.where(c < jaw, (along < wide / 2 - 1.5) & (b < wide - 2) & (a > 1), round_)
        self.put(whole, 2.5 + c / wide, "bone")
        eyes = (along >= 1) & (along < 1.2 + third) & (c > jaw) & (c <= jaw + third)
        nose = (along < 1) & (c >= jaw) & (c < jaw + 1 + (wide > 8))
        self.put(whole & face & (eyes | nose), 0.1, "dusk")
        self.put(whole & face & (c < jaw) & (along // 1 % 2 == 1), 1.2, "bone")  # between its teeth

    def candles(self, *those):
        for u0, d0, z0, high in those:
            self.put(between((u0, u0 + 1), (d0, d0 + 1), (z0, z0 + high - 1)), 2.4 + 0.9 * (z - z0) / high, "bone")
            self.box((u0, u0 + 1), (d0, d0 + 1), (z0 + high, z0 + high + 1), 3.2, "rust", True)
            self.box((u0, u0), (d0, d0), (z0 + high + 2, z0 + high + 2), 3.9, "rust", True)


def between(us, ds, zs):
    return (us[0] <= u) & (u <= us[1]) & (ds[0] <= d) & (d <= ds[1]) & (zs[0] <= z) & (z <= zs[1])


def chapel(half, deep=21, corner=11):
    """A bay with a small chapel in it: eight-cornered as the slabs of the floor, dark, and with a pale rim."""
    b, back = Bay(), d - BACK + 1
    plan = lambda more: (
        (back >= 0) & (off < half + more) & (back < deep + more) & (off + back < half + deep - corner + 1.4 * more)
    )
    b.put(plan(3) & (z >= FOOT) & (z < N), np.where(z < N - 2, 1.4 + 0.02 * z - 0.35 * ((z - FOOT) % 9 == 8), 2.5))
    b.cut(plan(0) & (z >= FOOT))
    b.put(plan(0) & (z == FOOT - 1), 0.9)
    return b


def gate():
    """The mouth of a drain, a low and broad arch in two steps, with slim bars before dark water."""
    b = Bay()
    arch = lambda more: np.hypot(off / (20 + more), np.clip(z - 5, 0, None) / (14 + more)) < 1
    for more, first, tone in ((7, 4, 2.7), (3.5, 5, 1.9)):
        ring = arch(more) & (z >= FOOT) & (d < 12)
        b.cut(ring)
        b.put(ring & (d >= first), tone)
    mouth = arch(0) & (z > 0)
    b.cut(mouth & (d < 29))
    b.put(mouth & (d == 29), 0.5)
    ripple = np.sin(u * 0.33 + d * 0.8) + np.sin(u * 0.21 - d * 0.45) > 1.1
    b.put(mouth & (d < 29) & (z == 1), 0.45 + 0.45 * np.clip((d - 8) / 14, 0, 1) + 0.3 * ripple, "pool", True)
    b.put(mouth & (d < 2) & (z < 3), 1.6)
    b.put(mouth & (d == 7) & (z > 1) & (((u + 1) % 5 < 2) | (z == 10)), 0.8, "slate")
    return b


def skulls():
    """A chapel in which the skulls of many are laid in close rows, one over the other, with candles among them."""
    b = chapel(28, corner=10)
    for row in range(4):
        d0, z0 = 1 + 7 * row, FOOT + 4 * row
        b.put((off < 29) & (d >= d0 - 1) & (d < 29) & (z >= z0 - 4) & (z < z0) & (z >= FOOT) & ~b.occ, 1.2)
        for i in range(7 - row % 2 - 2 * (row == 3)):
            u0 = 5 + 8 * i + 4 * (row % 2) + 8 * (row == 3)
            if (row, i) in ((0, 1), (1, 4), (2, 1), (2, 5), (3, 2)):
                b.candles((u0 + 2, d0 + 2, z0, 6 + i % 3))
            else:
                b.skull(u0, d0, z0, 7, (0, 1, 0, -1, 0)[(i * 3 + row) % 5])
    return b


def tomb():
    """The front of a tomb, a small temple with a roof of its own, shut by one stone with a cross on it."""
    b, roof = Bay(), lambda low: (z > 28) & (z < low + 0.55 * (29 - off))
    b.cut(between((4, 59), (0, 9), (FOOT, 28)))
    b.put(between((4, 59), (10, 10), (FOOT, 26)), 1.3)
    b.box((3, 60), (3, 31), (26, 28), 2.1)
    b.put(roof(29) & (d > 1), 1.7 + 0.3 * (off // 2 % 2))
    b.cut(roof(27) & (d < 4))
    b.put(roof(27) & (d == 4), 1.0)
    b.skull(28, 1, 29, 7)
    b.box((17, 46), (5, 9), (FOOT, 24), 2.0)
    b.cut(between((20, 43), (5, 5), (FOOT + 2, 22)))
    b.put(between((20, 43), (6, 6), (FOOT + 2, 22)), 1.2)
    b.put(((off < 2) & (z > 6) & (z < 22) | (off < 7) & (z > 13) & (z < 18)) & (d == 5), 2.4)
    for u0 in (9.5, 53.5):
        b.column(u0, 6, 4.8, FOOT, 25, 1.95)
    return b


def gravestone():
    """A chapel with one great stone, and signs on it."""
    b, slab = chapel(26), lambda half: (off < half) & ((z < N) | (np.hypot(off, z - N) < half))
    b.box((13, 50), (7, 25), (4, 6), 2.3, "grave")
    b.box((18, 45), (9, 22), (7, 10), 2.1, "grave")
    b.put(slab(11) & (d > 11) & (d < 20) & (z > 10), 2.1 + 0.02 * z, "grave")
    b.cut(slab(8.6) & (d == 12) & (z > 12))
    b.put(slab(8.6) & (d == 13) & (z > 12), 1.1, "grave")
    far = np.hypot(off, z - N)
    signs = (np.abs(far - 4.5) < 0.8) | (far < 1.5)
    for k, line in enumerate(("101101101101", "110110110110", "011011011011")):
        signs |= np.isin(u - 26, [i for i, sign in enumerate(line) if sign == "1"]) & (z // 2 == 7 + 2 * k)
    b.put(signs & (d == 13), 2.9, "bone")
    for u0, *at in ((15, 9, 7, 6), (19, 10, 11, 3)):
        b.candles((u0, *at), (62 - u0, *at))
    return b


def column():
    b = Bay()
    b.column(N - 0.5, 6, 4.8, FOOT, N - 1, 1.95)
    return b


BAYS = (gate, skulls, tomb, gravestone)


def laid(build, half):
    """One of the two tiles of a wall toward x, with its half of a bay, which hides no more behind the wall than that does."""

    def f(seed=0):
        t, b = stone.wall(tiles.Tile(seed, G + TOP), tiles.CTX), build()
        turned = lambda a: np.swapaxes(a[N * half : N * half + N], 0, 1)[::-1]
        told = turned(b.told & (z + d < 2 * N - 1))
        for own, new in ((t.occ, b.occ), (t.rgb, b.rgb), (t.glow, b.glow)):
            own[:, :, G:][told] = turned(new)[told]
        return t

    return f
