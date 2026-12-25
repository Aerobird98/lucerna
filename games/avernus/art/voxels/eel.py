# An eel: an olive head with a pale open mouth and a
# dark eye, a red body, orange fins, an olive tail; coiled, the head raised,
# and stretched out as it swims. The body is a path; a frame moves a wave
# along it.
import math

import numpy as np

from kit import colour, h, solid, standing

# its wave in quarters of a turn, how far forward the head, how high
IDLE = standing(((0, 0, 0), (1, 0, 0), (2, 0, 0), (3, 0, 0)))
SWIM = tuple((i * 4 / 6, None, 0) for i in range(6))  # no head raised out of a coil
STRIKE = ((0.7, -3, 3), (1.3, 3, -2), (2, 6, -5), (2.7, 5, -4), (3.3, 1, -1))


def eel(pose, body="rust", ends="moss", fin="rust", spark=None):
    wave, reach, high = pose
    swims = reach is None
    n = 32
    rgb = np.zeros((n, n, n, 3), dtype=np.uint8)
    occ = np.zeros((n, n, n), dtype=bool)

    def put(x, y, z, c):
        x, y, z = int(x), int(y), int(z)
        if 0 <= x < n and 0 <= y < n and 0 <= z < n:
            occ[x, y, z] = True
            rgb[x, y, z] = c

    ph = wave * math.pi / 2
    beat = int(wave * 1.5)

    def at(t):  # the path: a coil on the ground, the last part rising
        if swims:  # or a wave that runs to the tail and grows on its way, the head held into the way it goes
            return (
                2 + 16 * t,
                16 + (1.5 + 7 * (1 - t)) * math.sin(t * 7.5 + ph) * min(1, 3.2 * (1 - t)),
                3 + 6 * max(0, t - 0.6) ** 1.3,
            )
        a = 0.6 + t * 2 * math.pi * 1.55
        r = 12.5 - 6.5 * t + 0.7 * math.sin(a * 3 + ph) * (1 - t)
        up = max(0, t - 0.66) / 0.34
        z = 1.5 + (16 + high) * up**1.3 + (0.6 * math.sin(ph) if t > 0.8 else 0)
        return 16 + r * math.cos(a) + reach * up**1.5, 16 + r * math.sin(a), z

    N = 260
    for i in range(N + 1):
        t = i / N
        x, y, z = at(t)
        w = 0.6 + 1.25 * min(1, t * 5)  # the tail thins to a point
        mix = t + h(int(x), int(y), int(z)) * 0.10  # the colours meet through a scatter of voxels
        for dx in range(-2, 3):
            for dy in range(-2, 3):
                for dz in range(-2, 3):
                    if dx * dx + dy * dy + dz * dz <= w * w + 0.3:
                        q = (int(x + dx), int(y + dy), int(z + dz))
                        belly = dz < 0
                        if mix < 0.12 or mix > 0.86:
                            c = colour(ends, (3.4 if belly else 2.4) + h(*q) * 0.5)
                        elif spark and dz == 0 and (i // 5) % 3 == 0:
                            c = colour(
                                spark, 3.0 + 1.0 * (((i // 15) + beat) % 3 == 0)
                            )  # a row of lights along the flank; one in three is lit
                        else:
                            c = colour(
                                body,
                                ((2.9 if not spark else 1.9) if belly else (2.0 if not spark else 0.9)) + h(*q) * 0.5,
                            )
                        put(*q, c)
        if 0.2 < t < 0.8 and i % 6 < 3:  # the fin along the back
            put(x, y, z + 2, colour(fin, 3.4))
            put(x, y, z + 1, colour(fin, 3.0))
            if spark and ((i // 6) + beat * 2) % 5 == 0:  # a spark jumps off the fin
                put(x, y, z + 3, colour(spark, 4.0))
                put(x, y, z + 4, colour(spark, 3.6))
                put(x + 1, y, z + 4, colour(spark, 4.0))
    # the head: longer than the body is thick, the mouth open towards the camera
    x, y, z = at(1.0)
    x2, y2, _ = at(0.97)
    d = np.array((x - x2, y - y2, 0.0))
    d /= np.linalg.norm(d)
    side = np.array((-d[1], d[0], 0))
    d, side = np.array((1.0, 0, 0)), np.array((0, 1.0, 0))  # the head lies along the grid, so its thin parts hold
    x, y, z = round(x), round(y), round(z)

    def at_head(a, b, c):
        p = np.array((x, y, z)) + d * a + side * b + np.array((0, 0, c))
        return int(round(p[0])), int(round(p[1])), int(round(p[2]))

    z = max(z, 6 if swims else 8)
    for a in range(0, 13):  # a deep-sea head: blunt, tall, the mouth gaping wide
        top = 4 - int(max(0, a - 6) * 0.5)
        half = 2 if a < 9 else 1
        for b in range(-half, half + 1):
            for c in range(-5, top + 1):
                edge = abs(b) == half
                if edge and (c == top or c == -5):
                    continue  # the long edges are cut
                if a == 0 and (edge or c in (top, -5)):
                    continue
                jaw = c <= -4 and a <= 12
                skull = c >= 0 and a <= 11
                back = a < 4
                if not (jaw or skull or back):
                    continue
                if jaw and a > 3 and c == -5 and a > 10:
                    continue
                q = at_head(a, b, c)
                if jaw and c == -4 and a > 3 and not edge:
                    put(*q, colour("rust", 0.4 + 0.5 * (a > 9)))  # the inside of the mouth is dark
                elif jaw or (back and c < 0):
                    put(*q, colour(ends, 3.2 + 0.3 * (c == -5) + h(*q) * 0.3))  # a pale underside
                else:
                    put(*q, colour(ends, 1.5 + 0.3 * (4 - c) * 0.5 + 0.5 * (a > 8) + h(*q) * 0.4))
    for b in (-1, 0, 1):  # the dark of the gullet
        for c in (-3, -2, -1):
            put(*at_head(3, b, c), colour("rust", 0.3))
    for b in (-2, 2):
        for a in (5, 7):
            put(*at_head(a, b, -1), colour("bone", 4.0))  # teeth down from the upper jaw
        for a in (6, 8):
            put(*at_head(a, b, -3), colour("bone", 4.0))  # and up from the lower
        for a, c in ((5, 2), (6, 2), (5, 3), (6, 3)):  # the eye: a dark bead, or a spark on a dark head
            put(*at_head(a, b, c), colour(spark, 4.0) if spark else colour("dusk", 0.2))
    for b in (-1, 1):
        for c in (-1, -2):
            put(*at_head(11, b, c), colour("bone", 4.0))  # two long fangs in front
        for c in (-3, -2):
            put(*at_head(12, b, c), colour("bone", 3.8))
    for a in range(-3, 6):  # the back fin stands up along the skull
        tall = (0, 0, 1, 1, 2, 2, 1, 1, 0)[a + 3]  # a low sail, highest over the eyes
        t0 = 4 if a >= 0 else 2
        for c in range(t0, t0 + tall + 1):
            put(*at_head(a, 0, c), colour(fin, 2.6 + 0.4 * (c - t0)))
    if spark:  # a lure on a stalk, a light before the mouth
        for a, c in ((6, 5), (6, 6), (6, 7), (7, 7), (8, 7), (9, 7), (10, 7), (10, 6)):
            put(*at_head(a, 0, c), colour(ends, 1.0))
        for a, b, c in ((10, 0, 5), (11, 0, 5), (10, 0, 4), (11, 0, 4), (10, 1, 5), (10, -1, 5)):
            put(*at_head(a, b, c), colour(spark, 4.0 if (beat + a + b + c) % 2 else 3.5))
    for b in (-3, 3):  # the breast fins
        for a in (1, 2):
            for c in (-2, -1, 0):
                put(*at_head(a - (c < 0), b, c), colour(fin, 3.0 + 0.2 * c))
    seen, best = set(), []  # a crumb that touches nothing is dropped
    for start in map(tuple, np.argwhere(occ)):
        if start in seen:
            continue
        part, todo = [], [start]
        seen.add(start)
        while todo:
            p = todo.pop()
            part.append(p)
            for d6 in ((1, 0, 0), (-1, 0, 0), (0, 1, 0), (0, -1, 0), (0, 0, 1), (0, 0, -1)):
                q = (p[0] + d6[0], p[1] + d6[1], p[2] + d6[2])
                if min(q) >= 0 and max(q) < n and occ[q] and q not in seen:
                    seen.add(q)
                    todo.append(q)
        if len(part) > len(best):
            best = part
    keep = np.zeros_like(occ)
    keep[tuple(zip(*best))] = True
    occ &= keep
    return solid(occ, rgb)
