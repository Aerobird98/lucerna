"""Who swims in the deep water beside the eels: the piranha, a tall thin fish that is mostly jaw, and a school of small pale fish,
which the caves have made blind. The water stands to WATER in their cell: what is lower is seen through it."""

import math

import numpy as np

from kit import Body, h, trim

WATER = 6
# A piranha pose by pose: how far forward and how high it is, how much its nose is up, how wide its jaw is open, and where its
# tail is: in sixths of a stroke, and how far that goes.
IDLE = (
    (0, 9, 0, 1, 0, 2),
    (0, 9, 0, 1, 1, 2),
    (0, 10, 0, 2, 2, 2),
    (0, 10, 0, 3, 3, 2),
    (0, 9, 0, 2, 4, 2),
    (0, 9, 0, 1, 5, 2),
)
SWIM = tuple((0, 8 + (i % 3 == 1), 0, 0, i, 4) for i in range(6))
BITE = ((-2, 7, 3, 2, 0, 3), (1, 13, 6, 8, 1, 5), (4, 14, 2, 9, 2, 5), (2, 12, -3, 0, 3, 3), (0, 9, 0, 1, 4, 2))
# Its outline from the tail to the snout: how far up and down from its middle, and half how wide.
BACK = -9
UP = (1, 1, 1, 2, 3, 4, 5, 6, 6, 7, 7, 6, 6, 5, 5, 4, 3, 2)
DOWN = (1, 1, 1, 2, 3, 4, 5, 6, 6, 6, 6, 5, 4, 3, 2, 1, 1, 0)
WIDE = (0, 0, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 2, 2, 1)


def piranha(pose):
    forward, high, nose, jaw, stroke, far = pose
    b = Body("blood")

    def put(u, v, w, t, fam, below=False):
        """A voxel by how far it is along the fish, across and up from its middle. The back half swings with the tail."""
        if u > 2:  # the mouth opens both ways
            w += -round(jaw * (u - 2) / 13) if below else round(jaw * (u - 2) / 26)
        late = max(0, -u)
        swing = round(far * late / 13 * math.sin(math.pi * stroke / 3 - late * 0.12))
        for across in (v, v + 1) if late > 5 else (v,):  # (two thick, or a swing would cut it off)
            b.dot(15 + forward + u, 15 + across + swing, high + w + nose * u / 6, t, fam)

    for i, (up, down, half) in enumerate(zip(UP, DOWN, WIDE)):
        u = i + BACK
        for v in range(-half, half + 1):
            for w in range(-down, up + 1):
                if half > 1 and abs(v) == half and (w > up - 2 or w < 2 - down):
                    continue  # the long edges are cut
                mixed = w + h(u, v, w + 40) * 2
                if mixed > 3.4:
                    put(u, v, w, 0.9 + 0.06 * u + 0.18 * (7 - w), "slate")
                elif mixed > 0:
                    put(u, v, w, 2.6 + 0.07 * u + (1.0 if h(u, 3, w) > 0.34 else 0), "slate")
                else:
                    put(u, v, w, 2.4 + 0.06 * u - 0.05 * w, "blood")
    # The lower jaw, longer than the upper, and dark inside, with the teeth of both.
    for u in range(2, 12):
        half = 3 if u < 7 else 2 if u < 10 else 1
        for v in range(-half, half + 1):
            for w in range(-5 + (u > 6) + (u > 9), -1):
                rim = abs(v) == half or u == 11
                if rim or w < -3:
                    put(u, v, w, 2.9, "blood", True)
                elif w == -3 or u < 4:
                    put(u, v, w, 0.2, "blood", True)
        for v in (-half, half):
            if u > 4 and u % 2:
                for w in range(-1, 1 if u in (7, 9) else 0):
                    put(u, v, w, 4, "bone", True)
            elif 4 < u < 9:
                for w in range(-3 if jaw > 3 and u > 5 else -2, -1):
                    put(u, v, w, 4, "bone")
    if jaw > 3:
        for w in range(-5, 0):  # the gullet
            for v in range(-2, 3):
                put(3, v, w, 0.1, "blood")
    for v in (-3, 3):  # a big eye with a dark pupil
        for u in range(3, 6):
            for w in range(1, 4):
                pupil = u > 3 and w > 1
                if (u, w) not in ((3, 1), (5, 1)):
                    put(u, v, w, 0 if pupil else 3.6, "blood" if pupil else "acid")
    for i, tall in enumerate((1, 3, 4, 4, 3, 2, 1)):  # the fin on its back, and the one under its tail
        for w in range(tall):
            put(i - 4, 0, UP[i - 4 - BACK] + 1 + w, 1.3 + 0.45 * w, "blood")
            if w < tall - 2:
                put(i - 7, 0, -DOWN[i - 7 - BACK] - 1 - w, 1.4 + 0.5 * w, "blood")
    for u in range(-13, -8):  # the tail, forked
        for w in range(-5, 6):
            if (-u - 11) * 2 <= abs(w) <= (-u - 7) * 0.95:
                put(u, 0, w, 1.0 + 0.28 * abs(w) + (0.6 if u < -11 else 0), "blood")
    for v in (-4, 4):  # the breast fins
        for u, w in ((0, -2), (-1, -2), (-2, -3), (-1, -3)):
            put(u, v, w, 2.9, "blood")
    return trim(b)


# ---- the school: what it does, and how far on in that it is

ROUND = tuple(("mills", i) for i in range(64))  # they keep side by side, and turn together
DART = tuple(("darts", i) for i in range(6))
DEAD = tuple(("dead", i) for i in range(4))
# Where each is from the middle of the school: along the way it goes, and across.
PLACES = ((8, 1), (2, -8), (1, 9), (-3, 0), (-8, -8), (-9, 7))
# One of them as it is seen from above, voxel by voxel from the nose back: half how wide it is. The last is a fork.
FISH = (0, 1, 1, 1, 1, 0, 0, 1, 2)


def school(pose):
    what, tick = pose
    b = Body("teal", 0.2)
    b.glow = np.zeros_like(b.occ)
    mills = what == "mills"
    way = 2 * math.pi * tick / 64 if mills else 0
    for i, (along, across) in enumerate(PLACES):
        chance = h(i, 7, 31)
        if what == "darts":  # drawn out, the first of them a leap ahead
            along, across = along + (tick + i) % 3 - 1, across * 0.75
        elif mills:
            along, across = along + math.sin(way * 2 + i), across + math.cos(way * 3 + i * 2) * 0.8
        else:  # they drift apart
            along, across = along * (1 + 0.05 * tick), across * (1 + 0.07 * tick)
        turn = way + chance * (0.5 if mills or what == "darts" else 5)
        x = 15.5 + along * math.cos(way) - across * math.sin(way) + 2 * math.sin(way) * mills
        y = 15.5 + along * math.sin(way) + across * math.cos(way) - 2 * math.cos(way) * mills
        for q in range(2 * len(FISH) - 1):  # half a voxel at a time; it swings its tail
            half = FISH[q // 2]
            u = q / (2 * len(FISH) - 2)
            wag = math.sin((tick / 2 + i / 3) * math.pi + u * 2) * u * u * dict(dead=0, darts=2, mills=1.2)[what]
            for side in range(-half, half + 1):
                if u > 0.95 and side == 0:
                    continue
                px = x + (4 - q / 2) * math.cos(turn) - (wag + side) * math.sin(turn)
                py = y + (4 - q / 2) * math.sin(turn) + (wag + side) * math.cos(turn)
                if what == "dead":  # their light is out, and their bellies are pale
                    b.dot(px, py, WATER, 3.9 - 0.3 * u, "bone")
                    continue
                b.dot(px, py, WATER - 1, 3.2 - 0.8 * abs(side) + 0.6 * (u > 0.8))
                if side == 0 and 0.2 < u < 0.7:  # a light along the back, where it breaks the water
                    b.dot(px, py, WATER, 3.6)
                    b.glow[int(round(px)), int(round(py)), WATER] = True
    return b
