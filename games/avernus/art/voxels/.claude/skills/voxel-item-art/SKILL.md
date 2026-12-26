---
name: voxel-item-art
description: How the voxel items of Avernus are made. Use when making or changing a weapon, armour, potion, scroll, staff, wand, ring, key, food or missile of the voxel view.
---

# Voxel items

An item looks as if the hand that made the creatures made it too.
Read [the creatures' rules](../voxel-creature-art/SKILL.md) first: the cell, the colours and the checks are the same.
Items are in `items.py`, by the names the game has for them, and what flies is in `effects.py`.

## What matters most

1. **It fits.**
   An item is sized by whom it belongs to: a sword is 20 high and a staff 26, as high as the hero.
   What lies there of a creature is as large as it was on the creature.
2. **It is known by its silhouette**, at the size it has in a room and from above.
3. **It is as thick as a creature.**
   The main part is 4 to 5 wide and 2 to 3 thick, and a haft is 3 thick.
   Anything thinner than a limb reads as a scratch.
4. **It has volume.**
   A blade has a ridge that stands out and a head has a block round the haft.
   A flat card made thicker afterwards never looks right.
5. **The part that names it is too big**: the head of an axe, the bow of a key, the stone of a ring.
6. **It is straight.**
   A thin thing that leans breaks into steps and looks crooked.
7. **It rests for a reason**: a sword driven into the floor, a roll come loose, armour on a stand.
8. **It has few parts, and clean ones.**
   A detail earns its place when it changes the silhouette or tells the material.
9. **It lives where it can**: a flame licks, a gem glows, bubbles climb.

## Form

- An item stands on z = 0 in the middle of the cell, as one piece.
  One that lies flat reads as a blanket.
- The game lays it as it is made or as in a mirror, and the same two sides of it show.
- A bundle is two or three of the thing, of unequal height, held by a tie, a quiver or a block.
  One alone of what is thrown or shot lies on the floor as it flew: `make.py` makes it of its flight.
- A string or a cord steps from face to face and never by a corner.
- A small item (a ring, a wand, a potion) is drawn half as large again (`items.larger`).
- A bottle is a shell of glass one voxel thick, seen through as water is.
  The liquid stands in it up to its level, lighter on top, and the rest of the bottle is empty.
- A scroll lies: a fat roll with a knob at each end, its last turn run out with lines of writing.
- The head of a staff or a wand is a silhouette of its own: a crook, two horns, a star, an orb in a ring.
- A ring is a slim hoop and one stone, whose form tells the kind as much as its colour.
  A mark of a few voxels on it reads as a letter.

## What is worn

- Armour shares one plan: a plain chest piece on a stand, with a short sleeve from each shoulder and a dark hole for the neck.
  The knob of the stand's post shows in the dark hole for the neck, or from afar it is a cup on a stem.
- A kind is told by few marks: a belt and a seam, rows of scales, two broad steel plates with rivets.
  The plates stand out in relief, for thin bands of another colour read as a striped jumper.
- A robe is cloth: it has no stand, falls to the floor and has a sash and a hood.
- Two armours that are both grey differ in family, not only in step.
- A thing in the hand is drawn again, plainer, for it is seen at every angle (`hero.WEAPONS`).
  Its colours are those of the item, so what is picked up is known again.
- What stands at a slant in a hand is told in its own space, voxel by voxel, so that it has no holes.
- What is thrown or shot has a model for its flight, point first and a little larger.

## Colour

- Iron is slate, wood gold, leather dark rust, parchment bone, and glass pale dusk.
- What the game tells by what a thing seems made of is one shape with a family and a step.
  So a new potion is a word in `FLASKS` and a line in `LIQUID`, a new gem a line in `GEMS`.
- Colour runs along the length of a long part.
- Age comes from the material: rust where iron sits, a pale band where hands hold, a torn corner.
  A bright patch reads as a badge, and a nick in a blade as a broken weapon.
- Every voxel that differs from its neighbour has a reason, and one that has none is noise.

## Making one

1. Write the builder in `items.py` and name it in `THINGS`.
2. Make it: `python3 games/avernus/art/voxels/make.py items/sword`.
3. Look at it with `look.nox` beside `creatures/hero-idle`, for the hero is the measure.
4. Look at it in the game, on the floor of a room.
   One that cannot be told there is made again, simpler.
