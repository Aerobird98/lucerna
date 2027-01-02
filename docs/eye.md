# An eye among the voxels

The [voxel module](voxel.md) shows a level from afar with `voxel.show`.
With `voxel.look` the same level shows as an eye sees it that is among the voxels, in perspective.
Models, looks, light and water are told the same way for both.

```
// From behind the hero and over its head, in pixels three of the screen's wide:
voxel.look(0, 0, screen.cols(), screen.rows(), ..behind, 50, hero.turn, -0.4, 1, 3);
```

| Function | What it does |
| --- | --- |
| `voxel.look(left, top, width, height, x, y, z, turn, up, high?, grain?)` | Shows the picture in this part of the grid, as an eye at this place sees it that looks there. |
| `voxel.heights(heights)` | The ground of each cell is so many voxels up, by fours: all that is told of a cell is from there. |
| `voxel.sky(time?)` | There is a [sky](#the-sky) over it all, as it is when so much of the day is gone, or none if that is left out. |
| `voxel.fits(x, y, z, wide, high)` | Whether a [body](#bodies) so many voxels wide and high has room in the middle of a cell, or beside it, its foot `z` voxels up. |
| `voxel.free(x, y, z, toX, toY, toZ)` | How much of the way from one place to another is free, until something that lies there is in it: 1 for all of it. |

## The picture

The eye is at `x`, `y` of the level, by any fraction of a cell, and `z` voxels up.
It looks `turn` from x toward y, and `up`.
From the top of the picture to its foot it sees an angle `high` (1 if left out), all three in radians.

A side of a voxel has one tone, however near it is, and it is the tone it has from afar.
So the three grains of light are the same in both pictures.

For every pixel a line goes out to the first voxel that it meets.
So the time of a picture grows with its pixels, and hardly with what stands on the level.
On four cores of 2.1 GHz, 640 by 360 pixels take about 7 milliseconds, and 1280 by 720 about 20.
Water takes twice as long: what it mirrors is found, too.
That is what a `grain` is for: with 3, a window of 1920 by 1080 pixels is painted as 640 by 360.

The eye sees 32 cells far each way, and on each what is from 64 voxels under its ground to 128 over it.
Deeper the earth goes on as the lowest 32 voxels of that, and is dark where nothing is in them.
Whoever builds a level for it puts what the other picture leaves out: all walls at their full height, and what is behind them.

Three things are not as they are from afar:

- Water mirrors the more, the flatter it is looked at, and so the most far off.
- An upper edge is lit only where something else shows over it, which is farther off or the ground.
  No film of shade is around what stands there, for that would be of pixels and not of voxels.
- `voxel.seen` tells what is in the middle of a cell of the grid: the nearest first, until something that lies there.
  What waves, such as grass, is not in the way.

## The sky

At a `time` of 0 it is midnight, and at 0.5 noon.
The sun rises where x is largest at 0.25, is highest where y is, and sets on the other side.
The moon is right opposite, so it takes the same way at night.

One formula gives all colours, for light that the air throws aside: the sky is blue by day and red about a low sun.
What is far off fades into it, and is gone where the level ends.
The sky is made of squares, each of one tone, and sun, moon and stars go over it from square to square.

What looks to the sun or to the moon is in their light, unless something solid stands between, as far off as it may be.
So every voxel is in that light or in the shade, whole.
Glass, fires and what is only `"felt"` cast none.
The rest has the light of the sky, as much as it is open to that.

An eye gets used to the light, and so does this one.
By day a lamp hardly shows, and at night it does; no lamp has to be told otherwise for that.
With every new time all the light is found anew, so a day goes by in steps, such as a thousandth of it.

## Bodies

Whoever moves by voxels and not by cells asks what is in the way.
That is all that lies on the level, but for what moves, such as grass and water.

```
if voxel.fits(x, y, voxel.ground(x, y), 12, 24) { ... }
```

A body is as deep as it is wide, and does not turn.
`voxel.free` is for a line, such as that from a figure to the eye behind it: where it ends, the eye has to come nearer.
What is put on the level is in nobody's way, and nothing is outside of it.
