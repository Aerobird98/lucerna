---
name: voxel-tile-art
description: How the voxel tiles of Avernus are made. Use when making or changing a floor, wall, door, piece of furniture, plant, trap, fire, gas or effect of the voxel view.
---

# Voxel tiles

The level looks as if the hand that made the creatures made it too.
Read [the creatures' rules](../voxel-creature-art/SKILL.md) first: the cell, the colours and the checks are the same.
Tiles are in `tiles.py`, by the names the game has for them.
Fire is in `flames.py`, gases are in `air.py`, and bolts, bursts and blood in `effects.py`.

## What matters most

1. The grid is felt: the game moves tile by tile, so the eye can count the tiles.
2. A tile is known at once from the height of the camera.
3. The level is a calm stage, dark and low in colour, and creatures and items stand out on it.
4. It is rich but never noisy.
   A voxel that differs from its neighbours is part of a form with a cause.
   A surface with nothing on it is just as wrong.
5. How a tile looks follows from what is beside it and how damp its place is.
   This is looks only and never a rule of the game.

## The tile

- A tile reaches `G` voxels under the floor, whose top is at z = G - 1.
  What stands on it stands at z = G.
- Nothing sticks out of its 32 by 32 voxels: a torch stands in a niche of the wall.
- Every part is joined face to face (`tiles.seated` sees to it).
  What floats says so (`t.floats`), or it is dropped.
- What stands on a ground is written without it, and the game lays it on whatever is there: a statue stands in grass too.
  What is let into the floor, such as a grate, is at z = G - 1 and shows in the floor's place.
- Water is a voxel lower than the floor, and its shallows are laid over it, also round a corner of the land.
- A chasm is black, with mist in its deep, or it would be taken for what is not known.

## What goes on

- What lies beside its like is one thing with it: a long table, a bench, one puddle, one meadow.
- What is spilled, burned or grown on a floor has a ragged rim (`spread`).
- Its builder asks `goes(side)` and is made for six sets of sides (none, one, two, across, three, all).
  Name it in `JOINED`, and give it `joins` in `TILES` of `outputs/forms.nox`.
- `outputs/beside.nox` asks what is beside what: a rule goes there only if no word of that table says it.

## No pattern shows

The eye finds at once what comes back, so `TILES` says how a tile varies by its place:

- `many` models, each lying in so many `ways`, turned and as in a mirror.
  Neither is the same on two cells side by side.
- `ways` is 8 for what has no front, 4 for what looks the same from behind, and 2 for grass, which so needs five models.
- `runs`: a hue or a kind of plant runs on over many cells, while the form changes by the cell.
- `bears`: what draws the eye, as a chipped corner does, is no part of a tile but lies on one in ten.
  Growth comes in groves of one kind, with bare ground between.
- What stands on a tile is off its middle, and a seam is the same at both ends.
- Light on water is a few short lines across the view: lines along the tile join into rows.
- Look at 30 by 30 cells, small and in even light.

## Stone

- One floor tile is one flagstone with its rim cut lower, so that two meet in a groove.
  A pattern finer than the tile hides the grid.
- No detail is finer than a creature's limb: a brick is 8 high and 16 long.
- The floor is warm and the wall cool and darker, so the two stand apart.
- Its grain is a whisper: spots of 2 voxels that differ by an eighth of a step (`kit.whisper`).
  More of it reads as noise, and none as plastic.
- The upper edge of a stone is lit.
  The top of a wall is quiet, with a light rim over open ground.
- Walls and doorways are of one height and one thickness, with a straight top.
- A wall has a profile on its open sides: a foot that stands out, a body set back, a cap over it.
- A wall cut low has a light rim along the open ground and a dark core a voxel lower, or it reads as a hole.
- A flagstone may lose a corner, but never has a crack across it.

## Age

Age is a form placed by a rule, never a voxel by chance:

- a streak of rain under a wall's top, soot over a torch, a crack that steps down along the joints;
- lichen and moss near deep water, grass or a torch;
- whole bricks at the foot of the dry wall they fell from, never crumbs;
- moss in lumps at the foot of a damp wall;
- on a thing, what its material does: iron bleeds rust onto wood, wax runs from a candle.

## Things

- A thing stands in the middle of its tile and leaves the groove free.
- Wood is built as a joiner builds it: a frame a voxel proud, panels that lie back, straps of iron over them.
- The part that names the thing is too big, as a chest's lid and lock are.
- A change of state is the same model with one part moved: an open chest has its lid thrown back.
- Nothing is drawn as its icon.
  Crossed bones, an even web and a ring painted on a trap all look childish.
- A trap is a plate of the floor's stone with slots, and what it holds leaks from them in its own form.
  Colour alone does not tell seven traps apart.

## Plants

- A plant is one big gesture, and most of its space is air.
  It is dark at the foot and light at the tips, and its flower is of another family than its leaves.
- Every herb is known by its silhouette before its colour, and its pods take after it.
- Mushrooms stand as a troop of unequal size, off the middle.
  A shrub is clumps that rise from the ground, for a crown on a trunk is a toy tree.
- Grass is tufts of one-voxel blades on bare turf, in thin and thick places by `runs`.
- No stalk is higher than it stands from the tile's far sides.
  Higher ones hide the seam behind them, and the tiles cannot be counted.
- A leaf whose tip touches the ground reads as the leg of a spider.

## Someone on the tile

- Whoever or whatever is on a tile is seen (`voxels_test.nox` counts it).
- An altar or a table keeps its middle empty.
- What would hide someone is made a second time, cut low: a door, a barrel, a chair, a cage.
- Grass under a foot is the same tufts, trodden outward and paler.
- What is spilled is a flat stain, laid over whatever is there by [`voxel.stain`](../../../../../../../docs/voxel.md).

## Fire, gas and effects

- Every fire is made by `flames.py`: a burning cell, a torch, a bolt, an elemental.
  Its foot stays, its tongues bend and pinch off, and clean bands of heat go from white gold to dark red.
- A fire amid others is a blaze whose foot fills its tile, so a burning field is one fire.
  What burns is trodden low.
- What glows is not shaded, and it lights the floor.
- A gas is a few big clouds, flat below, and how many and how large they are tells how much of it there is.
- An effect is told by the shape of its head before its colour, and is brightest at its leading edge.
- A burst is one, in the middle, with plain fire around it: on every cell it reads as popcorn.
- The game turns a shape by quarters, so it must read from every side.
- A ring that runs out and thins is the one sign for a sound or a shock.

## Motion

- Everything is built for `tiles.FRAME`, a tick of the room from 0 to 15, and is as it was after sixteen.
  Only what drifts takes longer (`SLOW`, `DRIFT`): drops, mist, the lights about a torch.
- Rest is the rule.
  Fire changes at every tick, a condition at every second, a glow or a cloud at every fourth (`tiles.beat`).
- The air is still but for one gust that crosses the room (`tiles.gust`).
  Grass and plants move only while it is on them, each by its temper in `tiles.LIFE`.
- Stone never flickers: only the part that moves changes from frame to frame.
- About one pixel in a hundred of a room changes at a tick, and the fire is the liveliest thing in it.

## Making one

1. Write the builder in `tiles.py` and name it in `TILES`, a plant in `HERBS` and `LIFE`.
   Say in `TILES` of `outputs/forms.nox` what its name does not tell.
2. Look at its silhouette first, for a tile that is a plain box from the side fails.
3. Make it: `python3 games/avernus/art/voxels/make.py tiles/chest`.
4. Look at it with `look.nox`, and then lit and moving in a room of the game, with creatures around it.
