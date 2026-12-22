# The files of Avernus

This page is for reading and changing the game.
A folder is a layer (see below the table): `core/` is the game itself, `languages/` its texts, `outputs/` what shows, sounds and keeps it, `inputs/` what a press is for, `play/` what plays a game through its session; `tests/` holds the tests and what they go by.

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

The modules stand in layers (the Ports and Adapters pattern).
The game itself, its content and its rules, imports none of its outputs: not the palette, the looks, the view, the interface, the sights, the sounds, the screen or the store.
The outputs read the game, and the scripts of `play/` with `main.nox` and `text.nox` put the two together.
`main.nox` plays the game through its session (the Facade pattern) and is to import nothing of the game itself.
`python3 games/avernus/tools/layers.py` checks it; the imports that still break the rule are listed there as debts, each with the step that ends it, and the check fails on any other.

What there is in the dungeon is data of its module: a new monster, item or room is an entry there.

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
