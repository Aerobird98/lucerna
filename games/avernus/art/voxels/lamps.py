# What gives a level its light: the same fire in every style, in what each has for it. It stands in the two niches of a wall
# (tiles.niche), or where that is cut low, or on a rock, alone.

import numpy as np

import flames
import stone
import tiles
from kit import h
from tiles import G, IRON, WOOD, Tile

# Each is drawn at `tick` by `put(u, d, z, tone, family, glows)` and by `fire(u, d, z, height, width, phase)`: along the wall, out of it,
# and up from where it stands.
HIGHER = (0, 1, 0, -1)  # how much higher a flame is at a tick than at rest


def basket(put, fire, tick):
    """The halls': embers in an iron basket, and low flames over them."""
    for u, d in np.ndindex(9, 5):
        if u in (0, 8) or d in (0, 4):
            for z in (2, 3, 4, 5):
                if z in (2, 5) or (u + d) % 2 == 0:
                    put(u - 4, d, z, 1.7 if z == 5 else 1.2, IRON)
            continue
        put(u - 4, d, 2, 1.0, IRON)
        for z in (3, 4, 5):
            if z < 5 or h(u, d, 3) > -0.1:
                put(u - 4, d, z, 2.6 + 0.3 * (z == 5) + h(u, d, z + 7 * (tick // 4)), "rust", True)
    for u, d, z in np.ndindex(2, 2, 2):
        put(6 * u - 3, 4 * d, z, 1.1, IRON)
    for k, (u, high, wide) in enumerate(((-2, 5, 1.3), (1, 8, 1.7), (3, 4, 1.0))):
        fire(u, 2, 5, high + HIGHER[(tick + k) % 4], wide, k * 0.35)


CANDLES = ((-5, 2, 4), (-3, 1, 8), (0, 2, 6), (0, 0, 3), (2, 1, 10), (5, 2, 5))  # where each stands, and how high it is


def candles(put, fire, tick):
    """The crypt's: candles that ran down over one another, and the small lights on them."""
    for u, d in np.ndindex(14, 4):
        if abs(u - 6.5) < 6 - 1.2 * (d == 0) and h(u, d, 5) > -0.35:
            put(u - 6, d, 0, 2.7 + 0.4 * h(u // 2, d, 9), "bone")
    for k, (u, d, high) in enumerate(CANDLES):
        for a, b, z in np.ndindex(2, 2, high):
            put(u + a, d + b, z, 2.6 + 0.8 * z / high, "bone")
        if h(k, 1, 3) > -0.2:
            for z in range(high // 2, high - 1):
                put(u + 1, d - 1, z, 3.1, "bone")  # wax that ran
        tall = (3, 2, 3, 4)[(tick // 2 + k * 3) % 4]
        for z in range(tall):
            put(u + k % 2, d, high + z, 3.4 + 0.4 * (z == 0) - 0.5 * (z == tall - 1), "rust", True)


def beam(put, fire, tick):
    """The ruin's: the end of a beam that lies on a stone, brown at its foot, black where it burned, and burning at the top."""
    for a, b, z in np.ndindex(5, 4, 5):
        if z < 4 or (0 < a < 4 and b < 3):
            put(2 + a, b, z, 1.6 + 0.25 * z, stone.WALLS["ruin"])
    for s in np.linspace(0, 1, 41):
        for a, b, c in np.ndindex(4, 3, 2):
            at = (round(12 * s - 7) + a, round(2.5 - 2.5 * s) + b, round(7 * s) + c)
            if s > 0.62 and h(*at) > 0.2 - 0.5 * (s - 0.62):
                put(*at, 2.4 + 1.5 * h(at[0], at[1], at[2] + 9 * (tick // 4)), "rust", True)
            elif s > 0.5:
                put(*at, 0.9 + 0.4 * c, "stone")
            else:
                put(*at, 1.5 + 0.6 * c - 0.5 * (a in (0, 3)), WOOD)
    for k, (u, d, z, high, wide) in enumerate(((1, 2, 6, 6, 1.3), (4, 1, 8, 11, 2.1), (6, 1, 9, 7, 1.4))):
        fire(u, d, z, high + HIGHER[(tick + k) % 4], wide, k * 0.4)


def torch(put, fire, tick):
    """The cave's: a torch."""
    for u, d, z in np.ndindex(2, 2, 7):
        put(u, 1 + d, z, 1.2, WOOD)
    for u, d in np.ndindex(4, 4):
        put(u - 1, d, 7, 1.6, IRON)
    fire(0.5, 1.5, 8, 11 + HIGHER[tick % 4], 2.3, 0)


LIGHTS = {"halls": basket, "crypt": candles, "cave": torch, "ruin": beam}


def lit(places):
    """The light of a style, at each of `places`: where on a tile something is that is so far along, out and up."""

    def f(seed=0):
        t, heat = Tile(seed), {}
        t.floats = True
        for face, place in enumerate(places):
            tick = tiles.FRAME + face  # (They do not burn as one.)

            def put(u, d, z, tone, fam, glows=False):
                x, y, foot = place(u, d)
                t.put(x, y, G + foot + z, tone, fam, 0.12, glows)

            def fire(u, d, z, high, wide, phase):
                x, y, foot = place(u, d)
                flames.tongue(heat, x, y, foot + z, high, wide, tick, phase, 0.9, False)

            LIGHTS[tiles.CTX.style](put, fire, tick)
        for (x, y, z), v in heat.items():
            t.put(x, y, G + z, flames.colour(v)[1], flames.colour(v)[0], 0, True)
        return t

    return f


IN_NICHES = lit([lambda u, d, k=k: (*stone.PLACE[k](15 + u, 1 + d), 8) for k in ("+y", "+x")])
ALONE = lit([lambda u, d: (15 + u, 17 - d, 6)])
