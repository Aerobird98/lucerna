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

The herbs, the glowing fungus, the locked chest and two icons are our own signs, for the font has none.
The pods of a herb have its colour.

The hero and the monsters stay the characters they are, as roguelikes have them.
A potion is one of four flasks and a scroll one of four, by its look, never by what it does.
The tiles stand still, though a tile can move: list it in `MOVING` of `core/level.nox`.

`art/tiles.py` draws the sheet from `art/font.png` and what is written in it, with the colours of `outputs/palette.nox`.
The font is the 8 pixel font of [Hauberk](https://github.com/munificent/hauberk), under its MIT license in `font.COPYRIGHT`, which goes with the game.
Written in it are the signs of our own, in cells the game has no use for, and the buttons of three kinds of controller.

```
python3 games/avernus/art/tiles.py
```

`art/signs.py` shows every sign on one sheet and finds those too alike.
How a sign is drawn and looked over is in the [skill](../art/.claude/skills/small-sign-art/SKILL.md) beside it.

A new item or trap gets its picture by being drawn there under its key; without one it stays the character it is in text.

## The voxel view

The level can also be shown built of small cubes, chosen in the menu or with F6: see [the voxel view](voxels.md).
It stands beside the tile view: both answer the same calls, and `outputs/views.nox` holds the one in use.
The level behind the title always shows in the tile view, in signs of the font as the title is written.

## Sounds

What happens is heard: blows, doors, bolts, traps, a secret found, the end.
`SOUNDS` of `outputs/sounds.nox` names each (`hit`, `door`, `alarm`...) with its file in `sounds/` and how loud it plays.
An event of that name plays it (`game->happen("door", actor, nil)`, see `core/events.nox`).
So a silent event gets a sound by a line in `SOUNDS` under its name.
It plays if it is the hero's doing or in sight.

Under them the place is heard: `PLACES` mixes the loops of a mood, and fire and deep water join them when near.
With little life left the hero's heart beats, and the frames flare up with it (`sounds.beat`, `widgets.edge`).
All of it is in one scale and sinks with the depth, a semitone a level: the last is a pure fifth under the first.
What a small creature does sounds a fourth higher, and what a big one does a fifth lower.

How loud they are is the player's choice (`sounds.LOUD`, in percent), kept with the others.

The files are made by a script, not recorded, on a sound chip like that of the consoles of 1985.
Effects, places and tunes are notes in `art/sounds/`, and all the music is one theme.
After a change there:

```
python3 games/avernus/art/sounds/make.py [part of a name]
python3 games/avernus/art/sounds/measure.py [part of a name]
```

The second puts the numbers of each beside those of professional games.
How a sound is made, and why so, is in the [skill](../art/sounds/.claude/skills/chip-sound-art/SKILL.md) beside them.

## Layouts and controllers

Avernus lays its screen out by the room there is, and by two things in data (`INPUTS` in `outputs/layout.nox`).
What it is played with: keys and a mouse, or a finger.
A finger has lines three rows tall to choose from, and big buttons with pictures.

And the shape of the grid: wide or upright.
Wide has the hero and the monsters in sight in a column left of the map (and the finger's buttons right of it).
Upright has them above the map side by side and the commands under it.
Every one of the four shows the same parts, drawn by the same code (`status`, `heroPart`, `sighted`, `told` and the commands in `outputs/side.nox`).

A shape is a grid of tracks around the map, and only says which parts go in which.
There is a column left of the map and one right of it, columns in the head above it, and the foot under it.

The map goes from wall to wall, under all of them.
What it looks at is in the middle of its own track, where no part stands.
In the others a part takes no more of it than its lines, in a frame that ends where they do (`column` in `outputs/side.nox`).
A press in that frame is the part's, and beside it the map's (`under` in `play/screens.nox`).
`side_test.nox` holds the parts to this.

The commands are those of what is being done, always in the same place.
Whoever aims has other ones there, and so has the end of a game (`commands` in `SCREENS`).
So what there is to choose takes nothing more of the map.
Only what is told of a cell looked at does, in a brighter frame, if its place is too small (`told`).

A screen is a box above the hero, as wide as its lines need (`box` in `outputs/widgets.nox`).
Around it the game is darker, and a click there goes back (`behind`).
Whom it is about comes out from under it: the creature of a sheet, or the hero at the end of a game (`whose`).
It leaves a few rows of the map for that one (`FREE`).
Under the title and what it leads to, the game is not drawn at all (`apart`).

No size of a layout is set by hand.
A part says the fewest rows it looks right in and the most it has use for (`needs`).
The map says the fewest cells it is worth showing in.
From these come the rows of every track, and the smallest grid of a shape, which is the smallest window (`measured`).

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
