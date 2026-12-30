# Colours and sounds

What the game looks and sounds like.
How it lies on a screen has [a page of its own](layout.md).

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

Some signs are our own, for the font has none: the herbs, the glowing fungus, the locked chest, ways into branches, and two icons.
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
What makes a noise (`events.NOISES`) the hero hears from farther off as well, as far as a noise carries (`rules.senses.carries`).
Such a sound is the fainter the farther off it is.
Whatever plays is written too, in the corner of the map ([what is heard](layout.md#what-is-heard)).

Under them the place is heard: `PLACES` mixes the loops of a mood, and fire and deep water join them when near.
With little life left the hero's heart beats, and each beat runs along the frames as a light (`sounds.beat`, `widgets.edge`).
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
