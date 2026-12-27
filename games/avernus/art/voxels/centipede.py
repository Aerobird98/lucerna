"""The giant centipede of the caves: pale and blind, for it lives in the rock, with feelers and legs longer than it is wide. Its hind part
lies on the ground, or in the rock, and its fore part reaches out from there; a wave runs along its legs. Dead it lies on its back.
"""

import math

import numpy as np

from kit import N, ROUND, Body, slept, standing, trim
from worms import curve, worm

MID = (N - 1) / 2
# How far forward, to its side and up its head is, how far on the wave of its legs is, how far on it is in its winding (-1: it does not go),
# whether its jaws are open, and whether it lies "asleep" or on its "back".
IDLE = standing(((0, 0, 0, 0, -1, 0, None), (0, 1, 1, 1, -1, 0, None), (0, 0, 0, 2, -1, 0, None), (0, -1, 1, 3, -1, 0, None)))
MOVE = tuple((0, 0, 0, 4 * i / 6, i, 0, None) for i in range(6))
STRIKE = (
    (-5, 0, 6, 0, -1, 1, None),
    (-1, 0, 4, 1, -1, 1, None),
    (2, 0, -2, 2, -1, 1, None),
    (1, 0, -1, 3, -1, 0, None),
    (0, 0, 0, 4, -1, 0, None),
)
FALL = ((-5, 0, 6, 0, -1, 1, None), (-1, 2, -6, 1, -1, 1, None), (0, 0, 0, 2, -1, 1, "back"), (0, 0, 0, 2, -1, 1, "back"))
ASLEEP = tuple((0, 0, 5 <= t < 9, 0, -1, 0, "asleep") for t in range(ROUND))
# Half how wide it is, how far apart its plates are, a pair of legs to each, how far those reach and how far its feelers do.
GIRTH, PLATE, REACH, FEEL = 1.9, 3, 7.6, 11


def way(pose):
    """The curve it lies along, from its head on."""
    forward, side, up, _, step, _, lies = pose
    if step >= 0:
        at = lambda i: 3 * math.sin(math.pi * (i * 0.62 + step / 3)) * min(1, 0.35 + i / 4)
        return [(26 - 3.7 * i, MID + at(i), 3) for i in range(7)]
    if lies == "asleep":
        return [(MID + (9.5 - i * 0.36) * math.cos(0.6 + i * 0.55), MID + (9.5 - i * 0.36) * math.sin(0.6 + i * 0.55), 3 + up * (i < 4)) for i in range(12)]
    if lies == "back":
        return [(27, 12.5, 3), (22.5, 11, 3), (18, 13.5, 3), (13.5, 17, 3), (9, 18.5, 3), (4.5, 16, 3)]
    points = [(26.5, MID, 11), (23, MID, 13), (18.5, MID, 12.5), (13.5, MID, 10), (9, MID + 1, 6), (5, MID + 3, 3), (2.5, MID + 6, 3)]
    return [(x + forward * k, y + side * k, z + up * k) for (x, y, z), k in zip(points, (1, 0.8, 0.5, 0.2, 0, 0, 0))]


def centipede(pose):
    _, _, _, wave, _, open_, lies = pose
    b = Body("hoar", 0.16)
    points = way(pose)
    along = curve(points, 14)
    ahead = -np.gradient(along, axis=0)
    ahead /= np.linalg.norm(ahead, axis=1)[:, None]
    far = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(along, axis=0), axis=1))])
    long_ = far[-1]
    held = lambda at: tuple(np.clip(at, 0, N - 1))
    leg = lambda k: (2.7 - 1.1 * k, "clay")

    def across(i):
        side = np.array([ahead[i][1], -ahead[i][0], 0])
        size = np.linalg.norm(side)
        return side / size if size > 0.2 else np.array([0, 1, 0])

    for n, on in enumerate(np.arange(3.5, long_ - 1.5, PLATE)):
        i = int(np.searchsorted(far, on))
        root, to, side = along[i], ahead[i], across(i)
        out = REACH * (0.75 + 0.25 * math.sin(math.pi * min(1, on / long_ * 1.2))) * (0.6 if lies == "asleep" else 1)
        go = 0.7 * n + math.pi * wave / 2
        for s in (-1, 1):
            hip = root + side * s * (GIRTH - 0.6)
            swing = to * 1.7 * math.sin(go + math.pi * (s > 0))
            if lies == "back":  # drawn in over it
                knee, foot = hip + side * s * out * 0.5 + (0, 0, 2.5), hip + side * s * out * 0.25 + swing + (0, 0, 6)
            elif root[2] > 6:  # held out in the air, and down
                knee, foot = hip + side * s * out * 0.55 + swing / 2 + (0.6, 0, 1), hip + side * s * out * 0.9 + swing + (1.8, 0, -2)
            else:
                lift = max(0, math.cos(go + math.pi * (s > 0))) * 2
                knee, foot = hip + side * s * out * 0.55 + swing / 2 + (0, 0, 1.4), hip + side * s * out + swing
                foot[2] = lift
            ends = [held(at) for at in (hip, (hip + knee) / 2, knee, (knee + foot) / 2, foot)]
            for k in range(4):
                b.line(ends[k : k + 2], *leg((k + 0.5) / 4))

    def girth(t):
        wide = GIRTH + 0.5 * (t < 0.06) - 0.4 * (0.06 < t < 0.1) if t < 0.8 else GIRTH * (1 - (t - 0.8) * 2.4)
        return wide, 1.8 if t < 0.85 else 1.45

    def skin(on, w, up, wide, at):
        up *= -1 if lies == "back" else 1
        if on >= 3.2 and on % PLATE < 1:
            return 1.3, "hoar"  # the seam between two plates
        return 2.7 + 0.7 * up + 0.3 * (abs(w) < 0.8 and up > 0.4) + 0.5 * (on < 3.2), "hoar"

    worm(b, points, girth, skin)
    head(b, along[0], ahead[0], across(0), wave, open_)
    trim(b)
    return slept(b) if lies == "asleep" else b


def head(b, at, to, side, wave, open_):
    """Two feelers, which sway against each other, and under them the hooked jaws."""
    at, held = np.array(at), lambda at: tuple(np.clip(at, 0, N - 1))
    for s in (-1, 1):
        turns = 0.9 + 0.2 * math.sin(math.pi * wave / 2 + (s > 0))
        path = [at + (to * math.cos(turns) + side * s * math.sin(turns)) * FEEL * q / 3 + side * s * 1.2 + (0, 0, 1 + 4 * math.sin(q * 0.8)) for q in range(4)]
        b.line([held(p) for p in path], 2.7, "clay")
        wide = 1.4 * open_
        jaw = at + side * s * 2.4 - (0, 0, 1), at + to * 2.2 + side * s * (2.8 + wide) - (0, 0, 1.6), at + to * 3.8 + side * s * (1 + wide) - (0, 0, 2)
        b.line([held(p) for p in jaw[:2]], 2.7, "clay")
        b.line([held(p) for p in jaw[1:]], 2.9, "bone")
