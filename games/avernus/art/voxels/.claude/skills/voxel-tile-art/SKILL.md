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
5. How a tile looks follows from what is beside it and how damp its place is (`tiles.Ctx`).
   This is looks only and never a rule of the game.

## The tile

- A tile reaches `G` voxels under the floor, whose top is at z = G - 1.
  What stands on it stands at z = G.
- Nothing sticks out of its 32 by 32 voxels: a torch stands in a niche of the wall.
- A tile is built for one direction, and the game turns it.
- Every part is joined face to face (`tiles.seated` sees to it), and only gas floats.
- Banks and shores are not drawn.
  They show where a lower tile meets a higher one: water is a voxel lower than the floor and a chasm is empty.

## Stone

- One floor tile is one flagstone with its rim cut lower, so that two meet in a groove.
  A pattern finer than the tile hides the grid.
- No detail is finer than a creature's limb: a brick is 8 high and 16 long.
- The floor is warm and the wall cool and darker, so the two stand apart.
- Walls and doorways are of one height and one thickness, with a straight top.
- A wall has a profile on its open sides: a foot that stands out, a body set back, a cap over it.
- A wall cut low has no pattern on its cut.
  It has a light rim along the open ground and a dark core a voxel lower, so it does not read as a hole.
- A flagstone has a chipped edge and never a crack across it.
- Ivy on the walls was tried and left out, for it was noise.

## Age

Age is a form placed by a rule, never a voxel by chance:

- a streak of rain under a wall's top, soot over a torch, a crack that steps down along the joints;
- lichen where it is really damp, moss along a wall's foot and a shore, dirt toward a wall;
- whole bricks at the foot of the wall they fell from, never crumbs;
- moss at the foot of whatever stands in the damp (`tiles.aged`);
- on a thing, what its material does: iron bleeds rust onto wood, wax runs from a candle.

## Things

- A thing stands in the middle of its tile and leaves the groove free.
- Wood is built as a joiner builds it: a frame a voxel proud, panels that lie back, straps of iron over them.
- The part that names the thing is too big, as a chest's lid and lock are.
- A change of state is the same model with one part moved: an open chest is the chest with its lid thrown back.
- What is flat by nature lies flat, as a web does.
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
- Grass is a few big tufts with bare moss between them.
  Single blades spread evenly over the tile are restless.
- A leaf whose tip touches the ground reads as the leg of a spider.

## Someone on the tile

- Whoever or whatever is on a tile is seen (`voxels_test.nox` counts it).
- An altar or a table keeps its middle empty.
- What would hide someone is made a second time, cut low: a door, a barrel, a chair, a cage.
- Grass does not vanish under a foot: it is the same tufts, trodden outward.
- What is spilled is never a second version of the tile.
  A flat stain is laid over whatever is there, by [`voxel.stain`](../../../../../../../docs/voxel.md).

## Fire, gas and effects

- Every fire is made by `flames.py`: a burning cell, a torch, a bolt, an elemental.
  Its foot stays, its tongues bend and pinch off, and clean bands of heat go from white gold to dark red.
- What glows is not shaded, and it lights the floor.
- A gas is a few big clouds, flat below, and how many and how large they are tells how much of it there is.
  Many small puffs read as balls and pointed clouds as trees.
- An effect is told by the shape of its head before its colour, and is brightest at its leading edge.
- A burst is one, in the middle, with plain fire around it.
  The same burst on every cell reads as popcorn.
- The game turns a shape by quarters, so it must read from every side.
- A ring that runs out and thins is the one sign for a sound or a shock.

## Motion

- Everything is built for `tiles.FRAME`, a tick of the room from 0 to 15, and is as it was after sixteen.
- Rest is the rule.
  Fire changes at every tick, a condition at every second, a glow or a cloud at every fourth (`tiles.beat`).
- The air is still but for one gust that crosses the room (`tiles.gust`).
  Grass and plants move only while it is on them, each by its temper in `tiles.LIFE`.
- Stone never flickers: only the part that moves changes from frame to frame.
- About one pixel in a hundred of a room changes at a tick, and the fire is the liveliest thing in it.

## Making one

1. Write the builder in `tiles.py` and name it in `TILES`, a plant in `HERBS` and `LIFE`.
2. Look at its silhouette first, for a tile that is a plain box from the side fails.
3. Make it: `python3 games/avernus/art/voxels/make.py tiles/chest`.
4. Look at it with `look.nox`, and then in a room of the game with creatures and items around it.
   Tiles are judged together, lit and moving, and never alone.
5. See that the tiles can be counted, and that no tile draws the eye more than a creature does.
