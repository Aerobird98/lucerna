"""What shows on or over someone for a moment, or as long as it is under a condition, one model for every creature.

What a condition puts on a body (states.py) is taken off the hero again: the rings, the drops, the rays, without the body. The game
puts it on the head or at the feet of whoever has it, and the hue of the condition on its skin. So a new creature needs nothing here
but where its head is (HEADS of outputs/forms.nox: `python3 signs.py` prints it).

    notice   "!" over one that has seen the hero: two cut stones of light, broad above and narrow below
    wave     a ring that runs out from the middle and thins: water that is broken, a trap that goes off, a howl, a bell"""

import numpy as np

import flames
import hero
import states
import tiles as T
from air import Air, N

MIDDLE = 12  # how high the head is in the models of HEAD


def strengthened(w, f):
    """What weakened loses comes back: short bars of red light climb its flanks, one after the other."""
    for i, p in enumerate(w.spots(7, ~np.roll(w.body, 1, 2) | w.skin)):
        q = (f * 3 + i * 5) % 12
        for k in range(4):
            w.add(p[0] + (1 if i % 2 else -1), p[1] + 1, w.low[2] + 2 + q + k, 2.2 + k * 0.5, "rust", glow=True)


def veiled():
    """Blinded, for a head of any size: a flat dark haze lies round it, seen through, in four lumps that turn a little."""
    a = Air()
    f = T.beat(2) % 4
    x, y, z = np.meshgrid(*[np.arange(N) - 15.5] * 2, np.arange(N) - MIDDLE, indexing="ij")
    far = np.maximum(abs(x), abs(y)) * 0.6 + (abs(x) + abs(y)) * 0.4
    for i in range(4):
        th = i * np.pi / 2 + 0.6 + (0, 0.12, 0.24, 0.12)[f]
        d = np.sqrt((x - np.cos(th) * 7) ** 2 + (y - np.sin(th) * 7) ** 2 + (z * 1.5 + i % 2) ** 2)
        for p in np.argwhere((d < 4.4) & (far > 3)):
            a.dot(*p, 0.35 + max(0, z[tuple(p)]) * 0.12, "slate", True)
    for p in np.argwhere((abs(far - 7) < 1.3) & (abs(z) < 1.6)):
        a.dot(*p, 0.2, "slate", True)
    return a


# What is put round the head, at the middle of the cell, and what at the feet or along the body.
HEAD = {
    "confused": states.confused,
    "blinded": None,  # (veiled: it is no part of a body.)
    "telepathic": states.telepathic,
    "frightened": states.frightened,
    "brave": states.brave,
    "gilled": states.gilled,
}
FEET = {
    "slowed": states.slowed,
    "caught": states.caught,
    "hasted": states.hasted,
    "weighted": states.weighted,
    "floating": states.floating,
    "mending": states.mending,
    "poisoned": states.poisoned,
    "radiant": states.radiant,
    "corroded": states.corroded,
    "wet": states.wet,
    "weakened": states.weakened,
    "strengthened": strengthened,
}


def worn(name):
    """What a condition puts on the hero, without the hero."""
    if name == "blinded":
        return veiled()
    b = hero.hero(hero.IDLE[0])
    plain = states.Worn(b)
    w = states.Worn(b)
    (HEAD.get(name) or FEET[name])(w, T.beat(2))
    a = Air()
    new = w.occ & ~w.body
    if name in HEAD:
        by = [int(round(15.5 - plain.head[0])), int(round(15.5 - plain.head[1])), int(round(MIDDLE - plain.head[2]))]
    else:
        by = [
            int(round(15.5 - plain.feet[0])),
            int(round(15.5 - plain.feet[1])),
            -int(w.low[2]) if name != "floating" else 0,
        ]
    for p in np.argwhere(new):
        q = tuple(p + by)
        if min(q) >= 0 and max(q) < N:
            a.occ[q] = True
            a.rgb[q] = w.rgb[tuple(p)]
            a.wet[q] = w.wet[tuple(p)]
            a.glow[q] = w.glow[tuple(p)]
    return a


def notice():
    """A cut stone of light, broad above and pointed below, and under it a small one; it springs up and settles."""
    a = Air()
    up = (0, 3, 2, 1)[min(T.FRAME, 3)]
    for z in range(17):
        r = 2.6 if z > 12 else 2.1 if z > 9 else 1.3 if z > 6 else 1.6 if z < 3 else 0
        for x, y in np.ndindex(N, N):
            dx, dy = abs(x - 15.5), abs(y - 15.5)
            if r and max(dx, dy) < r and dx + dy < r * 1.6:
                a.dot(x, y, z + up, 4.0 if z > 9 else 3.4, "gold", glow=True)
    return a


def wave(fam, tone, high=0):
    """Six frames: a small disc, a ring that grows wider and thinner, at last only pieces of it."""
    f = min(T.FRAME, 5)
    a = Air()
    r = (5, 8.5, 11.5, 13.5, 15, 15.8)[f]
    thick = (6.0, 2.6, 2.2, 1.8, 1.4, 1.1)[f]
    for x in range(N):
        for y in range(N):
            d = flames.around(x - 15.5, y - 15.5)
            if r - thick < d <= r and (f < 4 or (x // 4 + y // 4) % 2):
                for z in range(2 if f < 3 else 1):
                    a.dot(x, y, high + z, tone - f * 0.25 + z * 0.5, fam, glow=True)
    return a


def crown():
    """Water that is broken: a crown of teeth stands up out of it and leans outward, and a drop flies off the tip of each. The ring that
    runs out from there is the water's own."""
    f, a = T.FRAME, Air()
    high = (2, 4, 5, 4, 2, 1, 0, 0, 0)[f]
    for i in range(9):
        th = i * 2 * np.pi / 9 + 0.35
        dot = lambda turn, r, z, tone: a.dot(int(16 + np.cos(turn) * r), int(16 + np.sin(turn) * r), int(z), tone, "pool")
        # Every other tooth or so is a voxel lower, and each is broader at its foot.
        for z in range(high - i * 5 % 3 % 2):
            r = 3.4 + 0.8 * f + z * 0.45
            for k in (-0.45, 0.45) if z < 2 else (0,):
                dot(th + k / r, r, z, 2.6 + z * 0.3)
        t = f - 2  # ticks since the drops flew off
        z = 6 + (2.4 - i * 7 % 4 * 0.35) * t - 0.62 * t * t
        if t >= 0 and z >= 0:
            dot(th, 6 + (0.9 + i * 5 % 3 * 0.2) * t, z, 3.7)
    return a


SIGNS = dict(  # how many ticks each has, and how it is made
    notice=(6, notice),
    splash=(9, crown),
    trap=(6, lambda: wave("rust", 3.4)),
    howl=(6, lambda: wave("dusk", 3.8, 14)),
    alarm=(6, lambda: wave("gold", 3.6, 14)),
)


if (
    __name__ == "__main__"
):  # HEADS of outputs/forms.nox: how far before its cell's middle a head is, how high, and at its highest.
    from breeds import BREEDS

    for name, (figure, idle, *_) in BREEDS.items():
        w = states.Worn(figure(idle[0]))
        print(name, [int(round(w.head[0] - 15.5)), int(round(w.head[2])), int(w.high[2])])
