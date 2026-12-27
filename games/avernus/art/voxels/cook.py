"""The goblin cook of the halls: a goblin in an apron and a kerchief, with a basket on its back of all it could grab. What it throws are
knives, so it holds one only until it lets go.
"""

import goblin
from kit import h

# The poses of a goblin, and whether there is a knife in its hand.
IDLE = tuple((*pose, False) for pose in goblin.IDLE)
WALK = tuple((*pose, False) for pose in goblin.WALK)
THROW = tuple((*pose, i < 2) for i, pose in enumerate(goblin.HIT))
APRON, KERCHIEF, WICKER = "sand", "rust", "gold"
# What looks out of the basket: where it is, how high, how thick it is, and its colour.
FOOD = ((6, 14, 0, 2, 2.6, "plum"), (9, 17, 1, 2, 3.2, "bone"), (6, 18, 0, 2, 2.8, "moss"), (9, 13, 0, 1, 2.6, "rust"))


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
    for x, y, z, r, tone, fam in FOOD:
        for dx in range(-r, r + 1):
            for dy in range(-r, r + 1):
                for dz in range(-1, r + 1):
                    if dx * dx + dy * dy + dz * dz <= r * r + 1:
                        b.dot(x + dx, y + dy, top + z + dz, tone + 0.25 * dz, fam)
    for y, z in (*((16, z) for z in range(5)), (15, 4), (17, 4), (15, 5), (17, 5)):  # a bone
        b.dot(5, y, top + z, 3.6, "bone")
    return b
