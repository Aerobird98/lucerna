# The voxel view

How the level is shown built of small cubes, by [the voxel module](../../../docs/voxel.md) of the engine.

## What a thing looks like

`outputs/forms.nox` says which model of `voxels/` stands for a name, as `outputs/looks.nox` does for the signs.
A model is a file under the name of its thing, so a new thing brings a file and mostly no line.
What the name of a tile does not tell is a word in its table `TILES`.
`voxels_test.nox` fails when a thing of the content has no model.

## In what style it is built

A level is cut into parts, each in [a style](dungeon.md) of its own: halls, a crypt, a cave or a ruin.
The layer `style` of the world tells that of every cell.
What is `built` in the table `TILES` has models for every style, in a folder of its name: floors, walls, doors, lights, side branches.
A door that is locked is the same everywhere, for that is to be known at a glance.
A new style brings a folder of models, and `voxels_test.nox` says which are missing.

The water of each style has a colour (`WATERS`), which runs into that of the next and lies on all that is in it.
Pads and reeds are met only in the styles that have light for them (`only`).

## What lies beside what

`outputs/beside.nox` says which models lie on a cell, by what lies beside it:

- tables, barrels, puddles, turf, burnt ground and stepping stones go on into their like, and chairs side by side are a bench (`joins`, `leads`);
- a rim goes round corners too (`nooks`);
- where four cells of mud meet a pool stands here and there, or a dry back, over all four of them (`heaves`);
- a chair alone looks at the table beside it, a chest and a statue at the open ground (`faces`);
- what ran out of a barrel is a puddle that shows the floor, and every other water has a bed;
- a wall has a face at open ground and at a wall cut low, and goes on around a corner of that (`nook`);
- the niche of a torch, the strokes of claws and a hole are cut into every face of a wall;
- what is built into a crypt's wall takes two cells of its front, and before the wall between stand columns (`bay`);
- where a door or such a bay ends at a lower wall, the pale line of the top is laid over it (`brink`);
- it is built in the style of the ground behind it, or else of that before it (`style`);
- a sill lies where the floors of two styles meet (`bounds`);
- a wall before open ground is cut low, so that it hides nobody, and so is the rock behind it;
- a rock that stands free lies on the floor, a boulder on turf, and nothing grows at the foot of a dripstone (`on`, `bare`);
- a door is cut low with its wall, and with someone behind it;
- it has a face at each side whose ground is known, and elsewhere as much of one as its wall has (`nooks`);
- rock goes down into a chasm under all that is beside it;
- a cobweb hangs on the wall behind it, or in the corner of two;
- lichen and moss grow on a wall near deep water or grass, and a few bricks lie at the foot of a dry one;
- a water runs out in shallows at the land on its sides and about its corners, and reeds stand along it here and there;
- a cave's pool goes on into those no lower, else spills over a rim, and stands in that below or on the floor (`on`);
- the threads of glow-worms leave the water under them as it is (`hangs`);
- a torch stands right on a low wall, and a drop ends on the face of its water (`atop`);
- moss gathers under every light, and small lights or moths about it;
- reeds, flowers, corals and weeds come in groves, and mist in a chasm (`bears`, `runs`);
- what hides whoever is on it is cut low or trodden down, and so is what burns (`low`);
- one too big for that (`BROAD`) shoves the chair into a corner, and presses the barrel apart (`shoved`);
- whoever stands or goes does so on the ground laid there (`firm`): a seat, a step, the bed of a water;
- whoever swims is in the water to the `NECK`, and a thing there floats (`swims`).

All of these are only to be seen: the game knows of none, so the tile view and the text say nothing of them.
What lies on a cell is kept, and worked out again only when something near it changes.
`beside_test.nox` draws a piece of a level for each and asks what lies there.

## What stands in the light

The lamps are the game's: torches, fires, and the hero's, which goes along.
What is not known lets no light through.
Furniture, rocks, rubble, mushrooms, figures and items cast a shade (`casts`).
The ground, walls and plants do not.

## What stirs the water

Water mirrors what stands about it.
Whatever touches it makes the same ring, as strong as `rings` in `TILES` says:

- whoever comes into it on foot or swimming, unless they float, when their step is done;
- an item that falls into it;
- a drop from the roof, over and over on one cell (`drop`);
- a splash, the strongest, which throws up a crown of water too.

Of those begun on a cell at once only the strongest runs.
`outputs/passing.nox` keeps them, and none is made where the hero does not see.

## No pattern shows

A level is thousands of cells of a few models, and the eye finds at once what comes back.
So `TILES` says how a tile varies, and `forms.nox` tells it by the place of the cell, always the same there:

- it has a few models (`many`), and each may lie in some ways (`ways`), turned and as in a mirror;
- no two cells side by side have the same model or lie the same way, if there are enough of them;
- an item lies in one of two ways, both with its front to be seen;
- a hue or a kind of plant (`runs`) runs on over many cells;
- what draws the eye lies on few cells (`bears`), such as a chipped corner or a glint on the water;
- bays, statues, dripstones and boulders near each other take turns (`bay`, `apart`);
- creatures met often have several coats (`COATS`), and at first look to either side.

`voxels_test.nox` fails when a tile lies like the one beside it, or comes back at one distance over and over.

## What colour the dark has

Where no lamp reaches it is the blue of night on the first level.
With every level down it has more of the hue of wine (`DARK`).
A flooded or an overgrown level goes half-way to a colour of its own (`MOODS`), and what is remembered has the same hue.
All are as bright, so no level is harder to see.

## Who is on it

`outputs/voxels.nox` puts them into the picture, and `outputs/figures.nox` says how each stands there:

- a figure is on its cell at once and slides there (`outputs/poses.nox`) in half a round of its walk, or stiffly if hurled;
- whoever hunts the hero looks at it, and all others look the way they last went;
- whoever is in a wall leans out of it, where the ground beside it is open (`leans`);
- a figure turns as in a mirror, so what it holds never covers its face and is never behind its back;
- whoever strikes, throws, shoots or casts (the event `aims`) makes its strike once it is there, and throws itself at one beside it;
- whoever is hit blazes as the blow lands, is thrown back and bleeds away from it (`outputs/wounds.nox`);
- some moves have poses of their own (`ACTS`), such as a bear's roar, and one asleep lies as its breed does;
- what flies, bursts, howls or is noticed shows as models for a moment (`outputs/happens.nox`, kept in the air by `outputs/passing.nox`);
- the turns wait as long as the signs of the tile view would show, so a game goes the same in both;
- whoever has a condition for a while wears it about the head, the body or the feet (`WORN` of `outputs/forms.nox`);
- the hero is seen in what it wears, holds and has on its back (`voxels/gear/`, laid over its figure in every pose);
- a condition of the skin colours it (`SKIN`);
- one arrow, knife, spear or stone lies as it flew, and a few of them are a bundle;
- a fire amid others is a blaze.

## The models

The models are made by scripts (Python with numpy), and always the same, so git tells which ones a change reached.
CI makes them all anew and fails when one is other than its script says.

```
python3 games/avernus/art/voxels/make.py goblin
```

That makes those with the word in their name, without one all.
`art/voxels/look.nox` shows some as the game draws them.
How a creature, an item and a tile are drawn is in the [skills](../art/voxels/.claude/skills/voxel-creature-art/SKILL.md) beside them, which Claude Code reads too.
