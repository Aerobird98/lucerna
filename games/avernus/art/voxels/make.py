"""Writes the voxel models of Avernus, voxels/*.vox: one file a model, with its frames and when each shows in it.

  python3 games/avernus/art/voxels/make.py [part of a name]      (all of them take about a minute)

Every model is made by a rule, never by hand, and always the same, so git tells what a change to a rule changed. A tile is 32 by
32 voxels and 44 high with the top of the floor at 12: a ground fills it, and all else that lies on one is written alone.
Everything else is a cell of 32 and stands on 0. How a file tells its frames is in docs/voxel.md."""

import os
import struct
import sys
from multiprocessing import Pool

import numpy as np

import air
import effects
import hero
import items
import signs
import states
import tiles
from breeds import BREEDS, MELTS
from kit import N, colour

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "voxels")
G = tiles.G
ROUND = 16  # ticks after which everything is as it was
SEEDS = (0, 11, 23, 5, 17, 29)
SIDES = ("+x", "-x", "+y", "-y")


class Shape:
    """What is written of one frame: its voxels, their colours, which of them are seen through and which glow."""

    def __init__(self, occ, rgb, wet=None, glow=None):
        some = lambda mask: np.zeros(occ.shape, bool) if mask is None else mask & occ
        self.occ, self.rgb, self.wet, self.glow = occ, rgb, some(wet), some(glow)

    def key(self):
        parts = (self.occ, self.rgb * self.occ[..., None], self.wet, self.glow)
        return b"".join(np.ascontiguousarray(part).tobytes() for part in parts)


def shape(body):
    return Shape(body.occ, body.rgb, getattr(body, "wet", None), getattr(body, "glow", None))


# ---- the file


def skin(s):
    """Only the voxels that can be seen: whoever reads a model takes what is inside as solid, and nothing is seen from below."""
    o = np.pad(s.occ & ~s.wet, 1)
    o[:, :, 0] = True
    i = slice(1, -1)
    hidden = o[:-2, i, i] & o[2:, i, i] & o[i, :-2, i] & o[i, 2:, i] & o[i, i, :-2] & o[i, i, 2:]
    return s.occ & ~hidden


def number(*values):
    return struct.pack("<%di" % len(values), *values)


def chunk(name, body, inner=b""):
    return name + number(len(body), len(inner)) + body + inner


def table(**values):
    text = lambda s: number(len(s)) + s.encode()
    return number(len(values)) + b"".join(text(k) + text(str(v)) for k, v in values.items())


def write(name, frames, starts, order):
    """`frames`: the shapes that differ; `order`: which of them shows from each of the ticks `starts` on."""
    colours = {}
    body = b""
    for s in frames:
        at = np.argwhere(skin(s))
        voxels = np.zeros((len(at), 4), np.uint8)
        voxels[:, :3] = at
        for i, (x, y, z) in enumerate(at):
            paint = (*map(int, s.rgb[x, y, z]), bool(s.wet[x, y, z]), bool(s.glow[x, y, z]))
            voxels[i, 3] = colours.setdefault(paint, len(colours) + 1)
        body += chunk(b"SIZE", number(*s.occ.shape)) + chunk(b"XYZI", number(len(at)) + voxels.tobytes())
    assert len(colours) < 256, (name, len(colours))
    moves = len(order) > 1
    body += chunk(b"nTRN", number(0) + table() + number(1, -1, -1, 1) + table())
    body += chunk(b"nGRP", number(1) + table() + number(1, 2))
    body += chunk(b"nTRN", number(2) + table() + number(3, -1, -1, 1) + table())
    shown = b"".join(number(m) + (table(_f=start) if moves else table()) for start, m in zip(starts, order))
    body += chunk(b"nSHP", number(3) + (table(_loop=1) if moves else table()) + number(len(order)) + shown)
    # What is in the air is a cloud where it is seen through, all else glass.
    cloud = name.startswith("air/") and not any(solid in name for solid in ("blood", "fire", "blaze"))
    palette = np.zeros((256, 4), np.uint8)
    palette[:, 3] = 255
    for (r, g, b, wet, glow), i in colours.items():
        palette[i - 1, :3] = (r, g, b)
        light = {"_emit": 1} if glow else {}
        if wet:
            matter = (
                dict(_type="_media", _media_type="_scatter")
                if cloud
                else dict(_type="_glass", _alpha=0.55, _trans=0.45, **light)
            )
            body += chunk(b"MATL", number(i) + table(**matter))
        elif glow:
            body += chunk(b"MATL", number(i) + table(_type="_emit", **light))
    body += chunk(b"RGBA", palette.tobytes())
    path = os.path.join(OUT, name + ".vox")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as file:
        file.write(b"VOX " + number(200) + chunk(b"MAIN", b"", body))


# ---- what a model is made of


def built(build, seed=0, sides=None, damp=0.0):
    """A tile with something on each of its sides (all of it floor if it is not said), and in the damp or not."""
    tiles.CTX = tiles.Ctx(sides or all_round("floor"), damp)
    return shape(build(seed))


def all_round(what):
    return dict.fromkeys(SIDES, what)


def edge(beside, seed):
    """What gathers along the side of a floor toward x that has something else beside it: laid over the floor."""
    new = built(tiles.TILES["floor"], seed, {**all_round("floor"), "+x": beside}, 0.5)
    old = built(tiles.TILES["floor"], seed, None, 0.5)
    other = ~old.occ | (new.rgb != old.rgb).any(-1) | (new.wet != old.wet) | (new.glow != old.glow)
    return Shape(new.occ & other, new.rgb, new.wet, new.glow)


def lights(seed):
    """What gathers on a floor beside a torch, which is at the side toward x: moss, and small lights in the air."""
    s = edge("wall", 0)
    t = tiles.gleam(tiles.Tile(), seed)
    s.occ, s.rgb[t.occ], s.glow = s.occ | t.occ, t.rgb[t.occ], s.glow | t.glow
    return s


def shore(seed, deep):
    """The shallows along the side of a water toward x: laid over the water, a voxel over its face so that it is seen."""
    build = lambda side: built(lambda s: tiles.water(s, deep), seed, {**all_round("water"), "+x": side}, 0.5)
    new, old = build("floor"), build("water")
    other = (new.rgb != old.rgb).any(-1) | (new.wet != old.wet)
    return Shape(new.occ & other, new.rgb, new.wet, new.glow)


def cut_low(sides):
    """A wall cut low, so that what is behind it shows. The cut has no pattern: its facing is a light rim along the open ground,
    which draws the room's outline, and what it is filled with is dark, a voxel lower. Of a pillar stands the foot and a stump of
    the shaft, high enough to be known for one; its cut is stone, or it would be a well."""
    s = built(tiles.wall, 0, sides)
    alone = "wall" not in sides.values()
    s.occ[:, :, G + (12 if alone else 3) :] = False
    far = {"+x": lambda x, y: N - 1 - x, "-x": lambda x, y: x, "+y": lambda x, y: N - 1 - y, "-y": lambda x, y: y}
    for x, y in np.ndindex(N, N):
        rim = any(sides[side] != "wall" and far[side](x, y) < 4 for side in SIDES)
        if alone:
            if s.occ[x, y, G + 11]:
                d = np.hypot(x - 15.5, y - 15.5)
                s.rgb[x, y, G + 11] = colour("crypt", 2.4 if d > 10.4 else 1.5 if d > 9.4 or d % 4 > 1 else 1.25)
            continue
        if not rim:
            s.occ[x, y, G + 2] = False
        s.rgb[x, y, G + 2 if rim else G + 1] = colour("crypt", 2.3 if rim else 0.5)
    return s


def fall(body, t, wearer=None, melts=False):
    """A figure that dies, in four frames (t). One on legs tips over about its foot, away from the eye, so that its near side
    lies uppermost, and ends on its side: each frame leans it by whole voxels a layer, the last is a clean quarter turn. One
    without legs comes down where it is and spreads. `wearer` is the figure the body lies on, when it is only what that wears."""
    v = np.argwhere((wearer or body).occ)
    lo, hi = v.min(0), v.max(0)
    high = hi[2] - lo[2] + 1
    base = int(round(lo[2] * (0.6, 0.25, 0, 0)[t]))
    mid = (lo + hi) / 2
    foot = N // 2 + high // 2
    put = []
    for x, y, z in np.argwhere(body.occ):
        k = z - lo[2]
        if melts:
            flat, wide = (0.8, 0.55, 0.35, 0.2)[t], (1.05, 1.15, 1.25, 1.35)[t]
            for d in (0, 0.5):
                put.append(
                    (mid[0] + (x + d - mid[0]) * wide, mid[1] + (y + d - mid[1]) * wide, base + k * flat, x, y, z)
                )
        elif t < 2:
            put.append((x, y + (foot - mid[1]) * (0.2, 0.5)[t] - k // (4, 2)[t], base + k, x, y, z))
        else:
            put.append((x, foot - k, y - lo[1] + (k // 3 if t == 2 else 0), x, y, z))
    out = Shape(np.zeros_like(body.occ), np.zeros_like(body.rgb))
    for px, py, pz, *own in put:
        to, own = (int(round(px)), int(round(py)), int(pz)), tuple(own)
        if min(to) >= 0 and max(to) < N:
            out.occ[to] = True
            out.rgb[to] = body.rgb[own]
            out.glow[to] = body.glow[own]
    return out


def lying(s):
    """What flies, on the floor: as low as its thickest part lets it lie, or a voxel lower."""
    down = effects.Z - 2
    for part in (s.occ, s.rgb):
        part[:, :, : N - down] = part[:, :, down:]
    s.occ[:, :, N - down :] = False
    return s


# ---- all there is


def ground(add):
    """The tiles. The game turns a model to where its sides are."""
    for seed, i in tiles.SEEDED.items():
        add("tiles/floor%d" % (i + 1), 1, lambda t, s=seed: built(tiles.floor, s))
    for i, seed in enumerate(SEEDS[:3]):
        for name in ("water", "deep", "sward"):
            add(
                "tiles/%s%d" % (name, i + 1),
                ROUND,
                lambda t, s=seed, n=name: built(tiles.TILES[n], s, all_round("water"), 0.5),
            )
        for name in ("grass", "lowgrass"):
            add("tiles/%s%d" % (name, i + 1), ROUND, lambda t, s=seed, n=name: built(tiles.TILES[n], s))
    for i, seed in enumerate(SEEDS[:2]):
        for deep in (False, True):  # the shallows of a water beside a shore
            add(
                "edges/%s%d" % ("shelf" if deep else "shore", i + 1),
                ROUND,
                lambda t, s=seed, d=deep: shore(s, d),
            )
        for beside in ("wall", "water", "grass", "chasm"):
            add("edges/%s%d" % (beside, i + 1), ROUND, lambda t, s=seed, b=beside: edge(b, s))
        add("edges/torch%d" % (i + 1), tiles.DRIFT, lambda t, i=i: lights(i))
    # Walls by which of their sides look on open ground, bridges by those they lead to, and what goes on where more of it lies
    # beside: how many walls of a kind, and the sides.
    forms = dict(
        none=(1, ""), one=(3, "+x"), two=(2, "+x+y"), across=(2, "+x-x"), three=(2, "+x-x+y"), all=(1, "+x-x+y-y")
    )
    for name, (many, open_) in forms.items():
        beside = lambda more, else_: {side: more if side in open_ else else_ for side in SIDES}
        at = beside("floor", "wall")
        for i, seed in enumerate(SEEDS[:many]):
            add("tiles/wall-%s%d" % (name, i + 1), 1, lambda t, s=seed, at=at: built(tiles.wall, s, at, 0.3))
        if open_:
            add("tiles/dampwall-%s1" % name, 1, lambda t, at=at: built(tiles.wall, 5, at, 0.9))
        add("tiles/lowwall-%s1" % name, 1, lambda t, at=at: cut_low(at))
        add("tiles/bridge-%s1" % name, 1, lambda t, at=beside("floor", "chasm"): built(tiles.TILES["bridge"], 0, at))
        for kind, many in tiles.JOINED.items():
            # (Only the walls behind it stand high enough for a web, and what need lead nowhere has a model of its own.)
            for i in range(many) if (kind != "web" or name in ("one", "two")) and (open_ or kind == "stones") else ():
                add(
                    "tiles/%s-%s%d" % (kind, name, i + 1),
                    tiles.SLOW if kind == "puddle" else ROUND,
                    lambda t, k=kind, s=i, at=beside("more", "floor"): built(tiles.TILES[k], s, at),
                )
    row = {"+x": "wall", "-x": "wall", "+y": "floor", "-y": "floor"}  # what stands in a wall that runs along x
    in_walls = ("torch", "door", "openDoor", "locked", "lowdoor", "lowopenDoor", "lowlocked")
    for name, build in tiles.TILES.items():
        if name in ("floor", "water", "deep", "sward", "grass", "lowgrass", "bridge", "stones"):
            continue  # they are above
        for i in range(tiles.MANY.get(name, 1)):
            number = i + 1 if name in tiles.MANY else ""
            add(
                "tiles/%s%s" % (name, number),
                tiles.SLOW if name in ("puddle", "mist") else ROUND,
                lambda t, b=build, s=i, at=row if name in in_walls else None: built(b, s, at),
            )


def blow(poses):
    """A strike tick by tick: the pose in which it hits, the third, stays for two."""
    return (*poses[:3], *poses[2:])


def figures(add):
    """The creatures, and what the hero has on: laid over it, so it has the hero's poses."""
    for name, (figure, *sets) in BREEDS.items():
        idle = sets[0][0]
        for what, poses in zip(("idle", "move", "strike"), (*sets[:2], blow(sets[2]))):
            every = 1 if what != "idle" else max(1, ROUND // len(poses))  # ticks a pose
            add(
                "creatures/%s-%s" % (name, what),
                len(poses) * every,
                lambda t, f=figure, p=poses, e=every: shape(states.Worn(f(p[t // e]))),
            )
        if len(sets) > 3:  # a school, which neither tips over nor lies down
            add("creatures/%s-fall" % name, 4, lambda t, f=figure, p=sets[3]: shape(f(p[t])))
            add("creatures/%s-asleep" % name, 1, lambda t, f=figure, p=idle: shape(f(p)))
            continue
        if name != "bat-down":
            add(
                "creatures/%s-fall" % name,
                4,
                lambda t, f=figure, p=idle, m=name in MELTS: fall(states.Worn(f(p)), t, None, m),
            )
        if name not in ("hero", "bat-down"):
            add("creatures/%s-asleep" % name, ROUND, lambda t, f=figure, p=idle: shape(states.asleep(f(p))))
    bare = lambda pose: hero.hero(pose, weapon=None)
    add("creatures/hero-shoot", len(hero.SHOT), lambda t: shape(states.Worn(bare(hero.SHOT[t]))))
    for place, keys in (
        ("weapon", hero.WEAPONS),
        ("armour", ("robe", "leather", "scale", "banded")),
        ("ranged", hero.RANGED),
    ):
        for key in keys:
            on = {place: key}
            for what, poses in (
                ("idle", hero.IDLE),
                ("move", hero.WALK),
                ("strike", blow(hero.SLASH)),
                ("shoot", hero.SHOT),
            ):
                if place == "weapon" and what == "shoot":
                    continue  # it is put away then
                every = 4 if what == "idle" else 1
                add(
                    "gear/%s-%s" % (key, what),
                    len(poses) * every,
                    lambda t, on=on, p=poses, e=every: shape(hero.Gear(p[t // e], **on)),
                )
            add("gear/%s-fall" % key, 4, lambda t, on=on: fall(hero.Gear(hero.IDLE[0], **on), t, bare(hero.IDLE[0])))


def things(add):
    """What is carried."""
    for name, build in items.THINGS.items():
        add("items/" + name, ROUND, lambda t, b=build: shape(b()))
    for name, (form, *look) in effects.MISSILES.items():
        add("items/%s-one" % name, 1, lambda t, f=form, l=look: lying(shape(effects.missile(f, 1, 0, *l))))
    for form, names in items.FLASKS.items():
        for name in names.split():
            add(
                "items/potion-" + name,
                ROUND,
                lambda t, f=form, n=name: shape(items.larger(items.flask(f, *items.LIQUID[n]))),
            )
    for i, seal in enumerate(items.SEALS):
        add("items/scroll%d" % (i + 1), 1, lambda t, s=seal: shape(items.scroll(s)))
    for name, made in items.WOODS.items():
        add("items/staff-" + name, ROUND, lambda t, m=made: shape(items.staff(*m)))
    for name, made in items.METALS.items():
        add("items/wand-" + name, ROUND, lambda t, m=made: shape(items.larger(items.wand(*m))))
    for name, made in items.GEMS.items():
        add("items/ring-" + name, 1, lambda t, m=made: shape(items.ring(*m)))


def sights(add):
    """What stands in the air of a cell or passes through it, lies spilled on it, or is worn by whoever is under a condition."""
    for i in range(2):
        add("air/fire%d" % (i + 1), 4, lambda t, i=i: shape(air.fire(i * 7)))
        add("air/blaze%d" % (i + 1), 4, lambda t, i=i: shape(air.fire(i * 7, air.BLAZE)))
    for name in air.GASES:
        for i, volume in enumerate((2, 5, 8)):
            add("air/%s%d" % (name, i + 1), ROUND, lambda t, n=name, v=volume: shape(air.gas(n, v)))
    for i in range(4):
        add("air/blood%d" % (i + 1), 1, lambda t, i=i: shape(effects.blood(i)))
    pods = {made[1]: made[2:] for made in tiles.HERBS.values()}
    for name, look in {**effects.SPRAYS, **pods}.items():
        add("air/spray-" + name, effects.SPRAY, lambda t, l=look: shape(effects.spray(*l)))
    add("air/burst", 8, lambda t: shape(effects.burst((0, 1, 1, 2, 2, 3, 3, 3)[t])))
    add("air/current", 4, lambda t: shape(effects.blow("current", t)))
    for name, build in signs.SIGNS.items():
        add("air/" + name, 6, lambda t, b=build: shape(b()))
    for name in (*signs.HEAD, *signs.FEET):
        add("worn/" + name, ROUND, lambda t, n=name: shape(signs.worn(n)))
    # What flies: along x, and aslant. A bolt has the cell of its head and the one behind it.
    for way, dy in (("straight", 0), ("slant", 1)):
        for name in effects.BOLTS:
            for back, tail in enumerate(("", "-tail")):
                add(
                    "flights/%s-%s%s" % (name, way, tail),
                    4,
                    lambda t, n=name, dy=dy, b=back: shape(effects.bolt(n, 1, dy, b)),
                )
        for name, (form, *look) in effects.MISSILES.items():
            add("flights/%s-%s" % (name, way), 1, lambda t, f=form, dy=dy, l=look: shape(effects.missile(f, 1, dy, *l)))


MODELS = {}
for group in (ground, figures, things, sights):
    group(lambda name, ticks, build: MODELS.setdefault(name, (ticks, build)))


def make(name):
    """Builds a model at every tick of its round, and writes the frames that differ."""
    ticks, build = MODELS[name]
    seen, frames, starts, order = {}, [], [], []
    for t in range(ticks):
        tiles.FRAME = t
        tiles.CTX = tiles.Ctx(all_round("floor"), 0.0)
        s = build(t)
        key = s.key()
        if key not in seen:
            seen[key] = len(frames)
            frames.append(s)
        if not order or order[-1] != seen[key]:
            starts.append(t)
            order.append(seen[key])
    if len(order) > 1 and starts[-1] != ticks - 1:  # The last says how long the round is.
        starts.append(ticks - 1)
        order.append(order[-1])
    write(name, frames, starts, order)


if __name__ == "__main__":
    part = sys.argv[1] if len(sys.argv) > 1 else ""
    names = [name for name in MODELS if part in name]
    with Pool() as pool:
        pool.map(make, names, chunksize=1)
    print(len(names), "models")
