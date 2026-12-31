"""A jet of flame, as a fire-eater blows it: one body from the mouth to its end, along any line.

It is made of slices that the game lays one behind the other along the line (outputs/passing.nox), each a tick of the model. How
one looks follows from how far it is from the mouth, how far from the end, and which quarter of a wave it is: the wave runs outward
by a slice a pose. There are three models, by how the eye sees the line: along the grid, straight toward it and across its view. A
line between two of them is the nearer one, each slice of it a little aside of the last."""

import numpy as np

import effects

WAYS = {"straight": (8, 0), "down": (6, 6), "across": (6, -6)}  # how many voxels it is from a slice to the next
WAVE = 4  # slices a wave is long
OPENS, CLOSES = 8, 8  # slices from the mouth until it is as wide as it gets, and those in which it comes to its end
TICKS = (OPENS + 1 + CLOSES) * WAVE  # those of the opening, one of the middle and those of the end, each in all its quarters
MOUTH = 5 / 8  # slices from the middle of its cell to the mouth of the one who blows
LAP = 0.13  # so much of a slice lies over the next one too, so that no gap shows where one is aside of the other
WIDE = ((MOUTH, 1.6), (4, 6.6), (8, 10.4), (9, 10.6))  # by the slices from the mouth
HOT = ((0, 1.12), (4, 1.02), (8, 0.94), (9, 0.92))
# The rows of tongues along it, that all point outward: where about its middle line (0 up across the view, a quarter of a turn on
# toward the eye), when, how far out they lick, how thick they are, and how many slices before its end they end.
ROWS = ((0.15, 0.0, 1.0, 1.0, 0.4), (0.0, 0.5, 0.85, 0.8, 1.6), (2.95, 0.25, 1.0, 1.0, 0.9), (3.2, 0.75, 0.85, 0.8, 2.2))


def at(table, slices):
    return np.interp(slices, *zip(*table))


def jet(way, tick):
    """A slice of it: which one of its kinds, and in which quarter of the wave."""
    kind, quarter = divmod(tick, WAVE)
    c = effects.Space(*WAYS[way], nose=0)
    x = 0.5 - c.s / np.hypot(*WAYS[way])  # 0 to 1 in the slice
    gone = np.minimum(kind + x, OPENS + 1) if kind <= OPENS else np.full(x.shape, OPENS + 1)
    left = OPENS + CLOSES + 1 - kind - x if kind > OPENS else np.full(x.shape, CLOSES)
    near = np.clip(left / (CLOSES - 1), 0, 1)  # 1 until it begins to close, 0 at its end
    shut = np.sin(near * np.pi / 2) ** 0.85
    turn = 2 * np.pi * (quarter + x) / WAVE
    wide = at(WIDE, gone) * (1 + 0.14 * np.sin(turn + 0.9))
    hot = at(HOT, gone) - 0.62 * (1 - near) ** 1.5
    # The heart: a snake of white gold.
    mid = np.sin(turn) * wide * 0.1 * (1 + near)
    heart = wide * 0.6 * shut
    side = abs(c.lat - mid) / (wide * 0.75 * (0.35 + 0.65 * shut) + 0.6)
    v = np.where((np.hypot(c.lat - mid, c.dep) <= heart + 0.2) & (heart > 0.4), hot - side**1.5 * 0.62, -9)
    for about, when, out, thick, ends in ROWS:
        q = ((quarter + x) / WAVE + when) % 1  # 0 at the root of a tongue, 1 at its tip
        own = np.clip((left - ends) / (CLOSES - 1), 0, 1) ** 0.5
        r = wide * 0.52 * thick * np.minimum(1, np.sqrt(q / 0.16)) * (1 - q) ** 0.75 * (0.25 + 0.75 * own) * (own > 0)
        off = wide * (0.28 + 0.86 * out * q**1.25) * (0.45 + 0.55 * shut)
        bend = about + np.sin(2 * np.pi * (q - 0.2)) * 0.22
        lat, dep = off * np.cos(bend) + mid * (1 - near), off * np.sin(bend)
        tongue = (np.hypot(c.lat - lat, c.dep - dep) <= r + 0.15) & (r > 0.35)
        v = np.maximum(v, np.where(tongue, hot - 0.1 - q * 0.8 - (abs(c.lat - lat) / (r + 0.8)) ** 1.6 * 0.3, -9))
    inside = (x > -0.02) & (x < 1 + LAP) & ((kind > 0) | (x > MOUTH))
    c.burn(np.where(inside & (v > -9), np.maximum(v, 0.02), -9))
    return c.a
