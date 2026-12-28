---
name: voxel-cave-art
description: How what grew in the voxel caves of Avernus, and what beasts leave there, is made. Use when making or changing a dripstone, boulder, rimstone pool, glow-worm or den of the voxel view.
---

# Voxel caves

A cave is known by what grew in it: water lays stone down, and beasts leave their marks.
Read [the rules for floors and walls](../voxel-stone-art/SKILL.md) first.

- The level says what a rock has become and on which step a pool lies (`architect.weather`, `level.DECOR`), and the view only shows it.
  Worked out from what is known, it would change as one explores.
- The rock of a cave is brown, and what water has laid down in it is the same stone, but paler.

## Dripstones

A rock with ground on three sides is a dripstone (`stone.GROWN`), or by the grass, which wants light, a boulder.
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
- It is paler toward the tip, where the stone is youngest.
  Pale all over it was salt, and brown all over it was lost before the floor.
- Up to four stand on a cell, the tallest as high as a statue, and slim.
- The floor runs on under it: a mat would be a plinth.

## Pools

- Pools lie in steps (`grotto.py`), each behind a rim that hangs over in bows, two a tile and seldom as wide as each other.
  The rim is the palest thing there, and folds hang from it.
- Each step has models of its own, at its true height.
  One set that the game raises has gaps between the steps.
- A pool stands in the one below it, and the lowest on the floor, which the game lays under it (`on` in `forms.nox`).
  So its model has nothing before its rim: a foot there was a brown plate, as straight as the tile.
  And no water lies lower than the floor, for that would hide it: the rim dams it up.
- The rim runs round every corner, also one between two sides where the pool goes on (`-nook`).
  A post there was a stake in the water.
- Water runs over through a gap in the rim, as high as the pool, and falls to the ground: not everywhere is a lower pool.
  Laid on top of the rim it was a clip of glass.
  It is solid there, so it is made in the colour that the game gives the water of a cave.
- Glow-worms are threads with drops on them, over a lake that stays what it is (`hangs`).
  They have no upper end: they fade there into gaps, are brightest where they end, and lie in the water as spots of light.

## Boulders

A boulder (`stone.BOULDERS`) is two blocks of the walls' rock, a broad one and a higher one:

- Each has two or three beds, the last of them shorter at one end, and corners broken off in steps of two voxels.
- It is broader than high: a slim one with a green top is a tree.
- What is level is light and the sides are dark, or it is lost in the turf.
- Moss lies on each block in one patch, and hangs over the brink.
  On every ledge it was a striped cake, and over a whole side a bush.

## What a beast leaves

- The strokes of claws are cut into one smooth slab that the beast has rubbed bare (`lairs.claws`): across beds of rock nobody sees them.
  They are as deep as wide, dark within, and pale along one edge.
- What a beast did to the rock is at every open side of it, and the rock is a cave's, whatever is built beside it.
- Of a wall cut low notches in its brink are left of them.
- A hole gnawed through the rock (`lairs.hole`) is round, dark within, with a pale lip that is broken here and there.
  Of a wall cut low a pit is left of it.
- A bed is a dark hollow in a mound of hay, with a few stalks: an even ring is a wreath.
- Bones lie about a den.
