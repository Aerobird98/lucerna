"""What is long and has no limbs, such as a snake: a body about a curve. A voxel is told by the nearest place of the curve: how far on
that is, how far to its side the voxel lies and how far up its back. So what runs along the body stays clean wherever it bends."""

import numpy as np

from kit import N


def curve(points, each=12):
    """A smooth way through the points, told by many."""
    p = np.array([points[0], *points, points[-1]], float)
    t = np.arange(each)[:, None] / each
    parts = [
        0.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t**2 + (3 * b - a - 3 * c + d) * t**3)
        for a, b, c, d in zip(p, p[1:], p[2:], p[3:])
    ]
    return np.concatenate([*parts, p[-1:]])


def worm(b, points, girth, skin):
    """Lays a body about the curve through the points, from its head on. `girth` gives how wide and how high it is to each side, by how
    far on it is (0 to 1), and `skin` the step and the family of a voxel by: how far on it is in voxels, how far to its right, how far up
    (-1 to 1), how wide the body is there, and where it is. Gives how long the body is."""
    way = curve(points)
    ahead = np.gradient(way, axis=0)
    ahead /= np.linalg.norm(ahead, axis=1)[:, None]
    far = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(way, axis=0), axis=1))])
    size = np.array([girth(f / far[-1]) for f in far])
    across = np.stack([-ahead[:, 1], ahead[:, 0], 0 * far], 1)
    flat = np.linalg.norm(across, axis=1)
    across = np.where(flat[:, None] > 0.15, across / np.maximum(flat, 0.15)[:, None], (0.0, 1.0, 0.0))
    up = np.cross(ahead, across)
    # (Where it rises straight up, its back is behind.)
    up[(up[:, 2] < -0.05) | ((abs(up[:, 2]) <= 0.05) & (up[:, 0] > 0))] *= -1
    low, high = np.floor(way.min(0) - size.max()).astype(int), np.ceil(way.max(0) + size.max()).astype(int)
    cells = np.argwhere(np.ones(np.minimum(high + 1, N) - np.maximum(low, 0))) + np.maximum(low, 0)
    d = cells[:, None] - way[None]
    near = np.argmin((d**2).sum(2) / size.mean(1) ** 2, axis=1)
    d = d[np.arange(len(cells)), near]
    on, w, v = ((d * of[near]).sum(1) for of in (ahead, across, up))
    wide, tall = size[near].T
    inside = (abs(on) < 0.9) & (abs(w / wide) ** 2.3 + abs(v / tall) ** 2.3 < 1)
    for i in np.flatnonzero(inside):
        at = tuple(cells[i])
        b.dot(*at, *skin(far[near[i]], w[i], v[i] / tall[i], wide[i], at))
    return far[-1]
