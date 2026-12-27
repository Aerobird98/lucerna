---
name: voxel-creature-art
description: How the voxel creatures of Avernus are made. Use when making or changing a creature, a pose, worn gear or a condition of the voxel view, and before any other voxel art.
---

# Voxel creatures

Every model of the voxel view is made by a script and never by hand, so one change to a rule reaches every model.
The scripts are in `games/avernus/art/voxels/`, and `make.py` writes the models.
The rules for the cell, the colours and the checks hold for [items](../voxel-item-art/SKILL.md) and [tiles](../voxel-tile-art/SKILL.md) too.

What matters most, in this order:

1. The silhouette is recognised at once.
2. The whole body moves, not only its limbs.
3. Nothing covers the face, the chest or the belly from the camera.
4. Colour varies inside one family.

All art is original.
A model seen elsewhere may be measured for its proportions, but it is never copied, and neither is a known character.

## The cell

- A cell is 32 voxels wide, deep and high (`kit.N`), and every frame fits in it.
- A creature faces +x.
  The camera sees the side of high y, so the near limbs are at high y.
- Feet stand on z = 0, unless the creature flies.
- A creature need not fill the cell: a goblin is 14 by 16 and 19 high, a jackal 30 long, the hero 26 high.

## Colour

- A colour is a family of `kit.FAMILIES` and a step from 0 (dark and cool) to 4 (light and warm).
  No colour comes from anywhere else, and a new family goes into `kit.py`.
- One family makes a creature: a light core, belly and face, a dark back and brow, limbs that darken downward.
- Colour runs along the body in small steps, with about 0.15 of a step of chance on each voxel.
  Where two colours meet, their voxels mix.
- One accent is enough: the eyes, the tips of the ears, the end of a tail.
  A second family may come as growth, rags or bone, in small patches.
- Every top face is graded, lighter toward the front.
  A flat dark top and a big pale slab on the back both look wrong.
- No light, shadow or outline is painted.
  The engine lights the upper edges of what stands on the ground and lays a film of shade around it.
- The far leg is darker than the near one, so the two read apart.
- A creature has a hue or a lightness that no floor has.
  A grey gnoll was lost on stone, and a green hood in grass.

## Form

- Bodies are cut boxes, never balls, with steps at right angles only.
  A trunk has flat sides, its long edges cut, and narrows to both ends.
- A limb is 2 voxels thick, 3 on a giant: a hip, a joint and a foot.
  It stands apart from the trunk, so the front shows gaps.
- A neck is 3 wide.
- An eye is one bead of colour with no white about it: a voxel, or two by two on a long head.
- A big creature needs a strong profile: a hump, a nose, a tail, slim hips.
- A thing held goes in the far hand.
  The game turns a figure as in a mirror (`turned` in `outputs/forms.nox`), so the thing never covers the face and is never behind the back.
  A thin shaft with a small heavy end reads better than a thick club.
- A flat part that lies level reads as a blanket from above, so a wing or a cloak stands up and shows its face.
- A part joins the body at a whole voxel of a face, never at a cut corner.
- A small detailed part, such as a head, lies along the grid.
  On a slant its thin parts break up and flicker from frame to frame.
- An open mouth reads from above only when the lower jaw is dark inside.
- Thin upright sticks on a head read as antennas.
- An elemental is its element with a few dark hard parts that give it edges.
- A body with no limbs is a stack of cut slices whose middle follows a wave.

## Kinds of one breed

Two kinds of a breed share a body and differ in at least two things: what they hold, the head, the cloth or the skin.
The difference must show from above and on the back, which is what the camera sees most.

## Motion

- A pose is a short tuple of numbers: lift, lean, the drop of the head, each foot, each hand.
  A table of poses makes the frames of one figure.
  It is told from the trunk outward, the thin ends last.
- Every creature has an idle, a walk and a strike, by its line in `breeds.py`.
- The idle breathes: the body lifts, the head dips, a hand or a tail sways.
  Its numbers change by one voxel at most, and `kit.standing` lets each follow the one before it.
- A walk has six poses, and the game shows three for a step.
  The trunk leans and rises with it by about 3 voxels, and opposite limbs go together.
- The foot that is in the air is the one that goes forward.
- What waves or turns is told in quarters of a turn, so that it runs on without a jolt.
- A strike has 4 to 6 poses: drawn back, on its way, there, and back again in one or two.
  The third pose is the one that hits, and `make.py` holds it for two ticks.
- One pose to draw back is enough: with more, the wound is seen before the blow.
- In the pose that hits, the body is stretched as far as it goes.
  The game throws the figure at its foe meanwhile (`LUNGE` in `outputs/poses.nox`), so no model leaves its cell for it.
- The limb that strikes shows against the ground, not against the body.
- What glides leads with its head and hands, and its lower half and rags trail behind.
- One with no limbs lies coiled at rest, and stretched out with a wave running to its tail when it moves.
- A flyer has a second figure for the ground, for flight can be taken from it.
- A creature that dies tips over in whole voxels and ends in a clean quarter turn.
  One with no legs spreads out flat (`MELTS`).
- A sleeper lies folded, a step darker, and breathes by one voxel.
  A big beast has a figure of its own for it, curled up with the head on a paw: folded as the others are it was a heap.
- A move with poses of its own is a set under its name in the line of `breeds.py`, and is named in `ACTS` of `outputs/forms.nox`: a bear rears up to roar.

## Conditions and gear

- A condition is laid on any body by one rule (`states.py`), never by a second model.
  It is told by its place first (the skin, the head, the feet), then by its form, then by its colour.
- Two conditions that undo each other take the same place and do the opposite there.
- What is worn in the game is one model for every creature (`signs.py`), so it must not depend on the size of a body.
- A mark never covers the face, and nothing sits on the crown like a hat.
- A tint is only for a condition that no worn sign tells already, and it keeps how bright each voxel is.
- Gear is the difference between the figure with the thing and the one without it (`hero.Gear`), in every pose.
- Gear on the body has the colours of the same item on the floor.

## In water

- What swims has the face of the water at `fish.WATER` in its cell.
  What is lower is seen through it, and what is higher breaks it.
- A small fish is seen from above, so its outline there tells it, with a light along the back.
- A school is one figure: its fish keep side by side and turn together, each at its own distance and beat.
  A second school in the next cell then reads as more of the same one.
- A jaw that is seen from above opens both ways, or only the snout is seen to move.
- A school that dies drifts apart, belly up and pale.

## Blows

- Blood is thrown one way: a long pool, strings of unequal length, and drops that get smaller the farther out they are.
  A round stain with a highlight reads as a heart.
- A small cross at a wound reads as a medical sign, so what flies off is drops and strings.
- The sprays of a breed are in `effects.SPRAYS`, by what it is made of.

## Making one

1. Write the parts and their numbers as a figure in a file of its own, or in the file of its kin.
2. Give it a line in `breeds.py`, and in `outputs/forms.nox` what the game must know of it.
   `python3 signs.py` prints where every head is, for `HEADS` there.
3. Make its models: `python3 games/avernus/art/voxels/make.py goblin`.
4. Look at them with `look.nox`, from all four sides, and then in the game (F6).
5. Name what is weak, mend it and look again.
6. Run `voxels_test.nox`, and see with `git status` that no other model changed.

Every frame holds to three things:

- it is one piece, joined face to face (`kit.loose` lists what is not, and `kit.trim` drops crumbs);
- it is inside the cell;
- its colours are of the families.

A real part that floats is mended at its root and not dropped.

A lesson that holds for more than one model is written here, and applied to the older models too.
