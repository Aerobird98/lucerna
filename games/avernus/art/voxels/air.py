"""What stands in a cell's air: a fire and the eight gases of the game. Each is an overlay 32 x 32 x 32 that goes over
whatever tile the cell has (it starts at the floor's top, like a creature). Every one moves with tiles.FRAME.

A fire is one body of tongues (flames.py) that glows and lights the tile.

A gas is see-through, by the same means as water (the `wet` voxels), and is a few big clouds, each a heart with lumps
that lean on it (many small puffs are balls in the air, a box is stone). A kind is told by two things, its family and the way it stands and moves:
caustic = acid green billows; acid = a dark green cloud overhead that drips; confusion = plum puffs going round in two
rings; paralysis = still gold crystals on a lattice, a glint passing between them; smoke = a slate column that widens as it rises; spores = pink
motes drifting in a thin haze; methane = a low marsh-coloured sheet creeping over the floor; steam = pale clouds that leave the floor and shrink as they rise.
The volume (1..8) is how many clouds there are and how large, never their colour. A gas reaches the edges of its cell and is cut there,
so the gas of two cells side by side meets and reads as one cloud; nothing ever leaves its cell."""

import math

import numpy as np

import flames
import kit
import tiles as T

N = 32


class Air:
    def __init__(self):
        self.occ = np.zeros((N, N, N), bool)
        self.rgb = np.zeros((N, N, N, 3), np.uint8)
        self.wet = np.zeros((N, N, N), bool)
        self.glow = np.zeros((N, N, N), bool)

    def dot(self, x, y, z, tone, fam, wet=False, glow=False):
        if 0 <= x < N and 0 <= y < N and 0 <= z < N:
            self.occ[x, y, z] = True
            self.rgb[x, y, z] = kit.colour(fam, tone)
            self.wet[x, y, z] = wet
            self.glow[x, y, z] = glow

    def burn(self, heat):
        for (x, y, z), v in heat.items():
            self.dot(x, y, z, *flames.colour(v)[::-1], glow=True)

    def puff(self, x, y, z, r, tone, fam, flat=False):
        """A diamond: paler on top. flat = a sheet two voxels thick."""
        for dx in range(-r, r + 1):
            for dy in range(-r, r + 1):
                for dz in (0, 1) if flat else range(-r, r + 1):
                    if abs(dx) + abs(dy) + (0 if flat else abs(dz)) <= r:
                        self.dot(x + dx, y + dy, z + dz, tone + dz * 0.2, fam, True)

    def cloud(self, x, y, z, r, tone, fam, k=0, breath=0):
        """One cloud: a heart and three smaller lumps that lean on it, all flat below. They swell by turns (breath), so it rolls."""
        for i, (dx, dy, dz, q) in enumerate(
            ((0, 0, 0, 1.0), (0.95, -0.35, -0.25, 0.68), (-0.5, 0.85, -0.3, 0.72), (-0.55, -0.7, -0.1, 0.6))
        ):
            for _ in range(k % 4):
                dx, dy = -dy, dx
            rr = r * q + (0.7 if (breath + i) % 4 == 0 else 0)
            cx, cy, cz = round(x + dx * r), round(y + dy * r), round(z + dz * r)
            for lx in range(-8, 9):
                for ly in range(-8, 9):
                    for lz in range(-2, 7):  # round shoulders, never a point: a point makes a tree of it
                        if flames.around(lx, ly) <= rr * max(0, 1 - (lz / (rr * 0.85)) ** 2) ** 0.5 - 0.01:
                            self.dot(cx + lx, cy + ly, cz + lz, tone + lz * 0.2 - 0.1, fam, True)


# The tongues of a fire: where, how high and thick, when, how far it bends, and how much hotter its tip is.
FIRE = (
    (14, 14, 27, 6.2, 0.0, 2.4, 0),
    (22, 11, 17, 4.2, 0.3, 1.8, 0),
    (10, 21, 14, 3.8, 0.6, 1.6, 0),
    (19, 19, 10, 4.4, 0.15, 1.2, 0.42),
    (25, 16, 6, 2.4, 0.8, 0.8, 0.42),
    (15, 25, 6, 2.4, 0.45, 0.8, 0.42),
)
# Amid others its foot fills the cell, so that they are one.
BLAZE = (
    (15, 15, 28, 7.0, 0.0, 2.4, 0),
    (25, 6, 22, 5.6, 0.3, 1.8, 0),
    (6, 25, 24, 5.6, 0.6, 1.8, 0),
    (5, 9, 17, 5.0, 0.4, 1.6, 0),
    (25, 20, 14, 5.4, 0.15, 1.4, 0.3),
    (19, 28, 10, 4.6, 0.75, 1.2, 0.42),
    (29, 29, 7, 3.4, 0.5, 0.8, 0.42),
)


def fire(seed=0, tongues=FIRE):
    """A cell that burns. One body with one outline: a tall tongue off the middle, a second of two thirds, low licks that
    grow out of the same wide foot, never five like pillars. The foot stays where it is, only the shape changes in place."""
    a = Air()
    f = T.FRAME % 4
    k = seed % 4 / 4
    heat = {}
    for cx, cy, hgt, r, ph, bend, hot in tongues:
        flames.tongue(heat, cx, cy, 0, hgt + (0, 2, 1, -1)[int(f + ph * 4 + k * 4) % 4], r, f, ph + k, bend, True, hot)
    for i, (x, y) in enumerate(((22, 16), (9, 17))):  # two sparks climb and cool
        q = (f + i * 2) % 4
        heat[(x + q % 2, y, 17 + i * 3 + q * 3)] = 0.75 - q * 0.2
    a.burn(heat)
    return a


GASES = {
    "caustic": ("acid", 2.7, "billow"),
    "acid": ("moss", 1.9, "drip"),
    "confusion": ("plum", 2.7, "rings"),
    "paralysis": ("gold", 3.1, "sheets"),
    "smoke": ("slate", 0.9, "column"),
    "spores": ("plum", 3.5, "motes"),
    "methane": ("marsh", 2.5, "low"),
    "steam": ("dusk", 3.8, "wisps"),
}


def gas(kind, volume=8, seed=0):
    fam, tone, form = GASES[kind]
    a = Air()
    f = T.beat(4, seed)  # clouds do not all roll at one tick
    rng = np.random.RandomState(sum(map(ord, kind)) + seed)
    full = min(1.0, volume / 8)
    n = lambda most: max(2, int(round(most * full)))
    bob = lambda i: (0, 1, 0, -1)[(f + i) % 4]
    spots = [
        ((8, 9), (24, 24), (24, 7), (7, 25))[(i + seed) % 4] for i in range(4)
    ]  # where clouds stand: off a square, so cells differ
    if form == "billow":  # few and big: volume tells how many and how large
        for i in range(max(1, round(4 * full))):
            x, y = spots[i]
            a.cloud(
                x + bob(i), y, 5 + (i * 5) % 9, 3.6 + 2.4 * full - i * 0.35, tone + (0, 0.3, -0.2, 0.15)[i], fam, i, f
            )
    elif form == "drip":
        for i in range(max(1, round(4 * full))):
            x, y = spots[i]
            r = 4.0 + 2.4 * full - i * 0.3
            a.cloud(x + bob(i), y, 17 + i % 2, r, tone + (0, 0.25, -0.15, 0.1)[i], fam, i, f)
            for k in range(2):  # drops fall from under it, a tail above each
                zz = 14 - ((T.FRAME + i * 5 + k * 8) % 16)
                for q in range(3):
                    if zz + q >= 0:
                        a.dot(x + 2 - k * 5, y + k * 4 - 2, zz + q, 3.2 - q * 0.5, "acid")
    elif form == "rings":
        for ring, (rad, z, k, way) in enumerate(((12, 6, 8, 1), (6, 14, 5, -1))):
            for i in range(n(k)):
                turn = (i * 16 // n(k) + way * f) % 16  # sixteen places round a square ring: on the grid
                side, step = divmod(turn, 4)
                p = -rad + step * rad // 2
                x, y = ((p, -rad), (rad, p), (-p, rad), (-rad, -p))[side]
                a.puff(16 + x, 16 + y, z, 3 - ring, tone + ring * 0.4, fam)
    elif form == "sheets":  # still: crystals hang on a lattice, large and small by turns, only a glint passes
        for i in range(n(16)):
            k = (i * 7 + seed) % 16
            x, y = (
                4 + k % 4 * 8 + (k // 4) % 2 * 3 - 1,
                4 + k // 4 * 8 + (k % 2) * 3 - 1,
            )  # a square lattice, every second one pushed aside
            a.puff(
                x,
                y,
                (4, 12, 8, 17)[(k + k // 4 * 2) % 4],
                3 if i % 3 == 0 else 2,
                tone - 0.3 + (0.9 if (f + i) % 4 == 0 else 0),
                fam,
            )
    elif form == "column":  # one column: lumps rise, swell and part as they go up
        most = max(3, round(7 * full))
        for i in range(most):
            p = (i + f / 4) % most
            z = p * 24 / most
            far = z * 0.42 * (0.5 + full / 2)
            th = i * 2.4 + seed  # each climbs to where the next one stood
            a.cloud(
                16 + math.cos(th) * far,
                16 + math.sin(th) * far,
                z + 1,
                2.6 + z * 0.15 * (0.5 + full / 2),
                tone + z * 0.055,
                fam,
                i,
                f,
            )
    elif form == "motes":
        for i in range(max(1, round(3 * full))):
            x, y = spots[i]
            a.cloud(x + bob(i), y, 5 + i * 4, 3.0 + 1.6 * full, tone, fam, i, f)
        for i in range(n(22)):  # the spores themselves: solid, each drifts its own way
            x, y, z = rng.randint(1, 31), rng.randint(1, 31), rng.randint(1, 20)
            a.dot(x + bob(i), y + bob(i + 2), (z + f * (1 + i % 2)) % 22, 3.2 - (i % 3) * 0.5, "plum")
    elif form == "low":
        for i in range(n(14)):
            x, y = rng.randint(0, 32), rng.randint(0, 32)
            a.puff(
                (x + f * (1 + i % 2)) % 32, y, i % 3, 3 + i % 3, tone + (i % 3) * 0.3, fam, flat=True
            )  # it creeps along the floor
    elif form == "wisps":  # smoke's opposite: pale clouds leave the floor and shrink away as they rise
        for i in range(max(2, round(9 * full))):
            x, y = ((8, 9), (23, 23), (24, 7), (7, 24), (16, 15))[(i + seed) % 5]
            z = (i * 5 + f * 1.5 + i // 5 * 3) % 20
            a.cloud(x + bob(i), y, z, (4.6 - z * 0.15) * (0.6 + 0.4 * full), tone - 0.6 + z * 0.04, fam, i, f)
    return a
