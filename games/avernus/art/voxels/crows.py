"""The crows of the ruins: three on the ground, which look about and peck, each in its own time, and all in the air as soon as anyone comes.
They sleep with their beaks in the feathers of their backs. Dead, they lie with their wings spread.
"""

import math

import numpy as np

from kit import ROUND, Body, N, slept

FEATHER, BILL = "dusk", "slate"
# Where each stands and which way it looks, and where it flies and how high.
PLACES = ((10, 8, 0, (9, 8, 17)), (24, 12, math.pi / 2, (23, 15, 6)), (12, 23, 0, (9, 24, 9)))
# What each does tick by tick: it looks ahead, to its left or its right, or pecks. The first of them is on its guard.
TICKS = ("rrrrraaallllaaaa", "llaappappaaarrrr", "ppappaaallaaapaa")
BEAT = (1.0, 0.6, -0.1, -0.5, -0.2, 0.5)  # how far the wings are raised as they beat
IDLE = tuple(("stand", i) for i in range(ROUND))
FLY = tuple(("fly", i) for i in range(6))
FALL = tuple(("fall", i) for i in range(4))
ASLEEP = tuple(("sleep", 5 <= i < 9) for i in range(ROUND))


def part(u, v, w, pitch, turn, wing, low):
    """What of a crow is so far ahead of its middle, aside of it and above: a step and a family, or nothing. Its body is raised by `pitch`,
    its head turned by `turn` or low, and its wings are folded or raised by `wing`."""
    rise, run, side = math.sin(pitch), math.cos(pitch), abs(v)
    along, up = u * run + w * rise, w * run - u * rise
    hu, hw = (6.8, -1.7) if low else (5.1 * run + 0.9, 5.1 * rise + 2.4)
    pu, pv, pw = (u - hu) * math.cos(turn) + v * math.sin(turn), v * math.cos(turn) - (u - hu) * math.sin(turn), w - hw
    beak = pu - 1.4
    if 0 < beak < 3.7 and abs(pv) < max(0.6, 0.95 - 0.23 * beak) and abs(pw + (0.75 if low else 0.08) * beak) < max(0.55, 1.1 - 0.25 * beak):
        return 2.6, BILL
    if pu * pu + pv * pv + pw * pw < 4.5:
        return (4.0, "bone") if pu > 0.5 and abs(pv) > 0.9 and 0 <= pw < 1 else (0.2 + 0.17 * pw, FEATHER)
    if wing is None:
        if 1.4 < side < 3.4 and -7.1 < along < 2.9 and -1.8 < up < 2.1:
            return 0.8 + 0.08 * (along + 7.1) - 0.55 * (int(0.7 * along + 5 + side) % 2), FEATHER
    else:
        out, high = side - 1.3, w - 0.8
        span, off = out * math.cos(wing) + high * math.sin(wing), high * math.cos(wing) - out * math.sin(wing)
        fore, back = 2.4 - 0.18 * span, -3.4 + 0.01 * span * span - 0.9 * (int(span) % 2 == 0)
        finger = span > 6.7 and int(u + 40) % 2 == 0 and u < fore - 1.2  # the feathers of its tip stand apart
        if 0 < span < 9.3 and abs(off) < 0.62 and back < u < fore and not finger:
            return 1.6 - 0.09 * span - 0.55 * (int(7 - 0.75 * span + side) % 2), FEATHER
    nu, nw = 3.4 * run, 3.4 * rise
    k = min(1, max(0, ((u - nu) * (hu - nu) + (w - nw) * (hw - nw)) / ((hu - nu) ** 2 + (hw - nw) ** 2)))
    if (u - nu - k * (hu - nu)) ** 2 + (w - nw - k * (hw - nw)) ** 2 + v * v < 2.9:  # the neck
        return 0.3, FEATHER
    if (along / 4.6) ** 2 + (v * v + up * up) / 7 < 1.1:
        return 0.3 + 0.15 * up, FEATHER
    if -10.5 < along < -3.4 and side < 0.9 - 0.12 * along and abs(up - 0.3) < 0.6:  # the tail
        return 0.55, FEATHER
    if wing is None and abs(side - 1.2) < 0.55 and w < 0 and (abs(u - 0.3) < 0.55 or w < -4.4 and 0.3 < u < 2.6):
        return 1.4, BILL
    return None


def crow(b, cx, cy, mid, way, pitch=0.45, turn=0.0, wing=None, low=False):
    """One of them, its middle so high above the ground."""
    c, s = math.cos(way), math.sin(way)
    for x, y, z in np.ndindex(N, N, N):
        dx, dy, w = x - cx, y - cy, z - mid
        if max(abs(dx), abs(dy), abs(w)) < 13:
            got = part(dx * c + dy * s, dy * c - dx * s, w, pitch, turn, wing, low)
            if got:
                b.dot(x, y, z, *got)


def crows(pose):
    what, tick = pose
    b = Body(FEATHER, 0.1)
    for i, (x, y, way, (fx, fy, high)) in enumerate(PLACES):
        if what == "stand":
            does = TICKS[i][tick]
            crow(b, x, y, 5, way, -0.1 if does == "p" else 0.45, {"l": -0.7, "r": 0.7}.get(does, 0), None, does == "p")
        elif what == "fly":
            beat = BEAT[(tick + 2 * i) % 6]
            crow(b, fx, fy, high - round(1.5 * beat), way * 0.2, 0.25, 0, beat)
        elif what == "sleep":
            crow(b, x, y, 3 + tick, way, 0.2, 2.6)
        else:
            down = tick / 3
            x, y, mid = fx + (x - fx) * down, fy + (y - fy) * down, 2 + round((high - 2) * (1 - down) ** 2)
            crow(b, x, y, mid, way + 0.8 * i * down, -0.1, 0.9 * down, (1.0, 1.2, 0.6, -0.2)[tick], tick > 1)
    return slept(b) if what == "sleep" else b
