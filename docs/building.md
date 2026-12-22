# Building and running

You need CMake 3.24 or newer and a C++20 compiler. SDL3 (3.4 or newer) is
used from the system when CMake finds it. Otherwise it is downloaded and
built (on Linux SDL needs [its build dependencies](https://wiki.libsdl.org/SDL3/README-linux#build-dependencies)).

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
without the window and SDL. That is all the core's tests need.

## Running a game

```
lucerna [game] [--frames N] [--store DIR] [--profile] [--coverage FILE] [--debug]
        [--replay PROOF | --proof PROOF | --monkey SEED] [--screens FILE]
lucerna [game] --text [--plain] [--store DIR]
lucerna --dap
lucerna --test FILE[:NAME]...
lucerna check GAME
lucerna pack FOLDER [FILE.lucerna]
lucerna fuse FILE.lucerna PROGRAM
lucerna --font-picture FILE.png
```

The game is a folder with `main.nox` in it, that `main.nox` itself, or a
[package](package.md). With no game named, the program runs:

1. the package fused to it, if it has one;
2. else the `main.nox` of the folder it is started in;
3. else [the games there are](package.md#the-games-there-are), to choose from.

| Option | What it does |
| --- | --- |
| `--frames N` | Quits after N frames (for tests). Chance falls the same way in every such run. |
| `--store DIR` | Keeps the game's files (see [the store module](store.md)) in DIR instead of the user's folder. |
| `--replay PROOF`, `--proof PROOF` | Play a run again from the proof a failure left (see [proofs](proofs.md)). |
| `--monkey SEED` | Plays the game by chance until it fails (see [proofs](proofs.md#played-by-chance)). |
| `--text` | Plays the game in words on the console, with no window (see [tools](tools.md#a-game-in-words)). |
| `--plain` | With `--text`: the lines typed are left to the terminal, with no line editor (see [the terminal module](terminal.md)). |
| `--screens FILE` | Writes what every frame showed (see [proofs](proofs.md#played-by-chance)). |
| `--profile`, `--coverage FILE`, `--debug`, `--dap`, `--test`, `check` | The tools for writing a game: see [tools](tools.md). |
| `pack`, `fuse` | Make a game one file, or a program of its own (see [packages](package.md)). |
| `--font-picture FILE.png` | Writes the built-in font as a picture and quits (see [sheets](screen.md#sheets)). |

What the engine does while a game runs (F5, errors, resizing) is in
[writing a game](game.md#while-it-runs).

## Android

`android/` is SDL's Android project, set up to build the engine with the
`CMakeLists.txt` here. The app is either the engine by itself, which shows
[the games it has](package.md#the-games-there-are) and opens `.lucerna`
files, or one game, built from a [package](package.md). With the Android
SDK, the NDK it names and Gradle:

```
cd android
gradle assembleRelease                                   # the engine by itself
gradle assembleRelease -Ppackage=../avernus.lucerna      # the game of a package
adb install app/build/outputs/apk/release/app-release.apk
```

The two are separate apps (`org.lucerna.player`, and `org.lucerna.`
followed by the package's name), so one phone can hold both.

`-Pabi=x86_64` builds for one processor only (the emulator's).
`-Pdebuggable` lets adb read the app's files, for a test on the emulator
(see [proofs](proofs.md#played-by-chance)).

CI builds both on every push. Each master build puts them into the
[latest](https://github.com/Aerobird98/lucerna/releases/tag/latest)
prerelease as `lucerna-android.apk` and `avernus-android.apk`, which a
phone can download directly. They are signed with the debug key, so they
install as they are (allow installing from that source when asked).

On the phone:

- The game follows the phone: landscape or portrait.
- A tap is a left click, a long press is a hold, and the back button is
  escape.
- The grid is scaled by whole steps to fit the screen, clear of its
  rounded corners and the camera.
- The game's files come from the package (the engine reads them through
  SDL), and its saved games go to the app's own folder.

### With no window

`-DLUCERNA_TEXT_ONLY=ON` builds the program with no SDL in it: nothing
is looked for or downloaded, and the program asks the system only for
its C library. It opens no window and plays no sound. What it does is
all that needs neither: a game [in words](tools.md#a-game-in-words)
(`lucerna GAME --text`), `check`, `--test`, `pack` and `fuse`. Asked
for a game in its window, it says that it has none.

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release -DLUCERNA_TEXT_ONLY=ON
cmake --build build --target lucerna
./build/lucerna games/avernus --text
```

A game's files are kept where the program with a window keeps them, so
a game begun in one goes on in the other. The tests of such a build
(`ctest`) are those that need no window.

### In Termux

On the phone itself, in [Termux](https://termux.dev), the same
`CMakeLists.txt` builds the program `lucerna` as on a desktop, not the
app (the app is what Gradle builds: it sets `LUCERNA_APK`). Termux has
SDL3 as a package of its X11 repository:

```sh
pkg update && pkg upgrade
pkg install git cmake clang ninja x11-repo
pkg install sdl3
git clone --recursive https://github.com/Aerobird98/lucerna
cd lucerna
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DLUCERNA_BUILD_TESTS=OFF
cmake --build build --target lucerna
./build/lucerna games/avernus --text
```

What needs no window runs there: a game [in words](tools.md#a-game-in-words),
`check`, `--test` and `pack`. A window needs an X server on the phone
(Termux:X11), which the checks do not try. For those alone the program
[with no window](#with-no-window) is enough, and needs neither `x11-repo`
nor `sdl3`: add `-DLUCERNA_TEXT_ONLY=ON` to the first `cmake` line.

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
makes a release of its own with the same files, which stays. Its notes
are that version's part of the changelog.

The Windows program needs only the `SDL3.dll` beside it. The Linux
programs are built on Ubuntu 22.04 with the compiler's libraries inside
them: they run where the C library is glibc 2.35 or newer.

## Tests

`ctest` runs:

- `format`: every Nox script of the repository must be formatted as
  `nox -f` formats it. Nox's `tools/format.py` checks it with the nox
  command the build makes (`build/extern/nox/nox`); without `--check` it
  formats them all.
- The core's tests.
- Every script in `tests/engine/scripts`. Each `name.nox` runs as a game and gets
  the keys in `name.keys`, one frame (1/60 of a second) at a time
  (`click x y button` and `hover x y` lines are the mouse). Its grid must
  then match `name.grid`, and its error `name.error`, if there is one.
- The steps of [the tutorial](tutorial.md), in `tests/tutorial`, the same
  way; `tutorial` (`tools/tutorial.py`) checks that the page shows them as
  they are.
- The smoke tests (`tests/smoke`): they open the window with no display
  and run a few frames of Avernus, of a game with a font of its own and of
  the small game of the README.
- The tests of the engine's library (`tests/lib/`) and of each game
  (`*_test.nox`), the proofs and the old saved games in a game's `tests`
  folder, and `lucerna check` on Avernus.

How a game's own tests are written and run is in [tools](tools.md#tests).

## The source tree

| Folder | What is in it |
| --- | --- |
| `src/core` | The grid, the pointer, the controller's keys, animation, and the algorithms of `rl`. No SDL and no Nox. |
| `src/script` | The Nox VM and the modules it gives a game: `screen`, `rl`, `store`, `terminal`. |
| `src/app` | The program: the window, the frame loop, the font, the drawing and the sounds, with SDL3. |
| `src/pack` | Games in one file: packages, and programs with one fused to them. No SDL and no Nox. |
| `lib` | The engine's modules written in Nox, built into the program: `turn`, and its own first screen, `launcher`. |
| `extern/nox` | Nox, as a submodule. |
| `extern/miniz` | miniz 3.0.2 (MIT), which reads and writes zip archives. |
| `games/avernus` | The example game ([its own README](../games/avernus/README.md)). |
| `android` | SDL's Android project: the engine by itself, or one game. |
| `art` | The engine's icon and the script that draws it. |
| `tests` | The core's tests, the script tests, the steps of [the tutorial](tutorial.md) and the smoke tests. |
