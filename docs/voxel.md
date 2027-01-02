# The voxel module

A picture of a level built of small cubes, under the grid.
The script says which models lie and stand on which cell and in what light; the engine paints them and moves what moves.
It shows them from afar, or as an eye among them sees them.
The grid stays on top: a cell with a glyph or a background colour hides the picture, one left clear shows it.

```
import voxel;

var floor = voxel.model("voxels/floor.vox");
var wall = voxel.model("voxels/wall.vox");
var rat = voxel.model("voxels/rat.vox");

// When a level begins, and then only where it changes:
voxel.level(40, 30);
voxel.lay(3, 4, [[floor, -12], [wall]]);

// When the light has changed:
voxel.light(rl.light(opaque, lamps), "#7e8ab0");
voxel.lamps(opaque, lamps);

// When anyone has moved:
voxel.clear();
voxel.put(rat, 5, 4, 0, 1);

// Every frame:
voxel.show(20, 0, 60, 34, hero.x, hero.y, 8);
```

## The functions

| Function | What it does |
| --- | --- |
| `voxel.model(file, casts?, firm?)` | The number of a model, read from the game's files once. Lamps cast the shade of one that `casts`; a `firm` one is ground. |
| `voxel.part(model, corners)` | The number of a model that is some quarters of another: those at these corners, from `0` toward x and y on to `3`. |
| `voxel.fitted(model, other, turn?)` | The number of a model that is only what of a model lies where another, turned as `put` says, has a voxel at rest. |
| `voxel.atop(model, other, turn?)` | The number of a model that is a model raised, or let down, until it stands right on another, turned as `put` says. |
| `voxel.layer(model, z, turn?)` | Where a model, turned as `put` says, has a voxel so high at rest, each as `[x, y]`. |
| `voxel.ticks(model)` | How many ticks a model moves for until it begins again, 1 for one that does not. |
| `voxel.level(width, height)` | A level of so many cells begins: nothing lies or stands on it yet, and all of it is in sight. |
| `voxel.heights(heights)` | The ground of each cell is so many voxels up, by fours, for an [eye among them](#an-eye-among-the-voxels): all that is told of a cell is from there. |
| `voxel.lay(x, y, models)` | These lie on a cell, in place of all that did, until others do: each `[model, z?, turn?, late?, rings?]`. |
| `voxel.stain(model, x, y, turn?)` | The colours of a flat model lie on the ground that lies on a cell: on what is highest there, seen from above. |
| `voxel.ground(x, y)` | How high a foot stands in the middle of a cell, or beside it: on the `firm` models that lie there, or at 0. |
| `voxel.sight(field?)` | What lies on a cell that is 0 in this [field](rl.md) is out of sight, a `"memory"`. Left out, all is in sight. |
| `voxel.put(model, x, y, z?, turn?, look?, late?, still?)` | Stands a model on a cell of the level, its foot `z` voxels above the ground, turned by `turn` quarters from x to y. |
| `voxel.clear()` | Nothing that was put stands there any more. What lies stays. |
| `voxel.count()` | How many models were put. |
| `voxel.light(light, dark?)` | The light on the cells, as [`rl.light`](rl.md) gives it, and the colour `dark` everything has where none falls. |
| `voxel.lamps(opaque, lights)` | The lamps that light is of, and what stops them, as `rl.light` takes both: things have bright and dark sides, rims and shades. |
| `voxel.water(kinds, colours, reach?)` | The colour that the water on each cell lets through: that which the map `colours` has for its number in a field. |
| `voxel.rings(rings)` | These rings run out on the water, in place of those that did: each is `[x, y, strength, late?, from?]`. |
| `voxel.show(left, top, width, height, x, y, wide)` | Shows the picture in this part of the grid, with the cell `x`, `y` in its middle (or a voxel beside it, by a fraction). |
| `voxel.look(left, top, width, height, x, y, z, turn, up, high?, grain?)` | Shows it there as an eye among the voxels sees it, near and far (see [An eye among the voxels](#an-eye-among-the-voxels)). |
| `voxel.mark(x, y, colour)` | The ground of a cell takes a colour, or a pane of dark glass does where there is none, until the next `show` or `look`. |
| `voxel.shown(x, y, z?)` | The `[column, row]` of the grid over the middle of a cell of the level, or over what is `z` voxels up there. |
| `voxel.under(column, row)` | The cell of the level whose ground is under one of the grid. |
| `voxel.seen(column, row)` | What shows in a cell of the grid, the most first, as `[x, y, before]`: its cell, and how many were put before it (`nil`: it lies). |
| `voxel.cells(field)` | The cells that are not 0 in a field of the level and of which anything can be in the picture, each as `[x, y]`. |
| `voxel.fits(x, y, z, wide, high)` | Whether a [body](#bodies) so many voxels wide and high has room in the middle of a cell, or beside it, its foot `z` voxels up. |
| `voxel.free(x, y, z, toX, toY, toZ)` | How much of the way from one place to another is free, until something that lies there is in it: 1 for all of it. |

A cell is 32 voxels wide.
A fraction of `x` or `y` stands a model so far beside its cell: at `5.25` it is 8 voxels on.

Outside the picture `voxel.shown` and `under` are `nil`, and `voxel.seen` is empty.

A `turn` from 4 to 7 is the model as in a mirror, left and right changed, turned by 4 quarters fewer.
So one model lies in eight ways, and a floor made of a few shows no pattern.

A model shows in one of these looks:

- `"lit"`, the one it has if none is said: in the light that falls on it.
- `"memory"`: dim, in the hue of the `dark` with a third of its own, no light on it, and still.
  So shows all that lies out of sight.
- `"felt"`: a figure of violet light that shows through all before it, for what is known to be there and not seen.
- `"struck"`: blazing pale in any light, for the moment something hits it.
- A colour, `"#rrggbb"`: lit, and tinted in it, each part as bright as it is.

What stands on the ground stands out from it: its upper edges are lit, and a thin film of shade is around it.
What is at a `z` of -12, as deep as a cell reaches, is the ground itself and does not.
Toward a cell whose ground is only a memory that of a lit one goes over into its own, so sight ends softly.
Deeper than that is what lies far below, as the rock of a chasm does: it takes no mark.

## How light falls

Light falls in three grains, one over the other, and no shade is painted into a model:

- a cell has its brightness and hue, which go over softly into those of the next (`voxel.light`);
- a block of 4 voxels gets the less, the more stands about, so a corner is darker than the middle of a room;
- a voxel is in the light of a lamp or in the shade of what `casts`, always as a whole (`voxel.lamps`).

So a shade has hard edges, and begins at the foot of what casts it.
In the light of two lamps that of each is half as deep, and none is black.
The sides that look away from a lamp are darker too, and the rim of a voxel's top glints in its light.

A lamp hangs 48 voxels over the middle of its cell, or before a wall that is open at one side.
Whoever is right under it is lit from all about, as is the middle of the tile, and casts no shade in its light.
Nor does anyone cast one on what is on the same cell.
Light comes into the ground from right above, so water and pits have no dark sides, but hills do.
What stands beside its cell is in the light and shade of where it is.

## Water

Glass in the ground is water.
What lies in it shows the less the deeper it is, and the more of it in the colour that the water lets through.
With a `reach` a cell has that of all cells so near, so one kind of water runs into the next.

It mirrors whatever stands about and is more than a voxel high, but for what is only `"felt"`.
Its face is a voxel under the ground or higher, and a pool that lies higher mirrors only what is over its own.

A ring runs out from the middle of a cell, or from beside it by a fraction.
It stays on the water there and on all that is as high.
Where one lies over another on that cell, it is on the highest that has a bed.

The image in the water falls into rows as it passes, and pale dashes show where it is.
Its `strength`, 1 at the most, tells how far it runs, how fast and how bright.
It begins at the tick `late`, `from` voxels out.
What lies on a cell in sight makes one of the strength `rings` each time its round begins, as a drop does that falls there.

## What moves, and the eye

`late` is by how many ticks a model moves after the others, so that they do not all move as one.
`still` holds it at one tick of its round instead: whoever shows a step or a blow by its own clock says which.

The eye looks down on the corner where x and y are largest, with no perspective.
A cell is `wide` cells of the grid wide (0.01 to 1000) and half as high.
It is rounded so that every voxel is a whole number of pixels.
What stands up shows over the ground behind it.
So a click on a figure is on that ground for `voxel.under`, and on the figure for `voxel.seen`.

Only the parts of the picture where something changed or moved are painted anew.
What lies on a cell stays there, so as someone moves only what stands on the level has to be put again.

A big level costs no more than a small one, if a cell is laid only once it can be seen.
`voxel.cells` tells which can, after `show` has said where the picture is: now, or once the eye has moved by a cell.

## An eye among the voxels

`voxel.look` shows the same models, put the same way and in the same light, in perspective.
The eye is at `x`, `y` of the level, by any fraction of a cell, and `z` voxels over the ground.
It looks `turn` from x toward y, and `up`.
From the top of the picture to its foot it sees an angle `high` (1 if left out), all three in radians.

```
// From behind the hero and over its head, in pixels three of the screen's wide:
voxel.look(0, 0, screen.cols(), screen.rows(), ..behind, 50, hero.turn, -0.4, 1, 3);
```

A side of a voxel has one tone, however near it is, and it is the tone it has from afar.
So the three grains of light are the same in both pictures.

For every pixel a line goes out to the first voxel that it meets.
So the time of a picture grows with its pixels, and hardly with what stands on the level.
On four cores of 2.1 GHz, 640 by 360 pixels take about 7 milliseconds, and 1280 by 720 about 20.
Water takes twice as long: what it mirrors is found, too.
That is what a `grain` is for: with 3, a window of 1920 by 1080 pixels is painted as 640 by 360.

The eye sees 32 cells far each way, and on each what is from 64 voxels under its ground to 128 over it.
Deeper there is but earth.
Whoever builds a level for it puts what the other picture leaves out: all walls at their full height, and what is behind them.

Three things are not as they are from afar:

- Water mirrors the more, the flatter it is looked at, and so the most far off.
- An upper edge is lit only where something else shows over it, which is farther off or the ground.
  No film of shade is around what stands there, for that would be of pixels and not of voxels.
- `voxel.seen` tells what is in the middle of a cell of the grid: the nearest first, until something that lies there.
  What waves, such as grass, is not in the way.

## Bodies

Whoever moves by voxels and not by cells asks what is in the way.
That is all that lies on the level, but for what moves, such as grass and water.

```
if voxel.fits(x, y, voxel.ground(x, y), 12, 24) { ... }
```

A body is as deep as it is wide, and does not turn.
`voxel.free` is for a line, such as that from a figure to the eye behind it: where it ends, the eye has to come nearer.
What is put on the level is in nobody's way, and nothing is outside of it.

## The models

A model is a `.vox` file, as [MagicaVoxel](https://ephtracy.github.io) writes it.
It is at most 32 by 32 voxels, a cell of the level, and 64 high, and has at most 4096 frames.

- The models of the file are its frames.
  Each shows from the tick its keyframe says, and a tick is 150 milliseconds.
  The last keyframe is the last tick of the round.
- A material that emits keeps its own colour in any light.
- Glass and clouds (`_glass`, `_media`) are seen through.

Only the voxels that can be seen have to be in the file: what they close in is solid.
A model that reaches under the ground, such as a floor, is laid at a `z` below 0.
