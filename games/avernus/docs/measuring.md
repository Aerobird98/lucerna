# Measuring Avernus

A file `avernus.sim` has the game play by itself and count, without a window to watch:

```
{"games": 40, "seed": 1, "turns": 20000}
```

It plays that many games with the auto pilot, on the seeds from `seed` up, each for at most `turns` turns of the hero.
`start` may give what `avernus.start` would.
It plays about a thousand turns a second.
Then it writes `avernus.report` (JSON) and `avernus.report.txt` to the store, prints the text and quits.
The report says:

- how the games ended, how deep they got and where they ended,
- what killed the hero, or what the pilot was about in a game that ran out of turns,
- how often everything happened.

The last counts what each breed used, threw and made, the conditions it was put under and the runics that worked.
It also counts searches and secret doors found, traps sprung, what died and which rooms the levels had.
The JSON lists every game with its seed too.
The same seeds give the same report, so a number changed in `core/rules.nox` shows in it:

```
SDL_VIDEO_DRIVER=dummy build/lucerna games/avernus/main.nox --store DIR
```

`tools/measure.py` does this for many games at once and adds the reports up:

```
python3 games/avernus/tools/measure.py --games 80 --out before
python3 games/avernus/tools/measure.py --games 80 --same before
```

It copies the game folder first, so the files may be edited while it runs.
It splits the seeds over a few runs of the engine.
It prints how the games ended, how deep they got and what killed the hero.
`summary.txt` in the folder of `--out` keeps it.

`--same DIR` fails if a line differs from an earlier run kept in DIR, of the summary or of `counts.txt` (how often everything happened).
That is how a change meant only to tidy is shown to change nothing.
`--log` keeps every message of the games too, and `--tally WORD` prints the counts with WORD in their name.

`--profile` runs the first of the runs with `lucerna --profile` and prints where its time went (kept in `profile.txt`).
That is the place to look before making the game faster.

`--coverage` runs every run with `lucerna --coverage` and adds up which lines of the scripts ran in all the games.
`lcov.info` in the folder of `--out` names the real files of the game and of the engine's library.
So an editor (such as VS Code with Coverage Gutters) can mark the lines no game reached.
It also prints how much of each file ran: rules that never come into play, or dead code.

A snapshot names the class of each object by its module (`play.Game`), which Nox finds again by itself.
It holds the game's static data (the tables in capitals, see `play.KNOWN`) by name, so a loaded monster points at its breed itself.
`tools/texts.py` checks every text the game asks for; the checks of every pull request run it.

A game that went wrong becomes a test.
`tools/bug.py NAME` writes `tests/bug_NAME_test.nox` from the saved game.
That is `avernus.save` in the game's folder of the user, or a file named after it, such as `avernus.game.3` of the replays.
The game saves after an error too, so the save holds the action that met it.

The test plays its actions again (`play.again`, as loading a saved game does) and fails on that error until it is fixed.
Asserts below the replay can say what else must hold there.
`ctest` runs it with the others, and Debug Test stops at its breakpoints in the middle of that game.
The game also goes on from the same place once the fix is loaded (F5).

```
python3 games/avernus/tools/bug.py stuck_door
```

A failure on a phone, where there is no terminal and the save is out of reach, leaves a [proof](../../../docs/proofs.md) instead.
The error screen's Save the proof puts it where it can be sent on.
It holds the save the run began with and every key and touch since.
So on a computer `lucerna games/avernus --replay FILE` shows the same run going wrong, and `--proof FILE` fails the same way.
Put in `tests/proofs/` here, it is a test that ctest runs.

## The pilots

Two pilots play for the hero.
Explore (`space`) only explores: it walks to what has not been seen, and fetches what the hero would have.
It leaves arms and armour no better than its own, what would slow it down, and what it once put down (`wanted` of `core/choices.nox`).
It stops at whatever comes in sight that one would have a look at, or be wary of.

- Everything lying about, chests, barrels, candles, locked doors, creatures, the stairs and the way into a side branch.
- The first of a kind on a level of herbs, deep water, mud, cobwebs, chasms, vents and the traces of beasts.
- Fire and harmful gas.

The `find` of a tile says so (`TILES` of `core/level.nox`).

The pilot (`p`) plays: it fights, keeps out of gas and fire, rests well clear of them, gathers, uses the hero's things and goes down.
It fights more than one enemy from a narrow place, if one is near, and lets those that run away run.
It drops its spare arms and armour when the pack is too full for something useful.
To a strong beast that eats meat it throws a piece, and it keeps its last one for that until it is badly hurt.

It uses what it knows where that serves (`serves` and `slip` of `core/tactics.nox`).

- Negation ends what makes an enemy stronger, and a potion of hallucination sets two beside each other at odds.
- Hurt in a fight it floats, or shines at those that flames ward off.
- As it runs it puts out its light or theirs, or flies over a chasm that they have to go round.
- At last it turns a mighty one into another.
- It throws spent wands and armour it can spare, and wears the best two rings.

It lights the candle of a level first of all, for much else may take it down before that.
So it tries what it does not know only once the candle burns, and leaves altars for last: there the floor may fall in.
The den of a beast comes as late, and once it has taken something there it runs.
Where a knocker leans out of the rock it searches.
When all is done it goes down, and into a side branch if it knows the way into one.

Badly hurt, it runs from one that flames keep off into their light, and rests there.
Hurt, it stands still before the blind, who lose it then, and rests until it is well.

Neither goes where a fire will be within twenty turns (`rules.pilot.fire`), such as onto the rest of a burning meadow.
One on fire keeps off the grass, which it would set alight.
Nor does either come too near a creature that lets the hero be, but the pilot does where nothing else is left.

Where something is locked and no key is found, the pilot searches for a hidden door.
A burning candle shows the whole level, so there it searches only beside what no way leads to.
Without one it searches at places far from each other.

The hero's curiosity is a number like a monster's (`rules.hero.curiosity`, 0 never does; a potion raises it).
It says how readily the pilot tries what it does not know.
It says whether it takes a thing from a vault or a key from an altar.
It also says in how many places it searches without a map.
