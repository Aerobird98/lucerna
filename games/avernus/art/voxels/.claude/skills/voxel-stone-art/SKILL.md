---
name: voxel-stone-art
description: How the voxel floors and walls of Avernus are made. Use when making or changing a floor, wall, doorway, niche or low wall, or a whole style (halls, crypt, cave, ruin) of the voxel view.
---

# Voxel stone

Floors and walls are most of what one sees, and they tell in what part of a level one is.
Read [the tiles' rules](../voxel-tile-art/SKILL.md) first: a floor and a wall are tiles too.
They are in `stone.py`, once for every style a part of a level is built in (`architect.STYLES`).

## A style is a way to work stone

The eye knows a style by the form of its stone, and only then by its colour:

| Style | Floor | Wall | Stone |
| --- | --- | --- | --- |
| halls | dressed flagstones with a straight groove | bricks on a foot, under a cap | sea grey |
| crypt | slabs over the dead, a small dark stone where four meet | smooth, with round niches | violet |
| cave | trodden rock, parted by cracks that wander | blocks as they grew, each with a lit top | moss grey |
| ruin | the floor of the halls, cracked, sunk and grown over | the bricks of the halls, fallen in from the top | earthen |

- What people built and what grew are never of one hue.
- The sign of a style is borne by few tiles: most niches of a crypt are empty or shut, and few hold bones.
- What stands or hangs in the stone is the same in every style, such as a torch or the leaves of a door.
  It is laid over the stone, so it is made once.
- A wall is built as the ground behind it, which it is cut low for, or else as that before it (`beside.style`).
  So a row of walls is of one stone, also where a corridor runs along the end of a part.
- Where the floors of two styles meet lies a sill of long stones: a change with a line of its own reads as meant.
- What fell from a wall takes after it: whole bricks in the halls, lumps of rock in a cave, twice as much in a ruin.

## What is the same in all

- One tile is one piece of the ground, and only the joint differs: so the grid is felt everywhere.
  A pattern finer than the tile hides it.
- A wall, a doorway and a wall cut low are as high and as thick in one style as in another.
  So no style hides more, and a level reads as one.
- A floor is lighter than its walls, by 0.05 to 0.1 of OKLab lightness, and the top of a stone lighter than its sides.
  It was so in every work of others that was measured.
- The floor is warm, and the wall cool and dark at its foot.
- The rock under a level is one, and it grew: the sides of a chasm are ledges, whatever is built over them (`tiles.cliff`).
  In beds it read as a wall of bricks.
- No detail is finer than a creature's limb: a brick is 8 high and 16 long.
- Its grain is a whisper: spots of 2 voxels that differ by an eighth of a step (`kit.whisper`).
  More of it reads as noise, and none as plastic.

## Walls

- A wall has a profile on its open sides: a foot that stands out, a body set back, a cap over it.
- The upper edge of a stone is lit.
- The top of a wall is quiet, and only its rim over open ground is bright: that rim draws the room.
  The rim of what has broken off is a little lighter than the rest, or the top is a tangle of lines.
- A wall cut low keeps its foot and its cap: lower than that it reads as a road.
- Of a pillar cut low a stump of the shaft stands, with rings in its cut, or it would be a well.
- Grown rock is upright blocks of unequal height, the low ones in front.
  Only those that look on open ground are lit on top.
- A door in grown rock stands in an even block, or its arch drowns in the others.

## Age

Age is a form placed by a rule, never a voxel by chance:

- a streak of rain under a wall's top, soot over a torch, a crack that steps down along the joints;
- lichen and moss near deep water, grass or a torch;
- whole stones at the foot of the dry wall they fell from, never crumbs;
- moss in lumps at the foot of a damp wall;
- in the halls a flagstone may lose a corner, but no more;
- in a ruin alone strands hang from the broken top, and flagstones are cracked across or sunk.
  The broken ones lie together, where the floor turns green: with whole ones between them all over it is noise.

## A new style

1. Name it in `STYLES` of `core/architect.nox`, with what lies about in it.
2. Give it two families of colour for its floor in `FLOORS` of `kit.py`, and one for its walls in `WALLS` of `stone.py`.
3. Write how its ground is worked (as `trodden` is) and its walls (as `boulders` are).
4. Make it: `python3 games/avernus/art/voxels/make.py cave`.
   `voxels_test.nox` says which models it lacks.
5. Look at it lit, in a room of the game, beside the other styles and with creatures and items on its floor.
