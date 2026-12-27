"""The goblin cook of the halls: a goblin in an apron and a kerchief, with a haunch of meat on the basket on its back. What it throws are
knives: there are more in its belt, and one is in its hand only until it lets go.
"""

import numpy as np

import goblin
from kit import h

# The poses of a goblin, and whether there is a knife in its hand.
IDLE = tuple((*pose, False) for pose in goblin.IDLE)
WALK = tuple((*pose, False) for pose in goblin.WALK)
THROW = tuple((*pose, i < 2) for i, pose in enumerate(goblin.HIT))
APRON, KERCHIEF, WICKER = "sand", "rust", "gold"


def cook(pose):
    lift, tilt, drop = pose[:3]
    b = goblin.goblin(pose[:7], "knife" if pose[7] else None)
    b.jitter = 0.3
    lean = lambda z: (max(z, 5) - 5) // 3 + round(tilt * (max(z, 5) - 5) / 7)  # as its trunk does
    for z in range(3, 12):  # the apron, down to the knees, with stains on it
        half = 3 if z < 9 else 2
        for y in range(16 - half, 16 + half):
            stain = z < 10 and h(y // 2, z // 2, 77) > 0.22
            b.dot(18 + lean(z), y, z + lift, *((2.4, "plum") if stain else (2.2 + 0.05 * z - 0.35 * (y in (13, 18)), APRON)))
        for y in (12, 19) if z < 9 else ():
            for x in range(14, 18):
                b.dot(x + lean(z), y, z + lift, 1.8, APRON)
    for y in (13, 15, 17):  # its knives, the points down
        for z in range(6, 11):
            b.dot(19 + lean(z), y, z + lift, *((3.4, "slate") if z < 9 else (0.9, "rust")))
    brow = 17 + lift - drop
    for x in range(14, 22):  # the kerchief, knotted behind
        for y in range(12, 20):
            for z in range(3):
                if (x in (14, 21)) + (y in (12, 19)) + (z == 2) < 2 and (z > 0 or x < 20 or y in (12, 19)):
                    b.dot(x + tilt, y, brow + z, 1.9 + 0.25 * z, KERCHIEF)
    for i, (y, z) in enumerate(((15, 0), (16, 0), (14, -1), (17, -1), (14, -2), (17, -2))):
        b.dot(13 + tilt - (i > 3), y, brow + z, 1.8, KERCHIEF)
    top = 15 + lift
    for z in range(4 + lift, top):  # the basket, wider above
        half = 4 + (z > 7 + lift) + (z > 12 + lift)
        for x in range(4, 12):
            for y in range(16 - half, 16 + half):
                wall = (x in (4, 11)) + (y in (16 - half, 15 + half))
                if wall == 1 or not wall and z < 6 + lift:
                    b.dot(x, y, z, 1.9 + 0.7 * ((x + y + z // 2) % 4 < 2) + 0.7 * (z == top - 1), WICKER)
                elif not wall and z > top - 5:
                    b.dot(x, y, z, 0.8, WICKER)
    # The haunch lies across it, as the item is: a bone with two knobs, flesh that grows thicker, and a clean cut, red in a rim of fat.
    for y, half in enumerate((0, 0, 0, 0, 1, 2, 2, 3, 3, 3, 3, 3, 3), 9):
        for x, z in np.ndindex(2 * half + 1, 2 * half + 1):
            x, z = x - half, z - half
            corner = 2 * half - abs(x) - abs(z) - half // 2
            rim = corner == 0 or max(abs(x), abs(z)) == half
            tone, fam = (3.6, "bone") if not half else (1.5 + 0.08 * z, "rust") if y < 20 else (3.4, "bone") if rim else (3.0, "blood")
            if corner >= 0:
                b.dot(8 + x, y, top + 2 + z, tone, fam)
    for x, z in ((7, 2), (9, 2), (7, 3), (9, 3)):
        b.dot(x, 9, top + z, 3.6, "bone")
    return b
