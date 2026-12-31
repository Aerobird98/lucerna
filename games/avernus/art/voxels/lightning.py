"""A stroke of lightning: one body from where it is let loose to whom it strikes, along any line, made of slices as a jet of flame
is (jet.py). It is straight between its bends, thin, and forks. Each of its forms begins on the line and comes round again after so
many slices, so a stroke of any length is one, and it leaps from form to form."""

import numpy as np

import effects
import jet

LOOP = 12  # slices until a form comes round again
FORMS = 4
TICKS = LOOP * FORMS
LONG = LOOP * 8  # voxels
KINDS = {  # how far it bends, how far apart its bends are, how thick it is, how long its forks are; its core and its halo
    "lightning": (6.5, (7, 15), 1.25, (9, 15), ("bone", 4.0), ("dusk", 2.7)),
    "jolt": (3.8, (4, 9), 0.85, (4, 7), ("gold", 4.0), ("gold", 2.4)),
}


def bends(kind, form):
    """Where along it a form bends, and how far to the side and toward the eye it is there: it begins and ends on the line."""
    wide, (short, far), *_ = KINDS[kind]
    dice = np.random.RandomState(100 * len(kind) + form)
    at = [0.0]
    while at[-1] < LONG - far: at.append(at[-1] + dice.uniform(short, far))
    way = 1 if form % 2 else -1
    side = [0.0] + [way * (-1) ** i * dice.uniform(0.45, 1) * wide for i in range(1, len(at))]
    deep = [0.0] + [dice.uniform(-0.6, 0.6) * wide for _ in at[1:]]
    return np.array(at), np.array(side), np.array(deep)


def stroke(kind, way, tick):
    """A slice of one: of which form, and the how manieth."""
    form, piece = divmod(tick, LOOP)
    _, _, thick, forks, core, halo = KINDS[kind]
    c = effects.Space(*jet.WAYS[way], nose=0)
    x = 0.5 - c.s / np.hypot(*jet.WAYS[way])  # 0 to 1 in the slice
    inside = (x > -0.02) & (x < 1 + jet.LAP)
    along = (piece + x) * 8
    at, side, deep = bends(kind, form)
    lat, dep = (np.interp(along, at, v, period=LONG) for v in (side, deep))
    d = np.hypot(c.lat - lat, c.dep - dep) * 0.8
    dice = np.random.RandomState(7 + form)
    for i in range(1, len(at) - 1):
        # A fork goes straight on where the stroke turns, and dies out.
        if i % 5 in (form % 5, (form + 2) % 5): continue
        long = dice.uniform(*forks)
        a = (along - at[i]) % LONG
        run = at[i] - at[i - 1]
        to = [v[i] + (v[i] - v[i - 1]) / run * a * 0.8 for v in (side, deep)]
        c.paint(inside & (a < long) & (np.hypot(c.lat - to[0], c.dep - to[1]) * 0.8 < thick * (1 - a / long * 0.6)), halo[0], 4.0 - a / long * 1.6)
    c.paint(inside & (d < thick + 1.6) & (c.dep < dep - 0.4), *halo, True, True)
    # (It is as thin as a thread here and there, so that it is no rope.)
    c.paint(inside & (d < thick * (0.86 + 0.26 * np.sin(along * 2 * np.pi * 5 / LONG + form))), *core)
    return c.a
