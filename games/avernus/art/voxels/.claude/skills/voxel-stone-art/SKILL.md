---
name: voxel-stone-art
description: How the voxel floors, walls, dripstones and boulders of Avernus are made. Use when making or changing a floor, wall, doorway, niche, low wall, dripstone, flowstone, rimstone pool or boulder, or a whole style (halls, crypt, cave, ruin) of the voxel view.
---

# Voxel stone

Floors and walls are most of what one sees, and they tell in what part of a level one is.
Read [the tiles' rules](../voxel-tile-art/SKILL.md) first.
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
- A wall is full at the back, also over a door: what is cut there shows on its top as a dent.
- A wall that open ground touches only at a corner is a nook: the faces beside it go on into it until they meet.

## Depth

A face is a function: it tells of every place how deep the stone begins there, how light it is and of which family.
What is told within two voxels of its plane looks flat, however well it is painted: a rich wall needs volume.

- Light falls from above, and under a lintel all is dim.
  So a chapel is cut into the wall and open above, as the rooms are (`bays.chapel`): one looks down into it.
- The higher a thing is, the less light it gets, so what counts stands low.
- What glows is seen in the deepest hollow: water, or a flame.
- One sees it from above, so an arch hides what stands further back than its ring is thick.
  A barred one is a pale ring, a dimmer one a voxel behind it, and slim dark bars right behind that.
- The engine tells light and shade by blocks of four voxels.
  A cornice stands out by one, or the wall under it is dark, and a groove 3 or 7 deep is black.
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
- What has a tile of its own is never in a wall, such as an altar, a door, a statue or a chair.
  Who sees it there wants to use it.
- They are to the measure of the hero, whose head is 8 wide: a skull is 7.
  A big one is a giant's, and all beside it looks small.
- One sees it aslant: what stands upright and a clear outline tell it, and what lies across does not.
- Pale on dark is seen, and grey on grey is not: a chapel is dark, with a pale rim.
- Every opening is barred, shut or full, or it looks like a way out.

## Dripstones and boulders

A rock with ground on three sides in a cave is a dripstone (`stone.GROWN`), or a boulder by the grass, which wants light (`stone.BOULDERS`).
The level says so (`architect.weather`).
Nothing green is under a dripstone, or at its foot.

The shape of a dripstone tells how the drops came, [computed](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC12557760/) and [seen](https://nckri.org/caves/formations):

| Drops | Shape |
| --- | --- |
| seldom | a candle, as wide all the way down |
| often | a cone, steeper toward the floor |
| in many places at once | a dome |
| from high up, now more and now fewer | a pile of plates, the widest at the bottom |
| over a small round | a flat top, half as wide as its foot, for a torch |

- It is laid of growths as the rock is of beds, 3 to 8 voxels thick, none quite round or in the middle.
- Its tip is rounded in steps of two voxels: in steps of one it is a heap of crumbs.
- It has the brown of the rock, paler toward the tip, where the stone is youngest.
  Pale all over it was salt, and brown all over it was lost before the floor.
- Up to four stand on a cell, the tallest as high as a statue, and slim.
- The floor runs on under it: a mat would be a plinth.

What water lays down elsewhere is of the same stone, and paler than the rock (`grotto.py`):

- Pools lie in steps, each behind a rim that hangs over in bows, two a tile and seldom as wide as each other.
  The rim is the palest thing there, and folds hang from it.
- Each step has models of its own, at its true height.
  One set that the game raises has gaps between the steps.
- The level says on which step a pool lies: worked out from what is known, it would change as one explores.
- Water runs over through a gap in the rim, as high as the pool.
  Laid on top of the rim it was a clip of glass.
- A fall of flowstone is sheet before sheet of round folds, each lower than the one behind, in a hollow of the wall.
  Without the hollow it was rubble, for the rock stands as far out.
- Its shoulders are rounded in two steps of a voxel: flat they were crates, and as balls mushrooms.

A boulder is two blocks of the walls' rock, a broad one and a higher one:

- Each has two or three beds, the last of them shorter at one end, and corners broken off in steps of two voxels.
- It is broader than high: a slim one with a green top is a tree.
- What is level is light and the sides are dark, or it is lost in the turf.
- Moss lies on each block in one patch, and hangs over the brink.
  On every ledge it was a striped cake, and over a whole side a bush.

## What a beast leaves

- The strokes of claws are cut into one smooth slab that the beast has rubbed bare (`lairs.claws`): across beds of rock nobody sees them.
  They are as deep as wide, dark within, and pale along one edge.
- Of a wall cut low notches in its brink are left of them.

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
4. Make it: `python3 games/avernus/art/voxels/make.py cave`.
   `voxels_test.nox` says which models it lacks.
5. Look at it lit, in a room of the game, with creatures and items on its floor.
