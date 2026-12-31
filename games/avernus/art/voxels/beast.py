"""What the bigger beasts are made of: a part along a path, a leg, a foot with claws, a membrane between bones, an eye that shines."""

import math

import numpy as np

from kit import Body, colour, h, trim


def tube(b, path, tone, fam=None, power=3.0):
    """A part along a path of (x, y, z, r): r is how thick it is there, one number or three, boxy as the bodies are.
    tone(x, y, z, t, up, side): t along the path, up from -1 to 1 across it, side the same from far to near. It gives a step, or a step
    and a family."""
    three = lambda r: r if isinstance(r, tuple) else (r, r, r)
    best = {}
    many = len(path) - 1
    for i, (p, q) in enumerate(zip(path, path[1:])):
        rp, rq = three(p[3]), three(q[3])
        steps = int(3 * max(abs(u - v) for u, v in zip(p[:3], q[:3]))) + 1
        for k in range(steps + 1):
            f = k / steps
            c = [u + (v - u) * f for u, v in zip(p[:3], q[:3])]
            r = [max(0.5, u + (v - u) * f) for u, v in zip(rp, rq)]
            low = [math.ceil(c[a] - r[a]) for a in range(3)]
            high = [math.floor(c[a] + r[a]) for a in range(3)]
            for at in np.ndindex(*(h - l + 1 for l, h in zip(low, high))):
                x, y, z = (l + d for l, d in zip(low, at))
                d = sum((abs(v - c[a]) / r[a]) ** power for a, v in enumerate((x, y, z)))
                if d <= 1.02 and d < best.get((x, y, z), (9,))[0]:
                    best[x, y, z] = (d, (i + f) / many, (z - c[2]) / r[2], (y - c[1]) / r[1])
    for (x, y, z), (_, t, up, side) in best.items():
        paint(b, x, y, z, tone(x, y, z, t, up, side), fam)


def paint(b, x, y, z, told, fam=None):
    """A voxel of a step, or of a step and a family; None leaves it out."""
    if told is not None:
        b.dot(x, y, z, *(told if isinstance(told, tuple) else (told, fam)))


def leg(b, points, size, tone):
    """A limb through points in space, with a square brush: tone(x, y, z)."""
    for p, q in zip(points, points[1:]):
        steps = int(2 * max(abs(u - v) for u, v in zip(p, q))) + 1
        for i in range(steps + 1):
            x, y, z = (round(u + (v - u) * i / steps) for u, v in zip(p, q))
            for dx, dy, dz in np.ndindex(*size):
                paint(b, x + dx, y + dy, z + dz, tone(x + dx, y + dy, z + dz))


def foot(b, x, ys, z, long, tone, claw=("bone", 3.6), every=2, fam=None):
    """Flat on the ground, claws before it."""
    for y in ys:
        for k in range(long):
            b.dot(x + k, y, z, tone, fam)
            if k < long - 1:
                b.dot(x + k, y, z + 1, tone + 0.25, fam)
    for y in ys[::every]:
        b.put(x + long, y, z, colour(*claw))


def haunch(b, x, y, z):
    """The haunch that lay on the floor (items.meat), smaller, across before whoever eats it, with its bone to the camera: brown below,
    and torn open above, red in a rim of fat."""
    for u, r in enumerate((2.4, 2.8, 3.0, 3.0, 3.0, 2.8, 2.4, 2.0, 1.5, 0.9, 0.9), -5):
        for v in range(-3, 4):
            for w in range(-3, 4):
                if v * v + w * w <= r * r + 0.3:
                    torn = u < 4 and w + 0.5 * h(x + v, y + u, 3) >= 0.4
                    told = (1.5 + 0.1 * w, "gold") if not torn else (3.5, "clay") if w < 2 else (2.3 + 0.2 * w, "blood")
                    b.dot(x + v, y + u, z + 2 + w, *told)
    for u, v, w in ((6, 0, 0), (7, 0, 0), (7, 1, 0), (7, -1, 0), (7, 0, 1), (8, 0, 0)):
        b.dot(x + v, y + u, z + 2 + w, 3.8, "bone")


def meal(*poses):
    """The poses of one that eats, tick by tick: how it stands, and last how far the meat is pulled, (ahead, aside, up)."""
    return tuple(("eats", pose[:-1], pose[-1]) for pose in poses)


def eater(figure):
    """A figure that eats as well (meal): its jaws close over the meat before it."""

    def f(pose):
        if pose[0] != "eats":
            return figure(pose)
        _, stands, (ahead, aside, up) = pose
        b, meat = figure(stands), Body("blood", 0.16)
        haunch(meat, 28 + ahead, 15 + aside, up)
        free = meat.occ & ~b.occ
        b.rgb[free] = meat.rgb[free]
        b.occ |= meat.occ
        return trim(b)

    return f


def inside(x, z, shape):
    """Whether a point is inside of a polygon."""
    within = False
    for (xa, za), (xb, zb) in zip(shape, shape[1:] + shape[:1]):
        if (za > z) != (zb > z) and x < (xb - xa) * (z - za) / (zb - za) + xa:
            within = not within
    return within


def sail(b, shape, lies, skin, bones, bone):
    """A membrane, a voxel thick: `shape` is its outline as (x, z), `lies(x, z)` where it lies along y; `bones` are lines of (x, z)
    points over it. skin(x, z), bone(k, f): a colour each, k the bone and f how far along it."""
    xs, zs = [p[0] for p in shape], [p[1] for p in shape]
    at = {}
    for x in range(int(min(xs)), int(max(xs)) + 1):
        for z in range(int(min(zs)), int(max(zs)) + 1):
            if inside(x + 0.01, z + 0.01, shape):
                at[x, z] = round(lies(x, z))
    for (x, z), y in at.items():
        b.put(x, y, z, skin(x, z))
        for beside in ((x + 1, z), (x, z + 1)):  # joined face to face where it steps aside
            if beside in at:
                for between in range(min(y, at[beside]), max(y, at[beside])):
                    b.put(x, between, z, skin(x, z))
    for k, points in enumerate(bones):
        for i, (p, q) in enumerate(zip(points, points[1:])):
            steps = int(2 * max(abs(p[0] - q[0]), abs(p[1] - q[1]))) + 1
            last = None
            for s in range(steps + 1):
                f = s / steps
                x, z = round(p[0] + (q[0] - p[0]) * f), round(p[1] + (q[1] - p[1]) * f)
                y = round(lies(x, z))
                cells = [(x, y, z)]
                if last and last != (x, y, z):
                    cells += [(last[0], last[1], z), (last[0], y, z)]
                last = (x, y, z)
                for cell in cells:
                    b.put(*cell, bone(k, (i + f) / max(1, len(points) - 1)))


def ember(b, x, y, z, c):
    """A voxel that shines by itself: no shade falls on it."""
    if not hasattr(b, "glow"):
        b.glow = np.zeros(b.occ.shape, bool)
    at = round(x), round(y), round(z)
    b.put(*at, c)
    if min(at) >= 0 and max(at) < len(b.occ):
        b.glow[at] = True
