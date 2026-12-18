# Building and running

You need CMake 3.24 or newer and a C++20 compiler. SDL3 (3.4 or newer) is
used from the system when CMake finds it, and downloaded and built
otherwise (on Linux SDL needs [its build dependencies](https://wiki.libsdl.org/SDL3/README-linux#build-dependencies)).

```
git clone --recurse-submodules https://github.com/Aerobird98/lucerna
cd lucerna
cmake -B build
cmake --build build
ctest --test-dir build --output-on-failure
build/lucerna games/avernus/main.nox
```

On Windows with MSYS2 (UCRT64), install `mingw-w64-ucrt-x86_64-gcc`,
`mingw-w64-ucrt-x86_64-cmake`, `mingw-w64-ucrt-x86_64-ninja`,
and `mingw-w64-ucrt-x86_64-sdl3`, then build with `cmake -B build -G Ninja`.

`cmake -B build -DLUCERNA_BUILD_APP=OFF` builds the core and the scripts
without the window and SDL, which is all the core's tests need.

## Running a game

```
lucerna [game] [--frames N] [--store DIR] [--profile] [--coverage FILE] [--debug]
        [--replay PROOF | --proof PROOF | --monkey SEED] [--screens FILE]
lucerna --dap
lucerna --test FILE[:NAME]...
lucerna check GAME
```

The game is a folder with `main.nox` in it, that `main.nox` itself, or a
[package](package.md) of one. With no game named, the program runs the
package fused to it if it has one, else `main.nox` of the folder it is
started in, and with none there [the games there are](package.md#the-games-there-are)
to choose from. `lucerna pack` and `lucerna fuse` make a game one file and a
program of its own ([packages](package.md)).

`--frames N` quits after N frames (for tests), and `--store DIR` keeps the
game's files (see [the store module](store.md)) in DIR instead of
the user's folder. `--replay PROOF` and `--proof PROOF` play a run of the
game again from the proof a failure left, and `--monkey SEED` plays it by
chance until it fails (see [proofs](proofs.md)). `--profile` tells where the time of the game's scripts
went: each time a game is dropped (it quits, or F5 loads it again), the
report of [Nox's profiler](../extern/nox/docs/building.md#finding-where-the-time-goes)
is written to standard error, the functions and lines that took the most
time first, and the time of every line into `nox-profile.json` in the
current folder, which Nox's VS Code extension shows at the end of the lines
(extension 0.12.0). The scripts run in debug mode then, a little slower.
`--coverage FILE` counts how often each line of the scripts runs and
writes it to FILE when the game is dropped, in the format of
[Nox's coverage](../extern/nox/docs/building.md#which-lines-ran) (LCOV's,
which editors read to mark the lines that never ran). Each script is
named by the file it was read from, and the engine's own modules by
where they are in its sources (`lib/turn.nox`). After F5 the lines of the
game loaded again are added to the file.

### Which lines run

With `LUCERNA_COVERAGE=FILE` in the environment, every run of the
program adds the lines its scripts ran to FILE, tests (`--test`) as games,
so one file holds those of a whole `ctest` and of the monkey's runs
(`--coverage` of a run names its own file instead). `nox
tests/coverage.nox FILE ROOT` adds them up for each file of the engine's
library and the games (not their tests) and holds each to the least share
of its lines that must run, in `tests/coverage.txt`: it fails when a file
falls more than half a point below it. The checks of every change run it
after the tests and three of the monkey's seeds, and show the shares. When
tests are added, or a change leaves fewer lines that can run, `--write`
after it makes the shares of now the least from now on.

### Whether the tests look

A line that runs is not yet a line that is checked. `nox
tests/mutate.nox LUCERNA GAME WORK SECONDS [SEED]` changes one operator
of the game's code at a time, in a copy under WORK (a `<` into `<=`, an
`and` into `or`, `true` into `false`...), and runs the game's tests
(its `*_test.nox`) on each change for SECONDS: a change none of them
fails on "survives", and is listed with its line. Only lines the tests
run are changed (it runs them once first, counting the lines): a change
on any other would survive, and say no more than the coverage says. Which
changes, and in what order, the SEED picks. It only reports; each day the
checks give it forty minutes and show what survived in the run's summary.
A change that survived is a test to write: `items_test.nox` began so.

### With sanitizers

`cmake -B build-asan -DLUCERNA_SANITIZE=ON` (GCC or Clang) builds the
engine and Nox with AddressSanitizer and UndefinedBehaviorSanitizer:
memory used wrongly (out of bounds, after it was freed, leaked) and
undefined behaviour (an integer that overflows, a bad shift or cast) stop
the run where they happen, with the C++ stack. Slower, about three times.
The checks of every change run the tests and one of the monkey's seeds
so; a proof of a crash (see [proofs](proofs.md)) played with such a build
says what the crash was.

The engine's C++ is also looked at by clang-tidy, with the checks in
`.clang-tidy` (bugs it can see without running: a use after a move, a
suspicious comparison, what the Clang static analyzer finds), every
warning an error: `cmake -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON`,
then `run-clang-tidy -p build 'src/(core|script|font|pack|app)/.*\.cpp'`.

What the engine reads from files it did not make, a package, a proof and
the pictures of a font, a sheet or tiles, is fuzzed: fed bytes made up by
Clang's libFuzzer to find what reads them wrongly, under the sanitizers
(`tests/fuzz/fuzz.cpp`). `cmake -B build-fuzz -DLUCERNA_FUZZ=ON
-DLUCERNA_BUILD_APP=OFF -DLUCERNA_BUILD_TESTS=OFF` with Clang builds
`fuzz_pack`, `fuzz_proof` and `fuzz_picture`; each is run with a folder to
keep what it learns and the seeds in `tests/fuzz/corpus`:
`build-fuzz/fuzz_proof -max_total_time=60 corpus tests/fuzz/corpus/proof`.
A proof is also written back and read again, and must come back the same.
The checks of every change fuzz each for a minute, the daily ones for
twenty. What it found is fixed with a test beside the others.
`--debug` runs the game's scripts in [Nox's debugger](../extern/nox/docs/building.md#the-debugger):
it stops at the first line, at breakpoints and where a script calls
`debug.break()`, and takes its commands in the terminal the game was
started from (`help` lists them). The window waits while it is stopped.
`--dap` serves an editor's debugger instead (the Debug Adapter Protocol
of [Nox's debug adapter](../extern/nox/editors/README.md), on standard
input and output; not on Android): the editor names the game, which is
played as ever, stops at the breakpoints set in the editor, shows the
stack and the variables there, and prints what the scripts print in its
console. After F5 the game loaded again keeps the breakpoints. In VS Code,
with the Nox extension (0.7.0 on), a `launch.json` such as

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

While the game runs, a line typed in the editor's Debug Console runs in
the game's scripts between two frames (extension 0.10.0 on): an
expression shows its value (`game.hero.hp`), a line ending in `;` or `}`
is run as statements (`game.hero.hp = 99;`). An error there is shown in
the console and the game goes on.

When it is stopped, Step Back goes back to before the hero's last action:
the game is played again at once from its last snapshot, the breakpoints
passed over, and it stops there (in `main.nox`, where the restoring
ends), so Continue plays the same action again to the same breakpoints.
Avernus does it with the `back` callback of `screen.run` (see
[the screen module](screen.md)); Nox's debug adapter with `DapRunner.back`.

`lucerna --test` runs tests as `nox -t` does (Nox's test runner: the
functions named `test...` of each file, see Nox's
[building](https://github.com/Aerobird98/nox/blob/master/docs/building.md#testing)),
but in a VM made as a game's is, so `screen`, `rl`, the store and the
engine's library are there and a test can import a game's modules:
`lucerna --test games/avernus/level_test.nox`. In VS Code the Testing view
runs them with it when `"nox.testCommand"` names the lucerna program
(extension 0.9.0), and Debug Test runs one in the editor's debugger,
its breakpoints and all (extension 0.10.0). Not on Android.

A game's tests lie beside its scripts, named `*_test.nox`, as Avernus's
do (`games/avernus/play_test.nox`: the same seed plays the same game, and
its recorded actions, which a saved game is, play it again), and those
of the engine's library in `tests/lib/`. `lucerna pack` leaves them out,
and ctest runs every one of them.

`import name;` in a game's scripts loads `name.nox` beside the main
script, and `import folder.name;` loads `folder/name.nox`. The engine's
own modules written in Nox (`lib/*.nox`, built into the program, such as
`turn`) are found when the game has no module of that name.

The window can be resized: the cells grow and shrink with it, in whole
multiples of the font's pixels, and stay square. F5 loads the scripts
again, so a change shows without restarting, and so does saving a script
of a game run from its folder; the game goes on from what its `close`
callback kept, or starts over without one. When a script fails, the
window shows the error until the next F5, and keeps a
[proof](proofs.md) of the run that plays it again.

### Checking a game

```
lucerna check GAME
```

compiles the game's main script, its tests (the `*_test.nox` files beside
it) and every module they import, with the engine's modules there as when
it runs, runs none of them, and says what looks like a mistake: a name a module does not have
(`main.nox:12: Module 'screen' has no 'prnt'.`), a variable no one
declares, a module that cannot be found, modules that import each other
in a circle, a local variable, function or import nothing uses, code after
a `return`. A module imported only for what it does when it runs, and
not for its value, is named with an underscore: `import deeds as _deeds;`.
And what a module of the game exports that no script, test or tool uses
(`play:2185: Module 'play' exports 'Played', which no script uses.`): it
is either the module's own, or no one's. The scripts of the game's
`tools` folder count as users; their own mistakes are not told, as they
are pieces put into another script. A module that only returns a table
(no variable, no function: `palette.nox`) is read as a whole, and so is
one that a script hands on as a value, not by its fields; a test that
walks a module does not count as using all of it.
It ends with 0 if there was nothing to say and 1 otherwise; CI checks
Avernus so (`ctest`, `check_avernus`).

### Errors marked in the editor

The same findings, and syntax errors, show in VS Code as you type, with
the Nox extension (`nox-vscode.vsix` of the Nox release, see
[editors](../extern/nox/editors/README.md)) and the `nox` command of Nox
0.75.0 or later; so do the help on a name, completion, going to where a
name is declared, its uses and renaming it. Tell it, in the settings of
the workspace (`.vscode/settings.json`), where `nox` is, which modules
the engine provides, the pages of `docs/` that say what is in them, and
the folder of the engine's modules written in Nox (`lib`, where `turn`
is):

```json
{
    "nox.path": "C:\\tools\\nox\\nox.exe",
    "nox.modules": ["screen", "store", "games", "sound", "rl"],
    "nox.documents": ["docs/screen.md", "docs/store.md", "docs/sound.md", "docs/rl.md", "docs/package.md"],
    "nox.libraries": ["lib"],
    "nox.testCommand": "C:\\lucerna\\build\\lucerna.exe"
}
```

`nox.testCommand` is what runs the Testing view's tests: without it they
run in the plain `nox` command, which has none of the engine's modules
(`Cannot find module 'rl'`). The debugger stops at breakpoints in `lib`
too, as `nox.libraries` names it (Nox 0.93.0, extension 0.13.0).

`lucerna --font-picture font.png` writes the built-in font as a picture
and quits (see [sheets](screen.md#sheets)).

## Android

`android/` is SDL's Android project, set up to build the engine with the
CMakeLists.txt here. The app is the engine by itself, which shows
[the games it has](package.md#the-games-there-are) and opens `.lucerna`
files, or with a [package](package.md) it is that game. With the Android
SDK, the NDK it names and Gradle:

```
cd android
gradle assembleRelease                                   # the engine by itself
gradle assembleRelease -Ppackage=../avernus.lucerna      # the game of a package
adb install app/build/outputs/apk/release/app-release.apk
```

The two are apps of their own (`org.lucerna.player`, and `org.lucerna.`
with the package's name), so a phone holds both.

`-Pabi=x86_64` builds for one processor only (the emulator's), and
`-Pdebuggable` lets adb read the app's files, for a test on the emulator
(see [proofs](proofs.md#played-by-chance)).

CI builds both on every push, and each master build puts them into the
[latest](https://github.com/Aerobird98/lucerna/releases/tag/latest)
prerelease as `lucerna-android.apk` and `avernus-android.apk`, which a
phone can download directly. The package is signed with the debug key,
so it installs as it is (allow installing from that source when asked).
It runs in landscape; a tap is a left click and a long press a hold,
Android's back button is escape, and the grid is scaled by whole steps to
fit the screen, clear of its rounded corners and the camera. The
game's files come from the package (the engine reads them through SDL),
and its saved games go to the app's own folder.

## Releases

Every build of master replaces the files of the
[latest](https://github.com/Aerobird98/lucerna/releases/tag/latest)
prerelease:

| File | What it is |
| --- | --- |
| `lucerna-windows-x64.zip`, `lucerna-linux-x64.tar.gz`, `lucerna-android.apk` | The engine by itself: it runs any game (`lucerna game.lucerna`), and shows the games it has when started alone. |
| `avernus.lucerna` | The example game as a [package](package.md), for any of the engines. |
| `avernus-windows-x64.zip`, `avernus-linux-x64.tar.gz`, `avernus-android.apk` | The example game as a program of its own. |

A tag `vX.Y.Z` on a commit whose version in `CMakeLists.txt` is X.Y.Z
makes a release of its own with the same files, which stays; its notes are
that version's part of the changelog. The Windows program needs only the
`SDL3.dll` beside it.
The Linux programs are built on Ubuntu 22.04 with the compiler's
libraries inside them: they run where the C library is glibc 2.35 or newer.

## Tests

`ctest` checks that every Nox script of the repository is formatted as
`nox -f` formats it (`format`: Nox's `tools/format.py` with the nox command
the build makes, `build/extern/nox/nox`, which also formats them all
without `--check`), runs the core's tests and every script in `tests/scripts`: each
`name.nox` runs as a game, gets the keys in `name.keys` one frame (of 1/60
of a second) at a time (`click x y button` and `hover x y` lines are the mouse), and its grid must then match `name.grid` (and its error
`name.error`, if there is one).

The smoke tests open the window with no display and run a few frames of
Avernus, of a game with a font of its own and of the small game of the
README (`tests/smoke`).

## The source tree

| Folder | What is in it |
| --- | --- |
| `src/core` | The grid, the pointer, the controller's keys, animation, and the algorithms of `rl`. No SDL and no Nox. |
| `src/script` | The Nox VM and the modules it gives a game: `screen`, `rl`, `store`. |
| `src/app` | The program: the window, the frame loop, the font, the drawing and the sounds, with SDL3. |
| `src/pack` | Games in one file: packages, and programs with one fused to them. No SDL and no Nox. |
| `lib` | The engine's modules written in Nox, built into the program: `turn`, and its own first screen, `launcher`. |
| `extern/nox` | Nox, as a submodule. |
| `extern/miniz` | miniz 3.0.2 (MIT), which reads and writes zip archives. |
| `games/avernus` | The example game ([its own README](../games/avernus/README.md)). |
| `android` | SDL's Android project: the engine by itself, or one game. |
| `art` | The engine's icon and the script that draws it. |
| `tests` | The core's tests, the script tests and the smoke tests. |
