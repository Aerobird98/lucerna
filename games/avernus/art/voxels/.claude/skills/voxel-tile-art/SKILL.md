---
name: voxel-tile-art
description: How the voxel tiles of Avernus are made. Use when making or changing a door, piece of furniture, plant, trap, water, fire, gas or effect of the voxel view, and before its floors and walls.
---

# Voxel tiles

Read [the creatures' rules](../voxel-creature-art/SKILL.md) first: cell, colours and checks are the same.
Tiles are in `tiles.py`, by the game's names.
Floors and walls have [rules of their own](../voxel-stone-art/SKILL.md).
Fire is in `flames.py`, gases are in `air.py`, and bolts, bursts and blood in `effects.py`.

## What matters most

1. The grid is felt: the game moves tile by tile, so the eye can count the tiles.
2. A tile is known at once from the height of the camera.
   On a phone a voxel is hardly more than a pixel.
   A few big masses tell it there, light on dark, and many small parts are noise.
3. The level is a calm stage, dark and low in colour, for creatures and items.
4. It is rich but never noisy.
   A voxel that differs from its neighbours is part of a form with a cause.
   A surface with nothing on it is just as wrong.
5. How a tile looks follows from what is beside it and how damp its place is.
6. It stands out on the floors of all four styles, for the game lays it on any.

## The tile

- A tile reaches `G` voxels under the floor, whose top is at z = G - 1.
  What stands on it stands at z = G.
- Nothing sticks out of its 32 by 32 voxels: a torch stands in a niche.
- Every part is joined face to face (`tiles.seated` sees to it).
  What floats says so (`t.floats`), or it is dropped.
- What stands on a ground is written without it: the game lays it on any.
  What is let into the floor, such as a grate, is at z = G - 1, in its place.
- Water is a voxel lower than the floor, and its shallows are laid over it.
- It is made blue, and the game gives it the colour of its style (`WATERS`), in which all that is in it shows.
  So its foam is glass too: solid foam stayed white.
- It mirrors what stands about, and one kind of ring runs on it from all that touches it (`rings`): no model draws either.
- Other plants grow in it in each style (`WEEDS`), all of them under its face.
- A chasm is rock (`cliff`) that goes down under its rim in beds, into a haze: flat and black it reads as water.

## What goes on

- What lies beside its like is one thing with it: a long table, one puddle, one meadow.
- What is spilled, burned or grown on a floor has a ragged rim (`spread`).
  It goes round corners too (`SPREAD`).
- Uneven ground, as mud is, lies high or low about the points where four tiles meet (`heaves`).
  A puddle, lump or dark line in every tile draws the grid.
  It is made for each set of such corners too (`CORNERS` in `make.py`), and its pools are holes in it.
- Dry mud (`tiles.cracked`) is painted flat into the floor: a voxel higher it was paving.
  No crack runs along a tile's side, and wet mud lies over it (`dries`).
- Its builder asks `goes(side)` and is made for six sets of sides (`FORMS`).
  Name it in `JOINED`, and give it `joins` in `TILES` of `outputs/forms.nox`.

## No pattern shows

The eye finds at once what comes back, so `TILES` says how a tile varies by its place:

- `many` models, each lying in so many `ways`, turned and as in a mirror.
  Neither is the same on two cells side by side.
- `ways` is 8 for what has no front, 4 for what looks the same from behind, and 2 for grass.
- `runs`: a hue or a kind of plant runs on over many cells, while the form changes by the cell.
- `bears`: what draws the eye, as a chipped corner does, is no part of a tile but lies on one in ten.
  Growth comes in groves of one kind, with bare ground between.
- A seam is the same at both ends.
- Light on water is a few short lines across the view: lines along the tile join into rows.
- Look at 30 by 30 cells, small and in even light.

## Things

- A thing stands in the middle of its tile, leaves the groove free and casts a shade from its foot (`casts`).
- Wood is built as joiners do: a frame a voxel proud, panels that lie back, straps of iron over them.
- The part that names the thing is too big, as a chest's lock.
- A door is hung by one builder (`doors.hung`), and each style gives it a face: oak and iron, a slab, logs, boards.
  Outline and stuff tell its style, never colour alone.
- A light is one fire in a holder of its style (`lamps.py`), as large and high in all.
  On a low wall it stands on top (`atop`).
- A change of state is the same model with one part moved, as a chest's lid.
- Nothing is drawn as its icon, such as crossed bones.
- Age is what a thing's material does: iron bleeds rust onto wood, wax runs from a candle.
- A statue is one of the game's own creatures in a frame it really has (`statue`), not in one made for it.
- What fell is what it was, as a pillar's drum, and low enough to walk over.
- A trap is a plate of the floor's stone with slots, and what it holds leaks from them in its own form.
  A laid one is jaws of iron, open on the floor.

## Plants

- A plant is one big gesture, and most of its space is air.
  It is dark at the foot and light at the tips, and its flower is of another family than its leaves.
- Every herb is known by its silhouette before its colour, and its pods take after it.
- Mushrooms stand as a troop of unequal size, off the middle.
  A shrub is clumps that rise from the ground, for a crown on a trunk is a toy tree.
- Grass is tufts of one-voxel blades on bare turf, in thin and thick places by `runs`.
- No stalk is higher than it stands from the tile's far sides, in tall grass 7 more, or it hides the seam behind it.
- Tall grass is a few clumps that part like a sheaf, over bare turf.

## Someone on the tile

- Whoever is on a tile is seen (`voxels_test.nox`), and stands on it (`firm`).
  Its middle is empty, broad enough for a foot of 8 voxels.
- What would hide someone is made again, cut low, and grass trodden outward and paler.
- What is spilled is a flat stain, laid over whatever is there by [`voxel.stain`](../../../../../../../docs/voxel.md).

## Fire, gas and effects

- Every fire is made by `flames.py`: a burning cell, a torch, a bolt, an elemental.
  Its foot stays, its tongues bend and pinch off, and clean bands of heat go from white gold to dark red.
- A fire amid others is a blaze whose foot fills its tile, so a burning field is one fire.
  What burns is trodden low.
- What glows is not shaded, and lights the floor.
- A gas is a few big clouds, flat below and whole within the cell: the more, the larger.
- An effect is told by the shape of its head before its colour, and is brightest at its leading edge.
- A halo lies behind its light: laid over it, it turns the white grey.
- What joins two cells is one body, in slices along the true line (`jet.py`, `lightning.py`): balls in a row read as a bone.
- A lightning is straight between its bends, thin, and forks: one that curves is a worm.
- A burst is one, in the middle, with plain fire around it: on every cell it is popcorn.
- The game turns a shape by quarters: it reads from every side.
- A ring that runs out and thins is the one sign for a sound or a shock.
- An effect ends in gaps, a step a tick, in few flat tones, and never fades softly.

## Motion

- Everything is built for `tiles.FRAME`, a tick of the room from 0 to 15, and begins anew after that.
  Only what drifts takes longer (`SLOW`, `DRIFT`): drops, mist, the lights about a torch.
- Tick 0 is rest, for what is remembered stands at it: a drop falls in its last ticks.
- Fire changes at every tick, a condition at every second, a glow or a cloud at every fourth (`tiles.beat`).
- The air is still but for one gust that crosses the room (`tiles.gust`).
  Grass and plants move only while it is on them, each by its temper in `tiles.LIFE`.
- What moves of a big tile is a small model of its own, laid over the still one the same way (`flows`).
- Stone never flickers: about one pixel in a hundred changes at a tick, most of them fire.

## Making one

1. Write the builder in `tiles.py` and name it in `TILES`, a plant in `HERBS` and `LIFE`.
   Say in `TILES` of `outputs/forms.nox` what its name does not tell.
2. Look at its silhouette first: one that is a plain box from the side fails.
3. Make it: `python3 games/avernus/art/voxels/make.py tiles/chest`.
4. Look at it with `look.nox`, then lit and moving in the game, among creatures.
