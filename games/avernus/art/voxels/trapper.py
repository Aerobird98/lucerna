"""The goblin trapper of the halls: a goblin in a badger's pelt, whose striped mask is its hood, with an iron trap on a chain."""
import math

import goblin
from kit import h, trim

IDLE = tuple((*pose[:6], 90 + pose[6], "held") for pose in goblin.IDLE)
WALK = tuple((*pose[:6], 85 + pose[6], "held") for pose in goblin.WALK)
HIT = tuple((*pose, "held") for pose in goblin.HIT)
LAY = (
    (-1, 2, 2, (2, 0), (-2, 0), 4, 70, "held"),
    (-3, 4, 3, (3, 0), (-3, 0), 8, 95, "laid"),
    (-3, 5, 3, (3, 0), (-3, 0), 9, 95, "laid"),
    (-3, 4, 2, (3, 0), (-3, 0), 8, 95, "laid"),
    (-1, 1, 1, (1, 0), (-1, 0), 3, 40, "gone"),
    (0, 0, 0, (0, 0), (0, 0), 0, 20, "gone"),
)
IRON, FUR, MASK, DARK = "slate", "ash", "hoar", "soot"
RING = 5


TEETH = [(u * s, v * t) for u, v in ((5, 0), (4, 3), (2, 5)) for s in (1, -1) for t in ((1, -1) if v else (1,))]


def ring(put, half=RING):
    """The open jaws, told from their middle: two bows of iron with teeth that stand up from them, a bar across, and the plate."""
    for u in range(-half - 1, half + 2):
        for v in range(-half - 1, half + 2):
            far = math.hypot(u, v)
            if half - 0.8 < far <= half + 0.45:
                put(u, v, 0, 1.5, IRON)
            elif far <= 1.6:
                put(u, v, 0, 2.8, "rust")
            elif u == 0 and abs(v) <= half + 1:
                put(u, v, 0, 2.4, IRON)
    for u, v in TEETH:
        put(u, v, 1, 3.0, IRON)
        put(u, v, 2, 3.9, MASK)


def trapper(pose):
    lift, tilt, drop, _, _, lhand, club, trap = pose
    b = goblin.goblin(pose[:7], None)
    b.jitter = 0.3
    lean = lambda z: (max(z, 5) - 5) // 3 + round(tilt * (max(z, 5) - 5) / 7)  # as its trunk does
    # The pelt down its back: dark along the spine and grey beside it, its hem pale and ragged, a stump of a tail.
    for z in range(3, 14):
        wide = 3 if z > 10 else 4
        for y in range(16 - wide, 16 + wide):
            side = abs(y - 15.5)
            hem = z - 3 + 1.4 * h(y, 3, 5) + (0.6 if side > 2 else 0)
            if hem < 0.3:
                continue
            tone, fam = (3.0, MASK) if hem < 1.9 else (0.8 + 0.05 * z, FUR) if side < 2 else (1.5 + 0.07 * z, FUR)
            out = 1 if z < 7 else 0
            for x in range(10 + lean(z) - out, 12 + lean(z) - out):
                b.dot(x, y, max(0, z + lift), tone + 0.5 * h(y, z // 2, 4), fam)
    for k, x in ((0, 9), (1, 9), (2, 9), (2, 8), (3, 8)):
        for y in (15, 16):
            b.dot(x, y, max(0, 5 - k + lift), 1.2 + 0.7 * k, FUR)
    for y in (13, 18):  # its paws are knotted before the neck
        for x in range(12, 19):
            b.dot(x + lean(12), y, 13 + lift, 1.7, FUR)
        for z in (9, 10, 11, 12):
            for x in {18 + lean(z), 18 + lean(z + 1)}:
                b.dot(x, y, z + lift, 0.5 if z == 9 else 1.8, FUR)
    # The badger's mask over crown and brow: three pale stripes and two dark ones that run to its nose, and two round ears.
    top = 18 + lift - drop
    for x in range(14, 22):
        half = 4 if x < 20 else 3 if x < 21 else 2
        for y in range(16 - half, 16 + half):
            side = abs(y - 15.5)
            fam, tone = (DARK, 0.5) if 1 < side < 3 else (MASK, 3.3)
            if x == 21 and side < 1:
                fam, tone = DARK, 0.2
            b.dot(x + tilt, y, top, tone, fam)
            if x < 21 and side < 3:
                b.dot(x + tilt, y, top + 1, tone, fam)
            if side > 3 and x < 19:  # its cheeks hang down over the temples
                b.dot(x + tilt, y, top - 1, 2.9, MASK)
    for z in range(-4, 1):  # behind the head it is fur
        for y in range(12, 20):
            if z > -4 or y % 3:
                b.dot(13 + tilt, y, top + z, 1.0 if 13 < y < 18 else 2.0, FUR)
    for y in (12, 13, 18, 19):
        for x in (15, 16):
            for z in (1, 2):
                b.dot(x + tilt, y, top + z, 0.4 if y in (13, 18) else 3.4, DARK if y in (13, 18) else MASK)
    # The trap hangs from its far hand by a chain; as it kneels both hands set it on the floor.
    a = math.radians(club)
    hx, hz = 17 + 3 * math.sin(a) * 0.6 + 1, 7 + lift + (2 if abs(club) > 45 else 0) + (7 if club < 0 else 0)
    if trap == "held":
        ex, ez = round(hx + 0.5 + 6.5 * math.sin(a)), max(RING, round(hz + 6.5 * math.cos(a)))
        b.line(((hx + 1, 10, hz), (round(hx + 0.5 + 1.5 * math.sin(a)), 9, round(hz + 1.5 * math.cos(a)))), 2.6, IRON)
        ring(lambda u, v, up, tone, fam: b.dot(ex + v, 9 + up, ez + u, tone, fam))
    elif trap == "laid":
        b.limb(((16 + tilt, 9 + lift), (21, 5), (22, 2)), (11, 12), 1.9, fam="moss")
        for y in (11, 12, 19, 20):
            for x in (21, 22, 23):
                b.dot(x, y, 1, 3.2, "moss")
        ring(lambda u, v, up, tone, fam: b.dot(25 + u, 16 + v, up, tone, fam))
    return b
