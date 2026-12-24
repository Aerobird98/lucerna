# Colours, sounds and layouts

What the game looks and sounds like, and how it lies on a screen.

## Colours and pictures

`outputs/palette.nox` holds every colour of the game: sixteen families in five steps of contrast against the black the game is drawn on.
The digit of a name is its step, and says what the colour is fit for.
Step 0 is a background, 1 a glyph or a picture (3.6 to 1), 2 text (6.2 to 1), and 3 and 4 are brighter.
No colour is written anywhere else (see the rule of colours and contrast in [CONTRIBUTING.md](../../../CONTRIBUTING.md)).

The game draws with one sheet, `sheet.png`: the font and, 8 pixels a side, the buttons of a controller.
The level, the items and the traps are drawn with the signs the font has for them, in the colours of the palette.
Such signs are a wall, a door, a flask, a sword.
`outputs/looks.nox` says which, by the name of each thing (a tile's key, a breed's, a kind's of item, a condition's).

The content and the rules know the names only, so another view of the game would bring a looks file of its own.
`looks_test.nox` fails when a thing of the content has no look.
`TILES` in `core/level.nox` holds all the rules have to say of a tile (its name, whether it blocks, burns or shines).
So a new tile is one line there and one in `outputs/looks.nox`.

The hero and the monsters stay the characters they are, as roguelikes have them.
A potion is one of four flasks and a scroll one of four, by its look, never by what it does.
The tiles stand still, though a tile can move: list it in `MOVING` of `core/level.nox`.

`art/tiles.py` draws the sheet from `art/font.png` and what is written in it, with the colours of `outputs/palette.nox`.
The font is the 8 pixel font of [Hauberk](https://github.com/munificent/hauberk), under its MIT license in `font.COPYRIGHT`, which goes with the game.
Written in it are a few signs of our own, drawn into cells the font leaves empty, and the buttons of three kinds of controller.

```
python3 games/avernus/art/tiles.py
```

A new item or trap gets its picture by being drawn there under its key; without one it stays the character it is in text.

## The voxel view

The level can also be shown built of small cubes ([the voxel module](../../../docs/voxel.md)), chosen in the menu or with F6.
It stands beside the tile view: both answer the same calls, and `outputs/views.nox` holds the one in use.

`outputs/forms.nox` says which model of `voxels/` stands for a name, as `outputs/looks.nox` does for the signs.
A model is a file under the name of its thing, so a new thing brings a file and mostly no line.
`voxels_test.nox` fails when a thing of the content has no model.
`outputs/voxels.nox` says what depends on what is around:

- a figure is on its cell at once and makes the step there (`outputs/poses.nox`);
- whoever strikes, throws, shoots or casts (the event `aims`) makes its strike;
- whoever is hit blazes, is thrown back and bleeds away from the blow (`outputs/wounds.nox`);
- what flies, bursts, howls or is noticed shows as models for a moment (`outputs/happens.nox`, kept in the air by `outputs/passing.nox`);
- the turns wait as long as the signs of the tile view would show, so a game goes the same in both;
- whoever has a condition for a while wears it about the head, the body or the feet (`WORN` of `outputs/forms.nox`);
- the hero is seen in what it wears, holds and has on its back (`voxels/gear/`, laid over its figure in every pose);
- a condition of the skin colours it (`SKIN`);
- what hides whoever is on it is cut low, by `LOW` of `outputs/forms.nox`: a door, a chair, a barrel, a cage;
- one too big for that (`BROAD`) shoves the chair into a corner, and presses the barrel apart;
- whoever is on a chair or an altar stands on top, and in water sinks in, by `RISES` of `outputs/forms.nox`;
- a wall shows its faces where the ground beside it is open;
- a wall before open ground is cut low, so that it hides nobody, and so is a door with someone behind it;
- a bridge leads to where there is ground to walk on;
- moss, reeds and foam gather along the edge of a floor by what is beside it.

The models are made by scripts (Python with numpy), and always the same, so git tells which ones a change reached:

```
python3 games/avernus/art/voxels/make.py goblin
```

That makes those with the word in their name, and with no word all.
`art/voxels/look.nox` shows some as the game draws them.
How a creature, an item and a tile are drawn is in the [skills](../art/voxels/.claude/skills/voxel-creature-art/SKILL.md) beside them, which Claude Code reads too.

## Sounds

What happens is heard: blows, doors, potions, bolts, traps, the stairs, a secret found, a deed done, the end.
`SOUNDS` of `outputs/sounds.nox` names each (`hit`, `door`, `alarm`...) with its file in `sounds/` and how loud it plays.
An event of that name plays it (`game->happen("door", actor, nil)`, see `core/events.nox`).
So a silent event gets a sound by a line in `SOUNDS` under its name.
It plays if it is the hero's doing or in sight.

How loud they are is the player's choice (`sounds.LOUD`: all, the sounds, the music, in percent), kept with the others.

The files are made by a script, not recorded.
Each sound is a few lines of square waves, triangle waves and noise in `art/sounds.py`, as an old sound chip would play them.
After a change there:

```
python3 games/avernus/art/sounds.py
```

## Layouts and controllers

Avernus lays its screen out by the room there is, and by two things in data (`INPUTS` in `outputs/layout.nox`).
What it is played with: keys and a mouse, or a finger.
A finger has lines three rows tall to choose from, big buttons with pictures, and screens that take the whole grid.

And the shape of the grid: wide or upright.
Wide has the hero and the monsters in sight in a column left of the map (and the finger's buttons right of it).
Upright has them above the map side by side and the commands under it.
Every one of the four shows the same parts, drawn by the same code (`status`, `heroPart`, `sighted`, `told` and the commands in `outputs/side.nox`).

A shape is a grid of tracks around the map, as a page's grid is in a browser.
It only says which parts go in which.
There is a column left of the map and one right of it, columns in the head above it, and the foot under it.

No size of a layout is set by hand.
A part says the fewest rows it looks right in and the most it has use for (`needs`).
The map says the fewest cells it is worth showing in.
From these come the rows of every track and the smallest grid a shape can be laid out on (`measured`).
That is the smallest the window can be made.

Of the cells a grid has over that, the left column and the head take a share (`SHARE`).
They take it until they have all they have use for.
The map takes the rest.
A new part is a name in a track, its rows in `needs` and its drawing in `column`.

`screens_test.nox` proves it on grids of many sizes, from the smallest of each shape to the screens of phones and wide monitors.
It is a test like the others.
It draws every screen on each grid, and the engine fails it if anything is written off the grid or one text over another.
The grids and the screens are lists at its top.

The grid is counted from the window, or from the screen of a phone, by `screen.display()`.
It has as many cells as fit, at the size the input likes or smaller where its smallest layout would not fit else.
Making the window another size, or turning the phone, lays everything out again, and the shape follows: wider than tall is wide, else upright.

Nothing is ever off the grid.
A screen is moved onto it, and a list has pages of as many lines as there are rows.
A screen taller than the grid follows the line chosen.
F3, or the line of the menu, changes what it is played with anywhere, and the choice is kept.

A controller plays all of it.
On the map the left stick and the D-pad walk, the right stick looks around, and the commands have their buttons (`pad` in `bindings.DEFAULTS`).

| Button | On the map |
| --- | --- |
| A | Acts. |
| X | Explores. |
| Y | The pack. |
| RB | The next monster. |
| A press of the left stick | Waits a turn. |
| LT, RT | The moves kept ready. |
| Start | The menu. |
| View | The messages. |

In the screens A takes a line, B goes back, and LB and RB turn the pages.
The buttons can be others, as the keys can; the sticks stay what they are.
The help lists every command as a line to choose, so those without a button are two presses away.
The hints beside the lines follow what was used last.
That is the key, the picture of the controller's button (tiles of the sheet, `widgets.GLYPHS`), or nothing after a tap.

A controller's buttons show as it marks them: Xbox, PlayStation or Nintendo.
