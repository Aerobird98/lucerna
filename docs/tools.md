# Tools

What helps while a game is written: finding mistakes before it runs, debugging it, testing it, and seeing where its time goes.
The tools that play a failure again are in [proofs](proofs.md).

Most of them come from Nox and work as its own [tools](https://github.com/Aerobird98/nox/blob/master/docs/tools.md) do, with the engine's modules there.

## Checking a game

```
lucerna check GAME
```

compiles the game's main script, its tests (the `*_test.nox` files beside it) and every module they import, with the engine's modules there as when it runs.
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
A module that only returns a table (no variable, no function, such as `outputs/palette.nox`) counts as used as a whole, and so does one that a script hands on as a value.
A test that walks a whole module does not count as using all of it.

It ends with status 0 if there was nothing to report and 1 otherwise.
CI checks Avernus so (`ctest`, `check_avernus`).

## Errors marked in the editor

The same findings, and syntax errors, show in VS Code as you type, with the Nox extension (`nox-vscode.vsix` of the Nox release, see [editors](https://github.com/Aerobird98/nox/blob/master/editors/README.md)) and the `nox` command of Nox 0.75.0 or later.
So do the help on a name, completion, going to where a name is declared, its uses and renaming it.

Tell the extension, in the settings of the workspace (`.vscode/settings.json`), where `nox` is, which modules the engine provides, the pages of `docs/` that describe them, and the folder of the engine's modules written in Nox (`lib`, where `turn` is):

```json
{
    "nox.path": "C:\\tools\\nox\\nox.exe",
    "nox.modules": ["screen", "store", "games", "sound", "rl"],
    "nox.documents": ["docs/screen.md", "docs/store.md", "docs/sound.md", "docs/rl.md", "docs/package.md"],
    "nox.libraries": ["lib"],
    "nox.testCommand": "C:\\lucerna\\build\\lucerna.exe"
}
```

`nox.testCommand` runs the tests of the Testing view.
Without it they run in the plain `nox` command, which has none of the engine's modules (`Cannot find module 'rl'`).
The debugger stops at breakpoints in `lib` too, as `nox.libraries` names it (Nox 0.93.0, extension 0.13.0).

## The debugger

`lucerna GAME --debug` runs the game's scripts in [Nox's debugger](https://github.com/Aerobird98/nox/blob/master/docs/debugging.md#the-debugger).
It stops at the first line, at breakpoints and where a script calls `debug.break()`, and takes its commands in the terminal the game was started from (`help` lists them).
The window waits while it is stopped.

`lucerna --dap` serves an editor's debugger instead: the Debug Adapter Protocol of [Nox's debug adapter](https://github.com/Aerobird98/nox/blob/master/editors/README.md), on standard input and output (not on Android).
The editor names the game, which is played as ever.
It stops at the breakpoints set in the editor, shows the stack and the variables there, and prints what the scripts print in its console.
After F5 the game keeps the breakpoints.
In VS Code, with the Nox extension (0.7.0 on), a `launch.json` such as

```json
{
  "type": "nox",
  "request": "launch",
  "name": "Avernus",
  "runtime": "${workspaceFolder}/build/lucerna",
  "program": "${workspaceFolder}/games/avernus/main.nox"
}
```

runs it on F5 (`lucerna.exe` on Windows).

While the game runs, a line typed in the editor's Debug Console runs in the game's scripts between two frames (extension 0.10.0 on):

- an expression shows its value: `game.hero.hp`;
- a line ending in `;` or `}` runs as statements: `game.hero.hp = 99;`.

An error there is shown in the console, and the game goes on.

When the game is stopped, Step Back goes back to before the hero's last action.
The game is played again at once from its last snapshot, passing over the breakpoints, and stops there (in `main.nox`, where the restoring ends), so Continue plays the same action again to the same breakpoints.
A game provides it with the `back` callback of `screen.run` (see [the screen module](screen.md)), as Avernus does.

## A game in words

```
lucerna games/avernus --text [--plain] [--store DIR]
```

runs the game's `text.nox` in place of its `main.nox`, and opens no window: the script reads the lines typed and writes its own with the [terminal module](terminal.md), until it ends.
What a line means is the game's own; the engine only gives it the console (in UTF-8, on Windows too) and the game's store.
A game that can be played so can be played by a program, and looked at where there is no screen: over a terminal, in a test, by a reader of the screen.
Avernus has one ([its README](../games/avernus/README.md#in-words)).
`lucerna check` looks at `text.nox` as it does at the tests.

## Tests

A game's tests are in its `tests` folder (or beside its scripts), named `*_test.nox`; one in `tests` imports the game's modules as `main.nox` does.
Each function whose name starts with `test` is one test.
Avernus's are an example: `games/avernus/tests/play_test.nox` checks that the same seed plays the same game, and that its recorded actions, which a saved game is, play it again.
A test goes the same way every time: a generator it gives no seed gets the same numbers in every run.
The tests of the engine's library are in `tests/lib/`.
`lucerna pack` leaves tests out, and ctest runs every one of them.

```
lucerna --test games/avernus/tests/level_test.nox
lucerna --test games/avernus/tests/level_test.nox:testTheStairsCanBeReached
```

runs them as `nox -t` does (see Nox's [testing](https://github.com/Aerobird98/nox/blob/master/docs/tools.md#testing)), but in a VM made as a game's is, so `screen`, `rl`, the store and the engine's library are there, and a test can import the game's modules.
Not on Android.

A test can draw: the grid is there with no window (`screen.open` gives it its size, `screen.get` reads a cell back), and it is looked at as a proof's is, so drawing off the grid or a text over another text fails the test (a picture begins at `screen.clear`).
Each file of tests has a store of its own, empty when its tests begin and gone after them.

In VS Code the Testing view runs them with it when `nox.testCommand` names the lucerna program (extension 0.9.0).
Debug Test runs one in the editor's debugger, with its breakpoints (extension 0.10.0).

## Where the time goes

`--profile` tells where the time of the game's scripts went.
Each time a game is dropped (it quits, or F5 loads it again):

- the report of [Nox's profiler](https://github.com/Aerobird98/nox/blob/master/docs/debugging.md#finding-where-the-time-goes) is written to standard error, the functions and lines that took the most time first;
- the time of every line goes into `nox-profile.json` in the current folder, which Nox's VS Code extension shows at the end of the lines (extension 0.12.0).

The scripts run in debug mode then, a little slower.

## Which lines run

`--coverage FILE` counts how often each line of the scripts runs, and writes it to FILE when the game is dropped, in the format of [Nox's coverage](https://github.com/Aerobird98/nox/blob/master/docs/debugging.md#which-lines-ran): LCOV's, which editors read to mark the lines that never ran.
Each script is named by the file it was read from, and the engine's own modules by where they are in its sources (`lib/turn.nox`).
After F5, the lines of the game loaded again are added to the file.

With `LUCERNA_COVERAGE=FILE` in the environment, every run of the program adds the lines its scripts ran to FILE, tests (`--test`) included, so one file holds those of a whole `ctest` and of the monkey's runs.
A run's own `--coverage` names its own file instead.

```
nox tools/coverage.nox FILE ROOT
```

adds them up for each file of the engine's library and the games (not their tests), and holds each to the least share of its lines that must run, in `tools/coverage.txt`.
It fails when a file falls more than half a point below it.
The checks of every change run it after the tests and three of the monkey's seeds, and show the shares.
When tests are added, or a change leaves fewer lines that can run, `--write` makes the shares of now the least from now on.

## Whether the tests look

A line that runs is not yet a line that is checked.

```
nox tools/mutate.nox LUCERNA GAME WORK SECONDS [SEED]
```

changes one operator of the game's code at a time, in a copy under WORK (a `<` into `<=`, an `and` into `or`, `true` into `false`...), and runs the game's tests on each change for SECONDS.
A change that none of them fails on "survives", and is listed with its line.

Only lines the tests run are changed (it runs them once first, counting the lines): a change on any other line would survive, and say no more than the coverage does.
The SEED picks which changes, and in what order.
It only reports.
Each day the checks give it forty minutes and show what survived in the run's summary.
A change that survived is a test to write: `items_test.nox` began so.

## Sanitizers, clang-tidy and fuzzing

`cmake -B build-asan -DLUCERNA_SANITIZE=ON` (GCC or Clang) builds the engine and Nox with AddressSanitizer and UndefinedBehaviorSanitizer.
Memory used wrongly (out of bounds, after it was freed, leaked) and undefined behaviour (an integer that overflows, a bad shift or cast) stop the run where they happen, with the C++ stack.
It runs about three times slower.
The checks of every change run the tests and one of the monkey's seeds so.
A proof of a crash (see [proofs](proofs.md)) played with such a build says what the crash was.

clang-tidy looks at the engine's C++ with the checks in `.clang-tidy`: bugs it can see without running, such as a use after a move, a suspicious comparison, or what the Clang static analyzer finds.
Every warning is an error:

```
cmake -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
run-clang-tidy -p build 'src/(core|script|font|pack|app)/.*\.cpp'
```

What the engine reads from files it did not make (a package, a proof, the pictures of a font, a sheet or tiles) is fuzzed: Clang's libFuzzer feeds it made-up bytes under the sanitizers, to find what reads them wrongly (`tests/fuzz/fuzz.cpp`).
With Clang,

```
cmake -B build-fuzz -DLUCERNA_FUZZ=ON -DLUCERNA_BUILD_APP=OFF -DLUCERNA_BUILD_TESTS=OFF
cmake --build build-fuzz
build-fuzz/fuzz_proof -max_total_time=60 corpus tests/fuzz/corpus/proof
```

builds `fuzz_pack`, `fuzz_proof` and `fuzz_picture`.
Each is run with a folder to keep what it learns, and the seeds in `tests/fuzz/corpus`.
A proof is also written back and read again, and must come back the same.
The checks of every change fuzz each for a minute, the daily ones for twenty.
What it finds is fixed with a test beside the others.
