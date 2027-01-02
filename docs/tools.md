# Checking and testing a game

For whoever writes a game: finding mistakes before it runs, playing it in words, and testing it.
What to do when it is slow or has gone wrong is in [Profiling and debugging a game](debugging.md), and the tools that play a failure again are in [proofs](proofs.md).

Most of them come from Nox and work as its own [tools](https://github.com/Aerobird98/nox/blob/master/docs/tools.md) do, with the engine's modules there.

## Checking a game

```
lucerna check GAME
```

compiles the game's main script, its tests (the `*_test.nox` files beside it) and every module they import.
The engine's modules are there as when it runs.
It runs none of them.
It reports what looks like a mistake:

- a name a module does not have (`main.nox:12: Module 'screen' has no 'prnt'.`);
- a variable no one declares, or a module that cannot be found;
- modules that import each other in a circle;
- a local variable, function or import nothing uses;
- code after a `return`;
- what a module of the game exports that no script, test or tool uses (`play:2185: Module 'play' exports 'Played', which no script uses.`): it is either the module's own, or no one's.

A module imported only for what it does when it runs, not for its value, is named with an underscore: `import deeds as _deeds;`.

The scripts of the game's `tools` folder count as users.
Their own mistakes are not reported, as they are pieces put into another script.
What its [base](package.md) exports is not reported either: that is another game's.

A module that only returns a table (no variable, no function, such as `outputs/palette.nox`) counts as used as a whole.
So does one that a script hands on as a value.
A test that walks a whole module does not count as using all of it.

It ends with status 0 if there was nothing to report and 1 otherwise.
CI checks Avernus so (`ctest`, `check_avernus`).

## Errors marked in the editor

The same findings, and syntax errors, show in VS Code as you type.
That takes the Nox extension (`nox-vscode.vsix` of the Nox release, see [editors](https://github.com/Aerobird98/nox/blob/master/editors/README.md)) and the `nox` command of Nox 0.75.0 or later.
So do the help on a name, completion, going to where a name is declared, its uses and renaming it.

Tell the extension four things in the settings of the workspace (`.vscode/settings.json`).
They are where `nox` is, which modules the engine provides, and the pages of `docs/` that describe them.
The fourth is the folder of the engine's modules written in Nox (`lib`, where `turn` is):

```json
{
    "nox.path": "C:\\tools\\nox\\nox.exe",
    "nox.modules": ["screen", "store", "games", "sound", "rl", "terminal", "voxel"],
    "nox.documents": ["docs/screen.md", "docs/store.md", "docs/sound.md", "docs/rl.md", "docs/package.md", "docs/terminal.md", "docs/voxel.md", "docs/eye.md"],
    "nox.libraries": ["lib"],
    "nox.testCommand": "C:\\lucerna\\build\\lucerna.exe"
}
```

`nox.testCommand` runs the tests of the Testing view.
Without it they run in the plain `nox` command, which has none of the engine's modules (`Cannot find module 'rl'`).
The debugger stops at breakpoints in `lib` too, as `nox.libraries` names it (Nox 0.93.0, extension 0.13.0).

## A game in words

```
lucerna games/avernus --text [--plain] [--store DIR] [--replay PROOF | --proof PROOF]
```

runs the game's `text.nox` in place of its `main.nox`, and opens no window.
The script reads the lines typed and writes its own with the [terminal module](terminal.md), until it ends.
What a line means is the game's own; the engine only gives it the console (in UTF-8, on Windows too) and the game's store.

A game in words has a [black box](proofs.md#the-black-box) as one in the window has.
What it is given is the lines typed: `line TEXT` on the tape, and `end` where they end.
When the script fails, its proof is kept in the store, and the program says where.
`--proof PROOF` says the lines again to the same end, and `--replay PROOF` goes on with what is typed after them.
A script that never asks for the next line is stopped, as one that never ends a frame is.

A game that can be played so can be played by a program.
It can be looked at where there is no screen: over a terminal, in a test, by a reader of the screen.
Avernus has one ([its own page](../games/avernus/docs/words.md)).
`lucerna check` looks at `text.nox` as it does at the tests.

## Tests

A game's tests are in its `tests` folder (or beside its scripts), named `*_test.nox`; one in `tests` imports the game's modules as `main.nox` does.
Each function whose name starts with `test` is one test.
Avernus's are an example.
`games/avernus/tests/play_test.nox` checks that the same seed plays the same game, and that its recorded actions, which a saved game is, play it again.

A test goes the same way every time: a generator it gives no seed gets the same numbers in every run.
The tests of the engine's library are in `tests/lib/`.
`lucerna pack` leaves tests out, and ctest runs every one of them.

```
lucerna --test games/avernus/tests/level_test.nox
lucerna --test games/avernus/tests/level_test.nox:testTheStairsCanBeReached
```

runs them as `nox -t` does (see Nox's [testing](https://github.com/Aerobird98/nox/blob/master/docs/tools.md#testing)), but in a VM made as a game's is.
So `screen`, `rl`, the store and the engine's library are there, and a test can import the game's modules.
Not on Android.

A test can draw: the grid is there with no window (`screen.open` gives it its size, `screen.get` reads a cell back).
It is looked at as a proof's is, so drawing off the grid or a text over another text fails the test.
A picture begins at `screen.clear`.
Each file of tests has a store of its own, empty when its tests begin and gone after them.

In VS Code the Testing view runs them with it when `nox.testCommand` names the lucerna program (extension 0.9.0).
Debug Test runs one in the editor's debugger, with its breakpoints (extension 0.10.0).

## Whether the tests look

A line that runs is not yet a line that is checked.

```
nox tools/mutate.nox LUCERNA GAME WORK SECONDS [SEED]
```

changes one operator of the game's code at a time, in a copy under WORK.
A change is a `<` into `<=`, an `and` into `or`, `true` into `false`, and so on.
It runs the game's tests on each change for SECONDS.
A change that none of them fails on "survives", and is listed with its line.

Only lines the tests run are changed (it runs them once first, counting the lines).
A change on any other line would survive, and say no more than the coverage does.

The SEED picks which changes, and in what order.
It only reports.
Each day the checks give it forty minutes and show what survived in the run's summary.
A change that survived is a test to write: `items_test.nox` began so.
