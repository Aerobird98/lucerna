# Proofs

A game that fails far from the computer it is made on (on a phone, say)
leaves a proof: a small text file that plays the same run again, to the
same error, wherever the game is. A proof is how a failure seen once
becomes a test that runs on every change.

## The black box

While a game runs, the engine writes down everything the game is given:
the size of the window, the keys, the pointer, F5, and how long each frame
took. Together with the game's files in [the store](store.md) as the run
began and the seed of `rl.rng()` made without one, that is the whole of
what the game saw, and a game's scripts can see nothing else, so the same
tape plays the same game. It goes into `.box` in the store as the game
runs and is removed when the game quits as it should.

When a script fails, the window shows the error with three buttons (a
finger can press them too):

- **Load again (F5)** loads the scripts again, as F5 always does.
- **Save the proof (S)** asks where to save the proof (the system's own
  dialog: on Android, a place in the phone's files or a cloud folder).
- **Quit (Esc)**.

The proof is kept in the store's `.proofs` folder either way (the last
ten), named by the game and the time. Besides the error it holds Nox's
report of it (a `report` line, see `nox_set_report`): the function the
error was raised in and every one that called it, each with the values of
its variables at that moment, so a proof says what the game saw even where
it does not play the same way again.

When the program itself stops without quitting, the box is still there
the next time the game starts, and becomes `.proofs/<game>-before.proof`.
If the system only closed it (a phone does that to programs in the
background), nothing more is said. If the engine crashed (a bug in C++ or
in C: a bad memory access, an abort), the box ends with an error that
says so, with the lines the game's scripts were at, and the game shows it
when it starts, on the error screen: **Save the proof** saves that box,
from a phone too, and **Load again** goes on with the game. Played on a
computer, the proof leads to the crash, under a debugger or a build with
sanitizers if need be.

## Playing a proof again

```
lucerna GAME --replay PROOF
lucerna GAME --proof PROOF
```

`--replay` plays the proof in the window, as it went, and then the game
goes on from there with the keys at hand. `--proof` plays it as fast as it
can, with nothing to wait for, and quits at its end: with status 0 when
the game ran the whole proof without an error, 1 when it failed again.
Either way the game's files are those the proof began with, in a folder
of their own, and the files of the user's store are not touched. A proof
of another version of the engine is played too, with a warning: it may not
go the same way.

A proof plays the game's scripts as they are now, so after a fix it shows
that the failure is gone. A proof put in a game's `proofs` folder
(`games/avernus/proofs/*.proof`) is a test: ctest plays every one with
`--proof`, and it must run to its end. A proof plays the game the way it
was played, so a change of the game's rules that makes the same keys do
something else can make it fail for no fault; then it is time to write the
failure as a test in Nox, as a game's other tests are.

## Played by chance

```
lucerna GAME --monkey SEED [--frames N]
```

plays the game with nothing that knows it: about every fourth frame a key
games commonly read (letters, digits, arrows, the keypad, enter, escape,
space, ...), the pointer on a cell of the grid, or now and then a display
of another size, density and kind (a window, a phone), each frame 1/60 of a
second, as fast as it can. The same seed is the same run, and its seed of
`rl.rng()` is the seed too. It is recorded like any run, so where the game
fails, it stops with status 1 and its proof says where. A game that checks
what must hold of it as it goes (Avernus's `invariants.nox`) is found out
where it breaks, not where it is noticed; and what it draws is checked as
in any run for a test (see [the screen module](screen.md)).

Most of what it presses means nothing to the screen it is on, so by
chance alone it seldom gets far into a game. A game that knows better
says what a player could do now: `monkey` of `screen.run` gives a list of
key names and `[x, y]` cells (a click there), and half of what the monkey
does is one of those, picked by the seed. An empty list says the game is
busy, and the monkey mostly lets it be (a quarter as often, it breaks
in). Avernus offers the buttons and lines of
the screen, and on the map a step every way and every command; while the
hero walks on its own (explores, travels, rests) or a saved game is
played again, nothing, so its monkey gets past the menus and down the
levels.

On Android it plays the same way when the app is started with the seed
(`adb shell am start -n PACKAGE/org.lucerna.app.LucernaActivity --el
monkey SEED --ei frames N`), and what the program writes goes to the
system's log. `tests/android_monkey.sh APK PACKAGE OUT FIRST HOWMANY
[FRAMES]` plays runs so through adb, each from a fresh store, and fails
if one failed or the program died; an app built with `-Pdebuggable` gives
up its proof. The checks of every change play Avernus so on an emulator,
seeds 1 and 2: its standard library, maths and life cycle are Android's
own.

`tests/monkey.sh LUCERNA GAME OUT FIRST HOWMANY [FRAMES]` plays runs of
6000 frames from the seed FIRST on, HOWMANY of them or for so many seconds
(`3600s`), and gathers the proofs of those that failed in `OUT/proofs`.
The checks of every change play Avernus so from seeds 1 to 3 (and count
the lines that ran: see [tools](tools.md#which-lines-run)), and each
day for an hour from the day's own; a proof found is an artifact of the
run.

A run for a test ends by saying what it showed, every frame's screen
carried into one number (`lucerna: 6000 frames, screens 793e1128fa47297d`),
and `monkey.sh` writes it for each seed in `OUT/screens.txt`. The checks
play the same seeds on Linux, Windows, macOS and with the sanitizers, and
fail if one seed showed otherwise anywhere: a game that plays otherwise
on another system (a sum of floating point numbers, something undefined in
C++) would make a proof from the phone play otherwise on the PC.
`--screens FILE` writes that number after every frame and the screen's
text and colours whenever it changed; `monkey.sh` keeps it as `OUT/seed-N.screens`, and when
a seed differs, the check shows where the files part.

## As it played

`tests/screens.txt` keeps what the checks' three seeds showed on the last
change that was let in, each as the one number of its screens. The checks
of a change play them again and fail where a seed shows otherwise: the
game plays or looks otherwise than it did, which a change of its rules or
its screens does on purpose, and a change of anything else must not. A
change that does so on purpose writes the new numbers into the file in
the same commit (`tests/monkey.sh build/lucerna games/avernus OUT 1 3` gives them
in `OUT/screens.txt`), so its history says which changes made the game
play otherwise.

## Saved games of old

A game may keep saved games in its folder `saves`, one folder each, as
the store holds them (`saves/current/avernus.save`, ...). ctest starts the
game from a fresh copy of each (`save_avernus_current`) and plays 400
frames: a game saved by an older version, or broken, must be taken up or
turned down, never fail. Avernus keeps one of the current version, one from
before its tables were written by name (`before-known`), one from before
paths broke ties the same everywhere (`before-ties`), one from before the
log was the game's own (`before-log`), one from before the looks left
the content (`before-looks`), one from before the camera left the game
(`before-camera`), one from before the turn loop counted its actions
(`before-acts`), one from before the effects left the turn loop
(`before-stage`), one from before the log kept what was said and not its
words (`before-lines`), one from before a move could be kept ready in
place of another (`before-instead`), one of another version and a broken
one. When a change of the game makes a save of the
current version old, keep it under a new name and save a new `current`.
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

One line each: the version of the engine, the game's name, the seed, each
file of the store in base64, then the tape, as the engine gave it to the
game. `frame S` is a frame of S seconds (rounded, and given to the game as
rounded), `xN` N such frames in a row. `error` is how the run ended, if it
failed. `keys` (not on this one) tells of a keyboard that is not laid out
as a US one: the place of each such key and its name. A proof can be written by hand, as the engine's own tests do
(`tests/typing/proofs/abc.proof`).
