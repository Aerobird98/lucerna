# The files of Avernus

This page is for reading and changing the game.
A folder is a layer (see below the table).

- `core/` is the game itself.
- `languages/` is its texts.
- `outputs/` is what shows, sounds and keeps it.
- `inputs/` is what a press is for.
- `play/` is what plays a game through its session.
- `tests/` holds the tests and what they go by; they build their scenes of `scene.nox`.

| File | What is in it |
| --- | --- |
| `main.nox` | What puts the game in a window: the size of the grid, the session, the volumes, and what is pressed. |
| `play/screens.nox` | A frame of the game, and the screens over it, from the title to the pack, with what a press does on them. |
| `play/pointing.nox` | What pointing at the map does: a click on a cell, aiming, looking around, and a throw or a use at the cell aimed at. |
| `core/player.nox` | The one who plays: the commands the hero may be given, the hero, and where its actions come from (its control). |
| `core/play.nox` | The play: the game, which is the state of one descent and all that happens in it. |
| `core/rules.nox` | The numbers the rules count with, in one place. |
| `core/texts.nox` | The texts the player reads, named by a path and found in the language in use. |
| `languages/english.nox`, `languages/hungarian.nox` | A language each: every text in it, and its grammar. |
| `outputs/palette.nox` | Every colour of the game. |
| `core/route.nox` | The way down: the levels of the main way, the side branches that leave it, and what each is called. |
| `core/level.nox`, `core/architect.nox`, `core/rooms.nox` | A level: its tiles, its fields and what is known of it; how one is built; rooms drawn by hand. |
| `core/machines.nox`, `core/furnish.nox` | What a level has besides rooms; what a new one is given. |
| `core/monsters.nox`, `core/tactics.nox` | The breeds and how a monster thinks; how to fight, the same for everyone. |
| `core/items.nox`, `core/effects.nox`, `core/magic.nox`, `core/runics.nox`, `core/uses.nox` | The kinds of items, what an item does, its prefixes and suffixes, what runics do, and what using an item does. |
| `core/stats.nox`, `core/moves.nox` | What the hero and a monster have in common (`Actor`), what an actor is made of and the conditions; the moves. |
| `core/actions.nox`, `core/bolts.nox` | What actors do; how a bolt flies. |
| `core/elements.nox`, `core/terrain.nox`, `core/caution.nox` | Fire, gas, acid, water and lightning; traps, herbs, webs and blood; how one keeps out of harm. |
| `core/senses.nox` | What is lit, who sees what, how far the hero is heard and hears, and where its scent lies. |
| `core/invariants.nox` | What must hold of a game between two steps; every step checks it (`Game.step`). |
| `core/autopilot.nox`, `play/sim.nox` | The pilots that play for the hero; many games played unwatched, to measure. |
| `outputs/looks.nox` | How each thing looks in the tile view: its sign and its colour, by its name. |
| `core/percept.nox` | What the hero knows of a game, said to the game's world (`lib/world.nox`): the one thing the view reads. |
| `outputs/tiles.nox` | The tile view: how a level shows in signs of the font. |
| `outputs/views.nox`, `outputs/eye.nox` | The views a level can be shown in, and which one the player chose; where on the level it looks. |
| `outputs/edge.nox` | The signs of those in sight but out of the picture, at its edge. |
| `outputs/comers.nox` | The light that runs over the floor to whoever comes in sight. |
| `outputs/captions.nox` | What is heard, written in the corner of the map. |
| `outputs/voxels.nox`, `outputs/forms.nox`, `voxels/` | The voxel view of a level: how it shows, which model stands for a thing, the models. |
| `outputs/scenery.nox` | What stands in the scene of the voxels for a level, from wherever it is seen. |
| `outputs/beside.nox`, `outputs/figures.nox` | Which models lie on a cell, by what lies beside it; how whoever and whatever is on it shows. |
| `outputs/poses.nox`, `outputs/wounds.nox`, `outputs/moments.nox` | The steps and blows of its figures, what a blow leaves, and the clock these go by. |
| `outputs/happens.nox`, `outputs/passing.nox` | What the voxel view shows of an event, and what of it is in the air for a moment. |
| `play/backdrop.nox` | What is behind the title: a game with no hero in it, seen through all its creatures at once. |
| `core/log.nox` | The messages of a game: the game keeps the newest (`rules.pace.messages`) for the interface, and those of `STORY` for its end. |
| `outputs/layout.nox` | How the screen is shared out among the map and the parts, for each kind of input. |
| `outputs/window.nox` | The window: how large the cells of the grid are, and how many there are of them. |
| `outputs/widgets.nox` | What the screens are built of: hints, lines to choose, the focus of a controller, a box, a list and a card. |
| `outputs/lately.nox` | What the interface drew a moment ago, to show where something has changed. |
| `outputs/side.nox` | The parts around the map: where the hero is, the hero, what is in sight, the messages and the commands. |
| `outputs/ui.nox` | The screens over the map, every one a box of lines. |
| `outputs/logo.nox` | The name of the game, and how its first screen writes it. |
| `outputs/descent.nox` | The way down as it is drawn on the sheet of a level and at the end of a game. |
| `inputs/bindings.nox` | What a press is for: the layout of the keys, of a controller and of the mouse, and the player's changes to it. |
| `sheet.png`, `font.COPYRIGHT`, `art/` | The font and the tiles in one picture, the notice of the font, and what makes them, the sounds and the models (not packed). |
| `core/events.nox` | What happens, told once to whoever listens to that game (`Game.happen`, `Game.listen`). |
| `outputs/sights.nox` | What is to be seen of an event for a moment (`SIGHTS`, after Hauberk). |
| `core/deeds.nox` | What a game may be remembered for (`DEEDS`). |
| `core/numbers.nox` | A game and all games in numbers (`NUMBERS`), each read from the counts of what happened (`events.COUNTS`). |
| `outputs/sounds.nox`, `sounds/` | What is heard for what happens and where the hero is, and the sound files. |
| `outputs/wording.nox` | What the screens say, with nothing of how it is shown. |
| `outputs/prose.nox` | The game in words: what was said and what the hero knows as sentences, and the commands as lines. |
| `play/words.nox`, `text.nox` | The game played in words (`lucerna games/avernus --text`). |
| `outputs/files.nox` | The files of the store that hold data, as JSON: what the saver, the settings and a run of unwatched games read and write. |
| `outputs/saver.nox` | What keeps the game between two runs: it hears what happens, writes the files of the store and takes over games of older versions. |
| `play/session.nox`, `play/replay.nox` | A game as it is played: the game, what the hero knows of it, the commands it takes; and a game watched again. |
| `outputs/settings.nox` | The player's choices (layout, size, sound, music, language, keys and buttons), kept between runs in one file of the store, `avernus.settings`. |
| `outputs/hints.nox` | What a new player is told once, when it is first of use (`HINTS`); which were told is kept with the choices. |
| `core/lights.nox` | The colour of each light, by the name of what gives it. |

The modules stand in layers (the Ports and Adapters pattern).
The game itself, its content and its rules, imports none of its outputs.
Those are the palette, the looks, the view, the interface, the sights, the sounds, the screen and the store.

The outputs read the game, and the scripts of `play/` with `main.nox` and `text.nox` put the two together.
`main.nox` plays the game through its session (the Facade pattern) and is to import nothing of the game itself.

`python3 games/avernus/tools/layers.py` checks it.
The imports that still break the rule are listed there as debts, each with the step that ends it.
The check fails on any other.

What there is in the dungeon is data of its module: a new monster, item or room is an entry there.

| Table | Module | What a line of it is |
| --- | --- | --- |
| `BREEDS` | `core/monsters.nox` | A kind of monster. |
| `KINDS` | `core/items.nox` | A kind of item. |
| `MOVES`, `CONDITIONS` | `core/moves.nox`, `core/stats.nox` | A move; a condition. |
| `BOLTS`, `GASES`, `TRAPS`, `CASKS` | `core/items.nox`, `core/elements.nox`, `core/terrain.nox` | What a staff or wand shoots; a gas; a trap; what a barrel keeps. |
| `BLUEPRINTS`, `HOLDERS`, `SPRINGS`, `HOARDS`, `KEEPERS` | `core/machines.nox` | A machine, such as a vault; where its key is; what its trap does; a style's treasure; who keeps the end of a branch. |
| `PLANS`, `LAIRS` | `core/rooms.nox` | A room drawn by hand; the one a side branch ends in. |
| `STYLES`, `MOODS`, `STREWN`; `DECOR` | `core/architect.nox`; `core/level.nox` | How a quarter is built, what a level's mood changes, what stands about and what is only to be seen. |
| `COMMANDS`, `INPUTS` | `outputs/layout.nox` | A command of the map; how the screen is laid out for keys, touch or a controller. |
| `DEFAULTS` | `inputs/bindings.nox` | What is pressed for a command, on each device and where the press comes. |
| `HINTS` | `outputs/hints.nox` | A hint: when it is of use. |
| `COMMANDS`, `PILOTS` | `core/player.nox` | What the hero may be asked to do, and what sets the hero to act by itself. |
