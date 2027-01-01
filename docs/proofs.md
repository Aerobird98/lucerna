# Proofs

A game that fails far from the computer it is made on (on a phone, say) leaves a proof.
A proof is a small text file that plays the same run again, to the same error, wherever the game is.
A proof is how a failure seen once becomes a test that runs on every change.

## The black box

While a game runs, the engine writes down everything the game is given.
That is the size of the window, the keys, the pointer, F5, and how long each frame took.

Add the game's files in [the store](store.md) as the run began and the seed of `rl.rng()` made without one.
That is the whole of what the game saw.
A game's scripts can see nothing else, so the same tape plays the same game.
It goes into `.box` in the store as the game runs and is removed when the game quits as it should.

When a script fails, the window shows the error with three buttons (a finger can press them too):

- **Load again (F5)** loads the scripts again, as F5 always does.
- **Save the proof (S)** asks where to save the proof.
  The dialog is the system's own: on Android, a place in the phone's files or a cloud folder.
- **Quit (Esc)**.

The proof is kept in the store's `.proofs` folder either way (the last ten), named by the game and the time.
Besides the error it holds Nox's report of it (a `report` line, see `nox_set_report`).
The report names the function the error was raised in and every one that called it, each with the values of its variables then.
So a proof says what the game saw even where it does not play the same way again.

When the program itself stops without quitting, the box is still there the next time the game starts, and becomes `.proofs/<game>-before.proof`.
If the system only closed it (a phone does that to programs in the background), nothing more is said.

The engine may crash: a bug in C++ or in C, a bad memory access, an abort.
The box then ends with an error that says so, with the lines the game's scripts were at.
The game shows it when it starts, on the error screen.
**Save the proof** saves that box, from a phone too, and **Load again** goes on with the game.
Played on a computer, the proof leads to the crash, under a debugger or a build with sanitizers if need be.

## Playing a proof again

```
lucerna GAME --replay PROOF
lucerna GAME --proof PROOF
```

`--replay` plays the proof in the window, as it went, and then the game goes on from there with the keys at hand.
`--proof` plays it as fast as it can, with nothing to wait for, and quits at its end.
Its status is 0 when the game ran the whole proof without an error, 1 when it failed again.

Either way the game's files are those the proof began with, in a folder of their own.
The files of the user's store are not touched.
A proof of another version of the engine is played too, with a warning: it may not go the same way.

A proof plays the game's scripts as they are now, so after a fix it shows that the failure is gone.
A proof put in the `proofs` folder of a game's tests (`games/avernus/tests/proofs/*.proof`) is a test.
`ctest` plays every one with `--proof`, and it must run to its end.

A proof plays the game the way it was played.
So a change of the game's rules that makes the same keys do something else can make it fail for no fault.
Then it is time to write the failure as a test in Nox, as a game's other tests are.

## Played by chance

```
lucerna GAME --monkey SEED [--frames N]
```

plays the game with nothing that knows it.
About every fourth frame it gives one of three things:

- a key games commonly read (letters, digits, arrows, the keypad, enter, escape, space, a controller's buttons, ...),
- the pointer on a cell of the grid,
- now and then, a display of another size, density and kind (a window, a phone).

Each frame is 1/60 of a second, and the run goes as fast as it can.
The same seed is the same run, and its seed of `rl.rng()` is the seed too.
It is recorded like any run, so where the game fails, it stops with status 1 and its proof says where.
A game that checks what must hold of it as it goes (Avernus's `core/invariants.nox`) is found out where it breaks, not where it is noticed.
And what it draws is checked as in any run for a test (see [the screen module](screen.md)).

Most of what it presses means nothing to the screen it is on, so by chance alone it seldom gets far into a game.
A game that knows better says what a player could do now.
`monkey` of `screen.run` gives a list of key names and `[x, y]` cells (a click there).
Half of what the monkey does is one of those, picked by the seed.
An empty list says the game is busy, and the monkey mostly lets it be (a quarter as often, it breaks in).

Avernus offers the buttons and lines of the screen, and on the map a step every way and every command.
While the hero walks on its own (explores, travels, rests) or a saved game is played again, it offers nothing.
So its monkey gets past the menus and down the levels.

On Android it plays the same way when the app is started with the seed (`adb shell am start -n PACKAGE/org.lucerna.app.LucernaActivity --el monkey SEED --ei frames N`).
What the program writes goes to the system's log.
`tools/android_monkey.sh APK PACKAGE OUT FIRST HOWMANY [FRAMES]` plays runs so through adb, each from a fresh store, and fails if one failed or the program died.
An app built with `-Pdebuggable` gives up its proof.
The checks of every change play Avernus so on an emulator, seeds 1 and 2: its standard library, maths and life cycle are Android's own.

`tools/monkey.sh LUCERNA GAME OUT FIRST HOWMANY [FRAMES]` plays runs of 6000 frames from the seed FIRST on, HOWMANY of them or for so many seconds (`3600s`).
It gathers the proofs of those that failed in `OUT/proofs`.
The checks of every change play Avernus so from seeds 1 to 3 (and count the lines that ran: see [tools](debugging.md#which-lines-run)).
Each day they play for an hour from the day's own seeds.
A proof found is an artifact of the run.

A run for a test ends by saying what it showed, every frame's screen carried into one number (`lucerna: 6000 frames, screens 793e1128fa47297d`).
`monkey.sh` writes it for each seed in `OUT/screens.txt`.
The checks play the same seeds on Linux, Windows, macOS and with the sanitizers, and fail if one seed showed otherwise anywhere.
A game may play otherwise on another system (a sum of floating point numbers, something undefined in C++).
Then a proof from the phone would play otherwise on the PC.

`--screens FILE` writes that number after every frame and the screen's text and colours whenever it changed.
`monkey.sh` keeps it as `OUT/seed-N.screens`, and when a seed differs, the check shows where the files part.

## As it played

`games/avernus/tests/screens.txt` keeps what the checks' three seeds showed on the last change that was let in, each as the one number of its screens.
The checks of a change play them again and fail where a seed shows otherwise.
Then the game plays or looks otherwise than it did.
A change of its rules or its screens does that on purpose, and a change of anything else must not.

A change that does so on purpose writes the new numbers into the file in the same commit (`tools/monkey.sh build/lucerna games/avernus OUT 1 3` gives them in `OUT/screens.txt`).
So its history says which changes made the game play otherwise.

## Saved games of old

A game may keep saved games in the folder `saves` of its tests, one folder each, as the store holds them (`tests/saves/older/avernus.save`, ...).
`ctest` starts the game from a fresh copy of each (`save_avernus_older`) and plays 400 frames.
A game saved by an older version, or broken, must be taken up or turned down, never fail.

In Avernus `older` is of the oldest version whose games go on (`SINCE` in `outputs/saver.nox`).
A game played in words (`text_avernus_older`) checks that this one does.
Another is of a version before that, written by hand, and one is broken.
`unwatched` holds no game, but asks for two that [play by themselves](../games/avernus/docs/measuring.md).
The folder stays out of the package.

## The file

```
lucerna proof 1
version 0.123.0
game avernus
entropy 4725758810376365839
file avernus.save U29tZSBzYXZlZCBnYW1l
tape
display 1280 544 1 0 linux
frame 0.0167 x6
key a
click 12 7 left
frame 0.0167
error Error: boom.\n  main.nox:10 in anonymous\n
```

One line each: the version of the engine, the game's name, the seed and each file of the store in base64.
Then comes the tape, as the engine gave it to the game.

`frame S` is a frame of S seconds (rounded, and given to the game as rounded), `xN` N such frames in a row.
`error` is how the run ended, if it failed.
`keys` (not on this one) tells of a keyboard that is not a US one: the place of each such key, and its name.
`down K` and `up K` tell a game that asks (`screen.down`) which keys are held.
A proof can be written by hand, as the engine's own tests do (`tests/typing/proofs/abc.proof`).
