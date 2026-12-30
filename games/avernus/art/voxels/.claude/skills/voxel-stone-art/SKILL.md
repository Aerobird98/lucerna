---
name: voxel-stone-art
description: How the voxel floors and walls of Avernus are made. Use when making or changing a floor, wall, doorway, niche or low wall, or a whole style (halls, crypt, cave, ruin) of the voxel view.
---

# Voxel stone

Floors and walls are most of what one sees, and they tell in what part of a level one is.
Read [the tiles' rules](../voxel-tile-art/SKILL.md) first.
What grew in a cave or lies about in it has [rules of its own](../voxel-cave-art/SKILL.md).
They are in `stone.py`, once for every style a part of a level is built in (`architect.STYLES`).

## A style is a way to work stone

The eye knows a style by the form of its stone, and only then by its colour:

| Style | Floor | Wall | Stone |
| --- | --- | --- | --- |
| halls | dressed flagstones with a straight groove | bricks on a foot, under a cap | sea grey |
| crypt | slabs with their corners cut, and a small dark stone where four meet | rows of big stones behind a bench, with bays built into them | violet |
| cave | trodden rock, parted by cracks that wander | beds of rock, each a step back over the one under it | brown |
| ruin | the floor of the halls, cracked, sunk and grown over | the bricks of the halls, fallen in from the top | earthen |

- What people built and what grew are never of one hue.
- What the ground is laid of is regular, and what is odd stands in a wall.
- What stands or hangs in the stone is the same in every style, such as a torch or the leaves of a door.
  It is laid over the stone, so it is made once.
- A wall is built as the ground behind it, which it is cut low for, or else as that before it (`beside.style`).
  So a row of walls is of one stone.
- Where the floors of two styles meet lies a sill of long stones: a change with a line of its own reads as meant.
- What fell from a wall takes after it: whole bricks in the halls, lumps of rock in a cave, twice as much in a ruin.

## What is the same in all

- One tile is one piece of the ground, and only the joint differs: so the grid is felt everywhere.
  A pattern finer than the tile hides it.
- A wall, a doorway and a wall cut low are as high in one style as in another, and their foot takes the whole tile.
  So no style hides more.
- A floor is lighter than its walls, by 0.05 to 0.1 of OKLab lightness, and the top of a stone lighter than its sides.
- The floor is warm, and the wall cool and dark at its foot.
- The rock under a level is one: the sides of a chasm are the beds of a cave's wall, whatever is built over them (`stone.strata`).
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
- Grown rock is one thing that runs on along the whole wall: a few beds of unequal thickness, with brinks that swing in and out.
  Blocks that end where the tile does read as boxes in a row.
- A wall runs on past a door as if there were none: its foot, its cap and its beds.
  The arch comes out of it to where the door hangs, near the brink.
- A wall is full at the back, also over a door, until something is known behind it: a cut would show as a dent.
- The pale rim never breaks off.
  So a wall has a face at every side where what is beside it is lower: open ground, or a wall cut low.
- Where that touches it only at a corner, that quarter of it is a nook's, high or cut low.
  The faces beside it, and the rim over them, go on into it until they meet.
- What is cut into a wall is cut into each of its faces (`tiles.niche`), or its beds and its rim break off at a corner.
- What is built before one, such as a bay, is in its front half, and behind that the wall is as any other.
  Where it ends beside a lower one the rim alone is laid over it (`stone.brink`).
- At the sides of its tile the top of every wall of a style has one outline, whatever its seed.
  A test lays them side by side in every way there is (`testTheTopsOfWallsMeet`).

## Depth

A face is a function: it tells of every place how deep the stone begins there, how light it is and of which family.
What is told within two voxels of its plane looks flat, however well it is painted: a rich wall needs volume.

- Light falls from above, and under a lintel all is dim.
  So a chapel is cut into the wall and open above, as the rooms are (`bays.chapel`): one looks down into it.
- The higher a thing is, the less light it gets, so what counts stands low.
- What glows is seen in the deepest hollow: water, or a flame.
- One sees it from above, so an arch hides what stands further back than its ring is thick.
  A barred one is a pale ring, a dimmer one a voxel behind it, and slim dark bars right behind that.
- The engine dims a corner by blocks of four voxels.
  A cornice stands out by one, or the wall under it is dark, and a groove 3 or 7 deep is black.
- It lights every voxel by itself: a side that looks away from a lamp is dark, and an edge glints toward it.
  So relief shows even where all stone is of one tone.
- Parts stand out by 6 to 8 voxels, and hollows go in by 12 to 20.
- A roof or an arch may rise over a wall's top, and hides no more than its far edge does.
- An overlay adds to a wall and cannot dig, so what is deep needs a wall of its own (`bays.laid`).

## Bays

The eye finds what comes back in a rich thing sooner than in a plain one.
So the wall of a crypt is calm, and few things are built into it, each of them a big one (`bays.py`):

- It stands 8 voxels behind the brink of a bench (`stone.tombs`), and a torch stands on that, on a block.
- A bay is two tiles wide and holds one thing, in two or three masses.
- They are of the wall's own stone, and of bone.
  The flame of a candle is the one accent: green and violet light were too much.
- Along a wall of a crypt every third place is a bay, and a column stands in the others (`forms.bay`).
  In a cave it is every seventh, with bare rock between.
  The two walls of a room are one row, and there all come by before one comes again.
- A bay is as deep as its wall, so where the wall behind that is cut low a column stands in its stead.
- What has a tile of its own is never in a wall, such as an altar, a door, a statue or a chair.
  Who sees it there wants to use it.
- They are to the measure of the hero, whose head is 8 wide: a skull is 7.
  A big one is a giant's, and all beside it looks small.
- One sees it aslant: what stands upright and a clear outline tell it, and what lies across does not.
- Pale on dark is seen, and grey on grey is not: a chapel is dark, with a pale rim.
- Every opening is barred, shut or full, or it looks like a way out.

## Age

Age is a form placed by a rule, never a voxel by chance:

- a streak of rain under a wall's top, soot over a torch, a crack that steps down along the joints;
- lichen and moss near deep water, grass or a torch;
- moss in lumps at the foot of a damp wall;
- in the halls a flagstone may lose a corner, but no more;
- in a ruin alone strands hang from the broken top, and flagstones are cracked across or sunk.
  The broken ones lie together, where the floor turns green: with whole ones between them all over it is noise.

## A new style

1. Name it in `STYLES` of `core/architect.nox`, with what lies about in it.
2. Give it two families of colour for its floor in `FLOORS` of `kit.py`, and one for its walls in `WALLS` of `stone.py`.
3. Write how its ground is worked (as `trodden` is) and its walls (as `beds` are).
4. Write the way into a side branch of it (`mouths.py`): a dark hole with one rich mass about it, as big as the hero.
   A small door or house looks like a toy there.
5. Make it: `python3 games/avernus/art/voxels/make.py cave`.
   `voxels_test.nox` says which models it lacks.
6. Look at it lit, in a room of the game, with creatures and items on its floor.
