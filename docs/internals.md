# Inside Lucerna

For whoever changes the engine itself: what `ctest` runs, the sanitizers and fuzzing, and where the source is.
[CONTRIBUTING.md](../CONTRIBUTING.md) says what a change brings with it.

## Tests

`ctest` runs:

- `format`: every Nox script of the repository must be formatted as `nox -f` formats it.
  Nox's `tools/format.py` checks it with the nox command the build makes (`build/extern/nox/nox`); without `--check` it formats them all.
- `format_cpp`: the engine's C++ must be as `.clang-format` says, checked where `clang-format-18` is found.
- The core's tests.
- Every script in `tests/engine/scripts`.
  Each `name.nox` runs as a game and gets the keys in `name.keys`, one frame (1/60 of a second) at a time.
  `click x y button` and `hover x y` lines are the mouse.
  Its grid must then match `name.grid`, and its error `name.error`, if there is one.
- The steps of [the tutorial](tutorial.md), in `tests/tutorial`, the same way; `tutorial` (`tools/tutorial.py`) checks that the page shows them as they are.
- The smoke tests (`tests/smoke`) open the window with no display and run a few frames of four games.
  Those are Avernus, a game with a font of its own, the small game of the README and one built on another.
- The tests of the engine's library (`tests/lib/`) and of each game (`*_test.nox`).
- The proofs and the old saved games in a game's `tests` folder.
- `lucerna check` on Avernus.

How a game's own tests are written and run is in [tools](tools.md#tests).

## Sanitizers, clang-tidy and fuzzing

`cmake -B build-asan -DLUCERNA_SANITIZE=address,undefined` (GCC or Clang) builds the engine and Nox with AddressSanitizer and UndefinedBehaviorSanitizer.
Memory used wrongly (out of bounds, after it was freed, leaked) stops the run where it happens, with the C++ stack.
So does undefined behaviour (an integer that overflows, a bad shift or cast).

It runs about three times slower.
The checks of every change run the tests and one of the monkey's seeds so.
A proof of a crash (see [proofs](proofs.md)) played with such a build says what the crash was.

The voxel view is painted by several threads (`src/core/crew.hpp`).
With `-DLUCERNA_SANITIZE=thread`, ThreadSanitizer finds memory that two of them use at once; the checks run `lucerna_test` so.

clang-tidy looks at the engine's C++ with the checks in `.clang-tidy`.
They are bugs it can see without running, such as a use after a move, a suspicious comparison, or what the Clang static analyzer finds.
Every warning is an error:

```
cmake -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
run-clang-tidy -p build 'src/(core|script|voxel|font|pack|app)/.*\.cpp'
```

What the engine reads from files it did not make is fuzzed: packages, proofs, the pictures of fonts and tiles, and models of voxels.
Clang's libFuzzer feeds it made-up bytes under the sanitizers, to find what reads them wrongly (`tests/fuzz/fuzz.cpp`).
With Clang,

```
cmake -B build-fuzz -DLUCERNA_FUZZ=ON -DLUCERNA_BUILD_APP=OFF -DLUCERNA_BUILD_TESTS=OFF
cmake --build build-fuzz
build-fuzz/fuzz_proof -max_total_time=60 corpus tests/fuzz/corpus/proof
```

builds `fuzz_pack`, `fuzz_proof`, `fuzz_picture` and `fuzz_model`.
Each is run with a folder to keep what it learns, and the seeds in `tests/fuzz/corpus`.
A proof is also written back and read again, and must come back the same.
The checks of every change fuzz each for a minute, the daily ones for twenty.
What it finds is fixed with a test beside the others.

## The source tree

| Folder | What is in it |
| --- | --- |
| `src/core` | The grid, the pointer, the controller's keys, animation, the threads that share work, and the algorithms of `rl`. No SDL and no Nox. |
| `src/script` | The Nox VM and the modules it gives a game: `screen`, `rl`, `store`, `sound`, `voxel` and more. |
| `src/app` | The program: the window, the frame loop, the font, the drawing and the sounds, with SDL3. |
| `src/font` | Pixel fonts, sheets of tiles, and the one picture that all glyphs are drawn from. No SDL and no Nox. |
| `src/voxel` | The voxel view: models of cubes, the scene they stand in, and what paints it, from afar or among them. No SDL, no Nox. |
| `src/pack` | Games in one file: packages, and programs with one fused to them. No SDL and no Nox. |
| `lib` | The engine's modules written in Nox, built into the program: `turn`, and its own first screen, `launcher`. |
| `extern/nox` | Nox, as a submodule. |
| `extern/miniz` | miniz 3.0.2 (MIT), which reads and writes zip archives. |
| `games/avernus` | The example game ([its own README](../games/avernus/README.md)). |
| `android` | SDL's Android project: the engine by itself, or one game. |
| `art` | The engine's icon and the script that draws it. |
| `tests` | The core's tests, the script tests, the steps of [the tutorial](tutorial.md) and the smoke tests. |
