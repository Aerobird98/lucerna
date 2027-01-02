"""Writes the voxel models of Avernus, voxels/*.vox: one file a model, with its frames and when each shows in it.

  python3 games/avernus/art/voxels/make.py [part of a name]      (all of them take a minute or two)

Every model is made by a rule, never by hand, and always the same, so git tells what a change to a rule changed. A tile is 32 by
32 voxels and 44 high with the top of the floor at 12: a ground fills it, and all else that lies on one is written alone. (A bay in
a wall may be higher.)
Everything else is a cell of 32 and stands on 0. How a file tells its frames is in docs/voxel.md."""

import itertools
import os
import struct
import sys
from multiprocessing import Pool

import numpy as np

import air
import bays
import doors
import effects
import grotto
import hero
import items
import jet
import kit
import lairs
import lamps
import lightning
import mouths
import signs
import states
import stone
import tiles
from breeds import BREEDS, COATS, MELTS
from kit import N, PAVING, ROUND

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "voxels")
G = tiles.G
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
    # What is in the air is a cloud where it is seen through, all else glass; and that is water in the ground.
    cloud = name.startswith(("air/", "tiles/mist")) and not any(solid in name for solid in ("blood", "fire", "blaze"))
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


def built(build, seed=0, sides=None, damp=0.0, style="halls"):
    """A tile with something on each of its sides (all of it floor if it is not said), and in the damp or not."""
    tiles.CTX = tiles.Ctx(sides or all_round("floor"), damp, style)
    return shape(build(seed))


def all_round(what):
    return dict.fromkeys(SIDES, what)


def edge(beside, seed, style="halls"):
    """What gathers along the side of a floor toward x that has something else beside it: laid over the floor."""
    new = built(tiles.TILES["floor"], seed, {**all_round("floor"), "+x": beside}, 0.5, style)
    old = built(tiles.TILES["floor"], seed, None, 0.5, style)
    other = ~old.occ | (new.rgb != old.rgb).any(-1) | (new.wet != old.wet) | (new.glow != old.glow)
    return Shape(new.occ & other, new.rgb, new.wet, new.glow)


def gleam(seed):
    """What gathers on a floor beside a light, which is at the side toward x: moss, and small lights in the air, or moths."""
    s = edge("wall", 2 * seed)
    t = (tiles.moths if seed % 2 else tiles.gleam)(tiles.Tile(), seed)
    s.occ, s.rgb[t.occ], s.glow = s.occ | t.occ, t.rgb[t.occ], s.glow | t.glow
    return s


def shallows(seed, deep, land):
    """The shallows of a water with land at these sides, or about this corner: laid over it, a voxel over its face so that it is
    seen."""
    build = lambda land: built(lambda s: tiles.water(s, deep), seed, {**all_round("water"), **land}, 0.5)
    new, old = build(dict.fromkeys(land, "floor")), build({})
    other = (new.rgb != old.rgb).any(-1) | (new.wet != old.wet)
    return Shape(new.occ & other, new.rgb, new.wet, new.glow)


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


# Walls by which of their sides look on open ground (or a corner alone: a nook), bridges by those they lead to, water by those it
# runs out at (and about a corner of the land), and what goes on where more of it lies beside: how many walls of a kind, and the
# sides.
FORMS = dict(none=(1, ""), one=(6, "+x"), two=(3, "+x+y"), across=(1, "+x-x"), three=(1, "+x-x+y"), all=(1, "+x-x+y-y"))
IN_WALLS = [cut + name for cut in ("", "low", "high", "over") for name in ("doorway", "passage")]
# And the corners about which something lies where four tiles of a kind meet, by the same names.
CORNERS = dict(one=["+x+y"], two=["+x+y", "-x+y"], across=["+x+y", "-x-y"], three=["+x+y", "-x+y", "-x-y"], all=["+x+y", "-x+y", "-x-y", "+x-y"])


def parted(open_, more, else_):
    """Something at the open sides, and something else at the others."""
    return {side: more if side in open_ else else_ for side in SIDES}


# What goes on at these sides; and where it has a rim, how that goes round a corner between two of them at which there is none of it:
# here at all four, for the game takes only that quarter.
GOES = {name: parted(open_, "more", "floor") for name, (_, open_) in FORMS.items()}
GOES["nook"] = {**GOES["all"], **dict.fromkeys(CORNERS["all"], "floor")}


def house(add, style):
    """What is built otherwise in every style a part of a level can have."""
    put = lambda name, build, seed=0, sides=None, damp=0.0, ticks=1: add(
        "tiles/%s/%s" % (style, name), ticks, lambda t: built(build, seed, sides, damp, style)
    )
    put("chip", tiles.TILES["chip"])
    put("branch", tiles.seated(mouths.MOUTHS[style]), ticks=ROUND)
    for hue, i in np.ndindex(len(PAVING[style]), 4):
        put("floor%d-%d" % (hue + 1, i + 1), lambda s, h=hue: tiles.floor(s, hue=h), SEEDS[i])
    if style == "crypt":  # what is built into its walls, two cells wide and so in halves
        for (k, build), half in itertools.product(enumerate((bays.column, *bays.BAYS)), range(2)):
            put("bay%d-%d" % (k, half + 1), bays.laid(build, half), 0, parted("+x", "floor", "wall"))
    for kind, i in np.ndindex(len(tiles.WEEDS[style]), 2):
        put("weed%d-%d" % (kind + 1, i + 1), tiles.seated(lambda s, k=kind: tiles.weed(k, s)), i, ticks=ROUND)
    for name, (many, open_) in FORMS.items():
        at = parted(open_, "floor", "wall")
        for i, seed in enumerate(SEEDS[:many]):
            put("wall-%s%d" % (name, i + 1), tiles.wall, seed, at, 0.3)
            if style in stone.OVER:
                put("overwall-%s%d" % (name, i + 1), tiles.over_wall, seed, at)
        if many and open_:
            put("dampwall-%s1" % name, tiles.wall, 5, at, 0.9)
        if many:
            put("niche-%s1" % name, tiles.TILES["niche"], 0, at)
        put("lowwall-%s1" % name, tiles.low_wall, 0, at)
    over = [("overnook", tiles.over_wall)] if style in stone.OVER else []
    for name, build in [("nook", tiles.wall), ("lownook", tiles.low_wall), *over]:
        put(name, build, 0, {**all_round("wall"), "+x+y": "floor"})
    put("brink", lambda s: stone.brink(tiles.Tile(s), tiles.CTX))
    for (name, (many, open_)), low in itertools.product(FORMS.items() if style == "cave" else (), (False, True)):
        if open_ and (many or low):  # (Always in rock.)
            put("%shole-%s1" % ("low" * low, name), lambda s, low=low: lairs.hole(s, low), 0, parted(open_, "floor", "wall"))
    for name in IN_WALLS:  # in a wall that runs along x, and is full at the back where nothing is known behind it
        put(name, tiles.TILES[name], 0, parted("+y-y" if name.endswith("passage") else "+y", "floor", "wall"))
    for cut, how in doors.CUTS.items():
        put(cut + "door", doors.DOORS[style](False, **how))
        put(cut + "openDoor", doors.DOORS[style](True, **how))
    put("torch", lamps.IN_NICHE, ticks=ROUND)
    put("lowtorch", lamps.ALONE, ticks=ROUND)
    for i in range(4):
        add("edges/%s/bricks%d" % (style, i + 1), 1, lambda t, s=2 * i + 1: edge("wall", s, style))
        add("edges/%s/sill%d" % (style, i + 1), 1, lambda t, s=i: edge("other", s, style))


def ground(add):
    """The tiles. The game turns a model to where its sides are."""
    for style in stone.WALLS:
        house(add, style)
    for i, seed in enumerate(SEEDS[:3]):
        for name in ("water", "deep"):
            add(
                "tiles/%s%d" % (name, i + 1),
                ROUND,
                lambda t, s=seed, n=name: built(tiles.TILES[n], s, all_round("water"), 0.5),
            )
    for name, all_, many in (
        ("grass", tiles.MEADOW, 5),
        ("lowgrass", tiles.MEADOW, 5),
        ("tallGrass", tiles.STANDS, 5),
        ("trodden", tiles.STANDS, 5),
        ("flowers", tiles.FLOWERS, 3),
    ):
        for i in range(len(all_)):  # so many of each kind
            named = "tiles/%s%d-%d" % (name, i // many + 1, i % many + 1)
            add(named, ROUND, lambda t, s=i, n=name: built(tiles.TILES[n], s))
    for i in range(4):
        for name, beside, seed in (
            ("moss", "wall", 2 * i),
            ("water", "water", i),
            ("grass", "grass", i),
            ("mud", "mud", i),
        ):
            add("edges/%s%d" % (name, i + 1), ROUND, lambda t, s=seed, b=beside: edge(b, s))
        add("edges/gleam%d" % (i + 1), tiles.DRIFT, lambda t, s=i: gleam(s))
    for name, (_, open_) in FORMS.items():
        add(
            "tiles/bridge-%s1" % name,
            1,
            lambda t, at=parted(open_, "floor", "chasm"): built(tiles.TILES["bridge"], 0, at),
        )
        for i, deep in np.ndindex(3, 2) if open_ else ():
            kind = ("shore", "shelf")[deep]
            land = [side for side in SIDES if side in open_]
            add("tiles/%s-%s%d" % (kind, name, i + 1), ROUND, lambda t, s=i, d=deep, at=land: shallows(s, d, at))
            if name == "two":
                add("tiles/%scorner-two%d" % (kind, i + 1), ROUND, lambda t, s=i, d=deep: shallows(s, d, ["+x+y"]))
    for name, at in GOES.items():
        for hue, i in np.ndindex(len(tiles.TURF), 2):
            named = "tiles/sward%d-%s%d" % (hue + 1, "" if name == "none" else name, i + 1)
            add(named, 1, lambda t, s=SEEDS[i], h=hue, at=at: built(lambda s: tiles.sward(s, hue=h), s, at))
        # (What need lead nowhere has a model of its own, and only the walls behind it stand high enough for a web.)
        for kind in {"none": ("stones",), "nook": tiles.SPREAD}.get(name, tiles.JOINED):
            for i in range(tiles.JOINED[kind]) if kind != "web" or name in ("one", "two") else ():
                add("tiles/%s-%s%d" % (kind, name, i + 1), ROUND, lambda t, k=kind, s=i, at=at: built(tiles.TILES[k], s, at))
    for (about, corners), i in itertools.product(CORNERS.items(), range(4)):
        if i < 2:
            add("tiles/clod-none-%s%d" % (about, i + 1), 1, lambda t, s=i, at=dict.fromkeys(corners, "clod"): built(tiles.TILES["clod"], s, at))
        for name, at in GOES.items():  # (No tile of mud is under water at all of its corners.)
            if about != "all" and all(at[one[:2]] == at[one[2:]] == "more" for one in corners):
                pools = {**at, **dict.fromkeys(corners, "pool")}
                add("tiles/mud-%s-%s%d" % (name, about, i + 1), 1, lambda t, s=i, at=pools: built(tiles.TILES["mud"], s, at))
    for cut, how in doors.CUTS.items():
        add("tiles/%slocked" % cut, 1, lambda t, how=how: built(doors.BARRED(False, **how)))
    for step, name in enumerate(grotto.BASINS):
        for (form, at), i in itertools.product(GOES.items(), range(2)):
            for part, ticks in (("", 1), ("flow", ROUND * (form not in ("all", "nook")))):
                named = "tiles/%s%s%s%d" % (name, part, "" if form == "none" else "-" + form, i + 1)
                ticks and add(named, ticks, lambda t, s=SEEDS[i], a=(step, bool(part)), at=at: built(lambda s: grotto.basin(s, *a), s, at))
    for i in range(4):
        add("tiles/glowworms%d" % (i + 1), ROUND, lambda t, s=i: built(grotto.glowworms, s))
    for name, burns in (("candle", False), ("litCandle", True)):
        add("tiles/" + name, ROUND if burns else 1, lambda t, b=burns: built(lamps.great(b)))
    above = ("floor", "chip", "clod", "niche", *IN_WALLS, "water", "deep", "sward", "bridge", "stones")
    above += ("grass", "lowgrass", "tallGrass", "trodden", "flowers")
    for name, build in tiles.TILES.items():
        if name in above:
            continue
        for i in range(tiles.MANY.get(name, 1)):
            number = i + 1 if name in tiles.MANY else ""
            add(
                "tiles/%s%s" % (name, number),
                tiles.SLOW if name in ("drop", "mist", "glint") else ROUND,
                lambda t, b=build, s=i: built(b, s),
            )


def blow(poses):
    """A strike tick by tick: the pose in which it hits, the third, stays for two."""
    return (*poses[:3], *poses[2:])


def coated(coat, build):
    """The same figure in another coat."""

    def f(t):
        kit.COAT.update(coat)
        try:
            return build(t)
        finally:
            kit.COAT.clear()

    return f


def figures(add):
    """The creatures, each in all the coats it has, and what the hero has on: laid over it, so it has the hero's poses."""
    for (name, (figure, idle, move, strike, *own)), (i, coat) in (
        (breed, coat) for breed in BREEDS.items() for coat in enumerate(COATS.get(breed[0].split("-")[0], ({},)))
    ):
        put = lambda what, ticks, build: add(
            "creatures/%s%s-%s" % (name, i + 1 if i else "", what), ticks, coated(coat, build)
        )
        sets = dict(idle=idle, move=move, strike=blow(strike), **(own[0] if own else {}))
        for what, poses in sets.items():
            put(what, len(poses), lambda t, f=figure, p=poses: shape(states.Worn(f(p[t]))))
        idle = idle[0]
        down = name.endswith("-down")  # one that flies, held to the ground: it falls and sleeps as itself
        if "fall" not in sets and not down:
            put("fall", 4, lambda t, f=figure, p=idle, m=name in MELTS: fall(states.Worn(f(p)), t, None, m))
        if "asleep" not in sets and name != "hero" and not down:
            put("asleep", ROUND, lambda t, f=figure, p=idle: shape(states.asleep(f(p))))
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
                add("gear/%s-%s" % (key, what), len(poses), lambda t, on=on, p=poses: shape(hero.Gear(p[t], **on)))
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
    for name, (ticks, build) in signs.SIGNS.items():
        add("air/" + name, ticks, lambda t, b=build: shape(b()))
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
    for way in jet.WAYS:
        add("flights/jet-" + way, jet.TICKS, lambda t, w=way: shape(jet.jet(w, t)))
        for kind in lightning.KINDS:
            add("flights/stroke-%s-%s" % (kind, way), lightning.TICKS, lambda t, k=kind, w=way: shape(lightning.stroke(k, w, t)))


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
