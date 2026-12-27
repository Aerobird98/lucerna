---
name: small-sign-art
description: How the 8 by 8 signs of Avernus's tile view are looked over and drawn. Use when making, changing or reviewing a sign, letter or colour of a creature, item, tile, trap or icon in the tile view.
---

# Small signs

A sign is 8 by 8 pixels in one colour, and the tile view has nothing else to say what a thing is.
The signs are the font's, after Hauberk, and a few of our own that `tiles.py` draws into its empty cells.
Which thing has which sign and colour is in `outputs/looks.nox`.

## Hauberk first

The user's rule: a sign taken from Hauberk stays, and we draw only what Hauberk does not have.

1. Look the thing up in Hauberk's source: `lib/src/content/tiles.dart` for tiles, `lib/src/content/item/` for items.
2. If Hauberk has the thing, it has Hauberk's sign, even where another drawing would read better.
3. If it does not, look for a sign that means nearly the same: its candle, brazier, low wall, helm and shield are still unused.
4. Only then draw one of our own.
   Never borrow the sign of something else: gloves and boots once stood for herbs.

## In Hauberk's hand

A new sign stands beside Hauberk's, so it is built as they are.

- Its pictures are solid: half of them light 17 to 25 pixels, and 22 is the middle.
- A plant follows its trees: a crown up to 7 wide, with a hole or two of one pixel.
  Under it are a stem of 1 and a foot of 3, on the seventh row.
  Herbs drawn in lines of one pixel looked foreign beside them.
- Detail is a hole in the mass, not a line round it.

## What matters most

1. **The shape names the thing, and the colour only its kind.**
   Torchlight turns green to gold and violet to white, and what is remembered is grey.
   So two things a player treats otherwise need two shapes.
2. **A sign stands for one thing.**
   A cobweb for "explore" tells nothing.
3. **Letters are creatures, and pictures are all else.**
   The statue's P is Hauberk's, and the one exception.
4. **One mark carries it.**
   Find the one part that names the thing (a keyhole, the gap under a floating cap) and draw it too big.
   Then take away every pixel that does not help it.
5. **The outline is read first**, so it differs from its neighbours' before anything inside does.
6. **It is judged at the size it is played at**, among others, in torchlight and in grey.
   A sign that is only good enlarged is not good.

## The cell

- The drawing is 7 by 7 from the top left, and the last row and column stay empty, so that neighbours do not touch.
  Only a ground (a wall, water) fills the cell.
- A body is 2 pixels thick or solid, as the letters are.
  A line of 1 pixel is for what is thin: a string, a stem, a shaft.
- A gap inside is at least 1 pixel wide and 2 tall, or it closes at this size.
- An upright thing is symmetric about the fourth column.
- What is long lies from the lower left to the upper right, with its head at the top.
  The head is what tells one from another there: a guard, a point, a spark.
- No chequered shading: in one colour it reads as noise.
  It is kept for the wall, whose texture it is.
- A picture lights 15 to 30 pixels, a slanted line 9 to 15, and what blocks the way up to 40.
  Fewer is a speck of the floor.

## Families

What belongs together shares a build, and one feature of it changes.

| Family | What it shares | What changes |
| --- | --- | --- |
| Mushrooms | A cap over a stem. | The cap: apart from its stem, spotted, with rays. |
| Herbs | A stem on a foot, and no cap. | How it grows: waves, umbels, storeys, a curl. |
| Weapons | The slant. | The head. |
| Flasks | A lip and a neck. | The belly. The shape never tells what a potion does. |
| What is locked | The shape of what is open. | A keyhole in the middle. |
| Goblins | The letter g. | What it wears in the two rows over the letter. |

## Letters

- A creature has the first letter of its English name, a capital if it is big.
- If that is taken or too alike, take the letter that looks like the creature: a spider is an x, for its legs.
- Pairs this font draws alike: b h, c o, e o, g s, g y.
- And of its capitals: B D O R, G B O S, H N K R.
- Kinds of one people share a letter.
  If they fight in different ways, a mark on the letter tells them apart as well as the colour.

## Colours

- A colour is one of `outputs/palette.nox`, of step 1 or more, and 2 or more for what is looked for.
- What grows from a thing has its colour: pods have their herb's.
  Pale steps are all alike, so step 4 is not for telling things apart.
- One in twelve men does not tell red from green, so such a pair needs two shapes or two brightnesses.

## Looking the signs over

```
python3 games/avernus/art/signs.py sheet now.png
python3 games/avernus/art/signs.py near
```

1. Look at the sheet: every sign large, at the size of the game and in the grey of memory.
   Cover the names and say what each is.
2. Read the pairs `near` finds.
   Two shapes under 0.27 apart are easy to take for each other: a trap and a flask had 0.23.
   A plain cap on a stem is 0.19 from the shrub, so every mushroom needs a mark of its own.
   Colours under 12 apart are, too, or under 8 for the red-green blind.
3. Weigh each by how often the two meet and by what a mistake costs.
   A pair that never shares a level can stay.
4. Look at a real screen, for the light changes every colour.

## Drawing a new one

1. Say in one sentence what names the thing.
   Look at its voxel model: the two views show one thing.
2. Draw two or three that differ in idea, not in a pixel, into a trial file.
3. `signs.py trial TRIAL.json OUT.png` sets them beside today's, and `signs.py near TRIAL.json` measures the first of each.
4. Put them into a copy of the game and take a picture before and after.
5. The user picks, from the picture.
   No sign of the game changes before that.
6. What is picked goes into `SIGNS` of `tiles.py` under an empty cell, and its character into `looks.nox`.
   A cell is never that of a letter: `looks_test.nox` checks it.

## What the user chose

- Hauberk's signs stay, also for the statue, the bows, the flasks, the meat, the hero and the goblins: other drawings were offered and not taken.
- Stairs are the sign `>` with no ground, doors and the fire stay as they are, and signs do not move.
- Potions keep four flasks and scrolls four rolls, by their look.
- An icon is a picture of the font where it has a fitting one.
