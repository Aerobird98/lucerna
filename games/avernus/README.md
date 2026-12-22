# Avernus

The example game of [Lucerna](../../README.md), named after the Roman
entrance to the underworld: a roguelike of eight levels, after
[Brogue](https://sites.google.com/site/broguegame/) and
[Hauberk](https://github.com/munificent/hauberk). Go down the stairs
eight times to get out. On the screen the game is called Lucerna;
Avernus is its name in the repository.

It is a whole game, and it is there to be read: everything in this folder
is the game, written in Nox on what the engine gives
([docs](../../docs/game.md)), and nothing of it is in the engine. The
hero and the monsters live by the same rules: they are made of the same
numbers, carry and use the same things, learn the same moves and fight
by the same tactics.

```
build/lucerna games/avernus/main.nox
```

## Playing

The game opens on its title screen: continue the game that was left, begin a
new one (with a seed if the dungeon is to be a known one: the same seed
is the same dungeon), watch a game again, or leave. The games to watch
are the one that was left and the last few gone by, which the store
keeps (`avernus.games` lists them, `avernus.game.N` holds each). The menu
of the game (Escape) goes back to the title.

With a controller, a press of the right stick puts a focus on the buttons
of the screen: the D-pad steps over them, A presses the one in focus and
B leaves them.

Move with `w`, `a`, `s` and `d`, aslant with `q`, `e`, `z` and `c` around
them, and wait a turn with `x`; into a monster to attack it. Shift and a
direction runs. A click walks there or attacks
(where no known way goes, as near as one does, and a click next to the
hero steps in: into a chasm or deep water too), a swipe over the map is
a step that way, and a long press looks. Every command is a key, a line of the sidebar to
click, and a button of a controller or of the phone's screen:

| Key | Command |
| --- | --- |
| `p` | Auto: plays by itself until any key or click, which stops it and does no more (`p` again as well). |
| `space` | Explore: walks to what you have not seen yet, and stops at what it finds. |
| `g` | To the stairs, or down them. |
| `r` | Rest: search for secret doors and traps for five turns, then rest until healed or disturbed. |
| `i` | The pack: use, throw, drop. |
| `t` | Throw something from the pack. |
| `f` | The moves: those you know and those you have seen. One chosen says what it is; `u` makes it, `r` keeps it ready or puts it away. `1` and `2` make the two kept ready, which are buttons of the screen too. |
| `enter` | Take the stairs you stand on, or fight the nearest monster. |
| `v` | Look around with a cursor; `tab` looks at the next monster. |
| `m` | The messages so far, newest first, in pages. |
| `h` | Yourself: what you are, wear and carry on you. |
| `k` | What you know: the kinds of things there are, and what those known do. |
| `F1` | Help: every command, as a list to choose from. |
| `escape` | The menu: help, what you know, the keys and buttons, the layout, sound, saving and leaving. |

The keys are where a US keyboard has them, whatever the keyboard writes:
on another one the hints show the key that is there. Every one of them,
and the buttons of a controller and of the mouse, can be another: "keys
and buttons" in the menu lists every command by where it is pressed, a
line chosen takes the next press, and its last line brings them all back
as they came. A command has one press on a device; a press that was
another command's changes places with it.

The sounds are short effects and, under them, what the level sounds like
by its mood, with fire, deep water and the hero's own heart over it when
they are near. The title screen and the end of a game have a tune.
"Sound" in the menu says how loud, in percent: all of it, the sounds, and
the music. A line chosen is ten quieter, off at nought, and full again
after that. Its last line chooses where music plays: on those screens, or
everywhere (a quiet tune under the dungeon too).

F3 changes between keys and touch, F8 chooses how large the cells are
(as suits the screen, or the font's pixels a whole number of times, as
many as the window has room for), and F5 loads the game's scripts again.

The game saves itself as it goes and when it is left, and goes on from
there the next time. A game that has ended can be watched again from its
start (`replay`), at any speed, forward and back: a step is one action of
the hero (step + and step -), and a level goes to where the next depth
began or this one did (level + and level -). While the game is caught up
with (a saved game restored, or a jump of the replay), the map waits
behind how far it has got. A replay that stops fitting the game (another
version of its rules) ends there, with a message.

### In words

```
lucerna games/avernus --text
```

plays the game on the console with no window. It begins at the title, as
the window does: `continue` goes on with the saved game (the same one the
window plays), `new` begins one, and `title` comes back there from a
game, which is kept. In a game a line typed is what the hero does, and
what is said and what is around is written after it.

```
You see a rat.
Depth 1 of 8. You have 40 of 40 life.
1: The rat, 3 west.
2: A closed door, 5 north.
The way is free north for 4, south for 2. It is free west for 6 and on into the unknown.
fight 1
You hit the rat.
```

It is played with no picture at all, so nothing said and nothing typed
has the numbers of a cell in it. What there is to go to has a number: the
creatures in sight (each with its life and what is on it), the things
known to lie about, the stairs once known, the doors, chests and altars
in sight, and the nearest of every other kind of thing in sight that is
not everywhere (fire, a gas, a trap found, deep water, a chasm, what
grows). The room the hero stands in is said by its size, or that it is a
passage, and the room's ways out have numbers too. A step into harm that is known is asked about once, as on the
screens: the same step again takes it. A line names a cell by that
number (`fight 1`, `travel 2`, `throw 0 1`, `use 3 at 1`) or by a way and
its steps (`open n`, `travel e 6`). A thing of the pack is named by its number or by a word of its name (`use staff`, `throw bow 1`). A way is typed as a look says it or by its short name (`south`, `s`). A way alone is a step that way, with its steps a walk that far (`south 3`), refused where the way is not known to be free that far,
and an empty line is the last command again. At a terminal a line is typed in the line editor the Nox REPL has, after its prompt `×>`: it is edited with the arrows, the up arrow brings earlier lines back and Tab completes a word of a line ([the terminal module](../../docs/terminal.md)). The editor writes only what a key changes, so a screen reader speaks the letter typed and not the line again; `--plain` beside `--text` turns the editor off for a reader it does not suit. The lines written are set apart: how the hero is in bold, danger in red and good news in green as on the screens, what there is to say of the place dimmed, the free ways in cyan (none of it where a program reads the lines, or with `NO_COLOR` set). A hero that plays by itself (`auto`) stops as soon as what was said has gone quiet, to be read, and the empty line goes on with it. After a command only what is
not as it was last told is written: a thing keeps its number for as long as it is there, so only what is new and the creatures that are elsewhere now are said again, and what is on the hero when it is another thing. What the place is like and what is
heard near (fire, water) are said with it. A game that has ended is told
as the ending screen tells it, and the view goes on answering. `help` lists what can be said now,
`look` says all that is around again, `what 1` what the hero knows of a
cell and what a throw at it would do (whether it gets there, and whom it
meets first), `pack` what is carried (by the numbers of its places) and `pack 2` one
thing of it with the line that uses it, `moves` the moves known or seen
and `moves lunge` one of them, `sheet` what the hero is and where, `known`, `deeds` and `numbers` what
those screens list (and with a number one of their lines opened), `log`
all that was said, `new` begins another game (`new 123` the dungeon of
that seed), `replay` plays the game again from its start to be told as
it went (at the title it lists the games there are to watch, and
`replay 1` is one of them: there `on` or an empty line goes on with it
a few lines at a time, `deeper` and `back` go by its depths, `start`
and `end` to its ends, and `title` leaves it), `language` goes on to the next language (and keeps the
choice, as the menu of the screens does) and `quit` keeps the game and
leaves. The words are texts of the language
(`prose` in `languages/english.nox`), so another language types its own. A program
can play it as well as a person: `words.play` takes the lines from
anywhere, and the tests do (`prose_test.nox`).

## What is in the dungeon

- **Monsters** of about a dozen kinds, from rats and bats to trolls, eels and
  shades, some in several roles: a goblin may be an archer, a
  shaman, a mage, a fire-eater or a thief. They sleep, hear and see, hunt
  in packs, run when hurt and come back, pick up what they find and use
  it.
- **Items** that are not known until tried: potions, scrolls, rings,
  staffs and wands; weapons and armour with a strength they ask for, an
  enchantment, and magic of their own (a prefix plain to see, a runic
  hidden until it works); bows with arrows, and weapons to throw. A
  potion of life, found on every second level, raises the hero's health
  for good.
- **Bloodwort**, whose pods heal whoever bursts one underfoot and those
  beside it, and grow again.
- **Meat** that monsters of flesh may leave, eaten to close wounds; there
  is no hunger.
- **Moves**, which the hero learns by seeing monsters make them. Two
  are kept ready, and only those can be made; some work by themselves
  when a blow lands.
- **Nothing stuck in its place**: a thing in use that is thrown or put
  down comes off first, arrows used again leave the quiver, and a third
  ring or a third move asks which of the two it goes in place of.
- **Conditions** that last some turns, many with an opposite that ends
  them (haste and slowness, bravery and fear).
- **Terrain** that spreads: gas that drifts and burns, fire that eats
  grass, water to swim in that sweeps things away, chasms to fall down.
- **Light and dark**: torches, the hero's lamp, dark rooms, and monsters
  that see farther in the dark than the hero does.
- **Machines**: vaults with a key to find, altars, cages and traps.
- **Barrels** in the corners of rooms: in the way but seen over, broken
  open by walking into them, which is loud. Most are empty; some keep a
  thing, a gas or water. A bolt of repulsion rolls one away. Statues stand
  in the corners of halls, cobwebs hang in caves.
- **What is only to be seen**: bones in a crypt and in a nest, rubble in
  a ruin, and the scorched floor where something burned down. It is in no
  one's way, and no rule asks about it. Blood stays where one of flesh was
  struck, as a darker floor, while it is in sight.
- **Chests** in the corners of rooms, opened by walking into them, with
  a thing in each. Some have a trap in the lock, and one bound in iron
  wants a key from elsewhere on the level and keeps more.
- **Styles**: a level is cut into two or three quarters side by side,
  each built another way: halls, a crypt, a cave or a ruin, after the
  architects of Hauberk. Rooms drawn by hand are furnished: statues,
  tables, chairs, barrels, cobwebs.
- **Moods**: a level may be flooded (a lake over a good part of it, with
  stepping stones across), riven (a long chasm with bridges over it),
  hollow (one cave from end to end, with doors only in its narrows) or
  overgrown (fields of dry grass and patches of glowing fungus). The game
  says so when the hero comes there, and no mood comes twice in a row.

## The files

The rest of this README is for reading and changing the game. A folder is
a layer (see below the table): `core/` is the game itself, `languages/`
its texts, `outputs/` what shows, sounds and keeps it, `inputs/` what a
press is for, `play/` what plays a game through its session; `tests/`
holds the tests and what they go by.

| File | What is in it |
| --- | --- |
| `main.nox` | What puts the game in a window: the size of the grid, the session, the sounds, and the frame. It hands the presses to the screens. |
| `play/screens.nox` | The screens of the game and what a press does on them: the map with its pointer, and every screen over it, from the title to the pack. It plays the game through its session. |
| `play/pointing.nox` | What pointing at the map does: a click on a cell, aiming, looking around, and what is thrown, used or done at the cell aimed at. |
| `core/player.nox` | The one who plays: the commands the hero may be given, the hero, and where its actions come from (its control). |
| `core/play.nox` | The play: the game, which is the state of one descent and all that happens in it. It is what the other scripts of the game meet in (the Mediator pattern): each asks the game, and none needs another. Nothing in it reads a key or draws. A game takes no hero for granted: it keeps a list of them, the monsters are against whoever is in it, time is the turn loop's rounds, and with no hero at all the creatures live by themselves. |
| `core/rules.nox` | The numbers the rules count with, in one place. |
| `core/texts.nox` | The texts the player reads: named by a path, with a `{name}` where a value goes, found in the language in use and put into words. The tables of content take their names and descriptions from it (`texts.dress`). |
| `languages/english.nox`, `languages/hungarian.nox` | A language each: every text in it, and its grammar (English: the article, the plural, the verb another does; Hungarian: the endings of names, the article, the forms of verbs, rules with their exceptions as data). |
| `outputs/palette.nox` | Every colour of the game. |
| `core/level.nox`, `core/rooms.nox`, `core/machines.nox` | A level and how it looks; rooms drawn by hand; what a level has besides rooms. |
| `core/monsters.nox`, `core/tactics.nox` | The breeds and how a monster thinks; how to fight, the same for everyone. |
| `core/items.nox`, `core/effects.nox`, `core/magic.nox`, `core/runics.nox` | The kinds of items and what goes for a whole category; what an item does beyond a condition, a gas or a bolt, a function a kind; prefixes and suffixes; what runics do. |
| `core/stats.nox`, `core/moves.nox` | What the hero and a monster have in common (`Actor`), what an actor is made of and the conditions; the moves. |
| `core/actions.nox`, `core/terrain.nox` | What actors do; gas, fire and traps. |
| `core/invariants.nox` | What must hold of a game between two steps; every step checks it (`Game.step`), so a broken rule fails where it broke and leaves a proof. |
| `core/autopilot.nox`, `play/sim.nox` | The pilots that play for the hero; many games played unwatched, to measure. |
| `outputs/looks.nox` | How each thing looks in the tile view: its sign and its colour, by its name. |
| `core/percept.nox` | What the hero knows of a game, said to the game's world (`lib/world.nox`): the one thing the view reads. It also answers what the hero knows of one cell: its description, the harm known there, the way to it. |
| `outputs/view.nox` | How the level of a game shows on the screen, in any part of the grid: in sight in its colours and its light, remembered in grey. |
| `play/backdrop.nox` | What is behind the title: a game with no hero in it, seen through all its creatures at once. |
| `core/log.nox` | The messages of a game: the game keeps them, as many as `rules.pace.messages` says, and the interface shows them. |
| `outputs/layout.nox` | How the screen is shared out: the shapes each kind of input can be laid out in, what each part needs, and the frame the map and the parts get. |
| `outputs/widgets.nox` | What the screens are built of: hints, lines to choose, what the mouse is over, the focus of a controller, the box every screen is, a list and a card. |
| `outputs/side.nox` | The parts around the map: where the hero is, the hero, what is in sight, the messages and the commands. |
| `outputs/ui.nox` | The screens over the map, every one a box of lines. |
| `inputs/bindings.nox` | What a press is for: the layout of the keys, of a controller and of the mouse, by where a press comes (the map, a screen, aiming, a replay), and the player's changes to it. The one place that knows a key. |
| `sheet.png`, `font.COPYRIGHT`, `art/` | The font and the tiles in one picture, the notice of the font, and what draws the picture and makes the sounds (left out of the package). |
| `core/events.nox` | What happens, told once to whoever listens (`Game.happen`, `events.listen`): the sound of it and the count of it are listeners, and another thing to do when something happens is another one. |
| `outputs/sights.nox` | What is to be seen of an event for a moment (`SIGHTS`, after Hauberk): a "!" over a monster that notices the hero, a "‼" over one that takes fright, green lines at a healing, drops from where one left to where it is, a map coming to be seen. Only looks: no rule asks, none shows unwatched. They hear the events of the game's world and read nothing of the game. Another sight is an entry under its event. |
| `core/deeds.nox` | What a game may be remembered for (`DEEDS`): each the event it is done at and a condition, or a count and how much it must come to. A new deed is an entry and its two texts. |
| `core/numbers.nox` | A game and all games in numbers (`NUMBERS`): each read from the counts of what happened (`events.COUNTS`). A new number is an entry and its text. |
| `outputs/sounds.nox`, `sounds/` | What is heard for what happens, and the sound files. |
| `outputs/wording.nox` | What the screens say, with nothing of how it is shown: the lines of the pack, the moves, the sheet, the kinds known, the deeds and the ending out of the facts of the world. The tile view draws them and the game in words writes them, so both say the same. |
| `outputs/prose.nox` | The game in words: what was said and what the hero knows of around it as sentences, and the commands as lines (`walk e`, `travel e 6`, `fight 1` for the first thing a look named), with no cell's numbers in either. It reads the game's world alone; the tests play in it, to prove that the world says all of the game. |
| `play/words.nox`, `text.nox` | The game played in words (`lucerna games/avernus --text`): the lines read are commands as `outputs/prose.nox` takes them, the game plays until it waits again, and what was said and what is around is written. `text.nox` is what the engine runs for it, in place of `main.nox`. |
| `outputs/saver.nox` | What keeps the game between two runs: it hears what happens and writes the files of the store (the saved game, the games gone by, the deeds and the numbers). |
| `play/session.nox` | A game as it is played: the game, what the hero knows of it, the commands it takes, and its life (begun, taken up again, watched again, gone back in). `main.nox` and the tests of the game in words each have one. |
| `outputs/settings.nox` | The player's choices (layout, size, sound, music, language, keys and buttons), kept between runs in one file of the store, `avernus.settings`. |
| `core/lights.nox` | The colour of each light, by the name of what gives it. |

The modules stand in layers (the Ports and Adapters pattern). The game
itself, its content and its rules, imports none of its outputs: not the
palette, the looks, the view, the interface, the sights, the sounds, the
screen or the store. The outputs read the game, and the scripts of `play/`
with `main.nox` and `text.nox` put the two together.
`main.nox` plays the game through its session (the Facade pattern) and
is to import nothing of the game itself. `python3
games/avernus/tools/layers.py` checks it; the imports that still break the
rule are listed there as debts, each with the step that ends it, and the
check fails on any other.

What there is in the dungeon is data of its module: a new monster, item
or room is an entry there.

| Table | Module | What a line of it is |
| --- | --- | --- |
| `BREEDS` | `core/monsters.nox` | A kind of monster. |
| `KINDS` | `core/items.nox` | A kind of item. |
| `MOVES`, `CONDITIONS` | `core/moves.nox`, `core/stats.nox` | A move; a condition. |
| `BOLTS`, `GASES`, `TRAPS`, `CASKS` | `core/items.nox`, `core/terrain.nox` | What a staff or wand shoots; a gas; a trap; what a barrel keeps. |
| `BLUEPRINTS` | `core/machines.nox` | A machine: a vault, an altar, a cage, a chest. |
| `PLANS` | `core/rooms.nox` | A room drawn by hand. |
| `STYLES`, `MOODS`, `STREWN`, `DECOR` | `core/level.nox` | How a quarter is built; the numbers a level's mood changes, and which breeds are likelier there; what stands about; what is only to be seen. |
| `COMMANDS`, `INPUTS` | `outputs/layout.nox` | A command of the map; how the screen is laid out for keys, touch or a controller. |
| `DEFAULTS` | `inputs/bindings.nox` | What is pressed for a command, on each device and where the press comes. |
| `COMMANDS`, `PILOTS` | `core/player.nox` | What the hero may be asked to do, each a name and its values in plain data: what an input sends through the game's world, what a saved game is a list of, and what a replay plays again. `PILOTS` says what those do that set the hero to act by itself (explore, travel, run, fight). |

## Colours and pictures

`outputs/palette.nox` holds every colour of the game: sixteen families in five
steps of contrast against the black the game is drawn on. The digit of a
name is its step, and says what the colour is fit for: 0 a background, 1 a
glyph or a picture (3.6 to 1), 2 text (6.2 to 1), 3 and 4 brighter. No
colour is written anywhere else (see the rule of colours and contrast in
[CONTRIBUTING.md](../../CONTRIBUTING.md)).

The game draws with one sheet, `sheet.png`: the font and, 8 pixels a
side, the buttons of a controller. The
level, the items and the traps are drawn with the signs the font has for
them (a wall, a door, a flask, a sword), in the colours of the palette:
`outputs/looks.nox` says which, by the name of each thing (a tile's key, a breed's,
a kind's of item, a condition's). The content and the rules know the names
only, so another view of the game would bring a looks file of its own;
`looks_test.nox` fails when a thing of the content has no look. `TILES` in
`core/level.nox` holds all the rules have to say of a tile (its name, whether it
blocks, burns or shines), so a new tile is one line there and one in
`outputs/looks.nox`. The hero and
the monsters stay the characters they are, as roguelikes have them. A
potion is one of four flasks and a scroll one of four, by its look, never
by what it does. The tiles stand still, though a tile can move: list it in
`MOVING` of `core/level.nox`. `art/tiles.py` draws the sheet from
`art/font.png` (the 8 pixel font of
[Hauberk](https://github.com/munificent/hauberk), under its MIT license
in `font.COPYRIGHT`, which goes with the game) and what is written in it (a few signs of our own, drawn into
cells the font leaves empty; the buttons of three kinds of controller),
with the colours of `outputs/palette.nox`:

```
python3 games/avernus/art/tiles.py
```

A new item or trap gets its picture by being drawn there under its key;
without one it stays the character it is in text.

## Sounds

What happens is heard: blows, doors, potions, bolts, traps, the stairs,
a secret found, a deed done, the end. `SOUNDS` of `outputs/sounds.nox` names
each (`hit`, `door`, `alarm`...) with its file in `sounds/` and how loud
it plays. An event of that name plays it (`game->happen("door", actor,
nil)`, see `core/events.nox`), so a silent event gets a sound by a line in
`SOUNDS` under its name; it plays if it is the hero's doing or in sight. How loud they are is the player's choice (`sounds.LOUD`: all, the sounds, the music, in percent),
kept with the others.

The files are made by a script, not recorded: each sound is a few lines
of square waves, triangle waves and noise in `art/sounds.py`, as an old
sound chip would play them. After a change there:

```
python3 games/avernus/art/sounds.py
```

## Layouts and controllers

Avernus lays its screen out by the room there is, and by two things in
data (`INPUTS` in `outputs/layout.nox`). What it is played with: keys and a mouse, or
a finger, which has lines three rows tall to choose from, big buttons
with pictures, and screens that take the whole grid. And the shape of the
grid: wide, with the hero and the monsters in sight in a column left of
the map (and the finger's buttons right of it), or upright, with them
above the map side by side and the commands under it. Every one of the
four shows the same parts, drawn by the same code (`status`, `heroPart`,
`sighted`, `told` and the commands in `outputs/side.nox`).

A shape is a grid of tracks around the map, as a page's grid is in a
browser, and only says which parts go in which: a column left of the map
and one right of it, columns in the head above it, the foot under it.
No size of a layout is set by hand. A part says the fewest rows it looks
right in and the most it has use for (`needs`), the map the fewest cells
it is worth showing in, and from these come the rows of every track and
the smallest grid a shape can be laid out on (`measured`), which is the
smallest the window can be made. Of the cells a grid has over that, the
left column and the head take a share (`SHARE`) until they have all they
have use for, and the map takes the rest. A new part is a name in a
track, its rows in `needs` and its drawing in `column`.

`screens_test.nox` proves it on grids of many sizes, from the smallest of
each shape to the screens of phones and wide monitors: a test like the
others, it draws every screen on each grid, and the engine fails it if
anything is written off the grid or one text over another. The grids and
the screens are lists at its top.

The grid is counted from the window, or from the screen of a phone, by
`screen.display()`: as many cells as fit, at the size the input likes or
smaller where its smallest layout would not fit else. Making the window
another size, or turning the phone, lays everything out again, and the
shape follows: wider than tall is wide, else upright. Nothing is ever
off the grid: a screen is moved onto it, a list has pages of as many
lines as there are rows, and a screen taller than the grid follows the
line chosen. F3, or the line of the menu, changes what it is played with
anywhere, and the choice is kept.

A controller plays all of it. On the map the left stick and the D-pad
walk, the right stick looks around, and the commands have their buttons
(`pad` in `bindings.DEFAULTS`: A acts, X explores, Y is the pack, RB the
next monster, a press of the left stick waits a turn, LT and RT the moves kept ready, Start the menu, View the
messages); in the screens A takes a line, B goes back, and LB and RB turn
the pages. The buttons can be others, as the keys can; the sticks stay
what they are. The help lists every command as a line to choose, so
those without a button are two presses away. The hints beside the lines
follow what was used last: the key, the picture of the controller's
button (tiles of the sheet, `widgets.GLYPHS`), or nothing after a tap.

A controller's buttons show as it marks them: Xbox, PlayStation or
Nintendo.

## Tuning

The numbers the rules of Avernus count with are in one file,
`core/rules.nox`, by what they are about (the hero, combat,
senses, load, how long things last, fire and gas, the levels, monsters,
the pilots, items, pace), each with a line on what it sets. What there is
in the dungeon stays data of its own module (`BREEDS`, `KINDS`, `MOVES`,
`CONDITIONS`, `BLUEPRINTS`, `PLANS`, ...). Change a number and press F5 to
play on with it.

Where a new number goes: if it says what one thing is like (a breed's
health, a kind's damage, a move's chance, a plan's size), it is a field of
that thing in its table; if a rule counts with it whatever the thing (a
chance, a threshold, a span, a limit), it goes in `core/rules.nox`, under what
it is about, with a line on what it sets. The code itself keeps only
geometry and counting (the eight cells around, a half for a middle).

A file `avernus.start` in the game's store (see [the store module](../../docs/store.md); `--store DIR` picks
the folder) begins every
new game another way, to try things out:

```
{"seed": 7, "depth": 3, "items": ["healing", "sword", "firebolt"], "moves": ["lunge"]}
```

Any of them can be left out: the same dungeon every time, a deeper
level to start on, things in the pack (keys of `items.KINDS`), and moves
the hero knows from the first (keys of `moves.MOVES`). A
`"mood"` (a key of `level.MOODS`) sets what the first level is like. A
game begun so is saved and played again like any other.

## Texts

Every text the player reads is in one file, `languages/english.nox`, as the numbers
are in `core/rules.nox`. The code names a text by its path and gives the
values that go into it; the sentence stands in the file, with a `{name}`
where a value goes:

```nox
texts.get("pack.title")                                // "Your pack"
    texts.fill("side.depth", [depth = 3, depths = 8])  // "Depth 3 of 8"
```

The texts are grouped by what they belong to: the interface (`command`,
`help`, `side`, `pack`, `menu`, ...), what the log says (`message`, with
a `you` and an `it` form where the hero and another are told of
differently), and the words of the content (`item`, `monster`, `move`,
`condition`, ...). A table of content holds no words of its own:
`texts.dress(KINDS, "item")` puts `item.healing.name` on
`KINDS.healing.name`, so a new potion is an entry in `items.KINDS` and
its `name` and `about` in `languages/english.nox` under the same key.

What the game tells the hero it says by path and values too, never in
words of its own: `game->say("message.find.door", [=])`, `game->told(actor,
"message.dive.under", [=])` for the `you` or the `it` of it, and
`turn.fail(texts.line("message.item.noCharge", [=]))` for why an action
cannot be done. The log keeps what was said, not its words: a line is
its path and its values (`texts.line`), and whoever reads it puts it
into words (`texts.say`), so a game reads in the language it is read in.
A name among the values is a line too: an actor's (`actor->named()`), an
item's (`item->named(lore)`), that of a kind of the content
(`texts.name(entry)`), in the form the sentence needs (`texts.a`,
`texts.the`, `texts.many`). A `{Name}` with a capital in a text is the
value `name` as it begins a sentence.

What a language does to a word is its grammar (the `grammar` of its module): a
rule for each form a text may ask of a value. English has four (`a`,
`the`, `many`, `does`); a text names the form before the value (`{a
Name}`), so each language asks for what its own sentence needs, and a
form it has no rule for changes nothing. A language is one more table
of the shape of English's (`languages/english.nox`); what it lacks is said in English, and a path with
no text at all shows itself on the screen.

Hungarian is the second language (`languages/hungarian.nox`: its texts and its
grammar). Its names take endings (`{acc target}` is "patkányt", `{ins
item}` "karddal", `{on ground}` "padlón"), by rules of the vowels of
the word with the exceptions listed beside them as data (`OTHERWISE`),
and its verbs the forms of what another does and of what you do. A
blow is said in three shapes, of which a language may write each its
own way: `you` (you strike), `yours` (you are struck), `it` (others).

To add a language, write its module as `languages/hungarian.nox` is, name it in
`LANGUAGES` and put its key into `ORDER`. With more than
one in `ORDER` the menu of the game has a line that steps through them
(F7); the choice is kept with the others (`outputs/settings.nox`), and all that
is on the screen reads in it at once, the messages already said too.
Games played unwatched are always in English. The tests play the same
game in each language and want the same lines said, with nothing left
in English (`hungarian_test.nox`), and draw every screen on every grid
in each (`screens_test.nox`).

The font has the accented letters of Hungarian (á é í ó ö ő ú ü ű and
their capitals), drawn by `art/tiles.py`. A text is written with the
letter itself. A letter the font's code page has a cell for is drawn
into that cell (a sign the font kept there moves to an empty one,
`MOVED`); one it has none for goes into an empty cell, and the screen
is told which character of the font draws it (`looks.LETTERS`,
`screen.letter`). A sign and a letter never share a character
(`screens_test.nox` holds every sign to it). Another letter needs a
cell in `SIGNS` there and, if the code page has none for it, a line in
`LETTERS`.
The words typed in the text view are taken without their accents too
(`texts.bare`).

How a text is written (the voice, the marks, where an exclamation mark
belongs) is in [texts.md](texts.md).

`python3 games/avernus/tools/texts.py` checks the file against the code:
that every text asked for is there, that each `{name}` is given a value,
and that no text is left unused. It also counts the texts and words of
every group. The same check runs with the tests.

## Measuring

A file `avernus.sim` has the game play by itself and count, without a
window to watch:

```
{"games": 40, "seed": 1, "turns": 20000}
```

It plays that many games with the auto pilot, on the seeds from `seed`
up, each for at most `turns` turns of the hero (`start` may give what
`avernus.start` would), about a thousand turns a second. Then it writes
`avernus.report` (JSON) and `avernus.report.txt` to the store, prints the
text and quits: how the games ended, how deep they got and where they
ended, what killed the hero (or what the pilot was about in a game that
ran out of turns), and how often everything happened (what each breed
used, threw and made, the conditions it was put under, the runics that
worked, searches and secret doors found, traps sprung, what died, which
rooms the levels had). The JSON lists every game with its seed too.
The same seeds give the same report, so a number changed in `core/rules.nox`
shows in it:

```
SDL_VIDEO_DRIVER=dummy build/lucerna games/avernus/main.nox --store DIR
```

`tools/measure.py` does this for many games at once and adds the reports
up:

```
python3 games/avernus/tools/measure.py --games 80 --out before
python3 games/avernus/tools/measure.py --games 80 --same before
```

It copies the game folder first (so the files may be edited while it
runs), splits the seeds over a few runs of the engine and prints how the
games ended, how deep they got and what killed the hero; `summary.txt`
in the folder of `--out` keeps it. `--same DIR` fails if a line differs
from an earlier run kept in DIR, of the summary or of `counts.txt` (how
often everything happened): that is how a change meant only to tidy
is shown to change nothing. `--log` keeps every message of the games
too, and `--tally WORD` prints the counts with WORD in their name.
`--profile` runs the first of the runs with `lucerna --profile` and
prints where its time went (kept in `profile.txt`): the place to look
before making the game faster. `--coverage` runs every run with
`lucerna --coverage` and adds up which lines of the scripts ran in all
the games: `lcov.info` in the folder of `--out` names the real files of
the game and of the engine's library, so an editor (such as VS Code with
Coverage Gutters) can mark the lines no game reached, and it prints how
much of each file ran: rules that never come into play, or dead code.

A snapshot names the class of each object by its module (`play.Game`),
which Nox finds again by itself, and holds the game's static data (the
tables in capitals, see `play.KNOWN`) by name, so a loaded monster
points at its breed itself. `tools/texts.py` checks every text the game
asks for; the checks of every pull request run it.

A game that went wrong becomes a test: `tools/bug.py NAME` writes
`tests/bug_NAME_test.nox` from the saved game (`avernus.save` in the game's
folder of the user, or a file named after it, such as `avernus.game.3`
of the replays). The game saves after an error too, so the save holds
the action that met it. The test plays its actions again
(`play.again`, as loading a saved game does) and fails on that error
until it is fixed; asserts below the replay can say what else must hold
there. ctest runs it with the others, and Debug Test stops at its
breakpoints in the middle of that game. The game also goes on from the
same place once the fix is loaded (F5).

```
python3 games/avernus/tools/bug.py stuck_door
```

A failure on a phone, where there is no terminal and the save is out of
reach, leaves a [proof](../../docs/proofs.md) instead: the error screen's
Save the proof puts it where it can be sent on. It holds the save the run
began with and every key and touch since, so on a computer
`lucerna games/avernus --replay FILE` shows the same run going wrong, and
`--proof FILE` fails the same way. Put in `tests/proofs/` here, it is a test that
ctest runs.

## The pilots

Two pilots play for the hero. Explore (`x`) only explores: it walks to
what has not been seen and stops when something comes into view, a thing
on the floor, the stairs, a locked door, a monster. Auto (`A`) plays: it
fights (more than one enemy from a narrow place, if one is near; it lets
those that run away run), keeps out of gas and fire, rests, gathers, uses
the hero's things and goes down. How readily it tries what
it does not know, whether it takes a thing from a vault or a key from an
altar, and how long it
searches for a hidden door when the stairs or a key are missing is the
hero's curiosity, a number like a monster's (`rules.hero.curiosity`, 0
never does; a potion or a ring raises it).
