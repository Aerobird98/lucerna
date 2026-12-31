---
name: small-sign-art
description: How the 8 by 8 signs of Avernus's tile view are looked over and drawn. Use when making, changing or reviewing a sign, letter or colour of a creature, item, tile, trap or icon in the tile view.
---

# Small signs

A sign is 8 by 8 pixels in one colour, and the tile view has nothing else to say what a thing is.
The signs are the font's, after Hauberk, and a few of our own that `tiles.py` draws into cells the game has no use for.
Which thing has which sign and colour is in `outputs/looks.nox`.

## Hauberk first

The user's rule: a sign taken from Hauberk stays, and we draw only what Hauberk does not have.

1. Look the thing up in Hauberk's source: `lib/src/content/tiles.dart` for tiles, `lib/src/content/item/` for items.
2. If Hauberk has the thing, it has Hauberk's sign, even where another drawing would read better.
3. If it does not, look for a sign that means nearly the same: its candle, low wall, helm and shield are still unused.
4. Only then draw one of our own.
   Never borrow the sign of something else: gloves and boots once stood for herbs.

## In Hauberk's hand

A new sign stands beside Hauberk's, so it is built as they are.

- Its pictures are solid: half of them light 17 to 25 pixels, and 22 is the middle.
- A plant is a foot, a stem and a crown, as its trees are.
  The foot is 3 wide on the seventh row, the stem 1, and both always stand in the same place.
  Only the crown is free, up to 7 wide, and it names the plant.
- What has no root has no foot: a cap that floats, a puffball that lies.
- Detail is a hole in the mass, not a line round it.

## What matters most

1. **The shape names the thing, and the colour only its kind.**
   Torchlight turns green to gold and violet to white, and what is remembered is grey.
   So two things a player treats otherwise need two shapes.
   What is treated the same needs none of its own: deep water under glowing worms is water.
2. **A sign stands for one thing**, and for what it does in other games of the kind.
   A cobweb for "explore" tells nothing, and `$` for gold that cannot be taken misleads.
   Nor is it a sign that stands over someone when something happens (`OVER` in `outputs/sights.nox`).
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
- What is in a wall is the wall's own sign and ground with that cut into its middle, as a torch and a hole are.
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
- If that is taken or too alike, take the letter that looks like the creature.
  A spider is an x, for its legs, and a bat a v, for its wings.
- Pairs this font draws alike: b h, c o, e o, g s, g y.
- And of its capitals: B D O R, G B O S, H N K R.
- Kinds of one people share a letter.
  If they fight in different ways, a mark on the letter tells them apart as well as the colour.

## Colours

- A colour is one of `outputs/palette.nox`, of step 1 or more, and 2 or more for what is looked for.
- What grows from a thing has its colour: pods have their herb's.
  Pale steps are all alike, so step 4 is not for telling things apart.
- One in twelve men does not tell red from green, so such a pair needs two shapes or two brightnesses.

## How busy a sign may be

`signs.py weigh` gives a sign's outline squared, over 4 pi times its pixels.
Reading research found that the higher this is, the harder a letter is to tell.

- A disc has 1, and half of Hauberk's pictures have 3.7 to 7.7.
- One in ten has more than 11.6, and there a new sign has to stop.
- A new sign is 0.30 or more from every other, so that there is room to spare over the 0.27 of `near`.

## The sieve

As only the crown of a plant is free, a machine can look at every plant there is.
`signs.py sieve OUT.png` goes through all 1,048,576 crowns in half a minute.
It drops what is thin, busy, in pieces or near a sign of the game, and draws the 72 least alike of the rest.

- The machine sorts, and a person says what a shape looks like.
- Use it for a new herb, or when every sketch ends up like the last one.
- Another family can have one too, once all but one part of it is fixed.
- Shrinking a voxel model to 7 pixels does not work: it gives a blot.
  Take from the model only what names the thing.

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
   For a plant, look at the sieve first.
3. `signs.py trial TRIAL.json OUT.png` sets them beside today's, and `signs.py weigh TRIAL.json` measures them all.
4. Put them into a copy of the game and take a picture before and after.
5. Show it without its name to somebody who has not seen it, if there is anybody, and ask what it is.
6. The user picks, from the picture.
   No sign changes before that, and nothing new comes with one the user has not seen, not even a mark on the floor.
7. What is picked goes into `SIGNS` of `tiles.py`, and its character into `looks.nox`.
   Its cell is an empty one of the font, or that of a sign that the game does not use (`UNUSED`).
   It is none of the lines of the frames, 179 to 218.
   A cell is never that of a letter: `looks_test.nox` checks it.

## What the user chose

- Hauberk's signs stay, also for the statue, the bows, the flasks, the meat, the hero and the goblins: other drawings were offered and not taken.
- The triangle stays the trap's, though it is a tree in Hauberk.
- Stairs are the sign `>` with no ground, doors and the fire stay as they are, and signs do not move.
- Potions keep four flasks and scrolls four rolls, by their look.
- An icon is a picture of the font where it has a fitting one.
