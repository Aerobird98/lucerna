# Layouts and controllers

How the game lies on a screen, for what it is played with.

Avernus lays its screen out by the room there is, and by two things in data (`INPUTS` in `outputs/layout.nox`).
What it is played with: keys and a mouse, or a finger.
A finger has lines three rows tall to choose from, and big buttons with pictures.

And the shape of the grid: wide or upright.
Wide has the hero and the monsters in sight in a column left of the map (and the finger's buttons right of it).
Upright has them above the map side by side and the commands under it.
Every one of the four shows the same parts, drawn by the same code (`status`, `heroPart`, `sighted`, `told` and the commands in `outputs/side.nox`).

A shape is a grid of tracks around the map, and only says which parts go in which.
There is a column left of the map and one right of it, columns in the head above it, and the foot under it.

## The map and the commands

The map goes from wall to wall, under all the tracks.
What it looks at is in the middle of its own track, where no part stands.
In the others a part takes no more of it than its lines, in a frame that ends where they do (`column` in `outputs/side.nox`).
A press in that frame is the part's, and beside it the map's (`under` in `play/screens.nox`).
`side_test.nox` holds the parts to this.

The commands are those of what is being done, always in the same place.
Whoever aims has other ones there, and so has the end of a game (`commands` in `SCREENS`).
So what there is to choose takes nothing more of the map.
Only what is told of a cell looked at does, in a brighter frame, if its place is too small (`told`).

## Screens

A screen is a box above the hero, as wide as its lines need (`box` in `outputs/widgets.nox`).
Around it the game is darker, and a click there goes back (`behind`).
Whom it is about comes out from under it: the creature of a sheet, or the hero at the end of a game (`whose`).
It leaves a few rows of the map for that one (`FREE`).
Under the title and what it leads to, the game is not drawn at all (`apart`).

## What is heard

Nothing is told by a sound alone: each one that plays is written in the lower right corner of the map (`outputs/captions.nox`).
Its text is one of `heard` in the languages, under the name it has in `SOUNDS`.
What the hero hears and does not see has an arrow to where it is, as the view in use has it.

Three rows stand there at most, and the last sound heard is the brightest.
One heard again keeps its row, and what goes on, as a fire near does, is written once, as it comes to be heard.
A row stands for three seconds at least, and then until the hero does something.

## What shows for a moment

The interface shows where something has changed, by what the last frame had there (`outputs/lately.nox`).
That is only to be seen: no turn waits for it, and nothing is told by it alone.

What a life has lost stays on its bar for a quarter of a second, and then runs out of it (`filled` in `outputs/widgets.nox`).
A light runs over a new message as it comes, row after row, and leaves the older ones as they are (`lit` in `outputs/side.nox`).
The name of a thing just found out takes shape in its message, letter by letter out of runes (`shaped` in `outputs/side.nox`).
A screen opens from the top down as it comes, as a scroll does, and takes every press meanwhile (`roll` in `outputs/widgets.nox`).
As it goes it rolls up again over what is there by then, and no press is for it any more.

Light runs over the floor to whoever comes in sight, and flares up where it is (`outputs/comers.nox`).
One that was out of sight for only a few turns is not new.

## Sizes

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

## A controller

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
