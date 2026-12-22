# Inside Lucerna

For whoever changes the engine itself: what `ctest` runs, and where the source is.
[CONTRIBUTING.md](../CONTRIBUTING.md) says what a change brings with it.

## Tests

`ctest` runs:

- `format`: every Nox script of the repository must be formatted as `nox -f` formats it.
  Nox's `tools/format.py` checks it with the nox command the build makes (`build/extern/nox/nox`); without `--check` it formats them all.
- The core's tests.
- Every script in `tests/engine/scripts`.
  Each `name.nox` runs as a game and gets the keys in `name.keys`, one frame (1/60 of a second) at a time (`click x y button` and `hover x y` lines are the mouse).
  Its grid must then match `name.grid`, and its error `name.error`, if there is one.
- The steps of [the tutorial](tutorial.md), in `tests/tutorial`, the same way; `tutorial` (`tools/tutorial.py`) checks that the page shows them as they are.
- The smoke tests (`tests/smoke`): they open the window with no display and run a few frames of Avernus, of a game with a font of its own and of the small game of the README.
- The tests of the engine's library (`tests/lib/`) and of each game (`*_test.nox`), the proofs and the old saved games in a game's `tests` folder, and `lucerna check` on Avernus.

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
