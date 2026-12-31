"""A death's-head moth, whose wings are as wide as its cell: broad ones, spread flat, for they are what tells a moth from above. A pale
band and a dark hem run on over both pairs, and the hind pair is yellow at its root and has a spot like an eye. On its furry back is the
pale skull, and before its head two thin bowed feelers."""

import math

from beast import inside
from kit import ROUND, Body, h, slept, trim

DARK, WING, YELLOW, BAND, PALE = "soot", "bark", "gold", "umber", "slab"
# The outline of a wing of each pair from above, as (ahead, out from the body), from its root round by its tip.
FORE = [(3, 0), (4.6, 4), (7.4, 9), (9, 13), (8.8, 15.4), (6, 15.2), (2.6, 14), (-0.4, 12.6), (-1.4, 6), (-1.6, 0)]
HIND = [(-0.8, 0), (-1.6, 6), (-2, 11), (-4.4, 12.8), (-8, 12.2), (-11, 9.4), (-12.4, 6), (-11, 3.6), (-7, 2), (-4, 0)]
SKULL = (" ### ", "#####", "#o#o#", "#####", " #o# ", " ### ")  # from its head on
# Along the body, how far it is to both sides of its middle: the tail end from its tip on, and the back.
TAIL, BACK = (0.6, 0.9, 1.2, 1.6, 1.9, 2.1, 2.2, 2.2, 2.2), (2.4, 2.7, 3.0, 3.0, 3.0, 3.0, 2.8, 2.4)
FEELER = ((7, 1, 3, 1.2), (8, 1, 3, 1.4), (8, 1, 4, 1.6), (9, 1, 4, 1.8), (9, 2, 4, 1.9), (10, 2, 4, 2.0), (10, 2, 5, 2.1))
FEELER += ((11, 2, 5, 2.2), (11, 3, 5, 2.4), (12, 3, 5, 2.6), (12, 4, 5, 3.0), (12, 5, 5, 3.4))


def rim(u, v, line):
    """How far a place is from a line of points."""
    best = 99
    for (a, c), (d, e) in zip(line, line[1:]):
        px, py = d - a, e - c
        t = max(0, min(1, ((u - a) * px + (v - c) * py) / (px * px + py * py)))
        best = min(best, math.hypot(u - a - t * px, v - c - t * py))
    return best


def fore(u, v):
    end = rim(u, v, FORE[4:8])
    if end < 1.1:
        return 0.8, WING  # the hem
    if 2.2 < end < 3.6:
        return 3.0, BAND
    if rim(u, v, FORE[:5]) < 1:
        return 1.1, WING
    if math.hypot(u - 3.4, v - 7) < 1.1:
        return 3.6, YELLOW
    return 1.2 if end < 5.2 else 1.9 - 0.02 * v, WING


def hind(u, v):
    end, spot = rim(u, v, HIND[2:8]), math.hypot(u + 6, v - 6.6)
    if end < 1.1:
        return 0.8, WING
    if spot < 2.1:
        return (3.8, YELLOW) if spot < 0.8 else (0.3, WING)
    if 2.0 < end < 3.2:
        return 3.0, BAND
    return (2.5, YELLOW) if v < 5 else (1.7, WING)


def wing(put, side, tone, shape, low, raised, bend, turn):
    """One wing, a voxel thick, from its root out: raised so far, in radians, and its end by `bend` more."""
    for u in range(-13, 13):
        y, z, last = 0.0, float(low), None
        for i in range(16 * 4):
            out = i / 4
            lift = raised + bend * out / 15
            if i:
                y, z = y + math.cos(lift) / 4, z + math.sin(lift) / 4
            ahead, aside = u * math.cos(turn) - out * math.sin(turn), out * math.cos(turn) + u * math.sin(turn)
            at = math.floor(y + 0.5), math.floor(z + 0.5)
            if aside < 0 or at == last or not inside(ahead + 0.01, aside + 0.01, shape):
                continue
            told = tone(ahead, aside)
            if last and last[1] != at[1]:  # joined face to face
                for between in range(min(at[1], last[1]), max(at[1], last[1]) + 1):
                    put(u, side * last[0], between, *told)
            put(u, side * at[0], at[1], *told)
            last = at


def trunk(put):
    for first, halves, flat, power in ((-10, TAIL, 0.85, 2.6), (-3, BACK, 0.95, 2.8)):
        for u, half in enumerate(halves, first):
            for v in range(-3, 4):
                for w in range(-2, 5):
                    if (abs(v) / half) ** power + (abs(w - 1) / (half * flat)) ** power > 1.02:
                        continue
                    if halves is TAIL:  # yellow, with dark bands
                        put(u, v, w, *((0.5, DARK) if u % 2 else (3.0 - 0.3 * (abs(v) > 1), YELLOW)))
                    else:  # all fur, with a paler collar
                        put(u, v, w, *((2.5 + 0.5 * h(u, v, w), WING) if u >= 3 else (0.8 + 0.125 * w * (abs(v) > 1), DARK)))
    for i, row in enumerate(SKULL):
        for j, what in enumerate(row):
            if what != " ":
                put(2 - i, j - 2, 4, *((3.7 - 0.12 * i, PALE) if what == "#" else (0.0, DARK)))
    for u, half, high in ((5, 2, 3), (6, 2, 3), (7, 1, 2)):  # a small round head, a great eye on each side
        for v in range(-half, half + 1):
            for w in range(high + 1):
                if abs(v) < 2 or w not in (0, 3):
                    put(u, v, w, *((0.1, DARK) if abs(v) == 2 else (1.6 + 0.3 * w, BAND)))
    for side in (1, -1):
        put(6, side * 2, 2, 3.7, "rust")
        put(7, side, 2, 0.4, DARK)
        for u, v, w, tone in FEELER:
            put(u, side * v, w, tone, BAND)


def moth(pose):
    """How high it is and how far ahead, how far its wings are raised and how much further their ends are (below 0 they hang), how far
    the fore pair is drawn ahead, and how far its tail hangs."""
    if pose[0] == "asleep":
        return slept(moth(pose[1:]))
    z, x, raised, bend, sweep, tilt = pose
    b = Body(WING, 0.1)
    put = lambda u, v, w, tone, fam: b.dot(14 + x + u, 16 + v, z + w - round(tilt * max(0, -u) / 8), tone, fam)
    for side in (1, -1):
        wing(put, side, hind, HIND, 1, raised - 0.1, bend, sweep * 0.4)
    for side in (1, -1):
        wing(put, side, fore, FORE, 2, raised, bend, sweep)
    trunk(put)
    return trim(b)


# A beat of its wings, and how much higher it is for it.
BEAT = ((0.15, -0.35, 0.05, 0), (0.95, -0.4, -0.05, -1), (1.3, -0.1, -0.05, -1), (0.4, 0.2, 0.05, 0), (-0.35, 0.15, 0.1, 2))
RISES = (0, 0, 1, 1, 1, 2, 2, 1, 1, 0, 0, 0, -1, -1, 0, 0)  # how it flutters about its place in a round, up and down
DRIFTS = (0, 0, 1, 1, 2, 2, 2, 1, 1, 0, 0, -1, -1, -1, 0, 0)  # and to and fro


def beat(i, z, x=0):
    raised, bend, sweep, up = BEAT[i]
    return z + up, x, raised, bend, sweep, 1


FLY = [beat((0, 1, 2, 4)[t % 4], 8 + RISES[t], DRIFTS[t]) for t in range(ROUND)]
MOVE = [beat(i, 9) for i in (0, 1, 2, 3, 4, 4)]
BITE = ((13, -2, 0.9, -0.2, -0.1, 2), (9, 2, 1.3, -0.2, -0.1, 0), (6, 4, 0.0, -0.2, 0.2, 0), (9, 0, 0.5, -0.2, 0, 1))
FALL = ((7, 0, 0.9, -0.2, 0, 1), (5, 0, 1.2, 0.2, 0, 1), (3, 0, 0.6, -0.2, 0.1, 0), (2, 0, 0.0, -0.05, 0.2, 0))
# On the ground its wings lie open, and quiver when it is awake.
ASLEEP = [("asleep", 2, 0, 0.0 if t < 9 else 0.07, -0.05, -0.12, 0) for t in range(ROUND)]
GROUND = [(2, 0, (0.0, 0.25, 0.1, 0.3)[t // 2 % 4], -0.05, -0.05, 0) for t in range(ROUND)]
CRAWL = [(2, x, raised, -0.05, -0.05, 0) for x, raised in ((0, 0.1), (1, 0.5), (1, 0.2), (0, 0.1), (1, 0.5), (1, 0.2))]
SNAP = ((2, -1, 0.7, -0.1, -0.1, 0), (3, 1, 0.9, -0.1, -0.1, 0), (2, 4, 0.2, -0.1, 0.1, 0), (2, 1, 0.2, -0.1, 0, 0))
