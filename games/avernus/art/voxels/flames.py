"""Fire's shape and colour, one means for every fire of the game: a burning cell, a torch, a firebolt.

A tongue is a drop, widest a quarter of the way up, that ends in a point. Its middle line is an S that travels upward while the
foot stays where it is; its top pinches off, and the tip rises free and shrinks. Its heart shows as the camera sees a flame:
the heat falls to both sides across the view, not into the depth. Voxels coloured by it glow."""

import math

BANDS = (("gold", 4.0), ("gold", 3.3), ("rust", 3.3), ("rust", 2.6), ("rust", 1.9), ("rust", 1.3))


def colour(v):
    """Heat 1..0 in six clean bands: white gold, gold, orange, red orange, red, dark red. Never a smooth run, never mixed voxels."""
    return BANDS[min(5, max(0, int((1 - v) * 6)))]


def around(dx, dy):
    """The distance that makes a round thing a cut octagon: between a square's and a diamond's."""
    return max(abs(dx), abs(dy)) * 0.62 + (abs(dx) + abs(dy)) * 0.38


def tongue(heat, cx, cy, z0, hgt, r, frame, phase=0.0, bend=2.2, pinches=True, hot=0.0):
    """Adds one tongue to heat, {(x, y, z): how hot}. Where tongues meet the hotter wins, so they are one body. hot = how
    much brighter it stays to its tip: a low lick before a bright heart needs it, or its red tip reads as a hole in the fire."""
    q = int(frame + phase * 4) % 4
    pinch = (None, 0.72, 0.66, None)[q] if pinches and hgt > 12 else None
    lift = (0, 1, 3, 0)[q]
    for z in range(hgt + 4):
        t = z / hgt
        if pinch:
            if pinch - 0.02 < t < pinch + lift / hgt + 0.05:
                continue  # the gap under the freed tip
            if t > pinch:
                t = min(1.0, t - lift / hgt)
        if t >= 1:
            break
        w = r * (0.78 + 0.9 * t if t < 0.25 else max(0.12, 1.0 - ((t - 0.25) / 0.75) ** 0.85))
        if pinch and t > pinch:
            w = min(w, 1.2)
        s = math.sin(2 * math.pi * (t * 0.95 - frame / 4 + phase)) * bend * min(1.0, t * 1.6)
        ox, oy = cx + s * 0.8, cy - s * 0.8  # it sways across the view, where it is seen
        R = int(w + 2)
        for x in range(int(ox) - R, int(ox) + R + 2):
            for y in range(int(oy) - R, int(oy) + R + 2):
                dx, dy = x - ox, y - oy
                if around(dx, dy) > w + 0.3:
                    continue
                side = abs(dx - dy) / (2 * w + 0.8)  # 0 in the middle of the view, 1 at the rim
                v = 1.12 + hot - t * 0.95 - side**1.5 * 0.75
                if v > heat.get((x, y, z0 + z), -9):
                    heat[(x, y, z0 + z)] = v
    return heat
